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

#include "media-controls.hpp"
#include "graphics.hpp"
#include "cue-media.hpp"
#include "icons.hpp"
#include "text.hpp"
#include "theme.hpp"

#include <obs-frontend-api.h>

#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSlider>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>
#include <cstring>

namespace {

/* Seulement les sources média (fichier vidéo / audio, liste VLC) : pas
 * les images, pages web ni textes, même s'ils se pilotent. */
bool IsMedia(obs_source_t *src)
{
	if (!src || !(obs_source_get_output_flags(src) & OBS_SOURCE_CONTROLLABLE_MEDIA))
		return false;
	const char *id = obs_source_get_unversioned_id(src);
	return id && (strcmp(id, "ffmpeg_source") == 0 || strcmp(id, "vlc_source") == 0);
}

/* Scène (de la liste d'OBS) qui contient la source, pour la nommer. */
QString SceneOf(obs_source_t *src)
{
	QString found;
	struct obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	const char *name = obs_source_get_name(src);
	for (size_t i = 0; i < scenes.sources.num && found.isEmpty() && name; i++) {
		obs_scene_t *scene = obs_scene_from_source(scenes.sources.array[i]);
		if (scene && obs_scene_find_source_recursive(scene, name))
			found = QString::fromUtf8(obs_source_get_name(scenes.sources.array[i]));
	}
	obs_frontend_source_list_free(&scenes);
	return found;
}

bool Active(obs_source_t *src)
{
	const obs_media_state state = obs_source_media_get_state(src);
	return state == OBS_MEDIA_STATE_PLAYING || state == OBS_MEDIA_STATE_BUFFERING ||
	       state == OBS_MEDIA_STATE_OPENING;
}

QToolButton *IconButton(QWidget *parent, Icons::Kind kind, const QString &tip)
{
	auto *b = new QToolButton(parent);
	Icons::Set(b, kind);
	b->setIconSize(QSize(16, 16));
	b->setToolTip(tip);
	b->setAutoRaise(true);
	return b;
}

} // namespace

MediaRow::MediaRow(obs_source_t *src, const QString &tag_, QWidget *parent)
	: QWidget(parent),
	  source(OBSGetWeakRef(src)),
	  raw(src),
	  tag(tag_)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 2, 0, 4);
	layout->setSpacing(2);
	auto *top = new QHBoxLayout();
	top->setSpacing(6);
	nameLabel = new QLabel(this);
	nameLabel->setTextFormat(Qt::RichText);
	top->addWidget(nameLabel, 1, Qt::AlignTop);
	remainLabel = new QLabel(this);
	remainLabel->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
	QFont big = remainLabel->font();
	big.setPixelSize(26);
	big.setWeight(QFont::DemiBold);
	remainLabel->setFont(big);
	top->addWidget(remainLabel);
	layout->addLayout(top);

	auto *row = new QHBoxLayout();
	row->setSpacing(2);
	restartButton = IconButton(this, Icons::Restart, Tr("MDS.MediaRestart"));
	playButton = IconButton(this, Icons::Play, Tr("MDS.MediaPlayPause"));
	stopButton = IconButton(this, Icons::Stop, Tr("MDS.MediaStop"));
	row->addWidget(restartButton);
	row->addWidget(playButton);
	row->addWidget(stopButton);
	slider = new QSlider(Qt::Horizontal, this);
	slider->setRange(0, 1000);
	row->addWidget(slider, 1);
	layout->addLayout(row);
	auto *bottom = new QHBoxLayout();
	bottom->setContentsMargins(restartButton->sizeHint().width() * 3 + 6, 0, 0, 0);
	timeLabel = new QLabel(this);
	timeLabel->setProperty("mdsRole", "muted");
	noteLabel = new QLabel(this);
	noteLabel->setProperty("mdsRole", "muted");
	bottom->addWidget(timeLabel);
	bottom->addStretch(1);
	bottom->addWidget(noteLabel);
	layout->addLayout(bottom);

	connect(restartButton, &QToolButton::clicked, this, [this]() {
		if (OBSSource s = OBSGetStrongRef(source))
			obs_source_media_restart(s);
	});
	connect(playButton, &QToolButton::clicked, this, [this]() {
		OBSSource s = OBSGetStrongRef(source);
		if (!s)
			return;
		const obs_media_state state = obs_source_media_get_state(s);
		if (state == OBS_MEDIA_STATE_PLAYING)
			obs_source_media_play_pause(s, true);
		else if (state == OBS_MEDIA_STATE_PAUSED && obs_source_media_get_time(s) > 0)
			obs_source_media_play_pause(s, false);
		else
			/* Jamais lancé (média ajouté, mis en pause sur sa première
			 * image, pas encore passé à l'antenne) : reprendre la pause
			 * ne lirait rien. On le lance depuis le début. */
			obs_source_media_restart(s);
	});
	connect(stopButton, &QToolButton::clicked, this, [this]() {
		OBSSource s = OBSGetStrongRef(source);
		if (!s)
			return;
		/* Média de cue : arrêt avec son fondu, comme un Stop de cue. */
		const std::string id = CueMedia::IdOf(s);
		if (!id.empty())
			CueMedia::FadeOut(id);
		else
			obs_source_media_stop(s);
	});
	connect(slider, &QSlider::sliderPressed, this, [this]() { seeking = true; });
	connect(slider, &QSlider::sliderReleased, this, [this]() {
		seeking = false;
		OBSSource s = OBSGetStrongRef(source);
		if (!s)
			return;
		const int64_t duration = obs_source_media_get_duration(s);
		if (duration > 0)
			obs_source_media_set_time(s, duration * slider->value() / 1000);
	});
	Poll();
}

