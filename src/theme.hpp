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
#include <QString>

class QWidget;
class QPushButton;
class QAbstractButton;

/* Apparence du plugin (refonte 1.5.0) : palette sombre propre au plugin,
 * quel que soit le thème d'OBS, et police Inter fournie avec le plugin.
 * S'applique aux fenêtres du plugin, pas à celles d'OBS. */
namespace Theme {

/* Couleurs (palette du canevas de la refonte). */
inline const QColor Window{0x0D, 0x0F, 0x14};
inline const QColor Dock{0x11, 0x14, 0x1B};
inline const QColor Panel{0x15, 0x18, 0x21};
inline const QColor Raised{0x1B, 0x1F, 0x29};
inline const QColor Field{0x0F, 0x11, 0x17};
inline const QColor Line{0x26, 0x2B, 0x37};
inline const QColor LineSoft{0x1E, 0x22, 0x2C};
inline const QColor LineStrong{0x32, 0x38, 0x48};
inline const QColor Text{0xE6, 0xE8, 0xEE};
inline const QColor TextSecondary{0xA3, 0xA9, 0xB8};
inline const QColor TextMuted{0x8C, 0x92, 0xA3};
inline const QColor TextDisabled{0x5A, 0x60, 0x70};
inline const QColor Preview{0x17, 0xA8, 0x66};
inline const QColor PreviewBg{0x10, 0x30, 0x1F};
inline const QColor PreviewText{0x5B, 0xE0, 0xA0};
inline const QColor Program{0xE2, 0x38, 0x2F};
inline const QColor ProgramBg{0x2A, 0x15, 0x17};
inline const QColor ProgramText{0xFF, 0x8A, 0x82};
inline const QColor Select{0x2F, 0x5F, 0xD0};
inline const QColor SelectBg{0x22, 0x35, 0x6B};
inline const QColor Handle{0x4C, 0x8D, 0xFF};
inline const QColor Media{0x7F, 0xB2, 0xFF};
inline const QColor MediaBg{0x1A, 0x25, 0x40};
inline const QColor Stop{0xF2, 0xA3, 0x6B};
inline const QColor StopBg{0x2A, 0x1A, 0x12};
inline const QColor Warning{0xE2, 0xA2, 0x3B};
inline const QColor WarningText{0xF2, 0xC4, 0x6B};
inline const QColor WarningBg{0x2A, 0x1F, 0x0E};

/* Charge Inter (une fois). */
void LoadFonts();
/* Feuille de style des fenêtres du plugin. */
QString StyleSheet();
/* Applique la feuille de style à une fenêtre du plugin (et ses enfants). */
void Apply(QWidget *window);
/* Rôle d'un bouton : "primary" (clair), "go" (vert), "danger" (rouge). */
/* Feuille réduite pour une fenêtre d'OBS ouverte depuis le studio (une
 * seule fois par fenêtre ; rien si elle a déjà sa propre feuille). */
void ApplyHosted(QWidget *window);

void SetRole(QAbstractButton *button, const char *role);

} // namespace Theme
