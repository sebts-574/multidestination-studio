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
#include "macos-window.hpp"
#include "manager.hpp"
#include "qt-display.hpp"
#include "render-helpers.hpp"
#include "show-folder.hpp"
#include "text.hpp"
#include "theme.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <plugin-support.h>

#include <QCheckBox>
#include <QCloseEvent>
#include <QComboBox>
#include <QContextMenuEvent>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QFileDialog>
#include <QFormLayout>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QScreen>
#include <QTimer>
#include <QToolButton>
#include <QUuid>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

namespace Simulator {

namespace {

/* Taille du layout (la salle), en unités de la salle ; enregistrée avec le
 * show et dans les fichiers .mdslayout. 1920 × 1080 par défaut. */
constexpr double DEFAULT_ROOM_W = 1920.0;
constexpr double DEFAULT_ROOM_H = 1080.0;
constexpr double MIN_ROOM = 120.0;
constexpr double MAX_ROOM = 16384.0;
double roomW = DEFAULT_ROOM_W;
double roomH = DEFAULT_ROOM_H;
constexpr int HEADER_H = 22;
/* Bord autour d'un layer : c'est là que sont les poignées de taille. */
constexpr int HANDLE = 7;
/* Côtés saisis pour changer la taille. */
enum Edge { EDGE_L = 1, EDGE_R = 2, EDGE_T = 4, EDGE_B = 8 };
constexpr const char *SAVE_KEY = "sim_layout";

/* Un layer : une destination montrée en direct à une place de la salle. */
struct Layer {
	std::string id;
	std::string name;
	std::string destination; /* id de la destination ("" : aucune) */
	double x = 80.0;
	double y = 80.0;
	double w = 640.0; /* largeur dans la salle ; la hauteur suit les proportions */
};

std::vector<Layer> layers;

/* false (par défaut) : chaque layer montre le programme interne de sa
 * destination, sans blending visible. true : une destination blendée montre
 * ses sorties à leur place, recouvrements et dégradés compris. */
bool showBlending = false;

Layer *FindLayer(const std::string &id)
{
	for (Layer &l : layers) {
		if (l.id == id)
			return &l;
	}
	return nullptr;
}

std::string NewId()
{
	return QUuid::createUuid().toString(QUuid::WithoutBraces).left(8).toStdString();
}

Destination *DestinationById(const std::string &id)
{
	if (id.empty() || !Manager::Get().Ready())
		return nullptr;
	for (Destination *d : Manager::Get().Destinations()) {
		if (d->Id() == id)
			return d;
	}
	return nullptr;
}

QString DestinationLabel(Destination *d)
{
	if (!d)
		return Tr("MDS.SimNoDestination");
	return d->IsMain() ? Tr("MDS.SimMainDestination") : QString::fromStdString(d->Name());
}

QJsonObject LayersToJson(bool byName)
{
	QJsonArray list;
	for (const Layer &l : layers) {
		QJsonObject o;
		o["id"] = QString::fromStdString(l.id);
		o["name"] = QString::fromStdString(l.name);
		if (byName) {
			Destination *d = DestinationById(l.destination);
			o["destination_name"] = d ? (d->IsMain() ? QString("main") : QString::fromStdString(d->Name()))
						  : QString();
		} else {
			o["destination"] = QString::fromStdString(l.destination);
		}
		o["x"] = l.x;
		o["y"] = l.y;
		o["w"] = l.w;
		list.append(o);
	}
	QJsonObject root;
	root["layers"] = list;
	root["width"] = roomW;
	root["height"] = roomH;
	return root;
}

/* Taille du layout d'un fichier ou d'un show (1920 × 1080 s'il n'en a pas). */
void RoomSizeFromJson(const QJsonObject &root)
{
	roomW = std::clamp(root["width"].toDouble(DEFAULT_ROOM_W), MIN_ROOM, MAX_ROOM);
	roomH = std::clamp(root["height"].toDouble(DEFAULT_ROOM_H), MIN_ROOM, MAX_ROOM);
}

std::vector<Layer> LayersFromJson(const QJsonObject &root, bool byName)
{
	std::vector<Layer> result;
	for (const QJsonValue v : root["layers"].toArray()) {
		const QJsonObject o = v.toObject();
		Layer l;
		l.id = o["id"].toString().toStdString();
		if (l.id.empty())
			l.id = NewId();
		l.name = o["name"].toString().toStdString();
		if (byName) {
			const QString name = o["destination_name"].toString();
			if (Manager::Get().Ready()) {
				for (Destination *d : Manager::Get().Destinations()) {
					if ((name == "main" && d->IsMain()) ||
					    (!d->IsMain() && QString::fromStdString(d->Name()) == name)) {
						l.destination = d->Id();
						break;
					}
				}
			}
		} else {
			l.destination = o["destination"].toString().toStdString();
		}
		l.x = o["x"].toDouble(80.0);
		l.y = o["y"].toDouble(80.0);
		l.w = std::max(40.0, o["w"].toDouble(640.0));
		result.push_back(l);
	}
	return result;
}

/* Le layout fait partie du show : OBS l'enregistre avec la collection, et
 * la question « Enregistrer le show ? » le voit. */
void MarkChanged()
{
	obs_frontend_save();
}

/* ---------------------------------------------------------------- */
/* Boîte d'un layer                                                   */
/* ---------------------------------------------------------------- */

/* aspect : proportions du layer (largeur / hauteur de l'image). */
bool EditLayer(QWidget *parent, Layer &l, bool creating, double aspect = 16.0 / 9.0)
{
	aspect = std::max(0.01, aspect);
	QDialog dialog(parent);
	Theme::Apply(&dialog);
	dialog.setWindowTitle(creating ? Tr("MDS.SimAddLayer") : Tr("MDS.SimEditLayer"));
	auto *form = new QFormLayout(&dialog);
	auto *nameEdit = new QLineEdit(QString::fromStdString(l.name), &dialog);
	form->addRow(Tr("MDS.Name"), nameEdit);
	auto *destCombo = new QComboBox(&dialog);
	destCombo->addItem(Tr("MDS.SimNoDestination"), QString());
	if (Manager::Get().Ready()) {
		for (Destination *d : Manager::Get().Destinations()) {
			destCombo->addItem(
				QString("%1  (%2×%3)").arg(DestinationLabel(d)).arg(d->Width()).arg(d->Height()),
				QString::fromStdString(d->Id()));
			if (d->Id() == l.destination)
				destCombo->setCurrentIndex(destCombo->count() - 1);
		}
	}
	form->addRow(Tr("MDS.SimLayerDestination"), destCombo);
	auto *hint = new QLabel(Tr("MDS.SimLayerHint"), &dialog);
	hint->setWordWrap(true);
	form->addRow(hint);

	/* Taille et place en chiffres, dans la grille de la salle (1920 × 1080),
	 * pour donner la même taille à plusieurs layers. La hauteur suit les
	 * proportions. */
	auto spin = [&](int min, int max, double value) {
		auto *s = new QSpinBox(&dialog);
		s->setRange(min, max);
		s->setValue(int(std::lround(value)));
		return s;
	};
	auto *widthSpin = spin(40, int(roomW), l.w);
	auto *heightSpin = spin(1, int(roomH), l.w / aspect);
	auto *xSpin = spin(-int(roomW), int(roomW), l.x);
	auto *ySpin = spin(0, int(roomH), l.y);
	auto *sizeRow = new QHBoxLayout();
	sizeRow->addWidget(widthSpin);
	sizeRow->addWidget(new QLabel("×", &dialog));
	sizeRow->addWidget(heightSpin);
	sizeRow->addStretch(1);
	form->addRow(Tr("MDS.SimSize"), sizeRow);
	auto *posRow = new QHBoxLayout();
	posRow->addWidget(new QLabel("X", &dialog));
	posRow->addWidget(xSpin);
	posRow->addWidget(new QLabel("Y", &dialog));
	posRow->addWidget(ySpin);
	posRow->addStretch(1);
	form->addRow(Tr("MDS.SimPosition"), posRow);
	auto *sizeHint = new QLabel(Tr("MDS.SimSizeHint"), &dialog);
	sizeHint->setWordWrap(true);
	form->addRow(sizeHint);
	QObject::connect(widthSpin, &QSpinBox::valueChanged, &dialog, [=](int w) {
		const QSignalBlocker block(heightSpin);
		heightSpin->setValue(int(std::lround(w / aspect)));
	});
	QObject::connect(heightSpin, &QSpinBox::valueChanged, &dialog, [=](int h) {
		const QSignalBlocker block(widthSpin);
		widthSpin->setValue(int(std::lround(h * aspect)));
	});

	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	buttons->button(QDialogButtonBox::Cancel)->setText(Tr("MDS.Cancel"));
	form->addRow(buttons);
	QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	if (dialog.exec() != QDialog::Accepted)
		return false;
	l.destination = destCombo->currentData().toString().toStdString();
	l.w = widthSpin->value();
	l.x = xSpin->value();
	l.y = ySpin->value();
	QString name = nameEdit->text().trimmed();
	if (name.isEmpty())
		name = DestinationLabel(DestinationById(l.destination));
	l.name = name.toStdString();
	return true;
}

/* ---------------------------------------------------------------- */
/* Une case de la salle                                               */
/* ---------------------------------------------------------------- */

/* Une sortie d'une destination blendée, à sa place dans le layout. */
struct Part {
	size_t index = 0;
	double x = 0.0, y = 0.0, w = 1.0, h = 1.0;
};

class RoomView;

class LayerTile : public QFrame {
public:
	LayerTile(const std::string &id, RoomView *view);
	~LayerTile() override;

