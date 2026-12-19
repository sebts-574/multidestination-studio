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

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <util/config-file.h>

#include <QAbstractButton>
#include <QApplication>
#include <QFontDatabase>
#include <QHash>
#include <QRegularExpression>
#include <QStyle>
#include <QWidget>

#include <cstring>
#include <vector>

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

constexpr const char *SETTINGS_SECTION = "MultidestinationStudio";
constexpr const char *FOLLOW_KEY = "FollowObsTheme";

/* Palettes, reprises du canevas de la refonte (pages « Thème … »). Chaque
 * couleur de la palette du plugin porte un nom ; un thème donne la valeur de
 * ces noms. Les couleurs sans nom (vert Aperçu, rouge Programme, GO, blanc
 * sur sélection…) ne changent pas. */
enum class Palette { Plugin, Yami, Grey, Acri, Classic, Rachni, Light };

struct Token {
	const char *hex; /* palette du plugin */
	const char *name;
};

const Token TOKENS[] = {
	{"#0D0F14", "window"},
	{"#11141B", "dock"},
	{"#151821", "panel"},
	{"#1B1F29", "raised"},
	{"#0F1117", "field"},
	{"#1E222C", "lineSoft"},
	{"#262B37", "line"},
	{"#323848", "lineStrong"},
	{"#4C5670", "check"},
	{"#E6E8EE", "text"},
	{"#A3A9B8", "text2"},
	{"#8C92A3", "muted"},
	{"#5A6070", "disabled"},
	{"#2F5FD0", "select"},
	{"#22356B", "selectBg"},
	{"#4C7BE8", "selectLine"},
	{"#4C8DFF", "handle"},
	{"#1C2A4A", "rowSel"},
	{"#A9B8D8", "rowSelText2"},
	{"#C2D0F0", "selText2"},
	{"#9DB2E0", "selText3"},
	{"#2F4A8F", "selBadge"},
	{"#DCE6FF", "selBadgeText"},
	{"#BCD2FF", "selIcon"},
	{"#7FB2FF", "media"},
	{"#1A2540", "mediaBg"},
	{"#9DBBFF", "armedText"},
	{"#18264A", "armedBg"},
	{"#23304E", "chip"},
	{"#C9D3E8", "chipText"},
	{"#1F2533", "badgeScene"},
	{"#10301F", "pvwBg"},
	{"#5BE0A0", "pvwText"},
	{"#2A1517", "pgmBg"},
	{"#FF8A82", "pgmText"},
	{"#3A2226", "pgmLine"},
	{"#1E1214", "dangerBg"},
	{"#5A2A2A", "dangerLine"},
	{"#2A1F0E", "warnBg"},
	{"#F2C46B", "warnText"},
	{"#6A4A1A", "warnLine"},
	{"#2A1A12", "stopBg"},
	{"#F2A36B", "stop"},
	/* États de survol et d'appui (pas dans le canevas : dérivés). */
	{"#232836", "hover"},
	{"#3E465A", "hoverLine"},
	{"#6A7594", "checkHover"},
	{"#FFFFFE", "primaryHover"},
	{"#C9CCD6", "primaryPressed"},
	{"#7A3434", "dangerHoverLine"},
	{"#FEFFFF", "strong"},
	/* Couleurs plus anciennes du code, rattachées à un nom. */
	{"#1B1D22", "window"},
	{"#24272E", "dock"},
	{"#2E323B", "line"},
	{"#262A33", "raised"},
	{"#4A4F5A", "lineStrong"},
	{"#E8E9EC", "text"},
	{"#8AB4F8", "media"},
	{"#2B3FD6", "select"},
	{"#4A4D57", "lineStrong"},
	{"#C8CAD0", "text2"},
	{"#14161C", "field"},
	{"#3A3F4E", "lineStrong"},
	{"#8FB0FF", "media"},
};

struct Value {
	const char *name;
	const char *hex;
};

