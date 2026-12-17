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

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

/* Sorties audio physiques du système (Windows : WASAPI, macOS : CoreAudio ;
 * rien sous Linux pour l'instant). */
namespace AudioOutput {

struct Device {
	std::string id; /* identifiant stable (ID WASAPI, UID CoreAudio) */
	std::string name;
	uint32_t channels = 2;
};

/* Remplit « frames » trames entrelacées de « channels » canaux (déjà mises à
 * zéro). Appelé sur le fil audio de la sortie. */
using Pull = std::function<void(float *out, uint32_t frames, uint32_t channels)>;

class Stream {
public:
	virtual ~Stream() = default;
	virtual uint32_t SampleRate() const = 0;
	virtual uint32_t Channels() const = 0;
};

bool Supported();
std::vector<Device> Devices();
/* Ouvre la sortie en flottant, à sa fréquence et à tous ses canaux ; null si
 * le périphérique est absent ou refuse. */
std::unique_ptr<Stream> Open(const std::string &deviceId, Pull pull);

} // namespace AudioOutput