	const std::string &Id() const { return id; }
	double Aspect() const { return aspect; }
	/* Live : seulement l'image et un fin contour (ni en-tête ni poignées). */
	void ApplyLive();
	/* Destination et placement des sorties ; true si les proportions
	 * changent. */
	bool Refresh();
	/* La destination va disparaître : plus de rendu (nullptr : toutes). */
	void Forget(Destination *d);

protected:
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void mouseDoubleClickEvent(QMouseEvent *event) override;
	void contextMenuEvent(QContextMenuEvent *event) override;
	void paintEvent(QPaintEvent *event) override;
	void leaveEvent(QEvent *event) override;

private:
	/* Poignée sous le pointeur (combinaison de Edge, 0 : aucune). */
	int EdgesAt(const QPointF &p) const;
	void UpdateCursor(int edges);
	static void DrawCb(void *data, uint32_t cx, uint32_t cy);
	void Draw(uint32_t cx, uint32_t cy);

	std::string id;
	RoomView *view;
	QWidget *header = nullptr;
	QLabel *title = nullptr;
	QLabel *status = nullptr;
	OBSQTDisplay *display = nullptr;
	double aspect = 16.0 / 9.0;

	/* Partagé avec le rendu. */
	std::mutex mutex;
	Destination *dest = nullptr;
	std::vector<Part> parts; /* vide : destination sans blending */
	double canvasW = 1920.0;
	double canvasH = 1080.0;

	/* Ressources du rendu (fil graphique). */
	std::map<size_t, std::unique_ptr<BlendRenderer>> renderers;
	std::map<size_t, gs_texrender_t *> textures;

	enum class Drag { None, Move, Resize };
	Drag drag = Drag::None;
	QPointF pressGlobal;
	double startX = 0.0, startY = 0.0, startW = 0.0;
	int edges = 0;
	int hover = 0;
};

class RoomView : public QWidget {
public:
	explicit RoomView(QWidget *parent) : QWidget(parent)
	{
		setAttribute(Qt::WA_OpaquePaintEvent);
		setMinimumSize(320, 180);
		setMouseTracking(true);
	}

	void Rebuild();
	void Relayout();
	void RefreshTiles();
	void Forget(Destination *d);
	double Scale() const { return scale; }
	/* Vue live (Show on screen) : layers verrouillés, ni en-tête ni
	 * poignées ; on les règle dans la fenêtre du Simulator. */
	void SetLive(bool on);
	bool Live() const { return live; }

	void EditLayerOf(const std::string &layerId);
	void RemoveLayer(const std::string &layerId);
	void DuplicateLayer(const std::string &layerId);
	void SetDestination(const std::string &layerId, const std::string &destId);
	/* Nouvelle taille du layout. Les layers qui dépasseraient sont
	 * ramenés juste assez pour y rester (leurs tailles ne changent pas). */
	void SetRoomSize(double w, double h);

protected:
	void paintEvent(QPaintEvent *) override;
	void resizeEvent(QResizeEvent *) override { Relayout(); }
	/* Poignées du layout (bord droit, bord bas, coin), juste à l'extérieur. */
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void leaveEvent(QEvent *) override;

private:
	int RoomEdgesAt(const QPointF &pos) const;
	QRectF RoomHandle(int edges) const;
	void FitLayers();

