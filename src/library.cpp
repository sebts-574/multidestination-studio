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

#include "library.hpp"
#include "dock-style.hpp"
#include "plugin-support.h"

#include "destination.hpp"
#include "frame-source.hpp"
#include "manager.hpp"
#include "scene-editor.hpp"
#include "show-folder.hpp"
#include "text.hpp"
#include "theme.hpp"

#include <obs-frontend-api.h>

#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QImageReader>
#include <QPainter>
#include <QPushButton>
#include <QStyledItemDelegate>
#include <QStandardPaths>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <map>
#include <cstring>

namespace Library {

namespace {

constexpr const char *DEST_KEY = "mds_library_dest";
constexpr const char *ORDER_KEY = "mds_library_order";
constexpr const char *FADE_KEY = "mds_library_fade_ms";
constexpr int DEFAULT_FADE_MS = 500;

std::string NameOf(obs_source_t *s)
{
	const char *n = s ? obs_source_get_name(s) : nullptr;
	return n ? n : "";
}

std::string DestOf(obs_source_t *group)
{
	OBSDataAutoRelease priv = obs_source_get_private_settings(group);
	return obs_data_get_string(priv, DEST_KEY);
}

/* Scènes de la destination : sa version de chaque scène qui la couvre. */
struct SceneRef {
	OBSSource main;
	OBSSource linked;
};
std::vector<SceneRef> ScenesOf(Destination *d)
{
	std::vector<SceneRef> out;
	for (OBSSource &s : Manager::MainScenes()) {
		if (!d->Covers(s))
			continue;
		if (OBSSource linked = d->LinkedScene(s))
			out.push_back({s, linked});
	}
	return out;
}

obs_sceneitem_t *ItemIn(obs_source_t *scene, obs_source_t *group)
{
	obs_scene_t *sc = obs_scene_from_source(scene);
	return sc ? obs_scene_find_source(sc, NameOf(group).c_str()) : nullptr;
}

/* Bibliothèques d'une destination, trouvées dans ses scènes. */
std::vector<OBSSource> LibrariesOf(Destination *d)
{
	std::vector<OBSSource> libs;
	const std::string id = d->Id();
	for (const SceneRef &ref : ScenesOf(d)) {
		struct Ctx {
			std::vector<OBSSource> *libs;
			const std::string *id;
		} ctx{&libs, &id};
		obs_scene_enum_items(
			obs_scene_from_source(ref.linked),
			[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
				auto *c = static_cast<Ctx *>(param);
				obs_source_t *src = obs_sceneitem_get_source(item);
				if (!obs_sceneitem_is_group(item) || !IsLibrary(src) || DestOf(src) != *c->id)
					return true;
				for (const OBSSource &l : *c->libs) {
					if (l.Get() == src)
						return true;
				}
				c->libs->push_back(OBSSource(src));
				return true;
			},
			&ctx);
	}
	std::sort(libs.begin(), libs.end(),
		  [](const OBSSource &a, const OBSSource &b) { return NameOf(a) < NameOf(b); });
	return libs;
}

std::vector<obs_sceneitem_t *> Children(obs_source_t *group)
{
	std::vector<obs_sceneitem_t *> items;
	obs_scene_t *gs = obs_group_from_source(group);
	if (!gs)
		return items;
	obs_scene_enum_items(
		gs,
		[](obs_scene_t *, obs_sceneitem_t *child, void *param) {
			auto *list = static_cast<std::vector<obs_sceneitem_t *> *>(param);
			if (!FrameSource::IsItem(child))
				list->insert(list->begin(), child);
			return true;
		},
		&items);
	return items;
}

std::vector<std::string> StoredOrder(obs_source_t *group)
{
	std::vector<std::string> names;
	OBSDataAutoRelease priv = obs_source_get_private_settings(group);
	OBSDataArrayAutoRelease arr = obs_data_get_array(priv, ORDER_KEY);
	for (size_t i = 0; i < obs_data_array_count(arr); i++) {
		OBSDataAutoRelease e = obs_data_array_item(arr, i);
		names.push_back(obs_data_get_string(e, "name"));
	}
	return names;
}

void StoreOrder(obs_source_t *group, const std::vector<std::string> &names)
{
	OBSDataAutoRelease priv = obs_source_get_private_settings(group);
	OBSDataArrayAutoRelease arr = obs_data_array_create();
	for (const std::string &n : names) {
		OBSDataAutoRelease e = obs_data_create();
		obs_data_set_string(e, "name", n.c_str());
		obs_data_array_push_back(arr, e);
	}
	obs_data_set_array(priv, ORDER_KEY, arr);
}

/* Ordre de passage : l'ordre enregistré, puis les sources ajoutées
 * ailleurs (dans le dock Sources), du haut vers le bas. */
std::vector<obs_sceneitem_t *> Ordered(obs_source_t *group)
{
	std::vector<obs_sceneitem_t *> children = Children(group);
	std::vector<obs_sceneitem_t *> out;
	for (const std::string &n : StoredOrder(group)) {
		auto it = std::find_if(children.begin(), children.end(),
				       [&](obs_sceneitem_t *c) { return NameOf(obs_sceneitem_get_source(c)) == n; });
		if (it != children.end()) {
			out.push_back(*it);
			children.erase(it);
		}
	}
	out.insert(out.end(), children.begin(), children.end());
	return out;
}

const char *TypeForFile(const QString &path, const char **key)
{
	const QString ext = QFileInfo(path).suffix().toLower();
	static const QStringList images = {"png", "jpg", "jpeg", "bmp", "gif", "webp", "tga", "psd", "jxr"};
	static const QStringList videos = {"mp4", "mov", "mkv", "webm", "avi", "m4v", "ts", "mpg", "mpeg", "mxf"};
	if (images.contains(ext)) {
		*key = "file";
		return "image_source";
	}
	if (videos.contains(ext)) {
		*key = "local_file";
		return "ffmpeg_source";
	}
	return nullptr;
}

std::string UniqueName(const std::string &base)
{
	std::string name = base;
	for (int i = 2;; i++) {
		OBSSourceAutoRelease existing = obs_get_source_by_name(name.c_str());
		if (!existing)
			return name;
		name = base + " " + std::to_string(i);
	}
}

bool AddSource(obs_source_t *group, Destination *d, obs_source_t *source);

/* Une source par fichier, en haut du groupe, à sa taille d'origine et
 * centrée sur la destination. La première est affichée, les suivantes
 * cachées si une autre l'est déjà. */
bool AddFile(obs_source_t *group, Destination *d, const QString &path)
{
	const char *key = nullptr;
	const char *type = TypeForFile(path, &key);
	obs_scene_t *gs = obs_group_from_source(group);
	if (!type || !gs)
		return false;
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_string(settings, key, path.toUtf8().constData());
	if (strcmp(type, "ffmpeg_source") == 0) {
		obs_data_set_bool(settings, "is_local_file", true);
		obs_data_set_bool(settings, "looping", true);
		obs_data_set_bool(settings, "restart_on_activate", true);
	}
	const std::string name = UniqueName(QFileInfo(path).completeBaseName().toStdString());
	OBSSourceAutoRelease source = obs_source_create(type, name.c_str(), settings, nullptr);
	if (!source)
		return false;
	ShowFolder::AdoptSource(source);
	return AddSource(group, d, source);
}

/* Source ajoutée à la bibliothèque (par référence), en haut du groupe, à sa
 * taille d'origine et centrée sur la destination. La première est
 * affichée, les suivantes cachées si une autre l'est déjà. */
bool AddSource(obs_source_t *group, Destination *d, obs_source_t *source)
{
	obs_scene_t *gs = obs_group_from_source(group);
	if (!gs || !source)
		return false;
	const std::string name = NameOf(source);
	bool anyVisible = false;
	for (obs_sceneitem_t *c : Children(group))
		anyVisible = anyVisible || obs_sceneitem_visible(c);

	obs_sceneitem_t *item = obs_scene_add(gs, source);
	if (!item)
		return false;
	obs_sceneitem_set_id(item, SceneEditor::UniqueItemId());
	/* Comme un fichier déposé dans le studio : taille d'origine, centré
	 * sur la destination ; on l'étire ensuite librement. */
	struct obs_transform_info info = {};
	obs_sceneitem_get_info2(item, &info);
	vec2_set(&info.pos, float(d->Width()) / 2.0f, float(d->Height()) / 2.0f);
	vec2_set(&info.scale, 1.0f, 1.0f);
	info.rot = 0.0f;
	info.alignment = OBS_ALIGN_CENTER;
	info.bounds_type = OBS_BOUNDS_NONE;
	obs_sceneitem_set_info2(item, &info);
	obs_sceneitem_set_visible(item, !anyVisible);

	std::vector<std::string> order = StoredOrder(group);
	order.push_back(name);
	StoreOrder(group, order);
	return true;
}

/* Affiche une source de la bibliothèque et cache les autres (Aperçu). */
void ShowOnly(obs_source_t *group, const std::string &name)
{
	for (obs_sceneitem_t *c : Children(group)) {
		const bool show = NameOf(obs_sceneitem_get_source(c)) == name;
		if (obs_sceneitem_visible(c) != show)
			obs_sceneitem_set_visible(c, show);
	}
}

/* Scènes (de toutes les destinations) où l'on cherche les bibliothèques. */
std::vector<OBSSource> AllLinkedScenes()
{
	std::vector<OBSSource> out;
	if (!Manager::Get().Ready())
		return out;
	for (OBSSource &s : Manager::MainScenes()) {
		for (Destination *d : Manager::Get().Destinations()) {
			OBSSource linked = d->LinkedScene(s);
			if (linked && std::find(out.begin(), out.end(), linked) == out.end())
				out.push_back(linked);
		}
	}
	return out;
}

bool SameTransform(obs_sceneitem_t *a, obs_sceneitem_t *b)
{
	struct obs_transform_info ia = {}, ib = {};
	struct obs_sceneitem_crop ca = {}, cb = {};
	obs_sceneitem_get_info2(a, &ia);
	obs_sceneitem_get_info2(b, &ib);
	obs_sceneitem_get_crop(a, &ca);
	obs_sceneitem_get_crop(b, &cb);
	return memcmp(&ia, &ib, sizeof(ia)) == 0 && memcmp(&ca, &cb, sizeof(ca)) == 0;
}

/* Une bibliothèque est un seul groupe posé dans plusieurs scènes. OBS place
 * les sources d'un groupe par rapport au groupe et, quand on en déplace ou
 * redimensionne une, recalcule le cadre du groupe en corrigeant sa position
 * dans la scène en cours seulement. La place du groupe (transformation et
 * rognage) est donc recopiée dans toutes les scènes qui l'utilisent. */
bool applying = false;

void SyncPlacements(obs_sceneitem_t *from)
{
	if (applying || !from)
		return;
	obs_source_t *group = obs_sceneitem_get_source(from);
	if (!IsLibrary(group))
		return;
	struct obs_transform_info info = {};
	struct obs_sceneitem_crop crop = {};
	obs_sceneitem_get_info2(from, &info);
	obs_sceneitem_get_crop(from, &crop);
	applying = true;
	for (OBSSource &scene : AllLinkedScenes()) {
		obs_sceneitem_t *other = ItemIn(scene, group);
		if (!other || other == from || SameTransform(other, from))
			continue;
		obs_sceneitem_defer_update_begin(other);
		obs_sceneitem_set_info2(other, &info);
		obs_sceneitem_set_crop(other, &crop);
		obs_sceneitem_defer_update_end(other);
	}
	applying = false;
}

/* Changements de transformation dans les scènes : signal "item_transform"
 * de chaque scène, traité sur le fil de l'interface. */
/* Référence forte sur la scène : son gestionnaire de signaux reste valide
 * jusqu'à la déconnexion (le signal est détruit avant la scène). */
std::vector<std::pair<OBSSource, OBSSignal>> watched;

void OnItemTransform(void *, calldata_t *cd)
{
	auto *item = static_cast<obs_sceneitem_t *>(calldata_ptr(cd, "item"));
	if (!item || applying)
		return;
	obs_source_t *src = obs_sceneitem_get_source(item);
	if (!src || !obs_source_is_group(src))
		return;
	OBSWeakSource scene = OBSGetWeakRef(obs_scene_get_source(obs_sceneitem_get_scene(item)));
	const int64_t id = obs_sceneitem_get_id(item);
	QMetaObject::invokeMethod(
		qApp,
		[scene, id]() {
			OBSSource s = OBSGetStrongRef(scene);
			obs_scene_t *sc = s ? obs_scene_from_source(s) : nullptr;
			if (obs_sceneitem_t *it = sc ? obs_scene_find_sceneitem_by_id(sc, id) : nullptr)
				SyncPlacements(it);
		},
		Qt::QueuedConnection);
}

/* Fichier d'une bibliothèque rendu visible, quel que soit le chemin
 * (Companion, Stream Deck, œil du studio, action d'OBS) : il passe aussi à
 * l'antenne. */
std::vector<std::pair<OBSSource, OBSSignal>> visibilityWatched;
std::map<obs_source_t *, int> pendingFade;

void OnItemVisible(void *, calldata_t *cd)
{
	if (!calldata_bool(cd, "visible"))
		return;
	auto *item = static_cast<obs_sceneitem_t *>(calldata_ptr(cd, "item"));
	auto *scene = static_cast<obs_scene_t *>(calldata_ptr(cd, "scene"));
	if (!item || !scene)
		return;
	OBSWeakSource weakGroup = OBSGetWeakRef(obs_scene_get_source(scene));
	const std::string name = NameOf(obs_sceneitem_get_source(item));
	QMetaObject::invokeMethod(
		qApp,
		[weakGroup, name]() {
			OBSSource group = OBSGetStrongRef(weakGroup);
			if (!group)
				return;
			int fade = -1;
			if (auto it = pendingFade.find(group.Get()); it != pendingFade.end()) {
				fade = it->second;
				pendingFade.erase(it);
			}
			ShowOnAir(group, name, fade);
		},
		Qt::QueuedConnection);
}

void RefreshWatches()
{
	const std::vector<OBSSource> scenes = AllLinkedScenes();
	/* Numéros en double (bibliothèques et cadres créés avant 1.4.3). */
	for (const OBSSource &s : scenes)
		SceneEditor::FixGroupIds(obs_scene_from_source(s));
	/* Scènes disparues. */
	watched.erase(std::remove_if(watched.begin(), watched.end(),
				     [&](const std::pair<OBSSource, OBSSignal> &w) {
					     return std::find(scenes.begin(), scenes.end(), w.first) == scenes.end();
				     }),
		      watched.end());
	for (const OBSSource &s : scenes) {
		const bool known = std::any_of(watched.begin(), watched.end(),
					       [&](const auto &w) { return w.first.Get() == s.Get(); });
		if (!known)
			watched.emplace_back(s, OBSSignal(obs_source_get_signal_handler(s), "item_transform",
							  OnItemTransform, nullptr));
	}

	/* Bibliothèques (groupes d'origine, pas les copies à l'antenne). */
	std::vector<OBSSource> libraries;
	for (const OBSSource &s : scenes) {
		obs_scene_enum_items(
			obs_scene_from_source(s),
			[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
				auto *list = static_cast<std::vector<OBSSource> *>(param);
				obs_source_t *g = obs_sceneitem_get_source(item);
				if (obs_sceneitem_is_group(item) && !obs_obj_is_private(g) && IsLibrary(g) &&
				    std::none_of(list->begin(), list->end(),
						 [g](const OBSSource &o) { return o.Get() == g; }))
					list->emplace_back(g);
				return true;
			},
			&libraries);
	}
	visibilityWatched.erase(std::remove_if(visibilityWatched.begin(), visibilityWatched.end(),
					       [&](const std::pair<OBSSource, OBSSignal> &w) {
						       return std::find(libraries.begin(), libraries.end(), w.first) ==
							      libraries.end();
					       }),
				visibilityWatched.end());
	for (const OBSSource &g : libraries) {
		const bool known = std::any_of(visibilityWatched.begin(), visibilityWatched.end(),
					       [&](const auto &w) { return w.first.Get() == g.Get(); });
		if (!known)
			visibilityWatched.emplace_back(g, OBSSignal(obs_source_get_signal_handler(g), "item_visible",
								    OnItemVisible, nullptr));
	}
}

QTimer *watchTimer = nullptr;

/* Pose la bibliothèque dans une scène, sous toutes les autres sources, à
 * la place qu'elle a déjà dans ses autres scènes (rien n'est écrasé) ; en
 * haut à gauche si elle n'est encore dans aucune. */
void PlaceIn(obs_source_t *scene, obs_source_t *group)
{
	obs_scene_t *sc = obs_scene_from_source(scene);
	if (!sc || ItemIn(scene, group))
		return;
	obs_sceneitem_t *existing = nullptr;
	for (OBSSource &other : AllLinkedScenes()) {
		if (other.Get() == scene)
			continue;
		if ((existing = ItemIn(other, group)) != nullptr)
			break;
	}
	obs_sceneitem_t *item = obs_scene_add(sc, group);
	if (!item)
		return;
	applying = true;
	if (existing) {
		struct obs_transform_info info = {};
		struct obs_sceneitem_crop crop = {};
		obs_sceneitem_get_info2(existing, &info);
		obs_sceneitem_get_crop(existing, &crop);
		obs_sceneitem_set_info2(item, &info);
		obs_sceneitem_set_crop(item, &crop);
	} else {
		struct vec2 pos = {0.0f, 0.0f};
		obs_sceneitem_set_pos(item, &pos);
	}
	obs_sceneitem_set_order(item, OBS_ORDER_MOVE_BOTTOM);
	applying = false;
}

} // namespace
bool SameFiles(obs_source_t *copy, obs_source_t *group);
namespace {

/* ---- Fichiers en vignettes (refonte 1.5.0) ---- */

constexpr int ROLE_PREVIEW = Qt::UserRole + 1;
constexpr int ROLE_ONAIR = Qt::UserRole + 2;
constexpr int ROLE_INFO = Qt::UserRole + 3;

/* Chemin du fichier d'une source (image, média). */
QString FileOf(obs_source_t *src)
{
	OBSDataAutoRelease settings = obs_source_get_settings(src);
	for (const char *key : {"file", "local_file"}) {
		const char *f = obs_data_get_string(settings, key);
		if (f && *f)
			return QString::fromUtf8(f);
	}
	return {};
}

/* Vignette : l'image elle-même pour une image, sinon un pictogramme et
 * l'extension (aucune image n'est extraite des vidéos). */
QIcon Thumbnail(const QString &file, const QSize &size)
{
	QPixmap pix(size);
	pix.fill(Theme::C(QColor(0x0F, 0x11, 0x17)));
	QPainter p(&pix);
	p.setRenderHint(QPainter::Antialiasing);
	QImageReader reader(file);
	reader.setAutoTransform(true);
	bool drawn = false;
	if (!file.isEmpty() && reader.canRead()) {
		const QSize src = reader.size();
		if (src.isValid())
			reader.setScaledSize(src.scaled(size, Qt::KeepAspectRatio));
		const QImage img = reader.read();
		if (!img.isNull()) {
			p.drawImage(QPoint((size.width() - img.width()) / 2, (size.height() - img.height()) / 2), img);
			drawn = true;
		}
	}
	if (!drawn) {
		p.setPen(Qt::NoPen);
		p.setBrush(Theme::C(QColor(0x32, 0x38, 0x48)));
		const QPointF c(size.width() / 2.0, size.height() / 2.0 - 6);
		const QPointF tri[3] = {c + QPointF(-7, -9), c + QPointF(-7, 9), c + QPointF(9, 0)};
		p.drawPolygon(tri, 3);
		QFont f = p.font();
		f.setPixelSize(10);
		f.setBold(true);
		p.setFont(f);
		p.setPen(Theme::C(QColor(0x8C, 0x92, 0xA3)));
		const QString ext = QFileInfo(file).suffix().toUpper();
		p.drawText(QRect(0, size.height() / 2 + 8, size.width(), 14), Qt::AlignCenter,
			   ext.isEmpty() ? QString::fromUtf8("—") : ext);
	}
	p.end();
	return QIcon(pix);
}

/* Ligne d'un fichier : vignette, nom, état (Aperçu en vert, antenne en
 * rouge). */
class FileDelegate : public QStyledItemDelegate {
public:
	using QStyledItemDelegate::QStyledItemDelegate;

	QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return QSize(200, 66); }

	void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
	{
		p->save();
		p->setRenderHint(QPainter::Antialiasing);
		const QRect r = option.rect.adjusted(2, 2, -2, -2);
		const bool selected = option.state & QStyle::State_Selected;
		p->setPen(Qt::NoPen);
		p->setBrush(selected ? Theme::SelectBg
				     : (option.state & QStyle::State_MouseOver ? Theme::Raised : Theme::Panel));
		p->drawRoundedRect(r, 6, 6);
		const QRect thumb(r.left() + 6, r.top() + 5, 96, 54);
		const QIcon icon = index.data(Qt::DecorationRole).value<QIcon>();
		icon.paint(p, thumb);
		const bool preview = index.data(ROLE_PREVIEW).toBool();
		const bool onAir = index.data(ROLE_ONAIR).toBool();
		if (preview || onAir) {
			/* Les deux : rouge dehors, vert dedans. */
			if (onAir) {
				p->setPen(QPen(Theme::Program, 2));
				p->setBrush(Qt::NoBrush);
				p->drawRoundedRect(QRectF(thumb).adjusted(-1, -1, 1, 1), 3, 3);
			}
			if (preview) {
				p->setPen(QPen(Theme::Preview, 2));
				p->setBrush(Qt::NoBrush);
				p->drawRoundedRect(QRectF(thumb).adjusted(onAir ? 2 : -1, onAir ? 2 : -1,
									  onAir ? -2 : 1, onAir ? -2 : 1),
						   3, 3);
			}
		}
		const int tx = thumb.right() + 12;
		QFont f = option.font;
		f.setWeight(QFont::DemiBold);
		p->setFont(f);
		p->setPen(Theme::Text);
		const QRect nameRect(tx, r.top() + 10, r.right() - tx - 8, 20);
		p->drawText(nameRect, Qt::AlignLeft | Qt::AlignVCenter,
			    QFontMetrics(f).elidedText(index.data(Qt::DisplayRole).toString(), Qt::ElideMiddle,
						       nameRect.width()));
		f.setWeight(QFont::Normal);
		f.setPixelSize(11);
		p->setFont(f);
		int x = tx;
		auto pill = [&](const QString &text, const QColor &bg, const QColor &fg) {
			const int w = QFontMetrics(f).horizontalAdvance(text) + 14;
			const QRect pr(x, r.top() + 36, w, 18);
			p->setPen(Qt::NoPen);
			p->setBrush(bg);
			p->drawRoundedRect(pr, 9, 9);
			p->setPen(fg);
			p->drawText(pr, Qt::AlignCenter, text);
			x += w + 6;
		};
		if (preview)
			pill(Tr("MDS.LibInPreview"), Theme::PreviewBg, Theme::PreviewText);
		if (onAir)
			pill(Tr("MDS.LibOnAir"), Theme::ProgramBg, Theme::ProgramText);
		const QString info = index.data(ROLE_INFO).toString();
		if (!info.isEmpty()) {
			p->setPen(Theme::TextMuted);
			p->drawText(QRect(x, r.top() + 36, r.right() - x - 8, 18), Qt::AlignLeft | Qt::AlignVCenter,
				    info);
		}
		p->restore();
	}
};

class LibraryDialog : public QDialog {
public:
	LibraryDialog(QWidget *parent, Destination *d) : QDialog(parent), dest(d)
	{
		Theme::Apply(this);
		setWindowTitle(Tr("MDS.LibTitle").arg(QString::fromStdString(d->Name())));
		resize(760, 520);
		auto *root = new QVBoxLayout(this);

		auto *top = new QHBoxLayout();
		top->addWidget(new QLabel(Tr("MDS.LibLibrary"), this));
		combo = new QComboBox(this);
		combo->setMinimumWidth(220);
		top->addWidget(combo, 1);
		auto *newBtn = new QPushButton(Tr("MDS.LibNew"), this);
		renameBtn = new QPushButton(Tr("MDS.LibRename"), this);
		deleteBtn = new QPushButton(Tr("MDS.LibDelete"), this);
		top->addWidget(newBtn);
		top->addWidget(renameBtn);
		top->addWidget(deleteBtn);
		root->addLayout(top);

		auto *body = new QHBoxLayout();
		auto *left = new QVBoxLayout();
		left->addWidget(new QLabel(Tr("MDS.LibFiles"), this));
		files = new QListWidget(this);
		DockStyle::NoFocusFrame(files);
		files->setDragDropMode(QAbstractItemView::InternalMove);
		files->setSelectionMode(QAbstractItemView::SingleSelection);
		files->setItemDelegate(new FileDelegate(files));
		files->setMouseTracking(true);
		files->setSpacing(1);
		left->addWidget(files, 1);
		auto *fileBtns = new QHBoxLayout();
		addBtn = new QPushButton(Tr("MDS.LibAddFiles"), this);
		existingBtn = new QPushButton(Tr("MDS.LibAddExisting"), this);
		removeBtn = new QPushButton(Tr("MDS.LibRemoveFile"), this);
		showBtn = new QPushButton(Tr("MDS.LibShow"), this);
		fileBtns->addWidget(addBtn);
		fileBtns->addWidget(existingBtn);
		fileBtns->addWidget(removeBtn);
		fileBtns->addStretch(1);
		fileBtns->addWidget(showBtn);
		left->addLayout(fileBtns);
		body->addLayout(left, 3);

		auto *right = new QVBoxLayout();
		right->addWidget(new QLabel(Tr("MDS.LibScenes"), this));
		scenes = new QListWidget(this);
		DockStyle::NoFocusFrame(scenes);
		right->addWidget(scenes, 1);
		allBtn = new QPushButton(Tr("MDS.LibAllScenes"), this);
		right->addWidget(allBtn);
		body->addLayout(right, 2);
		root->addLayout(body, 1);

		auto *fadeRow = new QHBoxLayout();
		fadeRow->addWidget(new QLabel(Tr("MDS.LibFade"), this));
		fadeBox = new QDoubleSpinBox(this);
		fadeBox->setRange(0.0, 10.0);
		fadeBox->setSingleStep(0.1);
		fadeBox->setDecimals(1);
		fadeBox->setSuffix(" s");
		fadeBox->setToolTip(Tr("MDS.LibFadeTip"));
		fadeRow->addWidget(fadeBox);
		fadeRow->addStretch(1);
		root->addLayout(fadeRow);

		auto *hint = new QLabel(Tr("MDS.LibHint"), this);
		hint->setWordWrap(true);
		Theme::Style(hint, "color: #FEFFFF;");
		root->addWidget(hint);
		auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
		root->addWidget(buttons);

		connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
		connect(combo, &QComboBox::currentIndexChanged, this, [this]() { FillCurrent(); });
		connect(newBtn, &QPushButton::clicked, this, [this]() { NewLibrary(); });
		connect(renameBtn, &QPushButton::clicked, this, [this]() { RenameLibrary(); });
		connect(deleteBtn, &QPushButton::clicked, this, [this]() { DeleteLibrary(); });
		connect(addBtn, &QPushButton::clicked, this, [this]() { AddFiles(); });
		connect(existingBtn, &QPushButton::clicked, this, [this]() { AddExisting(); });
		connect(removeBtn, &QPushButton::clicked, this, [this]() { RemoveFile(); });
		connect(showBtn, &QPushButton::clicked, this, [this]() { ShowSelected(); });
		connect(files, &QListWidget::itemDoubleClicked, this, [this]() { ShowSelected(); });
		connect(files->model(), &QAbstractItemModel::rowsMoved, this, [this]() { SaveOrder(); });
		connect(fadeBox, &QDoubleSpinBox::valueChanged, this, [this](double v) {
			if (filling)
				return;
			if (OBSSource lib = Current())
				SetFadeMs(lib, int(v * 1000.0 + 0.5));
		});
		connect(scenes, &QListWidget::itemChanged, this, [this](QListWidgetItem *it) { SceneToggled(it); });
		connect(allBtn, &QPushButton::clicked, this, [this]() {
			for (int i = 0; i < scenes->count(); i++)
				scenes->item(i)->setCheckState(Qt::Checked);
		});
		FillLibraries();
		/* Aperçu / antenne suivis pendant que la fenêtre est ouverte. */
		auto *ticker = new QTimer(this);
		connect(ticker, &QTimer::timeout, this, [this]() { UpdateStates(); });
		ticker->start(700);
	}

private:
	void UpdateStates()
	{
		OBSSource lib = Current();
		if (!lib || filling)
			return;
		const std::string onAir = OnAirName(lib);
		std::map<std::string, bool> visible;
		for (obs_sceneitem_t *c : Children(lib))
			visible[NameOf(obs_sceneitem_get_source(c))] = obs_sceneitem_visible(c);
		for (int i = 0; i < files->count(); i++) {
			QListWidgetItem *it = files->item(i);
			const std::string name = it->text().toStdString();
			const bool preview = visible[name];
			const bool air = !onAir.empty() && name == onAir;
			if (it->data(ROLE_PREVIEW).toBool() != preview)
				it->setData(ROLE_PREVIEW, preview);
			if (it->data(ROLE_ONAIR).toBool() != air)
				it->setData(ROLE_ONAIR, air);
		}
	}

