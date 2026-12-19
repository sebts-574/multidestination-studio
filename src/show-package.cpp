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

#include "show-package.hpp"
#include "show-folder.hpp"
#include "show.hpp"
#include "destination.hpp"
#include "manager.hpp"
#include "text.hpp"
#include "theme.hpp"

#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <QApplication>
#include <QDesktopServices>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QInputDialog>
#include <QMetaObject>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QUrl>
#include <QUuid>
#include <QtEndian>

#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include <thread>

namespace ShowPackage {

namespace {

/* .mdsshow : "MDSSHOW1", longueur de l'en-tête JSON (64 bits,
 * petit-boutiste), l'en-tête (nom du show, collection, liste des médias),
 * puis le contenu des médias à la suite, dans l'ordre de la liste. */
constexpr const char *MAGIC = "MDSSHOW1";

void CollectFiles(const QJsonValue &value, QStringList &files)
{
	if (value.isString()) {
		const QString s = value.toString();
		if (s.size() > 3 && !files.contains(s)) {
			const QFileInfo info(s);
			if (info.isAbsolute() && info.isFile())
				files << s;
		}
	} else if (value.isArray()) {
		for (const QJsonValue v : value.toArray())
			CollectFiles(v, files);
	} else if (value.isObject()) {
		const QJsonObject o = value.toObject();
		for (auto it = o.begin(); it != o.end(); ++it)
			CollectFiles(it.value(), files);
	}
}

/* Chaînes remplacées : exactes (paths) ou « ./… » relatives à un dossier. */
QJsonValue Rewrite(const QJsonValue &value, const std::map<QString, QString> &paths, const QString &relativeBase)
{
	if (value.isString()) {
		const QString s = value.toString();
		auto it = paths.find(s);
		if (it != paths.end())
			return it->second;
		if (!relativeBase.isEmpty() && s.startsWith("./"))
			return relativeBase + "/" + s.mid(2);
		return value;
	}
	if (value.isArray()) {
		QJsonArray a;
		for (const QJsonValue v : value.toArray())
			a.append(Rewrite(v, paths, relativeBase));
		return a;
	}
	if (value.isObject()) {
		QJsonObject o = value.toObject();
		for (auto it = o.begin(); it != o.end(); ++it)
			it.value() = Rewrite(it.value(), paths, relativeBase);
		return o;
	}
	return value;
}

QString UniqueShowName(const QString &wanted)
{
	const QStringList existing = Show::Names();
	const QString base = wanted.trimmed().isEmpty() ? QStringLiteral("Show") : wanted.trimmed();
	QString name = base;
	for (int n = 2; existing.contains(name, Qt::CaseInsensitive); n++)
		name = QString("%1 (%2)").arg(base).arg(n);
	return name;
}

/* Le show en cours est enregistré avant d'en charger un autre. */
bool SaveCurrentFirst(QWidget *parent, const QString &title)
{
	if (!Show::IsDirty())
		return true;
	QMessageBox save(parent);
	Theme::Apply(&save);
	save.setIcon(QMessageBox::Question);
	save.setWindowTitle(title);
	save.setText(Tr("MDS.SimSaveFirst").arg(Show::CurrentName()));
	QPushButton *yes = save.addButton(Tr("MDS.ShowSaveButton"), QMessageBox::AcceptRole);
	save.addButton(Tr("MDS.Cancel"), QMessageBox::RejectRole);
	save.exec();
	if (save.clickedButton() != yes)
		return false;
	Show::Save();
	return true;
}

/* Nouvelle collection de scènes au contenu donné, puis chargée. OBS crée la
 * collection (vide) et la charge : on revient à l'ancienne (OBS enregistre
 * la nouvelle, vide), on remplace son fichier, puis on la charge. */
bool CreateShow(QJsonObject collection, const QString &name)
{
	const QString previous = Show::CurrentName();
	if (!obs_frontend_add_scene_collection(name.toUtf8().constData()))
		return false;
	obs_frontend_set_current_scene_collection(previous.toUtf8().constData());
	const QString file = Show::FilePath(name);
	collection["name"] = name;
	QSaveFile f(file);
	if (file.isEmpty() || !f.open(QIODevice::WriteOnly) || f.write(QJsonDocument(collection).toJson()) <= 0 ||
	    !f.commit())
		return false;
	obs_frontend_set_current_scene_collection(name.toUtf8().constData());
	return true;
}

bool CopyFile(const QString &from, const QString &to)
{
	if (QFileInfo(from).canonicalFilePath() == QFileInfo(to).canonicalFilePath() && QFileInfo::exists(to))
		return true;
	QFile::remove(to);
	return QFile::copy(from, to);
}

/* Écrit un paquet : magic (8 octets), longueur de l'en-tête JSON, l'en-tête
 * (complété par la liste des médias), puis le contenu des médias. */
bool WritePackage(const QString &path, const char *magic, QJsonObject header, const QStringList &files, qint64 &total)
{
	QJsonArray media;
	total = 0;
	for (int i = 0; i < files.size(); i++) {
		const QFileInfo info(files[i]);
		QJsonObject m;
		m["path"] = files[i];
		m["file"] = QString("%1_%2").arg(i + 1, 3, 10, QChar('0')).arg(info.fileName());
		m["size"] = double(info.size());
		total += info.size();
		media.append(m);
	}
	header["media"] = media;

	QSaveFile out(path);
	bool ok = out.open(QIODevice::WriteOnly);
	if (ok) {
		const QByteArray json = QJsonDocument(header).toJson(QJsonDocument::Compact);
		const quint64 length = qToLittleEndian<quint64>(quint64(json.size()));
		ok = out.write(magic, 8) == 8 &&
		     out.write(reinterpret_cast<const char *>(&length), sizeof(length)) == qint64(sizeof(length)) &&
		     out.write(json) == json.size();
		for (int i = 0; ok && i < files.size(); i++) {
			QFile in(files[i]);
			ok = in.open(QIODevice::ReadOnly);
			qint64 copied = 0;
			QByteArray buffer;
			while (ok && !(buffer = in.read(4 << 20)).isEmpty()) {
				ok = out.write(buffer) == buffer.size();
				copied += buffer.size();
			}
			ok = ok && copied == QFileInfo(files[i]).size();
		}
		ok = ok && out.commit();
	}
	return ok;
}

/* Lit l'en-tête d'un paquet ; in est ensuite placé au début des médias. */
bool ReadHeader(QFile &in, const char *magic, const char *format, QJsonObject &header)
{
	if (!in.isOpen() && !in.open(QIODevice::ReadOnly))
		return false;
	if (in.read(8) != QByteArray(magic, 8))
		return false;
	quint64 length = 0;
	if (in.read(reinterpret_cast<char *>(&length), sizeof(length)) != qint64(sizeof(length)))
		return false;
	length = qFromLittleEndian<quint64>(length);
	if (length == 0 || length >= (512ull << 20))
		return false;
	const QJsonDocument doc = QJsonDocument::fromJson(in.read(qint64(length)));
	if (!doc.isObject() || doc.object()["format"].toString() != format)
		return false;
	header = doc.object();
	return true;
}

/* Extrait les médias d'un paquet (in placé au début des médias) dans
 * mediaDir ; paths reçoit ancien chemin -> nouveau chemin. */
bool ExtractMedia(QFile &in, const QJsonArray &media, const QString &mediaDir, std::map<QString, QString> &paths)
{
	QDir().mkpath(mediaDir);
	for (const QJsonValue v : media) {
		const QJsonObject m = v.toObject();
		qint64 left = qint64(m["size"].toDouble());
		/* Nom d'origine dans le dossier du show (le préfixe numéroté
		 * n'est qu'un nom unique dans le fichier). */
		QString fileName = ShowFolder::SafeName(QFileInfo(m["path"].toString()).fileName());
		QString target = mediaDir + "/" + fileName;
		for (int n = 2; QFileInfo::exists(target); n++)
			target = QString("%1/%2 (%3).%4")
					 .arg(mediaDir)
					 .arg(QFileInfo(fileName).completeBaseName())
					 .arg(n)
					 .arg(QFileInfo(fileName).suffix());
		QSaveFile out(target);
		bool ok = out.open(QIODevice::WriteOnly);
		while (ok && left > 0) {
			const QByteArray chunk = in.read(std::min<qint64>(left, 4 << 20));
			ok = !chunk.isEmpty() && out.write(chunk) == chunk.size();
			left -= chunk.size();
		}
		if (!ok || !out.commit())
			return false;
		paths[m["path"].toString()] = QDir::fromNativeSeparators(target);
	}
	return true;
}

} // namespace

bool WriteAutosave(const char *collectionFile, const char *showName, const char *path, bool withMedia,
		   std::string *mediaKey, void (*done)(bool ok))
{
	QFile f(QString::fromUtf8(collectionFile));
	const QJsonDocument doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()) : QJsonDocument();
	if (!doc.isObject())
		return false;
	const QJsonObject collection = doc.object();
	QStringList files;
	CollectFiles(collection, files);
	if (mediaKey) {
		QStringList key;
		for (const QString &file : files)
			key << file + "|" + QString::number(QFileInfo(file).size());
		key.sort();
		*mediaKey = key.join('\n').toStdString();
	}
	QJsonObject header;
	header["format"] = "mds-show";
	header["version"] = 1;
	header["name"] = QString::fromUtf8(showName);
	header["collection"] = collection;
	const QString out = QString::fromUtf8(path);
	if (!withMedia) {
		qint64 total = 0;
		return WritePackage(out, MAGIC, header, QStringList(), total);
	}
	/* Complet : copie des médias hors du fil de l'interface. */
	std::thread([out, header, files, done]() {
		qint64 total = 0;
		const bool ok = WritePackage(out, MAGIC, header, files, total);
		/* OBS a pu se fermer pendant la copie. */
		if (QCoreApplication *app = QCoreApplication::instance(); done && app)
			QMetaObject::invokeMethod(app, [done, ok]() { done(ok); }, Qt::QueuedConnection);
	}).detach();
	return true;
}