/* Sélection bleue commune aux thèmes sombres d'OBS (Yami, Grey). */
const std::vector<Value> BLUE = {
	{"select", "#284CB8"},   {"selectBg", "#213E97"},     {"selectLine", "#476BD7"}, {"handle", "#718CDC"},
	{"rowSel", "#1A3278"},   {"rowSelText2", "#C2CCE8"},  {"selText2", "#C2CCE8"},   {"selText3", "#A8B6E0"},
	{"selBadge", "#284CB8"}, {"selBadgeText", "#E8EEFF"}, {"selIcon", "#C8D4F6"},    {"media", "#718CDC"},
	{"mediaBg", "#1A3278"},  {"armedText", "#A8BBF0"},    {"armedBg", "#1A3278"},    {"chipText", "#E1E1E1"},
	{"text", "#FFFFFF"},     {"text2", "#D2D2D2"},        {"muted", "#B4B4B4"},
};

std::vector<Value> With(std::vector<Value> base, const std::vector<Value> &extra)
{
	base.insert(base.end(), extra.begin(), extra.end());
	return base;
}

std::vector<Value> PaletteValues(Palette palette)
{
	switch (palette) {
	case Palette::Yami:
		return With(BLUE, {{"window", "#1D1F26"},
				   {"dock", "#272A33"},
				   {"panel", "#2E313B"},
				   {"raised", "#3C404D"},
				   {"field", "#3C404D"},
				   {"lineSoft", "#2E313B"},
				   {"line", "#3C404D"},
				   {"lineStrong", "#464B59"},
				   {"check", "#5B6273"},
				   {"disabled", "#6B7080"},
				   {"chip", "#323540"},
				   {"badgeScene", "#323540"},
				   {"hover", "#434756"},
				   {"hoverLine", "#565C6C"},
				   {"checkHover", "#7A8194"}});
	case Palette::Grey:
		return With(BLUE, {{"window", "#212121"},
				   {"dock", "#2F2F2F"},
				   {"panel", "#393939"},
				   {"raised", "#434343"},
				   {"field", "#434343"},
				   {"lineSoft", "#393939"},
				   {"line", "#434343"},
				   {"lineStrong", "#4D4D4D"},
				   {"check", "#616161"},
				   {"disabled", "#6E6E6E"},
				   {"chip", "#393939"},
				   {"badgeScene", "#393939"},
				   {"hover", "#4A4A4A"},
				   {"hoverLine", "#5C5C5C"},
				   {"checkHover", "#7A7A7A"}});
	case Palette::Acri:
		return With(BLUE, {{"window", "#101010"},    {"dock", "#181819"},        {"panel", "#202022"},
				   {"raised", "#162458"},    {"field", "#28282A"},       {"lineSoft", "#202022"},
				   {"line", "#28282A"},      {"lineStrong", "#3D3D3F"},  {"check", "#575757"},
				   {"muted", "#A8A8A8"},     {"disabled", "#5A5A5A"},    {"select", "#2A3A75"},
				   {"selectBg", "#162458"},  {"selectLine", "#4A64C8"},  {"handle", "#6F86E0"},
				   {"rowSel", "#131A30"},    {"rowSelText2", "#B8C2E6"}, {"selText2", "#B8C2E6"},
				   {"selText3", "#9DAAD8"},  {"selBadge", "#2A3A75"},    {"media", "#7F96E8"},
				   {"mediaBg", "#131A30"},   {"armedText", "#A8B8F0"},   {"armedBg", "#131A30"},
				   {"chip", "#28282A"},      {"badgeScene", "#28282A"},  {"hover", "#1C2C68"},
				   {"hoverLine", "#4A4A4D"}, {"checkHover", "#707070"}});
	case Palette::Classic:
		return With(BLUE, {{"window", "#3A393A"},      {"dock", "#1F1E1F"},         {"panel", "#2E2D2E"},
				   {"raised", "#4C4C4C"},      {"field", "#4C4C4C"},        {"lineSoft", "#2E2D2E"},
				   {"line", "#464546"},        {"lineStrong", "#5A595A"},   {"check", "#7A797A"},
				   {"disabled", "#6E6E6E"},    {"select", "#21476D"},       {"selectBg", "#19344C"},
				   {"selectLine", "#3D7BBF"},  {"handle", "#5A9BDF"},       {"rowSel", "#13283A"},
				   {"rowSelText2", "#BFD3E6"}, {"selText2", "#BFD3E6"},     {"selText3", "#A4BFD8"},
				   {"selBadge", "#21476D"},    {"selBadgeText", "#E6F0FA"}, {"selIcon", "#CFE0F2"},
				   {"media", "#6FA8E0"},       {"mediaBg", "#13283A"},      {"armedText", "#A4C6EA"},
				   {"armedBg", "#13283A"},     {"chip", "#2E2D2E"},         {"badgeScene", "#2E2D2E"},
				   {"hover", "#555555"},       {"hoverLine", "#6A696A"},    {"checkHover", "#8E8D8E"}});
	case Palette::Rachni:
		return With(BLUE, {{"window", "#31363B"},       {"dock", "#232629"},       {"panel", "#2A2E32"},
				   {"raised", "#3B4147"},       {"field", "#232629"},      {"lineSoft", "#2A2E32"},
				   {"line", "#3B4147"},         {"lineStrong", "#4A5157"}, {"check", "#6E7172"},
				   {"text2", "#D2D4D6"},        {"muted", "#B4B8BC"},      {"disabled", "#6E7276"},
				   {"select", "#914C67"},       {"selectBg", "#59424F"},   {"selectLine", "#F06092"},
				   {"handle", "#F06092"},       {"rowSel", "#3E2F38"},     {"rowSelText2", "#E3C4D0"},
				   {"selText2", "#E3C4D0"},     {"selText3", "#D0A8B8"},   {"selBadge", "#914C67"},
				   {"selBadgeText", "#FFE6EF"}, {"selIcon", "#FFD0E0"},    {"media", "#00BCD4"},
				   {"mediaBg", "#0E3B42"},      {"armedText", "#7FE3F0"},  {"armedBg", "#0E3B42"},
				   {"chip", "#2A2E32"},         {"badgeScene", "#2A2E32"}, {"hover", "#434A51"},
				   {"hoverLine", "#5A6268"},    {"checkHover", "#878A8B"}});
	case Palette::Light:
		return {{"window", "#D3D3D3"},
			{"dock", "#E5E5E5"},
			{"panel", "#F5F5F5"},
			{"raised", "#FEFEFE"},
			{"field", "#FEFEFE"},
			{"lineSoft", "#D9D9D9"},
			{"line", "#C8C8C8"},
			{"lineStrong", "#B0B0B0"},
			{"check", "#8C8C8C"},
			{"text", "#0A0A0A"},
			{"text2", "#3C3C3C"},
			{"muted", "#5A5A5A"},
			{"disabled", "#9A9A9A"},
			{"select", "#3A6FE0"},
			{"selectBg", "#3A6FE0"},
			{"selectLine", "#2A5BC8"},
			{"handle", "#2A5BC8"},
			{"rowSel", "#DCE7FF"},
			{"rowSelText2", "#2E3F66"},
			{"selText2", "#E8EEFF"},
			{"selText3", "#E8EEFF"},
			{"selBadge", "#2A5BC8"},
			{"selBadgeText", "#FFFFFF"},
			{"selIcon", "#2A5BC8"},
			{"media", "#2A5BC8"},
			{"mediaBg", "#DCE7FF"},
			{"armedText", "#1E4BB8"},
			{"armedBg", "#DCE7FF"},
			{"chip", "#E5E9F2"},
			{"chipText", "#1E2A44"},
			{"badgeScene", "#E5E5E5"},
			{"pvwBg", "#CFF2DF"},
			{"pvwText", "#0B5A33"},
			{"pgmBg", "#FADBD8"},
			{"pgmText", "#9A1F18"},
			{"pgmLine", "#E7A7A1"},
			{"dangerBg", "#FBE3E1"},
			{"dangerLine", "#E7A7A1"},
			{"warnBg", "#FFF1D6"},
			{"warnText", "#7A5200"},
			{"warnLine", "#E2C07A"},
			{"stopBg", "#FDE6D6"},
			{"stop", "#A8541E"},
			{"hover", "#EDEDED"},
			{"hoverLine", "#9A9A9A"},
			{"checkHover", "#6E6E6E"},
			{"primaryHover", "#2A2A2A"},
			{"primaryPressed", "#3C3C3C"},
			{"dangerHoverLine", "#D98A84"},
			{"strong", "#0A0A0A"}};
	case Palette::Plugin:
		break;
	}
	return {};
}

