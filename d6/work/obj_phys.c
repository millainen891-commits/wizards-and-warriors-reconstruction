#include <math.h>
#include "effect.h"
#include "graphobj.h"
#include "model.h"
#include "terrain.h"
#include "collide.h"
#include "d6glob.h"
#include "olist.h"
#include "vector.h"
#include "obj_phys.h"

#define VectorSet(v, x, y, z) { v[0] = x; v[1] = y; v[2] = z; }

#define OHULL_TOP (0)
#define OHULL_BOTTOM (1)
#define OHULL_SOUTH (2)
#define OHULL_NORTH (3)
#define OHULL_EAST (4)
#define OHULL_WEST (5)
#define OHULL_NUMOF (6)

#define SQRT_HALF (0.7071067812)
#define OBJ_EPSILON (0.5)
#define OBJ_DEPTH (4096.0)

int g_collNumSkipObj = 0, g_oskip = 0;
GraphObj *g_SkipObj = 0;
int g_ohit_top = 0, g_ohit_bottom = 0;
static vec3_t obj_clippad[2] = {
	{ -128, -128, -128 },
	{ 128, 128, 128 }
};

static vec3_t ohull_norms[OHULL_NUMOF] = {
	{ 0, 1, 0 },
	{ 0, -1, 0 },
	{ 0, 0, 1 },
	{ 0, 0, -1 },
	{ 1, 0, 0 },
	{ -1, 0, 0 }
};

static vec3_t ohull_Onorms[OHULL_NUMOF] = {
	{ 0, 1, 0 },
	{ 0, -1, 0 },
	{ 0, 0, 1 },
	{ 0, 0, -1 },
	{ 1, 0, 0 },
	{ -1, 0, 0 }
};

static vec3_t ohull_Dnorms[OHULL_NUMOF] = {
	{ 0, 1, 0 },
	{ 0, -1, 0 },
	{ 0.70710678f, 0, 0.70710678f },
	{ -0.70710678f, 0, -0.70710678f },
	{ 0.70710678f, 0, -0.70710678f },
	{ -0.70710678f, 0, 0.70710678f }
};

static float ohull_dists[OHULL_NUMOF] = { 0 };
static int ohull_nodes[OHULL_NUMOF][2] = {
	{ CONTENTS_EMPTY, 1 },
	{ CONTENTS_EMPTY, 2 },
	{ CONTENTS_EMPTY, 3 },
	{ CONTENTS_EMPTY, 4 },
	{ CONTENTS_EMPTY, 5 },
	{ CONTENTS_EMPTY, CONTENTS_SOLID }
};

float g_ohit_mindist = 0;
static vec3_t obj_localpad[2];
GraphObj *g_collSkipObj[32];

int SkipThisObject(void)
{
	return 0;
}

int AddObjectToSkipList(void)
{
	return -1;
}

void obj_SetMoveBounds(vec3_t bounds[2], const vec3_t start, const vec3_t end)
{
	int i;

	for (i = 0; i < 3; i++) {
		bounds[0][i] = 999999;
		bounds[1][i] = -999999;
	}
	for (i = 0; i < 3; i++) {
		if (start[i] < bounds[0][i])
			bounds[0][i] = start[i];
		if (start[i] > bounds[1][i])
			bounds[1][i] = start[i];
		if (end[i] < bounds[0][i])
			bounds[0][i] = end[i];
		if (end[i] > bounds[1][i])
			bounds[1][i] = end[i];
	}
	VectorAdd(bounds[0], obj_clippad[0], bounds[0]);
	VectorAdd(bounds[1], obj_clippad[1], bounds[1]);
}

static int obj_hitfound;

int SM_obj_ObjInBounds(vec3_t bounds[2], GraphObj *obj, float scale)
{
	int i;
	vec3_t maxs, mins;

	for (i = 0; i < 3; i++) {
		if (i == 1) {
			mins[i] = obj->collBase[i] - obj->model->height;
			maxs[i] = obj->collBase[i] + obj->model->height;
		} else {
			mins[i] = obj->collBase[i] - scale * obj->model->radius * SQRT_HALF;
			maxs[i] = obj->collBase[i] + scale * obj->model->radius * SQRT_HALF;
		}
	}
	VectorAdd(mins, obj_localpad[0], mins);
	VectorAdd(maxs, obj_localpad[1], maxs);
	for (i = 0; i < 3; i++) {
		if (maxs[i] < bounds[0][i])
			return 0;
		if (mins[i] > bounds[1][i])
			return 0;
	}
	return 1;
}

int obj_ObjInBounds(vec3_t bounds[2], GraphObj *obj)
{
	int i;
	vec3_t maxs, mins;

	for (i = 0; i < 3; i++) {
		if (i == 1) {
			mins[i] = obj->collBase[i] - obj->model->height;
			maxs[i] = obj->collBase[i] + obj->model->height;
		} else {
			mins[i] = obj->collBase[i] - obj->model->radius * SQRT_HALF;
			maxs[i] = obj->collBase[i] + obj->model->radius * SQRT_HALF;
		}
	}
	VectorAdd(mins, obj_localpad[0], mins);
	VectorAdd(maxs, obj_localpad[1], maxs);
	for (i = 0; i < 3; i++) {
		if (maxs[i] < bounds[0][i])
			return 0;
		if (mins[i] > bounds[1][i])
			return 0;
	}
	return 1;
}

