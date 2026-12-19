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

#include <QPointer>
#include <QTimer>
#include <QWidget>

/* Horloge du studio, posée au-dessus de « Modifier le PGM ».
 *
 * Elle n'est pas dans la mise en page de la colonne : sa taille (réglée
 * dans Réglages → Horloge…) ne déplace donc aucun bouton. Elle garde
 * toujours les mêmes proportions : à 100 %, aussi large que le bouton ;
 * en plus petit ou en plus grand, cadre et chiffres changent ensemble,
 * centrés, à la même distance au-dessus du bouton. */
class ClockWidget : public QWidget {
	Q_OBJECT

public:
	/* anchor : le bouton sous l'horloge ; widthKeeper : un élément de la
	 * colonne, élargi quand l'horloge dépasse la largeur du bouton. */
	ClockWidget(QWidget *parent, QWidget *anchor, QWidget *widthKeeper);

	/* Relit les réglages (affichage, format, fuseau, secondes, taille). */
	void Refresh();

protected:
	void paintEvent(QPaintEvent *event) override;
	bool eventFilter(QObject *watched, QEvent *event) override;

private:
	QPointer<QWidget> anchor;
	QPointer<QWidget> widthKeeper;
	QTimer timer;

	double Scale() const;
	void Place();
	void Tick();
};
