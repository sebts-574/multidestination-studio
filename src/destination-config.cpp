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
#include "theme.hpp"

#include <obs-frontend-api.h>
#include <util/config-file.h>
#include <obs.hpp>
#include <plugin-support.h>

#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QLabel>
#include <QVBoxLayout>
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

namespace {

constexpr const char *SETTINGS_SECTION = "MultidestinationStudio";
constexpr const char *DEFAULT_KEY = "DefaultDestinationConfig";

/* Écrit les destinations du show dans un fichier .mdsdest. */
bool WriteFile(const QString &path)
{
	Manager &m = Manager::Get();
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
			obs_data_set_string(item, "key", d->Key().c_str());
			obs_data_set_int(item, "width", d->Width());
			obs_data_set_int(item, "height", d->Height());
			OBSDataAutoRelease blend = obs_data_create();
			d->Blend().Save(blend);
			obs_data_set_obj(item, "blend", blend);
		}
		obs_data_array_push_back(list, item);
	}
	obs_data_set_array(root, "destinations", list);

	if (!obs_data_save_json_pretty_safe(root, path.toUtf8().constData(), "tmp", "bak"))
		return false;
	obs_log(LOG_INFO, "destination configuration exported to %s", path.toUtf8().constData());
	return true;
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
	if (!WriteFile(path)) {
		QMessageBox::warning(parent, Tr("MDS.DestConfigExportTitle"), Tr("MDS.SimExportFailed"));
		return false;
	}
	QMessageBox::information(
		parent, Tr("MDS.DestConfigExportTitle"),
		Tr("MDS.DestConfigExported").arg(int(m.Destinations().size()) - 1).arg(QDir::toNativeSeparators(path)));
	return true;
}

bool Import(QWidget *parent, bool askMode)
{
	if (!Manager::Get().Ready())
		return false;
	const QString path = QFileDialog::getOpenFileName(parent, Tr("MDS.DestConfigImportTitle"), ConfigDir(),
							  Tr("MDS.DestConfigFilter"));
	if (path.isEmpty())
		return false;
	return ApplyFile(parent, path, askMode);
}

bool ApplyFile(QWidget *parent, const QString &path, bool askMode)
{
	Manager &m = Manager::Get();
	if (!m.Ready())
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
		Theme::Apply(&box);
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
		/* Même clé que dans la configuration (si aucune autre destination
		 * de ce show ne l'a déjà) : les scènes exportées la retrouvent. */
		const std::string key = obs_data_get_string(item, "key");
		bool keyUsed = false;
		for (Destination *other : m.Destinations())
			keyUsed = keyUsed || (other != d && other->Key() == key);
		if (!keyUsed)
			d->SetKey(key);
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

QString DefaultPath()
{
	const char *p = config_get_string(obs_frontend_get_user_config(), SETTINGS_SECTION, DEFAULT_KEY);
	return p ? QString::fromUtf8(p) : QString();
}

void SetDefaultPath(const QString &path)
{
	config_set_string(obs_frontend_get_user_config(), SETTINGS_SECTION, DEFAULT_KEY, path.toUtf8().constData());
}

bool ApplyDefault(QWidget *parent)
{
	const QString path = DefaultPath();
	if (path.isEmpty())
		return false;
	if (!QFileInfo::exists(path)) {
		obs_log(LOG_WARNING, "default destination configuration not found: %s", path.toUtf8().constData());
		return false;
	}
	return ApplyFile(parent, path, false);
}

/* Réglage : configuration de destinations par défaut de cet ordinateur,
 * appliquée sans question à chaque nouveau show. */
void EditDefault(QWidget *parent)
{
	QDialog dialog(parent);
	Theme::Apply(&dialog);
	dialog.setWindowTitle(Tr("MDS.DestDefaultTitle"));
	auto *layout = new QVBoxLayout(&dialog);
	auto *intro = new QLabel(Tr("MDS.DestDefaultIntro"), &dialog);
	intro->setWordWrap(true);
	layout->addWidget(intro);
	auto *current = new QLabel(&dialog);
	current->setWordWrap(true);
	current->setTextInteractionFlags(Qt::TextSelectableByMouse);
	layout->addWidget(current);

	QString chosen = DefaultPath();
	auto show = [&]() {
		current->setText(chosen.isEmpty() ? Tr("MDS.DestDefaultNone")
						  : Tr("MDS.DestDefaultCurrent").arg(QDir::toNativeSeparators(chosen)));
	};
	show();

	auto *row = new QHBoxLayout();
	auto *choose = new QPushButton(Tr("MDS.DestDefaultChoose"), &dialog);
	auto *useCurrent = new QPushButton(Tr("MDS.DestDefaultUseCurrent"), &dialog);
	auto *none = new QPushButton(Tr("MDS.DestDefaultClear"), &dialog);
	row->addWidget(choose);
	row->addWidget(useCurrent);
	row->addWidget(none);
	row->addStretch(1);
	layout->addLayout(row);
	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	layout->addWidget(buttons);

	QObject::connect(choose, &QPushButton::clicked, &dialog, [&]() {
		const QString p = QFileDialog::getOpenFileName(&dialog, Tr("MDS.DestDefaultTitle"), ConfigDir(),
							       Tr("MDS.DestConfigFilter"));
		if (!p.isEmpty()) {
			chosen = p;
			show();
		}
	});
	QObject::connect(useCurrent, &QPushButton::clicked, &dialog, [&]() {
		const QString p = ConfigDir() + "/" + Tr("MDS.DestDefaultFileName") + ".mdsdest";
		if (!Manager::Get().Ready() || !WriteFile(p)) {
			QMessageBox::warning(&dialog, Tr("MDS.DestDefaultTitle"), Tr("MDS.SimExportFailed"));
			return;
		}
		chosen = p;
		show();
	});
	QObject::connect(none, &QPushButton::clicked, &dialog, [&]() {
		chosen.clear();
		show();
	});
	QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	if (dialog.exec() == QDialog::Accepted)
		SetDefaultPath(chosen);
}

} // namespace DestinationConfig
