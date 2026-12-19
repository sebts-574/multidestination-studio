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

#include "tile-grid.hpp"
#include "destination.hpp"
#include "qt-display.hpp"
#include "render-helpers.hpp"
#include "text.hpp"
#include "undo.hpp"
#include "theme.hpp"

#include <obs-frontend-api.h>

#include <QHBoxLayout>
#include <QKeyEvent>
#include <graphics/math-defs.h>

#include <QFontMetrics>
#include <QApplication>
#include <QLabel>
#include <QIcon>
#include <QPainterPath>
#include <QPainter>
#include <QDateTime>
#include <QMouseEvent>
#include <QWheelEvent>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cmath>

using SceneEditor::Box;

static constexpr int HEADER_HEIGHT = 24;

/* Icônes des boutons d'en-tête (trait 2 px, comme le canevas) : agrandir
 * (coins) ou verrou. Couleur suivant l'état du bouton. */
static QIcon HeaderIcon(bool lock)
{
	QIcon icon;
	const struct {
		QColor color;
		QIcon::Mode mode;
		QIcon::State state;
	} variants[] = {{Theme::C(QColor(0xA3, 0xA9, 0xB8)), QIcon::Normal, QIcon::Off},
			{Theme::C(QColor(0xE6, 0xE8, 0xEE)), QIcon::Active, QIcon::Off},
			{lock ? Theme::C(QColor(0xF2, 0xC4, 0x6B)) : Theme::C(QColor(0xFF, 0xFF, 0xFF)), QIcon::Normal,
			 QIcon::On},
			{lock ? Theme::C(QColor(0xF2, 0xC4, 0x6B)) : Theme::C(QColor(0xFF, 0xFF, 0xFF)), QIcon::Active,
			 QIcon::On}};
	for (const auto &v : variants) {
		QPixmap pm(48, 48);
		pm.fill(Qt::transparent);
		QPainter p(&pm);
		p.setRenderHint(QPainter::Antialiasing);
		p.scale(2.0, 2.0);
		QPen pen(v.color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
		p.setPen(pen);
		p.setBrush(Qt::NoBrush);
		if (lock) {
			p.drawRoundedRect(QRectF(5, 11, 14, 9), 2, 2);
			QPainterPath arc;
			arc.moveTo(8, 11);
			arc.lineTo(8, 8);
			arc.arcTo(QRectF(8, 4, 8, 8), 180, -180);
			if (v.state == QIcon::On)
				arc.lineTo(16, 11);
			p.drawPath(arc);
		} else {
			const QPointF pts[][3] = {{{4, 9}, {4, 4}, {9, 4}},
						  {{20, 9}, {20, 4}, {15, 4}},
						  {{4, 15}, {4, 20}, {9, 20}},
						  {{20, 15}, {20, 20}, {15, 20}}};
			for (const auto &c : pts)
				p.drawPolyline(c, 3);
		}
		p.end();
		icon.addPixmap(pm, v.mode, v.state);
	}
	return icon;
}
static constexpr int GRID_GAP = 6;
static constexpr float HANDLE_TOLERANCE_PX = 7.0f;
static constexpr float SNAP_PX = 8.0f;
static constexpr uint32_t ACTIVE_FRAME_COLOR = 0xFF17A866;  /* vert Aperçu */
static constexpr uint32_t PROGRAM_FRAME_COLOR = 0xFFE2382F; /* rouge Programme */
static constexpr uint32_t PROGRAM_FRAME_SOFT = 0xFF5A1A17;

/* ------------------------------------------------------------------ */
/* Affichage avec souris et clavier                                     */
/* ------------------------------------------------------------------ */

/* Suivi de la touche Ctrl (Cmd sur macOS) pour l'application : moment de
 * l'appui, et si le premier défilement est arrivé presque en même temps
 * (Ctrl simulé par un pavé tactile pendant un pincement). */
class CtrlWatch : public QObject {
public:
	static void Install()
	{
		static CtrlWatch *watch = nullptr;
		if (!watch && qApp) {
			watch = new CtrlWatch();
			qApp->installEventFilter(watch);
		}
	}

	/* Vrai si Ctrl a été enfoncé par l'utilisateur avant ce défilement. */
	static bool RealCtrl()
	{
		if (!held)
			return false;
		if (!decided) {
			decided = true;
			synthetic = QDateTime::currentMSecsSinceEpoch() - downMs < 60;
		}
		return !synthetic;
	}

protected:
	bool eventFilter(QObject *obj, QEvent *event) override
	{
		const QEvent::Type t = event->type();
		if (t == QEvent::KeyPress || t == QEvent::KeyRelease) {
			auto *k = static_cast<QKeyEvent *>(event);
			if (k->key() == Qt::Key_Control && !k->isAutoRepeat()) {
				if (t == QEvent::KeyPress && !held) {
					held = true;
					decided = false;
					downMs = QDateTime::currentMSecsSinceEpoch();
				} else if (t == QEvent::KeyRelease) {
					held = false;
				}
			}
		} else if (t == QEvent::ApplicationDeactivate) {
			held = false;
		}
		return QObject::eventFilter(obj, event);
	}

private:
	static inline bool held = false;
	static inline bool decided = false;
	static inline bool synthetic = false;
	static inline qint64 downMs = 0;
};

class EditDisplay : public OBSQTDisplay {
public:
	EditDisplay(TileWidget *tile_, QWidget *parent) : OBSQTDisplay(parent), tile(tile_)
	{
		setMouseTracking(true);
		setFocusPolicy(Qt::ClickFocus);
	}

protected:
	void mousePressEvent(QMouseEvent *e) override { tile->MousePress(e); }
	void mouseMoveEvent(QMouseEvent *e) override { tile->MouseMove(e); }
	void mouseReleaseEvent(QMouseEvent *e) override { tile->MouseRelease(e); }
	void mouseDoubleClickEvent(QMouseEvent *e) override { tile->MouseDoubleClick(e); }
	void wheelEvent(QWheelEvent *e) override
	{
		if (tile->Wheel(e))
			e->accept();
		else
			OBSQTDisplay::wheelEvent(e);
	}
	void keyPressEvent(QKeyEvent *e) override
	{
		if (!tile->KeyPress(e))
			OBSQTDisplay::keyPressEvent(e);
	}

private:
	TileWidget *tile;
};

/* ------------------------------------------------------------------ */
/* Tuile                                                                */
/* ------------------------------------------------------------------ */

TileWidget::TileWidget(Destination *destination, bool program_, QWidget *parent)
	: QWidget(parent),
	  dest(destination),
	  program(program_)
{
	CtrlWatch::Install();
	editable = !program;

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(2);

	header = new QWidget(this);
	header->setFixedHeight(HEADER_HEIGHT);
	auto *headerLayout = new QHBoxLayout(header);
	headerLayout->setContentsMargins(0, 0, 0, 0);
	headerLayout->setSpacing(4);
	headerLabel = new QLabel(header);
	headerLabel->setTextFormat(Qt::RichText);
	headerLayout->addWidget(headerLabel, 1);
	/* Programme : la scène à l'antenne dans une étiquette rouge. */
	sceneChip = new QLabel(header);
	Theme::Style(sceneChip, "QLabel { background: #2A1517; color: #FF8A82; border-radius: 4px;"
				" padding: 2px 8px; font-size: 12px; }");
	sceneChip->hide();
	headerLayout->addWidget(sceneChip);

	focusButton = new QPushButton(header);
	Theme::SetRole(focusButton, "icon");
	focusButton->setIcon(HeaderIcon(false));
	focusButton->setFixedHeight(HEADER_HEIGHT);
	focusButton->setToolTip(Tr("MDS.FocusTip"));
	connect(focusButton, &QPushButton::clicked, this, [this]() { emit focusRequested(this); });
	/* Icônes dessinées : à refaire quand la palette change. */
	connect(Theme::Signals(), &Theme::Notifier::changed, this, [this]() {
		focusButton->setIcon(HeaderIcon(false));
		if (lockButton)
			lockButton->setIcon(HeaderIcon(true));
		RefreshHeader();
		FitHeaderButtons();
	});
	headerLayout->addWidget(focusButton);

	if (!program) {
		lockButton = new QPushButton(header);
		Theme::SetRole(lockButton, "lock");
		lockButton->setIcon(HeaderIcon(true));
		lockButton->setCheckable(true);
		lockButton->setChecked(dest->Locked());
		lockButton->setToolTip(Tr("MDS.LockTip"));
		lockButton->setFixedHeight(HEADER_HEIGHT);
		connect(lockButton, &QPushButton::toggled, this, [this](bool on) {
			dest->SetLocked(on);
			RefreshHeader();
			emit lockChanged(this);
		});
		headerLayout->addWidget(lockButton);
	}
	layout->addWidget(header);

	display = new EditDisplay(this, this);
	layout->addWidget(display, 1);

	connect(display, &OBSQTDisplay::DisplayCreated, this,
		[this](OBSQTDisplay *w) { obs_display_add_draw_callback(w->GetDisplay(), DrawCb, this); });

	RefreshHeader();
}

TileWidget::~TileWidget()
{
	if (display && display->GetDisplay())
		obs_display_remove_draw_callback(display->GetDisplay(), DrawCb, this);
}

void TileWidget::SetLinkedScene(obs_source_t *scene)
{
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (obs_weak_source_references_source(linkedScene, scene) || (!scene && !linkedScene))
			return;
		linkedScene = scene ? OBSGetWeakRef(scene) : OBSWeakSource();
	}
	if (!program) {
		selectedId = -1;
		drag = Drag::None;
	}
	RefreshHeader();
}