	Destination *dest;
	QComboBox *combo = nullptr;
	QListWidget *files = nullptr;
	QListWidget *scenes = nullptr;
	QDoubleSpinBox *fadeBox = nullptr;
	QPushButton *renameBtn = nullptr, *deleteBtn = nullptr, *addBtn = nullptr, *existingBtn = nullptr,
		    *removeBtn = nullptr, *showBtn = nullptr, *allBtn = nullptr;
	bool filling = false;

	OBSSource Current() const
	{
		const QString name = combo->currentData().toString();
		if (name.isEmpty())
			return nullptr;
		for (OBSSource &l : LibrariesOf(dest)) {
			if (QString::fromStdString(NameOf(l)) == name)
				return l;
		}
		return nullptr;
	}

	void FillLibraries(const std::string &select = "")
	{
		filling = true;
		combo->clear();
		for (OBSSource &l : LibrariesOf(dest)) {
			const QString n = QString::fromStdString(NameOf(l));
			combo->addItem(n, n);
		}
		if (!select.empty())
			combo->setCurrentIndex(combo->findData(QString::fromStdString(select)));
		filling = false;
		FillCurrent();
	}

	void FillCurrent()
	{
		if (filling)
			return;
		filling = true;
		OBSSource lib = Current();
		files->clear();
		scenes->clear();
		for (QPushButton *b : {renameBtn, deleteBtn, addBtn, existingBtn, removeBtn, showBtn, allBtn})
			b->setEnabled(lib != nullptr);
		fadeBox->setEnabled(lib != nullptr);
		fadeBox->setValue(lib ? FadeMs(lib) / 1000.0 : DEFAULT_FADE_MS / 1000.0);
		if (lib) {
			const std::string onAir = OnAirName(lib);
			for (obs_sceneitem_t *c : Ordered(lib)) {
				obs_source_t *src = obs_sceneitem_get_source(c);
				const std::string name = NameOf(src);
				auto *it = new QListWidgetItem(QString::fromStdString(name));
				const QString file = FileOf(src);
				it->setIcon(Thumbnail(file, QSize(96, 54)));
				it->setToolTip(file);
				it->setData(ROLE_PREVIEW, obs_sceneitem_visible(c));
				it->setData(ROLE_ONAIR, !onAir.empty() && name == onAir);
				it->setData(ROLE_INFO, QFileInfo(file).suffix().toUpper());
				files->addItem(it);
			}
			for (const SceneRef &ref : ScenesOf(dest)) {
				auto *it = new QListWidgetItem(QString::fromStdString(NameOf(ref.main)));
				it->setFlags(it->flags() | Qt::ItemIsUserCheckable);
				it->setCheckState(ItemIn(ref.linked, lib) ? Qt::Checked : Qt::Unchecked);
				it->setData(Qt::UserRole, QString::fromStdString(NameOf(ref.main)));
				scenes->addItem(it);
			}
		}
		filling = false;
	}