float obj_vecdist(vec3_t v)
{
	int i;
	float dist;

	dist = 0;
	for (i = 0; i < 3; i++)
		dist += v[i] * v[i];
	return dist;
}

int obj_SplitSegment(int plane, vec3_t start, vec3_t end, vec3_t split)
{
	int counts[3], sides[2];
	float dists[2], frac;

	counts[0] = counts[1] = counts[2] = 0;
	dists[0] = DotProduct(start, ohull_norms[plane]);
	dists[0] -= ohull_dists[plane];
	if (dists[0] > SPLIT_EPSILON)
		sides[0] = SIDE_FRONT;
	else if (dists[0] < -SPLIT_EPSILON)
		sides[0] = SIDE_BACK;
	else
		sides[0] = SIDE_ON;
	counts[sides[0]]++;
	dists[1] = DotProduct(end, ohull_norms[plane]);
	dists[1] -= ohull_dists[plane];
	if (dists[1] > SPLIT_EPSILON)
		sides[1] = SIDE_FRONT;
	else if (dists[1] < -SPLIT_EPSILON)
		sides[1] = SIDE_BACK;
	else
		sides[1] = SIDE_ON;
	counts[sides[1]]++;
	if (!counts[SIDE_BACK])
		return SPLIT_FRONT;
	if (!counts[SIDE_FRONT])
		return SPLIT_BACK;
	frac = dists[0] / (dists[0] - dists[1]);
	VectorSubtract(end, start, split);
	VectorScale(split, frac, split);
	VectorAdd(split, start, split);
	if (sides[0] != SIDE_BACK)
		return SPLIT_FRONTBACK;
	return SPLIT_BACKFRONT;
}

static float *obj_hitpoint;
static int obj_splitval;
static int obj_hitplane;

void obj_ClipToHull_r(vec3_t start, vec3_t end, int plane, int node)
{
	vec3_t mid;

	if (obj_hitfound)
		return;
	if (node < 0) {
		if (node == CONTENTS_SOLID) {
			obj_hitplane = plane;
			obj_hitfound = 1;
			VectorCopy(start, obj_hitpoint);
		}
		return;
	}
	obj_splitval = obj_SplitSegment(node, start, end, mid);
	if (obj_splitval == SPLIT_FRONT) {
		obj_ClipToHull_r(start, end, plane, ohull_nodes[node][0]);
	} else if (obj_splitval == SPLIT_BACK) {
		obj_ClipToHull_r(start, end, plane, ohull_nodes[node][1]);
	} else if (obj_splitval == SPLIT_FRONTBACK) {
		obj_ClipToHull_r(start, mid, plane, ohull_nodes[node][0]);
		obj_ClipToHull_r(mid, end, node, ohull_nodes[node][1]);
	} else if (obj_splitval == SPLIT_BACKFRONT) {
		obj_ClipToHull_r(start, mid, plane, ohull_nodes[node][1]);
		obj_ClipToHull_r(mid, end, node, ohull_nodes[node][0]);
	}
}

void obj_MakeHullDists(GraphObj *obj)
{
	ohull_dists[OHULL_TOP] = obj->collBase[1] + obj->model->height + obj_localpad[1][1];
	if (obj->flags & OBJF_DEEPHULL)
		ohull_dists[OHULL_BOTTOM] = -(obj->collBase[1] - obj->model->height - OBJ_DEPTH + obj_localpad[0][1]);
	else
		ohull_dists[OHULL_BOTTOM] = -(obj->collBase[1] - obj->model->height + obj_localpad[0][1]);
	ohull_dists[OHULL_SOUTH] = obj->collBase[2] + obj->model->radius * SQRT_HALF + obj_localpad[1][2];
	ohull_dists[OHULL_NORTH] = -(obj->collBase[2] - obj->model->radius * SQRT_HALF + obj_localpad[0][2]);
	ohull_dists[OHULL_EAST] = obj->collBase[0] + obj->model->radius * SQRT_HALF + obj_localpad[1][0];
	ohull_dists[OHULL_WEST] = -(obj->collBase[0] - obj->model->radius * SQRT_HALF + obj_localpad[0][0]);
}

float obj_HitDist(GraphObj *obj, vec3_t start, vec3_t end)
{
	vec3_t hit, delta;
	float dist;

	obj_MakeHullDists(obj);
	obj_hitfound = 0;
	obj_hitpoint = hit;
	obj_ClipToHull_r(start, end, HITPLANE_START, 0);
	if (!obj_hitfound || obj_hitplane < 0) {
		dist = -1;
	} else {
		VectorSubtract(hit, start, delta);
		dist = obj_vecdist(delta);
	}
	return dist;
}

static void fwall_SetNormals(int diagonal)
{
	int i;
	float k;

	if (diagonal) {
		k = sqrt(0.5);
		VectorSet(ohull_norms[OHULL_TOP], 0, 1, 0);
		VectorSet(ohull_norms[OHULL_BOTTOM], 0, -1, 0);
		VectorSet(ohull_norms[OHULL_SOUTH], k, 0, k);
		VectorSet(ohull_norms[OHULL_NORTH], -k, 0, -k);
		VectorSet(ohull_norms[OHULL_EAST], k, 0, -k);
		VectorSet(ohull_norms[OHULL_WEST], -k, 0, k);
	} else {
		for (i = 0; i < OHULL_NUMOF; i++) {
			VectorCopy(ohull_Onorms[i], ohull_norms[i]);
		}
	}
}