OBSSource TileWidget::LinkedScene() const
{
	std::lock_guard<std::mutex> lock(mutex);
	return OBSGetStrongRef(linkedScene);
}

OBSSource TileWidget::EditScene() const
{
	if (program)
		return dest->LiveScene();
	{
		std::lock_guard<std::mutex> lock(mutex);
		if (OBSSource overlay = OBSGetStrongRef(overlayEdit))
			return overlay;
	}
	return LinkedScene();
}

void TileWidget::SetOverlayEdit(obs_source_t *scene)
{
	{
		std::lock_guard<std::mutex> lock(mutex);
		overlayEdit = scene ? OBSGetWeakRef(scene) : OBSWeakSource();
	}
	selectedId = -1;
	drag = Drag::None;
}

void TileWidget::SetGraphicsPreview(obs_source_t *scene)
{
	std::lock_guard<std::mutex> lock(mutex);
	graphicsPreview = scene ? OBSGetWeakRef(scene) : OBSWeakSource();
}

bool TileWidget::OverlayEditing() const
{
	std::lock_guard<std::mutex> lock(mutex);
	return !program && !obs_weak_source_expired(overlayEdit);
}

void TileWidget::SetEditable(bool value)
{
	editable = value;
	if (!value) {
		selectedId = -1;
		drag = Drag::None;
	}
}

void TileWidget::SetActive(bool value)
{
	if (active.load() == value)
		return;
	active = value;
	RefreshHeader();
}

void TileWidget::SetFocused(bool value)
{
	focused = value;
	RefreshHeader();
}

void TileWidget::SetSelectedItem(int64_t id)
{
	selectedId = id;
}