void ExportFile(QWidget *parent)
{
	const QString showName = Show::CurrentName();
	const QString path = QFileDialog::getSaveFileName(
		parent, Tr("MDS.ShowExportTitle"),
		ShowFolder::BaseDir() + "/" + ShowFolder::SafeName(showName) + ".mdsshow", Tr("MDS.ShowPackageFilter"));
	if (path.isEmpty())
		return;

	QApplication::setOverrideCursor(Qt::WaitCursor);
	Show::WriteToDisk();
	QFile f(Show::FilePath(showName));
	const QJsonDocument doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()) : QJsonDocument();
	if (!doc.isObject()) {
		QApplication::restoreOverrideCursor();
		QMessageBox::warning(parent, Tr("MDS.ShowExportTitle"), Tr("MDS.SimExportFailed"));
		return;
	}
	const QJsonObject collection = doc.object();
	QStringList files;
	CollectFiles(collection, files);

	QJsonObject header;
	header["format"] = "mds-show";
	header["version"] = 1;
	header["name"] = showName;
	header["collection"] = collection;
	qint64 total = 0;
	const bool ok = WritePackage(path, MAGIC, header, files, total);
	QApplication::restoreOverrideCursor();

	if (!ok) {
		QMessageBox::warning(parent, Tr("MDS.ShowExportTitle"), Tr("MDS.SimExportFailed"));
		return;
	}
	QMessageBox::information(parent, Tr("MDS.ShowExportTitle"),
				 Tr("MDS.SimExported")
					 .arg(QDir::toNativeSeparators(path))
					 .arg(files.size())
					 .arg(double(total) / (1024.0 * 1024.0), 0, 'f', 1));
}

