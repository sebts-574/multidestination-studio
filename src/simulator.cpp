/*
Multidestination Studio
Copyright (C) 2026 sebts

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include "simulator.hpp"
#include "blend-render.hpp"
#include "destination.hpp"
#include "qt-display.hpp"
#include "render-helpers.hpp"
#include "show.hpp"
#include "text.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <plugin-support.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QSpinBox>
#include <QStandardPaths>
#include <QTimer>
#include <QUuid>
#include <QVBoxLayout>
#include <QtEndian>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>

namespace Simulator {

namespace {

constexpr const char *PREFIX = "sim:";
constexpr const char *MAGIC = "MDSSIM1\n";
constexpr double ROOM_W = 1920.0;
constexpr double ROOM_H = 1080.0;
constexpr int HEADER_H = 22;

/* Un écran virtuel. Hors groupe, il a sa propre case dans la salle. */
struct Screen {
	std::string id;
	std::string name;
	Kind kind = Kind::Screen;
	uint32_t width = 1920;
	uint32_t height = 1080;
	/* Place dans la salle (unités de la vue, 1920 × 1080). */
	double x = 80.0;
	double y = 80.0;
	double w = 480.0;
	/* Groupe de blending dont il fait partie (vide : aucun). */
	std::string group;
};

/* Écrans joints : une seule case où leurs images se superposent comme des
 * projecteurs blendés (les recouvrements s'additionnent). */
struct Group {
	std::string id;
	std::string name;
	double x = 80.0;
	double y = 80.0;
	double w = 960.0;
};

/* Copie d'un écran ou d'un groupe : la même image, ailleurs dans la salle. */
struct Mirror {
	std::string id;
	std::string source;
	double x = 120.0;
	double y = 120.0;
	double w = 360.0;
};

struct Room {
	std::string name;
	std::vector<Screen> screens;
	std::vector<Group> groups;
	std::vector<Mirror> mirrors;
};

Room room;
std::function<void()> changedCallback;

/* Ce qu'affiche chaque écran virtuel : (destination, sortie blendée ou -1).
 * Le verrou est tenu pendant tout le rendu, pour qu'une destination ne
 * disparaisse pas pendant qu'elle est dessinée. */
struct Assign {
	Destination *dest = nullptr;
	int index = -1;
};
std::mutex assignMutex;
std::map<std::string, Assign> assigns;

std::string NewId()
{
	return QUuid::createUuid().toString(QUuid::WithoutBraces).left(8).toStdString();
}

std::string KeyOf(const Screen &s)
{
	return std::string(PREFIX) + s.id;
}

Screen *FindScreen(const std::string &id)
{
	for (Screen &s : room.screens) {
		if (s.id == id)
			return &s;
	}
	return nullptr;
}

Group *FindGroup(const std::string &id)
{
	for (Group &g : room.groups) {
		if (g.id == id)
			return &g;
	}
	return nullptr;
}

Mirror *FindMirror(const std::string &id)
{
	for (Mirror &m : room.mirrors) {
		if (m.id == id)
			return &m;
	}
	return nullptr;
}

std::vector<Screen *> Members(const std::string &groupId)
{
	std::vector<Screen *> list;
	for (Screen &s : room.screens) {
		if (!groupId.empty() && s.group == groupId)
			list.push_back(&s);
	}
	return list;
}

QString RoomName()
{
	return room.name.empty() ? Tr("MDS.SimRoomName") : QString::fromStdString(room.name);
}

QString KindName(Kind kind)
{
	switch (kind) {
	case Kind::LedWall:
		return Tr("MDS.SimKindLed");
	case Kind::Projector:
		return Tr("MDS.SimKindProjector");
	default:
		return Tr("MDS.SimKindScreen");
	}
}

QString SourceName(const std::string &id)
{
	if (const Screen *s = FindScreen(id))
		return QString::fromStdString(s->name);
	if (const Group *g = FindGroup(id))
		return QString::fromStdString(g->name);
	return QString();
}

/* Groupe réduit à moins de deux écrans : dissous. Copies sans source :
 * supprimées. */
void Tidy()
{
	for (auto it = room.groups.begin(); it != room.groups.end();) {
		std::vector<Screen *> members = Members(it->id);
		if (members.size() >= 2) {
			++it;
			continue;
		}
		for (Screen *s : members) {
			s->group.clear();
			s->x = it->x;
			s->y = it->y;
			s->w = std::max(40.0, it->w);
		}
		it = room.groups.erase(it);
	}
	room.mirrors.erase(std::remove_if(room.mirrors.begin(), room.mirrors.end(),
					  [](const Mirror &m) {
						  const Screen *s = FindScreen(m.source);
						  return !s && !FindGroup(m.source);
					  }),
			   room.mirrors.end());
}

/* ---------------------------------------------------------------- */
/* Enregistrement                                                     */
/* ---------------------------------------------------------------- */

QJsonObject RoomToJson()
{
	QJsonArray screens;
	for (const Screen &s : room.screens) {
		QJsonObject o;
		o["id"] = QString::fromStdString(s.id);
		o["name"] = QString::fromStdString(s.name);
		o["kind"] = int(s.kind);
		o["width"] = int(s.width);
		o["height"] = int(s.height);
		o["x"] = s.x;
		o["y"] = s.y;
		o["w"] = s.w;
		if (!s.group.empty())
			o["group"] = QString::fromStdString(s.group);
		screens.append(o);
	}
	QJsonArray groups;
	for (const Group &g : room.groups) {
		QJsonObject o;
		o["id"] = QString::fromStdString(g.id);
		o["name"] = QString::fromStdString(g.name);
		o["x"] = g.x;
		o["y"] = g.y;
		o["w"] = g.w;
		groups.append(o);
	}
	QJsonArray mirrors;
	for (const Mirror &m : room.mirrors) {
		QJsonObject o;
		o["id"] = QString::fromStdString(m.id);
		o["source"] = QString::fromStdString(m.source);
		o["x"] = m.x;
		o["y"] = m.y;
		o["w"] = m.w;
		mirrors.append(o);
	}
	QJsonObject r;
	r["name"] = QString::fromStdString(room.name);
	r["screens"] = screens;
	r["groups"] = groups;
	r["mirrors"] = mirrors;
	return r;
}

Room RoomFromJson(const QJsonObject &r)
{
	Room result;
	result.name = r["name"].toString().toStdString();
	for (const QJsonValue v : r["screens"].toArray()) {
		const QJsonObject o = v.toObject();
		Screen s;
		s.id = o["id"].toString().toStdString();
		if (s.id.empty())
			continue;
		s.name = o["name"].toString().toStdString();
		s.kind = Kind(std::clamp(o["kind"].toInt(), 0, 2));
		s.width = uint32_t(std::clamp(o["width"].toInt(1920), 16, 16384));
		s.height = uint32_t(std::clamp(o["height"].toInt(1080), 16, 16384));
		s.x = o["x"].toDouble(80.0);
		s.y = o["y"].toDouble(80.0);
		s.w = std::max(40.0, o["w"].toDouble(480.0));
		s.group = o["group"].toString().toStdString();
		result.screens.push_back(s);
	}
	for (const QJsonValue v : r["groups"].toArray()) {
		const QJsonObject o = v.toObject();
		Group g;
		g.id = o["id"].toString().toStdString();
		if (g.id.empty())
			continue;
		g.name = o["name"].toString().toStdString();
		g.x = o["x"].toDouble(80.0);
		g.y = o["y"].toDouble(80.0);
		g.w = std::max(40.0, o["w"].toDouble(960.0));
		result.groups.push_back(g);
	}
	for (const QJsonValue v : r["mirrors"].toArray()) {
		const QJsonObject o = v.toObject();
		Mirror m;
		m.id = o["id"].toString().toStdString();
		m.source = o["source"].toString().toStdString();
		if (m.id.empty() || m.source.empty())
			continue;
		m.x = o["x"].toDouble(120.0);
		m.y = o["y"].toDouble(120.0);
		m.w = std::max(40.0, o["w"].toDouble(360.0));
		result.mirrors.push_back(m);
	}
	return result;
}