void TileWidget::SetMultiSelection(const std::vector<int64_t> &ids)
{
	std::lock_guard<std::mutex> lock(mutex);
	multiIds = ids;
}

std::vector<int64_t> TileWidget::MultiTargets(obs_scene_t *scene) const
{
	std::vector<int64_t> ids;
	{
		std::lock_guard<std::mutex> lock(mutex);
		ids = multiIds;
	}
	if (ids.size() < 2 || !scene)
		return {};
	std::vector<int64_t> targets;
	for (int64_t id : ids) {
		obs_sceneitem_t *item = SceneEditor::FindItem(scene, id);
		if (!item)
			continue;
		obs_sceneitem_t *group = obs_sceneitem_get_group(scene, item);
		if (group && std::find(ids.begin(), ids.end(), obs_sceneitem_get_id(group)) != ids.end())
			continue;
		targets.push_back(id);
	}
	if (targets.size() < 2)
		return {};
	return targets;
}

/* Nouveau cadre d'une poignée tirée de (dx, dy) : bord opposé fixe,
 * proportions gardées sauf avec Maj. */
static SceneEditor::Box ResizedBox(const SceneEditor::Box &b, int edges, float dx, float dy, bool freeRatio)
{
	const bool horiz = edges & (SceneEditor::EDGE_LEFT | SceneEditor::EDGE_RIGHT);
	const bool vert = edges & (SceneEditor::EDGE_TOP | SceneEditor::EDGE_BOTTOM);
	const float ratio = b.h > 0.0f ? b.w / b.h : 1.0f;
	float w = b.w;
	float h = b.h;
	if (edges & SceneEditor::EDGE_LEFT)
		w = b.w - dx;
	if (edges & SceneEditor::EDGE_RIGHT)
		w = b.w + dx;
	if (edges & SceneEditor::EDGE_TOP)
		h = b.h - dy;
	if (edges & SceneEditor::EDGE_BOTTOM)
		h = b.h + dy;
	w = std::fmax(w, 4.0f);
	h = std::fmax(h, 4.0f);
	if (!freeRatio) {
		if (horiz && vert) {
			if (w / b.w > h / b.h)
				h = w / ratio;
			else
				w = h * ratio;
		} else if (horiz) {
			h = w / ratio;
		} else if (vert) {
			w = h * ratio;
		}
	}
	SceneEditor::Box nb;
	nb.w = w;
	nb.h = h;
	if (edges & SceneEditor::EDGE_LEFT)
		nb.x = b.x + b.w - w;
	else if (edges & SceneEditor::EDGE_RIGHT)
		nb.x = b.x;
	else
		nb.x = b.x + (b.w - w) * 0.5f;
	if (edges & SceneEditor::EDGE_TOP)
		nb.y = b.y + b.h - h;
	else if (edges & SceneEditor::EDGE_BOTTOM)
		nb.y = b.y;
	else
		nb.y = b.y + (b.h - h) * 0.5f;
	return nb;
}

void TileWidget::RefreshHeader()
{
	QString text =
		QString("%1  ·  %2×%3").arg(QString::fromStdString(dest->Name())).arg(dest->Width()).arg(dest->Height());
	QString chip;
	if (program) {
		const std::string pgm = dest->ProgramSceneName();
		if (!pgm.empty()) {
			text += "  —  " + QString::fromStdString(pgm);
			chip = QString::fromStdString(pgm);
		}
	}
	headerText = text;
	headerLabel->setToolTip(text);
	sceneChip->setText(chip);
	sceneChip->setVisible(!chip.isEmpty());

	/* Destination absente de la scène sélectionnée : image hachurée avec
	 * « Absente de cette scène » en rouge au centre (voir DrawCb). */
	const bool isAbsent = !program && !LinkedScene();
	absent = isAbsent;
	if (isAbsent)
		EnsureAbsentLabel();
	setToolTip(isAbsent ? Tr("MDS.SettingDisplayAllTip") : QString());

	if (lockButton) {
		const QSignalBlocker blocker(lockButton);
		lockButton->setChecked(dest->Locked());
	}
	FitHeaderButtons();
}

void TileWidget::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	FitHeaderButtons();
}

int TileWidget::HeaderHeightFor(int columnWidth)
{
	return std::clamp(columnWidth / 16, 28, 48);
}

void TileWidget::SetHeaderHeight(int height)
{
	if (header->height() == height && header->minimumHeight() == height)
		return;
	header->setFixedHeight(height);
	focusButton->setFixedHeight(height);
	if (lockButton)
		lockButton->setFixedHeight(height);
	FitHeaderButtons();
}

void TileWidget::FitHeaderButtons()
{
	/* Refonte : nom en gras, résolution discrète, boutons-icônes carrés
	 * (le texte complet est dans l'info-bulle). Nom abrégé avec « … » si la
	 * place manque. */
	const int h = std::clamp(header->height(), HEADER_HEIGHT, 34);
	const int side = std::min(h, 30);
	focusButton->setFixedSize(side, side);
	focusButton->setIconSize(QSize(side / 2, side / 2));
	focusButton->setToolTip(focused ? Tr("MDS.Unfocus") : Tr("MDS.Focus"));
	int used = side + 8;
	if (lockButton) {
		lockButton->setFixedSize(side, side);
		lockButton->setIconSize(QSize(side / 2, side / 2));
		lockButton->setToolTip(dest->Locked() ? Tr("MDS.Locked") : Tr("MDS.Lock"));
		used += side + 4;
	}
	QFont labelFont = headerLabel->font();
	labelFont.setPixelSize(std::clamp(h * 48 / 100, 12, 16));
	labelFont.setBold(false);
	headerLabel->setFont(labelFont);
	if (sceneChip->isVisible())
		used += sceneChip->sizeHint().width() + 8;
	const QString name = QString::fromStdString(dest->Name());
	const QString size = QString("%1 × %2").arg(dest->Width()).arg(dest->Height());
	const int room = std::max(40, width() - used);
	QFont bold = labelFont;
	bold.setWeight(QFont::DemiBold);
	const int sizeWidth = QFontMetrics(labelFont).horizontalAdvance(size) + 16;
	const QString shown = QFontMetrics(bold).elidedText(name, Qt::ElideRight, std::max(20, room - sizeWidth));
	headerLabel->setText(Theme::Css(QString("<span style=\"font-weight:600;\">%1</span>&nbsp;&nbsp;"
						"<span style=\"color:#8C92A3;\">%2</span>")
						.arg(shown.toHtmlEscaped(), size)));
}