namespace {

/* Lit un fichier .mdsshow : la collection, avec ses médias extraits dans
 * mediaDir et ses chemins réécrits vers eux. */
bool ReadPackage(QWidget *parent, const QString &title, const QString &path, const QString &mediaDir,
		 QJsonObject &collection, QString *showName)
{
	QFile in(path);
	QJsonObject header;
	if (!ReadHeader(in, MAGIC, "mds-show", header) || !header["collection"].isObject()) {
		QMessageBox::warning(parent, title, Tr("MDS.SimBadFile"));
		return false;
	}
	if (showName)
		*showName = header["name"].toString();
	std::map<QString, QString> paths;
	if (!ExtractMedia(in, header["media"].toArray(), mediaDir, paths))
		return false;
	collection = Rewrite(header["collection"], paths, QString()).toObject();
	return true;
}

/* Lit un dossier de show (show.json) : ses médias sont copiés dans target
 * (le dossier du show sur cet ordinateur) et ses chemins « ./ » pointent
 * vers lui. */
bool ReadFolder(QWidget *parent, const QString &title, const QString &folder, const QString &target,
		QJsonObject &collection, QString *showName)
{
	QFile f(folder + "/show.json");
	const QJsonDocument doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()) : QJsonDocument();
	if (!doc.isObject() || doc.object()["format"].toString() != "mds-show" ||
	    !doc.object()["collection"].isObject()) {
		QMessageBox::warning(parent, title, Tr("MDS.ShowFolderBad"));
		return false;
	}
	if (showName)
		*showName = doc.object()["name"].toString();
	if (QDir(folder).canonicalPath() != QDir(target).canonicalPath()) {
		QDir().mkpath(target + "/Media");
		for (const QFileInfo &info : QDir(folder + "/Media").entryInfoList(QDir::Files)) {
			if (!CopyFile(info.absoluteFilePath(), target + "/Media/" + info.fileName()))
				return false;
		}
	}
	collection = Rewrite(doc.object()["collection"], {}, QDir::fromNativeSeparators(target)).toObject();
	return true;
}

/* Lit un autre show de cet ordinateur : ses médias sont copiés dans
 * mediaDir. */
