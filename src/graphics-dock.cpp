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

#include "graphics-dock.hpp"
#include "audio-routing.hpp"
#include "cue-media.hpp"
#include "destination.hpp"
#include "dock-style.hpp"
#include "graphics.hpp"
#include "icons.hpp"
#include "manager.hpp"
#include "reorder-list.hpp"
#include "text.hpp"
#include "theme.hpp"
#include "tile-grid.hpp"

#include <obs-frontend-api.h>

#include <QActionGroup>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QListWidget>
#include <QMenu>
#include <QPainter>
#include <QToolBar>
#include <QVBoxLayout>

#include <algorithm>

namespace {

constexpr int ROLE_ID = Qt::UserRole + 1;
constexpr int ROLE_FOLDER = Qt::UserRole + 2; /* ligne de dossier */
constexpr int ICON_PREVIEW = 0;
constexpr int ICON_PROGRAM = 1;

/* Pastille verte (Aperçu) ou rouge (Programme) : pleine si allumée. */
QIcon Dot(const QColor &color, bool on)
{
	QPixmap pm(36, 36);
	pm.fill(Qt::transparent);
	QPainter p(&pm);
	p.setRenderHint(QPainter::Antialiasing);
	if (on) {
		p.setPen(Qt::NoPen);
		p.setBrush(color);
		p.drawEllipse(QRectF(6, 6, 24, 24));
	} else {
		p.setPen(QPen(Theme::TextDisabled, 3));
		p.setBrush(Qt::NoBrush);
		p.drawEllipse(QRectF(7.5, 7.5, 21, 21));
	}
	return QIcon(pm);
}

/* Fenêtre « Scènes et destinations » d'un graphisme ou d'un dossier.
 * inheritFrom : nom du dossier dont le graphisme peut reprendre les cibles
 * (vide : pas de choix « comme le dossier »). */
bool EditTargetsDialog(QWidget *parent, const QString &title, const QString &inheritFrom, bool &inherit,
		       Graphics::Targets &t)
{
	QDialog dialog(parent);
	Theme::Apply(&dialog);
	dialog.setWindowTitle(title);
	dialog.resize(520, 520);
	auto *layout = new QVBoxLayout(&dialog);
	QCheckBox *inheritBox = nullptr;
	if (!inheritFrom.isEmpty()) {
		inheritBox = new QCheckBox(Tr("MDS.GraphicsInherit").arg(inheritFrom), &dialog);
		inheritBox->setChecked(inherit);
		layout->addWidget(inheritBox);
	}
	auto *lists = new QWidget(&dialog);
	auto *row = new QHBoxLayout(lists);
	row->setContentsMargins(0, 0, 0, 0);

	auto column = [&](const QString &heading, bool all, QCheckBox *&allBox, QListWidget *&list) {
		auto *col = new QVBoxLayout();
		auto *label = new QLabel(heading, lists);
		QFont f = label->font();
		f.setWeight(QFont::DemiBold);
		label->setFont(f);
		col->addWidget(label);
		allBox = new QCheckBox(heading == Tr("MDS.GraphicsScenes") ? Tr("MDS.GraphicsAllScenes")
									   : Tr("MDS.GraphicsAllDests"),
				       lists);
		allBox->setChecked(all);
		col->addWidget(allBox);
		list = new QListWidget(lists);
		col->addWidget(list, 1);
		row->addLayout(col, 1);
		QObject::connect(allBox, &QCheckBox::toggled, list, [list](bool on) { list->setEnabled(!on); });
		list->setEnabled(!all);
	};
	QCheckBox *allScenes = nullptr, *allDests = nullptr;
	QListWidget *sceneList = nullptr, *destList = nullptr;
	column(Tr("MDS.GraphicsScenes"), t.allScenes, allScenes, sceneList);
	column(Tr("MDS.GraphicsDests"), t.allDests, allDests, destList);

	struct obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	for (size_t i = 0; i < scenes.sources.num; i++) {
		obs_source_t *s = scenes.sources.array[i];
		const std::string uuid = obs_source_get_uuid(s);
		auto *item = new QListWidgetItem(QString::fromUtf8(obs_source_get_name(s)), sceneList);
		item->setData(Qt::UserRole, QString::fromStdString(uuid));
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(std::find(t.scenes.begin(), t.scenes.end(), uuid) != t.scenes.end()
					    ? Qt::Checked
					    : Qt::Unchecked);
	}
	obs_frontend_source_list_free(&scenes);
	for (Destination *d : Manager::Get().Destinations()) {
		auto *item = new QListWidgetItem(QString::fromStdString(d->Name()), destList);
		item->setData(Qt::UserRole, QString::fromStdString(d->Key()));
		item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
		item->setCheckState(std::find(t.dests.begin(), t.dests.end(), d->Key()) != t.dests.end()
					    ? Qt::Checked
					    : Qt::Unchecked);
	}
	layout->addWidget(lists, 1);
	if (inheritBox) {
		lists->setEnabled(!inherit);
		QObject::connect(inheritBox, &QCheckBox::toggled, lists, [lists](bool on) { lists->setEnabled(!on); });
	}
	auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
	QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
	QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
	layout->addWidget(buttons);
	if (dialog.exec() != QDialog::Accepted)
		return false;
	if (inheritBox)
		inherit = inheritBox->isChecked();
	t.allScenes = allScenes->isChecked();
	t.allDests = allDests->isChecked();
	t.scenes.clear();
	t.dests.clear();
	for (int i = 0; i < sceneList->count(); i++)
		if (sceneList->item(i)->checkState() == Qt::Checked)
			t.scenes.push_back(sceneList->item(i)->data(Qt::UserRole).toString().toStdString());
	for (int i = 0; i < destList->count(); i++)
		if (destList->item(i)->checkState() == Qt::Checked)
			t.dests.push_back(destList->item(i)->data(Qt::UserRole).toString().toStdString());
	return true;
}

} // namespace

