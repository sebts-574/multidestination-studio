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

#pragma once

#include <QWidget>

#include <functional>
#include <string>

class OrganizerTree;
class QTreeWidgetItem;

/* Dock Graphismes : dossiers et graphismes, avec pour chacun le vert
 * (Aperçu) et le rouge (Programme). Double-clic : propriétés ; clic droit :
 * menu (scènes et destinations, renommer, boucle…). Fichiers déposés :
 * ajoutés au dossier visé. */
class GraphicsPanel : public QWidget {
	Q_OBJECT

public:
	explicit GraphicsPanel(QWidget *parent);

	/* Graphisme d'un type ou d'un fichier, ajouté au dossier sélectionné. */
	void ShowAddMenu(const QPoint &where);
	/* Entrées du menu d'un graphisme (dock et clic droit dans l'Aperçu). */
	void FillItemMenu(class QMenu &menu, const std::string &id);

private:
	void Refresh();
	void UpdateStates();
	void UpdateEdit();
	std::string CurrentFolder() const;
	std::string SelectedId() const;
	void ShowMenu(const QPoint &pos);
	void EditTargets(const std::string &graphic, const std::string &folder);
	void OpenProperties(const std::string &id);

	OrganizerTree *tree = nullptr;
	bool refreshing = false;
};

namespace GraphicsMenu {
/* Entrées « Fichier… », types de sources et (option) « Nouveau dossier »,
 * ajoutées au menu ; add(typeId) / addFile(path) font l'ajout. */
void Fill(class QMenu *menu, QWidget *parent, const std::function<void(const char *)> &add,
	  const std::function<void(const std::string &)> &addFile);
} // namespace GraphicsMenu