/* ------------------------------------------------------------------ */
/* Rendu (thread graphique)                                             */
/* ------------------------------------------------------------------ */

/* Texte « Absente de cette scène » : une source texte privée d'OBS
 * (FreeType 2, présente sur les trois systèmes), partagée par les tuiles. */
static std::mutex absentMutex;
static OBSSource absentLabel;

static OBSSource AbsentLabel()
{
	std::lock_guard<std::mutex> lock(absentMutex);
	return absentLabel;
}

void TileWidget::EnsureAbsentLabel()
{
	{
		std::lock_guard<std::mutex> lock(absentMutex);
		if (absentLabel)
			return;
	}
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_string(settings, "text", Tr("MDS.NotInSceneBadge").toUtf8().constData());
	OBSDataAutoRelease font = obs_data_create();
	obs_data_set_string(font, "face", "Arial");
	obs_data_set_string(font, "style", "Bold");
	obs_data_set_int(font, "size", 96);
	obs_data_set_int(font, "flags", 1); /* gras */
	obs_data_set_obj(settings, "font", font);
	/* Couleurs au format ABGR d'OBS : rouge #E04848. */
	obs_data_set_int(settings, "color1", 0xFF4848E0);
	obs_data_set_int(settings, "color2", 0xFF4848E0);
	obs_data_set_bool(settings, "antialiasing", true);
	OBSSourceAutoRelease source =
		obs_source_create_private("text_ft2_source_v2", "multidestination-absent-label", settings);
	std::lock_guard<std::mutex> lock(absentMutex);
	absentLabel = source.Get();
}

void TileWidget::ReleaseShared()
{
	std::lock_guard<std::mutex> lock(absentMutex);
	absentLabel = nullptr;
}

/* Destination absente de la scène : fond gris foncé hachuré en diagonale,
 * cadre rouge et texte rouge au centre, visible d'un coup d'œil. */
static void DrawAbsent(float w, float h)
{
	DrawSolidRect(0.0f, 0.0f, w, h, 0xFF202226);
	const float diag = std::sqrt(w * w + h * h);
	const float stripe = std::max(w, h) / 48.0f;

	gs_matrix_push();
	gs_matrix_translate3f(w * 0.5f, h * 0.5f, 0.0f);
	gs_matrix_rotaa4f(0.0f, 0.0f, 1.0f, RAD(45.0f));
	for (float x = -diag; x < diag; x += stripe * 3.0f)
		DrawSolidRect(x, -diag, stripe, diag * 2.0f, 0xFF3A3D45);
	gs_matrix_pop();

	const float t = std::max(w, h) / 110.0f;

	/* « Absente de cette scène » en rouge, centré, à l'échelle du cadre. */
	OBSSource label = AbsentLabel();
	const uint32_t lw = label ? obs_source_get_width(label) : 0;
	const uint32_t lh = label ? obs_source_get_height(label) : 0;
	if (lw > 0 && lh > 0) {
		const float scale = std::min(w * 0.7f / float(lw), h * 0.14f / float(lh));
		gs_matrix_push();
		gs_matrix_translate3f((w - float(lw) * scale) * 0.5f, (h - float(lh) * scale) * 0.5f, 0.0f);
		gs_matrix_scale3f(scale, scale, 1.0f);
		obs_source_video_render(label);
		gs_matrix_pop();
	}
	DrawOutline(t, t, w - 2.0f * t, h - 2.0f * t, t, 0xFF8E2A2A);
}

