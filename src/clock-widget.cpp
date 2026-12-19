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

#include "clock-widget.hpp"
#include "manager.hpp"
#include "theme.hpp"

#include <QDateTime>
#include <QEvent>
#include <QFontMetricsF>
#include <QLocale>
#include <QPainter>
#include <QTimeZone>

#include <algorithm>
#include <cmath>

/* Mesures à 100 % (validées sur le visuel). */
static constexpr double BaseHeight = 44.0;
static constexpr double BaseFont = 31.0;
static constexpr int Gap = 30;
/* Largeur à 100 % quand le bouton n'est pas encore mesuré. */
static constexpr double BaseWidth = 163.0;

namespace {
struct ClockText {
	QString main; /* 12:44 */
	QString rest; /* :18, puis « PM » en 12 heures */
};

bool SystemUses12h()
{
	const QString format = QLocale::system().timeFormat(QLocale::ShortFormat);
	return format.contains(QLatin1String("ap"), Qt::CaseInsensitive);
}

ClockText CurrentText()
{
	const ClockSettings &s = Manager::Get().Clock();
	QDateTime now = QDateTime::currentDateTime();
	if (!s.timeZone.empty()) {
		const QTimeZone zone(QByteArray::fromStdString(s.timeZone));
		if (zone.isValid())
			now = now.toTimeZone(zone);
	}
	const bool twelve = s.format == ClockFormat::Hours12 || (s.format == ClockFormat::System && SystemUses12h());
	const QTime t = now.time();
	ClockText text;
	if (twelve) {
		const int h = t.hour() % 12 == 0 ? 12 : t.hour() % 12;
		text.main = QString::number(h) + t.toString(QStringLiteral(":mm"));
	} else {
		text.main = t.toString(QStringLiteral("HH:mm"));
	}
	if (s.seconds)
		text.rest = t.toString(QStringLiteral(":ss"));
	if (twelve)
		text.rest += t.hour() < 12 ? QStringLiteral(" AM") : QStringLiteral(" PM");
	return text;
}
} // namespace

ClockWidget::ClockWidget(QWidget *parent, QWidget *anchor_, QWidget *widthKeeper_)
	: QWidget(parent),
	  anchor(anchor_),
	  widthKeeper(widthKeeper_)
{
	setAttribute(Qt::WA_TransparentForMouseEvents, true);
	if (anchor)
		anchor->installEventFilter(this);
	timer.setSingleShot(true);
	timer.setTimerType(Qt::PreciseTimer);
	connect(&timer, &QTimer::timeout, this, &ClockWidget::Tick);
	connect(&Manager::Get(), &Manager::settingsChanged, this, &ClockWidget::Refresh);
	connect(Theme::Signals(), &Theme::Notifier::changed, this, qOverload<>(&QWidget::update));
	Refresh();
}

double ClockWidget::Scale() const
{
	return std::clamp(Manager::Get().Clock().scale, 50, 200) / 100.0;
}

void ClockWidget::Refresh()
{
	const ClockSettings &s = Manager::Get().Clock();
	if (!s.visible) {
		timer.stop();
		hide();
		if (widthKeeper)
			widthKeeper->setMinimumWidth(0);
		return;
	}
	Place();
	show();
	raise();
	Tick();
}

void ClockWidget::Place()
{
	if (!anchor)
		return;
	const double s = Scale();
	const double baseWidth = anchor->width() > 0 ? anchor->width() : BaseWidth;
	/* Plus grand que 100 % : la colonne s'élargit pour l'horloge. */
	if (widthKeeper) {
		const int need = s > 1.0 ? int(std::ceil(BaseWidth * s)) : 0;
		if (widthKeeper->minimumWidth() != need)
			widthKeeper->setMinimumWidth(need);
	}
	const int w = int(std::round(baseWidth * s));
	const int h = int(std::round(BaseHeight * s));
	const QRect a = anchor->geometry();
	const int x = a.center().x() - w / 2 + 1;
	const int y = std::max(4, a.top() - Gap - h);
	setGeometry(x, y, w, h);
	update();
}

void ClockWidget::Tick()
{
	update();
	/* Juste après le changement de seconde. */
	const int ms = QTime::currentTime().msec();
	timer.start(1000 - ms + 5);
}

bool ClockWidget::eventFilter(QObject *watched, QEvent *event)
{
	if (watched == anchor &&
	    (event->type() == QEvent::Move || event->type() == QEvent::Resize || event->type() == QEvent::Show)) {
		if (!isHidden())
			Place();
	}
	return QWidget::eventFilter(watched, event);
}

void ClockWidget::paintEvent(QPaintEvent *)
{
	QPainter p(this);
	p.setRenderHint(QPainter::Antialiasing, true);
	p.setRenderHint(QPainter::TextAntialiasing, true);
	const double s = Scale();

	/* Cadre en pilule, discret. */
	const QRectF frame = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
	p.setPen(QPen(Theme::LineStrong, 1));
	p.setBrush(Theme::Raised);
	p.drawRoundedRect(frame, frame.height() / 2, frame.height() / 2);

	const ClockText text = CurrentText();
	QFont mainFont = font();
	mainFont.setPixelSize(std::max(8, int(std::round(BaseFont * s))));
	mainFont.setWeight(QFont::DemiBold);
	mainFont.setStyleStrategy(QFont::PreferAntialias);
	QFont restFont = mainFont;
	restFont.setWeight(QFont::Normal);

	const QFontMetricsF mm(mainFont), rm(restFont);
	const double w1 = mm.horizontalAdvance(text.main);
	/* Centré sur « 00:00:00 » : le texte ne bouge pas d'une seconde à
	 * l'autre, même si les chiffres n'ont pas tous la même largeur. */
	auto zeros = [](QString t) {
		for (QChar &c : t)
			if (c.isDigit())
				c = QLatin1Char('0');
		return t;
	};
	const double z1 = mm.horizontalAdvance(zeros(text.main));
	const double z2 = text.rest.isEmpty() ? 0.0 : rm.horizontalAdvance(zeros(text.rest));
	const double x = (width() - z1 - z2) / 2.0 + (z1 - w1);
	const double baseline = height() / 2.0 + (mm.ascent() - mm.descent()) / 2.0;

	p.setPen(Theme::Text);
	p.setFont(mainFont);
	p.drawText(QPointF(x, baseline), text.main);
	if (!text.rest.isEmpty()) {
		p.setPen(Theme::TextMuted);
		p.setFont(restFont);
		p.drawText(QPointF(x + w1, baseline), text.rest);
	}
}
