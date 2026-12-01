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
#include <QUuid>
#include <QVBoxLayout>
#include <QtEndian>

#include <algorithm>
#include <atomic>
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
};

struct Room {
	std::string name;
	std::vector<Screen> screens;
};

Room room;
std::function<void()> changedCallback;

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
		screens.append(o);
	}
	QJsonObject r;
	r["name"] = QString::fromStdString(room.name);
	r["screens"] = screens;
	return r;
}

Room RoomFromJson(const QJsonObject &r)
{
	Room result;
	result.name = r["name"].toString().toStdString();
	for (const QJsonValue &v : r["screens"].toArray()) {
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
		result.screens.push_back(s);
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
	SaveRoom();
	if (changedCallback)
		changedCallback();
}

/* ---------------------------------------------------------------- */
/* Boîte « écran virtuel »                                            */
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

/* ---------------------------------------------------------------- */
/* Un écran virtuel dans la vue salle                                 */
/* ---------------------------------------------------------------- */

class RoomView;

class ScreenTile : public QFrame {
public:
	ScreenTile(const std::string &screenId, RoomView *view);
	~ScreenTile() override;

	const std::string &Id() const { return id; }
	void Refresh();
	void SetOutput(Destination *dest, int index);
	bool Shows(Destination *dest);

protected:
	void mousePressEvent(QMouseEvent *event) override;
	void mouseMoveEvent(QMouseEvent *event) override;
	void mouseReleaseEvent(QMouseEvent *event) override;
	void mouseDoubleClickEvent(QMouseEvent *event) override;
	void contextMenuEvent(QContextMenuEvent *event) override;

private:
	static void DrawCb(void *data, uint32_t cx, uint32_t cy);

	std::string id;
	RoomView *view;
	QLabel *title = nullptr;
	QLabel *status = nullptr;
	OBSQTDisplay *display = nullptr;

	std::mutex mutex;
	Destination *dest = nullptr;
	int outputIndex = -1;
	std::unique_ptr<BlendRenderer> blend;
	std::atomic<uint32_t> nativeW{1920};
	std::atomic<uint32_t> nativeH{1080};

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
	double Scale() const { return scale; }
	ScreenTile *Tile(const std::string &id);
	std::vector<ScreenTile *> Tiles() const { return tiles; }
	void Edit(const std::string &id);
	void Remove(const std::string &id);

protected:
	void paintEvent(QPaintEvent *) override;
	void resizeEvent(QResizeEvent *) override { Relayout(); }

private:
	std::vector<ScreenTile *> tiles;
	double scale = 1.0;
	QPointF origin;
};

ScreenTile::ScreenTile(const std::string &screenId, RoomView *roomView) : QFrame(roomView), id(screenId), view(roomView)
{
	setObjectName("simTile");
	setStyleSheet("#simTile { background: #111317; border: 1px solid #4a4f5a; }");
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(1, 0, 1, 1);
	layout->setSpacing(0);

	auto *header = new QWidget(this);
	header->setFixedHeight(HEADER_H);
	header->setStyleSheet("background: #262a33; border: none;");
	auto *row = new QHBoxLayout(header);
	row->setContentsMargins(6, 0, 4, 0);
	row->setSpacing(6);
	title = new QLabel(header);
	title->setStyleSheet("color: #e8e9ec; font-weight: 600; border: none;");
	status = new QLabel(header);
	status->setStyleSheet("color: #8c92a3; border: none;");
	auto *grip = new QLabel("◢", header);
	grip->setStyleSheet("color: #8c92a3; border: none;");
	grip->setCursor(Qt::SizeFDiagCursor);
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

ScreenTile::~ScreenTile()
{
	if (display && display->GetDisplay())
		obs_display_remove_draw_callback(display->GetDisplay(), DrawCb, this);
	std::unique_ptr<BlendRenderer> old;
	{
		std::lock_guard<std::mutex> lock(mutex);
		old = std::move(blend);
		dest = nullptr;
	}
}

void ScreenTile::Refresh()
{
	const Screen *s = FindScreen(id);
	if (!s)
		return;
	title->setText(QString("%1  ·  %2×%3").arg(QString::fromStdString(s->name)).arg(s->width).arg(s->height));
	setToolTip(QString("%1 — %2").arg(QString::fromStdString(s->name)).arg(KindName(s->kind)));
	nativeW = s->width;
	nativeH = s->height;

	QString text = Tr("MDS.SimNoSignal");
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (dest) {
			text = QString::fromStdString(dest->Name());
			if (outputIndex >= 0) {
				const BlendConfig config = dest->Blend();
				if (size_t(outputIndex) < config.outputs.size())
					text += " — " +
						QString::fromStdString(config.outputs[size_t(outputIndex)].name);
			}
		}
	}
	status->setText(text);
}

void ScreenTile::SetOutput(Destination *d, int index)
{
	/* Le rendu de blending est libéré hors du verrou : sa destruction
	 * attend le contexte graphique, que le rendu tient en prenant ce
	 * verrou. */
	std::unique_ptr<BlendRenderer> old;
	{
		std::lock_guard<std::mutex> lock(mutex);
		dest = d;
		outputIndex = d ? index : -1;
		if (d && index >= 0) {
			if (!blend)
				blend = std::make_unique<BlendRenderer>();
		} else {
			old = std::move(blend);
		}
	}
	old.reset();
	Refresh();
}

bool ScreenTile::Shows(Destination *d)
{
	std::lock_guard<std::mutex> lock(mutex);
	return dest && (!d || dest == d);
}

void ScreenTile::DrawCb(void *data, uint32_t cx, uint32_t cy)
{
	auto *tile = static_cast<ScreenTile *>(data);
	std::lock_guard<std::mutex> lock(tile->mutex);
	Destination *d = tile->dest;
	if (!d || !d->Attached())
		return;
	if (tile->outputIndex >= 0 && tile->blend) {
		tile->blend->Draw(d, size_t(tile->outputIndex), cx, cy, tile->nativeW, tile->nativeH);
		return;
	}
	/* Comme un projecteur sur un écran de cette taille : l'image de la
	 * destination, centrée et à l'échelle. */
	DrawFitted(d->Width(), d->Height(), cx, cy, [d](float) { d->RenderProgram(); });
}

void ScreenTile::mousePressEvent(QMouseEvent *event)
{
	if (event->button() != Qt::LeftButton) {
		QFrame::mousePressEvent(event);
		return;
	}
	const Screen *s = FindScreen(id);
	if (!s)
		return;
	raise();
	pressGlobal = event->globalPosition();
	startX = s->x;
	startY = s->y;
	startW = s->w;
	const QPointF p = event->position();
	const bool onGrip = (p.y() < HEADER_H && p.x() > width() - 24) ||
			    (p.x() > width() - 18 && p.y() > height() - 18);
	drag = onGrip ? Drag::Resize : Drag::Move;
	setCursor(onGrip ? Qt::SizeFDiagCursor : Qt::ClosedHandCursor);
	event->accept();
}

void ScreenTile::mouseMoveEvent(QMouseEvent *event)
{
	Screen *s = FindScreen(id);
	if (!s || drag == Drag::None)
		return;
	const double scale = std::max(0.01, view->Scale());
	const QPointF delta = (event->globalPosition() - pressGlobal) / scale;
	/* Aimantation : pas de 10 unités de la salle. */
	auto snap = [](double v) {
		return std::round(v / 10.0) * 10.0;
	};
	if (drag == Drag::Move) {
		s->x = std::clamp(snap(startX + delta.x()), -s->w + 40.0, ROOM_W - 40.0);
		s->y = std::clamp(snap(startY + delta.y()), 0.0, ROOM_H - 40.0);
	} else {
		/* La largeur suit la poignée, la hauteur suit les proportions de
		 * l'écran. */
		s->w = std::clamp(snap(startW + std::max(delta.x(), delta.y() * double(s->width) / s->height)), 40.0,
				  ROOM_W);
	}
	view->Relayout();
	event->accept();
}

void ScreenTile::mouseReleaseEvent(QMouseEvent *event)
{
	if (drag != Drag::None) {
		drag = Drag::None;
		setCursor(Qt::OpenHandCursor);
		SaveRoom();
	}
	event->accept();
}

void ScreenTile::mouseDoubleClickEvent(QMouseEvent *event)
{
	view->Edit(id);
	event->accept();
}

void ScreenTile::contextMenuEvent(QContextMenuEvent *event)
{
	QMenu menu(this);
	const std::string screenId = id;
	RoomView *roomView = view;
	QObject::connect(menu.addAction(Tr("MDS.SimEdit")), &QAction::triggered, roomView,
			 [roomView, screenId]() { roomView->Edit(screenId); });
	QObject::connect(menu.addAction(Tr("MDS.SimRemove")), &QAction::triggered, roomView,
			 [roomView, screenId]() { roomView->Remove(screenId); });
	menu.exec(event->globalPos());
}

/* ---------------------------------------------------------------- */
/* Vue salle                                                          */
/* ---------------------------------------------------------------- */

ScreenTile *RoomView::Tile(const std::string &id)
{
	for (ScreenTile *t : tiles) {
		if (t->Id() == id)
			return t;
	}
	return nullptr;
}

void RoomView::Rebuild()
{
	/* Cases des écrans retirés : supprimées ; nouvelles : créées. */
	for (auto it = tiles.begin(); it != tiles.end();) {
		if (!FindScreen((*it)->Id())) {
			delete *it;
			it = tiles.erase(it);
		} else {
			++it;
		}
	}
	for (const Screen &s : room.screens) {
		if (!Tile(s.id)) {
			auto *tile = new ScreenTile(s.id, this);
			tiles.push_back(tile);
			tile->show();
		}
	}
	for (ScreenTile *t : tiles)
		t->Refresh();
	Relayout();
	update();
}

void RoomView::Relayout()
{
	const double margin = 16.0;
	scale = std::max(0.05, std::min((width() - 2 * margin) / ROOM_W, (height() - 2 * margin) / ROOM_H));
	origin = QPointF((width() - ROOM_W * scale) / 2.0, (height() - ROOM_H * scale) / 2.0);
	for (ScreenTile *t : tiles) {
		const Screen *s = FindScreen(t->Id());
		if (!s)
			continue;
		const double w = s->w * scale;
		const double h = w * double(s->height) / double(s->width) + HEADER_H;
		t->setGeometry(int(std::lround(origin.x() + s->x * scale)), int(std::lround(origin.y() + s->y * scale)),
			       std::max(60, int(std::lround(w))), int(std::lround(h)));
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

void RoomView::Edit(const std::string &id)
{
	Screen *s = FindScreen(id);
	if (!s)
		return;
	Screen edited = *s;
	if (!EditScreen(this, edited))
		return;
	if ((s = FindScreen(id)) == nullptr)
		return;
	*s = edited;
	Rebuild();
	NotifyChanged();
}

void RoomView::Remove(const std::string &id)
{
	Screen *s = FindScreen(id);
	if (!s)
		return;
	if (QMessageBox::question(this, Tr("MDS.Simulator"),
				  Tr("MDS.SimRemoveConfirm").arg(QString::fromStdString(s->name))) != QMessageBox::Yes)
		return;
	if (ScreenTile *t = Tile(id))
		t->SetOutput(nullptr, -1);
	room.screens.erase(std::remove_if(room.screens.begin(), room.screens.end(),
					  [&](const Screen &x) { return x.id == id; }),
			   room.screens.end());
	Rebuild();
	NotifyChanged();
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
		RefreshTitle();
		view->Rebuild();
	}

	RoomView *View() const { return view; }
	void RefreshTitle() { setWindowTitle(QString("%1 — %2").arg(Tr("MDS.Simulator")).arg(RoomName())); }

	void AddScreen()
	{
		Screen s;
		s.id = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8).toStdString();
		s.name = Tr("MDS.SimScreenName").arg(room.screens.size() + 1).toStdString();
		const int n = int(room.screens.size() % 6);
		s.x = 80.0 + n * 60.0;
		s.y = 80.0 + n * 60.0;
		if (!EditScreen(this, s))
			return;
		room.screens.push_back(s);
		view->Rebuild();
		NotifyChanged();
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
		for (const QJsonValue &v : value.toArray())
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
		for (const QJsonValue &v : value.toArray())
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
	for (const QJsonValue &v : media) {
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
	SimulatorWindow *w = Window(true);
	const std::string id = key.substr(std::string(PREFIX).size());
	/* Un seul contenu par écran virtuel : il remplace le précédent. */
	if (ScreenTile *t = w->View()->Tile(id))
		t->SetOutput(dest, outputIndex);
	if (!w->isVisible())
		ShowWindow();
}

void CloseOutputs(Destination *dest)
{
	if (!window)
		return;
	for (ScreenTile *t : window->View()->Tiles()) {
		if (t->Shows(dest))
			t->SetOutput(nullptr, -1);
	}
}

bool HasOutput(Destination *dest)
{
	if (!window)
		return false;
	for (ScreenTile *t : window->View()->Tiles()) {
		if (t->Shows(dest))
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
}

void Shutdown()
{
	changedCallback = nullptr;
	if (window) {
		CloseOutputs(nullptr);
		delete window;
	}
}

} // namespace Simulator
