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

#include "cues-dock.hpp"
#include "cues.hpp"
#include "cue-media.hpp"
#include "audio-routing.hpp"
#include "destination.hpp"
#include "tile-grid.hpp"
#include "dialogs.hpp"
#include "dock-style.hpp"
#include "manager.hpp"
#include "reorder-list.hpp"
#include "text.hpp"
#include "theme.hpp"
#include "icons.hpp"

#include <obs-frontend-api.h>

#include <QPointer>
#include <QAbstractButton>
#include <QCheckBox>
#include <QTreeView>
#include <QTimer>
#include <QStyledItemDelegate>
#include <QPainter>
#include <QListWidget>
#include <QGridLayout>
#include <QButtonGroup>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QEventLoop>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>
#include <map>
#include <set>

namespace {

constexpr int ROW_CUE = 1;
constexpr int ROW_STEP = 2;
/* Lignes des éléments : type et média (UserRole + 2 / + 3). */
constexpr int ROLE_STEP_TYPE = Qt::UserRole + 2;
constexpr int ROLE_MEDIA = Qt::UserRole + 3;

QString MediaName(const std::string &id)
{
	CueMedia::Info info;
	return CueMedia::Get(id, info) ? QString::fromStdString(info.name) : Tr("MDS.CueMissingMedia");
}

QString SceneNameOf(const std::string &uuid)
{
	OBSSourceAutoRelease s = obs_get_source_by_uuid(uuid.c_str());
	return s ? QString::fromUtf8(obs_source_get_name(s)) : Tr("MDS.CueMissingScene");
}

/* Média attendu par « À la fin de » : média de la cue ou média d'une scène. */
QString AfterMediaName(const std::string &key)
{
	const std::string scene = CueSceneFromMediaKey(key);
	if (!scene.empty())
		return Tr("MDS.CueSceneMedia").arg(SceneNameOf(scene));
	return MediaName(key);
}

QString TransitionLabel(const CueStep &step)
{
	if (step.transition == "cut")
		return Tr("MDS.Cut");
	QString name = Tr("MDS.CueDefault");
	if (!step.transition.empty()) {
		if (OBSSource tr = Manager::FindTransition(step.transition))
			name = QString::fromUtf8(obs_source_get_name(tr));
	}
	if (step.durationMs > 0)
		name += QString(" %1 ms").arg(step.durationMs);
	return name;
}

QString Seconds(int ms)
{
	return QString::number(ms / 1000.0, 'f', 1) + " s";
}

QString StepText(size_t index, const CueStep &step)
{
	const QString go = index > 0 && step.waitGo ? QString("[GO] ") : QString();
	if (step.type == CueStepMedia) {
		CueMedia::Info info;
		const bool ok = CueMedia::Get(step.media, info);
		const QString after = QString("%1 %2").arg(Tr("MDS.CuePostWaitShort")).arg(Seconds(step.postWaitMs));
		return QString("%1. %2%3 %4   ·   %5 %6 · %7 %8 / %9 · %10")
			.arg(index + 1)
			.arg(go)
			.arg(ok && info.audioOnly ? Tr("MDS.CueAudioTag") : Tr("MDS.CueVideoTag"))
			.arg(MediaName(step.media))
			.arg(Tr("MDS.CuePreWaitShort"))
			.arg(Seconds(step.preWaitMs))
			.arg(Tr("MDS.CueFadeShort"))
			.arg(Seconds(ok ? info.fadeInMs : 0))
			.arg(Seconds(ok ? info.fadeOutMs : 0))
			.arg(after);
	}
	if (step.type == CueStepStop) {
		const QString target = step.media.empty() ? Tr("MDS.CueAllMedia") : MediaName(step.media);
		const QString fade = step.fadeMs < 0 ? Tr("MDS.CueFadeOwn") : Seconds(step.fadeMs);
		return QString("%1. %2%3 %4   ·   %5 %6 · %7 %8 · %9 %10")
			.arg(index + 1)
			.arg(go)
			.arg(Tr("MDS.CueStopTag"))
			.arg(target)
			.arg(Tr("MDS.CuePreWaitShort"))
			.arg(Seconds(step.preWaitMs))
			.arg(Tr("MDS.CueFadeShort"))
			.arg(fade)
			.arg(Tr("MDS.CuePostWaitShort"))
			.arg(Seconds(step.postWaitMs));
	}
	const QString after = QString("%1 %2").arg(Tr("MDS.CuePostWaitShort")).arg(Seconds(step.postWaitMs));
	/* Première scène : transition de ce qui lance la cue. */
	const QString transition = index == 0 ? Tr("MDS.CueFirstTransitionShort") : TransitionLabel(step);
	return QString("%1. %2%3   ·   %4 %5 · %6 · %7")
		.arg(index + 1)
		.arg(index > 0 && step.waitGo ? QString("[GO] ") : QString())
		.arg(SceneNameOf(step.scene))
		.arg(Tr("MDS.CuePreWaitShort"))
		.arg(Seconds(step.preWaitMs))
		.arg(transition)
		.arg(after);
}

/* ---- Fenêtre d'édition d'une cue ---- */

QComboBox *SceneCombo(const std::string &current, QWidget *parent)
{
	auto *combo = new QComboBox(parent);
	for (auto &s : Manager::MainScenes()) {
		combo->addItem(QString::fromUtf8(obs_source_get_name(s)), QString::fromUtf8(obs_source_get_uuid(s)));
		if (current == obs_source_get_uuid(s))
			combo->setCurrentIndex(combo->count() - 1);
	}
	return combo;
}

/* « Default » puis toutes les transitions d'OBS (UserRole + 1 : durée
 * fixe, comme Cut). */
QComboBox *TransitionCombo(const std::string &current, QWidget *parent)
{
	auto *combo = new QComboBox(parent);
	combo->addItem(Tr("MDS.CueDefault"), QString());
	struct obs_frontend_source_list list = {};
	obs_frontend_get_transitions(&list);
	for (size_t i = 0; i < list.sources.num; i++) {
		obs_source_t *tr = list.sources.array[i];
		const bool cut = strcmp(obs_source_get_id(tr), "cut_transition") == 0;
		combo->addItem(QString::fromUtf8(obs_source_get_name(tr)),
			       cut ? QString("cut") : QString::fromUtf8(obs_source_get_uuid(tr)));
		combo->setItemData(combo->count() - 1, cut || obs_transition_fixed(tr), Qt::UserRole + 1);
	}
	obs_frontend_source_list_free(&list);
	const int index = combo->findData(QString::fromStdString(current));
	combo->setCurrentIndex(index >= 0 ? index : 0);
	return combo;
}

/* Durée selon la transition, comme le dock d'OBS : Default -> durée par
 * défaut (non modifiable) ; transition fixe (Cut) -> grisée ; autre ->
 * modifiable (300 ms proposés). */
void UpdateDurationField(QComboBox *transition, QSpinBox *duration)
{
	const QString data = transition->currentData().toString();
	const bool fixed = transition->currentData(Qt::UserRole + 1).toBool();
	if (data.isEmpty()) {
		duration->setSpecialValueText(Tr("MDS.CueDefault"));
		duration->setValue(0);
		duration->setEnabled(false);
	} else if (fixed) {
		duration->setSpecialValueText(QString());
		if (duration->value() == 0)
			duration->setValue(obs_frontend_get_transition_duration());
		duration->setEnabled(false);
	} else {
		duration->setSpecialValueText(QString());
		if (duration->value() == 0)
			duration->setValue(300);
		duration->setEnabled(true);
	}
}

QDoubleSpinBox *SecondsSpin(int ms, QWidget *parent)
{
	auto *spin = new QDoubleSpinBox(parent);
	spin->setRange(0.0, 3600.0);
	spin->setDecimals(1);
	spin->setSingleStep(0.5);
	spin->setSuffix(" s");
	spin->setValue(ms / 1000.0);
	return spin;
}

/* ---- Textes des éléments (dock et fenêtre d'édition) ---- */

/* Durée d'un média, « 3:42 » (vide : inconnue). */
QString MediaDuration(const std::string &id)
{
	CueMedia::Info info;
	if (!CueMedia::Get(id, info) || info.durationMs <= 0)
		return QString();
	const int64_t total = (info.durationMs + 500) / 1000;
	if (total >= 3600)
		return QString("%1:%2:%3")
			.arg(total / 3600)
			.arg((total / 60) % 60, 2, 10, QChar('0'))
			.arg(total % 60, 2, 10, QChar('0'));
	return QString("%1:%2").arg(total / 60).arg(total % 60, 2, 10, QChar('0'));
}

QString StepTitle(const CueStep &step)
{
	if (step.type == CueStepMedia) {
		/* La durée, pour régler les attentes. */
		const QString duration = MediaDuration(step.media);
		return duration.isEmpty() ? MediaName(step.media)
					  : QString("%1 · %2").arg(MediaName(step.media), duration);
	}
	if (step.type == CueStepStop)
		return QString("%1 · %2").arg(Tr("MDS.CueStopTitle"),
					      step.media.empty() ? Tr("MDS.CueAllMedia") : MediaName(step.media));
	return QString("%1 · %2").arg(Tr("MDS.CueScene"), SceneNameOf(step.scene));
}

QString StepStart(size_t index, const CueStep &step)
{
	QString start = index == 0    ? Tr("MDS.CueStartLaunch")
			: step.waitGo ? Tr("MDS.CueStartGoShort")
				      : Tr("MDS.CueStartAfter");
	if (index > 0 && !step.afterMedia.empty())
		start = Tr("MDS.CueStartMediaEndOf").arg(AfterMediaName(step.afterMedia));
	if (step.preWaitMs > 0)
		start += " · " + Tr("MDS.CueAfterDelay").arg(Seconds(step.preWaitMs));
	return start;
}

QString StepDetail(size_t index, const CueStep &step)
{
	QStringList parts{StepStart(index, step)};
	if (step.type == CueStepMedia) {
		CueMedia::Info info;
		if (CueMedia::Get(step.media, info))
			parts << QString("%1 %2 / %3")
					 .arg(Tr("MDS.CueFadeShort"), Seconds(info.fadeInMs), Seconds(info.fadeOutMs));
	} else if (step.type == CueStepStop) {
		parts << QString("%1 %2").arg(Tr("MDS.CueFadeShort"),
					      step.fadeMs < 0 ? Tr("MDS.CueFadeOwn") : Seconds(step.fadeMs));
	} else if (index > 0) {
		parts << TransitionLabel(step);
	}
	if (step.postWaitMs > 0)
		parts << QString("%1 %2").arg(Tr("MDS.CuePostWaitShort"), Seconds(step.postWaitMs));
	return parts.join(" · ");
}

/* ---- Dessin des lignes (refonte) ---- */

constexpr int ROLE_TITLE = Qt::UserRole + 4;
constexpr int ROLE_DETAIL = Qt::UserRole + 5;
constexpr int ROLE_RIGHT = Qt::UserRole + 6;
constexpr int ROLE_PROGRESS = Qt::UserRole + 7;
constexpr int ROLE_CHIPS = Qt::UserRole + 8;
constexpr int ROLE_STATE = Qt::UserRole + 9; /* cue : "running", "armed" */
constexpr int ROLE_AUDIO = Qt::UserRole + 10;
constexpr int ROLE_CURRENT = Qt::UserRole + 11;
constexpr int ROLE_KIND = Qt::UserRole + 1; /* ROW_CUE / ROW_STEP */

void DrawTypeIcon(QPainter *p, const QRectF &r, int type, bool audio, const QColor &color)
{
	p->save();
	p->setPen(QPen(color, 1.6, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
	p->setBrush(Qt::NoBrush);
	const QPointF c = r.center();
	if (type == CueStepStop) {
		p->drawRoundedRect(QRectF(c.x() - 4.5, c.y() - 4.5, 9, 9), 1, 1);
	} else if (type == CueStepMedia && audio) {
		p->drawEllipse(QPointF(c.x() - 3.5, c.y() + 3.5), 2.2, 2.2);
		p->drawEllipse(QPointF(c.x() + 3.5, c.y() + 2.5), 2.2, 2.2);
		p->drawLine(QPointF(c.x() - 1.3, c.y() + 3.5), QPointF(c.x() - 1.3, c.y() - 4.5));
		p->drawLine(QPointF(c.x() + 5.7, c.y() + 2.5), QPointF(c.x() + 5.7, c.y() - 5.5));
		p->drawLine(QPointF(c.x() - 1.3, c.y() - 4.5), QPointF(c.x() + 5.7, c.y() - 5.5));
	} else if (type == CueStepMedia) {
		p->drawRoundedRect(QRectF(c.x() - 6, c.y() - 4.5, 8.5, 9), 1.5, 1.5);
		QPolygonF tri;
		tri << QPointF(c.x() + 3, c.y() - 1.5) << QPointF(c.x() + 6.5, c.y() - 3.5)
		    << QPointF(c.x() + 6.5, c.y() + 3.5) << QPointF(c.x() + 3, c.y() + 1.5);
		p->drawPolygon(tri);
	} else {
		p->drawRoundedRect(QRectF(c.x() - 6, c.y() - 4.5, 12, 9), 1.5, 1.5);
	}
	p->restore();
}

/* Lignes du dock Cues et de la liste de la fenêtre d'édition : cue (nom en
 * gras, nombre d'éléments, pastille d'état) ou élément (badge du type, titre
 * et détails, temps à droite, barre de progression, destinations). */
class CueRowDelegate : public QStyledItemDelegate {
public:
	CueRowDelegate(QObject *parent, bool paintSelection) : QStyledItemDelegate(parent), selection(paintSelection) {}

	QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override
	{
		if (index.data(ROLE_KIND).toInt() == ROW_CUE)
			return QSize(option.rect.width(), 36);
		int h = 46;
		if (!index.data(ROLE_CHIPS).toStringList().isEmpty())
			h += 22;
		if (index.data(ROLE_PROGRESS).toDouble() >= 0.0 && index.data(ROLE_PROGRESS).isValid())
			h += 6;
		return QSize(option.rect.width(), h);
	}

	void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
	{
		p->save();
		p->setRenderHint(QPainter::Antialiasing);
		const QRect r = option.rect.adjusted(2, 1, -2, -1);
		const bool selected = option.state & QStyle::State_Selected;
		const bool hovered = option.state & QStyle::State_MouseOver;
		if (selection && (selected || hovered)) {
			p->setPen(Qt::NoPen);
			p->setBrush(selected ? Theme::SelectBg : Theme::Raised);
			p->drawRoundedRect(r, 6, 6);
		}
		QFont base = option.font;
		if (index.data(ROLE_KIND).toInt() == ROW_CUE)
			PaintCue(p, r, index, base, selected || hovered);
		else
			PaintStep(p, r, index, base, selected);
		p->restore();
	}

private:
	void PaintCue(QPainter *p, const QRect &r, const QModelIndex &index, QFont font, bool highlighted) const
	{
		const QString state = index.data(ROLE_STATE).toString();
		if (!highlighted && !selection) {
			p->setPen(QPen(state == "armed" ? Theme::Select : Theme::Line, 1));
			p->setBrush(Theme::Panel);
			p->drawRoundedRect(QRectF(r).adjusted(0.5, 0.5, -0.5, -0.5), 7, 7);
		}
		/* Flèche d'ouverture (zone cliquable de l'arbre). */
		const auto *view = qobject_cast<const QTreeView *>(parent());
		const bool open = view && view->isExpanded(index);
		const QRect arrow = TrailingIconDelegate::ArrowRect(r);
		p->setPen(QPen(Theme::TextSecondary, 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
		const QPointF c = QRectF(arrow).center();
		if (open) {
			p->drawLine(QPointF(c.x() - 4, c.y() - 2), QPointF(c.x(), c.y() + 2));
			p->drawLine(QPointF(c.x(), c.y() + 2), QPointF(c.x() + 4, c.y() - 2));
		} else if (view) {
			p->drawLine(QPointF(c.x() - 2, c.y() - 4), QPointF(c.x() + 2, c.y()));
			p->drawLine(QPointF(c.x() + 2, c.y()), QPointF(c.x() - 2, c.y() + 4));
		}
		int x = view ? arrow.right() + 4 : r.left() + 10;
		QFont bold = font;
		bold.setPixelSize(14);
		bold.setWeight(QFont::DemiBold);
		p->setFont(bold);
		p->setPen(Theme::Text);
		const QString title = index.data(ROLE_TITLE).toString();
		/* Cue en cours : petit triangle de lecture avant le nom. */
		if (state == "running") {
			Icons::Paint(p, QRectF(x, r.center().y() - 7, 14, 14), Icons::Play, Theme::PreviewText);
			x += 18;
		}
		/* Pastille à droite. */
		int right = r.right() - 8;
		if (state == "running" || state == "armed") {
			QFont small = font;
			small.setPixelSize(11);
			const QString pill = state == "running" ? Tr("MDS.CueRunningPill") : Tr("MDS.CueArmedPill");
			const int w = QFontMetrics(small).horizontalAdvance(pill) + 16;
			const QRect pr(right - w, r.center().y() - 9, w, 18);
			p->setPen(Qt::NoPen);
			p->setBrush(state == "running" ? Theme::PreviewBg : Theme::C(QColor(0x18, 0x26, 0x4A)));
			p->drawRoundedRect(pr, 9, 9);
			p->setFont(small);
			p->setPen(state == "running" ? Theme::PreviewText : Theme::C(QColor(0x9D, 0xBB, 0xFF)));
			p->drawText(pr, Qt::AlignCenter, pill);
			right = pr.left() - 8;
			p->setFont(bold);
			p->setPen(Theme::Text);
		}
		const QString count = index.data(ROLE_DETAIL).toString();
		QFont normal = font;
		normal.setPixelSize(12);
		const int countW = QFontMetrics(normal).horizontalAdvance(count) + 12;
		const QString shown =
			QFontMetrics(bold).elidedText(title, Qt::ElideRight, std::max(30, right - x - countW));
		p->drawText(QRect(x, r.top(), right - x, r.height()), Qt::AlignVCenter | Qt::AlignLeft, shown);
		x += QFontMetrics(bold).horizontalAdvance(shown) + 10;
		p->setFont(normal);
		p->setPen(Theme::TextMuted);
		p->drawText(QRect(x, r.top(), std::max(0, right - x), r.height()), Qt::AlignVCenter | Qt::AlignLeft,
			    count);
	}

	void PaintStep(QPainter *p, const QRect &r, const QModelIndex &index, QFont font, bool selected) const
	{
		const bool current = index.data(ROLE_CURRENT).toBool();
		if (current && !selected) {
			p->setPen(Qt::NoPen);
			p->setBrush(Theme::C(QColor(0x1C, 0x2A, 0x4A)));
			p->drawRoundedRect(r, 6, 6);
		}
		const int type = index.data(ROLE_STEP_TYPE).toInt();
		const bool audio = index.data(ROLE_AUDIO).toBool();
		QColor badgeBg = Theme::C(QColor(0x1F, 0x25, 0x33)), badgeFg = Theme::TextSecondary;
		if (type == CueStepMedia) {
			badgeBg = Theme::MediaBg;
			badgeFg = Theme::Media;
		} else if (type == CueStepStop) {
			badgeBg = Theme::StopBg;
			badgeFg = Theme::Stop;
		}
		const QRect badge(r.left() + 8, r.top() + 10, 26, 26);
		p->setPen(Qt::NoPen);
		p->setBrush(badgeBg);
		p->drawRoundedRect(badge, 6, 6);
		DrawTypeIcon(p, badge, type, audio, badgeFg);

		const int x = badge.right() + 10;
		int right = r.right() - 8;
		const QString rightText = index.data(ROLE_RIGHT).toString();
		/* État de l'étape : un signe en tête (⏱ ● ▶ ⏸) devient une icône
		 * au trait (les émojis sont dessinés en couleur par Windows). */
		QString shownRight = rightText;
		Icons::Kind rightIcon = Icons::Play;
		bool hasIcon = false;
		const struct {
			const char *glyph;
			Icons::Kind kind;
		} marks[] = {{"\u23F1", Icons::Timer},
			     {"\u25CF", Icons::Wait},
			     {"\u25B6", Icons::Play},
			     {"\u23F8", Icons::Pause}};
		for (const auto &m : marks) {
			const QString g = QString::fromUtf8(m.glyph);
			if (rightText.startsWith(g + " ")) {
				shownRight = rightText.mid(g.size() + 1);
				rightIcon = m.kind;
				hasIcon = true;
				break;
			}
		}
		QFont small = font;
		small.setPixelSize(11);
		QFont title = font;
		title.setPixelSize(13);
		title.setWeight(current ? QFont::DemiBold : QFont::Normal);
		if (!rightText.isEmpty()) {
			QFont rf = font;
			rf.setPixelSize(12);
			const int w = QFontMetrics(rf).horizontalAdvance(shownRight) + 4;
			p->setFont(rf);
			const QColor rc = Theme::C(QColor(0xC9, 0xD3, 0xE8));
			p->setPen(rc);
			p->drawText(QRect(right - w, r.top() + 6, w, 20), Qt::AlignRight | Qt::AlignVCenter,
				    shownRight);
			if (hasIcon)
				Icons::Paint(p, QRectF(right - w - 16, r.top() + 9, 14, 14), rightIcon, rc);
			right -= w + 8 + (hasIcon ? 18 : 0);
		}
		p->setFont(title);
		p->setPen(selected ? QColor(Qt::white) : Theme::Text);
		p->drawText(QRect(x, r.top() + 6, right - x, 20), Qt::AlignLeft | Qt::AlignVCenter,
			    QFontMetrics(title).elidedText(index.data(ROLE_TITLE).toString(), Qt::ElideRight,
							   std::max(20, right - x)));
		p->setFont(small);
		p->setPen(selected ? Theme::C(QColor(0xC2, 0xD0, 0xF0)) : Theme::TextMuted);
		p->drawText(QRect(x, r.top() + 24, r.right() - 8 - x, 16), Qt::AlignLeft | Qt::AlignVCenter,
			    QFontMetrics(small).elidedText(index.data(ROLE_DETAIL).toString(), Qt::ElideRight,
							   std::max(20, r.right() - 8 - x)));
		int y = r.top() + 44;
		const QVariant progress = index.data(ROLE_PROGRESS);
		if (progress.isValid() && progress.toDouble() >= 0.0) {
			const QRectF bar(x, y, r.right() - 8 - x, 3);
			p->setPen(Qt::NoPen);
			p->setBrush(Theme::Line);
			p->drawRoundedRect(bar, 1.5, 1.5);
			p->setBrush(Theme::Media);
			p->drawRoundedRect(QRectF(bar.left(), bar.top(),
						  bar.width() * std::clamp(progress.toDouble(), 0.0, 1.0),
						  bar.height()),
					   1.5, 1.5);
			y += 6;
		}
		const QStringList chips = index.data(ROLE_CHIPS).toStringList();
		int cx = x;
		for (const QString &chip : chips) {
			const int w = QFontMetrics(small).horizontalAdvance(chip) + 14;
			if (cx + w > r.right() - 8)
				break;
			const QRect cr(cx, y + 2, w, 18);
			p->setPen(Qt::NoPen);
			p->setBrush(Theme::C(QColor(0x23, 0x30, 0x4E)));
			p->drawRoundedRect(cr, 4, 4);
			p->setPen(Theme::C(QColor(0xC9, 0xD3, 0xE8)));
			p->drawText(cr, Qt::AlignCenter, chip);
			cx += w + 6;
		}
	}

	bool selection;
};

/* Destinations où une vidéo est montrée (étiquettes). */
QStringList ShownChips(const std::string &mediaId)
{
	QStringList chips;
	CueMedia::Info info;
	if (!CueMedia::Get(mediaId, info) || info.audioOnly)
		return chips;
	for (Destination *d : Manager::Get().Destinations()) {
		if (!d->Attached() || (d->IsMain() && d->Disabled()))
			continue;
		if (CueMedia::Shown(mediaId, d))
			chips << QString::fromStdString(d->Name());
	}
	return chips;
}

QString Clock(int64_t ms)
{
	if (ms < 0)
		ms = 0;
	const int64_t s = ms / 1000;
	return QString("%1:%2").arg(s / 60).arg(s % 60, 2, 10, QChar('0'));
}

/* Temps et progression d'un média en lecture (vide sinon). */
bool MediaProgress(const std::string &mediaId, QString &text, double &progress)
{
	if (!CueMedia::Playing(mediaId))
		return false;
	OBSSource src = CueMedia::SourceOf(mediaId);
	if (!src)
		return false;
	const int64_t t = obs_source_media_get_time(src);
	const int64_t d = obs_source_media_get_duration(src);
	text = QString("%1 / %2").arg(Clock(t), Clock(d));
	progress = d > 0 ? double(t) / double(d) : 0.0;
	return true;
}

void SetStepRoles(QTreeWidgetItem *child, QListWidgetItem *item, size_t index, const CueStep &step)
{
	CueMedia::Info info;
	const bool audio = step.type == CueStepMedia && CueMedia::Get(step.media, info) && info.audioOnly;
	auto set = [&](int role, const QVariant &v) {
		if (child)
			child->setData(0, role, v);
		if (item)
			item->setData(role, v);
	};
	set(ROLE_KIND, ROW_STEP);
	set(ROLE_STEP_TYPE, step.type);
	set(ROLE_MEDIA, QString::fromStdString(step.media));
	set(ROLE_TITLE, StepTitle(step));
	set(ROLE_DETAIL, StepDetail(index, step));
	set(ROLE_AUDIO, audio);
	set(ROLE_CHIPS, step.type == CueStepMedia ? ShownChips(step.media) : QStringList());
}

/* ---- Fenêtre d'édition d'une cue (refonte : liste + réglages) ---- */

class CueEditor : public QDialog {
public:
	CueEditor(QWidget *parent, const Cue &cue) : QDialog(parent), steps(cue.steps)
	{
		Theme::Apply(this);
		setWindowTitle(Tr("MDS.CueEditTitle"));
		resize(980, 620);
		auto *root = new QVBoxLayout(this);
		root->setContentsMargins(0, 0, 0, 0);
		root->setSpacing(0);

		auto *top = new QHBoxLayout();
		top->setContentsMargins(20, 14, 20, 14);
		auto *heading = new QLabel(Tr("MDS.CueEditTitle"), this);
		QFont hf = heading->font();
		hf.setPixelSize(16);
		hf.setWeight(QFont::DemiBold);
		heading->setFont(hf);
		top->addWidget(heading);
		top->addSpacing(16);
		auto *nameLabel = new QLabel(Tr("MDS.Name"), this);
		nameLabel->setProperty("mdsRole", "muted");
		top->addWidget(nameLabel);
		name = new QLineEdit(QString::fromStdString(cue.name), this);
		name->setFixedWidth(240);
		top->addWidget(name);
		top->addStretch(1);
		root->addLayout(top);
		root->addWidget(Line());

		auto *body = new QHBoxLayout();
		body->setContentsMargins(0, 0, 0, 0);
		body->setSpacing(0);
		root->addLayout(body, 1);

		/* Liste des éléments. */
		auto *left = new QWidget(this);
		left->setFixedWidth(400);
		auto *leftLayout = new QVBoxLayout(left);
		leftLayout->setContentsMargins(12, 12, 12, 12);
		list = new QListWidget(left);
		DockStyle::NoFocusFrame(list);
		list->setItemDelegate(new CueRowDelegate(list, true));
		list->setDragDropMode(QAbstractItemView::InternalMove);
		list->setDefaultDropAction(Qt::MoveAction);
		list->setSpacing(2);
		Theme::Style(list, "QListWidget { background: transparent; border: none; padding: 0; }"
				   "QListWidget::item { padding: 0; }");
		leftLayout->addWidget(list, 1);
		auto *buttons = new QHBoxLayout();
		auto *addScene = new QPushButton(QString::fromUtf8("＋ ") + Tr("MDS.CueScene"), left);
		auto *addMedia = new QPushButton(QString::fromUtf8("＋ ") + Tr("MDS.CueAddMediaShort"), left);
		auto *addStop = new QPushButton(QString::fromUtf8("＋ ") + Tr("MDS.CueStopTitle"), left);
		auto *remove = new QPushButton(left);
		Icons::Set(remove, Icons::Minus);
		remove->setToolTip(Tr("MDS.CueRemoveScene"));
		remove->setFixedWidth(34);
		buttons->addWidget(addScene);
		buttons->addWidget(addMedia);
		buttons->addWidget(addStop);
		buttons->addStretch(1);
		buttons->addWidget(remove);
		leftLayout->addLayout(buttons);
		body->addWidget(left);
		auto *sep = new QFrame(this);
		sep->setFixedWidth(1);
		Theme::Style(sep, "background: #1E222C;");
		body->addWidget(sep);

		/* Réglages de l'élément sélectionné. */
		auto *right = new QWidget(this);
		auto *rightLayout = new QVBoxLayout(right);
		rightLayout->setContentsMargins(22, 18, 22, 18);
		rightLayout->setSpacing(16);
		auto *headRow = new QHBoxLayout();
		title = new QLabel(right);
		QFont tf = title->font();
		tf.setPixelSize(15);
		tf.setWeight(QFont::DemiBold);
		title->setFont(tf);
		headRow->addWidget(title);
		pill = new QLabel(right);
		headRow->addWidget(pill);
		headRow->addStretch(1);
		properties = new QPushButton(Tr("MDS.CueMediaProperties"), right);
		headRow->addWidget(properties);
		rightLayout->addLayout(headRow);

		grid = new QGridLayout();
		grid->setHorizontalSpacing(16);
		grid->setVerticalSpacing(12);
		grid->setColumnMinimumWidth(0, 120);
		rightLayout->addLayout(grid);
		BuildFields(right);
		rightLayout->addStretch(1);
		hint = new QLabel(right);
		hint->setWordWrap(true);
		Theme::Style(hint,
			     "QLabel { background: #11141B; color: #A3A9B8; border-radius: 8px; padding: 10px 12px;"
			     " font-size: 12px; }");
		rightLayout->addWidget(hint);
		body->addWidget(right, 1);

		root->addWidget(Line());
		auto *box = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
		box->setContentsMargins(20, 12, 20, 12);
		box->button(QDialogButtonBox::Ok)->setText(Tr("MDS.Save"));
		box->button(QDialogButtonBox::Cancel)->setText(Tr("MDS.Cancel"));
		Theme::SetRole(box->button(QDialogButtonBox::Ok), "primary");
		connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
		connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
		root->addWidget(box);
		Dialogs::GuardEnterKey(this);

		connect(addScene, &QPushButton::clicked, this, [this]() {
			CueStep step;
			auto scenes = Manager::MainScenes();
			if (!scenes.empty())
				step.scene = obs_source_get_uuid(scenes.front());
			Append(step);
		});
		connect(addMedia, &QPushButton::clicked, this, [this]() {
			const QStringList files = QFileDialog::getOpenFileNames(this, Tr("MDS.CueAddMedia"), QString(),
										Tr("MDS.CueMediaFilter"));
			for (const QString &file : files) {
				const std::string id = CueMedia::Create(file.toStdString());
				if (id.empty())
					continue;
				CueStep step;
				step.type = CueStepMedia;
				step.media = id;
				Append(step);
			}
		});
		connect(addStop, &QPushButton::clicked, this, [this]() {
			CueStep step;
			step.type = CueStepStop;
			Append(step);
		});
		connect(remove, &QPushButton::clicked, this, [this]() {
			if (current < 0 || size_t(current) >= steps.size())
				return;
			steps.erase(steps.begin() + current);
			Rebuild(std::min(current, int(steps.size()) - 1));
		});
		connect(list, &QListWidget::currentRowChanged, this, [this](int row) { Select(row); });
		connect(list->model(), &QAbstractItemModel::rowsMoved, this, [this]() { Reorder(); });
		connect(properties, &QPushButton::clicked, this, [this]() {
			if (current < 0 || steps[size_t(current)].type != CueStepMedia)
				return;
			if (OBSSource src = CueMedia::SourceOf(steps[size_t(current)].media)) {
				if (TileWidget::openProperties)
					TileWidget::openProperties(src);
				else
					obs_frontend_open_source_properties(src);
			}
		});
		Rebuild(steps.empty() ? -1 : 0);
		/* La durée d'un média ajouté n'est connue qu'une fois le fichier
		 * ouvert : les lignes concernées sont mises à jour. */
		auto *durations = new QTimer(this);
		durations->setInterval(600);
		connect(durations, &QTimer::timeout, this, [this]() {
			for (int i = 0; i < list->count() && size_t(i) < steps.size(); i++) {
				const CueStep &st = steps[size_t(i)];
				if (st.type != CueStepMedia)
					continue;
				if (list->item(i)->data(ROLE_TITLE).toString() != StepTitle(st))
					RefreshItem(i);
			}
			if (current >= 0 && size_t(current) < steps.size() &&
			    steps[size_t(current)].type == CueStepMedia && durationLabel->text().isEmpty()) {
				const QString d = MediaDuration(steps[size_t(current)].media);
				if (!d.isEmpty()) {
					durationLabel->setText(Tr("MDS.CueMediaDuration").arg(d));
					durationLabel->setVisible(true);
				}
			}
		});
		durations->start();
	}

	/* Médias qu'un élément peut attendre (« À la fin de ») : les médias de
	 * la cue et le média des scènes de la cue. */
	void FillAfterCombo(size_t self)
	{
		afterCombo->clear();
		for (size_t i = 0; i < steps.size(); i++) {
			if (i == self)
				continue;
			const CueStep &st = steps[i];
			QString key, label;
			if (st.type == CueStepMedia) {
				key = QString::fromStdString(st.media);
				label = MediaName(st.media);
			} else if (st.type == CueStepScene && !st.scene.empty()) {
				key = QString::fromStdString(CueSceneMediaKey(st.scene));
				label = Tr("MDS.CueSceneMedia").arg(SceneNameOf(st.scene));
			}
			if (!key.isEmpty() && afterCombo->findData(key) < 0)
				afterCombo->addItem(label, key);
		}
	}

	QString Name() const { return name->text().trimmed(); }
	std::vector<CueStep> Collect() const { return steps; }

	/* Réglages des médias faits dans cette fenêtre, appliqués à
	 * l'enregistrement. */
	void ApplyMediaSettings() const
	{
		for (const auto &[id, f] : fades)
			CueMedia::SetFades(id, f.first, f.second);
		for (const auto &[id, where] : shown) {
			for (const auto &[d, on] : where)
				CueMedia::SetShown(id, d, on);
		}
	}

private:
	static QFrame *Line()
	{
		auto *line = new QFrame();
		line->setFixedHeight(1);
		Theme::Style(line, "background: #1E222C;");
		return line;
	}

	struct Row {
		QLabel *label = nullptr;
		QWidget *field = nullptr;
		void Show(bool on) const
		{
			label->setVisible(on);
			field->setVisible(on);
		}
	};

	Row AddRow(QWidget *parent, const QString &text, QWidget *field)
	{
		Row row;
		row.label = new QLabel(text, parent);
		row.label->setProperty("mdsRole", "muted");
		row.field = field;
		const int r = grid->rowCount();
		grid->addWidget(row.label, r, 0, Qt::AlignLeft | Qt::AlignVCenter);
		grid->addWidget(field, r, 1, Qt::AlignLeft | Qt::AlignVCenter);
		return row;
	}

	/* Deux boutons exclusifs (choix à deux options). */
	static QWidget *Segmented(QWidget *parent, QPushButton *&a, QPushButton *&b, const QString &ta,
				  const QString &tb)
	{
		auto *w = new QWidget(parent);
		auto *h = new QHBoxLayout(w);
		h->setContentsMargins(0, 0, 0, 0);
		h->setSpacing(0);
		a = new QPushButton(ta, w);
		b = new QPushButton(tb, w);
		for (QPushButton *btn : {a, b}) {
			btn->setCheckable(true);
			h->addWidget(btn);
		}
		a->setStyleSheet("QPushButton { border-top-right-radius: 0; border-bottom-right-radius: 0; }");
		Theme::Style(b, "QPushButton { border-top-left-radius: 0; border-bottom-left-radius: 0;"
				" border-left: none; }");
		auto *group = new QButtonGroup(w);
		group->setExclusive(true);
		group->addButton(a);
		group->addButton(b);
		return w;
	}

	void BuildFields(QWidget *p)
	{
		sceneCombo = new QComboBox(p);
		sceneCombo->setMinimumWidth(260);
		for (auto &s : Manager::MainScenes())
			sceneCombo->addItem(QString::fromUtf8(obs_source_get_name(s)),
					    QString::fromUtf8(obs_source_get_uuid(s)));
		rowScene = AddRow(p, Tr("MDS.CueScene"), sceneCombo);
		targetCombo = new QComboBox(p);
		targetCombo->setMinimumWidth(260);
		rowTarget = AddRow(p, Tr("MDS.CueStopTarget"), targetCombo);
		/* Départ : à la suite, sur GO, ou (Stop / Fondu) à la fin d'un
		 * média de la cue. */
		auto *startCell = new QWidget(p);
		auto *startLayout = new QHBoxLayout(startCell);
		startLayout->setContentsMargins(0, 0, 0, 0);
		startLayout->setSpacing(8);
		QWidget *seg =
			Segmented(startCell, startAuto, startGo, Tr("MDS.CueStartAfter"), Tr("MDS.CueStartGoShort"));
		startEnd = new QPushButton(Tr("MDS.CueStartMediaEnd"), seg);
		startEnd->setCheckable(true);
		Theme::Style(startEnd, "QPushButton { border-top-left-radius: 0; border-bottom-left-radius: 0;"
				       " border-left: none; }");
		Theme::Style(startGo, "QPushButton { border-radius: 0; border-left: none; }");
		seg->layout()->addWidget(startEnd);
		if (auto *group = seg->findChild<QButtonGroup *>())
			group->addButton(startEnd);
		startLayout->addWidget(seg);
		afterCombo = new QComboBox(startCell);
		afterCombo->setMinimumWidth(180);
		afterCombo->setToolTip(Tr("MDS.CueStartMediaEndTip"));
		startLayout->addWidget(afterCombo);
		rowStart = AddRow(p, Tr("MDS.CueStart"), startCell);
		startLaunch = new QLabel(Tr("MDS.CueStartLaunch"), p);
		grid->addWidget(startLaunch, grid->rowCount() - 1, 1, Qt::AlignLeft | Qt::AlignVCenter);
		auto *preCell = new QWidget(p);
		auto *preLayout = new QHBoxLayout(preCell);
		preLayout->setContentsMargins(0, 0, 0, 0);
		preLayout->setSpacing(12);
		preSpin = SecondsSpin(0, preCell);
		preLayout->addWidget(preSpin);
		/* Durée du média, pour régler les attentes. */
		durationLabel = new QLabel(preCell);
		durationLabel->setProperty("mdsRole", "muted");
		preLayout->addWidget(durationLabel);
		preLayout->addStretch(1);
		rowPre = AddRow(p, Tr("MDS.CuePreWait"), preCell);
		auto *trCell = new QWidget(p);
		auto *trLayout = new QHBoxLayout(trCell);
		trLayout->setContentsMargins(0, 0, 0, 0);
		transitionCombo = TransitionCombo(std::string(), trCell);
		durationSpin = new QSpinBox(trCell);
		durationSpin->setRange(0, 20000);
		durationSpin->setSingleStep(50);
		durationSpin->setSuffix(" ms");
		trLayout->addWidget(transitionCombo);
		trLayout->addWidget(durationSpin);
		rowTransition = AddRow(p, Tr("MDS.CueTransition"), trCell);
		auto *fadeCell = new QWidget(p);
		auto *fadeLayout = new QHBoxLayout(fadeCell);
		fadeLayout->setContentsMargins(0, 0, 0, 0);
		fadeIn = MsSpin(0, fadeCell);
		fadeIn->setPrefix(Tr("MDS.CueFadeInPrefix"));
		fadeIn->setToolTip(Tr("MDS.CueFadeInTip"));
		fadeOut = MsSpin(0, fadeCell);
		fadeOut->setPrefix(Tr("MDS.CueFadeOutPrefix"));
		fadeOut->setToolTip(Tr("MDS.CueFadeOutTip"));
		fadeLayout->addWidget(fadeIn);
		fadeLayout->addWidget(fadeOut);
		rowFades = AddRow(p, Tr("MDS.CueFades"), fadeCell);
		stopFade = MsSpin(-1, p);
		stopFade->setMinimum(-1);
		stopFade->setSpecialValueText(Tr("MDS.CueFadeOwn"));
		stopFade->setToolTip(Tr("MDS.CueStopFadeTip"));
		rowStopFade = AddRow(p, Tr("MDS.CueFadeShortTitle"), stopFade);
		auto *thenCell = new QWidget(p);
		auto *thenLayout = new QHBoxLayout(thenCell);
		thenLayout->setContentsMargins(0, 0, 0, 0);
		/* « Ensuite » : le post-délai. La fin d'un média se règle sur
		 * le départ de l'élément suivant (« À la fin de »). */
		postSpin = SecondsSpin(0, thenCell);
		thenLayout->addWidget(postSpin);
		rowThen = AddRow(p, Tr("MDS.CueThen"), thenCell);
		destBox = new QWidget(p);
		auto *destLayout = new QHBoxLayout(destBox);
		destLayout->setContentsMargins(0, 0, 0, 0);
		destLayout->setSpacing(12);
		rowDest = AddRow(p, Tr("MDS.CueShowIn"), destBox);
		auto *audioCell = new QWidget(p);
		auto *audioLayout = new QHBoxLayout(audioCell);
		audioLayout->setContentsMargins(0, 0, 0, 0);
		audioSummary = new QLabel(audioCell);
		auto *audioEdit = new QPushButton(Tr("MDS.CueAudioEdit"), audioCell);
		audioLayout->addWidget(audioSummary);
		audioLayout->addWidget(audioEdit);
		rowAudio = AddRow(p, Tr("MDS.CueAudioOutputs"), audioCell);
		connect(audioEdit, &QPushButton::clicked, this, [this]() {
			if (current < 0 || steps[size_t(current)].type != CueStepMedia)
				return;
			if (OBSSource src = CueMedia::SourceOf(steps[size_t(current)].media)) {
				AudioRouting::EditSource(this, src);
				audioSummary->setText(AudioRouting::Summary(src));
			}
		});

		auto store = [this]() {
			Store();
		};
		connect(sceneCombo, &QComboBox::currentIndexChanged, this, store);
		connect(targetCombo, &QComboBox::currentIndexChanged, this, store);
		connect(startAuto, &QPushButton::toggled, this, store);
		connect(startEnd, &QPushButton::toggled, this, store);
		connect(afterCombo, &QComboBox::currentIndexChanged, this, store);
		connect(preSpin, &QDoubleSpinBox::valueChanged, this, store);
		connect(transitionCombo, &QComboBox::currentIndexChanged, this, [this]() {
			UpdateDurationField(transitionCombo, durationSpin);
			Store();
		});
		connect(durationSpin, &QSpinBox::valueChanged, this, store);
		connect(fadeIn, &QSpinBox::valueChanged, this, store);
		connect(fadeOut, &QSpinBox::valueChanged, this, store);
		connect(stopFade, &QSpinBox::valueChanged, this, store);

		connect(postSpin, &QDoubleSpinBox::valueChanged, this, store);
	}

	static QSpinBox *MsSpin(int ms, QWidget *parent)
	{
		auto *spin = new QSpinBox(parent);
		spin->setRange(0, 20000);
		spin->setSingleStep(100);
		spin->setSuffix(" ms");
		spin->setValue(ms);
		return spin;
	}

	void Append(const CueStep &step)
	{
		steps.push_back(step);
		Rebuild(int(steps.size()) - 1);
	}

	void Rebuild(int select)
	{
		loading = true;
		list->clear();
		for (size_t i = 0; i < steps.size(); i++) {
			auto *item = new QListWidgetItem(list);
			item->setData(Qt::UserRole, int(i));
			SetStepRoles(nullptr, item, i, DisplayStep(i));
			item->setToolTip(StepText(i, steps[i]));
		}
		loading = false;
		if (select >= 0 && select < list->count())
			list->setCurrentRow(select);
		else
			Select(-1);
	}

	/* L'élément avec les fondus réglés ici (pas encore enregistrés). */
	CueStep DisplayStep(size_t i) const { return steps[i]; }

	void RefreshItem(int row)
	{
		if (row < 0 || row >= list->count())
			return;
		QListWidgetItem *item = list->item(row);
		SetStepRoles(nullptr, item, size_t(row), steps[size_t(row)]);
		if (steps[size_t(row)].type == CueStepMedia) {
			auto f = fades.find(steps[size_t(row)].media);
			if (f != fades.end())
				item->setData(ROLE_DETAIL,
					      StepStart(size_t(row), steps[size_t(row)]) + " · " +
						      QString("%1 %2 / %3")
							      .arg(Tr("MDS.CueFadeShort"), Seconds(f->second.first),
								   Seconds(f->second.second)));
		}
		list->viewport()->update();
	}

	void Reorder()
	{
		std::vector<CueStep> moved;
		for (int r = 0; r < list->count(); r++)
			moved.push_back(steps[size_t(list->item(r)->data(Qt::UserRole).toInt())]);
		steps = moved;
		Rebuild(list->currentRow());
	}

	void Select(int row)
	{
		current = row;
		loading = true;
		const bool valid = row >= 0 && size_t(row) < steps.size();
		const CueStep s = valid ? steps[size_t(row)] : CueStep();
		const int type = valid ? s.type : -1;
		title->setText(valid ? StepTitle(s) : Tr("MDS.CueNoElement"));
		properties->setVisible(type == CueStepMedia);
		CueMedia::Info info;
		const bool audio = type == CueStepMedia && CueMedia::Get(s.media, info) && info.audioOnly;
		pill->setVisible(valid);
		pill->setText(type == CueStepMedia  ? (audio ? Tr("MDS.CueAudioPill") : Tr("MDS.CueVideoPill"))
			      : type == CueStepStop ? Tr("MDS.CueStopTitle")
						    : Tr("MDS.CueScene"));
		Theme::Style(pill, QString("QLabel { background: %1; color: %2; border-radius: 9px; padding: 2px 9px;"
					   " font-size: 11px; }")
					   .arg(type == CueStepMedia  ? "#1A2540"
						: type == CueStepStop ? "#2A1A12"
								      : "#1F2533",
						type == CueStepMedia  ? "#9DBBFF"
						: type == CueStepStop ? "#F2A36B"
								      : "#A3A9B8"));
		rowScene.Show(type == CueStepScene);
		rowTarget.Show(type == CueStepStop);
		rowStart.Show(valid);
		rowPre.Show(valid);
		rowTransition.Show(type == CueStepScene);
		rowFades.Show(type == CueStepMedia);
		rowStopFade.Show(type == CueStepStop);
		rowThen.Show(valid);
		rowDest.Show(type == CueStepMedia && !audio);
		rowAudio.Show(type == CueStepMedia);

		if (valid) {
			const int si = sceneCombo->findData(QString::fromStdString(s.scene));
			sceneCombo->setCurrentIndex(si >= 0 ? si : 0);
			targetCombo->clear();
			targetCombo->addItem(Tr("MDS.CueAllMedia"), QString());
			for (const auto &m : CueMedia::All())
				targetCombo->addItem(QString::fromStdString(m.name), QString::fromStdString(m.id));
			const int ti = targetCombo->findData(QString::fromStdString(s.media));
			targetCombo->setCurrentIndex(ti >= 0 ? ti : 0);
			const bool first = row == 0;
			startAuto->parentWidget()->setVisible(!first);
			startLaunch->setVisible(first);
			/* Médias de cette cue qu'un Stop peut attendre. */
			FillAfterCombo(size_t(current));
			const bool canWait = afterCombo->count() > 0;
			startEnd->setVisible(canWait);
			const bool waitsMedia = canWait && !s.afterMedia.empty();
			const int ai = afterCombo->findData(QString::fromStdString(s.afterMedia));
			afterCombo->setCurrentIndex(ai >= 0 ? ai : 0);
			afterCombo->setVisible(waitsMedia && !first);
			startAuto->setChecked(!s.waitGo && !waitsMedia);
			startGo->setChecked(s.waitGo && !waitsMedia);
			startEnd->setChecked(waitsMedia);
			preSpin->setValue(s.preWaitMs / 1000.0);
			const int tri = transitionCombo->findData(QString::fromStdString(s.transition));
			transitionCombo->setCurrentIndex(tri >= 0 ? tri : 0);
			durationSpin->setValue(s.durationMs);
			UpdateDurationField(transitionCombo, durationSpin);
			transitionCombo->setEnabled(!first);
			if (first) {
				durationSpin->setEnabled(false);
				transitionCombo->setToolTip(Tr("MDS.CueFirstTransitionTip"));
			}
			int in = info.fadeInMs, out = info.fadeOutMs;
			if (auto f = fades.find(s.media); f != fades.end()) {
				in = f->second.first;
				out = f->second.second;
			}
			fadeIn->setValue(in);
			fadeOut->setValue(out);
			stopFade->setValue(s.fadeMs);
			postSpin->setValue(s.postWaitMs / 1000.0);
			const QString duration = type == CueStepMedia ? MediaDuration(s.media) : QString();
			durationLabel->setText(duration.isEmpty() ? QString()
								  : Tr("MDS.CueMediaDuration").arg(duration));
			durationLabel->setVisible(!duration.isEmpty());
			FillDestinations(s);
			if (type == CueStepMedia)
				audioSummary->setText(AudioRouting::Summary(CueMedia::SourceOf(s.media)));
		}
		hint->setVisible(type == CueStepMedia && !audio);
		hint->setText(Tr("MDS.CuePlacementHint"));
		loading = false;
	}

	void FillDestinations(const CueStep &s)
	{
		QLayout *l = destBox->layout();
		while (QLayoutItem *it = l->takeAt(0)) {
			delete it->widget();
			delete it;
		}
		if (s.type != CueStepMedia)
			return;
		const std::string id = s.media;
		for (Destination *d : Manager::Get().Destinations()) {
			if (!d->Attached() || (d->IsMain() && d->Disabled()))
				continue;
			auto *box = new QCheckBox(QString::fromStdString(d->Name()), destBox);
			bool on = CueMedia::Shown(id, d);
			if (auto w = shown.find(id); w != shown.end()) {
				if (auto e = w->second.find(d); e != w->second.end())
					on = e->second;
			}
			box->setChecked(on);
			connect(box, &QCheckBox::toggled, this, [this, id, d](bool checked) {
				shown[id][d] = checked;
				RefreshItem(current);
				if (current >= 0 && current < list->count()) {
					QStringList chips;
					for (Destination *x : Manager::Get().Destinations()) {
						if (!x->Attached() || (x->IsMain() && x->Disabled()))
							continue;
						bool v = CueMedia::Shown(id, x);
						if (auto w = shown.find(id); w != shown.end())
							if (auto e = w->second.find(x); e != w->second.end())
								v = e->second;
						if (v)
							chips << QString::fromStdString(x->Name());
					}
					list->item(current)->setData(ROLE_CHIPS, chips);
				}
			});
			l->addWidget(box);
		}
	}

	void Store()
	{
		if (loading || current < 0 || size_t(current) >= steps.size())
			return;
		CueStep &s = steps[size_t(current)];
		if (s.type == CueStepScene)
			s.scene = sceneCombo->currentData().toString().toStdString();
		if (s.type == CueStepStop)
			s.media = targetCombo->currentData().toString().toStdString();
		s.waitGo = current > 0 && startGo->isChecked();
		const bool waitsMedia = current > 0 && startEnd->isVisible() && startEnd->isChecked() &&
					afterCombo->count() > 0;
		s.afterMedia = waitsMedia ? afterCombo->currentData().toString().toStdString() : std::string();
		afterCombo->setVisible(waitsMedia);
		s.preWaitMs = int(preSpin->value() * 1000.0 + 0.5);
		if (s.type == CueStepScene) {
			s.transition = transitionCombo->currentData().toString().toStdString();
			s.durationMs = durationSpin->isEnabled() ? durationSpin->value() : 0;
		}
		if (s.type == CueStepMedia)
			fades[s.media] = {fadeIn->value(), fadeOut->value()};
		if (s.type == CueStepStop)
			s.fadeMs = stopFade->value();
		s.nextOnMediaEnd = false;
		s.postWaitMs = int(postSpin->value() * 1000.0 + 0.5);
		title->setText(StepTitle(s));
		RefreshItem(current);
	}

	std::vector<CueStep> steps;
	std::map<std::string, std::pair<int, int>> fades;
	std::map<std::string, std::map<Destination *, bool>> shown;
	int current = -1;
	bool loading = false;
	QLineEdit *name = nullptr;
	QListWidget *list = nullptr;
	QGridLayout *grid = nullptr;
	QLabel *title = nullptr;
	QLabel *pill = nullptr;
	QLabel *hint = nullptr;
	QPushButton *properties = nullptr;
	QComboBox *sceneCombo = nullptr;
	QComboBox *targetCombo = nullptr;
	QPushButton *startAuto = nullptr;
	QPushButton *startGo = nullptr;
	QPushButton *startEnd = nullptr;
	QComboBox *afterCombo = nullptr;
	QLabel *startLaunch = nullptr;
	QDoubleSpinBox *preSpin = nullptr;
	QLabel *durationLabel = nullptr;
	QComboBox *transitionCombo = nullptr;
	QSpinBox *durationSpin = nullptr;
	QSpinBox *fadeIn = nullptr;
	QSpinBox *fadeOut = nullptr;
	QSpinBox *stopFade = nullptr;

	QDoubleSpinBox *postSpin = nullptr;
	QWidget *destBox = nullptr;
	QLabel *audioSummary = nullptr;
	Row rowScene, rowTarget, rowStart, rowPre, rowTransition, rowFades, rowStopFade, rowThen, rowDest, rowAudio;
};

bool EditCueDialog(QWidget *parent, Cue &cue)
{
	CueEditor editor(parent, cue);
	/* Pas modale : les propriétés d'un média (fenêtre d'OBS) ouvertes
	 * depuis l'éditeur passent devant lui et restent utilisables. Le dock
	 * Cues attend la fin de l'édition. */
	editor.setWindowModality(Qt::NonModal);
	TileWidget::propertiesHost = &editor;
	/* Le contenu du dock est grisé pendant l'édition, mais pas le dock
	 * lui-même : l'éditeur est sa fenêtre enfant et serait grisé avec lui. */
	QList<QPointer<QWidget>> disabled;
	if (parent) {
		for (QWidget *w : parent->findChildren<QWidget *>(Qt::FindDirectChildrenOnly)) {
			if (w == &editor || w->isWindow() || !w->isEnabled())
				continue;
			w->setEnabled(false);
			disabled << w;
		}
	}
	QEventLoop loop;
	QObject::connect(&editor, &QDialog::finished, &loop, &QEventLoop::quit);
	editor.show();
	loop.exec();
	for (const QPointer<QWidget> &w : disabled)
		if (w)
			w->setEnabled(true);
	TileWidget::propertiesHost = nullptr;
	if (editor.result() != QDialog::Accepted) {
		/* Médias ajoutés puis abandonnés. */
		CueEngine::Get().CollectMedia();
		return false;
	}
	const QString n = editor.Name();
	if (!n.isEmpty())
		cue.name = n.toStdString();
	cue.steps = editor.Collect();
	editor.ApplyMediaSettings();
	return true;
}

} // namespace

/* ------------------------------------------------------------------ */

CuesPanel::CuesPanel(QWidget *parent) : QWidget(parent)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);

	/* En-tête (refonte) : GO, Stop, Tout arrêter, puis l'état. */
	auto *head = new QWidget(this);
	auto *headLayout = new QVBoxLayout(head);
	headLayout->setContentsMargins(10, 10, 10, 8);
	headLayout->setSpacing(8);
	auto *buttons = new QHBoxLayout();
	buttons->setSpacing(6);
	buttons->addStretch(1);
	auto *go = new QPushButton(Tr("MDS.CueGoButton"), head);
	Theme::SetRole(go, "go");
	go->setToolTip(Tr("MDS.CueGoNext"));
	go->setMinimumHeight(34);
	connect(go, &QPushButton::clicked, this, []() {
		if (Manager::Get().CuesEnabled())
			CueEngine::Get().GoNext();
	});
	/* Pause / Play (un seul bouton) : la cue en cours et ses médias. */
	pauseButton = new QPushButton(head);
	Icons::Set(pauseButton, Icons::Pause);
	pauseButton->setIconSize(QSize(16, 16));
	pauseButton->setToolTip(Tr("MDS.CuePause"));
	pauseButton->setFixedSize(34, 34);
	pauseButton->setEnabled(false);
	connect(pauseButton, &QPushButton::clicked, this, []() { CueEngine::Get().TogglePause(); });
	/* Stop : la cue en cours s'arrête, ses médias en fondu ; la scène ne
	 * change pas. */
	auto *stop = new QPushButton(head);
	Icons::Set(stop, Icons::Stop);
	stop->setIconSize(QSize(16, 16));
	stop->setToolTip(Tr("MDS.CueStop"));
	stop->setFixedSize(34, 34);
	connect(stop, &QPushButton::clicked, this, []() { CueEngine::Get().StopCue(); });
	auto *stopAll = new QPushButton(Tr("MDS.CueStopAllShort"), head);
	Theme::SetRole(stopAll, "danger");
	stopAll->setToolTip(Tr("MDS.CueStopAll"));
	stopAll->setMinimumHeight(34);
	connect(stopAll, &QPushButton::clicked, this, []() { CueEngine::Get().StopAll(); });
	buttons->addWidget(go);
	buttons->addWidget(pauseButton);
	buttons->addWidget(stop);
	buttons->addWidget(stopAll);
	headLayout->addLayout(buttons);
	status = new QLabel(head);
	status->setTextFormat(Qt::RichText);
	Theme::Style(status, "QLabel { background: #151821; color: #A3A9B8; border-radius: 8px; padding: 7px 10px;"
			     " font-size: 12px; }");
	headLayout->addWidget(status);
	/* Retouches d'un média en lecture faites en Aperçu : elles passent à
	 * l'antenne au prochain GO, ou tout de suite avec ce bouton. */
	applyButton = new QPushButton(Tr("MDS.CueApplyProgram"), head);
	applyButton->setToolTip(Tr("MDS.CueApplyProgramTip"));
	applyButton->setVisible(false);
	connect(applyButton, &QPushButton::clicked, this, [this]() {
		const std::string mediaId = CurrentMediaId();
		if (!mediaId.empty())
			CueMedia::ApplyToProgram(mediaId);
	});
	headLayout->addWidget(applyButton);
	layout->addWidget(head);

	tree = new OrganizerTree(this);
	tree->setContextMenuPolicy(Qt::CustomContextMenu);
	DockStyle::StyleTree(tree);
	/* Lignes dessinées par la refonte (hauteurs variables). */
	tree->setUniformRowHeights(false);
	tree->setItemDelegate(new CueRowDelegate(tree, false));
	tree->setProperty("mdsHighlight", QVariant());
	tree->setProperty("mdsHover", QVariant());
	tree->setMouseTracking(true);
	tree->onDelete = [this]() {
		RemoveSelected();
	};
	tree->onMove = [this](QTreeWidgetItem *target, int position) {
		MoveRows(target, position);
	};
	/* Fichiers déposés : médias ajoutés à la cue visée (ou nouvelle cue). */
	tree->onFilesDropped = [this](QTreeWidgetItem *target, const QStringList &files) {
		AddFiles(target, files);
	};

	CueEngine &engine = CueEngine::Get();
	/* Cliquer sur une cue l'arme : sa première scène passe en Aperçu. */
	connect(tree, &QTreeWidget::itemSelectionChanged, this, [this]() {
		if (refreshing)
			return;
		UpdateMediaEdit();
		UpdateState();
		QTreeWidgetItem *row = tree->currentItem();
		if (!row || !row->isSelected() || !Manager::Get().CuesEnabled())
			return;
		const std::string id = CurrentCueId();
		if (!id.empty() && id != CueEngine::Get().ArmedId())
			CueEngine::Get().Arm(id);
	});
	/* Clic sur la cue déjà sélectionnée (l'Aperçu a changé entre-temps) :
	 * elle repasse en Aperçu. */
	connect(tree, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *) {
		if (refreshing || !Manager::Get().CuesEnabled())
			return;
		const std::string id = CurrentCueId();
		if (!id.empty() && id != CueEngine::Get().ArmedId())
			CueEngine::Get().Arm(id);
	});
	/* Double-clic : propriétés d'un média, sinon la fenêtre de la cue. */
	connect(tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *) {
		const std::string mediaId = CurrentMediaId();
		if (OBSSource src = mediaId.empty() ? OBSSource() : CueMedia::SourceOf(mediaId)) {
			if (TileWidget::openProperties)
				TileWidget::openProperties(src);
			else
				obs_frontend_open_source_properties(src);
			return;
		}
		EditCue(CurrentCueId());
	});
	connect(tree, &QTreeWidget::customContextMenuRequested, this, [this](const QPoint &pos) {
		QMenu menu(this);
		connect(menu.addAction(Tr("MDS.CueNew")), &QAction::triggered, this, &CuesPanel::NewCue);
		const std::string id = CurrentCueId();
		const std::string mediaId = CurrentMediaId();
		if (OBSSource src = mediaId.empty() ? OBSSource() : CueMedia::SourceOf(mediaId)) {
			OBSWeakSource weak = OBSGetWeakRef(src);
			connect(menu.addAction(Tr("MDS.Properties")), &QAction::triggered, this, [weak]() {
				if (OBSSource s = OBSGetStrongRef(weak)) {
					if (TileWidget::openProperties)
						TileWidget::openProperties(s);
					else
						obs_frontend_open_source_properties(s);
				}
			});
			CueMedia::Info info;
			if (CueMedia::Get(mediaId, info) && !info.audioOnly) {
				QAction *apply = menu.addAction(Tr("MDS.CueApplyProgram"));
				apply->setEnabled(CueMedia::Pending(mediaId));
				connect(apply, &QAction::triggered, this,
					[mediaId]() { CueMedia::ApplyToProgram(mediaId); });
				QMenu *where = menu.addMenu(Tr("MDS.CueShowIn"));
				for (Destination *d : Manager::Get().Destinations()) {
					if (!d->Attached() || (d->IsMain() && d->Disabled()))
						continue;
					QAction *a = where->addAction(QString::fromStdString(d->Name()));
					a->setCheckable(true);
					a->setChecked(CueMedia::Shown(mediaId, d));
					connect(a, &QAction::toggled, this,
						[mediaId, d](bool on) { CueMedia::SetShown(mediaId, d, on); });
				}
			}
			menu.addSeparator();
		}
		if (!id.empty()) {
			connect(menu.addAction(Tr("MDS.CueEdit")), &QAction::triggered, this,
				[this, id]() { EditCue(id); });
			connect(menu.addAction(Tr("MDS.CueGo")), &QAction::triggered, this,
				[id]() { CueEngine::Get().Go(id, false); });
			menu.addSeparator();
			connect(menu.addAction(Tr("MDS.CueRemove")), &QAction::triggered, this,
				&CuesPanel::RemoveSelected);
		}
		if (CueEngine::Get().CanPause()) {
			menu.addSeparator();
			const bool paused = CueEngine::Get().Paused();
			connect(menu.addAction(Tr(paused ? "MDS.CueResume" : "MDS.CuePause")), &QAction::triggered,
				this, []() { CueEngine::Get().TogglePause(); });
			connect(menu.addAction(Tr("MDS.CueStop")), &QAction::triggered, this,
				[]() { CueEngine::Get().StopCue(); });
		}
		if (CueEngine::Get().Running() || CueMedia::AnyPlaying()) {
			connect(menu.addAction(Tr("MDS.CueStopAll")), &QAction::triggered, this,
				[]() { CueEngine::Get().StopAll(); });
		}
		menu.exec(tree->viewport()->mapToGlobal(pos));
	});
	connect(&engine, &CueEngine::cuesChanged, this, &CuesPanel::Refresh);
	connect(&engine, &CueEngine::stateChanged, this, &CuesPanel::UpdateState);
	connect(&engine, &CueEngine::progressChanged, this, &CuesPanel::UpdateState);
	connect(&Manager::Get(), &Manager::scenesChanged, this, &CuesPanel::Refresh);
	connect(CueMedia::Signals(), &CueMedia::Notifier::changed, this, &CuesPanel::UpdateState);
	connect(CueMedia::Signals(), &CueMedia::Notifier::stateChanged, this, &CuesPanel::UpdateState);