	/* Fichier à l'antenne : celui affiché dans la copie de la bibliothèque
	 * qui est dans la scène à l'antenne de la destination (vide si la
	 * bibliothèque n'y est pas, ou si l'état n'est pas net). */
	std::string OnAirName(obs_source_t *lib) const
	{
		OBSSource live = dest->LiveScene();
		obs_scene_t *scene = live ? obs_scene_from_source(live) : nullptr;
		if (!scene)
			return {};
		struct Ctx {
			obs_source_t *lib;
			std::vector<std::string> shown;
		} ctx{lib, {}};
		obs_scene_enum_items(
			scene,
			[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
				auto *c = static_cast<Ctx *>(param);
				obs_source_t *copy = obs_sceneitem_get_source(item);
				if (!obs_sceneitem_is_group(item) || !obs_sceneitem_visible(item))
					return true;
				if (copy != c->lib && !SameFiles(copy, c->lib))
					return true;
				for (obs_sceneitem_t *ch : Children(copy)) {
					if (obs_sceneitem_visible(ch))
						c->shown.push_back(NameOf(obs_sceneitem_get_source(ch)));
				}
				return true;
			},
			&ctx);
		/* Un seul fichier visible : l'état est sûr. Pendant un fondu,
		 * deux le sont : rien n'est marqué. */
		return ctx.shown.size() == 1 ? ctx.shown.front() : std::string();
	}

