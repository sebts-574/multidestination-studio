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

#include <obs.h>

#include <string>

class QWidget;
class QString;

/* Export et import d'un show complet : la collection de scènes (avec ses
 * destinations, cues et le layout du MDS Simulator) et ses médias.
 * - fichier .mdsshow : tout en un seul fichier, médias compris ;
 * - dossier du show : le dossier Documents/Multidestination Studio/<show>
 *   (show.json + Media), copié tel quel d'un ordinateur à l'autre. */
namespace ShowPackage {

void ExportFile(QWidget *parent);
void ImportFile(QWidget *parent);
/* Copie de secours (Autosave) importée comme un nouveau show nommé name
 * (le show ouvert n'est pas touché). */
void ImportBackup(QWidget *parent, const QString &path, const QString &name);
void ImportFolder(QWidget *parent);
/* Remplace le contenu du show chargé par celui d'un autre show (de cet
 * ordinateur, d'un fichier .mdsshow ou d'un dossier de show), en gardant
 * son nom ; les médias sont copiés dans son dossier. */
void ImportInto(QWidget *parent);
/* Une seule scène (.mdsscene) : la scène commune, sa version dans chaque
 * destination, toutes ses sources (réglages, filtres, transformations,
 * groupes et bibliothèques) et ses médias. À l'import, les destinations
 * sont retrouvées par leur nom ; une source de même nom et de même type
 * déjà présente est reliée au lieu d'être dupliquée. */
void ExportScene(QWidget *parent, obs_source_t *mainScene);
void ImportScene(QWidget *parent);
/* Copie de secours (.mdsshow) du show dont la collection est dans
 * collectionFile. Sans médias : le paquet garde les chemins des médias
 * (dossier Media du show) et s'importe sur cet ordinateur. Avec médias :
 * paquet complet, écrit dans un autre fil (done est appelé ensuite sur le
 * fil de l'interface). mediaKey reçoit la liste des médias (taille
 * comprise), pour savoir quand elle change. */
bool WriteAutosave(const char *collectionFile, const char *showName, const char *path, bool withMedia,
		   std::string *mediaKey = nullptr, void (*done)(bool ok) = nullptr);

/* Ouvre le dossier du show dans le gestionnaire de fichiers. */
void OpenFolder();

} // namespace ShowPackage