	QToolBar *bar = DockStyle::Toolbar(this);
	bar->setToolButtonStyle(Qt::ToolButtonTextOnly);
	QAction *newCue = bar->addAction(QString::fromUtf8("＋ ") + Tr("MDS.Cue"));
	newCue->setToolTip(Tr("MDS.CueNew"));
	connect(newCue, &QAction::triggered, this, [this]() { NewCue(); });
	QAction *newMedia = bar->addAction(QString::fromUtf8("＋ ") + Tr("MDS.CueAddMediaShort"));
	newMedia->setToolTip(Tr("MDS.CueAddMedia"));
	connect(newMedia, &QAction::triggered, this, [this]() { AddMediaToCurrent(); });
	bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
	QAction *edit = bar->addAction(QString());
	Icons::Set(edit, Icons::Gear);
	edit->setToolTip(Tr("MDS.CueEdit"));
	connect(edit, &QAction::triggered, this, [this]() { EditCue(CurrentCueId()); });
	QAction *del = bar->addAction(QString());
	Icons::Set(del, Icons::Minus);
	del->setToolTip(Tr("MDS.CueRemove"));
	connect(del, &QAction::triggered, this, [this]() { RemoveSelected(); });
	auto *spacer = new QWidget(bar);
	spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
	bar->addWidget(spacer);
	QAction *up = bar->addAction(QString());
	Icons::Set(up, Icons::Up);
	up->setToolTip(Tr("MDS.MoveUp"));
	connect(up, &QAction::triggered, this, [this]() { MoveCue(-1); });
	QAction *down = bar->addAction(QString());
	Icons::Set(down, Icons::Down);
	down->setToolTip(Tr("MDS.MoveDown"));
	connect(down, &QAction::triggered, this, [this]() { MoveCue(1); });

