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

#include "scene-editor.hpp"
#include "render-helpers.hpp"
#include "frame-source.hpp"

#include <graphics/matrix4.h>
#include <graphics/vec3.h>

#include <algorithm>
#include <set>
#include <cmath>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include <QDateTime>
#include <obs.hpp>

namespace SceneEditor {

static constexpr uint32_t SELECTION_COLOR = 0xFF2ECC40; /* vert */
static constexpr uint32_t OUTSIDE_COLOR = 0xFFFF9500;   /* orange : dépasse du cadre */
static constexpr uint32_t HANDLE_COLOR = 0xFFFFFFFF;
static constexpr uint32_t GUIDE_COLOR = 0xFF2ECC40;
static constexpr uint32_t PLACEHOLDER_COLOR = 0xB0FFFFFF;
static constexpr uint32_t FRAME_COLOR = 0xD000C8FF;

static void AlignOffset(uint32_t align, float w, float h, float &ox, float &oy)
{
	ox = (align & OBS_ALIGN_LEFT) ? 0.0f : (align & OBS_ALIGN_RIGHT) ? w : w * 0.5f;
	oy = (align & OBS_ALIGN_TOP) ? 0.0f : (align & OBS_ALIGN_BOTTOM) ? h : h * 0.5f;
}

bool UsesBounds(obs_sceneitem_t *item)
{
	return obs_sceneitem_get_bounds_type(item) != OBS_BOUNDS_NONE;
}

/* Taille d'image mémorisée par source (UUID) : une vidéo inactive n'a plus
 * de taille dans OBS, mais garde la sienne ici et dans ses réglages privés
 * (enregistrés avec la collection). */
static constexpr const char *SIZE_W_KEY = "destinations_native_w";
static constexpr const char *SIZE_H_KEY = "destinations_native_h";
static std::mutex sizeMutex;
static std::unordered_map<std::string, std::pair<uint32_t, uint32_t>> sizeCache;

bool SourceSize(obs_source_t *source, uint32_t &w, uint32_t &h)
{
	if (!source)
		return false;
	w = obs_source_get_width(source);
	h = obs_source_get_height(source);
	const char *uuid = obs_source_get_uuid(source);
	const std::string key = uuid ? uuid : "";

	if (w > 0 && h > 0) {
		if (!key.empty()) {
			std::lock_guard<std::mutex> lock(sizeMutex);
			sizeCache[key] = {w, h};
		}
		return true;
	}
	if (key.empty())
		return false;

	{
		std::lock_guard<std::mutex> lock(sizeMutex);
		auto it = sizeCache.find(key);
		if (it != sizeCache.end()) {
			w = it->second.first;
			h = it->second.second;
			return true;
		}
	}

	OBSDataAutoRelease priv = obs_source_get_private_settings(source);
	w = uint32_t(obs_data_get_int(priv, SIZE_W_KEY));
	h = uint32_t(obs_data_get_int(priv, SIZE_H_KEY));
	if (w == 0 || h == 0)
		return false;
	std::lock_guard<std::mutex> lock(sizeMutex);
	sizeCache[key] = {w, h};
	return true;
}

void RememberSizes(obs_scene_t *scene)
{
	if (!scene)
		return;
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *) {
			obs_source_t *source = obs_sceneitem_get_source(item);
			const uint32_t w = obs_source_get_width(source);
			const uint32_t h = obs_source_get_height(source);
			if (w == 0 || h == 0 || !(obs_source_get_output_flags(source) & OBS_SOURCE_VIDEO))
				return true;
			uint32_t cw = 0, ch = 0;
			SourceSize(source, cw, ch); /* met le cache à jour */
			OBSDataAutoRelease priv = obs_source_get_private_settings(source);
			if (uint32_t(obs_data_get_int(priv, SIZE_W_KEY)) != w ||
			    uint32_t(obs_data_get_int(priv, SIZE_H_KEY)) != h) {
				obs_data_set_int(priv, SIZE_W_KEY, w);
				obs_data_set_int(priv, SIZE_H_KEY, h);
			}
			return true;
		},
		nullptr);
}

