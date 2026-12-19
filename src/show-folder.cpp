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

#include "show-folder.hpp"
#include "manager.hpp"
#include "show.hpp"

#include <obs.hpp>
#include <plugin-support.h>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPointer>
#include <QSaveFile>
#include <QStandardPaths>
#include <QTimer>

#include <cstring>
#include <set>
#include <vector>

namespace ShowFolder {

namespace {

/* Copie automatique active (pas pendant le chargement d'une collection). */
bool active = false;
/* Nos propres mises à jour de sources ne relancent pas la copie. */
bool adopting = false;
QString lastShowName;
std::vector<OBSWeakSource> pending;
QPointer<QTimer> debounce;
OBSSignal updateSignal;
bool signalConnected = false;

QString Normalized(const QString &path)
{
	return QDir::cleanPath(QDir::fromNativeSeparators(path));
}

bool IsInside(const QString &path, const QString &dir)
{
	const QString p = Normalized(path);
	const QString d = Normalized(dir) + "/";
	return p.startsWith(d, Qt::CaseInsensitive);
}

bool IsLocalFile(const QString &s)
{
	if (s.size() < 4)
		return false;
	const QFileInfo info(s);
	return info.isAbsolute() && info.isFile();
}

/* Copie du fichier dans le dossier : même nom ; s'il existe déjà avec une
 * autre taille, « nom (2).ext »… Renvoie le chemin dans le dossier (vide si
 * la copie échoue). */
QString CopyInto(const QString &dir, const QString &source)
{
	const QFileInfo src(source);
	QDir().mkpath(dir);
	QString target = dir + "/" + src.fileName();
	for (int n = 2; QFileInfo::exists(target); n++) {
		if (QFileInfo(target).size() == src.size())
			return Normalized(target);
		target = QString("%1/%2 (%3)%4")
				 .arg(dir)
				 .arg(src.completeBaseName())
				 .arg(n)
				 .arg(src.suffix().isEmpty() ? QString() : "." + src.suffix());
	}
	if (!QFile::copy(source, target)) {
		obs_log(LOG_WARNING, "show folder: could not copy %s", source.toUtf8().constData());
		return QString();
	}
	obs_log(LOG_INFO, "show folder: %s copied into the show folder", src.fileName().toUtf8().constData());
	return Normalized(target);
}

/* Chemins de fichiers locaux des réglages (objets et listes compris), copiés
 * dans le dossier ; true si un chemin a changé. */
bool AdoptData(obs_data_t *data, const QString &media)
{
	bool changed = false;
	for (obs_data_item_t *item = obs_data_first(data); item; obs_data_item_next(&item)) {
		switch (obs_data_item_gettype(item)) {
		case OBS_DATA_STRING: {
			const QString value = QString::fromUtf8(obs_data_item_get_string(item));
			if (!IsLocalFile(value) || IsInside(value, media))
				break;
			const QString copied = CopyInto(media, value);
			if (!copied.isEmpty()) {
				obs_data_item_set_string(&item, copied.toUtf8().constData());
				changed = true;
			}
			break;
		}
		case OBS_DATA_OBJECT: {
			OBSDataAutoRelease obj = obs_data_item_get_obj(item);
			if (obj && AdoptData(obj, media))
				changed = true;
			break;
		}
		case OBS_DATA_ARRAY: {
			OBSDataArrayAutoRelease array = obs_data_item_get_array(item);
			for (size_t i = 0, n = obs_data_array_count(array); i < n; i++) {
				OBSDataAutoRelease obj = obs_data_array_item(array, i);
				if (obj && AdoptData(obj, media))
					changed = true;
			}
			break;
		}
		default:
			break;
		}
	}
	return changed;
}

void CollectData(obs_data_t *data, std::set<QString> &paths)
{
	for (obs_data_item_t *item = obs_data_first(data); item; obs_data_item_next(&item)) {
		switch (obs_data_item_gettype(item)) {
		case OBS_DATA_STRING: {
			const char *s = obs_data_item_get_string(item);
			if (s && *s)
				paths.insert(Normalized(QString::fromUtf8(s)).toLower());
			break;
		}
		case OBS_DATA_OBJECT: {
			OBSDataAutoRelease obj = obs_data_item_get_obj(item);
			if (obj)
				CollectData(obj, paths);
			break;
		}
		case OBS_DATA_ARRAY: {
			OBSDataArrayAutoRelease array = obs_data_item_get_array(item);
			for (size_t i = 0, n = obs_data_array_count(array); i < n; i++) {
				OBSDataAutoRelease obj = obs_data_array_item(array, i);
				if (obj)
					CollectData(obj, paths);
			}
			break;
		}
		default:
			break;
		}
	}
}

/* Une page web locale dépend souvent de fichiers voisins : on ne la
 * déplace pas. */
bool Skipped(obs_source_t *source)
{
	const char *id = obs_source_get_unversioned_id(source);
	return !id || strcmp(id, "browser_source") == 0;
}

void AdoptOne(obs_source_t *source, const QString &media)
{
	if (!source || Skipped(source))
		return;
	OBSDataAutoRelease settings = obs_source_get_settings(source);
	if (!settings)
		return;
	/* Copie profonde : la source ne change qu'avec obs_source_update. */
	OBSDataAutoRelease copy = obs_data_create_from_json(obs_data_get_json(settings));
	if (copy && AdoptData(copy, media)) {
		adopting = true;
		obs_source_update(source, copy);
		adopting = false;
	}
}

void AdoptWithFilters(obs_source_t *source, const QString &media)
{
	AdoptOne(source, media);
	obs_source_enum_filters(
		source,
		[](obs_source_t *, obs_source_t *filter, void *param) {
			AdoptOne(filter, *static_cast<const QString *>(param));
		},
		const_cast<QString *>(&media));
}

void ProcessPending()
{
	if (!active || pending.empty())
		return;
	std::vector<OBSWeakSource> list;
	list.swap(pending);
	const QString media = MediaDir();
	QApplication::setOverrideCursor(Qt::WaitCursor);
	for (const OBSWeakSource &weak : list) {
		OBSSource source = OBSGetStrongRef(weak);
		if (source)
			AdoptOne(source, media);
	}
	QApplication::restoreOverrideCursor();
}

/* Réglages d'une source changés (fenêtre de propriétés d'OBS, ajout d'un
 * fichier) : copie un peu plus tard, sur le thread de l'interface. */
void SourceUpdated(void *, calldata_t *data)
{
	if (adopting || !active)
		return;
	obs_source_t *source = static_cast<obs_source_t *>(calldata_ptr(data, "source"));
	if (!source || obs_source_is_scene(source) || Skipped(source))
		return;
	OBSWeakSource weak = OBSGetWeakRef(source);
	QMetaObject::invokeMethod(qApp, [weak]() {
		if (!active)
			return;
		pending.push_back(weak);
		if (!debounce) {
			debounce = new QTimer(qApp);
			debounce->setSingleShot(true);
			debounce->setInterval(1000);
			QObject::connect(debounce, &QTimer::timeout, qApp, ProcessPending);
		}
		debounce->start();
	});
}

void Activate()
{
	active = false;
	lastShowName = Show::CurrentName();
	/* Laisse OBS et le plugin finir de charger la collection. */
	QTimer::singleShot(2000, qApp, []() { active = true; });
}

/* Chemins qui pointent dans l'ancien dossier du show : vers le nouveau. */
bool RewriteData(obs_data_t *data, const QString &from, const QString &to)
{
	bool changed = false;
	for (obs_data_item_t *item = obs_data_first(data); item; obs_data_item_next(&item)) {
		switch (obs_data_item_gettype(item)) {
		case OBS_DATA_STRING: {
			const QString value = Normalized(QString::fromUtf8(obs_data_item_get_string(item)));
			if (IsInside(value, from)) {
				const QString moved = to + value.mid(Normalized(from).size());
				obs_data_item_set_string(&item, moved.toUtf8().constData());
				changed = true;
			}
			break;
		}
		case OBS_DATA_OBJECT: {
			OBSDataAutoRelease obj = obs_data_item_get_obj(item);
			if (obj && RewriteData(obj, from, to))
				changed = true;
			break;
		}
		case OBS_DATA_ARRAY: {
			OBSDataArrayAutoRelease array = obs_data_item_get_array(item);
			for (size_t i = 0, n = obs_data_array_count(array); i < n; i++) {
				OBSDataAutoRelease obj = obs_data_array_item(array, i);
				if (obj && RewriteData(obj, from, to))
					changed = true;
			}
			break;
		}
		default:
			break;
		}
	}
	return changed;
}

void RenameFolder(const QString &oldName, const QString &newName)
{
	const QString from = BaseDir() + "/" + SafeName(oldName);
	const QString to = BaseDir() + "/" + SafeName(newName);
	if (from == to || !QFileInfo(from).isDir() || QFileInfo::exists(to))
		return;
	if (!QDir().rename(from, to)) {
		obs_log(LOG_WARNING, "show folder: could not rename %s", from.toUtf8().constData());
		return;
	}
	struct Ctx {
		QString from, to;
	} ctx{from, to};
	auto rewrite = [](void *param, obs_source_t *source) {
		auto *c = static_cast<Ctx *>(param);
		OBSDataAutoRelease settings = obs_source_get_settings(source);
		OBSDataAutoRelease copy = settings ? obs_data_create_from_json(obs_data_get_json(settings)) : nullptr;
		if (copy && RewriteData(copy, c->from, c->to)) {
			adopting = true;
			obs_source_update(source, copy);
			adopting = false;
		}
		return true;
	};
	obs_enum_sources(rewrite, &ctx);
	obs_log(LOG_INFO, "show folder renamed to %s", to.toUtf8().constData());
}

} // namespace

QString SafeName(const QString &name)
{
	static const QString bad = "\\/:*?\"<>|";
	QString result = name;
	for (QChar &c : result) {
		if (bad.contains(c) || c.unicode() < 32)
			c = '_';
	}
	result = result.trimmed();
	while (result.endsWith('.'))
		result.chop(1);
	return result.isEmpty() ? QStringLiteral("Show") : result;
}

QString BaseDir()
{
	QString docs = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
	if (docs.isEmpty())
		docs = QDir::homePath();
	const QString dir = Normalized(docs + "/Multidestination Studio");
	QDir().mkpath(dir);
	return dir;
}

QString CurrentDir()
{
	const QString dir = BaseDir() + "/" + SafeName(Show::CurrentName());
	QDir().mkpath(dir);
	return dir;
}

QString MediaDir()
{
	const QString dir = CurrentDir() + "/Media";
	QDir().mkpath(dir);
	return dir;
}

void AdoptSource(obs_source_t *source)
{
	if (!source)
		return;
	QApplication::setOverrideCursor(Qt::WaitCursor);
	AdoptWithFilters(source, MediaDir());
	QApplication::restoreOverrideCursor();
}

void AdoptAll()
{
	const QString media = MediaDir();
	QApplication::setOverrideCursor(Qt::WaitCursor);
	obs_enum_sources(
		[](void *param, obs_source_t *source) {
			AdoptWithFilters(source, *static_cast<const QString *>(param));
			return true;
		},
		const_cast<QString *>(&media));
	struct obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);
	for (size_t i = 0; i < transitions.sources.num; i++)
		AdoptOne(transitions.sources.array[i], media);
	obs_frontend_source_list_free(&transitions);
	QApplication::restoreOverrideCursor();
}