int fwall_MakeHullDists(const vec3_t pos, u8 flags)
{
	vec3_t corner;

	ohull_dists[OHULL_TOP] = pos[1] + OBJ_DEPTH + obj_localpad[1][1];
	ohull_dists[OHULL_BOTTOM] = -(pos[1] - OBJ_DEPTH + obj_localpad[0][1]);
	if ((flags & TILE_BLOCK) == TILE_BLOCK || !(flags & TILE_BLOCK)) {
		ohull_dists[OHULL_SOUTH] = pos[2] + 1024.0 + 512.0;
		ohull_dists[OHULL_NORTH] = -(pos[2] - 512.0);
		ohull_dists[OHULL_EAST] = pos[0] + 1024.0 + 512.0;
		ohull_dists[OHULL_WEST] = -(pos[0] - 512.0);
		return 0;
	}
	fwall_SetNormals(1);
	VectorCopy(pos, corner);
	ohull_dists[OHULL_NORTH] = DotProduct(ohull_Dnorms[OHULL_NORTH], corner);
	corner[0] += TILE_SIZE;
	ohull_dists[OHULL_EAST] = DotProduct(ohull_Dnorms[OHULL_EAST], corner);
	corner[2] += TILE_SIZE;
	ohull_dists[OHULL_SOUTH] = DotProduct(ohull_Dnorms[OHULL_SOUTH], corner);
	corner[0] -= TILE_SIZE;
	ohull_dists[OHULL_WEST] = DotProduct(ohull_Dnorms[OHULL_WEST], corner);
	return 1;
}

float fwall_HitDist(vec3_t pos, vec3_t start, vec3_t end, u8 flags)
{
	int diagonal;
	vec3_t hit, delta;
	float dist;

	diagonal = fwall_MakeHullDists(pos, flags);
	obj_hitfound = 0;
	obj_hitpoint = hit;
	obj_ClipToHull_r(start, end, HITPLANE_START, 0);
	if (diagonal)
		fwall_SetNormals(0);
	if (!obj_hitfound || obj_hitplane < 0) {
		dist = -1;
	} else {
		VectorSubtract(hit, start, delta);
		dist = obj_vecdist(delta);
	}
	return dist;
}

