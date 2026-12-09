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

#include <QJsonObject>

class QWidget;

/* MDS Simulator : une vue de la salle (16:9) où des layers montrent chacun
 * une destination en direct, déjà blendée si elle l'est, pour s'entraîner
 * ou préparer un show sans les vrais écrans. Le layout (les layers, leur
 * place, leur destination) est enregistré avec le show ; il s'exporte aussi
 * seul (.mdslayout). */
namespace Simulator {

void ShowWindow(QWidget *parent = nullptr);

/* Layout dans les données du show (collection de scènes). */
void Save(obs_data_t *data);
void Load(obs_data_t *data);
/* Avant que les destinations soient libérées / après leur chargement. */
void OnReset();
void OnLoaded();
void OnDestinationRemoved(void *destination);

void Shutdown();

} // namespace Simulator