bool IsInactiveVideo(obs_sceneitem_t *item)
{
	obs_source_t *source = obs_sceneitem_get_source(item);
	return (obs_source_get_output_flags(source) & OBS_SOURCE_VIDEO) && obs_source_get_width(source) == 0;
}

bool IsPlaceholder(obs_sceneitem_t *item)
{
	if (UsesBounds(item) || !IsInactiveVideo(item))
		return false;
	uint32_t w, h;
	return !SourceSize(obs_sceneitem_get_source(item), w, h);
}

bool IsRotated(obs_sceneitem_t *item)
{
	return std::fabs(obs_sceneitem_get_rot(item)) > 0.01f;
}

bool CroppedSourceSize(obs_sceneitem_t *item, float &w, float &h)
{
	uint32_t sw = 0;
	uint32_t sh = 0;
	if (!SourceSize(obs_sceneitem_get_source(item), sw, sh))
		return false;

	struct obs_sceneitem_crop crop = {};
	obs_sceneitem_get_crop(item, &crop);
	w = float(int(sw) - crop.left - crop.right);
	h = float(int(sh) - crop.top - crop.bottom);
	return w > 0.0f && h > 0.0f;
}

bool GetBox(obs_sceneitem_t *item, Box &box)
{
	if (!item)
		return false;

	float w = 0.0f;
	float h = 0.0f;
	if (UsesBounds(item)) {
		struct vec2 bounds;
		obs_sceneitem_get_bounds(item, &bounds);
		w = bounds.x;
		h = bounds.y;
	} else if (IsPlaceholder(item)) {
		w = PLACEHOLDER_W;
		h = PLACEHOLDER_H;
	} else {
		if (!CroppedSourceSize(item, w, h))
			return false;
		struct vec2 scale;
		obs_sceneitem_get_scale(item, &scale);
		w *= std::fabs(scale.x);
		h *= std::fabs(scale.y);
	}
	if (w <= 0.0f || h <= 0.0f)
		return false;

	struct vec2 pos;
	obs_sceneitem_get_pos(item, &pos);
	float ox = 0.0f;
	float oy = 0.0f;
	AlignOffset(obs_sceneitem_get_alignment(item), w, h, ox, oy);

	box.x = pos.x - ox;
	box.y = pos.y - oy;
	box.w = w;
	box.h = h;
	return true;
}

void SetBox(obs_sceneitem_t *item, const Box &box)
{
	if (!item || box.w < 1.0f || box.h < 1.0f)
		return;

	if (IsPlaceholder(item) && std::fabs(box.w - PLACEHOLDER_W) < 0.5f && std::fabs(box.h - PLACEHOLDER_H) < 0.5f) {
		/* Simple déplacement : la vidéo gardera sa taille d'origine. */
		float ox = 0.0f;
		float oy = 0.0f;
		AlignOffset(obs_sceneitem_get_alignment(item), PLACEHOLDER_W, PLACEHOLDER_H, ox, oy);
		struct vec2 pos;
		vec2_set(&pos, box.x + ox, box.y + oy);
		obs_sceneitem_set_pos(item, &pos);
		return;
	}
	if (IsPlaceholder(item)) {
		/* Taille d'image encore inconnue : on passe en cadre (bounds),
		 * l'image s'y adaptera, en gardant ses proportions, dès qu'elle
		 * sera connue. */
		obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_SCALE_INNER);
		obs_sceneitem_set_bounds_alignment(item, OBS_ALIGN_CENTER);
		struct vec2 one;
		vec2_set(&one, 1.0f, 1.0f);
		obs_sceneitem_set_scale(item, &one);
	}

	if (UsesBounds(item)) {
		struct vec2 bounds;
		vec2_set(&bounds, box.w, box.h);
		obs_sceneitem_set_bounds(item, &bounds);
	} else {
		float cw = 0.0f;
		float ch = 0.0f;
		if (!CroppedSourceSize(item, cw, ch))
			return;
		struct vec2 oldScale;
		obs_sceneitem_get_scale(item, &oldScale);
		struct vec2 scale;
		vec2_set(&scale, std::copysign(box.w / cw, oldScale.x == 0.0f ? 1.0f : oldScale.x),
			 std::copysign(box.h / ch, oldScale.y == 0.0f ? 1.0f : oldScale.y));
		obs_sceneitem_set_scale(item, &scale);
	}

	float ox = 0.0f;
	float oy = 0.0f;
	AlignOffset(obs_sceneitem_get_alignment(item), box.w, box.h, ox, oy);
	struct vec2 pos;
	vec2_set(&pos, box.x + ox, box.y + oy);
	obs_sceneitem_set_pos(item, &pos);
}