	/* Médias qui jouent après leur cue : temps et barre mis à jour. */
	auto *ticker = new QTimer(this);
	ticker->setInterval(500);
	connect(ticker, &QTimer::timeout, this, [this]() {
		if (CueMedia::AnyPlaying())
			UpdateState();
	});
	ticker->start();

	layout->addWidget(tree, 1);
	layout->addWidget(bar);
	Refresh();
}

std::string CuesPanel::CurrentMediaId() const
{
	QTreeWidgetItem *row = tree->currentItem();
	if (!row || !row->parent() || row->data(0, ROLE_STEP_TYPE).toInt() != CueStepMedia)
		return {};
	return row->data(0, ROLE_MEDIA).toString().toStdString();
}

/* Élément média (vidéo) sélectionné : réglage de sa position dans les
 * Aperçus ; sinon, fin du réglage. */
void CuesPanel::UpdateMediaEdit()
{
	QTreeWidgetItem *row = tree->currentItem();
	const std::string mediaId = row && row->isSelected() ? CurrentMediaId() : std::string();
	if (mediaId.empty())
		CueMedia::EndEdit();
	else
		CueMedia::BeginEdit(mediaId);
}

void CuesPanel::AddFiles(QTreeWidgetItem *target, const QStringList &files)
{
	std::vector<CueStep> added;
	for (const QString &file : files) {
		const std::string id = CueMedia::Create(file.toStdString());
		if (id.empty())
			continue;
		CueStep step;
		step.type = CueStepMedia;
		step.media = id;
		added.push_back(step);
	}
	if (added.empty())
		return;
	auto cues = CueEngine::Get().Cues();
	std::string cueId;
	if (target) {
		QTreeWidgetItem *top = target->parent() ? target->parent() : target;
		cueId = top->data(0, Qt::UserRole).toString().toStdString();
	}
	bool found = false;
	for (auto &c : cues) {
		if (c.id != cueId)
			continue;
		c.steps.insert(c.steps.end(), added.begin(), added.end());
		found = true;
	}
	if (!found) {
		/* Zone vide : une nouvelle cue, au nom du premier fichier. */
		Cue cue;
		cue.id = CueEngine::NewId();
		cue.name = QFileInfo(files.front()).completeBaseName().toStdString();
		cue.steps = added;
		cueId = cue.id;
		cues.push_back(cue);
	}
	CueEngine::Get().SetCues(cues);
	/* La cue s'ouvre pour montrer ses nouveaux éléments. */
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		if (tree->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString() == cueId)
			tree->topLevelItem(i)->setExpanded(true);
	}
}