void MediaRow::Poll()
{
	OBSSource s = OBSGetStrongRef(source);
	if (!s)
		return;
	const QString name = QString::fromUtf8(obs_source_get_name(s)).toHtmlEscaped();
	const QString text = tag.isEmpty() ? QString("<b>%1</b>").arg(name)
					   : QString("<b>%1</b>&nbsp;&nbsp;<span style=\"color:%2\">· %3</span>")
						     .arg(name, Theme::TextMuted.name(), tag.toHtmlEscaped());
	if (nameLabel->text() != text)
		nameLabel->setText(text);
	const obs_media_state state = obs_source_media_get_state(s);
	const bool paused = state == OBS_MEDIA_STATE_PAUSED;
	Icons::Set(playButton, state == OBS_MEDIA_STATE_PLAYING ? Icons::Pause : Icons::Play);
	const int64_t duration = obs_source_media_get_duration(s);
	const int64_t time = obs_source_media_get_time(s);
	timeLabel->setText(MediaControls::FormatTime(time) + " / " + MediaControls::FormatTime(duration));
	if (!seeking && duration > 0)
		slider->setValue(int(time * 1000 / duration));

	/* Temps restant : ambre dans les 10 dernières secondes, rouge dans les
	 * 5 dernières, gris en pause. */
	const int64_t left = duration > 0 ? std::max<int64_t>(0, duration - time) : 0;
	const QString remain = duration > 0 ? QString::fromUtf8("\u2212") + MediaControls::FormatTime(left) : QString();
	if (remainLabel->text() != remain)
		remainLabel->setText(remain);
	const QColor color = paused                           ? Theme::TextMuted
			     : (duration > 0 && left < 5000)  ? Theme::ProgramText
			     : (duration > 0 && left < 10000) ? Theme::WarningText
							      : Theme::Text;
	const QString style = QString("color: %1;").arg(color.name());
	if (remainLabel->styleSheet() != style)
		remainLabel->setStyleSheet(style);
	OBSDataAutoRelease settings = obs_source_get_settings(s);
	const bool looping = settings && obs_data_get_bool(settings, "looping");
	const QString note = paused ? Tr("MDS.MediaPausedNote") : looping ? Tr("MDS.MediaLoopNote") : QString();
	if (noteLabel->text() != note)
		noteLabel->setText(note);
}