	std::string AskName(const QString &title, const QString &initial)
	{
		for (;;) {
			bool ok = false;
			const QString n =
				QInputDialog::getText(this, title, Tr("MDS.Name"), QLineEdit::Normal, initial, &ok)
					.trimmed();
			if (!ok || n.isEmpty())
				return "";
			OBSSourceAutoRelease existing = obs_get_source_by_name(n.toUtf8().constData());
			if (!existing)
				return n.toStdString();
			QMessageBox::warning(this, title, Tr("MDS.SourceExists"));
		}
	}

	void NewLibrary()
	{
		const std::vector<SceneRef> refs = ScenesOf(dest);
		if (refs.empty()) {
			QMessageBox::information(this, Tr("MDS.LibNew"), Tr("MDS.LibNoScenes"));
			return;
		}
		const std::string name = AskName(Tr("MDS.LibNew"), Tr("MDS.LibDefaultName"));
		if (name.empty())
			return;
		/* Le groupe est créé dans la première scène, puis posé par
		 * référence dans toutes les scènes de la destination. */
		obs_sceneitem_t *item =
			obs_scene_add_group2(obs_scene_from_source(refs.front().linked), name.c_str(), true);
		if (!item)
			return;
		obs_source_t *group = obs_sceneitem_get_source(item);
		OBSDataAutoRelease priv = obs_source_get_private_settings(group);
		obs_data_set_string(priv, DEST_KEY, dest->Id().c_str());
		obs_sceneitem_set_order(item, OBS_ORDER_MOVE_BOTTOM);
		for (size_t i = 1; i < refs.size(); i++)
			PlaceIn(refs[i].linked, group);
		FillLibraries(name);
	}