QString ConfigPath()
{
	char *path = obs_module_config_path("simulator.json");
	const QString result = QString::fromUtf8(path ? path : "");
	bfree(path);
	return result;
}

void SaveRoom()
{
	const QString path = ConfigPath();
	if (path.isEmpty())
		return;
	QDir().mkpath(QFileInfo(path).absolutePath());
	QSaveFile f(path);
	if (f.open(QIODevice::WriteOnly)) {
		f.write(QJsonDocument(RoomToJson()).toJson());
		f.commit();
	}
}

void NotifyChanged()
{
	Tidy();
	SaveRoom();
	if (changedCallback)
		changedCallback();
}

/* ---------------------------------------------------------------- */
/* Boîtes                                                             */
/* ---------------------------------------------------------------- */

bool EditScreen(QWidget *parent, Screen &s)
{
	QDialog dialog(parent);
	dialog.setWindowTitle(Tr("MDS.SimEditTitle"));
	auto *form = new QFormLayout(&dialog);
	auto *nameEdit = new QLineEdit(QString::fromStdString(s.name), &dialog);
	form->addRow(Tr("MDS.Name"), nameEdit);
	auto *kindCombo = new QComboBox(&dialog);
	for (Kind k : {Kind::Screen, Kind::LedWall, Kind::Projector})
		kindCombo->addItem(KindName(k), int(k));
	kindCombo->setCurrentIndex(int(s.kind));
	form->addRow(Tr("MDS.SimKind"), kindCombo);
	auto *widthSpin = new QSpinBox(&dialog);
	auto *heightSpin = new QSpinBox(&dialog);
	for (QSpinBox *spin : {widthSpin, heightSpin}) {
		spin->setRange(16, 16384);
		spin->setSuffix(" px");
	}
	widthSpin->setValue(int(s.width));
	heightSpin->setValue(int(s.height));
	auto *res = new QHBoxLayout();
	res->addWidget(widthSpin);
	res->addWidget(new QLabel("×", &dialog));
	res->addWidget(heightSpin);
	form->addRow(Tr("MDS.Resolution"), res);
	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	buttons->button(QDialogButtonBox::Cancel)->setText(Tr("MDS.Cancel"));
	form->addRow(buttons);
	QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	if (dialog.exec() != QDialog::Accepted)
		return false;
	const QString name = nameEdit->text().trimmed();
	if (!name.isEmpty())
		s.name = name.toStdString();
	s.kind = Kind(kindCombo->currentData().toInt());
	s.width = uint32_t(widthSpin->value());
	s.height = uint32_t(heightSpin->value());
	return true;
}

bool EditName(QWidget *parent, std::string &name)
{
	bool ok = false;
	const QString text = QInputDialog::getText(parent, Tr("MDS.SimRename"), Tr("MDS.Name"), QLineEdit::Normal,
						   QString::fromStdString(name), &ok)
				     .trimmed();
	if (!ok || text.isEmpty())
		return false;
	name = text.toStdString();
	return true;
}

/* ---------------------------------------------------------------- */
/* Une case de la salle : un écran, un groupe d'écrans joints, ou une  */
/* copie de l'un ou de l'autre                                         */
/* ---------------------------------------------------------------- */

enum class TileKind { Screen, Group, Mirror };

/* Un écran dans la case, en unités de son canevas. */
struct Part {
	std::string screen;
	double x = 0.0, y = 0.0, w = 1920.0, h = 1080.0;
	uint32_t nativeW = 1920, nativeH = 1080;
};

/* Écrans affichés par une case, et s'ils se superposent (groupe). */
std::vector<std::string> ContentOf(TileKind kind, const std::string &id, bool &composite)
{
	composite = false;
	std::string source = id;
	if (kind == TileKind::Mirror) {
		const Mirror *m = FindMirror(id);
		if (!m)
			return {};
		source = m->source;
	}
	if (const Group *g = FindGroup(source)) {
		composite = true;
		std::vector<std::string> ids;
		for (const Screen *s : Members(g->id))
			ids.push_back(s->id);
		return ids;
	}
	if (FindScreen(source))
		return {source};
	return {};
}

/* Placement des écrans d'un groupe : si tous montrent des sorties de la
 * même destination blendée, à leur place dans son layout (les
 * recouvrements sont ceux du blending) ; sinon côte à côte. */
std::vector<Part> LayoutParts(const std::vector<std::string> &ids, bool composite, double &canvasW, double &canvasH)
{
	std::vector<Part> parts;
	for (const std::string &id : ids) {
		const Screen *s = FindScreen(id);
		if (!s)
			continue;
		Part p;
		p.screen = id;
		p.nativeW = s->width;
		p.nativeH = s->height;
		p.w = s->width;
		p.h = s->height;
		parts.push_back(p);
	}
	canvasW = 1920.0;
	canvasH = 1080.0;
	if (parts.empty())
		return parts;
	if (!composite || parts.size() == 1) {
		canvasW = parts[0].w;
		canvasH = parts[0].h;
		return parts;
	}

	bool blended = true;
	Destination *common = nullptr;
	std::vector<BlendOutput> regions;
	{
		std::lock_guard<std::mutex> lock(assignMutex);
		for (const Part &p : parts) {
			auto it = assigns.find(p.screen);
			if (it == assigns.end() || !it->second.dest || it->second.index < 0 ||
			    (common && it->second.dest != common)) {
				blended = false;
				break;
			}
			common = it->second.dest;
			const BlendConfig config = common->Blend();
			if (size_t(it->second.index) >= config.outputs.size()) {
				blended = false;
				break;
			}
			regions.push_back(config.outputs[size_t(it->second.index)]);
		}
	}

	if (blended) {
		double minX = 1e12, minY = 1e12, maxX = -1e12, maxY = -1e12;
		for (const BlendOutput &o : regions) {
			minX = std::min(minX, o.x);
			minY = std::min(minY, o.y);
			maxX = std::max(maxX, o.x + o.w);
			maxY = std::max(maxY, o.y + o.h);
		}
		for (size_t i = 0; i < parts.size(); i++) {
			parts[i].x = regions[i].x - minX;
			parts[i].y = regions[i].y - minY;
			parts[i].w = std::max(1.0, regions[i].w);
			parts[i].h = std::max(1.0, regions[i].h);
		}
		canvasW = std::max(1.0, maxX - minX);
		canvasH = std::max(1.0, maxY - minY);
		return parts;
	}

	double x = 0.0;
	double h = 0.0;
	for (Part &p : parts) {
		p.x = x;
		p.y = 0.0;
		x += p.w;
		h = std::max(h, p.h);
	}
	canvasW = x;
	canvasH = h;
	return parts;
}

