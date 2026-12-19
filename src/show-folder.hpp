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

#include <obs-frontend-api.h>

#include <QString>

/* Dossier de chaque show, dans Documents/Multidestination Studio/<show>/ :
 * ses médias (sous-dossier Media) y sont copiés dès qu'ils entrent dans le
 * show, pour que le dossier contienne tout ce qu'il faut pour rejouer le
 * show ailleurs. À l'enregistrement du show, les médias qui ne servent plus
 * sont supprimés du dossier, et une copie du show (show.json, chemins
 * relatifs au dossier) y est écrite pour pouvoir importer le dossier tel
 * quel. */
namespace ShowFolder {

/* Documents/Multidestination Studio (créé au besoin). */
QString BaseDir();
/* Dossier du show chargé, et son sous-dossier Media (créés au besoin). */
QString CurrentDir();
QString MediaDir();
/* Nom de fichier sûr (caractères interdits remplacés). */
QString SafeName(const QString &name);

/* Copie dans le dossier du show les fichiers locaux utilisés par une
 * source (ou par toutes) et l'y fait pointer. */
void AdoptSource(obs_source_t *source);
void AdoptAll();
/* Supprime du dossier Media les fichiers qu'aucune source n'utilise. */
void CleanUnused();
/* Écrit show.json (et le layout du simulateur) dans le dossier du show. */
void WriteSnapshot(const QString &collectionFile);
/* Même copie du show, écrite dans outFile (copies de secours). */
void WriteSnapshotTo(const QString &collectionFile, const QString &outFile);

void OnFrontendEvent(enum obs_frontend_event event);
void Shutdown();

} // namespace ShowFolder