void TileWidget::DrawCb(void *data, uint32_t cx, uint32_t cy)
{
	auto *tile = static_cast<TileWidget *>(data);
	Destination *d = tile->dest;
	if (!d || !d->Attached())
		return;

	const uint32_t w = d->Width();
	const uint32_t h = d->Height();
	const bool isActive = tile->active.load() && tile->highlighted.load();
	const bool canEdit = tile->editable.load();
	const int64_t selected = tile->selectedId.load();

	DrawFitted(w, h, cx, cy, [&](float screenScale) {
		const float px = 1.0f / screenScale;
		OBSSource scene;

		if (tile->program) {
			/* Fond noir opaque, comme l'Aperçu : pendant un fondu vers une
			 * scène vide (fondu au noir), le canvas devient transparent ;
			 * sans ce fond, on voyait le gris de l'affichage, puis un saut
			 * au noir à la fin (et des taches aux alphas très faibles). */
			DrawSolidRect(0.0f, 0.0f, float(w), float(h), 0xFF000000);
			d->RenderProgram();
			if (canEdit)
				scene = d->LiveScene();
		} else {
			scene = tile->LinkedScene();
			DrawSolidRect(0.0f, 0.0f, float(w), float(h), 0xFF000000);
			if (!scene && tile->absent.load())
				DrawAbsent(float(w), float(h));
			if (scene) {
				const bool previous = gs_set_linear_srgb(true);
				obs_source_video_render(scene);
				gs_set_linear_srgb(previous);
			}
			/* Graphismes en Aperçu, puis, pendant un placement (média de
			 * cue ou graphisme), sa scène d'édition : c'est elle qu'on
			 * édite. */
			OBSSource overlay;
			OBSSource graphics;
			{
				std::lock_guard<std::mutex> lock(tile->mutex);
				overlay = OBSGetStrongRef(tile->overlayEdit);
				graphics = OBSGetStrongRef(tile->graphicsPreview);
			}
			if (graphics) {
				const bool previous = gs_set_linear_srgb(true);
				obs_source_video_render(graphics);
				gs_set_linear_srgb(previous);
			}
			if (overlay) {
				const bool previous = gs_set_linear_srgb(true);
				obs_source_video_render(overlay);
				gs_set_linear_srgb(previous);
				scene = overlay;
			}
		}

		/* Contour discret de la destination sur laquelle on travaille. */
		/* Refonte : Aperçu actif en vert ; Programme toujours en rouge,
		 * plus marqué sur la destination active. */
		if (tile->program) {
			const bool strong = tile->active.load();
			const float t = (strong ? 2.0f : 1.0f) * px;
			DrawOutline(t, t, float(w) - 2.0f * t, float(h) - 2.0f * t, t,
				    strong ? PROGRAM_FRAME_COLOR : PROGRAM_FRAME_SOFT);
		} else if (isActive && canEdit) {
			DrawOutline(2.0f * px, 2.0f * px, float(w) - 4.0f * px, float(h) - 4.0f * px, 2.0f * px,
				    ACTIVE_FRAME_COLOR);
		}

		/* Sélection et guides seulement sur la tuile active ; cadres
		 * provisoires des médias toujours visibles. */
		if (scene) {
			obs_scene_t *sc = obs_scene_from_source(scene);
			const std::vector<int64_t> multi = (isActive && canEdit) ? tile->MultiTargets(sc)
										 : std::vector<int64_t>();
			if (multi.empty()) {
				SceneEditor::DrawSelection(sc, (isActive && canEdit) ? selected : -1, screenScale, w,
							   h);
			} else {
				SceneEditor::DrawSelection(sc, -1, screenScale, w, h);
				SceneEditor::DrawMultiSelection(sc, multi, screenScale, w, h);
			}
		}
	});
}

/* ------------------------------------------------------------------ */
/* Édition à la souris                                                  */
/* ------------------------------------------------------------------ */

bool TileWidget::ToCanvas(const QPointF &pos, float &x, float &y, float &screenScale) const
{
	const qreal ratio = display->devicePixelRatioF();
	const QSize size = display->size() * ratio;
	const FitRect fit = ComputeFit(dest->Width(), dest->Height(), uint32_t(size.width()), uint32_t(size.height()));
	if (fit.scale <= 0.0f || fit.cx <= 0)
		return false;
	x = (float(pos.x() * ratio) - float(fit.x)) / fit.scale;
	y = (float(pos.y() * ratio) - float(fit.y)) / fit.scale;
	screenScale = fit.scale / float(ratio);
	return true;
}

bool TileWidget::CanvasAt(const QPoint &globalPos, float &x, float &y) const
{
	float s = 0.0f;
	if (!display->rect().contains(display->mapFromGlobal(globalPos)))
		return false;
	return ToCanvas(QPointF(display->mapFromGlobal(globalPos)), x, y, s);
}

OBSSceneItem TileWidget::SelectedSceneItem() const
{
	const int64_t id = selectedId.load();
	if (id < 0)
		return nullptr;
	OBSSource scene = EditScene();
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	if (!s)
		return nullptr;
	return SceneEditor::FindItem(s, id);
}