class RoomView;

class RoomTile : public QFrame {
public:
	RoomTile(TileKind kind, const std::string &id, RoomView *view);
	~RoomTile() override;

	TileKind Type() const { return kind; }
	const std::string &Id() const { return id; }
	double Aspect() const { return aspect; }
	bool Geometry(double *&x, double *&y, double *&w);
	/* Textes et placement des écrans ; true si les proportions changent. */
	bool Refresh();

protected:
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void mouseDoubleClickEvent(QMouseEvent *event) override;
	void contextMenuEvent(QContextMenuEvent *event) override;

private:
	static void DrawCb(void *data, uint32_t cx, uint32_t cy);
	void Draw(uint32_t cx, uint32_t cy);
	void DrawPart(const Part &part, const Assign &a, uint32_t cx, uint32_t cy);

	TileKind kind;
	std::string id;
	RoomView *view;
	QLabel *title = nullptr;
	QLabel *status = nullptr;
	OBSQTDisplay *display = nullptr;
	double aspect = 16.0 / 9.0;

	/* Partagé avec le rendu. */
	std::mutex mutex;
	std::vector<Part> parts;
	double canvasW = 1920.0;
	double canvasH = 1080.0;
	bool composite = false;

	/* Ressources du rendu (fil graphique). */
	std::map<std::string, std::unique_ptr<BlendRenderer>> renderers;
	std::map<std::string, gs_texrender_t *> textures;

	enum class Drag { None, Move, Resize };
	Drag drag = Drag::None;
	QPointF pressGlobal;
	double startX = 0.0, startY = 0.0, startW = 0.0;
};

class RoomView : public QWidget {
public:
	explicit RoomView(QWidget *parent) : QWidget(parent)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setMinimumSize(480, 270);
	}

	void Rebuild();
	void Relayout();
	void RefreshTiles();
	double Scale() const { return scale; }

	/* Actions des menus. */
	void EditScreenOf(const std::string &screenId);
	void RemoveScreen(const std::string &screenId);
	void Duplicate(const std::string &sourceId, double x, double y, double w);
	void Join(const std::string &screenId, const std::string &target);
	void TakeOut(const std::string &screenId);
	void Separate(const std::string &groupId);
	void RenameGroup(const std::string &groupId);
	void RemoveMirror(const std::string &mirrorId);

protected:
	void paintEvent(QPaintEvent *) override;
	void resizeEvent(QResizeEvent *) override { Relayout(); }

private:
	RoomTile *Find(TileKind kind, const std::string &id);
	std::vector<RoomTile *> tiles;
	double scale = 1.0;
	QPointF origin;
};

RoomTile::RoomTile(TileKind tileKind, const std::string &tileId, RoomView *roomView)
	: QFrame(roomView),
	  kind(tileKind),
	  id(tileId),
	  view(roomView)
{
	setObjectName("simTile");
	const char *border = kind == TileKind::Group ? "#17a866" : kind == TileKind::Mirror ? "#8c92a3" : "#4a4f5a";
	setStyleSheet(QString("#simTile { background: #111317; border: 1px %1 %2; }")
			      .arg(kind == TileKind::Mirror ? "dashed" : "solid")
			      .arg(border));
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(1, 0, 1, 1);
	layout->setSpacing(0);

	auto *header = new QWidget(this);
	header->setFixedHeight(HEADER_H);
	header->setStyleSheet(kind == TileKind::Group ? "background: #1d3a2c; border: none;"
						      : "background: #262a33; border: none;");
	auto *row = new QHBoxLayout(header);
	row->setContentsMargins(6, 0, 4, 0);
	row->setSpacing(6);
	title = new QLabel(header);
	title->setStyleSheet("color: #e8e9ec; font-weight: 600; border: none;");
	status = new QLabel(header);
	status->setStyleSheet("color: #8c92a3; border: none;");
	auto *grip = new QLabel("◢", header);
	grip->setStyleSheet("color: #8c92a3; border: none;");
	row->addWidget(title);
	row->addStretch(1);
	row->addWidget(status);
	row->addWidget(grip);
	/* Les clics de l'en-tête vont à la case (déplacement, poignée). */
	for (QWidget *w : std::initializer_list<QWidget *>{header, title, status, grip})
		w->setAttribute(Qt::WA_TransparentForMouseEvents);
	layout->addWidget(header);

	display = new OBSQTDisplay(this);
	display->SetDisplayBackgroundColor(Qt::black);
	layout->addWidget(display, 1);
	connect(display, &OBSQTDisplay::DisplayCreated, this,
		[this](OBSQTDisplay *w) { obs_display_add_draw_callback(w->GetDisplay(), DrawCb, this); });

	setCursor(Qt::OpenHandCursor);
	Refresh();
}

RoomTile::~RoomTile()
{
	if (display && display->GetDisplay())
		obs_display_remove_draw_callback(display->GetDisplay(), DrawCb, this);
	renderers.clear();
	if (!textures.empty()) {
		obs_enter_graphics();
		for (auto &t : textures)
			gs_texrender_destroy(t.second);
		obs_leave_graphics();
		textures.clear();
	}
}

bool RoomTile::Geometry(double *&x, double *&y, double *&w)
{
	if (kind == TileKind::Screen) {
		if (Screen *s = FindScreen(id)) {
			x = &s->x;
			y = &s->y;
			w = &s->w;
			return true;
		}
	} else if (kind == TileKind::Group) {
		if (Group *g = FindGroup(id)) {
			x = &g->x;
			y = &g->y;
			w = &g->w;
			return true;
		}
	} else if (Mirror *m = FindMirror(id)) {
		x = &m->x;
		y = &m->y;
		w = &m->w;
		return true;
	}
	return false;
}

QString AssignText(const std::string &screenId)
{
	std::lock_guard<std::mutex> lock(assignMutex);
	auto it = assigns.find(screenId);
	if (it == assigns.end() || !it->second.dest)
		return QString();
	QString text = QString::fromStdString(it->second.dest->Name());
	if (it->second.index >= 0) {
		const BlendConfig config = it->second.dest->Blend();
		if (size_t(it->second.index) < config.outputs.size())
			text += " — " + QString::fromStdString(config.outputs[size_t(it->second.index)].name);
	}
	return text;
}

