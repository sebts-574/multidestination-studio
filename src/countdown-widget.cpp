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

#include "countdown-widget.hpp"
#include "manager.hpp"
#include "cue-media.hpp"
#include "graphics.hpp"
#include "theme.hpp"

#include <QDateTime>
#include <QEvent>
#include <QFontMetricsF>
#include <QPainter>

#include <algorithm>
#include <cmath>
#include <cstring>

/* Mesures à 100 % (validées sur le visuel). */
static constexpr double CardHeight = 34.0;
static constexpr double CardGap = 6.0;
static constexpr double Gap = 24.0;
static constexpr int MaxCards = 3;
static constexpr double FadeMs = 250.0;

namespace {

bool IsMediaSource(obs_source_t *src)
{
	const char *id = obs_source_get_unversioned_id(src);
	return id && (strcmp(id, "ffmpeg_source") == 0 || strcmp(id, "vlc_source") == 0);
}

/* À l'antenne : la source est dans une sortie (Programme d'une
 * destination, overlay des cues ou des graphismes), et elle joue ou est en
 * pause. */
bool OnAir(obs_source_t *src)
{
	if (!obs_source_active(src))
		return false;
	const obs_media_state state = obs_source_media_get_state(src);
	return state == OBS_MEDIA_STATE_PLAYING || state == OBS_MEDIA_STATE_PAUSED ||
	       state == OBS_MEDIA_STATE_BUFFERING;
}

QString Clock(int64_t ms)
{
	const int64_t total = std::max<int64_t>(0, (ms + 999) / 1000);
	return QString("%1:%2").arg(total / 60).arg(total % 60, 2, 10, QChar('0'));
}

} // namespace

CountdownWidget::CountdownWidget(QWidget *parent, QWidget *anchor_) : QWidget(parent), anchor(anchor_)
{
	setAttribute(Qt::WA_TransparentForMouseEvents, true);
	if (anchor)
		anchor->installEventFilter(this);
	timer.setInterval(40);
	connect(&timer, &QTimer::timeout, this, &CountdownWidget::Tick);
	connect(&Manager::Get(), &Manager::settingsChanged, this, &CountdownWidget::Refresh);
	connect(Theme::Signals(), &Theme::Notifier::changed, this, qOverload<>(&QWidget::update));
	Refresh();
}

double CountdownWidget::Scale() const
{
	return std::clamp(Manager::Get().Countdown().scale, 50, 200) / 100.0;
}

void CountdownWidget::Refresh()
{
	if (!Manager::Get().Countdown().visible) {
		timer.stop();
		cards.clear();
		hide();
		return;
	}
	show();
	raise();
	if (!timer.isActive())
		timer.start();
	Place();
}

void CountdownWidget::Tick()
{
	const qint64 now = QDateTime::currentMSecsSinceEpoch();
	const double step = lastTick ? double(now - lastTick) / FadeMs : 1.0;
	lastTick = now;

	/* Médias à l'antenne : ceux des scènes, puis ceux des cues et des
	 * graphismes (sources privées, absentes de la liste d'OBS). */
	std::vector<OBSSource> live;
	obs_enum_sources(
		[](void *param, obs_source_t *src) {
			if (IsMediaSource(src) && OnAir(src))
				static_cast<std::vector<OBSSource> *>(param)->emplace_back(src);
			return true;
		},
		&live);
	auto add = [&live](const OBSSource &src) {
		if (!src || !IsMediaSource(src) ||
		    std::any_of(live.begin(), live.end(), [&](const OBSSource &l) { return l.Get() == src.Get(); }))
			return;
		const obs_media_state state = obs_source_media_get_state(src);
		if (state == OBS_MEDIA_STATE_PLAYING || state == OBS_MEDIA_STATE_PAUSED ||
		    state == OBS_MEDIA_STATE_BUFFERING)
			live.push_back(src);
	};
	for (const OBSSource &s : CueMedia::Sources()) {
		const std::string id = CueMedia::IdOf(s);
		if (!id.empty() && CueMedia::Playing(id))
			add(s);
	}
	for (const OBSSource &s : Graphics::OnAirMedia())
		add(s);

	/* Cartes existantes : à jour, ou qui s'en vont. */
	for (Card &c : cards) {
		OBSSource s = OBSGetStrongRef(c.source);
		const bool still = s && std::any_of(live.begin(), live.end(),
						    [&](const OBSSource &l) { return l.Get() == s.Get(); });
		c.leaving = !still;
		if (s && still) {
			c.name = QString::fromUtf8(obs_source_get_name(s));
			c.time = obs_source_media_get_time(s);
			c.duration = obs_source_media_get_duration(s);
			c.paused = obs_source_media_get_state(s) == OBS_MEDIA_STATE_PAUSED;
		}
	}
	/* Nouvelles, dans l'ordre d'arrivée. */
	for (const OBSSource &s : live) {
		const bool known = std::any_of(cards.begin(), cards.end(),
					       [&](const Card &c) { return c.raw == s.Get() && !c.leaving; });
		if (known)
			continue;
		Card c;
		c.source = OBSGetWeakRef(s);
		c.raw = s.Get();
		c.name = QString::fromUtf8(obs_source_get_name(s));
		c.time = obs_source_media_get_time(s);
		c.duration = obs_source_media_get_duration(s);
		c.paused = obs_source_media_get_state(s) == OBS_MEDIA_STATE_PAUSED;
		cards.push_back(c);
	}
	/* Fondus ; les trois premières restent affichées, les autres comptées. */
	int shown = 0;
	extra = 0;
	for (Card &c : cards) {
		const bool visible = !c.leaving && shown < MaxCards;
		if (!c.leaving) {
			if (shown < MaxCards)
				shown++;
			else
				extra++;
		}
		c.opacity = std::clamp(c.opacity + (visible ? step : -step), 0.0, 1.0);
	}
	cards.erase(std::remove_if(cards.begin(), cards.end(),
				   [](const Card &c) { return c.leaving && c.opacity <= 0.0; }),
		    cards.end());
	Place();
	update();
}