bool ReadShow(const QString &name, const QString &mediaDir, QJsonObject &collection)
{
	QFile f(Show::FilePath(name));
	const QJsonDocument doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()) : QJsonDocument();
	if (!doc.isObject())
		return false;
	QStringList files;
	CollectFiles(doc.object(), files);
	QDir().mkpath(mediaDir);
	std::map<QString, QString> paths;
	for (const QString &file : files) {
		const QString fileName = ShowFolder::SafeName(QFileInfo(file).fileName());
		QString target = mediaDir + "/" + fileName;
		if (QFileInfo(file).canonicalFilePath() != QFileInfo(target).canonicalFilePath()) {
			for (int n = 2; QFileInfo::exists(target); n++)
				target = QString("%1/%2 (%3).%4")
						 .arg(mediaDir)
						 .arg(QFileInfo(fileName).completeBaseName())
						 .arg(n)
						 .arg(QFileInfo(fileName).suffix());
			if (!QFile::copy(file, target))
				return false;
		}
		paths[file] = QDir::fromNativeSeparators(target);
	}
	collection = Rewrite(doc.object(), paths, QString()).toObject();
	return true;
}

/* Remplace le contenu du show chargé (même nom). OBS ne sait pas recharger
 * la collection en cours : on passe sur un autre show (ou un show
 * temporaire, supprimé ensuite), on réécrit le fichier, puis on revient. */
bool ReplaceCurrent(QJsonObject collection)
{
	const QString name = Show::CurrentName();
	const QString file = Show::FilePath(name);
	if (name.isEmpty() || file.isEmpty())
		return false;
	QString other;
	for (const QString &n : Show::Names()) {
		if (n.compare(name, Qt::CaseInsensitive) != 0) {
			other = n;
			break;
		}
	}
	bool temporary = false;
	if (other.isEmpty()) {
		other = UniqueShowName(name + " (import)");
		if (!obs_frontend_add_scene_collection(other.toUtf8().constData()))
			return false;
		temporary = true;
	} else {
		obs_frontend_set_current_scene_collection(other.toUtf8().constData());
	}
	collection["name"] = name;
	QSaveFile f(file);
	const bool written = f.open(QIODevice::WriteOnly) && f.write(QJsonDocument(collection).toJson()) > 0 &&
			     f.commit();
	if (temporary) {
		/* Supprime le show temporaire (sans la question d'OBS) : OBS
		 * charge alors le seul show restant. */
		auto *main = static_cast<QWidget *>(obs_frontend_get_main_window());
		if (!main || !QMetaObject::invokeMethod(main, "on_actionRemoveSceneCollection_triggered",
							Qt::DirectConnection, Q_ARG(bool, true)))
			obs_log(LOG_WARNING, "show: temporary show \"%s\" left in place", other.toUtf8().constData());
	}
	if (Show::CurrentName() != name)
		obs_frontend_set_current_scene_collection(name.toUtf8().constData());
	return written && Show::CurrentName() == name;
}

} // namespace

static void ImportPackagePath(QWidget *parent, const QString &path, const QString &forcedName);

void ImportFile(QWidget *parent)
{
	const QString path = QFileDialog::getOpenFileName(parent, Tr("MDS.ShowImportTitle"), ShowFolder::BaseDir(),
							  Tr("MDS.ShowPackageFilter"));
	if (path.isEmpty())
		return;
	ImportPackagePath(parent, path, QString());
}

void ImportBackup(QWidget *parent, const QString &path, const QString &name)
{
	ImportPackagePath(parent, path, name);
}

static void ImportPackagePath(QWidget *parent, const QString &path, const QString &forcedName)
{
	if (!SaveCurrentFirst(parent, Tr("MDS.ShowImportTitle")))
		return;

	/* Nom du show lu d'abord dans l'en-tête, pour choisir son dossier. */
	QJsonObject collection;
	QString wanted;
	{
		QFile in(path);
		quint64 length = 0;
		if (in.open(QIODevice::ReadOnly) && in.read(8) == QByteArray(MAGIC, 8) &&
		    in.read(reinterpret_cast<char *>(&length), sizeof(length)) == qint64(sizeof(length))) {
			length = qFromLittleEndian<quint64>(length);
			if (length > 0 && length < (512ull << 20))
				wanted = QJsonDocument::fromJson(in.read(qint64(length))).object()["name"].toString();
		}
	}
	const QString name = UniqueShowName(forcedName.isEmpty() ? wanted : forcedName);
	const QString media = ShowFolder::BaseDir() + "/" + ShowFolder::SafeName(name) + "/Media";

	QApplication::setOverrideCursor(Qt::WaitCursor);
	bool ok = ReadPackage(parent, Tr("MDS.ShowImportTitle"), path, media, collection, nullptr);
	if (ok)
		ok = CreateShow(collection, name);
	QApplication::restoreOverrideCursor();
	if (!ok) {
		QMessageBox::warning(parent, Tr("MDS.ShowImportTitle"), Tr("MDS.SimImportFailed"));
		return;
	}
	QMessageBox::information(parent, Tr("MDS.ShowImportTitle"),
				 Tr("MDS.ShowImported").arg(name).arg(QDir::toNativeSeparators(media)));
}

