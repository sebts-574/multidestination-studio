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

#include "graphics.hpp"
#include "cue-media.hpp"
#include "destination.hpp"
#include "manager.hpp"

#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <QCoreApplication>
#include <QFileInfo>
#include <QTimer>
#include <QUuid>

#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <tuple>

namespace Graphics {

namespace {

struct Placement {
	/* Position enregistrée (sinon : placement par défaut). */
	bool set = false;
	obs_transform_info info = {};
	obs_sceneitem_crop crop = {};
};

struct Item {
	std::string id;
	std::string folder;
	bool ownTargets = false;
	Targets targets;
	OBSSource source;
	bool media = false;
	bool loop = false;
	bool preview = false;
	bool program = false;
	/* Visible à l'antenne / seulement en Aperçu : un média est lu depuis
	 * le début quand il part à l'antenne, et reste sur sa première image
	 * (en pause) quand il n'est qu'en Aperçu. */
	bool onAir = false;
	bool inPreview = false;
	/* Sortie à la fin du média (0 : coupure). */
	int endFadeMs = 0;
	/* Fin déjà traitée pour cette lecture. */
	bool endHandled = false;
	int generation = 0;
	std::map<std::string, Placement> placements;
};

struct Layer {
	Destination *dest = nullptr;
	OBSSource program;
	OBSSource preview;
	OBSSource edit;
	std::map<std::string, int64_t> programItems;
	std::map<std::string, int64_t> previewItems;
	int64_t editItem = -1;
	/* Scène à l'antenne sur cette destination (uuid). */
	std::string programScene;
};

Notifier *notifier = nullptr;
/* Ordre de la liste : le premier est dessus. */
std::vector<std::unique_ptr<Item>> items;
std::vector<Folder> folders;
std::vector<Layer> layers;
std::vector<std::tuple<Destination *, uint32_t, uint32_t>> signature;
std::string editing;
QTimer *editTimer = nullptr;
std::vector<QMetaObject::Connection> connections;

std::string NewId()
{
	return QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
}

Item *FindItem(const std::string &id)
{
	for (auto &i : items)
		if (i->id == id)
			return i.get();
	return nullptr;
}

Folder *FindFolder(const std::string &id)
{
	for (auto &f : folders)
		if (f.id == id)
			return &f;
	return nullptr;
}

obs_sceneitem_t *ItemIn(obs_source_t *scene, int64_t id)
{
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	return s && id >= 0 ? obs_scene_find_sceneitem_by_id(s, id) : nullptr;
}

obs_sceneitem_t *Find(obs_source_t *scene, const std::map<std::string, int64_t> &ids, const std::string &id)
{
	auto it = ids.find(id);
	return it == ids.end() ? nullptr : ItemIn(scene, it->second);
}

Targets TargetsOf(const Item &i)
{
	if (i.ownTargets)
		return i.targets;
	if (const Folder *f = FindFolder(i.folder))
		return f->targets;
	return Targets();
}

bool DestOk(const Targets &t, Destination *d)
{
	return t.allDests || std::find(t.dests.begin(), t.dests.end(), d->Key()) != t.dests.end();
}

bool SceneOk(const Targets &t, const std::string &scene)
{
	if (t.allScenes)
		return true;
	return !scene.empty() && std::find(t.scenes.begin(), t.scenes.end(), scene) != t.scenes.end();
}

std::string Uuid(obs_source_t *source)
{
	return source ? std::string(obs_source_get_uuid(source)) : std::string();
}

std::string PreviewUuid()
{
	OBSSource s = Manager::Get().PreviewScene();
	return Uuid(s);
}

std::string ProgramUuid()
{
	OBSSource s = Manager::Get().ProgramScene();
	return Uuid(s);
}

/* Texte : taille d'origine, centré. Le reste (image, vidéo, Syphon,
 * navigateur…) : tout l'écran, ratio gardé. */
void ApplyDefault(obs_sceneitem_t *item, const Item &i, Destination *d)
{
	obs_transform_info info = {};
	info.rot = 0.0f;
	vec2_set(&info.scale, 1.0f, 1.0f);
	info.crop_to_bounds = false;
	const char *type = obs_source_get_unversioned_id(i.source);
	const bool text = type && strstr(type, "text") != nullptr;
	if (text) {
		vec2_set(&info.pos, float(d->Width()) / 2.0f, float(d->Height()) / 2.0f);
		info.alignment = OBS_ALIGN_CENTER;
		info.bounds_type = OBS_BOUNDS_NONE;
		info.bounds_alignment = OBS_ALIGN_CENTER;
		vec2_set(&info.bounds, 0.0f, 0.0f);
	} else {
		vec2_set(&info.pos, 0.0f, 0.0f);
		info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
		info.bounds_type = OBS_BOUNDS_SCALE_INNER;
		info.bounds_alignment = OBS_ALIGN_CENTER;
		vec2_set(&info.bounds, float(d->Width()), float(d->Height()));
	}
	obs_sceneitem_set_info2(item, &info);
	obs_sceneitem_crop crop = {};
	obs_sceneitem_set_crop(item, &crop);
}

void ApplyPlacement(obs_sceneitem_t *item, Item &i, Destination *d)
{
	if (!item)
		return;
	const Placement &p = i.placements[d->Key()];
	if (!p.set) {
		ApplyDefault(item, i, d);
		return;
	}
	obs_sceneitem_set_info2(item, &p.info);
	obs_sceneitem_set_crop(item, &p.crop);
}

void CopyTransform(obs_sceneitem_t *from, obs_sceneitem_t *to)
{
	if (!from || !to)
		return;
	obs_transform_info info = {};
	obs_sceneitem_get_info2(from, &info);
	obs_sceneitem_crop crop = {};
	obs_sceneitem_get_crop(from, &crop);
	obs_sceneitem_set_info2(to, &info);
	obs_sceneitem_set_crop(to, &crop);
}

/* Apparition / disparition en fondu (la transition est retirée ensuite). */
void SetItemVisible(obs_sceneitem_t *item, bool show, int ms)
{
	if (!item || obs_sceneitem_visible(item) == show)
		return;
	if (ms <= 0) {
		obs_sceneitem_set_transition(item, show, nullptr);
		obs_sceneitem_set_visible(item, show);
		return;
	}
	OBSSourceAutoRelease fade = obs_source_create_private("fade_transition", "MDS graphics fade", nullptr);
	obs_sceneitem_set_transition(item, show, fade);
	obs_sceneitem_set_transition_duration(item, show, uint32_t(ms));
	obs_scene_t *scene = obs_sceneitem_get_scene(item);
	OBSWeakSource weakScene = OBSGetWeakRef(obs_scene_get_source(scene));
	const int64_t itemId = obs_sceneitem_get_id(item);
	OBSSource fadeRef(fade.Get());
	QTimer::singleShot(ms + 150, qApp, [weakScene, itemId, fadeRef, show]() {
		if (obs_transition_get_time(fadeRef) < 1.0f)
			obs_transition_force_stop(fadeRef);
		OBSSource s = OBSGetStrongRef(weakScene);
		obs_sceneitem_t *it = ItemIn(s, itemId);
		if (it && obs_sceneitem_get_transition(it, show) == fadeRef.Get())
			obs_sceneitem_set_transition(it, show, nullptr);
	});
	obs_sceneitem_set_visible(item, show);
}

void RemoveAll(obs_source_t *scene)
{
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	if (!s)
		return;
	std::vector<OBSSceneItem> list;
	obs_scene_enum_items(
		s,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			static_cast<std::vector<OBSSceneItem> *>(param)->emplace_back(item);
			return true;
		},
		&list);
	for (auto &item : list)
		obs_sceneitem_remove(item);
}

/* Graphisme animé : relancé quand il apparaît, arrêté (après son fondu)
 * quand il n'est plus visible nulle part. */
void UpdateMedia(Item &i, bool onAir, bool inPreview, int fadeMs)
{
	if (onAir == i.onAir && inPreview == i.inPreview)
		return;
	const bool wasOnAir = i.onAir;
	const bool wasShown = i.onAir || i.inPreview;
	i.onAir = onAir;
	i.inPreview = inPreview;
	if (!i.media || !i.source)
		return;
	/* Part à l'antenne : lecture depuis le début. */
	if (onAir) {
		if (!wasOnAir) {
			i.generation++;
			i.endHandled = false;
			obs_source_media_restart(i.source);
		}
		return;
	}
	const int gen = ++i.generation;
	const std::string id = i.id;
	/* Seulement en Aperçu : première image, en pause (on peut le lancer
	 * depuis le contrôle des médias). Juste retiré de l'antenne : après
	 * le fondu. */
	if (inPreview) {
		if (wasOnAir || !wasShown) {
			QTimer::singleShot(wasOnAir ? std::max(0, fadeMs) + 250 : 0, qApp, [id, gen]() {
				Item *it = FindItem(id);
				if (!it || it->generation != gen || !it->source || it->onAir)
					return;
				obs_source_media_restart(it->source);
				obs_source_media_play_pause(it->source, true);
				QTimer::singleShot(150, qApp, [id, gen]() {
					Item *again = FindItem(id);
					if (again && again->generation == gen && again->source && !again->onAir) {
						obs_source_media_play_pause(again->source, true);
						obs_source_media_set_time(again->source, 0);
					}
				});
			});
		}
		return;
	}
	QTimer::singleShot(std::max(0, fadeMs) + 250, qApp, [id, gen]() {
		Item *it = FindItem(id);
		if (it && it->generation == gen && !it->onAir && !it->inPreview && it->source)
			obs_source_media_stop(it->source);
	});
}

/* Visibilité dans une destination. programMs < 0 : le Programme n'est pas
 * touché ; sinon durée du fondu. */
void UpdateLayer(Layer &l, int programMs, const std::string &previewScene)
{
	for (auto &i : items) {
		const Targets t = TargetsOf(*i);
		if (!DestOk(t, l.dest))
			continue;
		if (programMs >= 0)
			SetItemVisible(Find(l.program, l.programItems, i->id), i->program && SceneOk(t, l.programScene),
				       programMs);
		SetItemVisible(Find(l.preview, l.previewItems, i->id), i->preview && SceneOk(t, previewScene), 0);
	}
}

/* Recalcule « visible quelque part » de chaque graphisme. */
void UpdateShown(int fadeMs)
{
	for (auto &i : items) {
		bool onAir = false;
		bool inPreview = false;
		for (auto &l : layers) {
			obs_sceneitem_t *p = Find(l.program, l.programItems, i->id);
			obs_sceneitem_t *v = Find(l.preview, l.previewItems, i->id);
			onAir = onAir || (p && obs_sceneitem_visible(p));
			inPreview = inPreview || (v && obs_sceneitem_visible(v));
		}
		UpdateMedia(*i, onAir, inPreview, fadeMs);
	}
}

void UpdateAll(int programMs)
{
	const std::string preview = PreviewUuid();
	for (auto &l : layers)
		UpdateLayer(l, programMs, preview);
	UpdateShown(std::max(0, programMs));
}

/* Éléments d'une destination, dans l'ordre de la liste. */
void FillLayer(Layer &l)
{
	RemoveAll(l.program);
	RemoveAll(l.preview);
	l.programItems.clear();
	l.previewItems.clear();
	const std::string preview = PreviewUuid();
	/* Le dernier de la liste d'abord : obs_scene_add met dessus. */
	for (auto it = items.rbegin(); it != items.rend(); ++it) {
		Item &i = **it;
		if (!i.source || !DestOk(TargetsOf(i), l.dest))
			continue;
		const Targets t = TargetsOf(i);
		if (obs_sceneitem_t *p = obs_scene_add(obs_scene_from_source(l.program), i.source)) {
			ApplyPlacement(p, i, l.dest);
			obs_sceneitem_set_visible(p, i.program && SceneOk(t, l.programScene));
			l.programItems[i.id] = obs_sceneitem_get_id(p);
		}
		if (obs_sceneitem_t *v = obs_scene_add(obs_scene_from_source(l.preview), i.source)) {
			ApplyPlacement(v, i, l.dest);
			obs_sceneitem_set_visible(v, i.preview && SceneOk(t, preview));
			l.previewItems[i.id] = obs_sceneitem_get_id(v);
		}
	}
}

void ClearEdit(Layer &l)
{
	RemoveAll(l.edit);
	l.editItem = -1;
}

void FillEdit(Layer &l)
{
	ClearEdit(l);
	Item *i = FindItem(editing);
	if (!i || !i->source || !l.edit || !DestOk(TargetsOf(*i), l.dest))
		return;
	obs_sceneitem_t *item = obs_scene_add(obs_scene_from_source(l.edit), i->source);
	if (!item)
		return;
	ApplyPlacement(item, *i, l.dest);
	obs_sceneitem_set_visible(item, true);
	l.editItem = obs_sceneitem_get_id(item);
}

bool SameInfo(const obs_transform_info &a, const obs_transform_info &b)
{
	return a.pos.x == b.pos.x && a.pos.y == b.pos.y && a.rot == b.rot && a.scale.x == b.scale.x &&
	       a.scale.y == b.scale.y && a.alignment == b.alignment && a.bounds_type == b.bounds_type &&
	       a.bounds_alignment == b.bounds_alignment && a.bounds.x == b.bounds.x && a.bounds.y == b.bounds.y &&
	       a.crop_to_bounds == b.crop_to_bounds;
}

/* Placement fait dans les Aperçus : enregistré, et appliqué à l'Aperçu tout
 * de suite ; le Programme le prend à la prochaine transition (ou au rouge),
 * sauf s'il n'y est pas visible. */
void CommitEdit()
{
	Item *i = FindItem(editing);
	if (!i)
		return;
	for (auto &l : layers) {
		obs_sceneitem_t *item = ItemIn(l.edit, l.editItem);
		if (!item)
			continue;
		Placement &p = i->placements[l.dest->Key()];
		obs_transform_info info = {};
		obs_sceneitem_get_info2(item, &info);
		obs_sceneitem_crop crop = {};
		obs_sceneitem_get_crop(item, &crop);
		if (p.set && SameInfo(info, p.info) && crop.left == p.crop.left && crop.top == p.crop.top &&
		    crop.right == p.crop.right && crop.bottom == p.crop.bottom)
			continue;
		p.info = info;
		p.crop = crop;
		p.set = true;
		CopyTransform(item, Find(l.preview, l.previewItems, i->id));
		obs_sceneitem_t *prog = Find(l.program, l.programItems, i->id);
		if (prog && !obs_sceneitem_visible(prog))
			CopyTransform(item, prog);
	}
}

void ClearLayers()
{
	for (auto &l : layers) {
		ClearEdit(l);
		if (l.dest)
			l.dest->SetOverlay(nullptr, Destination::GRAPHICS_CHANNEL);
		for (OBSSource *s : {&l.program, &l.preview, &l.edit}) {
			if (*s)
				obs_source_remove(*s);
		}
	}
	layers.clear();
	signature.clear();
}

std::vector<std::tuple<Destination *, uint32_t, uint32_t>> CurrentSignature()
{
	std::vector<std::tuple<Destination *, uint32_t, uint32_t>> sig;
	if (!Manager::Get().Ready())
		return sig;
	for (Destination *d : Manager::Get().Destinations()) {
		if (!d->Attached() || (d->IsMain() && d->Disabled()))
			continue;
		sig.emplace_back(d, d->Width(), d->Height());
	}
	return sig;
}

void BuildLayers()
{
	ClearLayers();
	signature = CurrentSignature();
	const std::string program = ProgramUuid();
	static int built = 0;
	for (auto &[d, w, h] : signature) {
		d->RemoveOverlayScenes(Destination::GRAPHICS_KEY);
		built++;
		Layer l;
		l.dest = d;
		const std::string n = std::to_string(built);
		l.program = d->CreateOverlayScene("MDS graphics " + n, Destination::GRAPHICS_KEY);
		l.preview = d->CreateOverlayScene("MDS graphics preview " + n, Destination::GRAPHICS_KEY);
		l.edit = d->CreateOverlayScene("MDS graphics edit " + n, Destination::GRAPHICS_KEY);
		if (!l.program || !l.preview || !l.edit)
			continue;
		l.programScene = program;
		d->SetOverlay(l.program, Destination::GRAPHICS_CHANNEL);
		FillLayer(l);
		if (!editing.empty())
			FillEdit(l);
		layers.push_back(std::move(l));
	}
	UpdateShown(0);
	if (notifier) {
		emit notifier->layersChanged();
		if (!editing.empty())
			emit notifier->editingChanged();
	}
}

void Refill()
{
	for (auto &l : layers) {
		FillLayer(l);
		if (!editing.empty())
			FillEdit(l);
	}
	UpdateShown(0);
}

void SyncLayers()
{
	if (CurrentSignature() != signature)
		BuildLayers();
}

/* Une scène part à l'antenne : ce qui est en Aperçu passe au Programme, en
 * fondu avec la transition, sur les destinations qui changent de scène. */
void OnTaking(obs_source_t *scene, int ms)
{
	if (!scene)
		return;
	const std::string uuid = Uuid(scene);
	/* Transition de scène : les graphismes ne changent pas (c'est le
	 * rôle de « Transition graphismes ») ; seuls ceux liés à des scènes
	 * suivent la scène qui part à l'antenne. */
	const std::string preview = PreviewUuid();
	for (auto &l : layers) {
		if (l.dest->Locked() || !l.dest->LinkedScene(scene))
			continue;
		l.programScene = uuid;
		UpdateLayer(l, ms, preview);
	}
	UpdateShown(ms);
	if (notifier)
		emit notifier->stateChanged();
}

/* Scène à l'antenne changée sans prise (barre T, OBS) : sans fondu. */
void OnProgramChanged()
{
	const std::string uuid = ProgramUuid();
	if (uuid.empty())
		return;
	bool any = false;
	for (auto &l : layers) {
		if (l.programScene == uuid || l.dest->Locked())
			continue;
		l.programScene = uuid;
		any = true;
	}
	if (any)
		UpdateAll(0);
}

void Prepare(Item &i)
{
	if (!i.source)
		return;
	/* Toujours « affiché » : un graphisme animé peut ainsi être relancé
	 * même s'il n'est qu'en Aperçu. */
	obs_source_inc_showing(i.source);
	i.media = (obs_source_get_output_flags(i.source) & OBS_SOURCE_CONTROLLABLE_MEDIA) != 0;
	if (i.media && strcmp(obs_source_get_unversioned_id(i.source), "ffmpeg_source") == 0) {
		OBSDataAutoRelease s = obs_source_get_settings(i.source);
		i.loop = obs_data_get_bool(s, "looping");
		OBSDataAutoRelease update = obs_data_create();
		obs_data_set_bool(update, "restart_on_activate", false);
		obs_data_set_bool(update, "close_when_inactive", false);
		obs_source_update(i.source, update);
		obs_source_media_stop(i.source);
	}
}

void Unprepare(Item &i)
{
	if (i.source)
		obs_source_dec_showing(i.source);
}

std::string Add(obs_source_t *source, const std::string &folder, const Targets *own)
{
	auto i = std::make_unique<Item>();
	i->id = NewId();
	i->folder = FindFolder(folder) ? folder : std::string();
	if (own) {
		i->ownTargets = true;
		i->targets = *own;
	}
	i->source = source;
	Prepare(*i);
	const std::string id = i->id;
	obs_log(LOG_INFO, "graphisme ajouté : « %s »", obs_source_get_name(source));
	/* En haut de la liste (dessus). */
	items.insert(items.begin(), std::move(i));
	Refill();
	if (notifier)
		emit notifier->changed();
	return id;
}

void SaveTargets(obs_data_t *d, const Targets &t)
{
	obs_data_set_bool(d, "all_scenes", t.allScenes);
	obs_data_set_bool(d, "all_destinations", t.allDests);
	OBSDataArrayAutoRelease scenes = obs_data_array_create();
	for (auto &s : t.scenes) {
		OBSDataAutoRelease e = obs_data_create();
		obs_data_set_string(e, "uuid", s.c_str());
		obs_data_array_push_back(scenes, e);
	}
	obs_data_set_array(d, "scenes", scenes);
	OBSDataArrayAutoRelease dests = obs_data_array_create();
	for (auto &k : t.dests) {
		OBSDataAutoRelease e = obs_data_create();
		obs_data_set_string(e, "key", k.c_str());
		obs_data_array_push_back(dests, e);
	}
	obs_data_set_array(d, "destinations", dests);
}

Targets LoadTargets(obs_data_t *d)
{
	Targets t;
	obs_data_set_default_bool(d, "all_scenes", true);
	obs_data_set_default_bool(d, "all_destinations", true);
	t.allScenes = obs_data_get_bool(d, "all_scenes");
	t.allDests = obs_data_get_bool(d, "all_destinations");
	OBSDataArrayAutoRelease scenes = obs_data_get_array(d, "scenes");
	for (size_t k = 0; k < obs_data_array_count(scenes); k++) {
		OBSDataAutoRelease e = obs_data_array_item(scenes, k);
		t.scenes.push_back(obs_data_get_string(e, "uuid"));
	}
	OBSDataArrayAutoRelease dests = obs_data_get_array(d, "destinations");
	for (size_t k = 0; k < obs_data_array_count(dests); k++) {
		OBSDataAutoRelease e = obs_data_array_item(dests, k);
		t.dests.push_back(obs_data_get_string(e, "key"));
	}
	return t;
}

} // namespace