void CleanUnused()
{
	const QString media = MediaDir();
	std::set<QString> used;
	auto collect = [](void *param, obs_source_t *source) {
		auto *set = static_cast<std::set<QString> *>(param);
		OBSDataAutoRelease settings = obs_source_get_settings(source);
		if (settings)
			CollectData(settings, *set);
		obs_source_enum_filters(
			source,
			[](obs_source_t *, obs_source_t *filter, void *p) {
				OBSDataAutoRelease fs = obs_source_get_settings(filter);
				if (fs)
					CollectData(fs, *static_cast<std::set<QString> *>(p));
			},
			param);
		return true;
	};
	obs_enum_sources(collect, &used);
	/* Transitions (vidéo d'un stinger…). */
	struct obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);
	for (size_t i = 0; i < transitions.sources.num; i++)
		collect(&used, transitions.sources.array[i]);
	obs_frontend_source_list_free(&transitions);

	for (const QFileInfo &info : QDir(media).entryInfoList(QDir::Files)) {
		if (used.count(Normalized(info.absoluteFilePath()).toLower()))
			continue;
		if (QFile::remove(info.absoluteFilePath()))
			obs_log(LOG_INFO, "show folder: unused media %s removed", info.fileName().toUtf8().constData());
	}
}

void WriteSnapshot(const QString &collectionFile)
{
	WriteSnapshotTo(collectionFile, CurrentDir() + "/show.json");
}