void ImportFolder(QWidget *parent)
{
	const QString folder =
		QFileDialog::getExistingDirectory(parent, Tr("MDS.ShowImportFolderTitle"), ShowFolder::BaseDir());
	if (folder.isEmpty())
		return;
	QFile f(folder + "/show.json");
	const QJsonDocument doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()) : QJsonDocument();
	if (!doc.isObject() || doc.object()["format"].toString() != "mds-show") {
		QMessageBox::warning(parent, Tr("MDS.ShowImportFolderTitle"), Tr("MDS.ShowFolderBad"));
		return;
	}
	if (!SaveCurrentFirst(parent, Tr("MDS.ShowImportFolderTitle")))
		return;

	const QString name = UniqueShowName(doc.object()["name"].toString());
	const QString target = ShowFolder::BaseDir() + "/" + ShowFolder::SafeName(name);
	QJsonObject collection;
	QApplication::setOverrideCursor(Qt::WaitCursor);
	bool ok = ReadFolder(parent, Tr("MDS.ShowImportFolderTitle"), folder, target, collection, nullptr);
	if (ok)
		ok = CreateShow(collection, name);
	QApplication::restoreOverrideCursor();
	if (!ok) {
		QMessageBox::warning(parent, Tr("MDS.ShowImportFolderTitle"), Tr("MDS.SimImportFailed"));
		return;
	}
	QMessageBox::information(parent, Tr("MDS.ShowImportFolderTitle"),
				 Tr("MDS.ShowImported").arg(name).arg(QDir::toNativeSeparators(target + "/Media")));
}

void ImportInto(QWidget *parent)
{
	const QString current = Show::CurrentName();
	if (current.isEmpty())
		return;
	const QString title = Tr("MDS.ShowImportIntoTitle");
	QMessageBox box(parent);
	Theme::Apply(&box);
	box.setIcon(QMessageBox::Question);
	box.setWindowTitle(title);
	box.setText(Tr("MDS.ShowImportIntoQuestion").arg(current));
	box.setInformativeText(Tr("MDS.ShowImportIntoInfo"));
	QPushButton *fromShow = box.addButton(Tr("MDS.ShowImportIntoShow"), QMessageBox::AcceptRole);
	QPushButton *fromFile = box.addButton(Tr("MDS.ShowImportIntoFile"), QMessageBox::AcceptRole);
	QPushButton *fromFolder = box.addButton(Tr("MDS.ShowImportIntoFolder"), QMessageBox::AcceptRole);
	QPushButton *cancel = box.addButton(Tr("MDS.Cancel"), QMessageBox::RejectRole);
	box.setDefaultButton(fromShow);
	box.setEscapeButton(cancel);
	box.exec();

	const QString showDir = ShowFolder::BaseDir() + "/" + ShowFolder::SafeName(current);
	QJsonObject collection;
	bool ok = false;
	if (box.clickedButton() == fromShow) {
		QStringList others = Show::Names();
		others.removeAll(current);
		if (others.isEmpty()) {
			QMessageBox::information(parent, title, Tr("MDS.ShowImportIntoNoShow"));
			return;
		}
		bool picked = false;
		const QString source =
			QInputDialog::getItem(parent, title, Tr("MDS.ShowImportIntoPick"), others, 0, false, &picked);
		if (!picked || source.isEmpty())
			return;
		Show::WriteToDisk();
		QApplication::setOverrideCursor(Qt::WaitCursor);
		ok = ReadShow(source, showDir + "/Media", collection);
	} else if (box.clickedButton() == fromFile) {
		const QString path =
			QFileDialog::getOpenFileName(parent, title, ShowFolder::BaseDir(), Tr("MDS.ShowPackageFilter"));
		if (path.isEmpty())
			return;
		QApplication::setOverrideCursor(Qt::WaitCursor);
		ok = ReadPackage(parent, title, path, showDir + "/Media", collection, nullptr);
	} else if (box.clickedButton() == fromFolder) {
		const QString folder = QFileDialog::getExistingDirectory(parent, title, ShowFolder::BaseDir());
		if (folder.isEmpty())
			return;
		QApplication::setOverrideCursor(Qt::WaitCursor);
		ok = ReadFolder(parent, title, folder, showDir, collection, nullptr);
	} else {
		return;
	}
	if (ok)
		ok = ReplaceCurrent(collection);
	QApplication::restoreOverrideCursor();
	if (!ok) {
		QMessageBox::warning(parent, title, Tr("MDS.SimImportFailed"));
		return;
	}
	QMessageBox::information(parent, title, Tr("MDS.ShowImportIntoDone").arg(current));
}

void OpenFolder()
{
	QDesktopServices::openUrl(QUrl::fromLocalFile(ShowFolder::CurrentDir()));
}