Notifier *Signals()
{
	if (!notifier)
		notifier = new Notifier();
	return notifier;
}

/* Fin d'un média à l'antenne (sans boucle) : il quitte le Programme, en
 * coupure à la fin, ou en fondu qui se termine avec lui. L'Aperçu ne
 * change pas. */
static QTimer *endTimer = nullptr;

static void EndWatch()
{
	bool any = false;
	int longest = 0;
	for (auto &i : items) {
		if (!i->media || !i->source || i->loop || !i->program || !i->onAir || i->endHandled)
			continue;
		const obs_media_state state = obs_source_media_get_state(i->source);
		const int64_t duration = obs_source_media_get_duration(i->source);
		const int64_t time = obs_source_media_get_time(i->source);
		const bool ended = state == OBS_MEDIA_STATE_ENDED;
		const bool fadeNow = i->endFadeMs > 0 && state == OBS_MEDIA_STATE_PLAYING && duration > 0 &&
				     duration - time <= i->endFadeMs;
		if (!ended && !fadeNow)
			continue;
		i->endHandled = true;
		i->program = false;
		any = true;
		const int ms = ended ? 0 : int(std::max<int64_t>(0, duration - time));
		longest = std::max(longest, ms);
		for (auto &l : layers)
			SetItemVisible(Find(l.program, l.programItems, i->id), false, ms);
		obs_log(LOG_INFO, "graphisme « %s » : fin du média, retiré du Programme (%s)",
			obs_source_get_name(i->source), ms > 0 ? "fondu" : "coupure");
	}
	if (any) {
		/* Remis au début seulement une fois sorti du Programme. */
		UpdateShown(longest);
		if (notifier)
			emit notifier->stateChanged();
	}
}