void TileWidget::MousePress(QMouseEvent *event)
{
	if (!editable.load())
		return;
	highlighted = true;
	emit activated(this);

	float x, y, s;
	if (!ToCanvas(event->position(), x, y, s))
		return;
	if (!program && beforePress) {
		const OBSSource before = EditScene();
		beforePress(this, x, y, HANDLE_TOLERANCE_PX / s);
		/* Autre scène éditée : l'ancienne sélection n'y a pas de sens. */
		if (EditScene().Get() != before.Get()) {
			selectedId = -1;
			drag = Drag::None;
		}
	}
	OBSSource scene = EditScene();
	obs_scene_t *sc = scene ? obs_scene_from_source(scene) : nullptr;
	if (!sc)
		return;

	display->setFocus();

	if (event->button() == Qt::RightButton) {
		const int64_t id = SceneEditor::HitTest(sc, x, y, selectedId.load());
		SetSelectedItem(id);
		/* Clic droit : une source déjà dans la sélection de la liste la
		 * garde (commandes du menu sur toutes les sources choisies). */
		contextClick = true;
		emit selectionChanged(this, id);
		contextClick = false;
		emit contextMenuRequested(this, event->globalPosition().toPoint());
		return;
	}
	if (event->button() != Qt::LeftButton)
		return;

	startX = x;
	startY = y;
	dragMoved = false;
	multiDrag = false;
	const float tol = HANDLE_TOLERANCE_PX / s;
	const bool wholeGroup = event->modifiers() & Qt::ControlModifier;

	/* Plusieurs sources sélectionnées : poignées du cadre commun, ou clic
	 * sur l'une d'elles pour les déplacer ensemble. */
	if (const std::vector<int64_t> targets = MultiTargets(sc); !targets.empty()) {
		Box u;
		if (SceneEditor::UnionWorldBox(sc, targets, u)) {
			const int edges = SceneEditor::HandleAt(u, x, y, tol);
			bool onTarget = false;
			if (edges == SceneEditor::EDGE_NONE) {
				const int64_t hit = SceneEditor::HitTest(sc, x, y, -1, wholeGroup);
				obs_sceneitem_t *hitItem = SceneEditor::FindItem(sc, hit);
				obs_sceneitem_t *hitGroup = hitItem ? obs_sceneitem_get_group(sc, hitItem) : nullptr;
				for (int64_t id : targets) {
					if (id == hit || (hitGroup && id == obs_sceneitem_get_id(hitGroup)))
						onTarget = true;
				}
			}
			if (edges != SceneEditor::EDGE_NONE || onTarget) {
				multiStart.clear();
				for (int64_t id : targets) {
					Box b;
					obs_sceneitem_t *it = SceneEditor::FindItem(sc, id);
					if (it && SceneEditor::GetWorldBox(sc, it, b))
						multiStart.emplace_back(id, b);
				}
				startUnion = u;
				dragEdges = edges;
				drag = edges != SceneEditor::EDGE_NONE ? Drag::Resize : Drag::Move;
				multiDrag = true;
				return;
			}
		}
	}

	/* Poignées de la source déjà sélectionnée. */
	OBSSceneItem item = SelectedSceneItem();
	Box box;
	if (item && SceneEditor::GetWorldBox(sc, item, box) && !SceneEditor::IsRotated(item)) {
		const int edges = SceneEditor::HandleAt(box, x, y, tol);
		if (edges != SceneEditor::EDGE_NONE) {
			const bool alt = event->modifiers() & Qt::AltModifier;
			drag = (alt && !SceneEditor::UsesBounds(item)) ? Drag::Crop : Drag::Resize;
			dragEdges = edges;
			startBox = box;
			obs_sceneitem_get_crop(item, &startCrop);
			SceneEditor::WorldScale(sc, item, startScaleX, startScaleY);
			return;
		}
	}

	/* Clic : la source sous le curseur, même dans un groupe (à côté de ses
	 * sources : le groupe). Ctrl+clic (Cmd+clic sur macOS) : le groupe
	 * entier. */
	const int64_t id = SceneEditor::HitTest(sc, x, y, selectedId.load(), wholeGroup);
	SetSelectedItem(id);
	emit selectionChanged(this, id);

	item = SelectedSceneItem();
	if (item && SceneEditor::GetWorldBox(sc, item, startBox))
		drag = Drag::Move;
}