void CountdownWidget::Place()
{
	if (!anchor)
		return;
	const double s = Scale();
	const int baseWidth = anchor->width() > 0 ? anchor->width() : 163;
	const int w = int(std::round(baseWidth * s));
	int rows = 0;
	for (const Card &c : cards)
		if (c.opacity > 0.0)
			rows++;
	rows = std::min(rows, MaxCards);
	const int extraH = extra > 0 ? int(std::round(16 * s)) : 0;
	const int h = std::max(1, int(std::round(rows * (CardHeight + CardGap) * s)) + extraH);
	const QRect a = anchor->geometry();
	const int x = a.center().x() - w / 2 + 1;
	const int y = a.bottom() + int(std::round(Gap));
	if (geometry() != QRect(x, y, w, h))
		setGeometry(x, y, w, h);
}

bool CountdownWidget::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == anchor && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
		Place();
	return QWidget::eventFilter(watched, event);
}

void CountdownWidget::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setRenderHint(QPainter::TextAntialiasing, true);
	const double s = Scale();
	const double cardH = CardHeight * s;
	const double pad = 9.0 * s;

	QFont nameFont = font();
	nameFont.setPixelSize(std::max(7, int(std::round(10 * s))));
	nameFont.setWeight(QFont::Medium);
	QFont timeFont = font();
	timeFont.setPixelSize(std::max(8, int(std::round(15 * s))));
	timeFont.setWeight(QFont::DemiBold);

	double y = 0.0;
	int drawn = 0;
	for (const Card &c : cards) {
		if (c.opacity <= 0.0 || drawn >= MaxCards)
			continue;
		drawn++;
		p.setOpacity(c.opacity);
		const QRectF card(0.5, y + 0.5, width() - 1.0, cardH - 1.0);
		p.setPen(QPen(Theme::LineStrong, 1));
		p.setBrush(Theme::Raised);
		p.drawRoundedRect(card, 8.0 * s, 8.0 * s);

		const int64_t left = c.duration > 0 ? std::max<int64_t>(0, c.duration - c.time) : 0;
		const QString remain = c.duration > 0 ? QString::fromUtf8("\u2212") + Clock(left) : QString();
		const QColor color = c.paused                           ? Theme::TextMuted
				     : (c.duration > 0 && left < 5000)  ? Theme::ProgramText
				     : (c.duration > 0 && left < 10000) ? Theme::WarningText
									: Theme::Text;
		const double textY = y + cardH * 0.42;
		p.setFont(timeFont);
		const QFontMetricsF tm(timeFont);
		const double remainW = tm.horizontalAdvance(remain);
		p.setPen(color);
		p.drawText(QPointF(width() - pad - remainW, textY + (tm.ascent() - tm.descent()) / 2.0), remain);

		p.setFont(nameFont);
		const QFontMetricsF nm(nameFont);
		const QString name = nm.elidedText(c.name, Qt::ElideRight, width() - 3 * pad - remainW);
		p.setPen(Theme::TextMuted);
		p.drawText(QPointF(pad, textY + (nm.ascent() - nm.descent()) / 2.0), name);

		/* Progression. */
		const double barY = y + cardH - 7.0 * s;
		const double barW = width() - 2 * pad;
		const double barH = std::max(1.5, 2.0 * s);
		p.setPen(Qt::NoPen);
		p.setBrush(Theme::Line);
		p.drawRoundedRect(QRectF(pad, barY, barW, barH), barH / 2, barH / 2);
		if (c.duration > 0) {
			const double frac = std::clamp(double(c.time) / double(c.duration), 0.0, 1.0);
			p.setBrush(Theme::Handle);
			p.drawRoundedRect(QRectF(pad, barY, barW * frac, barH), barH / 2, barH / 2);
		}
		y += (CardHeight + CardGap) * s;
	}
	p.setOpacity(1.0);
	if (extra > 0) {
		QFont f = font();
		f.setPixelSize(std::max(7, int(std::round(10 * s))));
		p.setFont(f);
		p.setPen(Theme::TextMuted);
		p.drawText(QRectF(0, y, width(), 16 * s), Qt::AlignHCenter | Qt::AlignVCenter,
			   QString("+%1").arg(extra));
	}
}