void Start()
{
	Signals();
	if (!endTimer) {
		endTimer = new QTimer();
		endTimer->setInterval(50);
		QObject::connect(endTimer, &QTimer::timeout, []() { EndWatch(); });
		endTimer->start();
	}
	if (!editTimer) {
		editTimer = new QTimer();
		editTimer->setInterval(150);
		QObject::connect(editTimer, &QTimer::timeout, []() { CommitEdit(); });
	}
	Manager &mgr = Manager::Get();
	connections.push_back(QObject::connect(&mgr, &Manager::destinationsChanged, notifier, []() { SyncLayers(); }));
	connections.push_back(QObject::connect(&mgr, &Manager::loaded, notifier, []() { BuildLayers(); }));
	connections.push_back(QObject::connect(&mgr, &Manager::aboutToRemove, notifier, [](Destination *d) {
		for (auto it = layers.begin(); it != layers.end(); ++it) {
			if (it->dest != d)
				continue;
			ClearEdit(*it);
			d->SetOverlay(nullptr, Destination::GRAPHICS_CHANNEL);
			for (OBSSource *s : {&it->program, &it->preview, &it->edit}) {
				if (*s)
					obs_source_remove(*s);
			}
			layers.erase(it);
			break;
		}
		signature.erase(std::remove_if(signature.begin(), signature.end(),
					       [d](const auto &t) { return std::get<0>(t) == d; }),
				signature.end());
		if (notifier)
			emit notifier->layersChanged();
	}));
	connections.push_back(QObject::connect(&mgr, &Manager::aboutToReset, notifier, []() {
		EndEdit();
		ClearLayers();
	}));
	connections.push_back(QObject::connect(&mgr, &Manager::programTaking, notifier,
					       [](OBSSource scene, int ms) { OnTaking(scene, ms); }));
	connections.push_back(QObject::connect(&mgr, &Manager::programChanged, notifier, []() { OnProgramChanged(); }));
	connections.push_back(QObject::connect(&mgr, &Manager::previewChanged, notifier, []() {
		const std::string preview = PreviewUuid();
		for (auto &l : layers)
			UpdateLayer(l, -1, preview);
		UpdateShown(0);
	}));
}