bool RoomTile::Refresh()
{
	bool isComposite = false;
	const std::vector<std::string> ids = ContentOf(kind, id, isComposite);
	double cw = 1920.0, ch = 1080.0;
	std::vector<Part> newParts = LayoutParts(ids, isComposite, cw, ch);

	/* Textes. */
	QString name, info;
	std::string source = id;
	if (kind == TileKind::Mirror) {
		if (const Mirror *m = FindMirror(id))
			source = m->source;
		name = "⧉ " + Tr("MDS.SimMirrorOf").arg(SourceName(source));
	}
	if (const Screen *s = FindScreen(source)) {
		if (kind != TileKind::Mirror)
			name = QString("%1  ·  %2×%3").arg(QString::fromStdString(s->name)).arg(s->width).arg(s->height);
		info = AssignText(s->id);
		if (info.isEmpty())
			info = Tr("MDS.SimNoSignal");
		setToolTip(QString("%1 — %2").arg(QString::fromStdString(s->name)).arg(KindName(s->kind)));
	} else if (const Group *g = FindGroup(source)) {
		if (kind != TileKind::Mirror)
			name = QString::fromStdString(g->name);
		QStringList names;
		for (const Screen *m : Members(g->id))
			names << QString::fromStdString(m->name);
		info = names.join(" + ");
		setToolTip(Tr("MDS.SimGroupTip"));
	}
	title->setText(name);
	status->setText(info);

	{
		std::lock_guard<std::mutex> lock(mutex);
		parts = std::move(newParts);
		canvasW = cw;
		canvasH = ch;
		composite = isComposite;
	}
	const double newAspect = cw / std::max(1.0, ch);
	const bool changed = std::abs(newAspect - aspect) > 1e-4;
	aspect = newAspect;
	return changed;
}

void RoomTile::DrawCb(void *data, uint32_t cx, uint32_t cy)
{
	static_cast<RoomTile *>(data)->Draw(cx, cy);
}

/* Image d'un écran, à la taille (cx, cy) : comme un projecteur sur cet
 * écran. */
void RoomTile::DrawPart(const Part &part, const Assign &a, uint32_t cx, uint32_t cy)
{
	Destination *d = a.dest;
	if (!d || !d->Attached())
		return;
	if (a.index >= 0) {
		std::unique_ptr<BlendRenderer> &r = renderers[part.screen];
		if (!r)
			r = std::make_unique<BlendRenderer>();
		r->Draw(d, size_t(a.index), cx, cy, part.nativeW, part.nativeH);
		return;
	}
	DrawFitted(d->Width(), d->Height(), cx, cy, [d](float) { d->RenderProgram(); });
}

void RoomTile::Draw(uint32_t cx, uint32_t cy)
{
	std::lock_guard<std::mutex> lock(mutex);
	std::lock_guard<std::mutex> lockAssign(assignMutex);
	if (parts.empty())
		return;

	if (!composite) {
		auto it = assigns.find(parts[0].screen);
		if (it != assigns.end())
			DrawPart(parts[0], it->second, cx, cy);
		return;
	}

	/* Groupe : chaque écran dans sa texture, puis additionnés à leur place
	 * (les recouvrements des projecteurs s'éclairent deux fois). */
	const double s = std::min(double(cx) / canvasW, double(cy) / canvasH);
	std::vector<std::pair<const Part *, gs_texture_t *>> drawn;
	for (const Part &p : parts) {
		auto it = assigns.find(p.screen);
		if (it == assigns.end() || !it->second.dest)
			continue;
		const uint32_t tw = uint32_t(std::max(16.0, std::round(p.w * s)));
		const uint32_t th = uint32_t(std::max(16.0, std::round(p.h * s)));
		gs_texrender_t *&tex = textures[p.screen];
		if (!tex)
			tex = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
		gs_texrender_reset(tex);
		if (gs_texrender_begin(tex, tw, th)) {
			struct vec4 black;
			vec4_set(&black, 0.0f, 0.0f, 0.0f, 1.0f);
			gs_clear(GS_CLEAR_COLOR, &black, 0.0f, 0);
			DrawPart(p, it->second, tw, th);
			gs_texrender_end(tex);
			if (gs_texture_t *t = gs_texrender_get_texture(tex))
				drawn.emplace_back(&p, t);
		}
	}
	if (drawn.empty())
		return;

	DrawFitted(uint32_t(std::lround(canvasW)), uint32_t(std::lround(canvasH)), cx, cy, [&](float) {
		gs_effect_t *effect = obs_get_base_effect(OBS_EFFECT_DEFAULT);
		gs_eparam_t *image = gs_effect_get_param_by_name(effect, "image");
		gs_blend_state_push();
		gs_enable_blending(true);
		gs_blend_function(GS_BLEND_ONE, GS_BLEND_ONE);
		for (const auto &[p, t] : drawn) {
			gs_matrix_push();
			gs_matrix_translate3f(float(p->x), float(p->y), 0.0f);
			gs_effect_set_texture(image, t);
			while (gs_effect_loop(effect, "Draw"))
				gs_draw_sprite(t, 0, uint32_t(std::lround(p->w)), uint32_t(std::lround(p->h)));
			gs_matrix_pop();
		}
		gs_blend_state_pop();
	});
}

void RoomTile::mousePressEvent(QMouseEvent *event)
{
	double *x = nullptr, *y = nullptr, *w = nullptr;
	if (event->button() != Qt::LeftButton || !Geometry(x, y, w)) {
		QFrame::mousePressEvent(event);
		return;
	}
	raise();
	pressGlobal = event->globalPosition();
	startX = *x;
	startY = *y;
	startW = *w;
	const QPointF p = event->position();
	const bool onGrip = (p.y() < HEADER_H && p.x() > width() - 24) ||
			    (p.x() > width() - 18 && p.y() > height() - 18);
	drag = onGrip ? Drag::Resize : Drag::Move;
	setCursor(onGrip ? Qt::SizeFDiagCursor : Qt::ClosedHandCursor);
	event->accept();
}

void RoomTile::mouseMoveEvent(QMouseEvent *event)
{
	double *x = nullptr, *y = nullptr, *w = nullptr;
	if (drag == Drag::None || !Geometry(x, y, w))
		return;
	const double scale = std::max(0.01, view->Scale());
	const QPointF delta = (event->globalPosition() - pressGlobal) / scale;
	/* Aimantation : pas de 10 unités de la salle. */
	auto snap = [](double v) {
		return std::round(v / 10.0) * 10.0;
	};
	if (drag == Drag::Move) {
		*x = std::clamp(snap(startX + delta.x()), -*w + 40.0, ROOM_W - 40.0);
		*y = std::clamp(snap(startY + delta.y()), 0.0, ROOM_H - 40.0);
	} else {
		/* La largeur suit la poignée, la hauteur suit les proportions. */
		*w = std::clamp(snap(startW + std::max(delta.x(), delta.y() * aspect)), 40.0, ROOM_W);
	}
	view->Relayout();
	event->accept();
}

void RoomTile::mouseReleaseEvent(QMouseEvent *event)
{
	if (drag != Drag::None) {
		drag = Drag::None;
		setCursor(Qt::OpenHandCursor);
		SaveRoom();
	}
	event->accept();
}

void RoomTile::mouseDoubleClickEvent(QMouseEvent *event)
{
	if (kind == TileKind::Screen)
		view->EditScreenOf(id);
	else if (kind == TileKind::Group)
		view->RenameGroup(id);
	event->accept();
}