Palette current = Palette::Plugin;
bool initialized = false;
/* Couleur de la palette du plugin (0xRRGGBB) -> couleur de la palette en cours. */
QHash<QRgb, QColor> colorMap;
QString themedQss;
QString hostedQss;

void BuildMap(Palette palette)
{
	colorMap.clear();
	QHash<QString, QString> values;
	for (const Value &v : PaletteValues(palette))
		values.insert(QString::fromLatin1(v.name), QString::fromLatin1(v.hex));
	for (const Token &t : TOKENS) {
		const QString value = values.value(QString::fromLatin1(t.name));
		if (!value.isEmpty())
			colorMap.insert(QColor(QString::fromLatin1(t.hex)).rgb() & 0xFFFFFF, QColor(value));
	}
}

Palette ObsPalette()
{
	config_t *config = obs_frontend_get_user_config();
	const char *id = config ? config_get_string(config, "Appearance", "Theme") : nullptr;
	if (!id)
		return Palette::Plugin;
	const struct {
		const char *id;
		Palette palette;
	} known[] = {{"com.obsproject.Yami", Palette::Yami},
		     {"com.obsproject.Yami.Original", Palette::Yami},
		     {"com.obsproject.Yami.Grey", Palette::Grey},
		     {"com.obsproject.Yami.Acri", Palette::Acri},
		     {"com.obsproject.Yami.Classic", Palette::Classic},
		     {"com.obsproject.Yami.Rachni", Palette::Rachni},
		     {"com.obsproject.Yami.Light", Palette::Light}};
	for (const auto &k : known)
		if (std::strcmp(id, k.id) == 0)
			return k.palette;
	/* Système, thème perso ou téléchargé : palette du plugin. */
	return Palette::Plugin;
}