std::string CuesPanel::CurrentCueId() const
{
	QTreeWidgetItem *row = tree->currentItem();
	if (!row)
		return {};
	if (row->parent())
		row = row->parent();
	return row->data(0, Qt::UserRole).toString().toStdString();
}

void CuesPanel::Refresh()
{
	const std::string current = CurrentCueId();
	/* Élément sélectionné (média en cours de réglage, par exemple). */
	int currentStep = -1;
	if (QTreeWidgetItem *row = tree->currentItem(); row && row->parent() && row->isSelected())
		currentStep = row->parent()->indexOfChild(row);
	std::set<std::string> expanded;
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		if (tree->topLevelItem(i)->isExpanded())
			expanded.insert(tree->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString());
	}

	refreshing = true;
	const QSignalBlocker blocker(tree);
	tree->clear();
	for (const Cue &cue : CueEngine::Get().Cues()) {
		auto *row = new QTreeWidgetItem();
		row->setText(0, QString::fromStdString(cue.name));
		row->setData(0, Qt::UserRole, QString::fromStdString(cue.id));
		row->setData(0, Qt::UserRole + 1, ROW_CUE);
		row->setData(0, ROLE_TITLE, QString::fromStdString(cue.name));
		row->setData(0, ROLE_DETAIL, Tr("MDS.CueElementCount").arg(cue.steps.size()));
		row->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled | Qt::ItemIsDragEnabled);
		row->setData(0, OrganizerTree::ContainerRole, true);
		for (size_t i = 0; i < cue.steps.size(); i++) {
			auto *child = new QTreeWidgetItem();
			child->setText(0, StepText(i, cue.steps[i]));
			child->setToolTip(0, child->text(0));
			SetStepRoles(child, nullptr, i, cue.steps[i]);
			child->setFlags(Qt::ItemIsSelectable | Qt::ItemIsEnabled);
			row->addChild(child);
		}
		tree->addTopLevelItem(row);
		row->setExpanded(expanded.count(cue.id) > 0);
		if (cue.id == current) {
			if (currentStep >= 0 && currentStep < row->childCount())
				tree->setCurrentItem(row->child(currentStep));
			else
				tree->setCurrentItem(row);
		}
	}
	refreshing = false;
	UpdateMediaEdit();
	UpdateState();
}