void Stop()
{
	for (auto &c : connections)
		QObject::disconnect(c);
	connections.clear();
	EndEdit();
	ClearLayers();
	delete editTimer;
	editTimer = nullptr;
	delete endTimer;
	endTimer = nullptr;
}

void Reset()
{
	EndEdit();
	ClearLayers();
	for (auto &i : items)
		Unprepare(*i);
	items.clear();
	folders.clear();
	if (notifier) {
		emit notifier->changed();
		emit notifier->stateChanged();
	}
}

void Save(obs_data_t *data)
{
	CommitEdit();
	OBSDataAutoRelease root = obs_data_create();
	OBSDataArrayAutoRelease fl = obs_data_array_create();
	for (auto &f : folders) {
		OBSDataAutoRelease d = obs_data_create();
		obs_data_set_string(d, "id", f.id.c_str());
		obs_data_set_string(d, "name", f.name.c_str());
		obs_data_set_bool(d, "expanded", f.expanded);
		SaveTargets(d, f.targets);
		obs_data_array_push_back(fl, d);
	}
	obs_data_set_array(root, "folders", fl);
	OBSDataArrayAutoRelease il = obs_data_array_create();
	for (auto &i : items) {
		if (!i->source)
			continue;
		OBSDataAutoRelease d = obs_data_create();
		obs_data_set_string(d, "id", i->id.c_str());
		obs_data_set_string(d, "folder", i->folder.c_str());
		obs_data_set_bool(d, "own_targets", i->ownTargets);
		obs_data_set_int(d, "end_fade_ms", i->endFadeMs);
		SaveTargets(d, i->targets);
		OBSDataAutoRelease src = obs_save_source(i->source);
		obs_data_set_obj(d, "source", src);
		OBSDataArrayAutoRelease places = obs_data_array_create();
		for (auto &[key, p] : i->placements) {
			if (!p.set)
				continue;
			OBSDataAutoRelease pd = obs_data_create();
			obs_data_set_string(pd, "destination", key.c_str());
			obs_data_set_double(pd, "x", p.info.pos.x);
			obs_data_set_double(pd, "y", p.info.pos.y);
			obs_data_set_double(pd, "rot", p.info.rot);
			obs_data_set_double(pd, "sx", p.info.scale.x);
			obs_data_set_double(pd, "sy", p.info.scale.y);
			obs_data_set_int(pd, "align", p.info.alignment);
			obs_data_set_int(pd, "bounds_type", p.info.bounds_type);
			obs_data_set_int(pd, "bounds_align", p.info.bounds_alignment);
			obs_data_set_double(pd, "bx", p.info.bounds.x);
			obs_data_set_double(pd, "by", p.info.bounds.y);
			obs_data_set_bool(pd, "crop_to_bounds", p.info.crop_to_bounds);
			obs_data_set_int(pd, "cl", p.crop.left);
			obs_data_set_int(pd, "ct", p.crop.top);
			obs_data_set_int(pd, "cr", p.crop.right);
			obs_data_set_int(pd, "cb", p.crop.bottom);
			obs_data_array_push_back(places, pd);
		}
		obs_data_set_array(d, "placements", places);
		obs_data_array_push_back(il, d);
	}
	obs_data_set_array(root, "items", il);
	obs_data_set_obj(data, "graphics", root);
}