namespace GraphicsMenu {

void Fill(QMenu *menu, QWidget *parent, const std::function<void(const char *)> &add,
	  const std::function<void(const std::string &)> &addFile)
{
	QObject::connect(menu->addAction(Tr("MDS.GraphicsAddFile")), &QAction::triggered, parent, [parent, addFile]() {
		const QStringList files = QFileDialog::getOpenFileNames(
			parent, Tr("MDS.GraphicsAddFile"), QString(),
			Tr("MDS.GraphicsFileFilter") +
				" (*.png *.jpg *.jpeg *.gif *.webp *.bmp *.tga *.psd *.mov *.mp4 *.webm *.mkv *.avi "
				"*.m4v *.apng)");
		for (const QString &f : files)
			addFile(f.toStdString());
	});
	menu->addSeparator();
	std::vector<std::pair<QString, std::string>> types;
	const char *id = nullptr;
	for (size_t i = 0; obs_enum_input_types(i, &id); i++) {
		const uint32_t flags = obs_get_source_output_flags(id);
		if (flags & (OBS_SOURCE_CAP_DISABLED | OBS_SOURCE_DEPRECATED))
			continue;
		if (!(flags & OBS_SOURCE_VIDEO))
			continue;
		const char *display = obs_source_get_display_name(id);
		if (display)
			types.emplace_back(QString::fromUtf8(display), id);
	}
	std::sort(types.begin(), types.end(),
		  [](const auto &a, const auto &b) { return a.first.localeAwareCompare(b.first) < 0; });
	for (auto &[display, typeId] : types) {
		const std::string tid = typeId;
		QObject::connect(menu->addAction(display), &QAction::triggered, parent,
				 [add, tid]() { add(tid.c_str()); });
	}
}

} // namespace GraphicsMenu