	void RenameLibrary()
	{
		OBSSource lib = Current();
		if (!lib)
			return;
		const std::string name = AskName(Tr("MDS.LibRename"), QString::fromStdString(NameOf(lib)));
		if (name.empty())
			return;
		obs_source_set_name(lib, name.c_str());
		FillLibraries(name);
	}

	void DeleteLibrary()
	{
		OBSSource lib = Current();
		if (!lib)
			return;
		if (QMessageBox::question(this, Tr("MDS.LibDelete"),
					  Tr("MDS.LibDeleteQuestion").arg(QString::fromStdString(NameOf(lib)))) !=
		    QMessageBox::Yes)
			return;
		for (const SceneRef &ref : ScenesOf(dest)) {
			if (obs_sceneitem_t *item = ItemIn(ref.linked, lib))
				obs_sceneitem_remove(item);
		}
		FillLibraries();
	}

	void AddFiles()
	{
		OBSSource lib = Current();
		if (!lib)
			return;
		const QStringList paths = QFileDialog::getOpenFileNames(
			this, Tr("MDS.LibAddFiles"), QStandardPaths::writableLocation(QStandardPaths::PicturesLocation),
			Tr("MDS.LibFileFilter") +
				" (*.png *.jpg *.jpeg *.bmp *.gif *.webp *.tga *.psd *.jxr *.mp4 *.mov *.mkv *.webm "
				"*.avi *.m4v *.ts *.mpg *.mpeg *.mxf)");
		for (const QString &p : paths)
			AddFile(lib, dest, p);
		FillCurrent();
	}

