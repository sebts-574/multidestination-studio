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

#include <QHBoxLayout>
#include <QLabel>
#include <QScrollArea>
#include <QSlider>
#include <QTimer>
#include <QToolButton>
#include <QVBoxLayout>

#include <algorithm>

namespace {

bool IsMedia(obs_source_t *src)
{
	return src && (obs_source_get_output_flags(src) & OBS_SOURCE_CONTROLLABLE_MEDIA);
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
	nameLabel = new QLabel(this);
	layout->addWidget(nameLabel);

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
	timeLabel = new QLabel(this);
	row->addWidget(timeLabel);
	layout->addLayout(row);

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
	const QString name = QString::fromUtf8(obs_source_get_name(s));
	const QString text = tag.isEmpty() ? name : QString("%1  ·  %2").arg(name, tag);
	if (nameLabel->text() != text)
		nameLabel->setText(text);
	const obs_media_state state = obs_source_media_get_state(s);
	Icons::Set(playButton, state == OBS_MEDIA_STATE_PLAYING ? Icons::Pause : Icons::Play);
	const int64_t duration = obs_source_media_get_duration(s);
	const int64_t time = obs_source_media_get_time(s);
	timeLabel->setText(MediaControls::FormatTime(time) + " / " + MediaControls::FormatTime(duration));
	if (!seeking && duration > 0)
		slider->setValue(int(time * 1000 / duration));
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
			const QString tag = s.Get() == sel.Get()     ? Tr("MDS.MediaSelectedTag")
					    : cue                    ? Tr("MDS.MediaCueTag")
					    : Graphics::IsGraphic(s) ? Tr("MDS.MediaGraphicTag")
								     : QString();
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