/* ------------------------------------------------------------------ */
/* Export / import d'une scène                                         */
/* ------------------------------------------------------------------ */

namespace {

/* .mdsscene : même enveloppe que .mdsshow. En-tête : nom de la scène, UUID
 * de la scène commune, canvas -> nom de destination, sources (format
 * d'enregistrement d'OBS : réglages, filtres, transformations…). */
constexpr const char *SCENE_MAGIC = "MDSSCEN1";

/* Sources utilisées par une scène ou un groupe, groupes et scènes imbriquées
 * compris. */
void CollectUsed(obs_source_t *container, std::vector<OBSSource> &out, std::set<obs_source_t *> &seen)
{
	obs_scene_t *scene = obs_group_or_scene_from_source(container);
	if (!scene)
		return;
	std::vector<obs_source_t *> children;
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			static_cast<std::vector<obs_source_t *> *>(param)->push_back(obs_sceneitem_get_source(item));
			return true;
		},
		&children);
	for (obs_source_t *child : children) {
		if (!child || !seen.insert(child).second)
			continue;
		out.emplace_back(child);
		CollectUsed(child, out, seen);
	}
}

QString MainCanvasUuid()
{
	obs_canvas_t *main = obs_get_main_canvas();
	const char *uuid = main ? obs_canvas_get_uuid(main) : nullptr;
	const QString out = QString::fromUtf8(uuid ? uuid : "");
	obs_canvas_release(main);
	return out;
}

/* Les « uuid » des filtres d'une source (ils doivent rester uniques). */
void CollectFilterUuids(const QJsonObject &source, std::map<QString, QString> &remap)
{
	for (const QJsonValue f : source["filters"].toArray()) {
		const QString uuid = f.toObject()["uuid"].toString();
		if (!uuid.isEmpty())
			remap[uuid] = QUuid::createUuid().toString(QUuid::WithoutBraces);
	}
}

} // namespace

void ExportScene(QWidget *parent, obs_source_t *mainScene)
{
	const QString title = Tr("MDS.SceneExportTitle");
	if (!mainScene) {
		QMessageBox::information(parent, title, Tr("MDS.SceneNoSelection"));
		return;
	}
	const QString sceneName = QString::fromUtf8(obs_source_get_name(mainScene));
	const QString path = QFileDialog::getSaveFileName(
		parent, title, ShowFolder::BaseDir() + "/" + ShowFolder::SafeName(sceneName) + ".mdsscene",
		Tr("MDS.ScenePackageFilter"));
	if (path.isEmpty())
		return;

	QApplication::setOverrideCursor(Qt::WaitCursor);
	/* La scène commune, sa version dans chaque destination, et tout ce
	 * qu'elles utilisent. */
	std::vector<OBSSource> sources;
	std::set<obs_source_t *> seen;
	auto addScene = [&](obs_source_t *scene) {
		if (seen.insert(scene).second)
			sources.emplace_back(scene);
		CollectUsed(scene, sources, seen);
	};
	addScene(mainScene);
	QJsonObject canvases;
	const QString mainCanvas = MainCanvasUuid();
	canvases[mainCanvas] = QString();
	for (Destination *d : Manager::Get().Destinations()) {
		if (d->IsMain())
			continue;
		OBSSource linked = d->LinkedScene(mainScene);
		if (!linked)
			continue;
		QJsonObject dest;
		dest["name"] = QString::fromStdString(d->Name());
		dest["key"] = QString::fromStdString(d->Key());
		canvases[QString::fromStdString(d->Id())] = dest;
		addScene(linked);
	}

	QJsonArray list;
	for (OBSSource &source : sources) {
		OBSDataAutoRelease data = obs_save_source(source);
		const char *json = data ? obs_data_get_json(data) : nullptr;
		if (json)
			list.append(QJsonDocument::fromJson(json).object());
	}
	QStringList files;
	CollectFiles(list, files);

	QJsonObject header;
	header["format"] = "mds-scene";
	header["version"] = 1;
	header["name"] = sceneName;
	header["show"] = Show::CurrentName();
	header["mainUuid"] = QString::fromUtf8(obs_source_get_uuid(mainScene));
	header["mainCanvas"] = mainCanvas;
	header["canvases"] = canvases;
	header["sources"] = list;
	qint64 total = 0;
	const bool ok = WritePackage(path, SCENE_MAGIC, header, files, total);
	QApplication::restoreOverrideCursor();

	if (!ok) {
		QMessageBox::warning(parent, title, Tr("MDS.SimExportFailed"));
		return;
	}
	QMessageBox::information(parent, title,
				 Tr("MDS.SimExported")
					 .arg(QDir::toNativeSeparators(path))
					 .arg(files.size())
					 .arg(double(total) / (1024.0 * 1024.0), 0, 'f', 1));
}

