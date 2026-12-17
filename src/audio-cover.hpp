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

/* « Afficher l'image » des sources média : décochée d'office pour les
 * fichiers audio (pas de pochette), modifiable à la main. Quand l'image est
 * masquée, un filtre vidéo qui ne dessine rien (le son passe) est posé. */
namespace AudioCover {

bool IsAudioFile(obs_source_t *source);
bool HasImageOption(obs_source_t *source);
bool ShowsImage(obs_source_t *source);
void SetShowsImage(obs_source_t *source, bool show);
void Register();
void Start();
void Stop();

} // namespace AudioCover