void Load(obs_data_t *data)
{
	Reset();
	OBSDataAutoRelease root = obs_data_get_obj(data, "graphics");
	if (!root)
		return;
	OBSDataArrayAutoRelease fl = obs_data_get_array(root, "folders");
	for (size_t k = 0; k < obs_data_array_count(fl); k++) {
		OBSDataAutoRelease d = obs_data_array_item(fl, k);
		Folder f;
		f.id = obs_data_get_string(d, "id");
		f.name = obs_data_get_string(d, "name");
		obs_data_set_default_bool(d, "expanded", true);
		f.expanded = obs_data_get_bool(d, "expanded");
		f.targets = LoadTargets(d);
		if (!f.id.empty())
			folders.push_back(f);
	}
	OBSDataArrayAutoRelease il = obs_data_get_array(root, "items");
	for (size_t k = 0; k < obs_data_array_count(il); k++) {
		OBSDataAutoRelease d = obs_data_array_item(il, k);
		OBSDataAutoRelease src = obs_data_get_obj(d, "source");
		if (!src)
			continue;
		/* Vidéo : créée sans démarrer. */
		if (OBSDataAutoRelease st = obs_data_get_obj(src, "settings"))
			obs_data_set_bool(st, "restart_on_activate", true);
		OBSSourceAutoRelease source = obs_load_private_source(src);
		if (!source)
			continue;
		obs_source_load2(source);
		auto i = std::make_unique<Item>();
		i->id = obs_data_get_string(d, "id");
		if (i->id.empty())
			i->id = NewId();
		i->folder = obs_data_get_string(d, "folder");
		i->ownTargets = obs_data_get_bool(d, "own_targets");
		i->endFadeMs = std::max(0, int(obs_data_get_int(d, "end_fade_ms")));
		i->targets = LoadTargets(d);
		i->source = source.Get();
		OBSDataArrayAutoRelease places = obs_data_get_array(d, "placements");
		for (size_t n = 0; n < obs_data_array_count(places); n++) {
			OBSDataAutoRelease pd = obs_data_array_item(places, n);
			Placement p;
			p.set = true;
			vec2_set(&p.info.pos, float(obs_data_get_double(pd, "x")), float(obs_data_get_double(pd, "y")));
			p.info.rot = float(obs_data_get_double(pd, "rot"));
			vec2_set(&p.info.scale, float(obs_data_get_double(pd, "sx")),
				 float(obs_data_get_double(pd, "sy")));
			p.info.alignment = uint32_t(obs_data_get_int(pd, "align"));
			p.info.bounds_type = obs_bounds_type(obs_data_get_int(pd, "bounds_type"));
			p.info.bounds_alignment = uint32_t(obs_data_get_int(pd, "bounds_align"));
			vec2_set(&p.info.bounds, float(obs_data_get_double(pd, "bx")),
				 float(obs_data_get_double(pd, "by")));
			p.info.crop_to_bounds = obs_data_get_bool(pd, "crop_to_bounds");
			p.crop.left = int(obs_data_get_int(pd, "cl"));
			p.crop.top = int(obs_data_get_int(pd, "ct"));
			p.crop.right = int(obs_data_get_int(pd, "cr"));
			p.crop.bottom = int(obs_data_get_int(pd, "cb"));
			i->placements[obs_data_get_string(pd, "destination")] = p;
		}
		Prepare(*i);
		items.push_back(std::move(i));
	}
	if (!signature.empty())
		Refill();
	if (notifier)
		emit notifier->changed();
}

