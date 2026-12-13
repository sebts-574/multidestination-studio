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
#include "text.hpp"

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
#include <QtEndian>

#include <algorithm>
#include <map>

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

} // namespace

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
	QJsonArray media;
	qint64 total = 0;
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
		ok = out.write(MAGIC, 8) == 8 &&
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
	qint64 dataStart = 0;
	if (in.open(QIODevice::ReadOnly) && in.read(8) == QByteArray(MAGIC, 8)) {
		quint64 length = 0;
		if (in.read(reinterpret_cast<char *>(&length), sizeof(length)) == qint64(sizeof(length))) {
			length = qFromLittleEndian<quint64>(length);
			if (length > 0 && length < (512ull << 20)) {
				const QJsonDocument doc = QJsonDocument::fromJson(in.read(qint64(length)));
				if (doc.isObject() && doc.object()["format"].toString() == "mds-show")
					header = doc.object();
				dataStart = in.pos();
			}
		}
	}
	if (header.isEmpty() || !header["collection"].isObject()) {
		QMessageBox::warning(parent, title, Tr("MDS.SimBadFile"));
		return false;
	}
	if (showName)
		*showName = header["name"].toString();
	QDir().mkpath(mediaDir);

	std::map<QString, QString> paths;
	in.seek(dataStart);
	for (const QJsonValue v : header["media"].toArray()) {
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

void ImportFile(QWidget *parent)
{
	const QString path = QFileDialog::getOpenFileName(parent, Tr("MDS.ShowImportTitle"), ShowFolder::BaseDir(),
							  Tr("MDS.ShowPackageFilter"));
	if (path.isEmpty())
		return;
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
	const QString name = UniqueShowName(wanted);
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

} // namespace ShowPackage