int ObjectCollision_nof(GraphObj *self, vec3_t start, int outside)
{
	float best;
	long i;
	vec3_t move, wallpos;
	int x, cz, monster, maxx;
	float d1;
	int tx, wallhit, minz, z, cx;
	vec3_t delta;
	GraphObj *nearest;
	u8 wallflags;
	float walldist, d2;
	int maxz;
	vec3_t saved_end, tilepos;
	int fauna, wallplane, plane, skip;
	float frac;
	vec3_t bounds[2];
	int diagonal, tz;
	float dist;
	vec3_t saved_start;
	Tile *tile;
	GraphObj *obj;

	wallflags = 0;
	VectorSubtract(self->collBase, start, move);
	for (i = 0; i < 3; i++) {
		if (fabs(move[i]) <= OBJ_EPSILON)
			move[i] = 0;
	}
	if (move[0] == 0 && move[1] == 0 && move[2] == 0)
		return 0;
	VectorAdd(start, move, self->collBase);
	best = obj_vecdist(move);
	if (best <= 0)
		return 0;

	fauna = 0;
	if ((self->objID & OBJID_MONSTER) && (gMonster[self->objID & OBJID_INDEX].flags & MONF_FAUNA))
		fauna = 1;
	wallhit = 0;
	nearest = 0;
	plane = -1;
	obj_SetMoveBounds(bounds, start, self->collBase);
	obj_localpad[0][0] = -(self->model->radius * SQRT_HALF);
	obj_localpad[0][1] = -self->model->height;
	obj_localpad[0][2] = obj_localpad[0][0];
	obj_localpad[1][0] = self->model->radius * SQRT_HALF;
	obj_localpad[1][1] = self->model->height;
	obj_localpad[1][2] = obj_localpad[1][0];
	VectorAdd(bounds[0], obj_localpad[0], bounds[0]);
	VectorAdd(bounds[1], obj_localpad[1], bounds[1]);
	VectorCopy(start, saved_start);
	VectorCopy(self->collBase, saved_end);

	if (outside) {
		z = (int)saved_start[2] >> TILE_SHIFT;
		x = (int)saved_start[0] >> TILE_SHIFT;
		Terrain_XYToTile(gTerrain, x, z);
		outside = (int)bounds[0][0] >> TILE_SHIFT;
		minz = (int)bounds[0][2] >> TILE_SHIFT;
		maxx = (int)bounds[1][0] >> TILE_SHIFT;
		maxz = (int)bounds[1][2] >> TILE_SHIFT;
		for (tx = outside - 1; tx <= maxx + 1; tx++) {
			for (tz = minz - 1; tz <= maxz + 1; tz++) {
				if (tx < 0 || tz < 0 || tx >= gTerrain->width || tz >= gTerrain->height)
					continue;
				tile = Terrain_XYToTile(gTerrain, tx, tz);
				if (!tile->flags)
					continue;
				tilepos[0] = tx * TILE_SIZE;
				tilepos[1] = tile->height;
				tilepos[2] = tz * TILE_SIZE;
				walldist = fwall_HitDist(tilepos, start, self->collBase, tile->flags);
				if (walldist < 0 || walldist >= best)
					continue;
				best = walldist;
				wallplane = obj_hitplane;
				VectorCopy(tilepos, wallpos);
				wallflags = tile->flags;
				wallhit = 1;
			}
		}
	}

	VectorCopy(saved_start, start);
	VectorCopy(saved_end, self->collBase);
	OListXZ(start, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, z); obj; obj = FindOListNext(obj)) {
				if (obj == self || (obj->objID & OBJID_ITEM))
					continue;
				skip = 0;
				if (obj->rot || obj->model->radius < 1.0f) {
					skip = 1;
				} else if (obj->objID & OBJID_MONSTER) {
					monster = obj->objID & OBJID_INDEX;
					if (fauna) {
						if (!gMonster[monster].active || !(gMonster[monster].flags & MONF_FAUNA))
							skip = 1;
					} else if (!gMonster[monster].active || gMonster[monster].status >= STATUS_DEAD ||
						(!fauna && (gMonster[monster].flags & MONF_FAUNA)) ||
						(gMonster[monster].flags & MONF_FOLLOWER) || gMonster[monster].mount != -1) {
						skip = 1;
					}
				}
				if (skip)
					continue;
				if (!obj_ObjInBounds(bounds, obj))
					continue;
				dist = obj_HitDist(obj, start, self->collBase);
				if (dist < 0 || dist >= best)
					continue;
				best = dist;
				plane = obj_hitplane;
				nearest = obj;
			}
		}
	}

	if (nearest) {
		float bias;

		obj_MakeHullDists(nearest);
		d1 = DotProduct(start, ohull_norms[plane]);
		d2 = DotProduct(self->collBase, ohull_norms[plane]);
		g_ohit_top = plane == OHULL_TOP;
		g_ohit_bottom = plane == OHULL_BOTTOM;
		bias = d1 - ohull_dists[plane] <= 0 ? -0.5f : 0.5f;
		frac = (ohull_dists[plane] + bias - d1) / (d2 - d1);
		VectorSubtract(self->collBase, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(delta, start, self->collBase);
		return nearest->objID;
	}
	if (wallhit) {
		float bias;

		diagonal = fwall_MakeHullDists(wallpos, wallflags);
		d1 = DotProduct(start, ohull_norms[wallplane]);
		d2 = DotProduct(self->collBase, ohull_norms[wallplane]);
		bias = d1 - ohull_dists[wallplane] <= 0 ? -0.5f : 0.5f;
		frac = (ohull_dists[wallplane] + bias - d1) / (d2 - d1);
		if (diagonal)
			fwall_SetNormals(0);
		VectorSubtract(self->collBase, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(delta, start, self->collBase);
		return -1;
	}
	return 0;
}

static int InObjSpace(const vec3_t point, const Monster *monster)
{
	GraphObj *obj;
	vec3_t mins, maxs;
	int i;

	obj = monster->object;
	for (i = 0; i < 3; i++) {
		if (i == 1) {
			mins[i] = obj->collBase[i] - obj->model->height;
			maxs[i] = obj->collBase[i] + obj->model->height;
		} else {
			mins[i] = obj->collBase[i] - obj->model->radius * SQRT_HALF;
			maxs[i] = obj->collBase[i] + obj->model->radius * SQRT_HALF;
		}
	}
	for (i = 0; i < 3; i++) {
		if (point[i] > maxs[i])
			return 0;
		if (point[i] < mins[i])
			return 0;
	}
	return 1;
}

int SM_ObjectCollision_nof(GraphObj *self, vec3_t origin, vec3_t end, float radius, float height,
						   int outside, int source, int target, int filters)
{
	int endz, diagonal, endx, cz, plane;
	GraphObj *obj, *nearest;
	u8 wallflags = 0;
	vec3_t delta, wallpos;
	float d1;
	vec3_t saved_start, start;
	float frac, dist, d2;
	vec3_t bounds[2], saved_end;
	long i;
	float best;
	int lastx, skip;
	long wallplane;
	int wallhit, x, lastz, cx, monster, z;
	vec3_t move;

	VectorCopy(origin, start);

	if (source >= 0 && !gMonster[source].active)
		source = -1;
	if (target != -1) {
		if (!gMonster[target].active)
			target = -1;
		else if (InObjSpace(start, &gMonster[target]))
			return gMonster[target].object->objID;
	}

	if (target != -1 && source >= 0) {
		vec3_t to;
		float range;
		vec3_t from;
		float dist;

		VectorCopy(gMonster[source].position, from);
		VectorCopy(gMonster[target].position, to);
		Vec3_SubVec3Copy(to, from, move);
		range = VectorMagnitude(move);
		if (range > 2048.0f) {
			Vec3_SubVec3Copy(from, start, move);
			dist = VectorMagnitude(move);
			if (dist < range * 0.33) {
				Vec3_SubVec3Copy(end, start, move);
				dist = VectorMagnitude(move);
				if (dist < range * 0.33)
					return 0;
				Vec3_SubVec3Copy(to, from, move);
				VectorNormalize(move);
				Vec3_MulScalar(move, range * 0.33);
				Vec3_AddVec3(start, move);
			}
		}
	}

	VectorSubtract(end, start, move);
	for (i = 0; i < 3; i++) {
		if (fabs(move[i]) <= OBJ_EPSILON)
			move[i] = 0;
	}
	if (move[0] == 0 && move[1] == 0 && move[2] == 0)
		return 0;
	VectorAdd(start, move, end);
	best = obj_vecdist(move);
	if (best <= 0)
		return 0;

	wallhit = 0;
	nearest = 0;
	plane = -1;
	obj_SetMoveBounds(bounds, start, end);
	obj_localpad[0][0] = -(radius * SQRT_HALF);
	obj_localpad[0][1] = -height;
	obj_localpad[0][2] = obj_localpad[0][0];
	obj_localpad[1][0] = radius * SQRT_HALF;
	obj_localpad[1][1] = height;
	obj_localpad[1][2] = obj_localpad[1][0];
	VectorAdd(bounds[0], obj_localpad[0], bounds[0]);
	VectorAdd(bounds[1], obj_localpad[1], bounds[1]);
	VectorCopy(start, saved_start);
	VectorCopy(end, saved_end);

	if (outside) {
		int minx, tz, minz, maxx, tx, maxz;
		Tile *tile;
		float dist;
		vec3_t tilepos;

		Terrain_XYToTile(gTerrain, (int)saved_start[0] >> TILE_SHIFT, (int)saved_start[2] >> TILE_SHIFT);
		minx = (int)bounds[0][0] >> TILE_SHIFT;
		minz = (int)bounds[0][2] >> TILE_SHIFT;
		maxx = (int)bounds[1][0] >> TILE_SHIFT;
		maxz = (int)bounds[1][2] >> TILE_SHIFT;
		for (tx = minx - 1; tx <= maxx + 1; tx++) {
			for (tz = minz - 1; tz <= maxz + 1; tz++) {
				if (tx < 0 || tz < 0 || tx >= gTerrain->width || tz >= gTerrain->height)
					continue;
				tile = Terrain_XYToTile(gTerrain, tx, tz);
				if (!tile->flags)
					continue;
				tilepos[0] = tx * TILE_SIZE;
				tilepos[1] = tile->height;
				tilepos[2] = tz * TILE_SIZE;
				dist = fwall_HitDist(tilepos, start, end, tile->flags);
				if (dist < 0 || dist >= best)
					continue;
				best = dist;
				wallplane = obj_hitplane;
				VectorCopy(tilepos, wallpos);
				wallflags = tile->flags;
				wallhit = 1;
			}
		}
	}

	VectorCopy(saved_start, start);
	VectorCopy(saved_end, end);
	OListXZ(start, &cx, &cz);
	lastz = cz;
	lastx = cx;
	OListXZ(end, &endx, &endz);
	if (lastx < endx)
		lastx = endx;
	if (endx < cx)
		cx = endx;
	if (lastz < endz)
		lastz = endz;
	if (endz < cz)
		cz = endz;
	for (z = cz - 1; z <= lastz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= lastx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, z); obj; obj = FindOListNext(obj)) {
				int inside;

				monster = -1;
				if (obj->objID & OBJID_ITEM)
					continue;
				skip = 0;
				if ((filters & EFXF_SKIPPROP) && (obj->objID & OBJID_PROP))
					skip = 1;
				if (obj->rot || obj->model->radius < 1.0) {
					skip = 1;
				} else if (obj->objID & OBJID_MONSTER) {
					monster = obj->objID & OBJID_INDEX;
					if (monster != target) {
						if (!gMonster[monster].active || gMonster[monster].status >= STATUS_DEAD ||
						    (gMonster[monster].flags & MONF_FOLLOWER) || gMonster[monster].mount != -1)
							skip = 1;
						if (monster == source)
							skip = 1;
					}
				}
				if (skip)
					continue;
				if (monster != -1 && target != -1) {
					if (monster != target)
						inside = SM_obj_ObjInBounds(bounds, obj, 0.33f);
					else
						inside = SM_obj_ObjInBounds(bounds, obj, 1.7f);
				} else
					inside = SM_obj_ObjInBounds(bounds, obj, 1.0f);
				if (!inside)
					continue;
				dist = obj_HitDist(obj, start, end);
				if (dist < 0 || dist >= best)
					continue;
				best = dist;
				plane = obj_hitplane;
				nearest = obj;
			}
		}
	}

	if (nearest) {
		float bias;

		if ((nearest->objID & OBJID_MONSTER) && (nearest->objID & OBJID_INDEX) == target) {
			vec3_t pos;

			VectorCopy(gMonster[nearest->objID & OBJID_INDEX].position, pos);
			pos[1] += gMonster[nearest->objID & OBJID_INDEX].height * 0.75;
			VectorCopy(pos, end);
			return nearest->objID;
		}
		obj_MakeHullDists(nearest);
		d1 = DotProduct(start, ohull_norms[plane]);
		d2 = DotProduct(end, ohull_norms[plane]);
		g_ohit_top = plane == OHULL_TOP;
		g_ohit_bottom = plane == OHULL_BOTTOM;
		bias = d1 - ohull_dists[plane] <= 0 ? -0.5f : 0.5f;
		frac = (ohull_dists[plane] + bias - d1) / (d2 - d1);
		VectorSubtract(end, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(delta, start, end);
		return nearest->objID;
	}
	if (wallhit) {
		float d1, bias;

		diagonal = fwall_MakeHullDists(wallpos, wallflags);
		d1 = DotProduct(start, ohull_norms[wallplane]);
		d2 = DotProduct(end, ohull_norms[wallplane]);
		bias = d1 - ohull_dists[wallplane] <= 0 ? -0.5f : 0.5f;
		frac = (ohull_dists[wallplane] + bias - d1) / (d2 - d1);
		if (diagonal)
			fwall_SetNormals(0);
		VectorSubtract(end, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(delta, start, end);
		return -1;
	}
	return 0;
}

int ObjectCollision_f(GraphObj *self, vec3_t start, int outside)
{
	vec3_t wallpos, tilepos, move;
	int wallplane, z, cx, wallhit, cz, plane, skip;
	vec3_t saved_end, bounds[2], saved_start;
	GraphObj *nearest, *obj;
	u8 wallflags;
	int x, fauna, i;
	float dist;

	wallflags = 0;
	VectorSubtract(self->collBase, start, move);
	i = 0;
	while (i < 3) {
		if (fabs(move[i]) <= OBJ_EPSILON)
			move[i] = 0;
		i++;
	}
	if (move[0] == 0 && move[1] == 0 && move[2] == 0)
		return -2;
	VectorAdd(start, move, self->collBase);
	g_ohit_mindist = obj_vecdist(move);
	if (g_ohit_mindist <= 0)
		return 0;

	wallhit = 0;
	nearest = 0;
	plane = -1;
	fauna = 0;
	if ((self->objID & OBJID_MONSTER) && (gMonster[self->objID & OBJID_INDEX].flags & MONF_FAUNA))
		fauna = 1;
	obj_SetMoveBounds(bounds, start, self->collBase);
	obj_localpad[0][0] = -(self->model->radius * SQRT_HALF);
	obj_localpad[0][1] = -self->model->height;
	obj_localpad[0][2] = obj_localpad[0][0];
	obj_localpad[1][0] = self->model->radius * SQRT_HALF;
	obj_localpad[1][1] = self->model->height;
	obj_localpad[1][2] = obj_localpad[1][0];
	VectorAdd(bounds[0], obj_localpad[0], bounds[0]);
	VectorAdd(bounds[1], obj_localpad[1], bounds[1]);
	VectorCopy(start, saved_start);
	VectorCopy(self->collBase, saved_end);

	if (outside) {
		int tx, tz, minx, maxx, minz, maxz;
		float dist;
		Tile *tile;

		Terrain_XYToTile(gTerrain, (int)saved_start[0] >> TILE_SHIFT, (int)saved_start[2] >> TILE_SHIFT);
		minx = (int)bounds[0][0] >> TILE_SHIFT;
		minz = (int)bounds[0][2] >> TILE_SHIFT;
		maxx = (int)bounds[1][0] >> TILE_SHIFT;
		maxz = (int)bounds[1][2] >> TILE_SHIFT;
		for (tx = minx - 1; tx <= maxx + 1; tx++) {
			for (tz = minz - 1; tz <= maxz + 1; tz++) {
				if (tx < 0 || tz < 0 || tx >= gTerrain->width || tz >= gTerrain->height)
					continue;
				tile = Terrain_XYToTile(gTerrain, tx, tz);
				if (!tile->flags)
					continue;
				tilepos[0] = tx * TILE_SIZE;
				tilepos[1] = tile->height;
				tilepos[2] = tz * TILE_SIZE;
				dist = fwall_HitDist(tilepos, start, self->collBase, tile->flags);
				if (dist < 0 || dist >= g_ohit_mindist)
					continue;
				g_ohit_mindist = dist;
				wallplane = obj_hitplane;
				VectorCopy(tilepos, wallpos);
				wallflags = tile->flags;
				wallhit = 1;
			}
		}
	}

	VectorCopy(saved_start, start);
	VectorCopy(saved_end, self->collBase);
	OListXZ(start, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, z); obj; obj = FindOListNext(obj)) {
				if (obj == self || (obj->objID & OBJID_ITEM))
					continue;
				skip = 0;
				if (obj->rot || obj->model->radius < 1.0) {
					skip = 1;
				} else if (obj->objID & OBJID_MONSTER) {
					int monster;

					monster = obj->objID & OBJID_INDEX;
					if (fauna) {
						if (!gMonster[monster].active || !(gMonster[monster].flags & MONF_FAUNA))
							skip = 1;
					} else if (!gMonster[monster].active || gMonster[monster].status >= STATUS_DEAD ||
						(!fauna && (gMonster[monster].flags & MONF_FAUNA)) ||
						(gMonster[monster].flags & MONF_FOLLOWER) || gMonster[monster].mount != -1) {
						skip = 1;
					}
				}
				if (skip)
					continue;
				if (!obj_ObjInBounds(bounds, obj))
					continue;
				dist = obj_HitDist(obj, start, self->collBase);
				if (dist < 0 || dist >= g_ohit_mindist)
					continue;
				g_ohit_mindist = dist;
				plane = obj_hitplane;
				nearest = obj;
			}
		}
	}

	if (nearest) {
		float offset;

		obj_MakeHullDists(nearest);
		offset = DotProduct(self->collBase, ohull_norms[plane]) - ohull_dists[plane];
		offset = -offset;
		g_ohit_top = plane == OHULL_TOP;
		g_ohit_bottom = plane == OHULL_BOTTOM;
		if (offset < 0)
			offset += -0.5;
		else
			offset += 0.5;
		VectorScale(ohull_norms[plane], offset, move);
		VectorAdd(move, self->collBase, self->collBase);
		ObjectCollision_nof(self, start, outside);
		return nearest->objID;
	}
	if (wallhit) {
		float offset;
		int diagonal;

		diagonal = fwall_MakeHullDists(wallpos, wallflags);
		offset = DotProduct(self->collBase, ohull_norms[wallplane]) - ohull_dists[wallplane];
		offset = -offset;
		if (offset < 0)
			offset += -0.5;
		else
			offset += 0.5;
		VectorScale(ohull_norms[wallplane], offset, move);
		VectorAdd(move, self->collBase, self->collBase);
		if (diagonal)
			fwall_SetNormals(0);
		ObjectCollision_nof(self, start, outside);
		return -1;
	}
	return 0;
}