void RoomTile::contextMenuEvent(QContextMenuEvent *event)
{
	QMenu menu(this);
	RoomView *v = view;
	const std::string tileId = id;
	double *x = nullptr, *y = nullptr, *w = nullptr;
	const bool geo = Geometry(x, y, w);
	const double nx = geo ? *x + 40.0 : 120.0;
	const double ny = geo ? *y + 40.0 : 120.0;
	const double nw = geo ? std::min(*w, 480.0) : 360.0;

	auto add = [&](QMenu *m, const QString &text, std::function<void()> fn) {
		QObject::connect(m->addAction(text), &QAction::triggered, v, std::move(fn));
	};

	if (kind == TileKind::Screen) {
		add(&menu, Tr("MDS.SimEdit"), [v, tileId]() { v->EditScreenOf(tileId); });
		add(&menu, Tr("MDS.SimDuplicate"), [v, tileId, nx, ny, nw]() { v->Duplicate(tileId, nx, ny, nw); });
		QMenu *join = menu.addMenu(Tr("MDS.SimJoin"));
		for (const Screen &s : room.screens) {
			if (s.id != tileId && s.group.empty()) {
				const std::string target = s.id;
				add(join, QString::fromStdString(s.name),
				    [v, tileId, target]() { v->Join(tileId, target); });
			}
		}
		for (const Group &g : room.groups) {
			const std::string target = g.id;
			add(join, QString::fromStdString(g.name), [v, tileId, target]() { v->Join(tileId, target); });
		}
		join->setEnabled(!join->isEmpty());
		menu.addSeparator();
		add(&menu, Tr("MDS.SimRemove"), [v, tileId]() { v->RemoveScreen(tileId); });
	} else if (kind == TileKind::Group) {
		add(&menu, Tr("MDS.SimRename"), [v, tileId]() { v->RenameGroup(tileId); });
		add(&menu, Tr("MDS.SimDuplicate"), [v, tileId, nx, ny, nw]() { v->Duplicate(tileId, nx, ny, nw); });
		QMenu *addTo = menu.addMenu(Tr("MDS.SimGroupAdd"));
		for (const Screen &s : room.screens) {
			if (s.group.empty()) {
				const std::string screenId = s.id;
				add(addTo, QString::fromStdString(s.name),
				    [v, screenId, tileId]() { v->Join(screenId, tileId); });
			}
		}
		addTo->setEnabled(!addTo->isEmpty());
		QMenu *edit = menu.addMenu(Tr("MDS.SimGroupEdit"));
		QMenu *out = menu.addMenu(Tr("MDS.SimGroupTakeOut"));
		for (const Screen *s : Members(tileId)) {
			const std::string screenId = s->id;
			add(edit, QString::fromStdString(s->name), [v, screenId]() { v->EditScreenOf(screenId); });
			add(out, QString::fromStdString(s->name), [v, screenId]() { v->TakeOut(screenId); });
		}
		menu.addSeparator();
		add(&menu, Tr("MDS.SimSeparate"), [v, tileId]() { v->Separate(tileId); });
	} else {
		add(&menu, Tr("MDS.SimRemoveMirror"), [v, tileId]() { v->RemoveMirror(tileId); });
	}
	menu.exec(event->globalPos());
}

/* ---------------------------------------------------------------- */
/* Vue salle                                                          */
/* ---------------------------------------------------------------- */

RoomTile *RoomView::Find(TileKind kind, const std::string &id)
{
	for (RoomTile *t : tiles) {
		if (t->Type() == kind && t->Id() == id)
			return t;
	}
	return nullptr;
}

void RoomView::Rebuild()
{
	Tidy();
	/* Cases voulues : écrans hors groupe, groupes, copies. */
	std::vector<std::pair<TileKind, std::string>> wanted;
	for (const Screen &s : room.screens) {
		if (s.group.empty())
			wanted.emplace_back(TileKind::Screen, s.id);
	}
	for (const Group &g : room.groups)
		wanted.emplace_back(TileKind::Group, g.id);
	for (const Mirror &m : room.mirrors)
		wanted.emplace_back(TileKind::Mirror, m.id);

	for (auto it = tiles.begin(); it != tiles.end();) {
		const bool keep = std::any_of(wanted.begin(), wanted.end(), [&](const auto &w) {
			return w.first == (*it)->Type() && w.second == (*it)->Id();
		});
		if (!keep) {
			delete *it;
			it = tiles.erase(it);
		} else {
			++it;
		}
	}
	for (const auto &[kind, id] : wanted) {
		if (!Find(kind, id)) {
			auto *tile = new RoomTile(kind, id, this);
			tiles.push_back(tile);
			tile->show();
		}
	}
	/* Copies au-dessus. */
	for (RoomTile *t : tiles) {
		if (t->Type() == TileKind::Mirror)
			t->raise();
	}
	RefreshTiles();
}

void RoomView::RefreshTiles()
{
	for (RoomTile *t : tiles)
		t->Refresh();
	Relayout();
}

void RoomView::Relayout()
{
	const double margin = 16.0;
	scale = std::max(0.05, std::min((width() - 2 * margin) / ROOM_W, (height() - 2 * margin) / ROOM_H));
	origin = QPointF((width() - ROOM_W * scale) / 2.0, (height() - ROOM_H * scale) / 2.0);
	for (RoomTile *t : tiles) {
		double *x = nullptr, *y = nullptr, *w = nullptr;
		if (!t->Geometry(x, y, w))
			continue;
		const double pw = *w * scale;
		const double ph = pw / std::max(0.01, t->Aspect()) + HEADER_H;
		t->setGeometry(int(std::lround(origin.x() + *x * scale)), int(std::lround(origin.y() + *y * scale)),
			       std::max(60, int(std::lround(pw))), int(std::lround(ph)));
	}
	update();
}

void RoomView::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.fillRect(rect(), QColor(0x1b, 0x1d, 0x22));
	const QRectF area(origin, QSizeF(ROOM_W * scale, ROOM_H * scale));
	p.fillRect(area, QColor(0x24, 0x27, 0x2e));
	p.setPen(QColor(0x2e, 0x32, 0x3b));
	for (double gx = 0; gx <= ROOM_W; gx += 120.0)
		p.drawLine(QPointF(area.left() + gx * scale, area.top()),
			   QPointF(area.left() + gx * scale, area.bottom()));
	for (double gy = 0; gy <= ROOM_H; gy += 120.0)
		p.drawLine(QPointF(area.left(), area.top() + gy * scale),
			   QPointF(area.right(), area.top() + gy * scale));
	if (room.screens.empty()) {
		p.setPen(QColor(0x8c, 0x92, 0xa3));
		p.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, Tr("MDS.SimEmpty"));
	}
}

void RoomView::EditScreenOf(const std::string &screenId)
{
	Screen *s = FindScreen(screenId);
	if (!s)
		return;
	Screen edited = *s;
	if (!EditScreen(this, edited) || !(s = FindScreen(screenId)))
		return;
	*s = edited;
	Rebuild();
	NotifyChanged();
}

void RoomView::RemoveScreen(const std::string &screenId)
{
	Screen *s = FindScreen(screenId);
	if (!s)
		return;
	if (QMessageBox::question(this, Tr("MDS.Simulator"),
				  Tr("MDS.SimRemoveConfirm").arg(QString::fromStdString(s->name))) != QMessageBox::Yes)
		return;
	{
		std::lock_guard<std::mutex> lock(assignMutex);
		assigns.erase(screenId);
	}
	room.screens.erase(std::remove_if(room.screens.begin(), room.screens.end(),
					  [&](const Screen &x) { return x.id == screenId; }),
			   room.screens.end());
	NotifyChanged();
	Rebuild();
}