GraphicsPanel::GraphicsPanel(QWidget *parent) : QWidget(parent)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);

	tree = new OrganizerTree(this);
	tree->SetTrailingIcons(2);
	tree->setContextMenuPolicy(Qt::CustomContextMenu);
	DockStyle::StyleTree(tree, true);
	tree->onIconClicked = [](QTreeWidgetItem *row, int icon) {
		const std::string id = row->data(0, ROLE_ID).toString().toStdString();
		const std::string folder = row->data(0, ROLE_FOLDER).toString().toStdString();
		/* Dossier : tout son contenu. */
		if (id.empty() && !folder.empty()) {
			bool preview = false, program = false;
			Graphics::FolderState(folder, preview, program);
			if (icon == ICON_PREVIEW)
				Graphics::SetFolderPreview(folder, !preview);
			else if (icon == ICON_PROGRAM)
				Graphics::SetFolderProgram(folder, !program);
			return;
		}
		Graphics::Info info;
		if (id.empty() || !Graphics::Get(id, info))
			return;
		if (icon == ICON_PREVIEW)
			Graphics::SetPreview(id, !info.preview);
		else if (icon == ICON_PROGRAM)
			Graphics::SetProgram(id, !info.program);
	};
	tree->onMove = [this](QTreeWidgetItem *target, int position) {
		std::vector<std::string> moved;
		for (QTreeWidgetItem *row : tree->selectedItems()) {
			const std::string id = row->data(0, ROLE_ID).toString().toStdString();
			if (!id.empty())
				moved.push_back(id);
		}
		if (moved.empty())
			return;
		std::string folder;
		std::string anchor;
		bool after = position == OrganizerTree::DropBelow;
		if (target) {
			const std::string targetFolder = target->data(0, ROLE_FOLDER).toString().toStdString();
			if (!targetFolder.empty()) {
				folder = targetFolder;
			} else {
				anchor = target->data(0, ROLE_ID).toString().toStdString();
				Graphics::Info info;
				if (Graphics::Get(anchor, info))
					folder = info.folder;
			}
		}
		for (const std::string &id : moved) {
			Graphics::SetFolder(id, folder);
			if (!anchor.empty()) {
				Graphics::MoveNear(id, anchor, after);
				anchor = id;
				after = true;
			}
		}
	};
	tree->onFilesDropped = [this](QTreeWidgetItem *target, const QStringList &files) {
		std::string folder;
		if (target) {
			folder = target->data(0, ROLE_FOLDER).toString().toStdString();
			if (folder.empty()) {
				Graphics::Info info;
				if (Graphics::Get(target->data(0, ROLE_ID).toString().toStdString(), info))
					folder = info.folder;
			}
		}
		for (const QString &f : files)
			Graphics::AddFile(f.toStdString(), folder);
	};
	connect(tree, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *row, int) {
		const std::string id = row->data(0, ROLE_ID).toString().toStdString();
		if (!id.empty())
			OpenProperties(id);
		else
			row->setExpanded(!row->isExpanded());
	});
	connect(tree, &QTreeWidget::itemSelectionChanged, this, [this]() {
		if (!refreshing)
			UpdateEdit();
	});
	connect(tree, &QTreeWidget::itemExpanded, this, [](QTreeWidgetItem *row) {
		Graphics::SetFolderExpanded(row->data(0, ROLE_FOLDER).toString().toStdString(), true);
	});
	connect(tree, &QTreeWidget::itemCollapsed, this, [](QTreeWidgetItem *row) {
		Graphics::SetFolderExpanded(row->data(0, ROLE_FOLDER).toString().toStdString(), false);
	});
	connect(tree, &QWidget::customContextMenuRequested, this, &GraphicsPanel::ShowMenu);
	tree->onDelete = [this]() {
		const std::string id = SelectedId();
		if (!id.empty())
			Graphics::Remove(id);
	};

	QToolBar *bar = DockStyle::Toolbar(this);
	QAction *add = bar->addAction(QString());
	Icons::Set(add, Icons::Plus);
	add->setToolTip(Tr("MDS.GraphicsAdd"));
	connect(add, &QAction::triggered, this,
		[this, bar, add]() { ShowAddMenu(bar->mapToGlobal(bar->actionGeometry(add).bottomLeft())); });
	QAction *remove = bar->addAction(QString());
	Icons::Set(remove, Icons::Minus);
	remove->setToolTip(Tr("MDS.GraphicsRemove"));
	connect(remove, &QAction::triggered, this, [this]() {
		const std::string id = SelectedId();
		if (!id.empty())
			Graphics::Remove(id);
		else if (!CurrentFolder().empty())
			Graphics::RemoveFolder(CurrentFolder());
	});
	QAction *folderAction = bar->addAction(DockStyle::FolderPlusIcon(), QString());
	folderAction->setToolTip(Tr("MDS.GraphicsNewFolder"));
	connect(folderAction, &QAction::triggered, this, [this]() {
		bool ok = false;
		const QString name = QInputDialog::getText(this, Tr("MDS.GraphicsNewFolder"),
							   Tr("MDS.GraphicsFolderName"), QLineEdit::Normal, QString(),
							   &ok);
		if (ok && !name.trimmed().isEmpty())
			Graphics::AddFolder(name.trimmed().toStdString());
	});
	bar->addSeparator();
	QAction *up = bar->addAction(QString());
	Icons::Set(up, Icons::Up);
	up->setToolTip(Tr("MDS.MoveUp"));
	connect(up, &QAction::triggered, this, [this]() {
		const std::string id = SelectedId();
		if (!id.empty())
			Graphics::Move(id, -1);
	});
	QAction *down = bar->addAction(QString());
	Icons::Set(down, Icons::Down);
	down->setToolTip(Tr("MDS.MoveDown"));
	connect(down, &QAction::triggered, this, [this]() {
		const std::string id = SelectedId();
		if (!id.empty())
			Graphics::Move(id, 1);
	});
	layout->addWidget(DockStyle::Panel(tree, bar, this), 1);

	connect(Graphics::Signals(), &Graphics::Notifier::changed, this, &GraphicsPanel::Refresh);
	connect(Graphics::Signals(), &Graphics::Notifier::stateChanged, this, &GraphicsPanel::UpdateStates);
	connect(Graphics::Signals(), &Graphics::Notifier::editingChanged, this, [this]() {
		/* Placement repris par un média de cue : plus de sélection ici ;
		 * graphisme cliqué dans l'Aperçu : sa ligne est sélectionnée. */
		const std::string editing = Graphics::Editing();
		if (editing == SelectedId())
			return;
		refreshing = true;
		tree->clearSelection();
		if (!editing.empty()) {
			std::function<bool(QTreeWidgetItem *)> find = [&](QTreeWidgetItem *row) {
				if (row->data(0, ROLE_ID).toString().toStdString() == editing) {
					row->setSelected(true);
					tree->setCurrentItem(row, 0, QItemSelectionModel::NoUpdate);
					tree->scrollToItem(row);
					return true;
				}
				for (int i = 0; i < row->childCount(); i++)
					if (find(row->child(i)))
						return true;
				return false;
			};
			for (int i = 0; i < tree->topLevelItemCount(); i++)
				if (find(tree->topLevelItem(i)))
					break;
		}
		refreshing = false;
	});
	connect(Theme::Signals(), &Theme::Notifier::changed, this, &GraphicsPanel::UpdateStates);
	Refresh();
}

