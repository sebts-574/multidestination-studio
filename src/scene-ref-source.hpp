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

class Destination;

/* Source « Scène » : une scène du show telle qu'elle est dans une destination
 * précise (sa version dans cette destination). Si la scène n'est pas dans
 * cette destination, l'encart « Pas dans cette destination ». */
namespace SceneRefSource {

constexpr const char *ID = "mds_scene_ref_source";

void Register();
void Start();
void Stop();
void OnReset();
void OnDestinationRemoved(Destination *d);
/* Source (créée ou existante) montrant « mainScene » dans « d ». */
OBSSource For(obs_source_t *mainScene, Destination *d);

} // namespace SceneRefSource