int64_t UniqueItemId()
{
	/* Au-delà des numéros qu'OBS donne (compteur par scène), croissant d'une
	 * session à l'autre. */
	static int64_t next = 1000000000000000LL + QDateTime::currentMSecsSinceEpoch() * 100;
	return next++;
}

bool FixGroupIds(obs_scene_t *scene)
{
	if (!scene)
		return false;
	struct Ctx {
		std::set<int64_t> ids;
		std::vector<obs_sceneitem_t *> groups;
	} ctx;
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			auto *c = static_cast<Ctx *>(param);
			c->ids.insert(obs_sceneitem_get_id(item));
			if (obs_sceneitem_is_group(item))
				c->groups.push_back(item);
			return true;
		},
		&ctx);
	bool changed = false;
	for (obs_sceneitem_t *group : ctx.groups) {
		std::vector<obs_sceneitem_t *> children;
		obs_scene_enum_items(
			obs_sceneitem_group_get_scene(group),
			[](obs_scene_t *, obs_sceneitem_t *child, void *param) {
				static_cast<std::vector<obs_sceneitem_t *> *>(param)->push_back(child);
				return true;
			},
			&children);
		for (obs_sceneitem_t *child : children) {
			const int64_t id = obs_sceneitem_get_id(child);
			if (ctx.ids.count(id)) {
				const int64_t fresh = UniqueItemId();
				obs_sceneitem_set_id(child, fresh);
				ctx.ids.insert(fresh);
				changed = true;
			} else {
				ctx.ids.insert(id);
			}
		}
	}
	return changed;
}

obs_sceneitem_t *FindItem(obs_scene_t *scene, int64_t id)
{
	if (!scene || id < 0)
		return nullptr;
	if (obs_sceneitem_t *item = obs_scene_find_sceneitem_by_id(scene, id))
		return item;
	struct Ctx {
		int64_t id;
		obs_sceneitem_t *found = nullptr;
	} ctx{id};
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			auto *c = static_cast<Ctx *>(param);
			if (!obs_sceneitem_is_group(item))
				return true;
			c->found = obs_scene_find_sceneitem_by_id(obs_sceneitem_group_get_scene(item), c->id);
			return c->found == nullptr;
		},
		&ctx);
	return ctx.found;
}

/* Groupe qui contient l'élément (nullptr au premier niveau). */
static obs_sceneitem_t *ParentGroup(obs_scene_t *top, obs_sceneitem_t *item)
{
	if (!top || !item || obs_sceneitem_get_scene(item) == top)
		return nullptr;
	return obs_sceneitem_get_group(top, item);
}

static void TransformBox(const struct matrix4 &m, const Box &in, Box &out)
{
	struct vec3 a, b;
	vec3_set(&a, in.x, in.y, 0.0f);
	vec3_set(&b, in.x + in.w, in.y + in.h, 0.0f);
	vec3_transform(&a, &a, &m);
	vec3_transform(&b, &b, &m);
	out.x = std::fmin(a.x, b.x);
	out.y = std::fmin(a.y, b.y);
	out.w = std::fabs(b.x - a.x);
	out.h = std::fabs(b.y - a.y);
}

bool GetWorldBox(obs_scene_t *top, obs_sceneitem_t *item, Box &box)
{
	if (!GetBox(item, box))
		return false;
	obs_sceneitem_t *group = ParentGroup(top, item);
	if (!group)
		return true;
	struct matrix4 m;
	obs_sceneitem_get_draw_transform(group, &m);
	TransformBox(m, box, box);
	return box.w > 0.0f && box.h > 0.0f;
}