/* Cue armée (en Aperçu) en gras, cue et étape en cours marquées « ▶ ». */
void CuesPanel::UpdateState()
{
	const CueEngine &engine = CueEngine::Get();
	const QSignalBlocker blocker(tree);
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		QTreeWidgetItem *row = tree->topLevelItem(i);
		const std::string id = row->data(0, Qt::UserRole).toString().toStdString();
		const Cue *cue = engine.Find(id);
		if (!cue)
			continue;
		const bool running = engine.RunningId() == id;
		if (running && !row->isExpanded())
			row->setExpanded(true);
		const QString state = running ? "running" : (engine.ArmedId() == id ? "armed" : QString());
		if (row->data(0, ROLE_STATE).toString() != state)
			row->setData(0, ROLE_STATE, state);
		for (int k = 0; k < row->childCount() && size_t(k) < cue->steps.size(); k++) {
			QTreeWidgetItem *child = row->child(k);
			const bool current = running && engine.RunningStep() == k;
			const CueStep &step = cue->steps[size_t(k)];
			QString right;
			double progress = -1.0;
			QString time;
			double p = 0.0;
			/* Média en lecture (il peut jouer après la fin de sa cue). */
			if (step.type == CueStepMedia && MediaProgress(step.media, time, p)) {
				right = time;
				progress = p;
			}
			/* Étape en cours sans média : son état (attente…). */
			if (current && right.isEmpty())
				right = engine.StatusText();
			if (child->data(0, ROLE_CURRENT).toBool() != current)
				child->setData(0, ROLE_CURRENT, current);
			if (child->data(0, ROLE_RIGHT).toString() != right)
				child->setData(0, ROLE_RIGHT, right);
			if (child->data(0, ROLE_PROGRESS).toDouble() != progress)
				child->setData(0, ROLE_PROGRESS, progress);
		}
	}
	UpdateStatus();
	tree->viewport()->update();
}