void ImportScene(QWidget *parent)
{
	const QString title = Tr("MDS.SceneImportTitle");
	const QString path =
		QFileDialog::getOpenFileName(parent, title, ShowFolder::BaseDir(), Tr("MDS.ScenePackageFilter"));
	if (path.isEmpty())
		return;
	QFile in(path);
	QJsonObject header;
	if (!ReadHeader(in, SCENE_MAGIC, "mds-scene", header) || !header["sources"].isArray()) {
		QMessageBox::warning(parent, title, Tr("MDS.SimBadFile"));
		return;
	}
	const QString mainUuid = header["mainUuid"].toString();
	const QString oldMainCanvas = header["mainCanvas"].toString();
	const QString mainCanvas = MainCanvasUuid();

	/* Ancien texte -> nouveau : UUID de sources et de filtres, canvas,
	 * chemins des médias. */
	std::map<QString, QString> remap;

	/* Canvas : destination par défaut -> canvas principal ; les autres
	 * destinations par leur nom. */
	std::set<QString> keptCanvases;
	QStringList missing;
	const QJsonObject canvases = header["canvases"].toObject();
	for (auto it = canvases.begin(); it != canvases.end(); ++it) {
		if (it.key() == oldMainCanvas) {
			remap[it.key()] = mainCanvas;
			keptCanvases.insert(it.key());
			continue;
		}
		/* Par la clé cachée de la destination (elle suit les
		 * renommages), sinon par son nom. */
		const QJsonObject dest = it.value().toObject();
		const QString destName = it.value().isString() ? it.value().toString() : dest["name"].toString();
		const std::string destKey = dest["key"].toString().toStdString();
		Destination *found = nullptr;
		for (Destination *d : Manager::Get().Destinations()) {
			if (!d->IsMain() && d->Attached() && !destKey.empty() && d->Key() == destKey)
				found = d;
		}
		for (Destination *d : Manager::Get().Destinations()) {
			if (!found && !d->IsMain() && d->Attached() &&
			    QString::fromStdString(d->Name()).compare(destName, Qt::CaseInsensitive) == 0)
				found = d;
		}
		if (found) {
			remap[it.key()] = QString::fromStdString(found->Id());
			keptCanvases.insert(it.key());
		} else {
			missing << destName;
		}
	}

	/* Sources par UUID, puis celles qu'utilisent les scènes gardées. */
	std::map<QString, QJsonObject> byUuid;
	QStringList order;
	for (const QJsonValue v : header["sources"].toArray()) {
		const QJsonObject s = v.toObject();
		const QString uuid = s["uuid"].toString();
		if (uuid.isEmpty() || byUuid.count(uuid))
			continue;
		byUuid[uuid] = s;
		order << uuid;
	}
	auto canvasOf = [&](const QJsonObject &s) {
		const QString c = s["canvas_uuid"].toString();
		return c.isEmpty() ? oldMainCanvas : c;
	};
	auto isExported = [&](const QJsonObject &s) {
		return s["id"].toString() == "scene" &&
		       (s["uuid"].toString() == mainUuid ||
			s["private_settings"].toObject()[Destination::LINK_KEY].toString() == mainUuid);
	};
	QStringList pending;
	for (const QString &uuid : order) {
		const QJsonObject &s = byUuid[uuid];
		if (isExported(s) && keptCanvases.count(canvasOf(s)))
			pending << uuid;
	}
	if (!pending.contains(mainUuid)) {
		QMessageBox::warning(parent, title, Tr("MDS.SimBadFile"));
		return;
	}
	/* La scène commune d'abord : ses versions par destination s'y
	 * rattachent. */
	pending.removeAll(mainUuid);
	pending.prepend(mainUuid);

	/* Noms pris (dans OBS et par cet import), par espace de noms : les
	 * sources et les scènes du canvas principal partagent le même. */
	std::map<QString, std::set<QString>> reserved;
	auto taken = [&](const QString &space, const QString &name) {
		if (reserved[space].count(name))
			return true;
		OBSSourceAutoRelease existing;
		if (space == mainCanvas) {
			existing = obs_get_source_by_name(name.toUtf8().constData());
		} else {
			obs_canvas_t *canvas = obs_get_canvas_by_uuid(space.toUtf8().constData());
			if (canvas)
				existing = obs_canvas_get_source_by_name(canvas, name.toUtf8().constData());
			obs_canvas_release(canvas);
		}
		return existing.Get() != nullptr;
	};
	auto unique = [&](const QString &space, const QString &base) {
		QString name = base.isEmpty() ? QStringLiteral("Source") : base;
		for (int n = 2; taken(space, name); n++)
			name = QString("%1 (%2)").arg(base).arg(n);
		reserved[space].insert(name);
		return name;
	};

	/* La scène importée garde son nom s'il est libre (sinon « (2) »…),
	 * le même dans chaque destination. */
	const QString sceneName = unique(mainCanvas, byUuid[mainUuid]["name"].toString());

	/* Créer ou réutiliser : une source de même nom et de même type qui
	 * existe déjà (caméra, micro, bibliothèque…) est reliée plutôt que
	 * dupliquée ; la scène importée est toujours nouvelle. */
	std::map<QString, QString> nameOf; /* nouvel UUID -> nom */
	std::vector<QJsonObject> toCreate;
	std::set<QString> visited;
	while (!pending.isEmpty()) {
		const QString uuid = pending.takeFirst();
		if (!visited.insert(uuid).second)
			continue;
		QJsonObject s = byUuid[uuid];
		const QString id = s["id"].toString();
		const bool container = id == "scene" || id == "group";
		const QString space = container && remap.count(canvasOf(s)) ? remap[canvasOf(s)] : mainCanvas;
		const QString name = s["name"].toString();
		const bool exported = isExported(s);
		if (!exported) {
			OBSSourceAutoRelease existing;
			if (space == mainCanvas) {
				existing = obs_get_source_by_name(name.toUtf8().constData());
			} else {
				obs_canvas_t *canvas = obs_get_canvas_by_uuid(space.toUtf8().constData());
				if (canvas)
					existing = obs_canvas_get_source_by_name(canvas, name.toUtf8().constData());
				obs_canvas_release(canvas);
			}
			if (existing && id == QString::fromUtf8(obs_source_get_unversioned_id(existing))) {
				const QString existingUuid = QString::fromUtf8(obs_source_get_uuid(existing));
				remap[uuid] = existingUuid;
				nameOf[existingUuid] = name;
				continue;
			}
		}
		QString finalName;
		if (exported && space == mainCanvas) {
			finalName = sceneName;
		} else if (exported && !taken(space, sceneName)) {
			finalName = sceneName;
			reserved[space].insert(sceneName);
		} else {
			finalName = unique(space, exported ? sceneName : name);
		}
		const QString newUuid = QUuid::createUuid().toString(QUuid::WithoutBraces);
		remap[uuid] = newUuid;
		nameOf[newUuid] = finalName;
		CollectFilterUuids(s, remap);
		s["name"] = finalName;
		toCreate.push_back(s);
		/* Ses sources (une source réutilisée garde les siennes). */
		for (const QJsonValue item : s["settings"].toObject()["items"].toArray()) {
			const QString child = item.toObject()["source_uuid"].toString();
			if (byUuid.count(child) && !visited.count(child))
				pending << child;
		}
	}

	QApplication::setOverrideCursor(Qt::WaitCursor);
	if (!ExtractMedia(in, header["media"].toArray(), ShowFolder::MediaDir(), remap)) {
		QApplication::restoreOverrideCursor();
		QMessageBox::warning(parent, title, Tr("MDS.SimImportFailed"));
		return;
	}

	/* UUID, canvas et chemins réécrits ; les éléments des scènes prennent
	 * le nom final de leur source. */
	Manager &manager = Manager::Get();
	manager.SetCreatingScene(true);
	std::vector<obs_source_t *> created;
	for (const QJsonObject &original : toCreate) {
		QJsonObject s = Rewrite(original, remap, QString()).toObject();
		QJsonObject settings = s["settings"].toObject();
		if (settings.contains("items")) {
			QJsonArray items;
			for (const QJsonValue v : settings["items"].toArray()) {
				QJsonObject item = v.toObject();
				auto it = nameOf.find(item["source_uuid"].toString());
				if (it != nameOf.end())
					item["name"] = it->second;
				items.append(item);
			}
			settings["items"] = items;
			s["settings"] = settings;
		}
		OBSDataAutoRelease data =
			obs_data_create_from_json(QJsonDocument(s).toJson(QJsonDocument::Compact).constData());
		if (obs_source_t *source = data ? obs_load_source(data) : nullptr)
			created.push_back(source);
	}
	for (obs_source_t *source : created)
		obs_source_load2(source);
	manager.SetCreatingScene(false);
	OBSSourceAutoRelease scene = obs_get_source_by_uuid(remap[mainUuid].toUtf8().constData());
	for (obs_source_t *source : created)
		obs_source_release(source);
	manager.NotifyScenesChanged();
	if (scene)
		manager.SetPreviewScene(scene.Get());
	QApplication::restoreOverrideCursor();

	if (!scene) {
		QMessageBox::warning(parent, title, Tr("MDS.SimImportFailed"));
		return;
	}
	QString text = Tr("MDS.SceneImported").arg(sceneName);
	if (!missing.isEmpty())
		text += "\n\n" + Tr("MDS.SceneImportMissing").arg(missing.join(", "));
	QMessageBox::information(parent, title, text);
}

} // namespace ShowPackage