int Point2StaticObj(GraphObj *self, vec3_t start, vec3_t end, int outside)
{
	int minx, diagonal, z, x;
	float d2;
	vec3_t wallpos, tilepos, bounds[2], delta;
	int wallplane, maxx, cx, minz, maxz, plane, skip;
	float frac, bias;
	u8 wallflags;
	vec3_t saved_end, saved_start, move;
	GraphObj *obj, *nearest;
	float dist, best, d1;
	int wallhit, cz;
	Tile *tile;

	VectorSubtract(end, start, move);
	best = obj_vecdist(move);
	if (best <= 0)
		return 0;
	wallhit = 0;
	nearest = 0;
	plane = -1;
	obj_SetMoveBounds(bounds, start, end);
	obj_localpad[0][0] = -256;
	obj_localpad[0][1] = 0;
	obj_localpad[0][2] = obj_localpad[0][0];
	obj_localpad[1][0] = 256;
	obj_localpad[1][1] = 0;
	obj_localpad[1][2] = obj_localpad[1][0];
	bounds[0][0] += obj_localpad[0][0];
	bounds[0][2] += obj_localpad[0][2];
	bounds[1][0] += obj_localpad[1][0];
	bounds[1][2] += obj_localpad[1][2];
	VectorCopy(start, saved_start);
	VectorCopy(end, saved_end);
	if (outside) {
		Terrain_XYToTile(gTerrain, (int)start[0] >> TILE_SHIFT, (int)start[2] >> TILE_SHIFT);
		minx = (int)bounds[0][0] >> TILE_SHIFT;
		minz = (int)bounds[0][2] >> TILE_SHIFT;
		maxx = (int)bounds[1][0] >> TILE_SHIFT;
		maxz = (int)bounds[1][2] >> TILE_SHIFT;
		for (x = minx - 1; x <= maxx + 1; x++) {
			for (z = minz - 1; z <= maxz + 1; z++) {
				if (x < 0 || z < 0 || x >= gTerrain->width || z >= gTerrain->height)
					continue;
				tile = Terrain_XYToTile(gTerrain, x, z);
				if (!tile->flags)
					continue;
				tilepos[0] = x * TILE_SIZE;
				tilepos[1] = tile->height;
				tilepos[2] = z * TILE_SIZE;
				dist = fwall_HitDist(tilepos, start, end, tile->flags);
				if (dist < 0 || dist >= best)
					continue;
				best = dist;
				wallplane = obj_hitplane;
				VectorCopy(tilepos, wallpos);
				wallflags = tile->flags;
				wallhit = 1;
			}
		}
	}
	VectorCopy(saved_start, start);
	VectorCopy(saved_end, end);
	OListXZ(start, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, z); obj; obj = FindOListNext(obj)) {
				if (obj == self || (obj->objID & OBJID_ITEM))
					continue;
				skip = 0;
				if (obj->model->radius < 1.0f || (obj->objID & OBJID_MONSTER))
					skip = 1;
				if (skip)
					continue;
				if (!obj_ObjInBounds(bounds, obj))
					continue;
				dist = obj_HitDist(obj, start, end);
				if (dist < 0 || dist >= best)
					continue;
				best = dist;
				plane = obj_hitplane;
				nearest = obj;
			}
		}
	}
	if (nearest) {
		obj_MakeHullDists(nearest);
		d1 = DotProduct(start, ohull_norms[plane]);
		d2 = DotProduct(end, ohull_norms[plane]);
		if (d1 - ohull_dists[plane] <= 0)
			bias = -0.5f;
		else
			bias = 0.5f;
		frac = (ohull_dists[plane] + bias - d1) / (d2 - d1);
		VectorSubtract(end, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(start, delta, end);
		return nearest->objID;
	}
	if (wallhit) {
		diagonal = fwall_MakeHullDists(wallpos, wallflags);
		d1 = DotProduct(start, ohull_norms[wallplane]);
		d2 = DotProduct(end, ohull_norms[wallplane]);
		if (d1 - ohull_dists[wallplane] <= 0)
			bias = -0.5f;
		else
			bias = 0.5f;
		frac = (ohull_dists[wallplane] + bias - d1) / (d2 - d1);
		if (diagonal)
			fwall_SetNormals(0);
		VectorSubtract(end, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(start, delta, end);
		return -1;
	}
	return 0;
}

int Point2TreeWall(GraphObj *self, vec3_t start, vec3_t end, int outside)
{
	vec3_t saved_end;
	float bias, best;
	int minx, z;
	u8 wallflags;
	vec3_t wallpos, delta, saved_start;
	int maxz, maxx, diagonal, wallplane, x, wallhit;
	Tile *tile;
	vec3_t move, bounds[2];
	float d2, dist, frac, d1;
	int minz;
	vec3_t tilepos;

	VectorSubtract(end, start, move);
	best = obj_vecdist(move);
	if (best <= 0)
		return 0;
	wallhit = 0;
	obj_SetMoveBounds(bounds, start, end);
	obj_localpad[0][0] = -256;
	obj_localpad[0][1] = 0;
	obj_localpad[0][2] = obj_localpad[0][0];
	obj_localpad[1][0] = 256;
	obj_localpad[1][1] = 0;
	obj_localpad[1][2] = obj_localpad[1][0];
	bounds[0][0] += obj_localpad[0][0];
	bounds[0][2] += obj_localpad[0][2];
	bounds[1][0] += obj_localpad[1][0];
	bounds[1][2] += obj_localpad[1][2];
	VectorCopy(start, saved_start);
	VectorCopy(end, saved_end);
	if (outside) {
		z = (int)saved_start[2] >> TILE_SHIFT;
		x = (int)saved_start[0] >> TILE_SHIFT;
		Terrain_XYToTile(gTerrain, x, z);
		minx = (int)bounds[0][0] >> TILE_SHIFT;
		minz = (int)bounds[0][2] >> TILE_SHIFT;
		maxx = (int)bounds[1][0] >> TILE_SHIFT;
		maxz = (int)bounds[1][2] >> TILE_SHIFT;
		for (x = minx - 1; x <= maxx + 1; x++) {
			for (z = minz - 1; z <= maxz + 1; z++) {
				if (x < 0 || z < 0 || x >= gTerrain->width || z >= gTerrain->height)
					continue;
				tile = Terrain_XYToTile(gTerrain, x, z);
				if (!tile->flags)
					continue;
				tilepos[0] = x * TILE_SIZE;
				tilepos[1] = tile->height;
				tilepos[2] = z * TILE_SIZE;
				dist = fwall_HitDist(tilepos, start, end, tile->flags);
				if (dist < 0 || dist >= best)
					continue;
				best = dist;
				wallplane = obj_hitplane;
				VectorCopy(tilepos, wallpos);
				wallflags = tile->flags;
				wallhit = 1;
			}
		}
	}
	VectorCopy(saved_start, start);
	VectorCopy(saved_end, end);
	if (wallhit) {
		diagonal = fwall_MakeHullDists(wallpos, wallflags);
		d1 = DotProduct(start, ohull_norms[wallplane]);
		d2 = DotProduct(end, ohull_norms[wallplane]);
		if (d1 - ohull_dists[wallplane] <= 0)
			bias = -0.5f;
		else
			bias = 0.5f;
		frac = (ohull_dists[wallplane] + bias - d1) / (d2 - d1);
		if (diagonal)
			fwall_SetNormals(0);
		VectorSubtract(end, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(delta, start, end);
		return -1;
	}
	return 0;
}

int AvoidMonsters(GraphObj *self, vec3_t point)
{
	int cz, x, cx, z, monster, raised;
	vec3_t center, delta, pos;
	float radius, dist;
	GraphObj *obj;

	OListXZ(point, &cx, &cz);
	raised = 0;
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, z); obj; obj = FindOListNext(obj)) {
				if (obj == self || (g_oskip && obj == g_SkipObj))
					continue;
				if (!(obj->objID & OBJID_MONSTER) || obj->model->radius < 1.0f || obj->rot)
					continue;
				monster = obj->objID & OBJID_INDEX;
				if (!gMonster[monster].active || gMonster[monster].status >= STATUS_DEAD ||
					(gMonster[monster].flags & MONF_FOLLOWER) || gMonster[monster].mount != -1)
					continue;
				radius = obj->model->height * 2.0f * 1.5;
				VectorCopy(gMonster[monster].position, center);
				VectorSubtract(point, center, delta);
				dist = VectorMagnitude(delta);
				if (dist >= radius)
					continue;
				VectorCopy(point, pos);
				pos[1] = center[1];
				VectorSubtract(pos, center, delta);
				dist = VectorMagnitude(delta);
				radius *= 1.3;
				pos[1] = center[1] + (radius - dist) / radius * radius;
				if (pos[1] > point[1]) {
					raised = 1;
					point[1] = pos[1];
				}
			}
		}
	}
	return raised;
}
