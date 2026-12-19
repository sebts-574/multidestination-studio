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

#include <QObject>

#include <map>
#include <string>
#include <vector>

class Destination;

/* Médias des cues (vidéo, son) et overlay des destinations.
 *
 * - Chaque média appartient au dock Cues : une source média privée (pas dans
 *   les Sources), ouverte au chargement du show, prête sur sa première image.
 * - Chaque destination a un overlay : une scène affichée par-dessus son
 *   programme (canal Destination::OVERLAY_CHANNEL), transparente sauf là où
 *   des médias sont placés. Un média vidéo y a un élément par destination où
 *   il est montré, avec sa position et sa taille ; il n'est visible que
 *   pendant sa lecture.
 * - Un média joue jusqu'à sa fin (ou en boucle), indépendamment des cues ;
 *   il s'arrête par un élément Stop / Fondu ou par « Tout arrêter ».
 * - Réglage de la position : pendant l'édition d'un média, l'Aperçu de
 *   chaque destination montre une scène d'édition (overlay + scène
 *   sélectionnée en dessous) ; les changements sont recopiés dans l'overlay. */
namespace CueMedia {

constexpr int DEFAULT_FADE_MS = 500;

class Notifier : public QObject {
	Q_OBJECT
signals:
	/* Liste ou réglages des médias changés. */
	void changed();
	/* Lecture démarrée / arrêtée. */
	void stateChanged();
	/* Média en cours d'édition changé. */
	void editingChanged();
};
Notifier *Signals();

struct Info {
	std::string id;
	std::string name;
	bool audioOnly = false;
	int fadeInMs = DEFAULT_FADE_MS;
	int fadeOutMs = DEFAULT_FADE_MS;
	/* Durée du fichier (0 : pas encore connue). */
	int64_t durationMs = 0;
};

/* Fil de l'interface. */
void Start();
void Stop();

/* Nouveau média depuis un fichier ; renvoie son identifiant (vide si
 * échec). */
std::string Create(const std::string &path);
void Remove(const std::string &id);
bool Exists(const std::string &id);
bool Get(const std::string &id, Info &info);
std::vector<Info> All();
OBSSource SourceOf(const std::string &id);
std::vector<OBSSource> Sources();
/* Le média d'une source (vide si ce n'est pas un média de cue). */
std::string IdOf(obs_source_t *source);

void SetFades(const std::string &id, int fadeInMs, int fadeOutMs);
/* Destinations où une vidéo est montrée. */
bool Shown(const std::string &id, Destination *dest);
void SetShown(const std::string &id, Destination *dest, bool shown);

/* Lecture. */
void Play(const std::string &id);
/* Fondu de sortie (ms < 0 : celui du média) puis arrêt. */
void FadeOut(const std::string &id, int ms = -1);
/* Tous les médias en lecture, chacun avec son fondu de sortie (ms < 0) ou
 * la durée donnée. */
void FadeOutAll(int ms = -1);
bool Playing(const std::string &id);
/* Retouches faites en Aperçu sur un média en lecture, pas encore à
 * l'antenne (elles y passent au prochain GO). */
bool Pending(const std::string &id);
bool AnyPending();
/* « Appliquer au Programme » : les retouches passent à l'antenne tout de
 * suite, d'un coup. */
void ApplyToProgram(const std::string &id);
/* Toutes les retouches en attente passent à l'antenne (Transition
 * graphismes) :
 * fondu enchaîné de durationMs (0 : tout de suite). */
void ApplyPendingOnTake(int durationMs);
/* Met en pause / reprend un média en lecture (sans fondu). */
void SetPaused(const std::string &id, bool paused);
bool AnyPlaying();

/* Réglage de la position dans les Aperçus. */
void BeginEdit(const std::string &id);
void EndEdit();
const std::string &Editing();
/* Scène d'édition d'une destination (nullptr hors édition). */
OBSSource EditScene(Destination *dest);

/* Overlays recréés (destinations changées, chargement). */
void RebuildOverlays();

/* Show. */
void Save(obs_data_t *data);
void Load(obs_data_t *data);
void Reset();

} // namespace CueMedia
