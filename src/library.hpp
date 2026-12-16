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

#include <obs.hpp>

#include <string>
#include <vector>

class Destination;
class QWidget;

/* Bibliothèques de sources : par destination, un groupe OBS (par exemple
 * « Backgrounds ») posé par référence dans les scènes choisies. Ajouter un
 * fichier à la bibliothèque l'ajoute donc à toutes ces scènes. Une source
 * par fichier, nommée d'après le fichier : on en affiche une à la fois,
 * par son nom (bouton Companion « Group: show … ») ou dans l'ordre de la
 * bibliothèque (bouton « Group », suivante / précédente). Comme pour tous
 * les groupes, le changement se fait en Aperçu ; la scène à l'antenne garde
 * sa copie jusqu'à la transition suivante. */
namespace Library {

bool IsLibrary(obs_source_t *group);
/* Sources du groupe dans l'ordre de passage de la bibliothèque (pour un
 * groupe ordinaire : du haut vers le bas, comme la liste des sources). */
std::vector<obs_sceneitem_t *> OrderedItems(obs_sceneitem_t *groupItem);

/* Garde la même place à une bibliothèque dans toutes ses scènes (à lancer
 * au démarrage, arrêter à la sortie d'OBS). */
void Start();
void Stop();
/* Avant le changement de collection : plus aucune scène suivie. */
void OnReset();

/* Fondu à l'antenne quand on change de fichier (ms ; 500 par défaut). */
int FadeMs(obs_source_t *group);
void SetFadeMs(obs_source_t *group, int ms);
/* Affiche le fichier « name » de la bibliothèque aussi à l'antenne (copie
 * Programme de chaque destination), avec un fondu de fadeMs ms (-1 : celui
 * de la bibliothèque). Le Preview est changé à part. */
void ShowOnAir(obs_source_t *group, const std::string &name, int fadeMs = -1);
/* Durée de fondu du prochain changement de cette bibliothèque (bouton
 * Companion) ; le changement lui-même est suivi par la bibliothèque. */
void SetPendingFade(obs_source_t *group, int fadeMs);

/* Bibliothèques d'une destination (par nom). */
std::vector<OBSSource> Libraries(Destination *destination);
/* La bibliothèque est-elle déjà dans cette scène (scène d'une destination) ? */
bool InScene(obs_source_t *scene, obs_source_t *group);
/* Ajoute la bibliothèque à une scène de sa destination, à la même place que
 * dans ses autres scènes ; renvoie l'élément ajouté. */
obs_sceneitem_t *AddToScene(obs_source_t *scene, obs_source_t *group);

/* Fenêtre des bibliothèques d'une destination. */
void ShowDialog(QWidget *parent, Destination *destination);

} // namespace Library