std::string GraphicsPanel::SelectedId() const
{
	const auto rows = tree->selectedItems();
	return rows.isEmpty() ? std::string() : rows.first()->data(0, ROLE_ID).toString().toStdString();
}

std::string GraphicsPanel::CurrentFolder() const
{
	const auto rows = tree->selectedItems();
	if (rows.isEmpty())
		return std::string();
	QTreeWidgetItem *row = rows.first();
	const std::string folder = row->data(0, ROLE_FOLDER).toString().toStdString();
	if (!folder.empty())
		return folder;
	Graphics::Info info;
	return Graphics::Get(row->data(0, ROLE_ID).toString().toStdString(), info) ? info.folder : std::string();
}

void GraphicsPanel::Refresh()
{
	refreshing = true;
	const std::string selected = SelectedId();
	const std::string selectedFolder = selected.empty() ? CurrentFolder() : std::string();
	tree->clear();
	std::map<std::string, QTreeWidgetItem *> folderRows;
	for (const Graphics::Folder &f : Graphics::Folders()) {
		auto *row = new QTreeWidgetItem(tree);
		row->setText(0, QString::fromStdString(f.name));
		row->setData(0, ROLE_FOLDER, QString::fromStdString(f.id));
		row->setData(0, OrganizerTree::ContainerRole, true);
		row->setFlags((row->flags() | Qt::ItemIsDropEnabled) & ~Qt::ItemIsDragEnabled);
		folderRows[f.id] = row;
		if (f.id == selectedFolder)
			row->setSelected(true);
	}
	for (const Graphics::Info &g : Graphics::All()) {
		auto it = folderRows.find(g.folder);
		auto *row = it != folderRows.end() ? new QTreeWidgetItem(it->second) : new QTreeWidgetItem(tree);
		row->setText(0, QString::fromStdString(g.name));
		row->setData(0, ROLE_ID, QString::fromStdString(g.id));
		row->setFlags((row->flags() | Qt::ItemIsDragEnabled) & ~Qt::ItemIsDropEnabled);
		if (g.id == selected)
			row->setSelected(true);
	}
	for (const Graphics::Folder &f : Graphics::Folders())
		folderRows[f.id]->setExpanded(f.expanded);
	refreshing = false;
	UpdateStates();
}