/* Ligne d'état sous GO : cue en cours, ou prochaine cue armée. */
void CuesPanel::UpdateStatus()
{
	if (!status)
		return;
	const CueEngine &engine = CueEngine::Get();
	if (applyButton) {
		const std::string mediaId = CurrentMediaId();
		applyButton->setVisible(!mediaId.empty() && CueMedia::Pending(mediaId));
	}
	if (pauseButton) {
		const bool paused = engine.Paused();
		pauseButton->setEnabled(engine.CanPause());
		Icons::Set(pauseButton, paused ? Icons::Play : Icons::Pause);
		pauseButton->setToolTip(Tr(paused ? "MDS.CueResume" : "MDS.CuePause"));
	}
	QString text;
	if (engine.Paused()) {
		text = Theme::Css("<span style=\"color:#F2C46B\">&#9679;</span>&nbsp; ") + Tr("MDS.CueStatusPaused");
	} else if (const Cue *cue = engine.Find(engine.RunningId())) {
		text = Theme::Css("<span style=\"color:#FF8A82\">&#9679;</span>&nbsp; ") +
		       Tr("MDS.CueStatusRunning")
			       .arg(QString::fromStdString(cue->name).toHtmlEscaped())
			       .arg(engine.RunningStep() + 1)
			       .arg(cue->steps.size());
	} else if (const Cue *armed = engine.Find(engine.ArmedId())) {
		text = Theme::Css("<span style=\"color:#7FB2FF\">&#9679;</span>&nbsp; ") +
		       Tr("MDS.CueStatusNext").arg(QString::fromStdString(armed->name).toHtmlEscaped());
	} else {
		text = Tr("MDS.CueStatusIdle");
	}
	if (status->text() != text)
		status->setText(text);
}

