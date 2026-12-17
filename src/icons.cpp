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

#include "icons.hpp"
#include "theme.hpp"

#include <QAbstractButton>
#include <QAction>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPointer>

#include <vector>

namespace Icons {

void Paint(QPainter *p, const QRectF &box, Kind kind, const QColor &color)
{
	p->save();
	p->setRenderHint(QPainter::Antialiasing, true);
	/* Dessin sur une grille de 24, mise à l'échelle de r. */
	const qreal s = std::min(box.width(), box.height()) / 24.0;
	p->translate(box.center().x() - 12 * s, box.center().y() - 12 * s);
	p->scale(s, s);
	QPen pen(color, 2.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
	p->setPen(pen);
	p->setBrush(Qt::NoBrush);
	switch (kind) {
	case Play: {
		QPolygonF tri;
		tri << QPointF(8, 5.5) << QPointF(18.5, 12) << QPointF(8, 18.5);
		p->drawPolygon(tri);
		break;
	}
	case Pause:
		p->drawLine(QPointF(9, 6), QPointF(9, 18));
		p->drawLine(QPointF(15, 6), QPointF(15, 18));
		break;
	case Stop:
		p->drawRoundedRect(QRectF(6.5, 6.5, 11, 11), 1.5, 1.5);
		break;
	case Restart: {
		p->drawLine(QPointF(6.5, 6), QPointF(6.5, 18));
		QPolygonF tri;
		tri << QPointF(18, 6) << QPointF(9.5, 12) << QPointF(18, 18);
		p->drawPolygon(tri);
		break;
	}
	case Headphones:
	case HeadphonesOn: {
		QPainterPath arc;
		arc.moveTo(4.5, 15);
		arc.lineTo(4.5, 12);
		arc.arcTo(QRectF(4.5, 4.5, 15, 15), 180, -180);
		arc.lineTo(19.5, 15);
		p->drawPath(arc);
		p->drawRoundedRect(QRectF(4.5, 14, 3.5, 5.5), 1.2, 1.2);
		p->drawRoundedRect(QRectF(16, 14, 3.5, 5.5), 1.2, 1.2);
		break;
	}
	case Speaker:
	case SpeakerRouted: {
		QPolygonF body;
		body << QPointF(4.5, 9.5) << QPointF(8, 9.5) << QPointF(12.5, 5.5) << QPointF(12.5, 18.5)
		     << QPointF(8, 14.5) << QPointF(4.5, 14.5);
		p->drawPolygon(body);
		p->drawArc(QRectF(10, 8.5, 7, 7), -50 * 16, 100 * 16);
		p->drawArc(QRectF(9, 5.5, 11.5, 13), -50 * 16, 100 * 16);
		break;
	}
	case Timer:
		p->drawEllipse(QPointF(12, 13), 7, 7);
		p->drawLine(QPointF(12, 13), QPointF(12, 9.5));
		p->drawLine(QPointF(10, 3.5), QPointF(14, 3.5));
		break;
	case Wait:
		p->drawEllipse(QPointF(12, 12), 7.5, 7.5);
		p->drawLine(QPointF(12, 12), QPointF(12, 8));
		p->drawLine(QPointF(12, 12), QPointF(15, 13.5));
		break;
	case Gear: {
		p->drawEllipse(QPointF(12, 12), 3, 3);
		for (int i = 0; i < 8; i++) {
			p->save();
			p->translate(12, 12);
			p->rotate(i * 45.0);
			p->drawLine(QPointF(0, -6), QPointF(0, -8.5));
			p->restore();
		}
		p->drawEllipse(QPointF(12, 12), 6, 6);
		break;
	}
	case Minus:
		p->drawLine(QPointF(6, 12), QPointF(18, 12));
		break;
	case Plus:
		p->drawLine(QPointF(6, 12), QPointF(18, 12));
		p->drawLine(QPointF(12, 6), QPointF(12, 18));
		break;
	case Up:
		p->drawLine(QPointF(12, 18.5), QPointF(12, 5.5));
		p->drawLine(QPointF(7, 10.5), QPointF(12, 5.5));
		p->drawLine(QPointF(17, 10.5), QPointF(12, 5.5));
		break;
	case Down:
		p->drawLine(QPointF(12, 5.5), QPointF(12, 18.5));
		p->drawLine(QPointF(7, 13.5), QPointF(12, 18.5));
		p->drawLine(QPointF(17, 13.5), QPointF(12, 18.5));
		break;
	}
	/* Réglage actif (écoute, sorties) : un point plein dans l'accent. */
	if (kind == HeadphonesOn || kind == SpeakerRouted) {
		p->setPen(Qt::NoPen);
		p->setBrush(Theme::Media);
		p->drawEllipse(QPointF(20, 4.5), 2.6, 2.6);
	}
	p->restore();
}

QIcon Make(Kind kind)
{
	QIcon icon;
	const struct {
		QColor color;
		QIcon::Mode mode;
		QIcon::State state;
	} variants[] = {{Theme::TextSecondary, QIcon::Normal, QIcon::Off},
			{Theme::Text, QIcon::Active, QIcon::Off},
			{Theme::TextDisabled, QIcon::Disabled, QIcon::Off},
			{Theme::Text, QIcon::Normal, QIcon::On},
			{Theme::Text, QIcon::Active, QIcon::On},
			{Theme::TextDisabled, QIcon::Disabled, QIcon::On}};
	for (const auto &v : variants) {
		QPixmap pm(48, 48);
		pm.fill(Qt::transparent);
		QPainter p(&pm);
		Paint(&p, QRectF(0, 0, 48, 48), kind, v.color);
		p.end();
		icon.addPixmap(pm, v.mode, v.state);
	}
	return icon;
}

namespace {

std::vector<QPointer<QObject>> &BoundObjects()
{
	static std::vector<QPointer<QObject>> list;
	return list;
}

void Watch()
{
	static bool connected = false;
	if (connected)
		return;
	connected = true;
	QObject::connect(Theme::Signals(), &Theme::Notifier::changed, []() {
		/* Objets marqués par Set : icône refaite dans la nouvelle palette. */
		auto &list = BoundObjects();
		for (auto it = list.begin(); it != list.end();) {
			QObject *o = *it;
			if (!o) {
				it = list.erase(it);
				continue;
			}
			const Kind kind = Kind(o->property("mdsIcon").toInt());
			if (auto *b = qobject_cast<QAbstractButton *>(o))
				b->setIcon(Make(kind));
			else if (auto *a = qobject_cast<QAction *>(o))
				a->setIcon(Make(kind));
			++it;
		}
	});
}

void Bind(QObject *o, Kind kind)
{
	Watch();
	const bool known = o->property("mdsIcon").isValid();
	o->setProperty("mdsIcon", int(kind));
	if (!known)
		BoundObjects().push_back(o);
}

} // namespace

void Set(QAbstractButton *button, Kind kind)
{
	if (!button)
		return;
	if (button->property("mdsIcon").toInt() == int(kind) && !button->icon().isNull())
		return;
	Bind(button, kind);
	button->setText(QString());
	button->setIcon(Make(kind));
}

void Set(QAction *action, Kind kind)
{
	if (!action)
		return;
	if (action->property("mdsIcon").toInt() == int(kind) && !action->icon().isNull())
		return;
	Bind(action, kind);
	action->setIcon(Make(kind));
}

} // namespace Icons