void GraphicsPanel::UpdateStates()
{
	const QIcon greenOn = Dot(Theme::Preview, true), greenOff = Dot(Theme::Preview, false);
	const QIcon redOn = Dot(Theme::Program, true), redOff = Dot(Theme::Program, false);
	std::function<void(QTreeWidgetItem *)> visit = [&](QTreeWidgetItem *row) {
		const std::string id = row->data(0, ROLE_ID).toString().toStdString();
		const std::string folder = row->data(0, ROLE_FOLDER).toString().toStdString();
		Graphics::Info info;
		if (!id.empty() && Graphics::Get(id, info)) {
			row->setData(0, TrailingIconDelegate::IconRole + ICON_PREVIEW,
				     info.preview ? greenOn : greenOff);
			row->setData(0, TrailingIconDelegate::IconRole + ICON_PROGRAM, info.program ? redOn : redOff);
			row->setToolTip(0, Tr("MDS.GraphicsRowTip"));
		} else if (id.empty() && !folder.empty()) {
			bool preview = false, program = false;
			Graphics::FolderState(folder, preview, program);
			row->setData(0, TrailingIconDelegate::IconRole + ICON_PREVIEW, preview ? greenOn : greenOff);
			row->setData(0, TrailingIconDelegate::IconRole + ICON_PROGRAM, program ? redOn : redOff);
			row->setToolTip(0, Tr("MDS.GraphicsFolderRowTip"));
		}
		for (int i = 0; i < row->childCount(); i++)
			visit(row->child(i));
	};
	for (int i = 0; i < tree->topLevelItemCount(); i++)
		visit(tree->topLevelItem(i));
}

void GraphicsPanel::UpdateEdit()
{
	/* Travail sur les graphismes : le média de cue sélectionné quitte
	 * l'Aperçu. */
	CueMedia::EndEdit();
	Graphics::BeginEdit(SelectedId());
}

void GraphicsPanel::OpenProperties(const std::string &id)
{
	obs_source_t *source = Graphics::SourceOf(id);
	if (!source)
		return;
	if (TileWidget::openProperties)
		TileWidget::openProperties(source);
	else
		obs_frontend_open_source_properties(source);
}

void GraphicsPanel::ShowAddMenu(const QPoint &where)
{
	QMenu menu(this);
	const std::string folder = CurrentFolder();
	GraphicsMenu::Fill(
		&menu, this,
		[this, folder](const char *type) {
			const std::string id = Graphics::AddType(type, folder);
			if (!id.empty())
				OpenProperties(id);
		},
		[folder](const std::string &path) { Graphics::AddFile(path, folder); });
	menu.exec(where);
}

void GraphicsPanel::EditTargets(const std::string &graphic, const std::string &folder)
{
	if (!graphic.empty()) {
		Graphics::Info info;
		if (!Graphics::Get(graphic, info))
			return;
		QString folderName;
		for (const Graphics::Folder &f : Graphics::Folders())
			if (f.id == info.folder)
				folderName = QString::fromStdString(f.name);
		/* Hors dossier : « comme le dossier » = toutes les scènes et
		 * destinations. */
		const QString inheritFrom = folderName.isEmpty() ? Tr("MDS.GraphicsNoFolder") : folderName;
		bool inherit = !info.ownTargets;
		Graphics::Targets t = info.targets;
		if (!EditTargetsDialog(this, Tr("MDS.GraphicsTargetsTitle").arg(QString::fromStdString(info.name)),
				       inheritFrom, inherit, t))
			return;
		Graphics::SetTargets(graphic, inherit ? nullptr : &t);
		return;
	}
	for (const Graphics::Folder &f : Graphics::Folders()) {
		if (f.id != folder)
			continue;
		bool inherit = false;
		Graphics::Targets t = f.targets;
		if (EditTargetsDialog(this, Tr("MDS.GraphicsTargetsTitle").arg(QString::fromStdString(f.name)),
				      QString(), inherit, t))
			Graphics::SetFolderTargets(folder, t);
	}
}

