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

#include "dest-source.hpp"
#include "destination.hpp"
#include "manager.hpp"
#include "render-helpers.hpp"
#include "text.hpp"

#include <obs.hpp>

#include <QCoreApplication>
#include <QTimer>

#include <algorithm>
#include <mutex>
#include <set>
#include <string>

namespace DestinationSource {

namespace {

struct Instance {
	obs_source_t *source = nullptr;
	std::mutex mutex;
	/* Réglages (thread de l'interface). */
	std::string key;
	bool preview = false;
	/* Résolu par le minuteur de l'interface, lu au rendu (mutex). */
	Destination *dest = nullptr;
	OBSWeakSource previewScene;
	bool loop = false;
	uint32_t width = 1920;
	uint32_t height = 1080;
};

std::mutex registryMutex;
std::set<Instance *> instances;
QTimer *timer = nullptr;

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

/* La source est-elle dans cette scène (groupes et scènes imbriquées
 * compris) ? */
bool Contains(obs_source_t *scene, const char *name)
{
	obs_scene_t *s = scene ? obs_scene_from_source(scene) : nullptr;
	return s && name && obs_scene_find_source_recursive(s, name) != nullptr;
}

void Resolve(Instance *in)
{
	Destination *d = FindByKey(in->key);
	OBSSource scene;
	bool loop = false;
	if (d) {
		OBSSource main = Manager::Get().PreviewScene();
		scene = main ? d->LinkedScene(main) : OBSSource();
		const char *name = obs_source_get_name(in->source);
		OBSSource live = d->LiveScene();
		OBSSource original = d->ProgramOriginal();
		loop = in->preview ? Contains(scene, name) : (Contains(live, name) || Contains(original, name));
	}
	std::lock_guard<std::mutex> lock(in->mutex);
	in->dest = d;
	in->previewScene = OBSGetWeakRef(scene);
	in->loop = loop;
	if (d) {
		in->width = std::max<uint32_t>(1, d->Width());
		in->height = std::max<uint32_t>(1, d->Height());
	}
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
	name = Tr("MDS.DestSourceType").toStdString();
	return name.c_str();
}

void Update(void *data, obs_data_t *settings)
{
	auto *in = static_cast<Instance *>(data);
	{
		std::lock_guard<std::mutex> lock(in->mutex);
		in->key = obs_data_get_string(settings, "destination");
		in->preview = std::string(obs_data_get_string(settings, "view")) == "preview";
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

void Defaults(obs_data_t *settings)
{
	obs_data_set_default_string(settings, "view", "program");
}

obs_properties_t *Properties(void *)
{
	obs_properties_t *props = obs_properties_create();
	const std::string destLabel = Tr("MDS.DestSourceDest").toStdString();
	obs_property_t *list = obs_properties_add_list(props, "destination", destLabel.c_str(), OBS_COMBO_TYPE_LIST,
						       OBS_COMBO_FORMAT_STRING);
	if (Manager::Get().Ready()) {
		for (Destination *d : Manager::Get().Destinations())
			obs_property_list_add_string(list, d->Name().c_str(), d->Key().c_str());
	}
	const std::string viewLabel = Tr("MDS.DestSourceView").toStdString();
	obs_property_t *view =
		obs_properties_add_list(props, "view", viewLabel.c_str(), OBS_COMBO_TYPE_LIST, OBS_COMBO_FORMAT_STRING);
	obs_property_list_add_string(view, Tr("MDS.DestSourceProgram").toUtf8().constData(), "program");
	obs_property_list_add_string(view, Tr("MDS.DestSourcePreview").toUtf8().constData(), "preview");
	return props;
}

void Render(void *data, gs_effect_t *)
{
	auto *in = static_cast<Instance *>(data);
	std::lock_guard<std::mutex> lock(in->mutex);
	const float w = float(in->width), h = float(in->height);
	Destination *d = in->dest;
	/* Sans destination, ou placée dans sa propre image : du noir. */
	if (!d || in->loop || !d->Attached()) {
		DrawSolidRect(0.0f, 0.0f, w, h, 0xFF000000);
		return;
	}
	if (!in->preview) {
		d->RenderProgram();
		return;
	}
	DrawSolidRect(0.0f, 0.0f, w, h, 0xFF000000);
	OBSSource scene = OBSGetStrongRef(in->previewScene);
	if (scene) {
		const bool previous = gs_set_linear_srgb(true);
		obs_source_video_render(scene);
		gs_set_linear_srgb(previous);
	}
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
	info.get_defaults = Defaults;
	info.get_properties = Properties;
	info.video_render = Render;
	info.icon_type = OBS_ICON_TYPE_CUSTOM;
	obs_register_source(&info);
}

void Start()
{
	if (timer)
		return;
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
}

void OnReset()
{
	std::lock_guard<std::mutex> lock(registryMutex);
	for (Instance *in : instances) {
		std::lock_guard<std::mutex> l(in->mutex);
		in->dest = nullptr;
		in->previewScene = nullptr;
	}
}

void OnDestinationRemoved(Destination *d)
{
	std::lock_guard<std::mutex> lock(registryMutex);
	for (Instance *in : instances) {
		std::lock_guard<std::mutex> l(in->mutex);
		if (in->dest == d) {
			in->dest = nullptr;
			in->previewScene = nullptr;
		}
	}
}

} // namespace DestinationSource
