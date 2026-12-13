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

class QWidget;

/* Export et import d'un show complet : la collection de scènes (avec ses
 * destinations, cues et le layout du MDS Simulator) et ses médias.
 * - fichier .mdsshow : tout en un seul fichier, médias compris ;
 * - dossier du show : le dossier Documents/Multidestination Studio/<show>
 *   (show.json + Media), copié tel quel d'un ordinateur à l'autre. */
namespace ShowPackage {

void ExportFile(QWidget *parent);
void ImportFile(QWidget *parent);
void ImportFolder(QWidget *parent);
/* Remplace le contenu du show chargé par celui d'un autre show (de cet
 * ordinateur, d'un fichier .mdsshow ou d'un dossier de show), en gardant
 * son nom ; les médias sont copiés dans son dossier. */
void ImportInto(QWidget *parent);
/* Ouvre le dossier du show dans le gestionnaire de fichiers. */
void OpenFolder();

} // namespace ShowPackage