	/* Sources vidéo du show (pas les scènes, groupes ni cadres) qui ne
	 * sont pas déjà dans la bibliothèque. */
	void AddExisting()
	{
		OBSSource lib = Current();
		if (!lib)
			return;
		std::vector<std::string> inLib;
		for (obs_sceneitem_t *c : Children(lib))
			inLib.push_back(NameOf(obs_sceneitem_get_source(c)));
		struct Ctx {
			std::vector<std::string> *inLib;
			QStringList *names;
		};
		QStringList names;
		Ctx ctx{&inLib, &names};
		obs_enum_sources(
			[](void *param, obs_source_t *src) {
				auto *c = static_cast<Ctx *>(param);
				if (obs_source_is_group(src) || obs_source_is_scene(src) ||
				    strcmp(obs_source_get_unversioned_id(src), FrameSource::ID) == 0 ||
				    !(obs_source_get_output_flags(src) & OBS_SOURCE_VIDEO))
					return true;
				const std::string n = NameOf(src);
				if (std::find(c->inLib->begin(), c->inLib->end(), n) == c->inLib->end())
					c->names->append(QString::fromStdString(n));
				return true;
			},
			&ctx);
		names.sort(Qt::CaseInsensitive);
		if (names.isEmpty()) {
			QMessageBox::information(this, Tr("MDS.LibAddExisting"), Tr("MDS.LibNoSources"));
			return;
		}

		QDialog pick(this);
		Theme::Apply(&pick);
		pick.setWindowTitle(Tr("MDS.LibAddExisting"));
		pick.resize(420, 460);
		auto *layout = new QVBoxLayout(&pick);
		auto *list = new QListWidget(&pick);
		DockStyle::NoFocusFrame(list);
		list->setSelectionMode(QAbstractItemView::ExtendedSelection);
		list->addItems(names);
		layout->addWidget(list, 1);
		auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &pick);
		layout->addWidget(buttons);
		connect(buttons, &QDialogButtonBox::accepted, &pick, &QDialog::accept);
		connect(buttons, &QDialogButtonBox::rejected, &pick, &QDialog::reject);
		connect(list, &QListWidget::itemDoubleClicked, &pick, &QDialog::accept);
		if (pick.exec() != QDialog::Accepted)
			return;
		for (QListWidgetItem *it : list->selectedItems()) {
			OBSSourceAutoRelease src = obs_get_source_by_name(it->text().toUtf8().constData());
			if (src)
				AddSource(lib, dest, src);
		}
		FillCurrent();
	}

	void RemoveFile()
	{
		OBSSource lib = Current();
		QListWidgetItem *sel = files->currentItem();
		if (!lib || !sel)
			return;
		const std::string name = sel->text().toStdString();
		for (obs_sceneitem_t *c : Children(lib)) {
			if (NameOf(obs_sceneitem_get_source(c)) == name) {
				obs_sceneitem_remove(c);
				break;
			}
		}
		std::vector<std::string> order = StoredOrder(lib);
		order.erase(std::remove(order.begin(), order.end(), name), order.end());
		StoreOrder(lib, order);
		FillCurrent();
	}

	void ShowSelected()
	{
		OBSSource lib = Current();
		QListWidgetItem *sel = files->currentItem();
		if (!lib || !sel)
			return;
		ShowOnly(lib, sel->text().toStdString());
		const int row = files->currentRow();
		FillCurrent();
		files->setCurrentRow(row);
	}

	void SaveOrder()
	{
		OBSSource lib = Current();
		if (!lib)
			return;
		std::vector<std::string> order;
		for (int i = 0; i < files->count(); i++)
			order.push_back(files->item(i)->text().toStdString());
		StoreOrder(lib, order);
	}

	void SceneToggled(QListWidgetItem *it)
	{
		if (filling)
			return;
		OBSSource lib = Current();
		if (!lib)
			return;
		const std::string sceneName = it->data(Qt::UserRole).toString().toStdString();
		int placed = 0;
		const std::vector<SceneRef> refs = ScenesOf(dest);
		for (const SceneRef &ref : refs)
			placed += ItemIn(ref.linked, lib) ? 1 : 0;
		for (const SceneRef &ref : refs) {
			if (NameOf(ref.main) != sceneName)
				continue;
			if (it->checkState() == Qt::Checked) {
				PlaceIn(ref.linked, lib);
			} else if (obs_sceneitem_t *item = ItemIn(ref.linked, lib)) {
				/* La bibliothèque vit dans ses scènes : la retirer de la
				 * dernière la supprime. */
				if (placed <= 1) {
					DeleteLibrary();
					FillCurrent();
					return;
				}
				obs_sceneitem_remove(item);
			}
		}
	}
};

} // namespace

int FadeMs(obs_source_t *group)
{
	if (!group)
		return DEFAULT_FADE_MS;
	OBSDataAutoRelease priv = obs_source_get_private_settings(group);
	return obs_data_has_user_value(priv, FADE_KEY) ? int(obs_data_get_int(priv, FADE_KEY)) : DEFAULT_FADE_MS;
}

void SetFadeMs(obs_source_t *group, int ms)
{
	if (!group)
		return;
	OBSDataAutoRelease priv = obs_source_get_private_settings(group);
	obs_data_set_int(priv, FADE_KEY, std::max(0, ms));
}

/* Changement de fichier aussi à l'antenne : dans la copie à l'antenne de
 * chaque destination, le groupe de la bibliothèque est une copie privée (le
 * Preview change seul jusqu'à la transition). On y affiche le même fichier :
 * le nouveau passe au-dessus et apparaît en fondu, puis les autres sont
 * cachés (sans passage par le noir). */
/* Vrai si toutes les sources du groupe « copy » sont des fichiers de la
 * bibliothèque (une copie de groupe garde les mêmes sources). */
bool SameFiles(obs_source_t *copy, obs_source_t *group)
{
	std::vector<obs_source_t *> a, b;
	for (obs_sceneitem_t *c : Children(copy))
		a.push_back(obs_sceneitem_get_source(c));
	for (obs_sceneitem_t *c : Children(group))
		b.push_back(obs_sceneitem_get_source(c));
	/* Copie faite avant l'ajout d'un fichier : elle en a moins. */
	if (a.empty())
		return false;
	for (obs_source_t *src : a) {
		if (std::find(b.begin(), b.end(), src) == b.end())
			return false;
	}
	return true;
}

