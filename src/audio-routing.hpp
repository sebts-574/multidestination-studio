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

#include <QString>

class QWidget;

/* Routage audio : chaque source peut être envoyée vers une ou plusieurs
 * sorties physiques (périphérique + paire de canaux), en plus ou à la place
 * de l'écoute d'OBS. Volume et sourdine du mélangeur appliqués. Réglage
 * enregistré dans la source (donc avec le show). */
namespace AudioRouting {

/* Fil de l'interface. */
void Start();
void Stop();
void OnReset();

bool HasRoutes(obs_source_t *source);
/* Résumé des sorties d'une source (« Appareil · 1-2, … »). */
QString Summary(obs_source_t *source);
/* Sorties d'une source (clic droit, bouton du mélangeur). */
void EditSource(QWidget *parent, obs_source_t *source);
/* Grille sources × sorties. */
void ShowGrid(QWidget *parent);
/* Gain de fondu d'une source (médias des cues), appliqué en plus du volume
 * du mélangeur. 1 = pas de fondu. N'importe quel fil. */
void SetFadeGain(obs_source_t *source, float gain);

} // namespace AudioRouting