std::vector<Folder> Folders()
{
	return folders;
}

std::vector<Info> All()
{
	std::vector<Info> list;
	for (auto &i : items) {
		Info info;
		Get(i->id, info);
		list.push_back(info);
	}
	return list;
}

bool Get(const std::string &id, Info &info)
{
	Item *i = FindItem(id);
	if (!i)
		return false;
	info.id = i->id;
	info.name = i->source ? obs_source_get_name(i->source) : "";
	info.folder = i->folder;
	info.ownTargets = i->ownTargets;
	info.targets = TargetsOf(*i);
	info.media = i->media;
	info.loop = i->loop;
	info.preview = i->preview;
	info.program = i->program;
	info.endFadeMs = i->endFadeMs;
	return true;
}

obs_source_t *SourceOf(const std::string &id)
{
	Item *i = FindItem(id);
	return i ? i->source.Get() : nullptr;
}

Targets EffectiveTargets(const std::string &id)
{
	Item *i = FindItem(id);
	return i ? TargetsOf(*i) : Targets();
}

std::string AddFolder(const std::string &name)
{
	Folder f;
	f.id = NewId();
	f.name = name;
	folders.push_back(f);
	if (notifier)
		emit notifier->changed();
	return f.id;
}

void RenameFolder(const std::string &id, const std::string &name)
{
	if (Folder *f = FindFolder(id)) {
		f->name = name;
		if (notifier)
			emit notifier->changed();
	}
}