void SetColors()
{
	struct {
		QColor *color;
		const QColor &plugin;
	} all[] = {{&Window, Plugin::Window},
		   {&Dock, Plugin::Dock},
		   {&Panel, Plugin::Panel},
		   {&Raised, Plugin::Raised},
		   {&Field, Plugin::Field},
		   {&Line, Plugin::Line},
		   {&LineSoft, Plugin::LineSoft},
		   {&LineStrong, Plugin::LineStrong},
		   {&Text, Plugin::Text},
		   {&TextSecondary, Plugin::TextSecondary},
		   {&TextMuted, Plugin::TextMuted},
		   {&TextDisabled, Plugin::TextDisabled},
		   {&Preview, Plugin::Preview},
		   {&PreviewBg, Plugin::PreviewBg},
		   {&PreviewText, Plugin::PreviewText},
		   {&Program, Plugin::Program},
		   {&ProgramBg, Plugin::ProgramBg},
		   {&ProgramText, Plugin::ProgramText},
		   {&Select, Plugin::Select},
		   {&SelectBg, Plugin::SelectBg},
		   {&Handle, Plugin::Handle},
		   {&Media, Plugin::Media},
		   {&MediaBg, Plugin::MediaBg},
		   {&Stop, Plugin::Stop},
		   {&StopBg, Plugin::StopBg},
		   {&Warning, Plugin::Warning},
		   {&WarningText, Plugin::WarningText},
		   {&WarningBg, Plugin::WarningBg}};
	for (auto &c : all)
		*c.color = C(c.plugin);
}

QString HostedStyleSheet();

} // namespace

Notifier *Signals()
{
	static Notifier *notifier = new Notifier();
	return notifier;
}

bool FollowObs()
{
	config_t *config = obs_frontend_get_user_config();
	if (!config)
		return true;
	config_set_default_bool(config, SETTINGS_SECTION, FOLLOW_KEY, true);
	return config_get_bool(config, SETTINGS_SECTION, FOLLOW_KEY);
}

void SetFollowObs(bool follow)
{
	config_t *config = obs_frontend_get_user_config();
	if (config) {
		config_set_bool(config, SETTINGS_SECTION, FOLLOW_KEY, follow);
		config_save_safe(config, "tmp", nullptr);
	}
	Refresh();
}

bool IsLight()
{
	return current == Palette::Light;
}

QColor C(const QColor &pluginColor)
{
	auto it = colorMap.constFind(pluginColor.rgb() & 0xFFFFFF);
	if (it == colorMap.constEnd())
		return pluginColor;
	QColor result = *it;
	result.setAlpha(pluginColor.alpha());
	return result;
}