void RoomView::Duplicate(const std::string &sourceId, double x, double y, double w)
{
	Mirror m;
	m.id = NewId();
	m.source = sourceId;
	m.x = x;
	m.y = y;
	m.w = w;
	room.mirrors.push_back(m);
	NotifyChanged();
	Rebuild();
}

void RoomView::Join(const std::string &screenId, const std::string &target)
{
	Screen *a = FindScreen(screenId);
	if (!a)
		return;
	if (Group *g = FindGroup(target)) {
		a->group = g->id;
	} else if (Screen *b = FindScreen(target)) {
		Group g;
		g.id = NewId();
		g.name = a->name + " + " + b->name;
		g.x = std::min(a->x, b->x);
		g.y = std::min(a->y, b->y);
		g.w = a->w + b->w;
		a->group = g.id;
		b->group = g.id;
		/* Ordre du groupe (côte à côte) : l'écran choisi puis l'autre. */
		const Screen moved = *a;
		room.screens.erase(std::remove_if(room.screens.begin(), room.screens.end(),
						  [&](const Screen &x) { return x.id == screenId; }),
				   room.screens.end());
		auto it = std::find_if(room.screens.begin(), room.screens.end(),
				       [&](const Screen &x) { return x.id == target; });
		room.screens.insert(it, moved);
		room.groups.push_back(g);
	} else {
		return;
	}
	/* Une copie de l'écran devient une copie du groupe. */
	if (const Screen *s = FindScreen(screenId)) {
		for (Mirror &m : room.mirrors) {
			if (m.source == screenId)
				m.source = s->group;
		}
	}
	NotifyChanged();
	Rebuild();
}

void RoomView::TakeOut(const std::string &screenId)
{
	Screen *s = FindScreen(screenId);
	if (!s)
		return;
	if (const Group *g = FindGroup(s->group)) {
		s->x = std::min(g->x + g->w + 20.0, ROOM_W - 200.0);
		s->y = g->y;
		s->w = std::max(120.0, g->w / 2.0);
	}
	s->group.clear();
	NotifyChanged();
	Rebuild();
}

void RoomView::Separate(const std::string &groupId)
{
	const Group *g = FindGroup(groupId);
	if (!g)
		return;
	const std::vector<Screen *> members = Members(groupId);
	double total = 0.0;
	for (const Screen *s : members)
		total += s->width;
	double x = g->x;
	for (Screen *s : members) {
		s->w = std::max(40.0, g->w * s->width / std::max(1.0, total));
		s->x = x;
		s->y = g->y;
		x += s->w + 10.0;
		s->group.clear();
	}
	room.mirrors.erase(std::remove_if(room.mirrors.begin(), room.mirrors.end(),
					  [&](const Mirror &m) { return m.source == groupId; }),
			   room.mirrors.end());
	room.groups.erase(std::remove_if(room.groups.begin(), room.groups.end(),
					 [&](const Group &x) { return x.id == groupId; }),
			  room.groups.end());
	NotifyChanged();
	Rebuild();
}

void RoomView::RenameGroup(const std::string &groupId)
{
	Group *g = FindGroup(groupId);
	if (!g)
		return;
	std::string name = g->name;
	if (!EditName(this, name) || !(g = FindGroup(groupId)))
		return;
	g->name = name;
	NotifyChanged();
	RefreshTiles();
}

void RoomView::RemoveMirror(const std::string &mirrorId)
{
	room.mirrors.erase(std::remove_if(room.mirrors.begin(), room.mirrors.end(),
					  [&](const Mirror &m) { return m.id == mirrorId; }),
			   room.mirrors.end());
	NotifyChanged();
	Rebuild();
}

/* ---------------------------------------------------------------- */
/* Fenêtre                                                            */
/* ---------------------------------------------------------------- */

class SimulatorWindow : public QWidget {
public:
	SimulatorWindow() : QWidget(nullptr, Qt::Window)
	{
		resize(1280, 780);
		auto *layout = new QVBoxLayout(this);
		layout->setContentsMargins(8, 8, 8, 8);
		layout->setSpacing(6);

		auto *bar = new QHBoxLayout();
		auto *add = new QPushButton(Tr("MDS.SimAddScreen"), this);
		auto *import = new QPushButton(Tr("MDS.SimImport"), this);
		auto *exportButton = new QPushButton(Tr("MDS.SimExport"), this);
		bar->addWidget(add);
		bar->addSpacing(12);
		bar->addWidget(import);
		bar->addWidget(exportButton);
		bar->addSpacing(12);
		auto *hint = new QLabel(Tr("MDS.SimHint"), this);
		hint->setWordWrap(true);
		hint->setStyleSheet("color: #8c92a3;");
		bar->addWidget(hint, 1);
		layout->addLayout(bar);

		view = new RoomView(this);
		layout->addWidget(view, 1);

		connect(add, &QPushButton::clicked, this, [this]() { AddScreen(); });
		connect(import, &QPushButton::clicked, this, [this]() { ImportConfig(); });
		connect(exportButton, &QPushButton::clicked, this, [this]() { ExportConfig(); });

		/* Textes et placement des groupes suivent les destinations (noms,
		 * layout du blending modifié dans son éditeur). */
		auto *timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this]() {
			if (isVisible())
				view->RefreshTiles();
		});
		timer->start(1000);

		RefreshTitle();
		view->Rebuild();
	}

	RoomView *View() const { return view; }
	void RefreshTitle() { setWindowTitle(QString("%1 — %2").arg(Tr("MDS.Simulator")).arg(RoomName())); }

	void AddScreen()
	{
		Screen s;
		s.id = NewId();
		s.name = Tr("MDS.SimScreenName").arg(room.screens.size() + 1).toStdString();
		const int n = int(room.screens.size() % 6);
		s.x = 80.0 + n * 60.0;
		s.y = 80.0 + n * 60.0;
		if (!EditScreen(this, s))
			return;
		room.screens.push_back(s);
		NotifyChanged();
		view->Rebuild();
	}

	void ExportConfig();
	void ImportConfig();

private:
	RoomView *view = nullptr;
};

QPointer<SimulatorWindow> window;

SimulatorWindow *Window(bool create)
{
	if (!window && create)
		window = new SimulatorWindow();
	return window;
}

void RefreshWindow()
{
	if (window)
		window->View()->RefreshTiles();
}

/* ---------------------------------------------------------------- */
/* Export / import (.mdssim)                                          */
/*                                                                    */
/* "MDSSIM1\n", longueur de l'en-tête JSON (64 bits, petit-boutiste),  */
/* l'en-tête JSON (salle, show, liste des médias), puis le contenu des */
/* médias à la suite, dans l'ordre de la liste.                        */
/* ---------------------------------------------------------------- */