void RemoveFolder(const std::string &id)
{
	auto it = std::find_if(folders.begin(), folders.end(), [&](const Folder &f) { return f.id == id; });
	if (it == folders.end())
		return;
	/* Ses graphismes restent, hors dossier, avec les cibles du dossier. */
	for (auto &i : items) {
		if (i->folder != id)
			continue;
		if (!i->ownTargets) {
			i->ownTargets = true;
			i->targets = it->targets;
		}
		i->folder.clear();
	}
	folders.erase(it);
	if (notifier)
		emit notifier->changed();
}

void SetFolderTargets(const std::string &id, const Targets &targets)
{
	Folder *f = FindFolder(id);
	if (!f)
		return;
	f->targets = targets;
	Refill();
	UpdateAll(0);
	if (notifier)
		emit notifier->changed();
}

void SetFolderExpanded(const std::string &id, bool expanded)
{
	if (Folder *f = FindFolder(id))
		f->expanded = expanded;
}

std::string AddType(const char *typeId, const std::string &folder, const Targets *own)
{
	if (!typeId)
		return std::string();
	/* Nom libre parmi les graphismes. */
	const char *display = obs_source_get_display_name(typeId);
	std::string base = display ? display : typeId;
	std::string name = base;
	for (int n = 2;; n++) {
		bool used = false;
		for (auto &i : items)
			used = used || (i->source && name == obs_source_get_name(i->source));
		if (!used)
			break;
		name = base + " " + std::to_string(n);
	}
	OBSDataAutoRelease settings = obs_data_create();
	if (strcmp(typeId, "ffmpeg_source") == 0)
		obs_data_set_bool(settings, "restart_on_activate", true);
	OBSSourceAutoRelease source = obs_source_create_private(typeId, name.c_str(), settings);
	if (!source)
		return std::string();
	return Add(source, folder, own);
}

std::string AddFile(const std::string &path, const std::string &folder)
{
	QFileInfo file(QString::fromStdString(path));
	if (!file.exists())
		return std::string();
	static const QStringList images = {"png", "jpg", "jpeg", "bmp", "tga", "gif", "webp", "psd", "jxr", "avif"};
	const bool image = images.contains(file.suffix().toLower());
	OBSDataAutoRelease settings = obs_data_create();
	const char *type = image ? "image_source" : "ffmpeg_source";
	if (image) {
		obs_data_set_string(settings, "file", path.c_str());
	} else {
		obs_data_set_bool(settings, "is_local_file", true);
		obs_data_set_string(settings, "local_file", path.c_str());
		obs_data_set_bool(settings, "looping", false);
		obs_data_set_bool(settings, "restart_on_activate", true);
		obs_data_set_bool(settings, "close_when_inactive", false);
		obs_data_set_bool(settings, "clear_on_media_end", true);
	}
	const std::string name = file.completeBaseName().toStdString();
	OBSSourceAutoRelease source = obs_source_create_private(type, name.c_str(), settings);
	if (!source)
		return std::string();
	return Add(source, folder, nullptr);
}

void Remove(const std::string &id)
{
	auto it = std::find_if(items.begin(), items.end(), [&](const auto &i) { return i->id == id; });
	if (it == items.end())
		return;
	if (editing == id)
		EndEdit();
	obs_log(LOG_INFO, "graphisme retiré : « %s »", (*it)->source ? obs_source_get_name((*it)->source) : "");
	std::unique_ptr<Item> gone = std::move(*it);
	items.erase(it);
	Refill();
	Unprepare(*gone);
	if (notifier)
		emit notifier->changed();
}

void Rename(const std::string &id, const std::string &name)
{
	Item *i = FindItem(id);
	if (!i || !i->source || name.empty())
		return;
	obs_source_set_name(i->source, name.c_str());
	if (notifier)
		emit notifier->changed();
}

void SetFolder(const std::string &id, const std::string &folder)
{
	Item *i = FindItem(id);
	if (!i)
		return;
	i->folder = FindFolder(folder) ? folder : std::string();
	Refill();
	UpdateAll(0);
	if (notifier)
		emit notifier->changed();
}

void SetTargets(const std::string &id, const Targets *own)
{
	Item *i = FindItem(id);
	if (!i)
		return;
	i->ownTargets = own != nullptr;
	if (own)
		i->targets = *own;
	Refill();
	UpdateAll(0);
	if (notifier)
		emit notifier->changed();
}

void SetLoop(const std::string &id, bool loop)
{
	Item *i = FindItem(id);
	if (!i || !i->media || !i->source)
		return;
	i->loop = loop;
	OBSDataAutoRelease update = obs_data_create();
	obs_data_set_bool(update, "looping", loop);
	obs_source_update(i->source, update);
	if (notifier)
		emit notifier->changed();
}

void SetEndFade(const std::string &id, int ms)
{
	Item *i = FindItem(id);
	if (!i)
		return;
	i->endFadeMs = std::max(0, ms);
	if (notifier)
		emit notifier->changed();
}

void Move(const std::string &id, int delta)
{
	auto it = std::find_if(items.begin(), items.end(), [&](const auto &i) { return i->id == id; });
	if (it == items.end())
		return;
	const long from = long(it - items.begin());
	const long to = std::clamp(from + delta, 0L, long(items.size()) - 1);
	if (to == from)
		return;
	std::unique_ptr<Item> moved = std::move(*it);
	items.erase(it);
	items.insert(items.begin() + to, std::move(moved));
	Refill();
	if (notifier)
		emit notifier->changed();
}