void SetWorldBox(obs_scene_t *top, obs_sceneitem_t *item, const Box &box)
{
	obs_sceneitem_t *group = ParentGroup(top, item);
	if (!group) {
		SetBox(item, box);
		return;
	}
	/* Coordonnées du groupe : on applique l'inverse de sa transformation ;
	 * le groupe se redimensionne ensuite autour de ses éléments. */
	struct matrix4 m, inv;
	obs_sceneitem_get_draw_transform(group, &m);
	if (!matrix4_inv(&inv, &m))
		return;
	Box local;
	TransformBox(inv, box, local);
	obs_sceneitem_defer_group_resize_begin(group);
	SetBox(item, local);
	obs_sceneitem_defer_group_resize_end(group);
}

void WorldScale(obs_scene_t *top, obs_sceneitem_t *item, float &sx, float &sy)
{
	struct vec2 scale;
	obs_sceneitem_get_scale(item, &scale);
	sx = std::fabs(scale.x);
	sy = std::fabs(scale.y);
	if (obs_sceneitem_t *group = ParentGroup(top, item)) {
		struct matrix4 m;
		obs_sceneitem_get_draw_transform(group, &m);
		sx *= std::fabs(m.x.x);
		sy *= std::fabs(m.y.y);
	}
}

int64_t HitTest(obs_scene_t *scene, float x, float y, int64_t prefer, bool wholeGroup)
{
	/* Toujours la source la plus haute sous le curseur, y compris dans un
	 * groupe (une source déjà sélectionnée n'est plus prioritaire : elle
	 * empêchait de cliquer sur celles posées dessus). Dans le cadre d'un
	 * groupe mais à côté de ses sources : le groupe. wholeGroup : le
	 * groupe. */
	(void)prefer;
	struct Ctx {
		obs_scene_t *top;
		float x, y;
		bool wholeGroup;
		int64_t id;
	} ctx{scene, x, y, wholeGroup, -1};

	/* L'énumération va du bas vers le haut : la dernière trouvée est la
	 * plus haute. */
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			auto *c = static_cast<Ctx *>(param);
			if (!obs_sceneitem_visible(item) || obs_sceneitem_locked(item))
				return true;
			if (!obs_sceneitem_is_group(item)) {
				Box box;
				if (GetBox(item, box) && box.Contains(c->x, c->y))
					c->id = obs_sceneitem_get_id(item);
				return true;
			}
			/* Groupe : sa source la plus haute sous le curseur, sinon le
			 * groupe si le point est dans son cadre (ou dans le cadre de
			 * l'ensemble de ses sources visibles). */
			struct Inner {
				obs_scene_t *top;
				float x, y;
				int64_t id;
				bool any;
				Box all;
			} inner{c->top, c->x, c->y, -1, false, {}};
			obs_scene_enum_items(
				obs_sceneitem_group_get_scene(item),
				[](obs_scene_t *, obs_sceneitem_t *child, void *p) {
					auto *in = static_cast<Inner *>(p);
					if (!obs_sceneitem_visible(child))
						return true;
					Box b;
					if (!GetWorldBox(in->top, child, b))
						return true;
					if (!in->any) {
						in->all = b;
						in->any = true;
					} else {
						const float x2 = std::max(in->all.x + in->all.w, b.x + b.w);
						const float y2 = std::max(in->all.y + in->all.h, b.y + b.h);
						in->all.x = std::min(in->all.x, b.x);
						in->all.y = std::min(in->all.y, b.y);
						in->all.w = x2 - in->all.x;
						in->all.h = y2 - in->all.y;
					}
					if (!obs_sceneitem_locked(child) && b.Contains(in->x, in->y))
						in->id = obs_sceneitem_get_id(child);
					return true;
				},
				&inner);
			Box frame;
			const bool inFrame = (GetBox(item, frame) && frame.Contains(c->x, c->y)) ||
					     (inner.any && inner.all.Contains(c->x, c->y));
			if (inner.id >= 0)
				c->id = c->wholeGroup ? obs_sceneitem_get_id(item) : inner.id;
			else if (inFrame)
				c->id = obs_sceneitem_get_id(item);
			return true;
		},
		&ctx);
	return ctx.id;
}

