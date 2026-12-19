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

#include <QWidget>

#include <vector>

class QLabel;
class QSlider;
class QToolButton;
class QVBoxLayout;

/* Une ligne de lecteur : nom (et sa scène, cue ou graphisme), temps
 * restant en gros, redémarrer, lecture/pause, arrêt, position, temps écoulé
 * / durée. */
class MediaRow : public QWidget {
	Q_OBJECT

public:
	MediaRow(obs_source_t *source, const QString &tag, QWidget *parent);

	obs_source_t *Source() const { return raw; }
	void Poll();

private:
	OBSWeakSource source;
	obs_source_t *raw = nullptr;
	QLabel *nameLabel = nullptr;
	QLabel *timeLabel = nullptr;
	/* Temps restant, en gros (ambre sous 10 s, gris en pause). */
	QLabel *remainLabel = nullptr;
	/* « en pause », « en boucle ». */
	QLabel *noteLabel = nullptr;
	QSlider *slider = nullptr;
	QToolButton *playButton = nullptr;
	QToolButton *stopButton = nullptr;
	QToolButton *restartButton = nullptr;
	QString tag;
	bool seeking = false;
};

/* Dock Contrôles média : la source média sélectionnée (en haut), puis
 * tous les médias qui jouent, médias des cues compris. */
class MediaControls : public QWidget {
	Q_OBJECT

public:
	explicit MediaControls(QWidget *parent);

	void SetSource(obs_source_t *source);

	static QString FormatTime(int64_t ms);

private:
	void Poll();

	OBSWeakSource selected;
	QLabel *emptyLabel = nullptr;
	QVBoxLayout *rowsLayout = nullptr;
	std::vector<MediaRow *> rows;
	/* Ordre affiché (sélection d'abord) : reconstruit quand il change. */
	std::vector<obs_source_t *> shown;
	/* Médias mis en pause pendant qu'ils étaient affichés : gardés. */
	std::vector<OBSWeakSource> sticky;
};