void MoveNear(const std::string &id, const std::string &anchor, bool after)
{
	if (id == anchor)
		return;
	auto it = std::find_if(items.begin(), items.end(), [&](const auto &i) { return i->id == id; });
	if (it == items.end())
		return;
	std::unique_ptr<Item> moved = std::move(*it);
	items.erase(it);
	auto at = std::find_if(items.begin(), items.end(), [&](const auto &i) { return i->id == anchor; });
	if (at == items.end())
		at = items.begin();
	else if (after)
		++at;
	items.insert(at, std::move(moved));
	Refill();
	if (notifier)
		emit notifier->changed();
}

void SetPreview(const std::string &id, bool on)
{
	Item *i = FindItem(id);
	if (!i || i->preview == on)
		return;
	i->preview = on;
	const std::string preview = PreviewUuid();
	for (auto &l : layers)
		UpdateLayer(l, -1, preview);
	UpdateShown(0);
	if (notifier)
		emit notifier->stateChanged();
}

void SetProgram(const std::string &id, bool on)
{
	Item *i = FindItem(id);
	if (!i)
		return;
	CommitEdit();
	i->program = on;
	i->preview = on;
	const int ms = int(obs_frontend_get_transition_duration());
	for (auto &l : layers)
		ApplyPlacement(Find(l.program, l.programItems, i->id), *i, l.dest);
	UpdateAll(ms);
	obs_log(LOG_INFO, "graphisme « %s » %s", i->source ? obs_source_get_name(i->source) : "",
		on ? "à l'antenne" : "retiré");
	if (notifier)
		emit notifier->stateChanged();
}

void AllOff()
{
	EndEdit();
	bool any = false;
	for (auto &i : items) {
		any = any || i->preview || i->program;
		i->preview = false;
		i->program = false;
	}
	if (!any)
		return;
	UpdateAll(int(obs_frontend_get_transition_duration()));
	if (notifier)
		emit notifier->stateChanged();
}

void BeginEdit(const std::string &id)
{
	if (editing == id)
		return;
	CommitEdit();
	if (!id.empty())
		CueMedia::EndEdit();
	editing = FindItem(id) ? id : std::string();
	for (auto &l : layers)
		FillEdit(l);
	if (editTimer) {
		if (editing.empty())
			editTimer->stop();
		else
			editTimer->start();
	}
	if (notifier)
		emit notifier->editingChanged();
}

void EndEdit()
{
	if (editing.empty())
		return;
	CommitEdit();
	editing.clear();
	for (auto &l : layers)
		ClearEdit(l);
	if (editTimer)
		editTimer->stop();
	if (notifier)
		emit notifier->editingChanged();
}

std::string Editing()
{
	return editing;
}

OBSSource EditScene(Destination *d)
{
	if (editing.empty())
		return OBSSource();
	for (auto &l : layers)
		if (l.dest == d)
			return l.editItem >= 0 ? l.edit : OBSSource();
	return OBSSource();
}

OBSSource PreviewScene(Destination *d)
{
	for (auto &l : layers)
		if (l.dest == d)
			return l.preview;
	return OBSSource();
}

std::string IdOfPreviewItem(Destination *d, int64_t itemId)
{
	for (auto &l : layers) {
		if (l.dest != d)
			continue;
		for (auto &[id, item] : l.previewItems)
			if (item == itemId)
				return id;
	}
	return std::string();
}

std::vector<OBSSource> ShownMedia()
{
	std::vector<OBSSource> list;
	for (auto &i : items)
		if (i->media && i->source && (i->onAir || i->inPreview))
			list.push_back(i->source);
	return list;
}

std::vector<OBSSource> OnAirMedia()
{
	std::vector<OBSSource> list;
	for (auto &i : items)
		if (i->media && i->source && i->onAir)
			list.push_back(i->source);
	return list;
}

bool IsGraphic(obs_source_t *source)
{
	for (auto &i : items)
		if (source && i->source.Get() == source)
			return true;
	return false;
}

void SetFolderPreview(const std::string &folder, bool on)
{
	for (auto &i : items)
		if (i->folder == folder)
			i->preview = on;
	const std::string preview = PreviewUuid();
	for (auto &l : layers)
		UpdateLayer(l, -1, preview);
	UpdateShown(0);
	if (notifier)
		emit notifier->stateChanged();
}

void SetFolderProgram(const std::string &folder, bool on)
{
	CommitEdit();
	const int ms = int(obs_frontend_get_transition_duration());
	for (auto &i : items) {
		if (i->folder != folder)
			continue;
		i->program = on;
		i->preview = on;
		for (auto &l : layers)
			ApplyPlacement(Find(l.program, l.programItems, i->id), *i, l.dest);
	}
	UpdateAll(ms);
	if (notifier)
		emit notifier->stateChanged();
}

void FolderState(const std::string &folder, bool &preview, bool &program)
{
	bool any = false;
	preview = true;
	program = true;
	for (auto &i : items) {
		if (i->folder != folder)
			continue;
		any = true;
		preview = preview && i->preview;
		program = program && i->program;
	}
	if (!any)
		preview = program = false;
}

void TakePreview(int ms)
{
	CommitEdit();
	bool changed = false;
	for (auto &i : items) {
		changed = changed || i->program != i->preview;
		i->program = i->preview;
	}
	const std::string preview = PreviewUuid();
	for (auto &l : layers) {
		if (l.dest->Locked())
			continue;
		for (auto &i : items)
			ApplyPlacement(Find(l.program, l.programItems, i->id), *i, l.dest);
		UpdateLayer(l, ms, preview);
	}
	UpdateShown(ms);
	if (changed)
		obs_log(LOG_INFO, "graphismes : Aperçu passé au Programme (%d ms)", ms);
	if (notifier)
		emit notifier->stateChanged();
}

} // namespace Graphics
