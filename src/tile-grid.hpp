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

#include <functional>

#include "scene-editor.hpp"

#include <obs.hpp>

#include <QPointer>
#include <QWidget>

#include <atomic>
#include <mutex>
#include <vector>

class Destination;
class EditDisplay;
class QLabel;
class QPushButton;

/* Une destination dans la colonne Aperçu ou Programme.
 * Aperçu : on édite la scène de la destination.
 * Programme : on peut éditer ce qui est à l'antenne si « Modifier le
 * programme » est activé. */
class QWheelEvent;

class TileWidget : public QWidget {
	Q_OBJECT

public:
	TileWidget(Destination *destination, bool program, QWidget *parent);
	~TileWidget() override;

	Destination *Dest() const { return dest; }
	bool IsProgram() const { return program; }
	/* Ouverture des propriétés d'une source (double-clic), fournie par la
	 * fenêtre du studio pour garder la fenêtre d'OBS derrière elle. */
	static inline std::function<void(obs_source_t *)> openProperties;
	/* Fenêtre devant laquelle s'ouvrent les propriétés (éditeur de cue
	 * ouvert) ; vide : le studio. */
	static inline QPointer<QWidget> propertiesHost;
	/* Avant un clic dans un Aperçu (point en coordonnées de la
	 * destination, tol : marge des poignées) : la fenêtre du studio peut
	 * changer ce qu'on édite (graphisme cliqué, ou clic à côté du
	 * graphisme en cours). */
	static inline std::function<void(TileWidget *, float x, float y, float tol)> beforePress;
	/* Vrai pendant la sélection faite par un clic droit. */
	bool ContextClick() const { return contextClick; }

	/* Aperçu : scène de cette destination pour la scène sélectionnée. */
	void SetLinkedScene(obs_source_t *scene);
	OBSSource LinkedScene() const;
	/* Scène qu'on édite : la scène liée (Aperçu) ou la copie à l'antenne
	 * (Programme) ; pendant le réglage d'un média de cue, la scène d'édition
	 * de l'overlay (Aperçu). */
	OBSSource EditScene() const;
	/* Aperçu : scène d'édition de l'overlay des cues, dessinée par-dessus
	 * la scène (nullptr : pas de réglage en cours). */
	void SetOverlayEdit(obs_source_t *scene);
	/* Graphismes en Aperçu, dessinés sur la scène (tuiles d'Aperçu). */
	void SetGraphicsPreview(obs_source_t *scene);
	bool OverlayEditing() const;

	void SetEditable(bool value);
	void SetActive(bool active);
	bool Active() const { return active.load(); }
	void SetFocused(bool focused);
	/* Contours et sélection visibles (effacés quand on clique ailleurs). */
	void SetHighlighted(bool value) { highlighted = value; }
	/* Hauteur de l'en-tête (nom + boutons), fixée par la colonne. */
	void SetHeaderHeight(int height);
	static int HeaderHeightFor(int columnWidth);
	/* Texte « Absente de cette scène » partagé (thread de l'interface). */
	static void EnsureAbsentLabel();
	static void ReleaseShared();
	void SetSelectedItem(int64_t id);
	/* Sources sélectionnées ensemble dans la liste (2 ou plus) : elles se
	 * déplacent et se redimensionnent ensemble dans l'aperçu. */
	void SetMultiSelection(const std::vector<int64_t> &ids);
	int64_t SelectedItem() const { return selectedId.load(); }
	/* Point de l'écran en coordonnées de la destination. */
	bool CanvasAt(const QPoint &globalPos, float &x, float &y) const;
	void RefreshHeader();

	/* Événements transmis par l'affichage. */
	void MousePress(QMouseEvent *event);
	void MouseMove(QMouseEvent *event);
	void MouseRelease(QMouseEvent *event);
	void MouseDoubleClick(QMouseEvent *event);
	bool KeyPress(QKeyEvent *event);
	/* Cmd/Ctrl + molette ; vrai si l'événement est pris. */
	bool Wheel(QWheelEvent *event);

protected:
	void resizeEvent(QResizeEvent *event) override;

signals:
	void activated(TileWidget *tile);
	void selectionChanged(TileWidget *tile, qint64 itemId);
	void itemsChanged(TileWidget *tile);
	void lockChanged(TileWidget *tile);
	void focusRequested(TileWidget *tile);
	void contextMenuRequested(TileWidget *tile, const QPoint &globalPos);

private:
	bool contextClick = false;
	qint64 lastWheelMs = 0;
	/* Sources visées par un glisser à plusieurs : la sélection multiple,
	 * sans les sources dont le groupe est aussi sélectionné (le groupe
	 * l'emporte). Vide s'il n'y en a pas au moins deux. */
	std::vector<int64_t> MultiTargets(obs_scene_t *scene) const;
	std::vector<int64_t> multiIds; /* protégé par mutex */
	bool multiDrag = false;
	std::vector<std::pair<int64_t, SceneEditor::Box>> multiStart;
	SceneEditor::Box startUnion;
	static void DrawCb(void *data, uint32_t cx, uint32_t cy);
	bool ToCanvas(const QPointF &widgetPos, float &x, float &y, float &screenScale) const;
	OBSSceneItem SelectedSceneItem() const;
	/* Texte des boutons Agrandir / Verrouiller adapté à la largeur. */
	void FitHeaderButtons();

	Destination *dest;
	bool program;
	bool focused = false;

	QWidget *header = nullptr;
	QLabel *headerLabel = nullptr;
	QLabel *sceneChip = nullptr;
	QString headerText; /* texte complet (le libellé peut être abrégé) */
	std::atomic<bool> absent{false};
	QPushButton *lockButton = nullptr;
	QPushButton *focusButton = nullptr;
	EditDisplay *display = nullptr;

	mutable std::mutex mutex;
	OBSWeakSource linkedScene;
	OBSWeakSource overlayEdit;
	OBSWeakSource graphicsPreview;
	std::atomic<int64_t> selectedId{-1};
	std::atomic<bool> editable{false};
	std::atomic<bool> active{false};
	std::atomic<bool> highlighted{true};

	/* Glisser-déposer en cours. */
	enum class Drag { None, Move, Resize, Crop };
	Drag drag = Drag::None;
	bool dragMoved = false;
	int dragEdges = 0;
	float startX = 0.0f;
	float startY = 0.0f;
	SceneEditor::Box startBox;
	struct obs_sceneitem_crop startCrop = {};
	float startScaleX = 1.0f;
	float startScaleY = 1.0f;
};

/* Colonne de tuiles (une par destination affichée), empilées verticalement
 * et mises à l'échelle pour tenir dans la zone. Les tuiles existantes sont
 * réutilisées pour éviter les clignotements. */
class TileGrid : public QWidget {
	Q_OBJECT

public:
	TileGrid(bool program, QWidget *parent);

	/* Renvoie les tuiles nouvellement créées (à connecter). */
	std::vector<TileWidget *> SetDestinations(const std::vector<Destination *> &dests);
	const std::vector<TileWidget *> &Tiles() const { return tiles; }
	TileWidget *TileFor(Destination *dest) const;
	TileWidget *TileAt(const QPoint &globalPos) const;
	void Clear();

protected:
	void resizeEvent(QResizeEvent *event) override;

private:
	void Relayout();

	bool program;
	std::vector<TileWidget *> tiles;
	QLabel *emptyLabel = nullptr;
};
