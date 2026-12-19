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

#include <QPointer>
#include <QTimer>
#include <QWidget>

#include <string>
#include <vector>

/* Comptes à rebours des médias à l'antenne, sous la barre T du studio.
 *
 * Une carte par source média (fichier vidéo / audio) à l'antenne : son nom
 * et son temps restant (ambre sous 10 s, rouge sous 5 s, gris en pause),
 * avec une fine barre de progression. Trois au plus, puis « +N ». Les cartes
 * apparaissent et disparaissent en fondu. Comme l'horloge, hors de la mise
 * en page : sa taille (Réglages → Comptes à rebours…) ne déplace rien ; à
 * 100 %, aussi large que la barre T, et mêmes proportions à toute taille. */
class CountdownWidget : public QWidget {
	Q_OBJECT

public:
	CountdownWidget(QWidget *parent, QWidget *anchor);
	void Refresh();

protected:
	void paintEvent(QPaintEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	struct Card {
		OBSWeakSource source;
		obs_source_t *raw = nullptr;
		QString name;
		int64_t time = 0;
		int64_t duration = 0;
		bool paused = false;
		/* Fondu : 0 → 1 à l'apparition, 1 → 0 à la disparition. */
		double opacity = 0.0;
		bool leaving = false;
	};

	QPointer<QWidget> anchor;
	QTimer timer;
	std::vector<Card> cards;
	int extra = 0;
	qint64 lastTick = 0;

	double Scale() const;
	void Tick();
	void Place();
};
