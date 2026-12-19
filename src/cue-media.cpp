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

#include "cue-media.hpp"
#include "audio-cover.hpp"
#include "audio-routing.hpp"
#include "destination.hpp"
#include "graphics.hpp"
#include "manager.hpp"

#include <plugin-support.h>

#include <QCoreApplication>
#include <QDateTime>
#include <QFileInfo>
#include <QTimer>
#include <QUuid>

#include <algorithm>
#include <cstring>
#include <atomic>
#include <memory>

namespace CueMedia {

namespace {

struct Placement {
	bool shown = true;
	/* Position enregistrée (sinon : plein écran, ratio gardé). */
	bool set = false;
	obs_transform_info info = {};
	obs_sceneitem_crop crop = {};
};

struct Media {
	std::string id;
	std::string name;
	OBSSource source;
	bool audioOnly = false;
	int fadeInMs = DEFAULT_FADE_MS;
	int fadeOutMs = DEFAULT_FADE_MS;
	/* Par clé de destination. */
	std::map<std::string, Placement> placements;
	bool playing = false;
	/* Lu aussi par le fil du média (fin de lecture). */
	std::atomic<int> generation{0};
	OBSSignal ended;
	/* Fondu du son (routage audio). */
	bool ramping = false;
	/* Fondu de sortie lancé avant la fin du fichier. */
	bool endFading = false;
	/* Retouches faites en Aperçu pas encore passées à l'antenne (média en
	 * lecture) : au prochain GO, ou avec « Appliquer au Programme ». */
	bool pending = false;
	float gainFrom = 1.0f;
	float gainTo = 1.0f;
	qint64 gainStart = 0;
	int gainLength = 0;
};

struct Overlay {
	Destination *dest = nullptr;
	OBSSource live;
	OBSSource edit;
	/* Média → élément dans la scène live. */
	std::map<std::string, int64_t> items;
	int64_t editItem = -1;
};

Notifier *notifier = nullptr;
std::vector<std::unique_ptr<Media>> medias;
std::vector<Overlay> overlays;
/* Destinations (et tailles) pour lesquelles les overlays ont été faits. */
std::vector<std::tuple<Destination *, uint32_t, uint32_t>> overlaySignature;
std::string editing;
QTimer *rampTimer = nullptr;
QTimer *endTimer = nullptr;
QTimer *editTimer = nullptr;
std::vector<QMetaObject::Connection> connections;

qint64 NowMs()
{
	return QDateTime::currentMSecsSinceEpoch();
}

Media *FindMedia(const std::string &id)
{
	for (auto &m : medias) {
		if (m->id == id)
			return m.get();
	}
	return nullptr;
}

Overlay *OverlayFor(Destination *d)
{
	for (auto &o : overlays) {
		if (o.dest == d)
			return &o;
	}
	return nullptr;
}

obs_sceneitem_t *ItemIn(obs_source_t *scene, int64_t id)
{
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	return s && id >= 0 ? obs_scene_find_sceneitem_by_id(s, id) : nullptr;
}

obs_sceneitem_t *LiveItem(const Overlay &o, const std::string &id)
{
	auto it = o.items.find(id);
	return it == o.items.end() ? nullptr : ItemIn(o.live, it->second);
}

Placement &PlacementOf(Media &m, Destination *d)
{
	return m.placements[d->Key()];
}

/* Plein écran, ratio gardé, centré. */
void ApplyDefault(obs_sceneitem_t *item, Destination *d)
{
	obs_transform_info info = {};
	vec2_set(&info.pos, 0.0f, 0.0f);
	info.rot = 0.0f;
	vec2_set(&info.scale, 1.0f, 1.0f);
	info.alignment = OBS_ALIGN_LEFT | OBS_ALIGN_TOP;
	info.bounds_type = OBS_BOUNDS_SCALE_INNER;
	info.bounds_alignment = OBS_ALIGN_CENTER;
	vec2_set(&info.bounds, float(d->Width()), float(d->Height()));
	info.crop_to_bounds = false;
	obs_sceneitem_set_info2(item, &info);
	obs_sceneitem_crop crop = {};
	obs_sceneitem_set_crop(item, &crop);
}

void ApplyPlacement(obs_sceneitem_t *item, const Placement &p, Destination *d)
{
	if (!p.set) {
		ApplyDefault(item, d);
		return;
	}
	obs_sceneitem_set_info2(item, &p.info);
	obs_sceneitem_set_crop(item, &p.crop);
}

void CopyTransform(obs_sceneitem_t *from, obs_sceneitem_t *to)
{
	obs_transform_info info = {};
	obs_sceneitem_get_info2(from, &info);
	obs_sceneitem_crop crop = {};
	obs_sceneitem_get_crop(from, &crop);
	obs_sceneitem_set_info2(to, &info);
	obs_sceneitem_set_crop(to, &crop);
}

/* Positions actuelles des éléments de l'overlay → réglages des médias. */
void Capture()
{
	for (auto &o : overlays) {
		for (auto &[id, itemId] : o.items) {
			Media *m = FindMedia(id);
			obs_sceneitem_t *item = ItemIn(o.live, itemId);
			/* Retouches en attente : c'est le réglage qui fait foi. */
			if (!m || !item || m->pending)
				continue;
			Placement &p = PlacementOf(*m, o.dest);
			obs_sceneitem_get_info2(item, &p.info);
			obs_sceneitem_get_crop(item, &p.crop);
			p.set = true;
		}
	}
}

/* Fondu d'apparition / disparition d'un élément (comme les bibliothèques :
 * la transition est retirée une fois finie). */
void SetItemVisible(obs_sceneitem_t *item, bool show, int ms)
{
	if (!item)
		return;
	if (ms <= 0) {
		obs_sceneitem_set_transition(item, show, nullptr);
		obs_sceneitem_set_visible(item, show);
		return;
	}
	OBSSourceAutoRelease fade = obs_source_create_private("fade_transition", "MDS cue fade", nullptr);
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

void StartRamp(Media &m, float from, float to, int ms)
{
	if (!m.source)
		return;
	if (ms <= 0) {
		m.ramping = false;
		AudioRouting::SetFadeGain(m.source, to);
		return;
	}
	m.ramping = true;
	m.gainFrom = from;
	m.gainTo = to;
	m.gainStart = NowMs();
	m.gainLength = ms;
	AudioRouting::SetFadeGain(m.source, from);
	if (rampTimer && !rampTimer->isActive())
		rampTimer->start();
}

void RampTick()
{
	bool any = false;
	const qint64 now = NowMs();
	for (auto &m : medias) {
		if (!m->ramping)
			continue;
		const float t = std::min(1.0f, float(now - m->gainStart) / float(std::max(1, m->gainLength)));
		AudioRouting::SetFadeGain(m->source, m->gainFrom + (m->gainTo - m->gainFrom) * t);
		if (t >= 1.0f)
			m->ramping = false;
		else
			any = true;
	}
	if (!any && rampTimer)
		rampTimer->stop();
}

/* Fin d'un média qui joue jusqu'au bout : le fondu de sortie démarre quand
 * il reste sa durée, pour finir en fondu (image et son) au lieu d'une
 * coupure. Pas pour un média en boucle ni en pause. */
void EndWatch()
{
	for (auto &m : medias) {
		if (!m->playing || m->endFading || m->fadeOutMs <= 0 || !m->source)
			continue;
		if (obs_source_media_get_state(m->source) != OBS_MEDIA_STATE_PLAYING)
			continue;
		OBSDataAutoRelease settings = obs_source_get_settings(m->source);
		if (obs_data_get_bool(settings, "looping"))
			continue;
		const int64_t duration = obs_source_media_get_duration(m->source);
		const int64_t time = obs_source_media_get_time(m->source);
		if (duration <= 0 || time <= 0)
			continue;
		const int64_t left = duration - time;
		if (left > m->fadeOutMs + 60)
			continue;
		const int ms = int(std::max<int64_t>(0, left - 40));
		m->endFading = true;
		StartRamp(*m, 1.0f, 0.0f, ms);
		for (auto &o : overlays)
			SetItemVisible(LiveItem(o, m->id), false, ms);
		obs_log(LOG_INFO, "média de cue « %s » : fondu de fin (%d ms)", m->name.c_str(), ms);
	}
}

void Preload(obs_source_t *source)
{
	OBSWeakSource weak = OBSGetWeakRef(source);
	QTimer::singleShot(300, qApp, [weak]() {
		OBSSource s = OBSGetStrongRef(weak);
		if (!s)
			return;
		calldata_t cd = {};
		proc_handler_call(obs_source_get_proc_handler(s), "preload_first_frame", &cd);
		calldata_free(&cd);
	});
}

void OnEnded(const std::string &id, int gen);

void EndedSignal(void *param, calldata_t *)
{
	auto *m = static_cast<Media *>(param);
	const std::string id = m->id;
	const int gen = m->generation;
	QMetaObject::invokeMethod(notifier, [id, gen]() { OnEnded(id, gen); }, Qt::QueuedConnection);
}

/* Prêt à partir : ouvert, « affiché » (OBS ne relance un média que s'il est
 * affiché), première image chargée. */
void Prepare(Media &m)
{
	OBSDataAutoRelease settings = obs_source_get_settings(m.source);
	if (obs_data_get_bool(settings, "restart_on_activate") || obs_data_get_bool(settings, "close_when_inactive")) {
		obs_data_set_bool(settings, "restart_on_activate", false);
		obs_data_set_bool(settings, "close_when_inactive", false);
		obs_source_update(m.source, settings);
	}
	m.audioOnly = AudioCover::IsAudioFile(m.source);
	obs_source_inc_showing(m.source);
	m.ended.Connect(obs_source_get_signal_handler(m.source), "media_ended", EndedSignal, &m);
	Preload(m.source);
}

void Unprepare(Media &m)
{
	m.ended.Disconnect();
	if (!m.source)
		return;
	obs_source_media_stop(m.source);
	AudioRouting::SetFadeGain(m.source, 1.0f);
	obs_source_dec_showing(m.source);
}

void AddItem(Overlay &o, Media &m)
{
	if (m.audioOnly || !o.live || !m.source)
		return;
	Placement &p = PlacementOf(m, o.dest);
	if (!p.shown)
		return;
	obs_sceneitem_t *item = obs_scene_add(obs_scene_from_source(o.live), m.source);
	if (!item)
		return;
	obs_sceneitem_set_visible(item, m.playing);
	ApplyPlacement(item, p, o.dest);
	o.items[m.id] = obs_sceneitem_get_id(item);
}

void RemoveItem(Overlay &o, const std::string &id)
{
	if (obs_sceneitem_t *item = LiveItem(o, id))
		obs_sceneitem_remove(item);
	o.items.erase(id);
}

void ClearEdit(Overlay &o)
{
	o.editItem = -1;
	obs_scene_t *scene = o.edit ? obs_scene_from_source(o.edit) : nullptr;
	if (!scene)
		return;
	std::vector<OBSSceneItem> items;
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			static_cast<std::vector<OBSSceneItem> *>(param)->emplace_back(item);
			return true;
		},
		&items);
	for (auto &item : items)
		obs_sceneitem_remove(item);
}

void FillEdit(Overlay &o)
{
	ClearEdit(o);
	Media *m = FindMedia(editing);
	if (!m || m->audioOnly || !o.edit || !PlacementOf(*m, o.dest).shown)
		return;
	obs_sceneitem_t *item = obs_scene_add(obs_scene_from_source(o.edit), m->source);
	if (!item)
		return;
	const Placement &p = PlacementOf(*m, o.dest);
	obs_sceneitem_t *live = LiveItem(o, m->id);
	if (!p.set && live)
		CopyTransform(live, item);
	else
		ApplyPlacement(item, p, o.dest);
	obs_sceneitem_set_visible(item, true);
	o.editItem = obs_sceneitem_get_id(item);
}

bool SameInfo(const obs_transform_info &a, const obs_transform_info &b)
{
	return a.pos.x == b.pos.x && a.pos.y == b.pos.y && a.rot == b.rot && a.scale.x == b.scale.x &&
	       a.scale.y == b.scale.y && a.alignment == b.alignment && a.bounds_type == b.bounds_type &&
	       a.bounds_alignment == b.bounds_alignment && a.bounds.x == b.bounds.x && a.bounds.y == b.bounds.y &&
	       a.crop_to_bounds == b.crop_to_bounds;
}

/* Changements faits dans les Aperçus → overlay à l'antenne. */
void CommitEdit()
{
	Media *m = FindMedia(editing);
	if (!m)
		return;
	for (auto &o : overlays) {
		obs_sceneitem_t *item = ItemIn(o.edit, o.editItem);
		if (!item)
			continue;
		Placement &p = PlacementOf(*m, o.dest);
		obs_transform_info info = {};
		obs_sceneitem_get_info2(item, &info);
		obs_sceneitem_crop crop = {};
		obs_sceneitem_get_crop(item, &crop);
		const bool changed = !p.set || !SameInfo(info, p.info) || crop.left != p.crop.left ||
				     crop.top != p.crop.top || crop.right != p.crop.right ||
				     crop.bottom != p.crop.bottom;
		if (!changed)
			continue;
		p.info = info;
		p.crop = crop;
		p.set = true;
		/* À l'antenne : la retouche attend le prochain GO (ou « Appliquer
		 * au Programme »). Pas en lecture : l'overlay (caché) suit. */
		obs_sceneitem_t *live = LiveItem(o, m->id);
		if (!live)
			continue;
		if (m->playing) {
			if (!m->pending) {
				m->pending = true;
				emit Signals() -> stateChanged();
			}
		} else {
			CopyTransform(item, live);
		}
	}
}

void ClearOverlays()
{
	for (auto &o : overlays) {
		ClearEdit(o);
		if (o.dest)
			o.dest->SetOverlay(nullptr);
		if (o.live)
			obs_source_remove(o.live);
		if (o.edit)
			obs_source_remove(o.edit);
	}
	overlays.clear();
	overlaySignature.clear();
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

void BuildOverlays()
{
	Capture();
	ClearOverlays();
	overlaySignature = CurrentSignature();
	for (auto &[d, w, h] : overlaySignature) {
		d->RemoveOverlayScenes();
		Overlay o;
		o.dest = d;
		/* Noms uniques : les scènes d'avant peuvent ne pas encore être
		 * libérées. */
		static int built = 0;
		built++;
		o.live = d->CreateOverlayScene("MDS cue overlay " + std::to_string(built));
		o.edit = d->CreateOverlayScene("MDS cue overlay edit " + std::to_string(built));
		if (!o.live)
			continue;
		d->SetOverlay(o.live);
		overlays.push_back(o);
		for (auto &m : medias)
			AddItem(overlays.back(), *m);
		if (!editing.empty())
			FillEdit(overlays.back());
	}
	/* Scènes d'édition recréées : les Aperçus les reprennent. */
	if (!editing.empty() && notifier)
		emit notifier->editingChanged();
}

void OnEnded(const std::string &id, int gen)
{
	Media *m = FindMedia(id);
	if (!m || !m->playing || gen != m->generation)
		return;
	obs_log(LOG_INFO, "média de cue « %s » terminé", m->name.c_str());
	m->playing = false;
	m->endFading = false;
	m->pending = false;
	m->ramping = false;
	AudioRouting::SetFadeGain(m->source, 1.0f);
	m->generation++;
	for (auto &o : overlays)
		SetItemVisible(LiveItem(o, id), false, 0);
	emit notifier->stateChanged();
}

void SaveTransform(obs_data_t *d, const Placement &p)
{
	obs_data_set_bool(d, "shown", p.shown);
	obs_data_set_bool(d, "set", p.set);
	if (!p.set)
		return;
	obs_data_set_double(d, "x", p.info.pos.x);
	obs_data_set_double(d, "y", p.info.pos.y);
	obs_data_set_double(d, "rot", p.info.rot);
	obs_data_set_double(d, "sx", p.info.scale.x);
	obs_data_set_double(d, "sy", p.info.scale.y);
	obs_data_set_int(d, "align", p.info.alignment);
	obs_data_set_int(d, "bounds_type", p.info.bounds_type);
	obs_data_set_int(d, "bounds_align", p.info.bounds_alignment);
	obs_data_set_double(d, "bx", p.info.bounds.x);
	obs_data_set_double(d, "by", p.info.bounds.y);
	obs_data_set_bool(d, "crop_to_bounds", p.info.crop_to_bounds);
	obs_data_set_int(d, "cl", p.crop.left);
	obs_data_set_int(d, "ct", p.crop.top);
	obs_data_set_int(d, "cr", p.crop.right);
	obs_data_set_int(d, "cb", p.crop.bottom);
}

Placement LoadTransform(obs_data_t *d)
{
	Placement p;
	p.shown = obs_data_get_bool(d, "shown");
	p.set = obs_data_get_bool(d, "set");
	if (!p.set)
		return p;
	vec2_set(&p.info.pos, float(obs_data_get_double(d, "x")), float(obs_data_get_double(d, "y")));
	p.info.rot = float(obs_data_get_double(d, "rot"));
	vec2_set(&p.info.scale, float(obs_data_get_double(d, "sx")), float(obs_data_get_double(d, "sy")));
	p.info.alignment = uint32_t(obs_data_get_int(d, "align"));
	p.info.bounds_type = obs_bounds_type(obs_data_get_int(d, "bounds_type"));
	p.info.bounds_alignment = uint32_t(obs_data_get_int(d, "bounds_align"));
	vec2_set(&p.info.bounds, float(obs_data_get_double(d, "bx")), float(obs_data_get_double(d, "by")));
	p.info.crop_to_bounds = obs_data_get_bool(d, "crop_to_bounds");
	p.crop.left = int(obs_data_get_int(d, "cl"));
	p.crop.top = int(obs_data_get_int(d, "ct"));
	p.crop.right = int(obs_data_get_int(d, "cr"));
	p.crop.bottom = int(obs_data_get_int(d, "cb"));
	return p;
}

void SyncOverlays()
{
	if (CurrentSignature() != overlaySignature)
		BuildOverlays();
}

} // namespace

Notifier *Signals()
{
	if (!notifier)
		notifier = new Notifier();
	return notifier;
}

/* Nouvelle position d'un média à l'antenne en fondu enchaîné : le même
 * média est posé une seconde fois à sa nouvelle place (même lecture, même
 * son), il apparaît pendant que l'ancien disparaît, puis l'ancien est
 * retiré. */
static void CrossfadeTo(Overlay &o, const std::string &id, const Placement &p, int ms)
{
	obs_sceneitem_t *old = LiveItem(o, id);
	if (!old)
		return;
	/* Même place sur cette destination : rien à faire (pas de fondu
	 * inutile). */
	if (p.set) {
		obs_transform_info info = {};
		obs_sceneitem_get_info2(old, &info);
		obs_sceneitem_crop crop = {};
		obs_sceneitem_get_crop(old, &crop);
		if (memcmp(&info, &p.info, sizeof(info)) == 0 && memcmp(&crop, &p.crop, sizeof(crop)) == 0)
			return;
	}
	if (ms <= 0 || !obs_sceneitem_visible(old)) {
		ApplyPlacement(old, p, o.dest);
		return;
	}
	obs_scene_t *scene = obs_scene_from_source(o.live);
	obs_sceneitem_t *fresh = scene ? obs_scene_add(scene, obs_sceneitem_get_source(old)) : nullptr;
	if (!fresh) {
		ApplyPlacement(old, p, o.dest);
		return;
	}
	obs_sceneitem_set_visible(fresh, false);
	ApplyPlacement(fresh, p, o.dest);
	obs_sceneitem_set_blending_mode(fresh, obs_sceneitem_get_blending_mode(old));
	/* Juste au-dessus de l'ancien. */
	const int oldIndex = obs_sceneitem_get_order_position(old);
	obs_sceneitem_set_order_position(fresh, oldIndex + 1);
	const int64_t oldId = obs_sceneitem_get_id(old);
	o.items[id] = obs_sceneitem_get_id(fresh);
	/* La nouvelle place apparaît par-dessus l'ancienne, qui reste pleine
	 * jusqu'à la fin : jamais de fond visible à travers le média (deux
	 * fondus croisés laissaient voir la scène à mi-chemin). */
	SetItemVisible(fresh, true, ms);
	OBSWeakSource weakScene = OBSGetWeakRef(o.live);
	QTimer::singleShot(ms + 200, qApp, [weakScene, oldId]() {
		OBSSource s = OBSGetStrongRef(weakScene);
		if (obs_sceneitem_t *it = ItemIn(s, oldId))
			obs_sceneitem_remove(it);
	});
}

void ApplyPendingOnTake(int durationMs)
{
	for (auto &m : medias) {
		if (!m->pending)
			continue;
		if (editing == m->id)
			CommitEdit();
		for (auto &o : overlays)
			CrossfadeTo(o, m->id, PlacementOf(*m, o.dest), durationMs);
		m->pending = false;
		obs_log(LOG_INFO, "média de cue « %s » : retouches passées à l'antenne avec la transition",
			m->name.c_str());
	}
	emit Signals() -> stateChanged();
}

void Start()
{
	Signals();
	if (!rampTimer) {
		rampTimer = new QTimer();
		rampTimer->setInterval(20);
		QObject::connect(rampTimer, &QTimer::timeout, []() { RampTick(); });
	}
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
	connections.push_back(
		QObject::connect(&mgr, &Manager::destinationsChanged, notifier, []() { SyncOverlays(); }));
	connections.push_back(QObject::connect(&mgr, &Manager::loaded, notifier, []() { BuildOverlays(); }));
	/* Retouches faites en Aperçu : elles passent à l'antenne avec la
	 * Transition (fondu enchaîné de la durée de la transition). */
	connections.push_back(QObject::connect(&mgr, &Manager::programTaking, notifier,
					       [](OBSSource, int durationMs) { ApplyPendingOnTake(durationMs); }));
	connections.push_back(QObject::connect(&mgr, &Manager::aboutToRemove, notifier, [](Destination *d) {
		for (auto it = overlays.begin(); it != overlays.end(); ++it) {
			if (it->dest != d)
				continue;
			ClearEdit(*it);
			d->SetOverlay(nullptr);
			if (it->live)
				obs_source_remove(it->live);
			if (it->edit)
				obs_source_remove(it->edit);
			overlays.erase(it);
			break;
		}
		overlaySignature.erase(std::remove_if(overlaySignature.begin(), overlaySignature.end(),
						      [d](const auto &t) { return std::get<0>(t) == d; }),
				       overlaySignature.end());
	}));
	connections.push_back(QObject::connect(&mgr, &Manager::aboutToReset, notifier, []() {
		Capture();
		EndEdit();
		ClearOverlays();
	}));
}

void Stop()
{
	for (auto &c : connections)
		QObject::disconnect(c);
	connections.clear();
	/* Les médias restent jusqu'à l'enregistrement final du show (fait par
	 * Manager::Reset, qui les libère ensuite) ; les overlays partent tant
	 * que les destinations existent encore. */
	Capture();
	EndEdit();
	ClearOverlays();
	delete rampTimer;
	rampTimer = nullptr;
	delete endTimer;
	endTimer = nullptr;
	delete editTimer;
	editTimer = nullptr;
}

std::string Create(const std::string &path)
{
	QFileInfo file(QString::fromStdString(path));
	if (!file.exists())
		return std::string();
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_string(settings, "local_file", path.c_str());
	obs_data_set_bool(settings, "looping", false);
	/* « Redémarrer à l'activation » à la création : la source ne démarre
	 * pas toute seule (sinon le média joue dès son ajout à la cue). Prepare
	 * le remet à non, ce qui ne la relance pas. */
	obs_data_set_bool(settings, "restart_on_activate", true);
	obs_data_set_bool(settings, "close_when_inactive", false);
	obs_data_set_bool(settings, "clear_on_media_end", true);
	const std::string name = file.fileName().toStdString();
	OBSSourceAutoRelease source = obs_source_create_private("ffmpeg_source", name.c_str(), settings);
	if (!source)
		return std::string();
	auto m = std::make_unique<Media>();
	m->id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
	m->name = name;
	m->source = source.Get();
	Prepare(*m);
	Media &ref = *m;
	medias.push_back(std::move(m));
	for (auto &o : overlays)
		AddItem(o, ref);
	obs_log(LOG_INFO, "média de cue ajouté : « %s »", name.c_str());
	emit Signals() -> changed();
	return ref.id;
}

void Remove(const std::string &id)
{
	if (editing == id)
		EndEdit();
	for (auto &o : overlays)
		RemoveItem(o, id);
	for (auto it = medias.begin(); it != medias.end(); ++it) {
		if ((*it)->id != id)
			continue;
		Unprepare(**it);
		medias.erase(it);
		break;
	}
	emit Signals() -> changed();
}

bool Exists(const std::string &id)
{
	return FindMedia(id) != nullptr;
}

bool Get(const std::string &id, Info &info)
{
	Media *m = FindMedia(id);
	if (!m)
		return false;
	info.id = m->id;
	info.name = m->name;
	info.audioOnly = m->audioOnly;
	info.fadeInMs = m->fadeInMs;
	info.fadeOutMs = m->fadeOutMs;
	info.durationMs = m->source ? std::max<int64_t>(0, obs_source_media_get_duration(m->source)) : 0;
	return true;
}

std::vector<Info> All()
{
	std::vector<Info> list;
	for (auto &m : medias) {
		Info info;
		Get(m->id, info);
		list.push_back(info);
	}
	return list;
}

OBSSource SourceOf(const std::string &id)
{
	Media *m = FindMedia(id);
	return m ? m->source : OBSSource();
}

std::vector<OBSSource> Sources()
{
	std::vector<OBSSource> list;
	for (auto &m : medias)
		list.push_back(m->source);
	return list;
}

std::string IdOf(obs_source_t *source)
{
	for (auto &m : medias) {
		if (m->source.Get() == source)
			return m->id;
	}
	return std::string();
}

void SetFades(const std::string &id, int fadeInMs, int fadeOutMs)
{
	Media *m = FindMedia(id);
	if (!m)
		return;
	m->fadeInMs = std::max(0, fadeInMs);
	m->fadeOutMs = std::max(0, fadeOutMs);
	emit Signals() -> changed();
}

bool Shown(const std::string &id, Destination *dest)
{
	Media *m = FindMedia(id);
	return m && dest && !m->audioOnly && PlacementOf(*m, dest).shown;
}

void SetShown(const std::string &id, Destination *dest, bool shown)
{
	Media *m = FindMedia(id);
	if (!m || !dest)
		return;
	Placement &p = PlacementOf(*m, dest);
	if (p.shown == shown)
		return;
	if (Overlay *o = OverlayFor(dest)) {
		/* Position gardée pour quand on la remontre. */
		if (obs_sceneitem_t *item = LiveItem(*o, id)) {
			obs_sceneitem_get_info2(item, &p.info);
			obs_sceneitem_get_crop(item, &p.crop);
			p.set = true;
		}
		p.shown = shown;
		if (shown)
			AddItem(*o, *m);
		else
			RemoveItem(*o, id);
		if (editing == id)
			FillEdit(*o);
	} else {
		p.shown = shown;
	}
	emit Signals() -> changed();
}

void Play(const std::string &id)
{
	Media *m = FindMedia(id);
	if (!m || !m->source)
		return;
	const bool wasPlaying = m->playing;
	m->generation++;
	m->playing = true;
	m->endFading = false;
	m->pending = false;
	/* Déjà en lecture : il repart du début, sans fondu. */
	StartRamp(*m, 0.0f, 1.0f, wasPlaying ? 0 : m->fadeInMs);
	obs_source_media_restart(m->source);
	for (auto &o : overlays) {
		obs_sceneitem_t *item = LiveItem(o, id);
		if (!item)
			continue;
		obs_sceneitem_set_order(item, OBS_ORDER_MOVE_TOP);
		/* Retouches faites en Aperçu : elles passent à l'antenne au GO. */
		ApplyPlacement(item, PlacementOf(*m, o.dest), o.dest);
		if (!obs_sceneitem_visible(item))
			SetItemVisible(item, true, m->fadeInMs);
	}
	obs_log(LOG_INFO, "média de cue « %s » lancé", m->name.c_str());
	emit Signals() -> stateChanged();
}

bool Pending(const std::string &id)
{
	Media *m = FindMedia(id);
	return m && m->pending;
}

bool AnyPending()
{
	for (auto &m : medias)
		if (m->pending)
			return true;
	return false;
}

void ApplyToProgram(const std::string &id)
{
	Media *m = FindMedia(id);
	if (!m)
		return;
	if (editing == id)
		CommitEdit();
	for (auto &o : overlays)
		if (obs_sceneitem_t *live = LiveItem(o, id))
			ApplyPlacement(live, PlacementOf(*m, o.dest), o.dest);
	if (m->pending) {
		m->pending = false;
		obs_log(LOG_INFO, "média de cue « %s » : retouches appliquées au Programme", m->name.c_str());
		emit Signals() -> stateChanged();
	}
}

void FadeOut(const std::string &id, int ms)
{
	Media *m = FindMedia(id);
	if (!m || !m->playing)
		return;
	if (ms < 0)
		ms = m->fadeOutMs;
	m->playing = false;
	m->endFading = false;
	m->pending = false;
	const int gen = ++m->generation;
	StartRamp(*m, 1.0f, 0.0f, ms);
	for (auto &o : overlays)
		SetItemVisible(LiveItem(o, id), false, ms);
	const std::string mediaId = id;
	QTimer::singleShot(ms + 60, Signals(), [mediaId, gen]() {
		Media *media = FindMedia(mediaId);
		if (!media || media->generation != gen)
			return;
		obs_source_media_stop(media->source);
		media->ramping = false;
		AudioRouting::SetFadeGain(media->source, 1.0f);
	});
	obs_log(LOG_INFO, "média de cue « %s » : fondu de sortie (%d ms)", m->name.c_str(), ms);
	emit Signals() -> stateChanged();
}

void FadeOutAll(int ms)
{
	for (auto &m : medias) {
		if (m->playing)
			FadeOut(m->id, ms);
	}
}

bool Playing(const std::string &id)
{
	Media *m = FindMedia(id);
	return m && m->playing;
}

void SetPaused(const std::string &id, bool paused)
{
	Media *m = FindMedia(id);
	if (!m || !m->source || !m->playing)
		return;
	obs_source_media_play_pause(m->source, paused);
	obs_log(LOG_INFO, "média de cue « %s » : %s", m->name.c_str(), paused ? "pause" : "reprise");
	emit Signals() -> stateChanged();
}

bool AnyPlaying()
{
	for (auto &m : medias) {
		if (m->playing)
			return true;
	}
	return false;
}

void BeginEdit(const std::string &id)
{
	if (editing == id)
		return;
	EndEdit();
	/* Un seul placement à la fois (médias de cue ou graphismes). */
	if (!id.empty())
		Graphics::EndEdit();
	Media *m = FindMedia(id);
	if (!m || m->audioOnly)
		return;
	editing = id;
	for (auto &o : overlays)
		FillEdit(o);
	/* Pas en lecture : sa première image, pour le placer. */
	if (!m->playing) {
		calldata_t cd = {};
		proc_handler_call(obs_source_get_proc_handler(m->source), "preload_first_frame", &cd);
		calldata_free(&cd);
		OBSWeakSource weak = OBSGetWeakRef(m->source);
		QTimer::singleShot(150, Signals(), [weak, id]() {
			OBSSource s = OBSGetStrongRef(weak);
			if (s && editing == id && !Playing(id))
				obs_source_show_preloaded_video(s);
		});
	}
	if (editTimer)
		editTimer->start();
	emit Signals() -> editingChanged();
}

void EndEdit()
{
	if (editing.empty())
		return;
	CommitEdit();
	for (auto &o : overlays)
		ClearEdit(o);
	editing.clear();
	if (editTimer)
		editTimer->stop();
	emit Signals() -> editingChanged();
}

const std::string &Editing()
{
	return editing;
}

OBSSource EditScene(Destination *dest)
{
	if (editing.empty())
		return nullptr;
	Overlay *o = OverlayFor(dest);
	return o ? o->edit : OBSSource();
}

void RebuildOverlays()
{
	BuildOverlays();
}

void Save(obs_data_t *data)
{
	CommitEdit();
	Capture();
	OBSDataArrayAutoRelease list = obs_data_array_create();
	for (auto &m : medias) {
		OBSDataAutoRelease item = obs_data_create();
		obs_data_set_string(item, "id", m->id.c_str());
		obs_data_set_string(item, "name", m->name.c_str());
		obs_data_set_int(item, "fade_in", m->fadeInMs);
		obs_data_set_int(item, "fade_out", m->fadeOutMs);
		OBSDataAutoRelease src = obs_save_source(m->source);
		obs_data_set_obj(item, "source", src);
		OBSDataArrayAutoRelease places = obs_data_array_create();
		for (auto &[key, p] : m->placements) {
			OBSDataAutoRelease pd = obs_data_create();
			obs_data_set_string(pd, "destination", key.c_str());
			SaveTransform(pd, p);
			obs_data_array_push_back(places, pd);
		}
		obs_data_set_array(item, "placements", places);
		obs_data_array_push_back(list, item);
	}
	obs_data_set_array(data, "cue_media", list);
}

void Load(obs_data_t *data)
{
	Reset();
	OBSDataArrayAutoRelease list = obs_data_get_array(data, "cue_media");
	for (size_t i = 0; i < obs_data_array_count(list); i++) {
		OBSDataAutoRelease item = obs_data_array_item(list, i);
		OBSDataAutoRelease src = obs_data_get_obj(item, "source");
		if (!src)
			continue;
		/* Créé sans démarrer (sinon le média joue dès l'ouverture du
		 * show) ; Prepare remet ensuite « redémarrer à l'activation » à
		 * non, sans relancer. */
		if (OBSDataAutoRelease st = obs_data_get_obj(src, "settings"))
			obs_data_set_bool(st, "restart_on_activate", true);
		OBSSourceAutoRelease source = obs_load_private_source(src);
		if (!source)
			continue;
		obs_source_load2(source);
		auto m = std::make_unique<Media>();
		m->id = obs_data_get_string(item, "id");
		if (m->id.empty())
			m->id = QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
		m->name = obs_data_get_string(item, "name");
		if (m->name.empty())
			m->name = obs_source_get_name(source);
		obs_data_set_default_int(item, "fade_in", DEFAULT_FADE_MS);
		obs_data_set_default_int(item, "fade_out", DEFAULT_FADE_MS);
		m->fadeInMs = int(obs_data_get_int(item, "fade_in"));
		m->fadeOutMs = int(obs_data_get_int(item, "fade_out"));
		m->source = source.Get();
		OBSDataArrayAutoRelease places = obs_data_get_array(item, "placements");
		for (size_t k = 0; k < obs_data_array_count(places); k++) {
			OBSDataAutoRelease pd = obs_data_array_item(places, k);
			m->placements[obs_data_get_string(pd, "destination")] = LoadTransform(pd);
		}
		Prepare(*m);
		medias.push_back(std::move(m));
	}
	if (!medias.empty())
		obs_log(LOG_INFO, "%zu média(s) de cue chargé(s)", medias.size());
	if (Manager::Get().Ready())
		BuildOverlays();
	emit Signals() -> changed();
}

void Reset()
{
	EndEdit();
	ClearOverlays();
	for (auto &m : medias)
		Unprepare(*m);
	medias.clear();
	if (notifier) {
		emit notifier->changed();
		emit notifier->stateChanged();
	}
}

} // namespace CueMedia
