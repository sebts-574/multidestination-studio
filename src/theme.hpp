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
#include <QObject>
#include <QString>

class QWidget;
class QPushButton;
class QAbstractButton;

/* Apparence du plugin (refonte 1.5.0) : police Inter fournie avec le plugin
 * et palette propre au plugin, ou palette du thème d'OBS (réglage
 * « Apparence », par défaut « Suivre le thème d'OBS »). S'applique aux
 * fenêtres du plugin, pas à celles d'OBS.
 *
 * Le code est écrit avec les couleurs de la palette du plugin ; Css() et C()
 * les traduisent dans la palette en cours. Les couleurs ci-dessous valent
 * toujours celles de la palette en cours. */
namespace Theme {

/* Palette du plugin (référence, ne change pas). */
namespace Plugin {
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
} // namespace Plugin

/* Couleurs de la palette en cours (mises à jour par Refresh()). */
inline QColor Window = Plugin::Window;
inline QColor Dock = Plugin::Dock;
inline QColor Panel = Plugin::Panel;
inline QColor Raised = Plugin::Raised;
inline QColor Field = Plugin::Field;
inline QColor Line = Plugin::Line;
inline QColor LineSoft = Plugin::LineSoft;
inline QColor LineStrong = Plugin::LineStrong;
inline QColor Text = Plugin::Text;
inline QColor TextSecondary = Plugin::TextSecondary;
inline QColor TextMuted = Plugin::TextMuted;
inline QColor TextDisabled = Plugin::TextDisabled;
inline QColor Preview = Plugin::Preview;
inline QColor PreviewBg = Plugin::PreviewBg;
inline QColor PreviewText = Plugin::PreviewText;
inline QColor Program = Plugin::Program;
inline QColor ProgramBg = Plugin::ProgramBg;
inline QColor ProgramText = Plugin::ProgramText;
inline QColor Select = Plugin::Select;
inline QColor SelectBg = Plugin::SelectBg;
inline QColor Handle = Plugin::Handle;
inline QColor Media = Plugin::Media;
inline QColor MediaBg = Plugin::MediaBg;
inline QColor Stop = Plugin::Stop;
inline QColor StopBg = Plugin::StopBg;
inline QColor Warning = Plugin::Warning;
inline QColor WarningText = Plugin::WarningText;
inline QColor WarningBg = Plugin::WarningBg;

/* Prévient quand la palette change (icônes dessinées à recréer…). */
class Notifier : public QObject {
	Q_OBJECT
signals:
	void changed();
};
Notifier *Signals();

/* Réglage « Apparence » : suivre le thème d'OBS (défaut) ou garder la
 * palette du plugin. */
bool FollowObs();
void SetFollowObs(bool follow);
/* Relit le réglage et le thème d'OBS ; repeint les fenêtres du plugin si
 * la palette change. À appeler au chargement et quand OBS change de thème. */
void Refresh();
/* Palette claire (thème Light d'OBS) en cours. */
bool IsLight();

/* Traduit les couleurs (#RRGGBB de la palette du plugin) d'une feuille de
 * style ou d'un texte riche dans la palette en cours. */
QString Css(const QString &text);
/* Idem pour une couleur. */
QColor C(const QColor &pluginColor);
/* Feuille de style d'un widget, écrite avec la palette du plugin : appliquée
 * dans la palette en cours et réappliquée quand elle change. */
void Style(QWidget *widget, const QString &qss);

/* Charge Inter (une fois). */
void LoadFonts();
/* Feuille de style des fenêtres du plugin (palette du plugin). */
QString StyleSheet();
/* Applique la feuille de style à une fenêtre du plugin (et ses enfants). */
void Apply(QWidget *window);
/* Feuille réduite pour une fenêtre d'OBS ouverte depuis le studio (une
 * seule fois par fenêtre ; rien si elle a déjà sa propre feuille). */
void ApplyHosted(QWidget *window);

/* Rôle d'un bouton : "primary" (clair), "go" (vert), "danger" (rouge). */
void SetRole(QAbstractButton *button, const char *role);

} // namespace Theme