void ShowOnAir(obs_source_t *group, const std::string &name, int fadeMs)
{
	if (!IsLibrary(group))
		return;
	const int ms = fadeMs >= 0 ? fadeMs : FadeMs(group);
	const std::string groupName = NameOf(group);
	int switched = 0;
	for (Destination *d : Manager::Get().Destinations()) {
		OBSSource live = d->LiveScene();
		obs_scene_t *scene = live ? obs_scene_from_source(live) : nullptr;
		if (!scene)
			continue;
		std::vector<obs_sceneitem_t *> copies;
		obs_scene_enum_items(
			scene,
			[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
				static_cast<std::vector<obs_sceneitem_t *> *>(param)->push_back(item);
				return true;
			},
			&copies);
		for (obs_sceneitem_t *item : copies) {
			obs_source_t *copy = obs_sceneitem_get_source(item);
			/* La copie à l'antenne est reconnue par son contenu (les mêmes
			 * fichiers que la bibliothèque) : OBS peut l'avoir renommée
			 * (« … 2 »). Le groupe d'origine lui-même est déjà à jour. */
			if (!obs_sceneitem_is_group(item) || copy == group || !SameFiles(copy, group))
				continue;
			obs_sceneitem_t *shown = nullptr;
			std::vector<int64_t> hide;
			for (obs_sceneitem_t *c : Children(copy)) {
				if (NameOf(obs_sceneitem_get_source(c)) == name)
					shown = c;
				else if (obs_sceneitem_visible(c))
					hide.push_back(obs_sceneitem_get_id(c));
			}
			if (!shown)
				continue;
			if (obs_sceneitem_visible(shown) && hide.empty())
				continue;
			if (!obs_sceneitem_visible(shown)) {
				obs_sceneitem_set_order(shown, OBS_ORDER_MOVE_TOP);
				if (ms > 0) {
					OBSSourceAutoRelease fade = obs_source_create_private(
						"fade_transition", "MDS library fade", nullptr);
					obs_sceneitem_set_transition(shown, true, fade);
					obs_sceneitem_set_transition_duration(shown, true, uint32_t(ms));
					/* Fondu fini : la transition est arrêtée et retirée, pour
					 * que le fichier soit de nouveau rendu tel quel (sinon il
					 * pouvait rester délavé). */
					OBSWeakSource weakCopy = OBSGetWeakRef(copy);
					const int64_t shownId = obs_sceneitem_get_id(shown);
					OBSSource fadeRef(fade.Get());
					QTimer::singleShot(ms + 150, qApp, [weakCopy, shownId, fadeRef]() {
						if (obs_transition_get_time(fadeRef) < 1.0f)
							obs_transition_force_stop(fadeRef);
						OBSSource c = OBSGetStrongRef(weakCopy);
						obs_scene_t *gs = c ? obs_group_from_source(c) : nullptr;
						obs_sceneitem_t *it = gs ? obs_scene_find_sceneitem_by_id(gs, shownId)
									 : nullptr;
						if (it && obs_sceneitem_get_transition(it, true) == fadeRef.Get())
							obs_sceneitem_set_transition(it, true, nullptr);
					});
				} else {
					obs_sceneitem_set_transition(shown, true, nullptr);
				}
				obs_sceneitem_set_visible(shown, true);
			}
			/* Les anciens disparaissent sous le nouveau, une fois le fondu
			 * fini. */
			OBSWeakSource weak = OBSGetWeakRef(copy);
			OBSWeakSource weakOriginal = OBSGetWeakRef(group);
			auto hideOld = [weak, weakOriginal, hide]() {
				OBSSource c = OBSGetStrongRef(weak);
				OBSSource original = OBSGetStrongRef(weakOriginal);
				obs_scene_t *gs = c ? obs_group_from_source(c) : nullptr;
				if (!gs)
					return;
				for (int64_t id : hide) {
					obs_sceneitem_t *old = obs_scene_find_sceneitem_by_id(gs, id);
					if (!old)
						continue;
					/* Choisi de nouveau entre-temps (changement rapide) :
					 * on le laisse. */
					const std::string oldName = NameOf(obs_sceneitem_get_source(old));
					bool chosenAgain = false;
					if (original) {
						for (obs_sceneitem_t *o : Children(original))
							chosenAgain = chosenAgain ||
								      (obs_sceneitem_visible(o) &&
								       NameOf(obs_sceneitem_get_source(o)) == oldName);
					}
					if (chosenAgain)
						continue;
					obs_sceneitem_set_transition(old, false, nullptr);
					obs_sceneitem_set_visible(old, false);
				}
			};
			if (ms > 0)
				QTimer::singleShot(ms + 50, qApp, hideOld);
			else
				hideOld();
			switched++;
		}
	}
	obs_log(LOG_INFO, "bibliothèque « %s » : « %s » à l'antenne (%d copie(s), fondu %d ms)", groupName.c_str(),
		name.c_str(), switched, ms);
}

bool IsLibrary(obs_source_t *group)
{
	if (!group || !obs_source_is_group(group))
		return false;
	OBSDataAutoRelease priv = obs_source_get_private_settings(group);
	return obs_data_has_user_value(priv, DEST_KEY);
}

std::vector<obs_sceneitem_t *> OrderedItems(obs_sceneitem_t *groupItem)
{
	obs_source_t *group = obs_sceneitem_get_source(groupItem);
	if (IsLibrary(group))
		return Ordered(group);
	return Children(group);
}

void Start()
{
	if (watchTimer)
		return;
	watchTimer = new QTimer(qApp);
	watchTimer->setInterval(1500);
	QObject::connect(watchTimer, &QTimer::timeout, qApp, []() { RefreshWatches(); });
	watchTimer->start();
}

void OnReset()
{
	watched.clear();
	visibilityWatched.clear();
	pendingFade.clear();
}

void SetPendingFade(obs_source_t *group, int fadeMs)
{
	if (group && fadeMs >= 0)
		pendingFade[group] = fadeMs;
}

void Stop()
{
	delete watchTimer;
	watchTimer = nullptr;
	watched.clear();
	visibilityWatched.clear();
	pendingFade.clear();
}

std::vector<OBSSource> Libraries(Destination *destination)
{
	return destination ? LibrariesOf(destination) : std::vector<OBSSource>();
}

bool InScene(obs_source_t *scene, obs_source_t *group)
{
	return scene && group && ItemIn(scene, group) != nullptr;
}

obs_sceneitem_t *AddToScene(obs_source_t *scene, obs_source_t *group)
{
	if (!scene || !group || ItemIn(scene, group))
		return nullptr;
	PlaceIn(scene, group);
	RefreshWatches();
	return ItemIn(scene, group);
}

void ShowDialog(QWidget *parent, Destination *destination)
{
	if (!destination)
		return;
	LibraryDialog dialog(parent, destination);
	dialog.exec();
}

} // namespace Library