QString Css(const QString &text)
{
	if (colorMap.isEmpty())
		return text;
	static const QRegularExpression hex("#[0-9A-Fa-f]{6}\\b");
	QString result;
	result.reserve(text.size());
	qsizetype last = 0;
	auto it = hex.globalMatch(text);
	while (it.hasNext()) {
		const QRegularExpressionMatch m = it.next();
		result += QStringView(text).mid(last, m.capturedStart() - last);
		auto found = colorMap.constFind(QColor(m.captured()).rgb() & 0xFFFFFF);
		result += found == colorMap.constEnd() ? m.captured() : found->name(QColor::HexRgb).toUpper();
		last = m.capturedEnd();
	}
	result += QStringView(text).mid(last);
	return result;
}

void Style(QWidget *widget, const QString &qss)
{
	if (!widget)
		return;
	if (!initialized)
		Refresh();
	widget->setProperty("mdsQss", qss);
	widget->setStyleSheet(Css(qss));
}

void Refresh()
{
	const Palette wanted = FollowObs() ? ObsPalette() : Palette::Plugin;
	if (initialized && wanted == current)
		return;
	const bool first = !initialized;
	initialized = true;
	current = wanted;
	BuildMap(current);
	SetColors();
	themedQss.clear();
	hostedQss.clear();
	if (first)
		return;
	/* Fenêtres du plugin déjà ouvertes : nouvelles feuilles et couleurs. */
	for (QWidget *w : QApplication::allWidgets()) {
		if (w->property("mdsThemed").toBool()) {
			if (themedQss.isEmpty())
				themedQss = Css(StyleSheet());
			w->setStyleSheet(themedQss);
		} else if (w->property("mdsHosted").toBool()) {
			if (hostedQss.isEmpty())
				hostedQss = Css(HostedStyleSheet());
			w->setStyleSheet(hostedQss);
		}
		const QVariant qss = w->property("mdsQss");
		if (qss.isValid())
			w->setStyleSheet(Css(qss.toString()));
		if (w->property("mdsHighlight").isValid()) {
			w->setProperty("mdsHighlight", SelectBg);
			w->setProperty("mdsHover", Raised);
		}
	}
	emit Signals() -> changed();
	for (QWidget *w : QApplication::allWidgets())
		w->update();
}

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
QPushButton[mdsRole="primary"]:hover { background: #FFFFFE; }
QPushButton[mdsRole="primary"]:pressed { background: #C9CCD6; }
QPushButton[mdsRole="go"] { background: #17A866; color: #04140C; border: none; font-weight: 700; font-size: 15px; padding: 6px 22px; }
QPushButton[mdsRole="go"]:hover { background: #1DBF75; }
QPushButton[mdsRole="go"]:pressed { background: #12874F; }
QPushButton[mdsRole="danger"] { background: #1E1214; color: #FF8A82; border: 1px solid #5A2A2A; }
QPushButton[mdsRole="danger"]:hover { background: #2A1517; border-color: #7A3434; }
QPushButton[mdsRole="pill"] { border-radius: 14px; padding: 4px 12px; font-size: 12px; background: #151821; border-color: #262B37; }
QPushButton[mdsRole="pill"]:checked { background: #22356B; border-color: #2F5FD0; }
QPushButton[mdsRole="pill"]:hover { background: #232836; border-color: #3E465A; }
QPushButton[mdsRole="pill"][mdsFlash="true"] { background: #323848; border-color: #3E465A; }
QPushButton[mdsRole="pill"]:pressed { background: #4C5670; border-color: #6A7594; padding: 5px 12px 3px 12px; }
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
	if (!initialized)
		Refresh();
	if (themedQss.isEmpty())
		themedQss = Css(StyleSheet());
	window->setProperty("mdsThemed", true);
	window->setStyleSheet(themedQss);
}

/* Fenêtres d'OBS (propriétés, filtres…) ouvertes depuis le studio : une
 * feuille réduite (fond, textes, boutons, champs, cases, barres de
 * défilement). Les widgets propres à OBS (aperçu, listes à icônes, curseurs
 * de volume, boutons d'outils) gardent le thème d'OBS. */
namespace {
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
} // namespace

void ApplyHosted(QWidget *window)
{
	if (!window || window->property("mdsHosted").toBool() || !window->styleSheet().isEmpty())
		return;
	if (!initialized)
		Refresh();
	if (hostedQss.isEmpty())
		hostedQss = Css(HostedStyleSheet());
	window->setProperty("mdsHosted", true);
	window->setStyleSheet(hostedQss);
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