	std::vector<LayerTile *> tiles;
	double scale = 1.0;
	bool live = false;
	QPointF origin;
	int roomHover = 0;
	int roomDrag = 0;
	QPointF roomPress;
	double roomStartW = 0.0, roomStartH = 0.0;
};

LayerTile::LayerTile(const std::string &layerId, RoomView *roomView) : QFrame(roomView), id(layerId), view(roomView)
{
	/* Case native : l'image (fenêtre native d'OBS) est placée par rapport
	 * à elle et suit donc la case quand on la déplace. */
	setAttribute(Qt::WA_NativeWindow);
	setAttribute(Qt::WA_DontCreateNativeAncestors);
	setObjectName("simLayer");
	Theme::Style(this, "#simLayer { background: #111317; border: 1px solid #4a4f5a; }");
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(HANDLE, HANDLE, HANDLE, HANDLE);
	layout->setSpacing(0);

	header = new QWidget(this);
	header->setFixedHeight(HEADER_H);
	Theme::Style(header, "background: #262a33; border: none;");
	auto *row = new QHBoxLayout(header);
	row->setContentsMargins(6, 0, 4, 0);
	row->setSpacing(6);
	title = new QLabel(header);
	Theme::Style(title, "color: #e8e9ec; font-weight: 600; border: none;");
	status = new QLabel(header);
	Theme::Style(status, "color: #8c92a3; border: none;");
	row->addWidget(title);
	row->addStretch(1);
	row->addWidget(status);
	/* Les clics de l'en-tête vont à la case (déplacement). */
	for (QWidget *w : std::initializer_list<QWidget *>{header, title, status})
		w->setAttribute(Qt::WA_TransparentForMouseEvents);
	layout->addWidget(header);

	display = new OBSQTDisplay(this);
	display->SetDisplayBackgroundColor(Qt::black);
	layout->addWidget(display, 1);
	connect(display, &OBSQTDisplay::DisplayCreated, this,
		[this](OBSQTDisplay *w) { obs_display_add_draw_callback(w->GetDisplay(), DrawCb, this); });

	setMouseTracking(true);
	ApplyLive();
	Refresh();
}

LayerTile::~LayerTile()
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

bool LayerTile::Refresh()
{
	const Layer *l = FindLayer(id);
	Destination *d = l ? DestinationById(l->destination) : nullptr;

	std::vector<Part> newParts;
	double cw = d ? double(std::max<uint32_t>(1, d->Width())) : 1920.0;
	double ch = d ? double(std::max<uint32_t>(1, d->Height())) : 1080.0;
	size_t blendedOutputs = 0;
	if (d && d->IsBlended()) {
		/* Destination blendée : ses sorties à leur place dans le layout ;
		 * leurs recouvrements s'additionnent comme sur l'écran (seulement
		 * avec l'option d'affichage du blending). */
		const BlendConfig config = d->Blend();
		double minX = 1e12, minY = 1e12, maxX = -1e12, maxY = -1e12;
		for (size_t i = 0; i < config.outputs.size(); i++) {
			const BlendOutput &o = config.outputs[i];
			if (!o.placed || o.w < 1.0 || o.h < 1.0)
				continue;
			Part p;
			p.index = i;
			p.x = o.x;
			p.y = o.y;
			p.w = o.w;
			p.h = o.h;
			newParts.push_back(p);
			minX = std::min(minX, o.x);
			minY = std::min(minY, o.y);
			maxX = std::max(maxX, o.x + o.w);
			maxY = std::max(maxY, o.y + o.h);
		}
		if (!newParts.empty()) {
			for (Part &p : newParts) {
				p.x -= minX;
				p.y -= minY;
			}
			cw = std::max(1.0, maxX - minX);
			ch = std::max(1.0, maxY - minY);
		}
		blendedOutputs = newParts.size();
		if (!showBlending) {
			/* Programme interne de la destination, à sa résolution. */
			newParts.clear();
			cw = double(std::max<uint32_t>(1, d->Width()));
			ch = double(std::max<uint32_t>(1, d->Height()));
		}
	}

	title->setText(l ? QString::fromStdString(l->name) : QString());
	if (d) {
		QString info = QString("%1 · %2×%3").arg(DestinationLabel(d)).arg(int(cw)).arg(int(ch));
		if (blendedOutputs > 0)
			info += " · " + Tr("MDS.SimBlended").arg(blendedOutputs);
		status->setText(info);
	} else {
		status->setText(Tr("MDS.SimNoDestination"));
	}

	{
		std::lock_guard<std::mutex> lock(mutex);
		dest = d;
		parts = std::move(newParts);
		canvasW = cw;
		canvasH = ch;
	}
	const double newAspect = cw / ch;
	const bool changed = std::abs(newAspect - aspect) > 1e-4;
	aspect = newAspect;
	return changed;
}

void LayerTile::Forget(Destination *d)
{
	std::lock_guard<std::mutex> lock(mutex);
	if (!d || dest == d) {
		dest = nullptr;
		parts.clear();
	}
}

void LayerTile::DrawCb(void *data, uint32_t cx, uint32_t cy)
{
	static_cast<LayerTile *>(data)->Draw(cx, cy);
}

void LayerTile::Draw(uint32_t cx, uint32_t cy)
{
	std::lock_guard<std::mutex> lock(mutex);
	Destination *d = dest;
	if (!d || !d->Attached())
		return;

	if (parts.empty()) {
		DrawFitted(d->Width(), d->Height(), cx, cy, [d](float) { d->RenderProgram(); });
		return;
	}

	/* Chaque sortie dans sa texture, puis additionnées à leur place. */
	const double s = std::min(double(cx) / canvasW, double(cy) / canvasH);
	std::vector<std::pair<const Part *, gs_texture_t *>> drawn;
	for (const Part &p : parts) {
		const uint32_t tw = uint32_t(std::max(16.0, std::round(p.w * s)));
		const uint32_t th = uint32_t(std::max(16.0, std::round(p.h * s)));
		gs_texrender_t *&tex = textures[p.index];
		if (!tex)
			tex = gs_texrender_create(GS_RGBA, GS_ZS_NONE);
		std::unique_ptr<BlendRenderer> &r = renderers[p.index];
		if (!r)
			r = std::make_unique<BlendRenderer>();
		gs_texrender_reset(tex);
		if (gs_texrender_begin(tex, tw, th)) {
			struct vec4 black;
			vec4_set(&black, 0.0f, 0.0f, 0.0f, 1.0f);
			gs_clear(GS_CLEAR_COLOR, &black, 0.0f, 0);
			r->Draw(d, p.index, tw, th, uint32_t(std::lround(p.w)), uint32_t(std::lround(p.h)));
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
		for (const auto &entry : drawn) {
			const Part *p = entry.first;
			gs_texture_t *t = entry.second;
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

int LayerTile::EdgesAt(const QPointF &p) const
{
	const double band = HANDLE + 2.0;
	const double corner = 18.0;
	int e = 0;
	if (p.x() < band)
		e |= EDGE_L;
	else if (p.x() > width() - band)
		e |= EDGE_R;
	if (p.y() < band)
		e |= EDGE_T;
	else if (p.y() > height() - band)
		e |= EDGE_B;
	/* Près d'un coin, sur un bord : la poignée du coin. */
	if ((e & (EDGE_L | EDGE_R)) && !(e & (EDGE_T | EDGE_B))) {
		if (p.y() < corner)
			e |= EDGE_T;
		else if (p.y() > height() - corner)
			e |= EDGE_B;
	} else if ((e & (EDGE_T | EDGE_B)) && !(e & (EDGE_L | EDGE_R))) {
		if (p.x() < corner)
			e |= EDGE_L;
		else if (p.x() > width() - corner)
			e |= EDGE_R;
	}
	return e;
}

void LayerTile::UpdateCursor(int e)
{
	if (e == (EDGE_L | EDGE_T) || e == (EDGE_R | EDGE_B))
		setCursor(Qt::SizeFDiagCursor);
	else if (e == (EDGE_R | EDGE_T) || e == (EDGE_L | EDGE_B))
		setCursor(Qt::SizeBDiagCursor);
	else if (e & (EDGE_L | EDGE_R))
		setCursor(Qt::SizeHorCursor);
	else if (e & (EDGE_T | EDGE_B))
		setCursor(Qt::SizeVerCursor);
	else
		setCursor(drag == Drag::Move ? Qt::ClosedHandCursor : Qt::OpenHandCursor);
}

void LayerTile::mousePressEvent(QMouseEvent *event)
{
	if (view->Live()) {
		event->accept();
		return;
	}
	const Layer *l = FindLayer(id);
	if (event->button() != Qt::LeftButton || !l) {
		QFrame::mousePressEvent(event);
		return;
	}
	raise();
	pressGlobal = event->globalPosition();
	startX = l->x;
	startY = l->y;
	startW = l->w;
	edges = EdgesAt(event->position());
	drag = edges ? Drag::Resize : Drag::Move;
	UpdateCursor(edges);
	event->accept();
}

void LayerTile::mouseMoveEvent(QMouseEvent *event)
{
	if (view->Live())
		return;
	if (drag == Drag::None) {
		const int e = EdgesAt(event->position());
		if (e != hover) {
			hover = e;
			UpdateCursor(e);
			update();
		}
		return;
	}
	Layer *l = FindLayer(id);
	if (!l)
		return;
	const double scale = std::max(0.01, view->Scale());
	const QPointF delta = (event->globalPosition() - pressGlobal) / scale;
	/* Aimantation : pas de 10 unités de la salle. */
	auto snap = [](double v) {
		return std::round(v / 10.0) * 10.0;
	};
	if (drag == Drag::Move) {
		l->x = std::clamp(snap(startX + delta.x()), -l->w + 40.0, roomW - 40.0);
		l->y = std::clamp(snap(startY + delta.y()), 0.0, roomH - 40.0);
	} else {
		/* Les proportions sont gardées : la largeur suit la poignée (un bord
		 * haut ou bas change la hauteur, et donc la largeur), le côté ou le
		 * coin opposé reste en place ; un bord seul garde le centre de
		 * l'autre direction. */
		const double a = std::max(0.01, aspect);
		double dw = 0.0;
		const double fromX = (edges & EDGE_R) ? delta.x() : (edges & EDGE_L) ? -delta.x() : 0.0;
		const double fromY = (edges & EDGE_B) ? delta.y() * a : (edges & EDGE_T) ? -delta.y() * a : 0.0;
		if ((edges & (EDGE_L | EDGE_R)) && (edges & (EDGE_T | EDGE_B)))
			dw = std::abs(fromX) >= std::abs(fromY) ? fromX : fromY;
		else
			dw = (edges & (EDGE_L | EDGE_R)) ? fromX : fromY;
		const double maxW = std::max(40.0, std::min(roomW, (roomH - HEADER_H) * a));
		const double w = std::clamp(snap(startW + dw), 40.0, maxW);
		const double startH = startW / a;
		const double h = w / a;
		if (edges & EDGE_L)
			l->x = startX + startW - w;
		else if (edges & EDGE_R)
			l->x = startX;
		else
			l->x = startX + (startW - w) / 2.0;
		if (edges & EDGE_T)
			l->y = startY + startH - h;
		else if (edges & EDGE_B)
			l->y = startY;
		else
			l->y = startY + (startH - h) / 2.0;
		l->y = std::max(0.0, l->y);
		l->w = w;
	}
	view->Relayout();
	event->accept();
}

void LayerTile::mouseReleaseEvent(QMouseEvent *event)
{
	if (drag != Drag::None) {
		drag = Drag::None;
		edges = 0;
		UpdateCursor(EdgesAt(event->position()));
		MarkChanged();
	}
	event->accept();
}

void LayerTile::leaveEvent(QEvent *event)
{
	if (hover && drag == Drag::None) {
		hover = 0;
		update();
	}
	QFrame::leaveEvent(event);
}

void LayerTile::paintEvent(QPaintEvent *event)
{
	QFrame::paintEvent(event);
	if (view->Live())
		return;
	/* Huit poignées : les coins et le milieu de chaque côté. */
	QPainter p(this);
	const double s = HANDLE - 1.0;
	const double x0 = 0.5, x1 = (width() - s) / 2.0, x2 = width() - s - 0.5;
	const double y0 = 0.5, y1 = (height() - s) / 2.0, y2 = height() - s - 0.5;
	const struct {
		double x, y;
		int e;
	} handles[] = {{x0, y0, EDGE_L | EDGE_T}, {x1, y0, EDGE_T},         {x2, y0, EDGE_R | EDGE_T},
		       {x0, y1, EDGE_L},          {x2, y1, EDGE_R},         {x0, y2, EDGE_L | EDGE_B},
		       {x1, y2, EDGE_B},          {x2, y2, EDGE_R | EDGE_B}};
	const int active = drag == Drag::Resize ? edges : hover;
	for (const auto &h : handles) {
		const bool on = h.e == active;
		p.fillRect(QRectF(h.x, h.y, s, s),
			   on ? Theme::C(QColor(0xe2, 0x38, 0x2f)) : Theme::C(QColor(0x8c, 0x92, 0xa3)));
	}
}

void LayerTile::mouseDoubleClickEvent(QMouseEvent *event)
{
	if (view->Live()) {
		event->accept();
		return;
	}
	view->EditLayerOf(id);
	event->accept();
}

void LayerTile::contextMenuEvent(QContextMenuEvent *event)
{
	if (view->Live()) {
		event->accept();
		return;
	}
	QMenu menu(this);
	RoomView *v = view;
	const std::string layerId = id;
	const Layer *l = FindLayer(id);

	QMenu *destMenu = menu.addMenu(Tr("MDS.SimLayerDestination"));
	auto addDest = [&](const QString &text, const std::string &destId) {
		QAction *a = destMenu->addAction(text);
		a->setCheckable(true);
		a->setChecked(l && l->destination == destId);
		QObject::connect(a, &QAction::triggered, v,
				 [v, layerId, destId]() { v->SetDestination(layerId, destId); });
	};
	addDest(Tr("MDS.SimNoDestination"), std::string());
	if (Manager::Get().Ready()) {
		for (Destination *d : Manager::Get().Destinations())
			addDest(DestinationLabel(d), d->Id());
	}

	QObject::connect(menu.addAction(Tr("MDS.SimEdit")), &QAction::triggered, v,
			 [v, layerId]() { v->EditLayerOf(layerId); });
	QObject::connect(menu.addAction(Tr("MDS.SimDuplicate")), &QAction::triggered, v,
			 [v, layerId]() { v->DuplicateLayer(layerId); });
	menu.addSeparator();
	QObject::connect(menu.addAction(Tr("MDS.SimRemove")), &QAction::triggered, v,
			 [v, layerId]() { v->RemoveLayer(layerId); });
	menu.exec(event->globalPos());
}

/* ---------------------------------------------------------------- */
/* Vue salle                                                          */
/* ---------------------------------------------------------------- */

void LayerTile::ApplyLive()
{
	const int band = view->Live() ? 1 : HANDLE;
	layout()->setContentsMargins(band, band, band, band);
	header->setVisible(!view->Live());
	setCursor(view->Live() ? Qt::ArrowCursor : Qt::OpenHandCursor);
	update();
}

void RoomView::SetLive(bool on)
{
	live = on;
	for (LayerTile *t : tiles)
		t->ApplyLive();
	Relayout();
}

void RoomView::Rebuild()
{
	for (auto it = tiles.begin(); it != tiles.end();) {
		if (!FindLayer((*it)->Id())) {
			delete *it;
			it = tiles.erase(it);
		} else {
			++it;
		}
	}
	for (const Layer &l : layers) {
		const bool exists =
			std::any_of(tiles.begin(), tiles.end(), [&](const LayerTile *t) { return t->Id() == l.id; });
		if (!exists) {
			auto *tile = new LayerTile(l.id, this);
			tiles.push_back(tile);
			tile->show();
		}
	}
	RefreshTiles();
}

void RoomView::RefreshTiles()
{
	for (LayerTile *t : tiles)
		t->Refresh();
	Relayout();
}

void RoomView::Forget(Destination *d)
{
	for (LayerTile *t : tiles)
		t->Forget(d);
}

void RoomView::Relayout()
{
	/* Poignée du layout tirée : l'échelle et la place ne bougent pas sous
	 * la souris ; la vue se recadre au lâcher. */
	if (!roomDrag) {
		const double margin = live ? 12.0 : 22.0;
		scale = std::max(0.05, std::min((width() - 2 * margin) / roomW, (height() - 2 * margin) / roomH));
		origin = QPointF((width() - roomW * scale) / 2.0, (height() - roomH * scale) / 2.0);
	}
	for (LayerTile *t : tiles) {
		const Layer *l = FindLayer(t->Id());
		if (!l)
			continue;
		const double pw = l->w * scale;
		const int band = live ? 1 : HANDLE;
		const double ph = pw / std::max(0.01, t->Aspect()) + (live ? 0 : HEADER_H);
		/* Le bord des poignées est autour de la place du layer. */
		t->setGeometry(int(std::lround(origin.x() + l->x * scale)) - band,
			       int(std::lround(origin.y() + l->y * scale)) - band,
			       std::max(60, int(std::lround(pw))) + 2 * band, int(std::lround(ph)) + 2 * band);
	}
	update();
}

void RoomView::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	/* Vue live : fond gris neutre partout, sans lignes. */
	if (live) {
		p.fillRect(rect(), Theme::C(QColor(0x24, 0x27, 0x2e)));
		return;
	}
	p.fillRect(rect(), Theme::C(QColor(0x1b, 0x1d, 0x22)));
	const QRectF area(origin, QSizeF(roomW * scale, roomH * scale));
	p.fillRect(area, Theme::C(QColor(0x24, 0x27, 0x2e)));
	p.setPen(Theme::C(QColor(0x2e, 0x32, 0x3b)));
	for (double gx = 0; gx <= roomW; gx += 120.0)
		p.drawLine(QPointF(area.left() + gx * scale, area.top()),
			   QPointF(area.left() + gx * scale, area.bottom()));
	for (double gy = 0; gy <= roomH; gy += 120.0)
		p.drawLine(QPointF(area.left(), area.top() + gy * scale),
			   QPointF(area.right(), area.top() + gy * scale));
	if (layers.empty()) {
		p.setPen(Theme::C(QColor(0x8c, 0x92, 0xa3)));
		p.drawText(area, Qt::AlignCenter | Qt::TextWordWrap, Tr("MDS.SimEmpty"));
	}
	/* Poignées du layout : bleues, pour ne pas les confondre avec celles
	 * des layers. */
	const int active = roomDrag ? roomDrag : roomHover;
	for (int e : {int(EDGE_R), int(EDGE_B), int(EDGE_R | EDGE_B)}) {
		const QRectF r = RoomHandle(e);
		p.fillRect(r, e == active ? Theme::C(QColor(0x9d, 0xb4, 0xf5)) : Theme::C(QColor(0x6e, 0x8c, 0xe6)));
		p.setPen(Theme::C(QColor(0xeb, 0xee, 0xf5)));
		p.drawRect(r.adjusted(0.5, 0.5, -0.5, -0.5));
	}
}

QRectF RoomView::RoomHandle(int edges) const
{
	constexpr double size = 9.0, gap = 3.0;
	const QRectF area(origin, QSizeF(roomW * scale, roomH * scale));
	const double x = (edges & EDGE_R) ? area.right() + gap : area.center().x() - size / 2.0;
	const double y = (edges & EDGE_B) ? area.bottom() + gap : area.center().y() - size / 2.0;
	return QRectF(x, y, size, size);
}

int RoomView::RoomEdgesAt(const QPointF &pos) const
{
	if (live)
		return 0;
	for (int e : {int(EDGE_R | EDGE_B), int(EDGE_R), int(EDGE_B)}) {
		if (RoomHandle(e).adjusted(-4, -4, 4, 4).contains(pos))
			return e;
	}
	return 0;
}

void RoomView::mousePressEvent(QMouseEvent *event)
{
	const int e = RoomEdgesAt(event->position());
	if (event->button() != Qt::LeftButton || !e) {
		QWidget::mousePressEvent(event);
		return;
	}
	roomDrag = e;
	roomPress = event->position();
	roomStartW = roomW;
	roomStartH = roomH;
	event->accept();
}

void RoomView::mouseMoveEvent(QMouseEvent *event)
{
	if (!roomDrag) {
		const int e = RoomEdgesAt(event->position());
		if (e != roomHover) {
			roomHover = e;
			setCursor(e == (EDGE_R | EDGE_B) ? Qt::SizeFDiagCursor
				  : e == EDGE_R          ? Qt::SizeHorCursor
				  : e == EDGE_B          ? Qt::SizeVerCursor
							 : Qt::ArrowCursor);
			update();
		}
		return;
	}
	/* Largeur et hauteur libres, par pas de 10 comme les layers. */
	const QPointF delta = (event->position() - roomPress) / std::max(0.01, scale);
	auto snap = [](double v) {
		return std::round(v / 10.0) * 10.0;
	};
	const double w = (roomDrag & EDGE_R) ? snap(roomStartW + delta.x()) : roomW;
	const double h = (roomDrag & EDGE_B) ? snap(roomStartH + delta.y()) : roomH;
	SetRoomSize(w, h);
	event->accept();
}

void RoomView::mouseReleaseEvent(QMouseEvent *event)
{
	if (!roomDrag) {
		QWidget::mouseReleaseEvent(event);
		return;
	}
	roomDrag = 0;
	Relayout();
	MarkChanged();
	event->accept();
}

void RoomView::leaveEvent(QEvent *)
{
	if (roomHover && !roomDrag) {
		roomHover = 0;
		unsetCursor();
		update();
	}
}

void RoomView::SetRoomSize(double w, double h)
{
	roomW = std::clamp(w, MIN_ROOM, MAX_ROOM);
	roomH = std::clamp(h, MIN_ROOM, MAX_ROOM);
	FitLayers();
	Relayout();
}

void RoomView::FitLayers()
{
	for (Layer &l : layers) {
		double aspect = 16.0 / 9.0;
		for (LayerTile *t : tiles) {
			if (t->Id() == l.id)
				aspect = t->Aspect();
		}
		const double lh = l.w / std::max(0.01, aspect);
		if (l.x + l.w > roomW)
			l.x = std::max(0.0, roomW - l.w);
		if (l.y + lh > roomH)
			l.y = std::max(0.0, roomH - lh);
	}
}

void RoomView::EditLayerOf(const std::string &layerId)
{
	Layer *l = FindLayer(layerId);
	if (!l)
		return;
	Layer edited = *l;
	double aspect = 16.0 / 9.0;
	for (const LayerTile *t : tiles) {
		if (t->Id() == layerId)
			aspect = t->Aspect();
	}
	if (!EditLayer(this, edited, false, aspect) || !(l = FindLayer(layerId)))
		return;
	*l = edited;
	RefreshTiles();
	Relayout();
	MarkChanged();
}

void RoomView::RemoveLayer(const std::string &layerId)
{
	const Layer *l = FindLayer(layerId);
	if (!l)
		return;
	if (QMessageBox::question(this, Tr("MDS.Simulator"),
				  Tr("MDS.SimRemoveConfirm").arg(QString::fromStdString(l->name))) != QMessageBox::Yes)
		return;
	layers.erase(std::remove_if(layers.begin(), layers.end(), [&](const Layer &x) { return x.id == layerId; }),
		     layers.end());
	Rebuild();
	MarkChanged();
}

void RoomView::DuplicateLayer(const std::string &layerId)
{
	const Layer *l = FindLayer(layerId);
	if (!l)
		return;
	Layer copy = *l;
	copy.id = NewId();
	copy.x = std::min(l->x + 40.0, roomW - 80.0);
	copy.y = std::min(l->y + 40.0, roomH - 80.0);
	layers.push_back(copy);
	Rebuild();
	MarkChanged();
}

void RoomView::SetDestination(const std::string &layerId, const std::string &destId)
{
	Layer *l = FindLayer(layerId);
	if (!l)
		return;
	l->destination = destId;
	RefreshTiles();
	MarkChanged();
}

/* ---------------------------------------------------------------- */
/* Fenêtre                                                            */
/* ---------------------------------------------------------------- */

/* Signature des layers : la vue live se reconstruit quand la salle change
 * dans la fenêtre du Simulator. */
QString LayersSignature()
{
	QString s;
	for (const Layer &l : layers)
		s += QString::fromStdString(l.id + "|" + l.destination + "|") +
		     QString("%1,%2,%3;").arg(l.x).arg(l.y).arg(l.w);
	s += showBlending ? "B" : "P";
	return s;
}

/* Fenêtre de la vue live : sans bord, couvrant l'écran choisi. Comme les
 * sorties des destinations, pas de plein écran natif (sur macOS, il crée un
 * Space qui cache les autres fenêtres). Échap ou « Fermer la vue live »
 * dans le Simulator la ferment. */
class LiveWindow : public QWidget {
public:
	LiveWindow() : QWidget(nullptr, Qt::Window | Qt::FramelessWindowHint)
	{
		setAttribute(Qt::WA_DeleteOnClose);
		setWindowTitle(Tr("MDS.SimLiveTitle"));
		auto *layout = new QVBoxLayout(this);
		layout->setContentsMargins(0, 0, 0, 0);
		view = new RoomView(this);
		view->SetLive(true);
		layout->addWidget(view);
		view->Rebuild();
		signature = LayersSignature();

		auto *timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this]() {
			const QString now = LayersSignature();
			if (now != signature) {
				signature = now;
				view->Rebuild();
			} else {
				view->RefreshTiles();
			}
		});
		timer->start(250);
		/* Écran débranché : la vue live se ferme. */
		connect(qApp, &QGuiApplication::screenRemoved, this, [this](QScreen *s) {
			if (s == target)
				close();
		});
	}

	RoomView *View() const { return view; }

	void ShowOn(QScreen *screen, bool editorScreen)
	{
		target = screen;
		hide();
		setWindowFlag(Qt::WindowStaysOnTopHint, !editorScreen);
		setAttribute(Qt::WA_ShowWithoutActivating, !editorScreen);
		setGeometry(screen->geometry());
#ifdef Q_OS_MACOS
		showNormal();
		if (!editorScreen)
			MacOSWindow::MakeOutputWindow(this);
#else
		showFullScreen();
#endif
		raise();
		if (editorScreen) {
			activateWindow();
			setFocus();
		}
	}

protected:
	void keyPressEvent(QKeyEvent *event) override
	{
		if (event->key() == Qt::Key_Escape) {
			close();
			return;
		}
		QWidget::keyPressEvent(event);
	}

	void closeEvent(QCloseEvent *event) override
	{
		view->Forget(nullptr);
		QWidget::closeEvent(event);
	}

private:
	RoomView *view = nullptr;
	QPointer<QScreen> target;
	QString signature;
};

class SimulatorWindow : public QWidget {
public:
	SimulatorWindow() : QWidget(nullptr, Qt::Window)
	{
		Theme::Apply(this);
		setWindowTitle(Tr("MDS.Simulator"));
		resize(1280, 780);
		auto *layout = new QVBoxLayout(this);
		layout->setContentsMargins(8, 8, 8, 8);
		layout->setSpacing(6);

		bar = new QWidget(this);
		auto *row = new QHBoxLayout(bar);
		row->setContentsMargins(0, 0, 0, 0);
		auto *add = new QPushButton(Tr("MDS.SimAddLayer"), bar);
		auto *import = new QPushButton(Tr("MDS.SimImportLayout"), bar);
		auto *exportButton = new QPushButton(Tr("MDS.SimExportLayout"), bar);
		auto *screen = new QToolButton(bar);
		screen->setText(Tr("MDS.SimShowOnScreen"));
		screen->setPopupMode(QToolButton::InstantPopup);
		auto *screens = new QMenu(screen);
		screen->setMenu(screens);
		connect(screens, &QMenu::aboutToShow, this, [this, screens]() {
			screens->clear();
			const QList<QScreen *> list = QGuiApplication::screens();
			for (int i = 0; i < list.size(); i++) {
				QScreen *s = list[i];
				connect(screens->addAction(QString("%1: %2 (%3×%4)")
								   .arg(i + 1)
								   .arg(s->name())
								   .arg(s->geometry().width())
								   .arg(s->geometry().height())),
					&QAction::triggered, this, [this, s]() { ShowOn(s); });
			}
		});
		row->addWidget(add);
		row->addSpacing(12);
		row->addWidget(import);
		row->addWidget(exportButton);
		auto *roomSize = new QPushButton(Tr("MDS.SimLayoutSize"), bar);
		roomSize->setToolTip(Tr("MDS.SimLayoutSizeTip"));
		connect(roomSize, &QPushButton::clicked, this, [this]() { EditRoomSize(); });
		row->addWidget(roomSize);
		row->addSpacing(12);
		row->addWidget(screen);
		closeLive = new QPushButton(Tr("MDS.SimCloseLive"), bar);
		closeLive->setEnabled(false);
		row->addWidget(closeLive);
		row->addSpacing(12);
		blendingBox = new QCheckBox(Tr("MDS.SimShowBlending"), bar);
		blendingBox->setToolTip(Tr("MDS.SimShowBlendingTip"));
		blendingBox->setChecked(showBlending);
		row->addWidget(blendingBox);
		row->addSpacing(12);
		/* Aide en infobulle (au lieu d'un texte de plusieurs lignes qui
		 * imposait une hauteur minimale à la fenêtre). */
		row->addStretch(1);
		auto *hint = new QLabel(QString::fromUtf8("\u24D8"), bar);
		hint->setToolTip(Tr("MDS.SimHint"));
		hint->setCursor(Qt::WhatsThisCursor);
		Theme::Style(hint, "color: #8c92a3; font-size: 18px; padding: 0 4px;");
		row->addWidget(hint);
		layout->addWidget(bar);

		view = new RoomView(this);
		layout->addWidget(view, 1);

		connect(add, &QPushButton::clicked, this, [this]() { AddLayer(); });
		connect(closeLive, &QPushButton::clicked, this, [this]() { CloseLive(); });
		connect(blendingBox, &QCheckBox::toggled, this, [this](bool on) {
			if (on == showBlending)
				return;
			showBlending = on;
			view->RefreshTiles();
			MarkChanged();
		});
		connect(import, &QPushButton::clicked, this, [this]() { ImportLayout(); });
		connect(exportButton, &QPushButton::clicked, this, [this]() { ExportLayout(); });

		/* Noms, tailles et blending des destinations peuvent changer
		 * ailleurs dans le studio. */
		auto *timer = new QTimer(this);
		connect(timer, &QTimer::timeout, this, [this]() {
			if (isVisible())
				view->RefreshTiles();
		});
		timer->start(1000);
		view->Rebuild();
	}

	RoomView *View() const { return view; }

	void AddLayer()
	{
		Layer l;
		l.id = NewId();
		const int n = int(layers.size() % 6);
		l.x = 60.0 + n * 50.0;
		l.y = 60.0 + n * 50.0;
		if (!EditLayer(this, l, true))
			return;
		layers.push_back(l);
		view->Rebuild();
		MarkChanged();
	}

	/* Layoutstørrelse… : largeur × hauteur exactes (les poignées bleues
	 * font la même chose à la souris). */
	void EditRoomSize()
	{
		QDialog dialog(this);
		dialog.setWindowTitle(Tr("MDS.BlendLayoutSize"));
		Theme::Apply(&dialog);
		auto *layout = new QVBoxLayout(&dialog);
		auto *row = new QHBoxLayout();
		row->addWidget(new QLabel(Tr("MDS.SimSize"), &dialog));
		row->addSpacing(12);
		auto *w = new QSpinBox(&dialog);
		auto *h = new QSpinBox(&dialog);
		for (QSpinBox *spin : {w, h}) {
			spin->setRange(int(MIN_ROOM), int(MAX_ROOM));
			spin->setMinimumWidth(90);
		}
		w->setValue(int(std::lround(roomW)));
		h->setValue(int(std::lround(roomH)));
		row->addWidget(w);
		row->addWidget(new QLabel("×", &dialog));
		row->addWidget(h);
		layout->addLayout(row);
		auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
		box->button(QDialogButtonBox::Cancel)->setText(Tr("MDS.Cancel"));
		Theme::SetRole(box->button(QDialogButtonBox::Ok), "primary");
		connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
		connect(box, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
		layout->addWidget(box);
		if (dialog.exec() != QDialog::Accepted)
			return;
		view->SetRoomSize(w->value(), h->value());
		MarkChanged();
	}

	void ExportLayout()
	{
		const QString path = QFileDialog::getSaveFileName(this, Tr("MDS.SimExportLayout"),
								  ShowFolder::CurrentDir() + "/layout.mdslayout",
								  Tr("MDS.SimLayoutFilter"));
		if (path.isEmpty())
			return;
		QJsonObject root = LayersToJson(true);
		root["format"] = "mds-layout";
		root["version"] = 1;
		QSaveFile f(path);
		if (!f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(root).toJson()) <= 0 || !f.commit())
			QMessageBox::warning(this, Tr("MDS.SimExportLayout"), Tr("MDS.SimExportFailed"));
	}

	void ImportLayout()
	{
		const QString path = QFileDialog::getOpenFileName(this, Tr("MDS.SimImportLayout"),
								  ShowFolder::BaseDir(), Tr("MDS.SimLayoutFilter"));
		if (path.isEmpty())
			return;
		QFile f(path);
		const QJsonDocument doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll())
								      : QJsonDocument();
		if (!doc.isObject() || doc.object()["format"].toString() != "mds-layout") {
			QMessageBox::warning(this, Tr("MDS.SimImportLayout"), Tr("MDS.SimBadFile"));
			return;
		}
		if (!layers.empty() && QMessageBox::question(this, Tr("MDS.SimImportLayout"),
							     Tr("MDS.SimImportConfirm")) != QMessageBox::Yes)
			return;
		layers = LayersFromJson(doc.object(), true);
		RoomSizeFromJson(doc.object());
		view->Rebuild();
		MarkChanged();
	}

	/* Vue live sur un écran, dans sa propre fenêtre : la fenêtre du
	 * Simulator reste là pour régler les layers et fermer la vue live. */
	void ShowOn(QScreen *screen)
	{
		if (!screen)
			return;
		if (!live) {
			live = new LiveWindow();
			connect(live, &QObject::destroyed, this, [this]() { UpdateLiveButton(); });
		}
		live->ShowOn(screen, this->screen() == screen);
		UpdateLiveButton();
	}

	void CloseLive()
	{
		if (live)
			live->close();
	}

	RoomView *LiveView() const { return live ? live->View() : nullptr; }

protected:
	void closeEvent(QCloseEvent *event) override
	{
		CloseLive();
		QWidget::closeEvent(event);
	}

private:
	void UpdateLiveButton()
	{
		if (closeLive)
			closeLive->setEnabled(live != nullptr);
	}

	QWidget *bar = nullptr;
	RoomView *view = nullptr;
	QPushButton *closeLive = nullptr;
	QPointer<LiveWindow> live;
	QCheckBox *blendingBox = nullptr;

public:
	void SyncOptions()
	{
		const QSignalBlocker block(blendingBox);
		blendingBox->setChecked(showBlending);
	}

private:
};

QPointer<SimulatorWindow> window;

} // namespace

void ShowWindow(QWidget *)
{
	if (!window)
		window = new SimulatorWindow();
	if (window->isMinimized())
		window->showNormal();
	else
		window->show();
	window->raise();
	window->activateWindow();
}

void Save(obs_data_t *data)
{
	const QByteArray json = QJsonDocument(LayersToJson(false)).toJson(QJsonDocument::Compact);
	OBSDataAutoRelease layout = obs_data_create_from_json(json.constData());
	if (layout)
		obs_data_set_obj(data, SAVE_KEY, layout);
	obs_data_set_bool(data, "sim_show_blending", showBlending);
}

void Load(obs_data_t *data)
{
	layers.clear();
	roomW = DEFAULT_ROOM_W;
	roomH = DEFAULT_ROOM_H;
	OBSDataAutoRelease layout = data ? obs_data_get_obj(data, SAVE_KEY) : nullptr;
	if (layout) {
		const QJsonDocument doc = QJsonDocument::fromJson(QByteArray(obs_data_get_json(layout)));
		if (doc.isObject()) {
			layers = LayersFromJson(doc.object(), false);
			RoomSizeFromJson(doc.object());
		}
	}
	showBlending = data && obs_data_get_bool(data, "sim_show_blending");
	if (window) {
		window->SyncOptions();
		window->View()->Rebuild();
	}
}

void OnReset()
{
	if (window) {
		window->CloseLive();
		window->View()->Forget(nullptr);
	}
}

void OnLoaded()
{
	if (window)
		window->View()->Rebuild();
}

void OnDestinationRemoved(void *destination)
{
	if (!window)
		return;
	window->View()->Forget(static_cast<Destination *>(destination));
	if (RoomView *v = window->LiveView())
		v->Forget(static_cast<Destination *>(destination));
}

void Shutdown()
{
	if (window) {
		if (RoomView *v = window->LiveView())
			v->Forget(nullptr);
		window->CloseLive();
		window->View()->Forget(nullptr);
		delete window;
	}
}

} // namespace Simulator