void GraphicsPanel::FillItemMenu(QMenu &menu, const std::string &id)
{
	Graphics::Info info;
	Graphics::Get(id, info);
	connect(menu.addAction(Tr(info.program ? "MDS.GraphicsTakeOff" : "MDS.GraphicsTakeOn")), &QAction::triggered,
		this, [id, info]() { Graphics::SetProgram(id, !info.program); });
	connect(menu.addAction(Tr(info.preview ? "MDS.GraphicsPreviewOff" : "MDS.GraphicsPreviewOn")),
		&QAction::triggered, this, [id, info]() { Graphics::SetPreview(id, !info.preview); });
	menu.addSeparator();
	connect(menu.addAction(Tr("MDS.Properties")), &QAction::triggered, this, [this, id]() { OpenProperties(id); });
	connect(menu.addAction(Tr("MDS.GraphicsFilters")), &QAction::triggered, this, [id]() {
		if (obs_source_t *s = Graphics::SourceOf(id))
			obs_frontend_open_source_filters(s);
	});
	connect(menu.addAction(Tr("MDS.GraphicsTargets")), &QAction::triggered, this,
		[this, id]() { EditTargets(id, std::string()); });
	if (obs_source_t *src = Graphics::SourceOf(id); src && (obs_source_get_output_flags(src) & OBS_SOURCE_AUDIO)) {
		OBSWeakSource weak = OBSGetWeakRef(src);
		connect(menu.addAction(Tr("MDS.AudioOutMenu")), &QAction::triggered, this, [this, weak]() {
			OBSSource s = OBSGetStrongRef(weak);
			if (s)
				AudioRouting::EditSource(this, s);
		});
	}
	if (info.media) {
		QAction *loop = menu.addAction(Tr("MDS.GraphicsLoop"));
		loop->setCheckable(true);
		loop->setChecked(info.loop);
		connect(loop, &QAction::toggled, this, [id](bool on) { Graphics::SetLoop(id, on); });
		/* Fin du média (sans boucle) : il quitte le Programme en coupure (par
		 * défaut) ou en fondu. */
		QMenu *end = menu.addMenu(Tr("MDS.GraphicsEndMenu"));
		end->setEnabled(!info.loop);
		if (info.loop)
			end->setToolTip(Tr("MDS.GraphicsEndLoopTip"));
		auto *group = new QActionGroup(end);
		QAction *cut = end->addAction(Tr("MDS.GraphicsEndCut"));
		cut->setCheckable(true);
		cut->setChecked(info.endFadeMs <= 0);
		group->addAction(cut);
		connect(cut, &QAction::triggered, this, [id]() { Graphics::SetEndFade(id, 0); });
		for (int ms : {500, 1000, 2000}) {
			QAction *fade = end->addAction(Tr("MDS.GraphicsEndFade").arg(ms));
			fade->setCheckable(true);
			fade->setChecked(info.endFadeMs == ms);
			group->addAction(fade);
			connect(fade, &QAction::triggered, this, [id, ms]() { Graphics::SetEndFade(id, ms); });
		}
		const bool custom = info.endFadeMs > 0 && info.endFadeMs != 500 && info.endFadeMs != 1000 &&
				    info.endFadeMs != 2000;
		QAction *other = end->addAction(custom ? Tr("MDS.GraphicsEndFade").arg(info.endFadeMs)
						       : Tr("MDS.GraphicsEndFadeOther"));
		other->setCheckable(true);
		other->setChecked(custom);
		group->addAction(other);
		connect(other, &QAction::triggered, this, [this, id, info]() {
			bool ok = false;
			const int ms =
				QInputDialog::getInt(this, Tr("MDS.GraphicsEndMenu"), Tr("MDS.GraphicsEndFadeAsk"),
						     info.endFadeMs > 0 ? info.endFadeMs : 1000, 50, 20000, 50, &ok);
			if (ok)
				Graphics::SetEndFade(id, ms);
		});
	}
	QMenu *move = menu.addMenu(Tr("MDS.GraphicsMoveTo"));
	connect(move->addAction(Tr("MDS.GraphicsNoFolder")), &QAction::triggered, this,
		[id]() { Graphics::SetFolder(id, std::string()); });
	for (const Graphics::Folder &f : Graphics::Folders()) {
		QAction *a = move->addAction(QString::fromStdString(f.name));
		a->setEnabled(f.id != info.folder);
		const std::string fid = f.id;
		connect(a, &QAction::triggered, this, [id, fid]() { Graphics::SetFolder(id, fid); });
	}
	menu.addSeparator();
	connect(menu.addAction(Tr("MDS.Rename")), &QAction::triggered, this, [this, id, info]() {
		bool ok = false;
		const QString name = QInputDialog::getText(this, Tr("MDS.Rename"), Tr("MDS.GraphicsName"),
							   QLineEdit::Normal, QString::fromStdString(info.name), &ok);
		if (ok && !name.trimmed().isEmpty())
			Graphics::Rename(id, name.trimmed().toStdString());
	});
	connect(menu.addAction(Tr("MDS.GraphicsRemove")), &QAction::triggered, this, [id]() { Graphics::Remove(id); });
}