int HandleAt(const Box &box, float x, float y, float tol)
{
	const bool nearL = std::fabs(x - box.x) <= tol;
	const bool nearR = std::fabs(x - (box.x + box.w)) <= tol;
	const bool nearT = std::fabs(y - box.y) <= tol;
	const bool nearB = std::fabs(y - (box.y + box.h)) <= tol;
	const bool nearCX = std::fabs(x - (box.x + box.w * 0.5f)) <= tol;
	const bool nearCY = std::fabs(y - (box.y + box.h * 0.5f)) <= tol;

	int edge = EDGE_NONE;
	if (nearL && (nearT || nearB || nearCY))
		edge |= EDGE_LEFT;
	if (nearR && (nearT || nearB || nearCY))
		edge |= EDGE_RIGHT;
	if (nearT && (nearL || nearR || nearCX))
		edge |= EDGE_TOP;
	if (nearB && (nearL || nearR || nearCX))
		edge |= EDGE_BOTTOM;
	return edge;
}

/* Les trois commandes travaillent en coordonnées de l'écran : une source
 * d'un groupe remplit bien l'écran, pas le cadre du groupe. */
void FitToCanvas(obs_scene_t *top, obs_sceneitem_t *item, uint32_t cw, uint32_t ch)
{
	if (IsPlaceholder(item)) {
		/* Taille inconnue : cadre plein écran, l'image s'y adaptera en
		 * gardant ses proportions. */
		SetWorldBox(top, item, Box{0.0f, 0.0f, float(cw), float(ch)});
		return;
	}
	/* Proportions de la source (après rognage) gardées, centrée. */
	float w = 0.0f;
	float h = 0.0f;
	if (!CroppedSourceSize(item, w, h))
		return;
	const float s = std::fmin(float(cw) / w, float(ch) / h);
	const float bw = w * s;
	const float bh = h * s;
	if (UsesBounds(item) && obs_sceneitem_get_bounds_type(item) == OBS_BOUNDS_STRETCH)
		obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_SCALE_INNER);
	SetWorldBox(top, item, Box{(float(cw) - bw) * 0.5f, (float(ch) - bh) * 0.5f, bw, bh});
}

void StretchToCanvas(obs_scene_t *top, obs_sceneitem_t *item, uint32_t cw, uint32_t ch)
{
	if (UsesBounds(item))
		obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_STRETCH);
	SetWorldBox(top, item, Box{0.0f, 0.0f, float(cw), float(ch)});
}

void CenterInCanvas(obs_scene_t *top, obs_sceneitem_t *item, uint32_t cw, uint32_t ch)
{
	Box box;
	if (!GetWorldBox(top, item, box))
		return;
	box.x = (float(cw) - box.w) * 0.5f;
	box.y = (float(ch) - box.h) * 0.5f;
	SetWorldBox(top, item, box);
}

void ResetTransform(obs_sceneitem_t *item)
{
	struct obs_sceneitem_crop crop = {};
	obs_sceneitem_set_crop(item, &crop);
	obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_NONE);
	obs_sceneitem_set_rot(item, 0.0f);
	obs_sceneitem_set_alignment(item, OBS_ALIGN_TOP | OBS_ALIGN_LEFT);
	struct vec2 scale;
	vec2_set(&scale, 1.0f, 1.0f);
	obs_sceneitem_set_scale(item, &scale);
	struct vec2 pos;
	vec2_set(&pos, 0.0f, 0.0f);
	obs_sceneitem_set_pos(item, &pos);
}

Transform GetTransform(obs_sceneitem_t *item)
{
	Transform t;
	obs_sceneitem_get_info2(item, &t.info);
	obs_sceneitem_get_crop(item, &t.crop);
	return t;
}

void SetTransform(obs_sceneitem_t *item, const Transform &t)
{
	obs_sceneitem_set_info2(item, &t.info);
	obs_sceneitem_set_crop(item, &t.crop);
}

/* OBS en mode Studio (« modifier les propriétés ») met à l'antenne des copies
 * privées des sources. On retrouve la source d'origine par son nom pour ne
 * jamais mettre une copie privée dans la vraie scène. */
