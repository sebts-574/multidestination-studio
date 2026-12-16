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

class Destination;

/* Source « Destination » : l'image d'une destination (son programme interne,
 * sans blending, ou son Preview), utilisable dans n'importe quelle scène.
 * Une destination placée dans sa propre image affiche du noir (pas de
 * boucle). Pas de son. */
namespace DestinationSource {

constexpr const char *ID = "mds_destination_source";

void Register();
/* Thread de l'interface. */
void Start();
void Stop();
void OnReset();
void OnDestinationRemoved(Destination *d);

} // namespace DestinationSource