void GraphicsPanel::ShowMenu(const QPoint &pos)
{
	QTreeWidgetItem *row = tree->itemAt(pos);
	QMenu menu(this);
	const std::string id = row ? row->data(0, ROLE_ID).toString().toStdString() : std::string();
	const std::string folder = row ? row->data(0, ROLE_FOLDER).toString().toStdString() : std::string();
	if (!id.empty()) {
		FillItemMenu(menu, id);
	} else if (!folder.empty()) {
		connect(menu.addAction(Tr("MDS.GraphicsTargets")), &QAction::triggered, this,
			[this, folder]() { EditTargets(std::string(), folder); });
		connect(menu.addAction(Tr("MDS.Rename")), &QAction::triggered, this, [this, folder, row]() {
			bool ok = false;
			const QString name = QInputDialog::getText(this, Tr("MDS.Rename"), Tr("MDS.GraphicsFolderName"),
								   QLineEdit::Normal, row->text(0), &ok);
			if (ok && !name.trimmed().isEmpty())
				Graphics::RenameFolder(folder, name.trimmed().toStdString());
		});
		connect(menu.addAction(Tr("MDS.GraphicsRemoveFolder")), &QAction::triggered, this,
			[folder]() { Graphics::RemoveFolder(folder); });
		menu.addSeparator();
		QMenu *add = menu.addMenu(Tr("MDS.GraphicsAdd"));
		GraphicsMenu::Fill(
			add, this,
			[this, folder](const char *type) {
				const std::string nid = Graphics::AddType(type, folder);
				if (!nid.empty())
					OpenProperties(nid);
			},
			[folder](const std::string &path) { Graphics::AddFile(path, folder); });
	} else {
		QMenu *add = menu.addMenu(Tr("MDS.GraphicsAdd"));
		GraphicsMenu::Fill(
			add, this,
			[this](const char *type) {
				const std::string nid = Graphics::AddType(type, std::string());
				if (!nid.empty())
					OpenProperties(nid);
			},
			[](const std::string &path) { Graphics::AddFile(path, std::string()); });
		connect(menu.addAction(Tr("MDS.GraphicsNewFolder")), &QAction::triggered, this, [this]() {
			bool ok = false;
			const QString name = QInputDialog::getText(this, Tr("MDS.GraphicsNewFolder"),
								   Tr("MDS.GraphicsFolderName"), QLineEdit::Normal,
								   QString(), &ok);
			if (ok && !name.trimmed().isEmpty())
				Graphics::AddFolder(name.trimmed().toStdString());
		});
	}
	menu.exec(tree->viewport()->mapToGlobal(pos));
}
