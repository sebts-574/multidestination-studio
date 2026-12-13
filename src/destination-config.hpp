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

class QString;
class QWidget;

/* Configuration de destinations : les destinations d'un show (nom,
 * résolution, écran de sortie, verrou, output blending) et la destination
 * par défaut d'OBS (activée ou non, écran de sortie), dans un fichier
 * .mdsdest à réutiliser d'un show à l'autre. */
namespace DestinationConfig {

bool Export(QWidget *parent);
/* askMode : demander s'il faut ajouter aux destinations actuelles ou les
 * remplacer ; sinon, ajout. */
bool Import(QWidget *parent, bool askMode = true);
/* Applique un fichier .mdsdest au show chargé. */
bool ApplyFile(QWidget *parent, const QString &path, bool askMode);

/* Configuration par défaut de cet ordinateur (réglage), appliquée sans
 * question à chaque nouveau show. Chemin vide : aucune. */
QString DefaultPath();
void SetDefaultPath(const QString &path);
/* Applique la configuration par défaut ; false s'il n'y en a pas. */
bool ApplyDefault(QWidget *parent);
/* Fenêtre du réglage. */
void EditDefault(QWidget *parent);

} // namespace DestinationConfig