static OBSSource PublicSource(obs_source_t *source)
{
	if (!source || !obs_obj_is_private(source))
		return OBSSource(source);
	const char *name = obs_source_get_name(source);
	OBSSourceAutoRelease pub = name && *name ? obs_get_source_by_name(name) : nullptr;
	return pub ? OBSSource(pub.Get()) : OBSSource(source);
}

void CopyLayout(obs_scene_t *from, obs_scene_t *to)
{
	if (!from || !to || from == to)
		return;

	struct Item {
		OBSSource source;
		Transform transform;
		bool visible;
		obs_sceneitem_t *item;
	};
	auto collect = [](obs_scene_t *scene) {
		std::vector<Item> items;
		obs_scene_enum_items(
			scene,
			[](obs_scene_t *, obs_sceneitem_t *it, void *param) {
				auto *list = static_cast<std::vector<Item> *>(param);
				list->push_back({PublicSource(obs_sceneitem_get_source(it)), GetTransform(it),
						 obs_sceneitem_visible(it), it});
				return true;
			},
			&items);
		return items;
	};

	std::vector<Item> src = collect(from);
	std::vector<Item> dst = collect(to);

	/* Les groupes d'OBS ne se partagent pas entre scènes : la copie à
	 * l'antenne a ses propres groupes. Deux groupes à la même place sont
	 * donc considérés comme le même, et leur contenu est recopié. */
	auto isGroup = [](const Item &it) {
		return obs_sceneitem_is_group(it.item);
	};
	auto same = [&](const Item &a, const Item &b) {
		return a.source.Get() == b.source.Get() || (isGroup(a) && isGroup(b));
	};
	auto copyItem = [&](const Item &from, obs_sceneitem_t *to) {
		SetTransform(to, from.transform);
		obs_sceneitem_set_visible(to, from.visible);
		if (obs_sceneitem_is_group(from.item) && obs_sceneitem_is_group(to) &&
		    obs_sceneitem_get_source(from.item) != obs_sceneitem_get_source(to))
			CopyLayout(obs_sceneitem_group_get_scene(from.item), obs_sceneitem_group_get_scene(to));
	};

	bool sameSources = src.size() == dst.size();
	for (size_t i = 0; sameSources && i < src.size(); i++)
		sameSources = same(src[i], dst[i]);

	if (sameSources) {
		for (size_t i = 0; i < src.size(); i++)
			copyItem(src[i], dst[i].item);
		return;
	}

	/* Sources ajoutées ou retirées : on reconstruit dans le même ordre.
	 * Les groupes existants sont gardés (dans l'ordre où ils
	 * apparaissent) au lieu d'être recréés. */
	std::vector<obs_sceneitem_t *> keptGroups;
	for (auto &d : dst) {
		if (isGroup(d))
			keptGroups.push_back(d.item);
		else
			obs_sceneitem_remove(d.item);
	}
	size_t nextGroup = 0;
	std::vector<obs_sceneitem_t *> order;
	for (auto &it : src) {
		obs_sceneitem_t *target = nullptr;
		if (isGroup(it)) {
			if (nextGroup < keptGroups.size())
				target = keptGroups[nextGroup++];
			else
				continue; /* un groupe ne peut pas être ajouté à une autre scène */
		} else {
			target = obs_scene_add(to, it.source);
		}
		if (!target)
			continue;
		copyItem(it, target);
		order.push_back(target);
	}
	for (; nextGroup < keptGroups.size(); nextGroup++)
		obs_sceneitem_remove(keptGroups[nextGroup]);
	for (size_t i = 0; i < order.size(); i++)
		obs_sceneitem_set_order_position(order[i], int(i));
}