MediaControls::MediaControls(QWidget *parent) : QWidget(parent)
{
	auto *outer = new QVBoxLayout(this);
	outer->setContentsMargins(0, 0, 0, 0);
	auto *scroll = new QScrollArea(this);
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	auto *inner = new QWidget(scroll);
	inner->setAutoFillBackground(false);
	auto *layout = new QVBoxLayout(inner);
	layout->setContentsMargins(6, 4, 6, 4);
	layout->setSpacing(4);
	emptyLabel = new QLabel(Tr("MDS.NoMediaSelected"), inner);
	emptyLabel->setProperty("mdsRole", "muted");
	layout->addWidget(emptyLabel);
	rowsLayout = new QVBoxLayout();
	rowsLayout->setSpacing(6);
	layout->addLayout(rowsLayout);
	layout->addStretch(1);
	scroll->setWidget(inner);
	scroll->setStyleSheet("QScrollArea, QScrollArea > QWidget > QWidget { background: transparent; }");
	outer->addWidget(scroll);

	auto *timer = new QTimer(this);
	connect(timer, &QTimer::timeout, this, &MediaControls::Poll);
	timer->start(200);
	Poll();
}

QString MediaControls::FormatTime(int64_t ms)
{
	if (ms < 0)
		ms = 0;
	const int64_t total = ms / 1000;
	const int64_t h = total / 3600;
	const int64_t m = (total / 60) % 60;
	const int64_t sec = total % 60;
	if (h > 0)
		return QString("%1:%2:%3").arg(h).arg(m, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'));
	return QString("%1:%2").arg(m, 2, 10, QChar('0')).arg(sec, 2, 10, QChar('0'));
}

void MediaControls::SetSource(obs_source_t *src)
{
	selected = IsMedia(src) ? OBSGetWeakRef(src) : OBSWeakSource();
	Poll();
}

void MediaControls::Poll()
{
	/* Candidats : la sélection, les médias qui jouent, ceux restés en pause. */
	std::vector<OBSSource> found;
	auto push = [&found](obs_source_t *src) {
		if (!src)
			return;
		for (auto &s : found) {
			if (s.Get() == src)
				return;
		}
		found.emplace_back(src);
	};
	OBSSource sel = OBSGetStrongRef(selected);
	if (sel)
		push(sel);
	std::vector<OBSSource> active;
	obs_enum_sources(
		[](void *param, obs_source_t *src) {
			if (IsMedia(src) && Active(src))
				static_cast<std::vector<OBSSource> *>(param)->emplace_back(src);
			return true;
		},
		&active);
	for (const OBSSource &s : CueMedia::Sources()) {
		const std::string id = CueMedia::IdOf(s);
		if (!id.empty() && CueMedia::Playing(id))
			active.emplace_back(s);
	}
	/* Médias des graphismes visibles (à l'antenne, ou en Aperçu sur leur
	 * première image : on peut les lancer d'ici). */
	for (const OBSSource &s : Graphics::ShownMedia())
		active.emplace_back(s);
	for (auto &s : active)
		push(s);
	/* En pause : gardé tant qu'il n'est ni arrêté ni fini. */
	for (auto it = sticky.begin(); it != sticky.end();) {
		OBSSource s = OBSGetStrongRef(*it);
		if (!s || obs_source_media_get_state(s) != OBS_MEDIA_STATE_PAUSED) {
			it = sticky.erase(it);
			continue;
		}
		push(s);
		++it;
	}
	for (auto &s : found) {
		if (s.Get() != sel.Get() && obs_source_media_get_state(s) == OBS_MEDIA_STATE_PAUSED) {
			bool known = false;
			for (auto &w : sticky)
				known = known || obs_weak_source_references_source(w, s);
			if (!known)
				sticky.push_back(OBSGetWeakRef(s));
		}
	}

	std::vector<obs_source_t *> order;
	for (auto &s : found)
		order.push_back(s.Get());
	if (order != shown) {
		for (MediaRow *r : rows)
			delete r;
		rows.clear();
		for (auto &s : found) {
			const bool cue = !CueMedia::IdOf(s).empty();
			const QString tag = cue                      ? Tr("MDS.MediaCueTag")
					    : Graphics::IsGraphic(s) ? Tr("MDS.MediaGraphicTag")
					    : s.Get() == sel.Get()
						    ? SceneOf(s).isEmpty() ? Tr("MDS.MediaSelectedTag") : SceneOf(s)
						    : SceneOf(s);
			auto *row = new MediaRow(s, tag, this);
			rowsLayout->addWidget(row);
			rows.push_back(row);
		}
		shown = order;
	}
	emptyLabel->setVisible(rows.empty());
	for (MediaRow *r : rows)
		r->Poll();
}