/* Chemins de fichiers locaux cités dans le show (sources, filtres). */
void CollectFiles(const QJsonValue &value, QStringList &files)
{
	if (value.isString()) {
		const QString s = value.toString();
		if (s.size() > 3 && !files.contains(s)) {
			const QFileInfo info(s);
			if (info.isAbsolute() && info.isFile())
				files << s;
		}
	} else if (value.isArray()) {
		for (const QJsonValue v : value.toArray())
			CollectFiles(v, files);
	} else if (value.isObject()) {
		const QJsonObject o = value.toObject();
		for (auto it = o.begin(); it != o.end(); ++it)
			CollectFiles(it.value(), files);
	}
}

QJsonValue ReplacePaths(const QJsonValue &value, const std::map<QString, QString> &paths)
{
	if (value.isString()) {
		auto it = paths.find(value.toString());
		return it == paths.end() ? value : QJsonValue(it->second);
	}
	if (value.isArray()) {
		QJsonArray a;
		for (const QJsonValue v : value.toArray())
			a.append(ReplacePaths(v, paths));
		return a;
	}
	if (value.isObject()) {
		QJsonObject o = value.toObject();
		for (auto it = o.begin(); it != o.end(); ++it)
			it.value() = ReplacePaths(it.value(), paths);
		return o;
	}
	return value;
}

QString SafeFileName(QString name)
{
	static const QString bad = "\\/:*?\"<>|";
	for (QChar &c : name) {
		if (bad.contains(c) || c.unicode() < 32)
			c = '_';
	}
	name = name.trimmed();
	return name.isEmpty() ? QStringLiteral("Room") : name;
}

QString DocumentsDir()
{
	const QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
	return docs.isEmpty() ? QDir::homePath() : docs;
}

bool CopyInto(QIODevice &out, const QString &path, qint64 &copied)
{
	QFile in(path);
	if (!in.open(QIODevice::ReadOnly))
		return false;
	QByteArray buffer;
	while (!(buffer = in.read(4 << 20)).isEmpty()) {
		if (out.write(buffer) != buffer.size())
			return false;
		copied += buffer.size();
	}
	return true;
}

void SimulatorWindow::ExportConfig()
{
	const QString showName = Show::CurrentName();

	QMessageBox ask(this);
	ask.setIcon(QMessageBox::Question);
	ask.setWindowTitle(Tr("MDS.SimExportTitle"));
	ask.setText(Tr("MDS.SimExportText").arg(RoomName()).arg(room.screens.size()));
	auto *include = new QCheckBox(Tr("MDS.SimIncludeShow").arg(showName), &ask);
	include->setChecked(!showName.isEmpty());
	include->setEnabled(!showName.isEmpty());
	ask.setCheckBox(include);
	QPushButton *go = ask.addButton(Tr("MDS.SimExport"), QMessageBox::AcceptRole);
	ask.addButton(Tr("MDS.Cancel"), QMessageBox::RejectRole);
	ask.exec();
	if (ask.clickedButton() != go)
		return;
	const bool withShow = include->isChecked();

	const QString path = QFileDialog::getSaveFileName(this, Tr("MDS.SimExportTitle"),
							  DocumentsDir() + "/" + SafeFileName(RoomName()) + ".mdssim",
							  Tr("MDS.SimFilter"));
	if (path.isEmpty())
		return;

	QApplication::setOverrideCursor(Qt::WaitCursor);
	QJsonObject header;
	header["format"] = "mds-simulator";
	header["version"] = 1;
	header["room"] = RoomToJson();

	QStringList files;
	if (withShow) {
		Show::WriteToDisk();
		const QString file = Show::FilePath(showName);
		QFile f(file);
		QJsonParseError error{};
		QJsonDocument doc;
		if (f.open(QIODevice::ReadOnly))
			doc = QJsonDocument::fromJson(f.readAll(), &error);
		if (doc.isObject()) {
			const QJsonObject collection = doc.object();
			CollectFiles(collection, files);
			QJsonObject show;
			show["name"] = showName;
			show["collection"] = collection;
			header["show"] = show;
		} else {
			obs_log(LOG_WARNING, "simulator: could not read the show file %s", file.toUtf8().constData());
		}
	}

	QJsonArray media;
	qint64 total = 0;
	for (int i = 0; i < files.size(); i++) {
		const QFileInfo info(files[i]);
		QJsonObject m;
		m["path"] = files[i];
		m["file"] = QString("%1_%2").arg(i + 1, 3, 10, QChar('0')).arg(info.fileName());
		m["size"] = double(info.size());
		total += info.size();
		media.append(m);
	}
	header["media"] = media;

	QSaveFile out(path);
	bool ok = out.open(QIODevice::WriteOnly);
	if (ok) {
		const QByteArray json = QJsonDocument(header).toJson(QJsonDocument::Compact);
		const quint64 length = qToLittleEndian<quint64>(quint64(json.size()));
		ok = out.write(MAGIC, 8) == 8 &&
		     out.write(reinterpret_cast<const char *>(&length), sizeof(length)) == qint64(sizeof(length)) &&
		     out.write(json) == json.size();
		qint64 copied = 0;
		for (int i = 0; ok && i < files.size(); i++) {
			const qint64 before = copied;
			ok = CopyInto(out, files[i], copied) && copied - before == QFileInfo(files[i]).size();
		}
		ok = ok && out.commit();
	}
	QApplication::restoreOverrideCursor();

	if (!ok) {
		QMessageBox::warning(this, Tr("MDS.SimExportTitle"), Tr("MDS.SimExportFailed"));
		return;
	}
	QMessageBox::information(this, Tr("MDS.SimExportTitle"),
				 Tr("MDS.SimExported")
					 .arg(QDir::toNativeSeparators(path))
					 .arg(files.size())
					 .arg(double(total) / (1024.0 * 1024.0), 0, 'f', 1));
}