/* « + Média » : fichiers ajoutés à la cue sélectionnée (ou nouvelle cue). */
void CuesPanel::AddMediaToCurrent()
{
	const QStringList files =
		QFileDialog::getOpenFileNames(this, Tr("MDS.CueAddMedia"), QString(), Tr("MDS.CueMediaFilter"));
	if (files.isEmpty())
		return;
	AddFiles(tree->currentItem(), files);
}

void CuesPanel::NewCue()
{
	Cue cue;
	cue.id = CueEngine::NewId();
	cue.name = QString("%1 %2").arg(Tr("MDS.Cue")).arg(CueEngine::Get().Cues().size() + 1).toStdString();
	/* Les scènes sélectionnées dans le dock Scènes servent de départ. */
	if (selectedScenes) {
		for (const std::string &uuid : selectedScenes()) {
			CueStep step;
			step.scene = uuid;
			cue.steps.push_back(step);
		}
	}
	if (!EditCueDialog(this, cue))
		return;
	auto cues = CueEngine::Get().Cues();
	cues.push_back(cue);
	CueEngine::Get().SetCues(cues);
}

void CuesPanel::EditCue(const std::string &id)
{
	const Cue *found = CueEngine::Get().Find(id);
	if (!found)
		return;
	Cue cue = *found;
	if (!EditCueDialog(this, cue))
		return;
	auto cues = CueEngine::Get().Cues();
	for (auto &c : cues) {
		if (c.id == id)
			c = cue;
	}
	CueEngine::Get().SetCues(cues);
}

