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

#pragma once

#include <QColor>
#include <QIcon>
#include <QRectF>

class QAbstractButton;
class QAction;
class QPainter;

/* Icônes au trait (2 px, bouts arrondis) comme dans le canevas de la
 * refonte : remplacent les émojis (⏮ ⏸ 🔊 🎧…) que Windows dessine en bleu.
 * Couleurs de la palette en cours ; refaites quand elle change. */
namespace Icons {

enum Kind {
	Play,
	Pause,
	Stop,
	Restart,
	Headphones,
	HeadphonesOn,
	Speaker,
	SpeakerRouted,
	Timer,
	Wait,
	Gear,
	Minus,
	Plus,
	Up,
	Down,
};

/* Dessine une icône dans r (carré conseillé), de la couleur donnée. */
void Paint(QPainter *p, const QRectF &r, Kind kind, const QColor &color);
/* Icône avec ses états (normal, survol, coché, désactivé). */
QIcon Make(Kind kind);
/* Pose l'icône et la refait quand la palette change. */
void Set(QAbstractButton *button, Kind kind);
void Set(QAction *action, Kind kind);

} // namespace Icons