obs_sceneitem_t *FrameAt(obs_scene_t *top, float x, float y)
{
	struct Ctx {
		obs_scene_t *top;
		float x, y;
		obs_sceneitem_t *found;
	} ctx{top, x, y, nullptr};
	auto check = [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
		auto *c = static_cast<Ctx *>(param);
		Box b;
		if (obs_sceneitem_visible(item) && FrameSource::IsItem(item) && GetWorldBox(c->top, item, b) &&
		    b.Contains(c->x, c->y))
			c->found = item;
		return true;
	};
	/* Du bas vers le haut : le dernier trouvé est le plus haut. */
	struct Outer {
		Ctx *ctx;
		bool (*check)(obs_scene_t *, obs_sceneitem_t *, void *);
	} outer{&ctx, check};
	obs_scene_enum_items(
		top,
		[](obs_scene_t *scene, obs_sceneitem_t *item, void *param) {
			auto *o = static_cast<Outer *>(param);
			if (obs_sceneitem_is_group(item)) {
				if (obs_sceneitem_visible(item))
					obs_scene_enum_items(obs_sceneitem_group_get_scene(item), o->check, o->ctx);
				return true;
			}
			return o->check(scene, item, o->ctx);
		},
		&outer);
	return ctx.found;
}

/* Contour en pointillés d'un cadre vide, toujours visible dans le studio. */
static void DrawDashedOutline(const Box &b, float px, uint32_t color)
{
	const float dash = 8.0f * px;
	const float t = 1.5f * px;
	for (float x = b.x; x < b.x + b.w; x += 2.0f * dash) {
		const float len = std::min(dash, b.x + b.w - x);
		DrawSolidRect(x, b.y, len, t, color);
		DrawSolidRect(x, b.y + b.h - t, len, t, color);
	}
	for (float y = b.y; y < b.y + b.h; y += 2.0f * dash) {
		const float len = std::min(dash, b.y + b.h - y);
		DrawSolidRect(b.x, y, t, len, color);
		DrawSolidRect(b.x + b.w - t, y, t, len, color);
	}
}

static void DrawFrames(obs_scene_t *top, float px)
{
	struct Ctx {
		obs_scene_t *top;
		float px;
	} ctx{top, px};
	auto draw = [](obs_scene_t *, obs_sceneitem_t *item, void *param) {
		auto *c = static_cast<Ctx *>(param);
		Box b;
		if (obs_sceneitem_visible(item) && FrameSource::IsItem(item) && GetWorldBox(c->top, item, b))
			DrawDashedOutline(b, c->px, FRAME_COLOR);
		return true;
	};
	struct Outer {
		Ctx *ctx;
		bool (*draw)(obs_scene_t *, obs_sceneitem_t *, void *);
	} outer{&ctx, draw};
	obs_scene_enum_items(
		top,
		[](obs_scene_t *scene, obs_sceneitem_t *item, void *param) {
			auto *o = static_cast<Outer *>(param);
			if (obs_sceneitem_is_group(item)) {
				if (obs_sceneitem_visible(item))
					obs_scene_enum_items(obs_sceneitem_group_get_scene(item), o->draw, o->ctx);
				return true;
			}
			return o->draw(scene, item, o->ctx);
		},
		&outer);
}