void SimulatorWindow::ImportConfig()
{
	const QString path =
		QFileDialog::getOpenFileName(this, Tr("MDS.SimImportTitle"), DocumentsDir(), Tr("MDS.SimFilter"));
	if (path.isEmpty())
		return;

	QFile in(path);
	QJsonObject header;
	qint64 dataStart = 0;
	if (in.open(QIODevice::ReadOnly) && in.read(8) == QByteArray(MAGIC, 8)) {
		quint64 length = 0;
		if (in.read(reinterpret_cast<char *>(&length), sizeof(length)) == qint64(sizeof(length))) {
			length = qFromLittleEndian<quint64>(length);
			if (length > 0 && length < (512ull << 20)) {
				const QJsonDocument doc = QJsonDocument::fromJson(in.read(qint64(length)));
				if (doc.isObject() && doc.object()["format"].toString() == "mds-simulator")
					header = doc.object();
				dataStart = in.pos();
			}
		}
	}
	if (header.isEmpty()) {
		QMessageBox::warning(this, Tr("MDS.SimImportTitle"), Tr("MDS.SimBadFile"));
		return;
	}

	const Room imported = RoomFromJson(header["room"].toObject());
	const QJsonObject show = header["show"].toObject();
	const QJsonArray media = header["media"].toArray();
	const bool hasShow = show["collection"].isObject();

	QString text =
		Tr("MDS.SimImportConfirm")
			.arg(imported.name.empty() ? Tr("MDS.SimRoomName") : QString::fromStdString(imported.name))
			.arg(imported.screens.size());
	if (hasShow)
		text += "\n\n" + Tr("MDS.SimImportShow").arg(show["name"].toString()).arg(media.size());
	QMessageBox confirm(this);
	confirm.setIcon(QMessageBox::Question);
	confirm.setWindowTitle(Tr("MDS.SimImportTitle"));
	confirm.setText(text);
	QPushButton *go = confirm.addButton(Tr("MDS.SimImportButton"), QMessageBox::AcceptRole);
	confirm.addButton(Tr("MDS.Cancel"), QMessageBox::RejectRole);
	confirm.exec();
	if (confirm.clickedButton() != go)
		return;

	/* Le show actuel est enregistré avant d'en charger un autre. */
	if (hasShow && Show::IsDirty()) {
		QMessageBox save(this);
		save.setIcon(QMessageBox::Question);
		save.setWindowTitle(Tr("MDS.SimImportTitle"));
		save.setText(Tr("MDS.SimSaveFirst").arg(Show::CurrentName()));
		QPushButton *yes = save.addButton(Tr("MDS.ShowSaveButton"), QMessageBox::AcceptRole);
		save.addButton(Tr("MDS.Cancel"), QMessageBox::RejectRole);
		save.exec();
		if (save.clickedButton() != yes)
			return;
		Show::Save();
	}

	QApplication::setOverrideCursor(Qt::WaitCursor);

	/* La salle. */
	CloseOutputs(nullptr);
	room = imported;
	view->Rebuild();
	RefreshTitle();
	NotifyChanged();

	if (!hasShow) {
		QApplication::restoreOverrideCursor();
		return;
	}

	/* Les médias, dans Documents/MDS Simulator/<salle>/. */
	const QString folder = DocumentsDir() + "/MDS Simulator/" + SafeFileName(RoomName());
	QDir().mkpath(folder);
	std::map<QString, QString> paths;
	in.seek(dataStart);
	bool ok = true;
	for (const QJsonValue v : media) {
		const QJsonObject m = v.toObject();
		qint64 left = qint64(m["size"].toDouble());
		const QString target = folder + "/" + SafeFileName(m["file"].toString());
		QSaveFile out(target);
		ok = out.open(QIODevice::WriteOnly);
		while (ok && left > 0) {
			const QByteArray chunk = in.read(std::min<qint64>(left, 4 << 20));
			ok = !chunk.isEmpty() && out.write(chunk) == chunk.size();
			left -= chunk.size();
		}
		ok = ok && out.commit();
		if (!ok)
			break;
		paths[m["path"].toString()] = QDir::fromNativeSeparators(target);
	}

	/* Le show : une nouvelle collection de scènes, puis chargée. */
	QJsonObject collection = ReplacePaths(show["collection"], paths).toObject();
	const QStringList existing = Show::Names();
	const QString base = show["name"].toString().isEmpty() ? RoomName() : show["name"].toString();
	QString name = base;
	for (int n = 2; existing.contains(name, Qt::CaseInsensitive); n++)
		name = QString("%1 (%2)").arg(base).arg(n);

	const QString previous = Show::CurrentName();
	if (ok)
		ok = obs_frontend_add_scene_collection(name.toUtf8().constData());
	if (ok) {
		/* OBS a créé la collection (vide) et l'a chargée : on revient à
		 * l'ancienne (OBS enregistre la nouvelle, vide), on remplace son
		 * fichier, puis on la charge. */
		obs_frontend_set_current_scene_collection(previous.toUtf8().constData());
		const QString file = Show::FilePath(name);
		collection["name"] = name;
		QSaveFile f(file);
		ok = !file.isEmpty() && f.open(QIODevice::WriteOnly) &&
		     f.write(QJsonDocument(collection).toJson()) > 0 && f.commit();
		if (ok)
			obs_frontend_set_current_scene_collection(name.toUtf8().constData());
	}
	QApplication::restoreOverrideCursor();

	if (!ok) {
		QMessageBox::warning(this, Tr("MDS.SimImportTitle"), Tr("MDS.SimImportFailed"));
		return;
	}
	QMessageBox::information(this, Tr("MDS.SimImportTitle"),
				 Tr("MDS.SimImported").arg(name).arg(QDir::toNativeSeparators(folder)));
}

} // namespace

/* ------------------------------------------------------------------ */
/* API                                                                  */
/* ------------------------------------------------------------------ */

bool IsSimScreen(const std::string &key)
{
	return key.rfind(PREFIX, 0) == 0;
}

bool Find(const std::string &key, ScreenInfo &info)
{
	if (!IsSimScreen(key))
		return false;
	const Screen *s = FindScreen(key.substr(std::string(PREFIX).size()));
	if (!s)
		return false;
	info.key = key;
	info.name = s->name;
	info.kind = s->kind;
	info.width = s->width;
	info.height = s->height;
	return true;
}

std::vector<ScreenInfo> Screens()
{
	std::vector<ScreenInfo> list;
	for (const Screen &s : room.screens) {
		ScreenInfo info;
		Find(KeyOf(s), info);
		list.push_back(info);
	}
	return list;
}

QString Label(const ScreenInfo &info)
{
	return Tr("MDS.SimLabel").arg(QString::fromStdString(info.name)).arg(info.width).arg(info.height);
}

void ShowWindow(QWidget *)
{
	SimulatorWindow *w = Window(true);
	if (w->isMinimized())
		w->showNormal();
	else
		w->show();
	w->raise();
	w->activateWindow();
}

void OpenOutput(Destination *dest, int outputIndex, const std::string &key)
{
	if (!dest || !IsSimScreen(key))
		return;
	const std::string id = key.substr(std::string(PREFIX).size());
	if (!FindScreen(id))
		return;
	{
		/* Un seul contenu par écran virtuel : il remplace le précédent. */
		std::lock_guard<std::mutex> lock(assignMutex);
		assigns[id] = Assign{dest, outputIndex};
	}
	SimulatorWindow *w = Window(true);
	w->View()->RefreshTiles();
	if (!w->isVisible())
		ShowWindow();
}

void CloseOutputs(Destination *dest)
{
	{
		std::lock_guard<std::mutex> lock(assignMutex);
		for (auto it = assigns.begin(); it != assigns.end();) {
			if (!dest || it->second.dest == dest)
				it = assigns.erase(it);
			else
				++it;
		}
	}
	RefreshWindow();
}

bool HasOutput(Destination *dest)
{
	std::lock_guard<std::mutex> lock(assignMutex);
	for (const auto &a : assigns) {
		if (a.second.dest && (!dest || a.second.dest == dest))
			return true;
	}
	return false;
}

void SetChangedCallback(std::function<void()> callback)
{
	changedCallback = std::move(callback);
}

void Load()
{
	QFile f(ConfigPath());
	if (f.open(QIODevice::ReadOnly)) {
		const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
		if (doc.isObject())
			room = RoomFromJson(doc.object());
	}
	Tidy();
}

void Shutdown()
{
	changedCallback = nullptr;
	{
		std::lock_guard<std::mutex> lock(assignMutex);
		assigns.clear();
	}
	if (window)
		delete window;
}

} // namespace Simulator
