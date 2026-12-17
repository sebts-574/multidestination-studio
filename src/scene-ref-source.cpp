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

#include "scene-ref-source.hpp"
#include "destination.hpp"
#include "manager.hpp"
#include "render-helpers.hpp"
#include "text.hpp"

#include <obs.hpp>

#include <QCoreApplication>
#include <QTimer>

#include <algorithm>
#include <cstring>
#include <cmath>
#include <mutex>
#include <set>
#include <string>

namespace SceneRefSource {

namespace {

struct Instance {
	obs_source_t *source = nullptr;
	std::mutex mutex;
	std::string sceneUuid;
	std::string key;
	Destination *dest = nullptr;
	OBSWeakSource child; /* version de la scène dans la destination */
	uint32_t width = 1920;
	uint32_t height = 1080;
};

std::mutex registryMutex;
std::set<Instance *> instances;
QTimer *timer = nullptr;

/* Texte de l'encart : source texte privée partagée. */
std::mutex labelMutex;
OBSSource label;

void EnsureLabel()
{
	{
		std::lock_guard<std::mutex> lock(labelMutex);
		if (label)
			return;
	}
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_string(settings, "text", Tr("MDS.NotInDestBadge").toUtf8().constData());
	OBSDataAutoRelease font = obs_data_create();
	obs_data_set_string(font, "face", "Arial");
	obs_data_set_string(font, "style", "Bold");
	obs_data_set_int(font, "size", 96);
	obs_data_set_int(font, "flags", 1);
	obs_data_set_obj(settings, "font", font);
	obs_data_set_int(settings, "color1", 0xFF4848E0);
	obs_data_set_int(settings, "color2", 0xFF4848E0);
	obs_data_set_bool(settings, "antialiasing", true);
	OBSSourceAutoRelease src =
		obs_source_create_private("text_ft2_source_v2", "multidestination-not-in-destination", settings);
	std::lock_guard<std::mutex> lock(labelMutex);
	label = src.Get();
}

/* Même encart que les aperçus : gris hachuré, cadre et texte rouges. */
void DrawAbsent(float w, float h)
{
	DrawSolidRect(0.0f, 0.0f, w, h, 0xFF202226);
	const float diag = std::sqrt(w * w + h * h);
	const float stripe = std::max(w, h) / 48.0f;
	gs_matrix_push();
	gs_matrix_translate3f(w * 0.5f, h * 0.5f, 0.0f);
	gs_matrix_rotaa4f(0.0f, 0.0f, 1.0f, RAD(45.0f));
	for (float x = -diag; x < diag; x += stripe * 3.0f)
		DrawSolidRect(x, -diag, stripe, diag * 2.0f, 0xFF3A3D45);
	gs_matrix_pop();
	OBSSource text;
	{
		std::lock_guard<std::mutex> lock(labelMutex);
		text = label;
	}
	const uint32_t lw = text ? obs_source_get_width(text) : 0;
	const uint32_t lh = text ? obs_source_get_height(text) : 0;
	if (lw > 0 && lh > 0) {
		const float scale = std::min(w * 0.7f / float(lw), h * 0.14f / float(lh));
		gs_matrix_push();
		gs_matrix_translate3f((w - float(lw) * scale) * 0.5f, (h - float(lh) * scale) * 0.5f, 0.0f);
		gs_matrix_scale3f(scale, scale, 1.0f);
		obs_source_video_render(text);
		gs_matrix_pop();
	}
	const float t = std::max(w, h) / 110.0f;
	DrawOutline(t, t, w - 2.0f * t, h - 2.0f * t, t, 0xFF8E2A2A);
}

Destination *FindByKey(const std::string &key)
{
	if (key.empty() || !Manager::Get().Ready())
		return nullptr;
	for (Destination *d : Manager::Get().Destinations()) {
		if (d->Key() == key && d->Attached())
			return d;
	}
	return nullptr;
}

void Resolve(Instance *in)
{
	Destination *d = FindByKey(in->key);
	OBSSource next;
	if (d && !in->sceneUuid.empty()) {
		OBSSourceAutoRelease main = obs_get_source_by_uuid(in->sceneUuid.c_str());
		if (main)
			next = d->IsMain() ? OBSSource(main.Get()) : d->LinkedScene(main);
	}
	OBSSource previous;
	{
		std::lock_guard<std::mutex> lock(in->mutex);
		previous = OBSGetStrongRef(in->child);
		in->dest = d;
		if (d) {
			in->width = std::max<uint32_t>(1, d->Width());
			in->height = std::max<uint32_t>(1, d->Height());
		}
	}
	if (previous.Get() == next.Get())
		return;
	/* Activation transmise à la scène affichée (médias, etc.) ; refusée
	 * par OBS si elle créerait une boucle. */
	if (previous)
		obs_source_remove_active_child(in->source, previous);
	bool ok = !next || obs_source_add_active_child(in->source, next);
	std::lock_guard<std::mutex> lock(in->mutex);
	in->child = ok ? OBSGetWeakRef(next) : OBSWeakSource();
}

void ResolveAll()
{
	std::lock_guard<std::mutex> lock(registryMutex);
	for (Instance *in : instances)
		Resolve(in);
}

const char *GetName(void *)
{
	static std::string name;
	name = Tr("MDS.SceneRefType").toStdString();
	return name.c_str();
}

void Update(void *data, obs_data_t *settings)
{
	auto *in = static_cast<Instance *>(data);
	{
		std::lock_guard<std::mutex> lock(in->mutex);
		in->sceneUuid = obs_data_get_string(settings, "scene");
		in->key = obs_data_get_string(settings, "destination");
	}
	QMetaObject::invokeMethod(
		qApp,
		[in]() {
			std::lock_guard<std::mutex> lock(registryMutex);
			if (instances.count(in))
				Resolve(in);
		},
		Qt::QueuedConnection);
}

void *Create(obs_data_t *settings, obs_source_t *source)
{
	auto *in = new Instance;
	in->source = source;
	{
		std::lock_guard<std::mutex> lock(registryMutex);
		instances.insert(in);
	}
	Update(in, settings);
	return in;
}

void Destroy(void *data)
{
	auto *in = static_cast<Instance *>(data);
	{
		std::lock_guard<std::mutex> lock(registryMutex);
		instances.erase(in);
	}
	delete in;
}

uint32_t Width(void *data)
{
	auto *in = static_cast<Instance *>(data);
	std::lock_guard<std::mutex> lock(in->mutex);
	return in->width;
}

uint32_t Height(void *data)
{
	auto *in = static_cast<Instance *>(data);
	std::lock_guard<std::mutex> lock(in->mutex);
	return in->height;
}

obs_properties_t *Properties(void *)
{
	obs_properties_t *props = obs_properties_create();
	const std::string sceneLabel = Tr("MDS.SceneRefScene").toStdString();
	obs_property_t *scenes = obs_properties_add_list(props, "scene", sceneLabel.c_str(), OBS_COMBO_TYPE_LIST,
							 OBS_COMBO_FORMAT_STRING);
	for (const OBSSource &s : Manager::MainScenes())
		obs_property_list_add_string(scenes, obs_source_get_name(s), obs_source_get_uuid(s));
	const std::string destLabel = Tr("MDS.DestSourceDest").toStdString();
	obs_property_t *dests = obs_properties_add_list(props, "destination", destLabel.c_str(), OBS_COMBO_TYPE_LIST,
							OBS_COMBO_FORMAT_STRING);
	if (Manager::Get().Ready()) {
		for (Destination *d : Manager::Get().Destinations())
			obs_property_list_add_string(dests, d->Name().c_str(), d->Key().c_str());
	}
	return props;
}

/* Garde contre une scène qui s'afficherait elle-même (boucle). */
thread_local int depth = 0;

void Render(void *data, gs_effect_t *)
{
	auto *in = static_cast<Instance *>(data);
	OBSSource child;
	float w, h;
	{
		std::lock_guard<std::mutex> lock(in->mutex);
		child = OBSGetStrongRef(in->child);
		w = float(in->width);
		h = float(in->height);
	}
	if (!child) {
		DrawAbsent(w, h);
		return;
	}
	if (depth > 4)
		return;
	depth++;
	obs_source_video_render(child);
	depth--;
}

void EnumActive(void *data, obs_source_enum_proc_t cb, void *param)
{
	auto *in = static_cast<Instance *>(data);
	OBSSource child;
	{
		std::lock_guard<std::mutex> lock(in->mutex);
		child = OBSGetStrongRef(in->child);
	}
	if (child)
		cb(in->source, child, param);
}

} // namespace

void Register()
{
	struct obs_source_info info = {};
	info.id = ID;
	info.type = OBS_SOURCE_TYPE_INPUT;
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CUSTOM_DRAW;
	info.get_name = GetName;
	info.create = Create;
	info.destroy = Destroy;
	info.update = Update;
	info.get_width = Width;
	info.get_height = Height;
	info.get_properties = Properties;
	info.video_render = Render;
	info.enum_active_sources = EnumActive;
	info.icon_type = OBS_ICON_TYPE_CUSTOM;
	obs_register_source(&info);
}

void Start()
{
	if (timer)
		return;
	EnsureLabel();
	timer = new QTimer();
	timer->setInterval(250);
	QObject::connect(timer, &QTimer::timeout, []() { ResolveAll(); });
	timer->start();
}

void Stop()
{
	delete timer;
	timer = nullptr;
	OnReset();
	std::lock_guard<std::mutex> lock(labelMutex);
	label = nullptr;
}

void OnReset()
{
	std::lock_guard<std::mutex> lock(registryMutex);
	for (Instance *in : instances) {
		std::lock_guard<std::mutex> l(in->mutex);
		in->dest = nullptr;
	}
}

void OnDestinationRemoved(Destination *d)
{
	std::lock_guard<std::mutex> lock(registryMutex);
	for (Instance *in : instances) {
		std::lock_guard<std::mutex> l(in->mutex);
		if (in->dest == d) {
			in->dest = nullptr;
			in->child = nullptr;
		}
	}
}

OBSSource For(obs_source_t *mainScene, Destination *d)
{
	if (!mainScene || !d)
		return OBSSource();
	const std::string uuid = obs_source_get_uuid(mainScene);
	const std::string key = d->Key();
	/* Déjà créée pour cette scène et cette destination : la même. */
	struct Find {
		std::string uuid, key;
		OBSSource found;
	} find{uuid, key, OBSSource()};
	obs_enum_sources(
		[](void *param, obs_source_t *s) {
			auto *f = static_cast<Find *>(param);
			if (strcmp(obs_source_get_unversioned_id(s), ID) != 0)
				return true;
			OBSDataAutoRelease st = obs_source_get_settings(s);
			if (f->uuid == obs_data_get_string(st, "scene") &&
			    f->key == obs_data_get_string(st, "destination")) {
				f->found = s;
				return false;
			}
			return true;
		},
		&find);
	if (find.found)
		return find.found;
	OBSDataAutoRelease settings = obs_data_create();
	obs_data_set_string(settings, "scene", uuid.c_str());
	obs_data_set_string(settings, "destination", key.c_str());
	std::string base = std::string(obs_source_get_name(mainScene)) + " — " + d->Name();
	std::string name = base;
	for (int n = 2;; n++) {
		OBSSourceAutoRelease existing = obs_get_source_by_name(name.c_str());
		if (!existing)
			break;
		name = base + " (" + std::to_string(n) + ")";
	}
	OBSSourceAutoRelease created = obs_source_create(ID, name.c_str(), settings, nullptr);
	return OBSSource(created.Get());
}

} // namespace SceneRefSource