void CuesPanel::RemoveSelected()
{
	std::set<std::string> ids;
	for (QTreeWidgetItem *row : tree->selectedItems()) {
		QTreeWidgetItem *top = row->parent() ? row->parent() : row;
		ids.insert(top->data(0, Qt::UserRole).toString().toStdString());
	}
	if (ids.empty())
		return;
	const QString question = ids.size() == 1 ? Tr("MDS.CueConfirmRemove")
						 : Tr("MDS.CueConfirmRemoveMany").arg(int(ids.size()));
	if (QMessageBox::question(this, Tr("MDS.CueRemove"), question) != QMessageBox::Yes)
		return;
	auto cues = CueEngine::Get().Cues();
	if (ids.count(CueEngine::Get().RunningId()))
		CueEngine::Get().Stop();
	cues.erase(std::remove_if(cues.begin(), cues.end(), [&](const Cue &c) { return ids.count(c.id) > 0; }),
		   cues.end());
	CueEngine::Get().SetCues(cues);
}

void CuesPanel::MoveCue(int delta)
{
	const std::string id = CurrentCueId();
	auto cues = CueEngine::Get().Cues();
	for (size_t i = 0; i < cues.size(); i++) {
		if (cues[i].id != id)
			continue;
		const long target = long(i) + delta;
		if (target < 0 || size_t(target) >= cues.size())
			return;
		std::swap(cues[i], cues[size_t(target)]);
		CueEngine::Get().SetCues(cues);
		return;
	}
}

/* Glisser-déposer : seules les cues se déplacent (pas leurs étapes). */
void CuesPanel::MoveRows(QTreeWidgetItem *target, int position)
{
	std::vector<std::string> dragged;
	for (int i = 0; i < tree->topLevelItemCount(); i++) {
		if (tree->topLevelItem(i)->isSelected())
			dragged.push_back(tree->topLevelItem(i)->data(0, Qt::UserRole).toString().toStdString());
	}
	if (dragged.empty())
		return;
	auto cues = CueEngine::Get().Cues();
	std::vector<Cue> moving;
	std::vector<Cue> rest;
	for (const Cue &c : cues) {
		if (std::find(dragged.begin(), dragged.end(), c.id) != dragged.end())
			moving.push_back(c);
		else
			rest.push_back(c);
	}
	size_t insertAt = rest.size();
	if (target && position != OrganizerTree::DropViewport) {
		QTreeWidgetItem *top = target->parent() ? target->parent() : target;
		const std::string anchor = top->data(0, Qt::UserRole).toString().toStdString();
		const bool below = position == OrganizerTree::DropBelow || target->parent() != nullptr;
		for (size_t i = 0; i < rest.size(); i++) {
			if (rest[i].id == anchor)
				insertAt = i + (below ? 1 : 0);
		}
		if (std::find(dragged.begin(), dragged.end(), anchor) != dragged.end())
			return;
	}
	rest.insert(rest.begin() + long(insertAt), moving.begin(), moving.end());
	CueEngine::Get().SetCues(rest);
}
