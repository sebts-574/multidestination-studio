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

#include "destination-config.hpp"
#include "blend.hpp"
#include "destination.hpp"
#include "manager.hpp"
#include "show-folder.hpp"
#include "text.hpp"

#include <obs.hpp>
#include <plugin-support.h>

#include <QDir>
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>

#include <algorithm>
#include <cstring>
#include <string>

namespace DestinationConfig {

namespace {

constexpr const char *FORMAT = "mds-destinations";

QString ConfigDir()
{
	const QString dir = ShowFolder::BaseDir() + "/Destination configs";
	QDir().mkpath(dir);
	return dir;
}

} // namespace

bool Export(QWidget *parent)
{
	Manager &m = Manager::Get();
	if (!m.Ready())
		return false;

	const QString path = QFileDialog::getSaveFileName(
		parent, Tr("MDS.DestConfigExportTitle"),
		ConfigDir() + "/" + Tr("MDS.DestConfigDefaultName") + ".mdsdest", Tr("MDS.DestConfigFilter"));
	if (path.isEmpty())
		return false;

	OBSDataAutoRelease root = obs_data_create();
	obs_data_set_string(root, "format", FORMAT);
	obs_data_set_int(root, "version", 1);

	OBSDataArrayAutoRelease list = obs_data_array_create();
	for (Destination *d : m.Destinations()) {
		OBSDataAutoRelease item = obs_data_create();
		obs_data_set_bool(item, "main", d->IsMain());
		obs_data_set_string(item, "output_screen", d->OutputScreen().c_str());
		obs_data_set_bool(item, "locked", d->Locked());
		if (d->IsMain()) {
			obs_data_set_bool(item, "disabled", d->Disabled());
		} else {
			obs_data_set_string(item, "name", d->Name().c_str());
			obs_data_set_int(item, "width", d->Width());
			obs_data_set_int(item, "height", d->Height());
			OBSDataAutoRelease blend = obs_data_create();
			d->Blend().Save(blend);
			obs_data_set_obj(item, "blend", blend);
		}
		obs_data_array_push_back(list, item);
	}
	obs_data_set_array(root, "destinations", list);

	if (!obs_data_save_json_pretty_safe(root, path.toUtf8().constData(), "tmp", "bak")) {
		QMessageBox::warning(parent, Tr("MDS.DestConfigExportTitle"), Tr("MDS.SimExportFailed"));
		return false;
	}
	obs_log(LOG_INFO, "destination configuration exported to %s", path.toUtf8().constData());
	QMessageBox::information(
		parent, Tr("MDS.DestConfigExportTitle"),
		Tr("MDS.DestConfigExported").arg(int(m.Destinations().size()) - 1).arg(QDir::toNativeSeparators(path)));
	return true;
}

bool Import(QWidget *parent, bool askMode)
{
	Manager &m = Manager::Get();
	if (!m.Ready())
		return false;

	const QString path = QFileDialog::getOpenFileName(parent, Tr("MDS.DestConfigImportTitle"), ConfigDir(),
							  Tr("MDS.DestConfigFilter"));
	if (path.isEmpty())
		return false;

	OBSDataAutoRelease root = obs_data_create_from_json_file(path.toUtf8().constData());
	if (!root || strcmp(obs_data_get_string(root, "format"), FORMAT) != 0) {
		QMessageBox::warning(parent, Tr("MDS.DestConfigImportTitle"), Tr("MDS.DestConfigBadFile"));
		return false;
	}
	OBSDataArrayAutoRelease list = obs_data_get_array(root, "destinations");
	const size_t count = obs_data_array_count(list);

	/* Ajouter aux destinations du show, ou les remplacer. */
	bool replace = false;
	std::vector<Destination *> existing;
	for (Destination *d : m.Destinations()) {
		if (!d->IsMain())
			existing.push_back(d);
	}
	if (askMode && !existing.empty()) {
		QMessageBox box(parent);
		box.setIcon(QMessageBox::Question);
		box.setWindowTitle(Tr("MDS.DestConfigImportTitle"));
		box.setText(Tr("MDS.DestConfigMode").arg(existing.size()));
		QPushButton *add = box.addButton(Tr("MDS.DestConfigAdd"), QMessageBox::AcceptRole);
		QPushButton *rep = box.addButton(Tr("MDS.DestConfigReplace"), QMessageBox::DestructiveRole);
		box.addButton(Tr("MDS.Cancel"), QMessageBox::RejectRole);
		box.setDefaultButton(add);
		box.exec();
		if (box.clickedButton() == rep)
			replace = true;
		else if (box.clickedButton() != add)
			return false;
	}
	if (replace) {
		for (Destination *d : existing)
			m.Remove(d);
	}

	int added = 0;
	for (size_t i = 0; i < count; i++) {
		OBSDataAutoRelease item = obs_data_array_item(list, i);
		if (obs_data_get_bool(item, "main")) {
			if (Destination *main = m.Main()) {
				main->SetOutputScreen(obs_data_get_string(item, "output_screen"));
				main->SetLocked(obs_data_get_bool(item, "locked"));
				m.SetMainDisabled(obs_data_get_bool(item, "disabled"));
			}
			continue;
		}
		obs_data_set_default_int(item, "width", 1920);
		obs_data_set_default_int(item, "height", 1080);
		const uint32_t w = uint32_t(std::clamp<long long>(obs_data_get_int(item, "width"), 16, 16384));
		const uint32_t h = uint32_t(std::clamp<long long>(obs_data_get_int(item, "height"), 16, 16384));
		Destination *d = m.Add(obs_data_get_string(item, "name"), w, h, true);
		if (!d)
			continue;
		d->SetOutputScreen(obs_data_get_string(item, "output_screen"));
		d->SetLocked(obs_data_get_bool(item, "locked"));
		OBSDataAutoRelease blendData = obs_data_get_obj(item, "blend");
		if (blendData) {
			BlendConfig config;
			config.Load(blendData);
			d->SetBlend(config);
		}
		added++;
	}
	m.NotifyDestinationsChanged();
	obs_log(LOG_INFO, "destination configuration imported from %s (%d destinations)", path.toUtf8().constData(),
		added);
	return true;
}

} // namespace DestinationConfig