void DrawSelection(obs_scene_t *scene, int64_t itemId, float screenScale, uint32_t canvasW, uint32_t canvasH)
{
	if (!scene || screenScale <= 0.0f)
		return;

	const float px = 1.0f / screenScale; /* un pixel écran en unités canvas */
	const float cw = float(canvasW);
	const float ch = float(canvasH);

	/* Vidéos inactives (sans image) : cadre toujours visible. */
	obs_scene_enum_items(
		scene,
		[](obs_scene_t *, obs_sceneitem_t *item, void *param) {
			const float p = *static_cast<float *>(param);
			Box ph;
			if (obs_sceneitem_visible(item) && IsInactiveVideo(item) && GetBox(item, ph))
				DrawOutline(ph.x, ph.y, ph.w, ph.h, p, PLACEHOLDER_COLOR);
			return true;
		},
		const_cast<float *>(&px));

	/* Cadres (frames), même vides. */
	DrawFrames(scene, px);

	/* Source sélectionnée, au premier niveau ou dans un groupe. */
	obs_sceneitem_t *item = FindItem(scene, itemId);
	Box box;
	if (!item || !GetWorldBox(scene, item, box))
		return;

	/* Guides quand la source est centrée sur le canvas. */
	const float tol = 0.5f;
	if (std::fabs(box.x + box.w * 0.5f - cw * 0.5f) <= tol)
		DrawSolidRect(cw * 0.5f - 0.5f * px, 0.0f, px, ch, GUIDE_COLOR);
	if (std::fabs(box.y + box.h * 0.5f - ch * 0.5f) <= tol)
		DrawSolidRect(0.0f, ch * 0.5f - 0.5f * px, cw, px, GUIDE_COLOR);

	/* Orange si la source dépasse du cadre (sans la limiter). */
	const float eps = 0.5f;
	const bool outside = box.x < -eps || box.y < -eps || box.x + box.w > cw + eps || box.y + box.h > ch + eps;
	const uint32_t color = outside ? OUTSIDE_COLOR : SELECTION_COLOR;

	DrawOutline(box.x, box.y, box.w, box.h, 2.0f * px, color);

	const float hs = 8.0f * px;
	const float xs[3] = {box.x, box.x + box.w * 0.5f, box.x + box.w};
	const float ys[3] = {box.y, box.y + box.h * 0.5f, box.y + box.h};
	for (int ix = 0; ix < 3; ix++) {
		for (int iy = 0; iy < 3; iy++) {
			if (ix == 1 && iy == 1)
				continue;
			DrawSolidRect(xs[ix] - hs * 0.5f - px, ys[iy] - hs * 0.5f - px, hs + 2.0f * px, hs + 2.0f * px,
				      color);
			DrawSolidRect(xs[ix] - hs * 0.5f, ys[iy] - hs * 0.5f, hs, hs, HANDLE_COLOR);
		}
	}
}

/* Plusieurs sources : contour fin de chacune, poignées sur le cadre qui
 * les englobe toutes. */
bool UnionWorldBox(obs_scene_t *top, const std::vector<int64_t> &ids, Box &box)
{
	bool any = false;
	for (int64_t id : ids) {
		obs_sceneitem_t *item = FindItem(top, id);
		Box b;
		if (!item || !GetWorldBox(top, item, b))
			continue;
		if (!any) {
			box = b;
			any = true;
			continue;
		}
		const float x2 = std::max(box.x + box.w, b.x + b.w);
		const float y2 = std::max(box.y + box.h, b.y + b.h);
		box.x = std::min(box.x, b.x);
		box.y = std::min(box.y, b.y);
		box.w = x2 - box.x;
		box.h = y2 - box.y;
	}
	return any;
}

void DrawMultiSelection(obs_scene_t *scene, const std::vector<int64_t> &ids, float screenScale, uint32_t canvasW,
			uint32_t canvasH)
{
	if (!scene || screenScale <= 0.0f || ids.empty())
		return;
	const float px = 1.0f / screenScale;
	for (int64_t id : ids) {
		obs_sceneitem_t *item = FindItem(scene, id);
		Box b;
		if (item && GetWorldBox(scene, item, b))
			DrawOutline(b.x, b.y, b.w, b.h, 1.0f * px, SELECTION_COLOR);
	}
	Box box;
	if (!UnionWorldBox(scene, ids, box))
		return;
	const float cw = float(canvasW);
	const float ch = float(canvasH);
	const float eps = 0.5f;
	const bool outside = box.x < -eps || box.y < -eps || box.x + box.w > cw + eps || box.y + box.h > ch + eps;
	const uint32_t color = outside ? OUTSIDE_COLOR : SELECTION_COLOR;
	DrawOutline(box.x, box.y, box.w, box.h, 2.0f * px, color);
	const float hs = 8.0f * px;
	const float xs[3] = {box.x, box.x + box.w * 0.5f, box.x + box.w};
	const float ys[3] = {box.y, box.y + box.h * 0.5f, box.y + box.h};
	for (int ix = 0; ix < 3; ix++) {
		for (int iy = 0; iy < 3; iy++) {
			if (ix == 1 && iy == 1)
				continue;
			DrawSolidRect(xs[ix] - hs * 0.5f - px, ys[iy] - hs * 0.5f - px, hs + 2.0f * px, hs + 2.0f * px,
				      color);
			DrawSolidRect(xs[ix] - hs * 0.5f, ys[iy] - hs * 0.5f, hs, hs, HANDLE_COLOR);
		}
	}
}

} // namespace SceneEditor
