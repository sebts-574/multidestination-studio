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

#include "audio-cover.hpp"
#include "text.hpp"

#include <obs.hpp>

#include <QFileInfo>
#include <QStringList>
#include <QTimer>

#include <cstring>
#include <string>
#include <vector>

namespace AudioCover {

namespace {

constexpr const char *KEY_SHOW = "mds_show_image";
constexpr const char *KEY_POSED = "mds_cover_filter";

constexpr const char *FILTER_ID = "mds_hide_cover_filter";
QTimer *timer = nullptr;

const char *FilterName(void *)
{
	static std::string name;
	name = Tr("MDS.HideCoverFilter").toStdString();
	return name.c_str();
}

void *FilterCreate(obs_data_t *, obs_source_t *source)
{
	return source;
}

void FilterDestroy(void *) {}

/* Rien n'est dessiné : ni la pochette ni aucune image. */
void FilterRender(void *, gs_effect_t *) {}

obs_source_t *FindFilter(obs_source_t *source)
{
	obs_source_t *found = nullptr;
	obs_source_enum_filters(
		source,
		[](obs_source_t *, obs_source_t *filter, void *param) {
			if (strcmp(obs_source_get_unversioned_id(filter), FILTER_ID) == 0)
				*static_cast<obs_source_t **>(param) = filter;
		},
		&found);
	return found;
}

/* Réglages privés de la source : KEY_SHOW = choix fait à la main (absent :
 * automatique), KEY_POSED = le filtre a été posé par le plugin. */

void SyncOne(obs_source_t *s)
{
	obs_source_t *filter = FindFilter(s);
	OBSDataAutoRelease priv = obs_source_get_private_settings(s);
	const bool hide = !ShowsImage(s);
	if (hide && !filter) {
		if (obs_data_get_bool(priv, KEY_POSED)) {
			/* Filtre supprimé à la main : l'image est voulue. */
			obs_data_set_bool(priv, KEY_SHOW, true);
			obs_data_set_bool(priv, KEY_POSED, false);
			return;
		}
		OBSSourceAutoRelease f =
			obs_source_create_private(FILTER_ID, Tr("MDS.HideCoverFilter").toUtf8().constData(), nullptr);
		if (f) {
			obs_source_filter_add(s, f);
			obs_data_set_bool(priv, KEY_POSED, true);
		}
	} else if (!hide && filter) {
		obs_source_filter_remove(s, filter);
		obs_data_set_bool(priv, KEY_POSED, false);
	} else if (hide && filter) {
		obs_data_set_bool(priv, KEY_POSED, true);
	}
}

void Sync()
{
	std::vector<OBSSource> media;
	obs_enum_sources(
		[](void *param, obs_source_t *s) {
			if (strcmp(obs_source_get_unversioned_id(s), "ffmpeg_source") == 0)
				static_cast<std::vector<OBSSource> *>(param)->emplace_back(s);
			return true;
		},
		&media);
	for (const OBSSource &s : media)
		SyncOne(s);
}

} // namespace

bool IsAudioFile(obs_source_t *source)
{
	if (!source || strcmp(obs_source_get_unversioned_id(source), "ffmpeg_source") != 0)
		return false;
	OBSDataAutoRelease settings = obs_source_get_settings(source);
	if (!obs_data_get_bool(settings, "is_local_file"))
		return false;
	const QString path = QString::fromUtf8(obs_data_get_string(settings, "local_file"));
	static const QStringList audio = {"mp3", "wav",  "wave", "aac", "m4a",  "flac", "ogg",  "oga", "opus",
					  "aif", "aiff", "aifc", "wma", "alac", "ac3",  "eac3", "mka", "caf"};
	return audio.contains(QFileInfo(path).suffix().toLower());
}

bool HasImageOption(obs_source_t *source)
{
	return source && strcmp(obs_source_get_unversioned_id(source), "ffmpeg_source") == 0;
}

bool ShowsImage(obs_source_t *source)
{
	if (!HasImageOption(source))
		return true;
	OBSDataAutoRelease priv = obs_source_get_private_settings(source);
	if (obs_data_has_user_value(priv, KEY_SHOW))
		return obs_data_get_bool(priv, KEY_SHOW);
	return !IsAudioFile(source);
}

void SetShowsImage(obs_source_t *source, bool show)
{
	if (!HasImageOption(source))
		return;
	OBSDataAutoRelease priv = obs_source_get_private_settings(source);
	obs_data_set_bool(priv, KEY_SHOW, show);
	SyncOne(source);
}

void Register()
{
	struct obs_source_info info = {};
	info.id = FILTER_ID;
	info.type = OBS_SOURCE_TYPE_FILTER;
	/* Absent de la liste « Ajouter un filtre » : posé par le plugin. */
	info.output_flags = OBS_SOURCE_VIDEO | OBS_SOURCE_CAP_DISABLED;
	info.get_name = FilterName;
	info.create = FilterCreate;
	info.destroy = FilterDestroy;
	info.video_render = FilterRender;
	obs_register_source(&info);
}

void Start()
{
	if (timer)
		return;
	timer = new QTimer();
	timer->setInterval(1000);
	QObject::connect(timer, &QTimer::timeout, []() { Sync(); });
	timer->start();
	Sync();
}

void Stop()
{
	delete timer;
	timer = nullptr;
}

} // namespace AudioCover