void WriteSnapshotTo(const QString &collectionFile, const QString &outFile)
{
	QFile in(collectionFile);
	if (collectionFile.isEmpty() || !in.open(QIODevice::ReadOnly))
		return;
	const QJsonDocument doc = QJsonDocument::fromJson(in.readAll());
	if (!doc.isObject())
		return;
	/* Chemins du dossier du show rendus relatifs (« ./Media/… »). */
	const QString dir = CurrentDir();
	QByteArray json = QJsonDocument(doc.object()).toJson(QJsonDocument::Indented);
	json.replace(Normalized(dir).toUtf8() + "/", QByteArray("./"));

	QJsonObject root;
	root["format"] = "mds-show";
	root["version"] = 1;
	root["name"] = Show::CurrentName();
	root["collection"] = QJsonDocument::fromJson(json).object();

	QSaveFile out(outFile);
	if (out.open(QIODevice::WriteOnly)) {
		out.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
		out.commit();
	}
}

void OnFrontendEvent(enum obs_frontend_event event)
{
	switch (event) {
	case OBS_FRONTEND_EVENT_FINISHED_LOADING:
		if (!signalConnected) {
			updateSignal.Connect(obs_get_signal_handler(), "source_update", SourceUpdated, nullptr);
			signalConnected = true;
		}
		Activate();
		break;
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGING:
		active = false;
		pending.clear();
		break;
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:
		Activate();
		break;
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_RENAMED: {
		const QString name = Show::CurrentName();
		if (!lastShowName.isEmpty() && name != lastShowName)
			RenameFolder(lastShowName, name);
		lastShowName = name;
		break;
	}
	case OBS_FRONTEND_EVENT_EXIT:
		Shutdown();
		break;
	default:
		break;
	}
}

void Shutdown()
{
	active = false;
	pending.clear();
	updateSignal.Disconnect();
	signalConnected = false;
}

} // namespace ShowFolder
