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

#include <QString>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

class Destination;
class QWidget;

/* MDS Simulator : des écrans virtuels placés dans une vue de la salle, pour
 * s'entraîner sans les vrais écrans. Un écran virtuel s'utilise comme un
 * écran physique : on le choisit comme écran de sortie d'une destination
 * (ou d'une sortie blendée), puis « Ouvrir en plein écran » l'affiche dans
 * sa case de la vue salle.
 *
 * La salle (écrans, positions) est enregistrée pour l'utilisateur, hors des
 * collections de scènes. Elle s'exporte dans un fichier .mdssim, avec en
 * option le show actuel et ses médias, pour être importée ailleurs. */
namespace Simulator {

enum class Kind { Screen = 0, LedWall = 1, Projector = 2 };

struct ScreenInfo {
	std::string key; /* "sim:<id>", la valeur gardée comme écran de sortie */
	std::string name;
	Kind kind = Kind::Screen;
	uint32_t width = 1920;
	uint32_t height = 1080;
};

/* Valeur d'écran de sortie qui désigne un écran virtuel. */
bool IsSimScreen(const std::string &key);
bool Find(const std::string &key, ScreenInfo &info);
std::vector<ScreenInfo> Screens();
/* Libellé pour les listes d'écrans : « Simulated: LED wall (3840×1080) ». */
QString Label(const ScreenInfo &info);

/* Fenêtre MDS Simulator. */
void ShowWindow(QWidget *parent = nullptr);

/* Sorties affichées sur les écrans virtuels (équivalent des projecteurs). */
void OpenOutput(Destination *dest, int outputIndex, const std::string &key);
void CloseOutputs(Destination *dest); /* nullptr : toutes */
bool HasOutput(Destination *dest);

/* Liste des écrans virtuels modifiée (menus à refaire). */
void SetChangedCallback(std::function<void()> callback);

void Load();
void Shutdown();

} // namespace Simulator