void TileWidget::MouseMove(QMouseEvent *event)
{
	if (!editable.load())
		return;

	float x, y, s;
	if (!ToCanvas(event->position(), x, y, s))
		return;

	OBSSceneItem item = SelectedSceneItem();

	if (drag == Drag::None) {
		/* Curseur selon la poignée survolée. */
		Box box;
		int edges = 0;
		OBSSource hoverScene = EditScene();
		if (active.load() && item && hoverScene &&
		    SceneEditor::GetWorldBox(obs_scene_from_source(hoverScene), item, box) &&
		    !SceneEditor::IsRotated(item))
			edges = SceneEditor::HandleAt(box, x, y, HANDLE_TOLERANCE_PX / s);
		const bool lr = edges & (SceneEditor::EDGE_LEFT | SceneEditor::EDGE_RIGHT);
		const bool tb = edges & (SceneEditor::EDGE_TOP | SceneEditor::EDGE_BOTTOM);
		const bool diagMain = (edges == (SceneEditor::EDGE_LEFT | SceneEditor::EDGE_TOP)) ||
				      (edges == (SceneEditor::EDGE_RIGHT | SceneEditor::EDGE_BOTTOM));
		if (lr && tb)
			display->setCursor(diagMain ? Qt::SizeFDiagCursor : Qt::SizeBDiagCursor);
		else if (lr)
			display->setCursor(Qt::SizeHorCursor);
		else if (tb)
			display->setCursor(Qt::SizeVerCursor);
		else
			display->unsetCursor();
		return;
	}

	if (!item && !multiDrag) {
		drag = Drag::None;
		return;
	}

	const float dx = x - startX;
	const float dy = y - startY;
	if (!dragMoved) {
		if (std::fabs(dx) * s < 1.0f && std::fabs(dy) * s < 1.0f)
			return;
		/* Première modification réelle : on mémorise l'état pour Ctrl+Z. */
		OBSSource scene = EditScene();
		Undo::PushSceneState(obs_scene_from_source(scene));
		dragMoved = true;
	}

	OBSSource editSource = EditScene();
	obs_scene_t *top = editSource ? obs_scene_from_source(editSource) : nullptr;
	const float cw = float(dest->Width());
	const float ch = float(dest->Height());
	const bool noSnap = event->modifiers() & Qt::ControlModifier;
	const float tol = SNAP_PX / s;

	if (multiDrag) {
		/* Toutes les sources ensemble : le cadre commun se déplace ou se
		 * redimensionne, chacune garde sa place dans ce cadre. */
		Box nb = startUnion;
		if (drag == Drag::Move) {
			nb.x += dx;
			nb.y += dy;
			if (!noSnap) {
				const float offX = cw * 0.5f - (nb.x + nb.w * 0.5f);
				const float offY = ch * 0.5f - (nb.y + nb.h * 0.5f);
				if (std::fabs(offX) <= tol)
					nb.x += offX;
				if (std::fabs(offY) <= tol)
					nb.y += offY;
			}
		} else {
			nb = ResizedBox(startUnion, dragEdges, dx, dy, event->modifiers() & Qt::ShiftModifier);
		}
		const float sx = startUnion.w > 0.0f ? nb.w / startUnion.w : 1.0f;
		const float sy = startUnion.h > 0.0f ? nb.h / startUnion.h : 1.0f;
		for (const auto &[id, b] : multiStart) {
			obs_sceneitem_t *it = SceneEditor::FindItem(top, id);
			if (!it)
				continue;
			Box r;
			r.x = nb.x + (b.x - startUnion.x) * sx;
			r.y = nb.y + (b.y - startUnion.y) * sy;
			r.w = b.w * sx;
			r.h = b.h * sy;
			SceneEditor::SetWorldBox(top, it, r);
		}
		return;
	}

	if (drag == Drag::Move) {
		/* Pas de limite aux bords ; seul le centre est aimanté. */
		Box b = startBox;
		b.x += dx;
		b.y += dy;
		if (!noSnap) {
			const float offX = cw * 0.5f - (b.x + b.w * 0.5f);
			const float offY = ch * 0.5f - (b.y + b.h * 0.5f);
			if (std::fabs(offX) <= tol)
				b.x += offX;
			if (std::fabs(offY) <= tol)
				b.y += offY;
		}
		SceneEditor::SetWorldBox(top, item, b);
		return;
	}

	if (drag == Drag::Resize) {
		SceneEditor::SetWorldBox(
			top, item, ResizedBox(startBox, dragEdges, dx, dy, event->modifiers() & Qt::ShiftModifier));
		return;
	}

	if (drag == Drag::Crop) {
		uint32_t usw = 0;
		uint32_t ush = 0;
		SceneEditor::SourceSize(obs_sceneitem_get_source(item), usw, ush);
		const int sw = int(usw);
		const int sh = int(ush);
		if (sw <= 0 || sh <= 0 || startScaleX <= 0.0f || startScaleY <= 0.0f)
			return;

		struct obs_sceneitem_crop crop = startCrop;
		Box b = startBox;

		if (dragEdges & SceneEditor::EDGE_LEFT) {
			const int v = startCrop.left + int(std::lround(dx / startScaleX));
			crop.left = std::max(0, std::min(v, sw - crop.right - 1));
			const float d = float(crop.left - startCrop.left) * startScaleX;
			b.x += d;
			b.w -= d;
		}
		if (dragEdges & SceneEditor::EDGE_RIGHT) {
			const int v = startCrop.right - int(std::lround(dx / startScaleX));
			crop.right = std::max(0, std::min(v, sw - crop.left - 1));
			b.w -= float(crop.right - startCrop.right) * startScaleX;
		}
		if (dragEdges & SceneEditor::EDGE_TOP) {
			const int v = startCrop.top + int(std::lround(dy / startScaleY));
			crop.top = std::max(0, std::min(v, sh - crop.bottom - 1));
			const float d = float(crop.top - startCrop.top) * startScaleY;
			b.y += d;
			b.h -= d;
		}
		if (dragEdges & SceneEditor::EDGE_BOTTOM) {
			const int v = startCrop.bottom - int(std::lround(dy / startScaleY));
			crop.bottom = std::max(0, std::min(v, sh - crop.top - 1));
			b.h -= float(crop.bottom - startCrop.bottom) * startScaleY;
		}

		obs_sceneitem_set_crop(item, &crop);
		SceneEditor::SetWorldBox(top, item, b);
	}
}

bool TileWidget::Wheel(QWheelEvent *event)
{
	/* Cmd (macOS) / Ctrl (Windows, Linux) + molette : redimensionne la
	 * source sélectionnée autour du curseur. Qt donne Cmd comme
	 * ControlModifier sur macOS. */
	if (!(event->modifiers() & Qt::ControlModifier))
		return false;
	/* Le pincement d'un pavé tactile arrive sous Windows comme Ctrl +
	 * molette : le pilote appuie lui-même sur Ctrl juste avant. Une vraie
	 * pression de Ctrl précède le défilement ; sinon, on l'ignore. */
	if (!CtrlWatch::RealCtrl())
		return false;
	if (!editable.load())
		return true;
	OBSSceneItem item = SelectedSceneItem();
	OBSSource sceneSource = EditScene();
	if (!item || !sceneSource || obs_sceneitem_locked(item) || SceneEditor::IsRotated(item))
		return true;
	float x, y, s;
	if (!ToCanvas(event->position(), x, y, s))
		return true;
	obs_scene_t *top = obs_scene_from_source(sceneSource);
	Box box;
	if (!SceneEditor::GetWorldBox(top, item, box) || box.w <= 0.0f || box.h <= 0.0f)
		return true;

	/* Un cran de molette (120) : environ x1,2 ; le trackpad donne des
	 * pas plus fins. */
	int delta = event->angleDelta().y();
	if (delta == 0)
		delta = event->angleDelta().x();
	if (delta == 0)
		return true;
	const float factor = std::pow(1.0015f, float(delta));
	if ((box.w * factor) * s < 4.0f || (box.h * factor) * s < 4.0f)
		return true;

	/* Un seul état d'annulation par geste (molette tournée sans pause). */
	const qint64 now = QDateTime::currentMSecsSinceEpoch();
	if (now - lastWheelMs > 600)
		Undo::PushSceneState(top);
	lastWheelMs = now;

	Box scaled;
	scaled.x = x + (box.x - x) * factor;
	scaled.y = y + (box.y - y) * factor;
	scaled.w = box.w * factor;
	scaled.h = box.h * factor;
	SceneEditor::SetWorldBox(top, item, scaled);
	emit itemsChanged(this);
	return true;
}

void TileWidget::MouseRelease(QMouseEvent *event)
{
	(void)event;
	if (drag != Drag::None) {
		drag = Drag::None;
		multiDrag = false;
		multiStart.clear();
		if (dragMoved)
			emit itemsChanged(this);
	}
}

