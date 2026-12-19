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

#include <string>
#include <vector>

class Destination;

/* Dock Graphismes : des sources (image, vidéo, texte, Syphon, navigateur…)
 * posées en direct au-dessus des scènes, sans les ajouter scène par scène.
 *
 * - Chaque graphisme est une source privée (pas dans les Sources). Il a des
 *   cibles : les scènes où il apparaît et les destinations (toutes par
 *   défaut). Un graphisme rangé dans un dossier prend les cibles du dossier,
 *   sauf s'il a les siennes.
 * - Chaque destination a deux scènes de graphismes : celle du Programme
 *   (canal Destination::GRAPHICS_CHANNEL, sous l'overlay des cues) et celle
 *   de l'Aperçu (dessinée dans les Aperçus du studio).
 * - Vert (Aperçu) : le graphisme est préparé en Aperçu et passe à l'antenne
 *   à la prochaine transition, en fondu avec elle. Rouge (Programme) : il
 *   part à l'antenne tout de suite et reste en Aperçu ; l'éteindre le retire
 *   des deux.
 * - Une scène non ciblée qui passe à l'antenne fait disparaître le
 *   graphisme en fondu avec la transition.
 * - Un graphisme animé (vidéo) repart du début quand il apparaît ; il joue
 *   en boucle ou s'arrête à la fin, au choix. */
namespace Graphics {

class Notifier : public QObject {
	Q_OBJECT
signals:
	/* Liste, dossiers ou réglages changés. */
	void changed();
	/* Vert / rouge changés. */
	void stateChanged();
	/* Graphisme en cours de placement changé. */
	void editingChanged();
	/* Scènes d'Aperçu recréées (destinations changées). */
	void layersChanged();
};
Notifier *Signals();

struct Targets {
	bool allScenes = true;
	std::vector<std::string> scenes; /* uuid des scènes */
	bool allDests = true;
	std::vector<std::string> dests; /* Destination::Key() */
};

struct Folder {
	std::string id;
	std::string name;
	Targets targets;
	bool expanded = true;
};

struct Info {
	std::string id;
	std::string name;
	std::string folder; /* vide : hors dossier */
	/* Cibles propres (sinon : celles du dossier). */
	bool ownTargets = false;
	Targets targets;
	bool media = false; /* vidéo / son : boucle possible */
	bool loop = false;
	bool preview = false;
	bool program = false;
	/* Fin d'un média (sans boucle) à l'antenne : il quitte le Programme,
	 * en coupure (endFadeMs = 0, par défaut) ou en fondu de endFadeMs qui
	 * se termine avec le média. */
	int endFadeMs = 0;
};

void Start();
void Stop();
void Reset();
void Save(obs_data_t *data);
void Load(obs_data_t *data);

std::vector<Folder> Folders();
std::vector<Info> All();
bool Get(const std::string &id, Info &info);
obs_source_t *SourceOf(const std::string &id);
/* Cibles en vigueur (les siennes ou celles du dossier). */
Targets EffectiveTargets(const std::string &id);

std::string AddFolder(const std::string &name);
void RenameFolder(const std::string &id, const std::string &name);
void RemoveFolder(const std::string &id);
void SetFolderTargets(const std::string &id, const Targets &targets);
void SetFolderExpanded(const std::string &id, bool expanded);

/* Nouveau graphisme d'un type de source (propriétés à remplir ensuite). */
std::string AddType(const char *typeId, const std::string &folder, const Targets *own = nullptr);
/* Nouveau graphisme depuis un fichier (image ou vidéo). */
std::string AddFile(const std::string &path, const std::string &folder);
void Remove(const std::string &id);
void Rename(const std::string &id, const std::string &name);
void SetFolder(const std::string &id, const std::string &folder);
/* own = nullptr : reprend les cibles du dossier. */
void SetTargets(const std::string &id, const Targets *own);
void SetLoop(const std::string &id, bool loop);
/* Sortie à la fin du média : 0 = coupure, sinon fondu (ms). */
void SetEndFade(const std::string &id, int ms);
/* Ordre (le haut de la liste est dessus). */
void Move(const std::string &id, int delta);
/* Déplacé juste avant (ou après) un autre graphisme. */
void MoveNear(const std::string &id, const std::string &anchor, bool after);

/* Vert : préparé en Aperçu. */
void SetPreview(const std::string &id, bool on);
/* Rouge : à l'antenne tout de suite (et en Aperçu) ; éteint : retiré des deux. */
void SetProgram(const std::string &id, bool on);
/* Transition graphismes : le Programme devient ce qui est en Aperçu
 * (ajoute et retire), en fondu de ms, sans toucher aux scènes ; les
 * destinations verrouillées ne changent pas. */
void TakePreview(int ms);
/* Tous éteints (dock désactivé). */
void AllOff();

/* Placement : pendant le placement d'un graphisme, les Aperçus montrent sa
 * scène d'édition ; les changements vont en Aperçu tout de suite et au
 * Programme à la prochaine transition (ou au rouge). */
void BeginEdit(const std::string &id);
void EndEdit();
std::string Editing();
OBSSource EditScene(Destination *d);
/* Scène des graphismes en Aperçu d'une destination (dessinée sur l'Aperçu). */
OBSSource PreviewScene(Destination *d);
/* Graphisme d'un élément de la scène d'Aperçu d'une destination (vide :
 * aucun). */
std::string IdOfPreviewItem(Destination *d, int64_t itemId);
/* Médias des graphismes visibles (Aperçu ou Programme), pour le contrôle
 * des médias. */
std::vector<OBSSource> ShownMedia();
bool IsGraphic(obs_source_t *source);
/* Médias des graphismes à l'antenne (comptes à rebours du studio). */
std::vector<OBSSource> OnAirMedia();
/* Dossier : vert / rouge de tous ses graphismes. */
void SetFolderPreview(const std::string &folder, bool on);
void SetFolderProgram(const std::string &folder, bool on);
/* Allumé si tous ses graphismes le sont (dossier vide : éteint). */
void FolderState(const std::string &folder, bool &preview, bool &program);

} // namespace Graphics
