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

#include "theme.hpp"

#include <obs-module.h>

#include <QAbstractButton>
#include <QApplication>
#include <QFontDatabase>
#include <QStyle>
#include <QWidget>

namespace Theme {

namespace {

QString ModuleFile(const char *name)
{
	char *path = obs_module_file(name);
	QString result = path ? QString::fromUtf8(path) : QString();
	bfree(path);
	/* url() de Qt : barres obliques, même sous Windows. */
	result.replace('\\', '/');
	return result;
}

bool fontsLoaded = false;
QString family = "Inter";

} // namespace

void LoadFonts()
{
	if (fontsLoaded)
		return;
	fontsLoaded = true;
	for (const char *file : {"fonts/Inter-Regular.ttf", "fonts/Inter-Medium.ttf", "fonts/Inter-SemiBold.ttf",
				 "fonts/Inter-Bold.ttf"}) {
		const QString path = ModuleFile(file);
		if (path.isEmpty())
			continue;
		const int id = QFontDatabase::addApplicationFont(path);
		const QStringList families = QFontDatabase::applicationFontFamilies(id);
		if (!families.isEmpty())
			family = families.front();
	}
}

QString StyleSheet()
{
	LoadFonts();
	const QString check = ModuleFile("theme/check.svg");
	const QString up = ModuleFile("theme/up.svg");
	const QString down = ModuleFile("theme/down.svg");
	QString qss = R"QSS(
* { font-family: "%FONT%"; }
QMainWindow, QDialog { background: #0D0F14; color: #E6E8EE; }
QDialog { background: #151821; }
QWidget { color: #E6E8EE; }
QLabel { background: transparent; }
QDockWidget { color: #A3A9B8; font-size: 12px; font-weight: 600; }
QDockWidget::title { background: #11141B; padding: 7px 10px; text-align: left; border-bottom: 1px solid #1E222C; }
QDockWidget > QWidget { background: #11141B; }
QMainWindow::separator { background: #1E222C; width: 1px; height: 1px; }
QPushButton { background: #1B1F29; color: #E6E8EE; border: 1px solid #323848; border-radius: 6px; padding: 5px 12px; min-height: 18px; }
QPushButton:hover { background: #232836; border-color: #3E465A; }
QPushButton:pressed { background: #151821; }
QPushButton:checked { background: #22356B; border-color: #2F5FD0; color: #FFFFFF; }
QPushButton:disabled { background: #151821; border-color: #262B37; color: #5A6070; }
QPushButton:default { border-color: #4C5670; }
QPushButton[mdsRole="primary"] { background: #E6E8EE; color: #0D0F14; border: none; font-weight: 600; padding: 7px 16px; }
QPushButton[mdsRole="primary"]:hover { background: #FFFFFF; }
QPushButton[mdsRole="primary"]:pressed { background: #C9CCD6; }
QPushButton[mdsRole="go"] { background: #17A866; color: #04140C; border: none; font-weight: 700; font-size: 15px; padding: 6px 22px; }
QPushButton[mdsRole="go"]:hover { background: #1DBF75; }
QPushButton[mdsRole="go"]:pressed { background: #12874F; }
QPushButton[mdsRole="danger"] { background: #1E1214; color: #FF8A82; border: 1px solid #5A2A2A; }
QPushButton[mdsRole="danger"]:hover { background: #2A1517; border-color: #7A3434; }
QPushButton[mdsRole="pill"] { border-radius: 14px; padding: 4px 12px; font-size: 12px; background: #151821; border-color: #262B37; }
QPushButton[mdsRole="pill"]:checked { background: #22356B; border-color: #2F5FD0; }
QPushButton[mdsRole="icon"], QPushButton[mdsRole="lock"] { background: #151821; border: 1px solid #262B37; border-radius: 6px; padding: 0; color: #A3A9B8; }
QPushButton[mdsRole="icon"]:hover, QPushButton[mdsRole="lock"]:hover { background: #1B1F29; border-color: #3E465A; color: #E6E8EE; }
QPushButton[mdsRole="icon"]:checked { background: #22356B; border-color: #2F5FD0; color: #FFFFFF; }
QPushButton[mdsRole="lock"]:checked { background: #2A1F0E; border-color: #6A4A1A; color: #F2C46B; }
QToolButton { background: transparent; color: #A3A9B8; border: 1px solid transparent; border-radius: 6px; padding: 4px; }
QToolButton:hover { background: #1B1F29; border-color: #262B37; color: #E6E8EE; }
QToolButton:checked { background: #22356B; color: #FFFFFF; }
QToolButton[mdsRole="tile"] { background: #151821; border: 1px solid #262B37; }
QToolButton[mdsRole="tile"]:checked { background: #2A1F0E; border-color: #6A4A1A; color: #F2C46B; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit, QDateTimeEdit, QTimeEdit {
  background: #0F1117; color: #E6E8EE; border: 1px solid #323848; border-radius: 6px; padding: 4px 8px;
  selection-background-color: #2F5FD0; selection-color: #FFFFFF; min-height: 18px; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: #4C7BE8; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { background: #11141B; color: #5A6070; border-color: #262B37; }
QSpinBox, QDoubleSpinBox { padding-right: 18px; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 16px; border: none; background: transparent; margin: 2px 2px 0 0; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 16px; border: none; background: transparent; margin: 0 2px 2px 0; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url("%UP%"); width: 10px; height: 10px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url("%DOWN%"); width: 10px; height: 10px; }
QSpinBox::up-button:hover, QDoubleSpinBox::up-button:hover, QSpinBox::down-button:hover, QDoubleSpinBox::down-button:hover { background: #1B1F29; border-radius: 3px; }
QComboBox { padding-right: 22px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 20px; border: none; background: transparent; }
QComboBox::down-arrow { image: url("%DOWN%"); width: 10px; height: 10px; }
QComboBox QAbstractItemView { background: #1B1F29; color: #E6E8EE; border: 1px solid #323848; selection-background-color: #22356B; selection-color: #FFFFFF; outline: 0; padding: 4px; }
QCheckBox, QRadioButton { spacing: 8px; background: transparent; }
QCheckBox::indicator, QRadioButton::indicator { width: 14px; height: 14px; border: 1px solid #4C5670; background: #0F1117; }
QCheckBox::indicator { border-radius: 4px; }
QRadioButton::indicator { border-radius: 8px; }
QCheckBox::indicator:hover, QRadioButton::indicator:hover { border-color: #6A7594; }
QCheckBox::indicator:checked { background: #2F5FD0; border-color: #2F5FD0; image: url("%CHECK%"); }
QCheckBox::indicator:indeterminate { background: #22356B; border-color: #2F5FD0; }
QRadioButton::indicator:checked { border: 4px solid #4C7BE8; background: #0F1117; width: 8px; height: 8px; }
QCheckBox::indicator:disabled, QRadioButton::indicator:disabled { border-color: #262B37; background: #11141B; }
QCheckBox:disabled, QRadioButton:disabled { color: #5A6070; }
QSlider::groove:horizontal { height: 4px; background: #262B37; border-radius: 2px; }
QSlider::sub-page:horizontal { background: #7FB2FF; border-radius: 2px; }
QSlider::handle:horizontal { background: #E6E8EE; width: 14px; height: 14px; margin: -5px 0; border-radius: 7px; }
QSlider::groove:vertical { width: 4px; background: #262B37; border-radius: 2px; }
QSlider::add-page:vertical { background: #7FB2FF; border-radius: 2px; }
QSlider::handle:vertical { background: #E6E8EE; width: 14px; height: 14px; margin: 0 -5px; border-radius: 7px; }
QSlider::handle:disabled { background: #5A6070; }
QMenuBar { background: #0D0F14; color: #A3A9B8; border-bottom: 1px solid #1E222C; padding: 2px 6px; }
QMenuBar::item { background: transparent; padding: 5px 9px; border-radius: 4px; }
QMenuBar::item:selected, QMenuBar::item:pressed { background: #1B1F29; color: #E6E8EE; }
QMenu { background: #1B1F29; color: #E6E8EE; border: 1px solid #323848; border-radius: 8px; padding: 6px; }
QMenu::item { padding: 6px 26px 6px 12px; border-radius: 4px; background: transparent; }
QMenu::item:selected { background: #22356B; color: #FFFFFF; }
QMenu::item:disabled { color: #5A6070; }
QMenu::separator { height: 1px; background: #323848; margin: 4px 6px; }
QMenu::indicator { width: 14px; height: 14px; left: 6px; }
QMenu::indicator:checked { image: url("%CHECK%"); }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #323848; border-radius: 4px; min-height: 24px; margin: 2px; }
QScrollBar::handle:horizontal { background: #323848; border-radius: 4px; min-width: 24px; margin: 2px; }
QScrollBar::handle:hover { background: #4C5670; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
QToolTip { background: #1B1F29; color: #E6E8EE; border: 1px solid #323848; padding: 5px 8px; border-radius: 6px; }
QTableView, QTableWidget { background: #11141B; alternate-background-color: #151821; gridline-color: #1E222C; border: 1px solid #262B37; border-radius: 8px; selection-background-color: #22356B; selection-color: #FFFFFF; }
QHeaderView::section { background: #1B1F29; color: #A3A9B8; border: none; border-right: 1px solid #262B37; border-bottom: 1px solid #262B37; padding: 6px 8px; font-weight: 600; font-size: 12px; }
QTableCornerButton::section { background: #1B1F29; border: none; }
QListView, QListWidget { background: #11141B; border: 1px solid #262B37; border-radius: 8px; outline: 0; padding: 4px; }
QListView::item, QListWidget::item { padding: 6px 8px; border-radius: 6px; color: #E6E8EE; }
QListView::item:hover, QListWidget::item:hover { background: #1B1F29; }
QListView::item:selected, QListWidget::item:selected { background: #22356B; color: #FFFFFF; }
QTreeView { background: #11141B; }
QGroupBox { background: #11141B; border: 1px solid #1E222C; border-radius: 8px; margin-top: 24px; padding: 12px 10px 10px 10px; font-weight: 600; }
QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left; left: 2px; padding: 0 0 6px 0; color: #E6E8EE; }
QTabWidget::pane { border: 1px solid #262B37; border-radius: 8px; top: -1px; background: #151821; }
QTabBar::tab { background: transparent; color: #A3A9B8; padding: 6px 12px; border: none; border-bottom: 2px solid transparent; }
QTabBar::tab:selected { color: #E6E8EE; border-bottom-color: #4C7BE8; }
QTabBar::tab:hover { color: #E6E8EE; }
QProgressBar { background: #262B37; border: none; border-radius: 2px; max-height: 4px; text-align: center; color: transparent; }
QProgressBar::chunk { background: #7FB2FF; border-radius: 2px; }
QToolBar { background: #11141B; border: none; border-top: 1px solid #1E222C; spacing: 2px; padding: 2px 4px; }
QToolBar::separator { background: #262B37; width: 1px; margin: 6px 4px; }
QSplitter::handle { background: #1E222C; }
QStatusBar { background: #0D0F14; color: #8C92A3; }
QLabel[mdsRole="hint"] { color: #A3A9B8; font-size: 12px; }
QLabel[mdsRole="muted"] { color: #8C92A3; }
QFrame[mdsRole="card"] { background: #11141B; border: 1px solid #1E222C; border-radius: 8px; }
)QSS";
	qss.replace("%FONT%", family);
	qss.replace("%CHECK%", check);
	qss.replace("%UP%", up);
	qss.replace("%DOWN%", down);
	return qss;
}

void Apply(QWidget *window)
{
	if (!window)
		return;
	static QString cached;
	if (cached.isEmpty())
		cached = StyleSheet();
	window->setStyleSheet(cached);
}

/* Fenêtres d'OBS (propriétés, filtres…) ouvertes depuis le studio : une
 * feuille réduite (fond, textes, boutons, champs, cases, barres de
 * défilement). Les widgets propres à OBS (aperçu, listes à icônes, curseurs
 * de volume, boutons d'outils) gardent le thème d'OBS. */
QString HostedStyleSheet()
{
	QString qss = R"QSS(
QDialog { background: #151821; color: #E6E8EE; }
QLabel { color: #E6E8EE; background: transparent; }
QPushButton { background: #1B1F29; color: #E6E8EE; border: 1px solid #323848; border-radius: 6px; padding: 5px 12px; min-height: 18px; }
QPushButton:hover { background: #232836; border-color: #3E465A; }
QPushButton:pressed { background: #151821; }
QPushButton:checked { background: #22356B; border-color: #2F5FD0; color: #FFFFFF; }
QPushButton:disabled { background: #151821; border-color: #262B37; color: #5A6070; }
QLineEdit, QSpinBox, QDoubleSpinBox, QComboBox, QPlainTextEdit, QTextEdit {
  background: #0F1117; color: #E6E8EE; border: 1px solid #323848; border-radius: 6px; padding: 4px 8px;
  selection-background-color: #2F5FD0; selection-color: #FFFFFF; min-height: 18px; }
QLineEdit:focus, QSpinBox:focus, QDoubleSpinBox:focus, QComboBox:focus, QPlainTextEdit:focus, QTextEdit:focus { border-color: #4C7BE8; }
QLineEdit:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled, QComboBox:disabled { background: #11141B; color: #5A6070; border-color: #262B37; }
QSpinBox, QDoubleSpinBox { padding-right: 18px; }
QSpinBox::up-button, QDoubleSpinBox::up-button { subcontrol-origin: border; subcontrol-position: top right; width: 16px; border: none; background: transparent; margin: 2px 2px 0 0; }
QSpinBox::down-button, QDoubleSpinBox::down-button { subcontrol-origin: border; subcontrol-position: bottom right; width: 16px; border: none; background: transparent; margin: 0 2px 2px 0; }
QSpinBox::up-arrow, QDoubleSpinBox::up-arrow { image: url("%UP%"); width: 10px; height: 10px; }
QSpinBox::down-arrow, QDoubleSpinBox::down-arrow { image: url("%DOWN%"); width: 10px; height: 10px; }
QComboBox { padding-right: 22px; }
QComboBox::drop-down { subcontrol-origin: padding; subcontrol-position: center right; width: 20px; border: none; background: transparent; }
QComboBox::down-arrow { image: url("%DOWN%"); width: 10px; height: 10px; }
QComboBox QAbstractItemView { background: #1B1F29; color: #E6E8EE; border: 1px solid #323848; selection-background-color: #22356B; selection-color: #FFFFFF; outline: 0; }
QCheckBox, QRadioButton { spacing: 8px; background: transparent; color: #E6E8EE; }
QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #4C5670; background: #0F1117; border-radius: 4px; }
QCheckBox::indicator:checked { background: #2F5FD0; border-color: #2F5FD0; image: url("%CHECK%"); }
QScrollBar:vertical { background: transparent; width: 10px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: 10px; margin: 0; }
QScrollBar::handle:vertical { background: #323848; border-radius: 4px; min-height: 24px; margin: 2px; }
QScrollBar::handle:horizontal { background: #323848; border-radius: 4px; min-width: 24px; margin: 2px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; border: none; background: none; }
QScrollBar::add-page, QScrollBar::sub-page { background: none; }
)QSS";
	qss.replace("%CHECK%", ModuleFile("theme/check.svg"));
	qss.replace("%UP%", ModuleFile("theme/up.svg"));
	qss.replace("%DOWN%", ModuleFile("theme/down.svg"));
	return qss;
}

void ApplyHosted(QWidget *window)
{
	if (!window || window->property("mdsHosted").toBool() || !window->styleSheet().isEmpty())
		return;
	static QString cached;
	if (cached.isEmpty())
		cached = HostedStyleSheet();
	window->setProperty("mdsHosted", true);
	window->setStyleSheet(cached);
}

void SetRole(QAbstractButton *button, const char *role)
{
	if (!button)
		return;
	button->setProperty("mdsRole", QString::fromUtf8(role));
	button->style()->unpolish(button);
	button->style()->polish(button);
}

} // namespace Theme