void TileWidget::MouseDoubleClick(QMouseEvent *event)
{
	(void)event;
	if (!editable.load())
		return;
	OBSSceneItem item = SelectedSceneItem();
	if (!item)
		return;
	if (openProperties)
		openProperties(obs_sceneitem_get_source(item));
	else
		obs_frontend_open_source_properties(obs_sceneitem_get_source(item));
}

bool TileWidget::KeyPress(QKeyEvent *event)
{
	if (!editable.load())
		return false;
	OBSSceneItem item = SelectedSceneItem();
	if (!item)
		return false;

	const float step = (event->modifiers() & Qt::ShiftModifier) ? 10.0f : 1.0f;
	float dx = 0.0f;
	float dy = 0.0f;
	switch (event->key()) {
	case Qt::Key_Left:
		dx = -step;
		break;
	case Qt::Key_Right:
		dx = step;
		break;
	case Qt::Key_Up:
		dy = -step;
		break;
	case Qt::Key_Down:
		dy = step;
		break;
	default:
		return false;
	}

	if (!event->isAutoRepeat()) {
		OBSSource scene = EditScene();
		Undo::PushSceneState(obs_scene_from_source(scene));
	}
	/* Plusieurs sources sélectionnées : elles bougent toutes. */
	OBSSource editScene = EditScene();
	obs_scene_t *sc = editScene ? obs_scene_from_source(editScene) : nullptr;
	if (const std::vector<int64_t> targets = MultiTargets(sc); !targets.empty()) {
		for (int64_t id : targets) {
			obs_sceneitem_t *it = SceneEditor::FindItem(sc, id);
			Box b;
			if (!it || !SceneEditor::GetWorldBox(sc, it, b))
				continue;
			b.x += dx;
			b.y += dy;
			SceneEditor::SetWorldBox(sc, it, b);
		}
		emit itemsChanged(this);
		return true;
	}
	struct vec2 pos;
	obs_sceneitem_get_pos(item, &pos);
	pos.x += dx;
	pos.y += dy;
	obs_sceneitem_set_pos(item, &pos);
	emit itemsChanged(this);
	return true;
}

/* ------------------------------------------------------------------ */
/* Colonne                                                              */
/* ------------------------------------------------------------------ */

TileGrid::TileGrid(bool program_, QWidget *parent) : QWidget(parent), program(program_)
{
	emptyLabel = new QLabel(Tr("MDS.NoDestinationForScene"), this);
	emptyLabel->setAlignment(Qt::AlignCenter);
	setMinimumHeight(80);
}

void TileGrid::Clear()
{
	for (auto *t : tiles)
		delete t;
	tiles.clear();
	emptyLabel->setVisible(true);
}

std::vector<TileWidget *> TileGrid::SetDestinations(const std::vector<Destination *> &dests)
{
	std::vector<TileWidget *> next;
	std::vector<TileWidget *> created;

	/* Réutiliser les tuiles des destinations toujours affichées : leur
	 * affichage OBS n'est pas recréé, donc pas de clignotement. */
	for (auto *d : dests) {
		TileWidget *tile = nullptr;
		for (auto *&t : tiles) {
			if (t && t->Dest() == d) {
				tile = t;
				t = nullptr;
				break;
			}
		}
		if (!tile) {
			tile = new TileWidget(d, program, this);
			tile->show();
			created.push_back(tile);
		}
		next.push_back(tile);
	}
	for (auto *t : tiles)
		delete t;
	tiles = next;

	emptyLabel->setVisible(tiles.empty());
	Relayout();
	return created;
}

TileWidget *TileGrid::TileFor(Destination *dest) const
{
	for (auto *t : tiles) {
		if (t->Dest() == dest)
			return t;
	}
	return nullptr;
}

TileWidget *TileGrid::TileAt(const QPoint &globalPos) const
{
	for (auto *t : tiles) {
		if (t->rect().contains(t->mapFromGlobal(globalPos)))
			return t;
	}
	return nullptr;
}

void TileGrid::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	Relayout();
}

/* Empile les tuiles verticalement : chaque tuile prend toute la largeur
 * disponible pour son format, puis tout est réduit si la hauteur manque. */
void TileGrid::Relayout()
{
	emptyLabel->setGeometry(rect());
	const size_t n = tiles.size();
	if (n == 0)
		return;

	const double W = double(width());
	const double H = double(height());
	if (W <= 0.0 || H <= 0.0)
		return;

	std::vector<double> aspect;
	double natural = 0.0;
	for (auto *t : tiles) {
		const double w = double(t->Dest()->Width());
		const double h = double(t->Dest()->Height());
		const double a = h > 0.0 ? w / h : 16.0 / 9.0;
		aspect.push_back(a);
		natural += W / a;
	}

	const int headerH = TileWidget::HeaderHeightFor(int(W));
	const double fixed = double(n) * headerH + double(GRID_GAP) * double(n - 1);
	const double room = H - fixed;
	if (room <= 0.0)
		return;
	const double scale = natural > room ? room / natural : 1.0;

	double blockH = fixed;
	for (size_t i = 0; i < n; i++)
		blockH += W / aspect[i] * scale;

	double y = (H - blockH) / 2.0;
	for (size_t i = 0; i < n; i++) {
		const double h = W / aspect[i] * scale;
		const double w = h * aspect[i];
		const double x = (W - w) / 2.0;
		tiles[i]->SetHeaderHeight(headerH);
		tiles[i]->setGeometry(int(x), int(y), int(w), int(h) + headerH);
		y += h + headerH + GRID_GAP;
	}
}
