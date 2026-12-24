#include <math.h>
#include "collide.h"
#include "camera.h"
#include "spoke.h"
#include "graphobj.h"
#include "terrain.h"
#include "bsp.h"
#include "bsp_phys.h"
#include "d6glob.h"
#include "frate.h"
#include "thirdeye.h"
#include "trig.h"
#include "vector.h"
#include "newcam.h"

#define CAMERA_HEIGHT (4096)
#define MOUSEZOOM_SPEED (3000)
#define MIN_MOUSEZOOM (-1500)
#define MAX_MOUSEZOOM (2000)

static int nc_hitfound;
static int nc_usedrawhull;
static int nc_splitval;
static float *nc_hitpoint;
static BSPFile *nc_bsp;
static int nc_hitplane;
static int nc_hullnum;
static int nc_leafnum;
static int nc_cliphullnum;

vec3_t g_ncCamBase = { 0, 0, 0 };
int g_NewCameraFlag = 0;
float g_FrustChangeVal = 0;
int g_FrustChange = 0, g_ncMouseFlag = 0;
float g_ncMouseZoom = 0, g_ncMouseRot = 0;
int g_ncMouseZoomIn_Flag = 0, g_ncMouseZoomOut_Flag = 0;
float g_ncCamDist = 1024.0f;
static vec3_t nc_cliphull_size[3][2] = {
	{ { 0, 0, 0 }, { 0, 0, 0 } },
	{ { -32, -4, -32 }, { 32, 2, 32 } },
	{ { -32, -16, -32 }, { 32, 96, 32 } }
};

static vec3_t nc_cliphull_pad[2] = { { -8, -8, -8 }, { 8, 8, 8 } };
static vec3_t nada = { 0, 0, 0 };

extern void asm_rotate_vec(const vec3_t, vec3_t, const mat3_t);
extern int InBSPArea(const vec3_t);

static void nc_SetMoveBounds(vec3_t bounds[2], vec3_t start, vec3_t end)
{
	int i;

	for (i = 0; i < 3; i++) {
		bounds[0][i] = 99999;
		bounds[1][i] = -99999;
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
	VectorAdd(bounds[0], nc_cliphull_pad[0], bounds[0]);
	VectorAdd(bounds[1], nc_cliphull_pad[1], bounds[1]);
}

static int nc_BSPModelInBounds(dmodel_t *model, vec3_t bounds[2])
{
	vec3_t maxs;
	int i;
	vec3_t mins;

	VectorAdd(model->mins, model->origin, mins);
	VectorAdd(model->maxs, model->origin, maxs);
	VectorAdd(nc_cliphull_size[nc_hullnum][0], mins, mins);
	VectorAdd(nc_cliphull_size[nc_hullnum][1], maxs, maxs);
	for (i = 0; i < 3; i++) {
		if (maxs[i] < bounds[0][i])
			return 0;
		if (mins[i] > bounds[1][i])
			return 0;
	}
	return 1;
}

static int nc_model;
static int nc_invert;
static int nc_clipType;
static dplane_t *nc_plane;

static float nc_vecdist(vec3_t v)
{
	int i;
	float dist;

	dist = 0;
	for (i = 0; i < 3; i++)
		dist += v[i] * v[i];
	return dist;
}

static int nc_GetPlaneHitPt(dmodel_t *model, dplane_t *plane, vec3_t start, vec3_t end, vec3_t hit)
{
	BSPEntity *entity;
	mat3_t inverse;
	vec3_t first, last;
	float t1, t2, offset, frac;
	int invert;

	entity = &nc_bsp->entities[model->entity];
	if (entity->type == ENTTYPE_ROTATE) {
		Mat3_TransposeCopy(entity->rotation, inverse);
		VectorSubtract(start, entity->pivot, first);
		VectorSubtract(end, entity->pivot, last);
		asm_rotate_vec(first, first, inverse);
		asm_rotate_vec(last, last, inverse);
		VectorAdd(first, entity->pivot, first);
		VectorAdd(last, entity->pivot, last);
	} else {
		VectorSubtract(start, model->origin, first);
		VectorSubtract(end, model->origin, last);
	}
	t1 = DotProduct(first, plane->normal);
	t2 = DotProduct(last, plane->normal);
	if (t1 - plane->dist <= 0) {
		offset = -DIST_EPSILON;
		invert = 1;
	} else {
		offset = DIST_EPSILON;
		invert = 0;
	}
	frac = (plane->dist + offset - t1) / (t2 - t1);
	VectorSubtract(last, first, hit);
	VectorScale(hit, frac, hit);
	VectorAdd(hit, first, hit);
	if (entity->type == ENTTYPE_ROTATE) {
		VectorSubtract(hit, entity->pivot, hit);
		asm_rotate_vec(hit, hit, entity->rotation);
		VectorAdd(hit, entity->pivot, hit);
	} else {
		VectorAdd(hit, model->origin, hit);
	}
	return invert;
}

static int nc_SplitSegment(dplane_t *plane, vec3_t start, vec3_t end, vec3_t split)
{
	int counts[3], sides[2];
	float dists[2], frac;

	counts[0] = counts[1] = counts[2] = 0;
	dists[0] = DotProduct(start, plane->normal);
	dists[0] -= plane->dist;
	if (dists[0] > SPLIT_EPSILON)
		sides[0] = SIDE_FRONT;
	else if (dists[0] < -SPLIT_EPSILON)
		sides[0] = SIDE_BACK;
	else
		sides[0] = SIDE_ON;
	counts[sides[0]]++;
	dists[1] = DotProduct(end, plane->normal);
	dists[1] -= plane->dist;
	if (dists[1] > SPLIT_EPSILON)
		sides[1] = SIDE_FRONT;
	else if (dists[1] < -SPLIT_EPSILON)
		sides[1] = SIDE_BACK;
	else
		sides[1] = SIDE_ON;
	counts[sides[1]]++;
	if (!counts[SIDE_FRONT])
		return SPLIT_BACK;
	if (!counts[SIDE_BACK])
		return SPLIT_FRONT;
	frac = dists[0] / (dists[0] - dists[1]);
	VectorSubtract(end, start, split);
	VectorScale(split, frac, split);
	VectorAdd(split, start, split);
	if (sides[0] != SIDE_BACK)
		return SPLIT_FRONTBACK;
	return SPLIT_BACKFRONT;
}

static void nc_ClipToHull_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (nc_hitfound)
		return;
	if (node < 0) {
		if (!nc_usedrawhull) {
			if (node == CONTENTS_SOLID) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		} else {
			nc_leafnum = -(node + 1);
			if (nc_bsp->dleafs[nc_leafnum].contents == CONTENTS_SOLID) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		}
		return;
	}
	if (!nc_usedrawhull) {
		planenum = nc_bsp->dclipnodes[node].planenum;
		front = nc_bsp->dclipnodes[node].children[0];
		back = nc_bsp->dclipnodes[node].children[1];
	} else {
		planenum = nc_bsp->dnodes[node].planenum;
		front = nc_bsp->dnodes[node].children[0];
		back = nc_bsp->dnodes[node].children[1];
	}
	nc_plane = &nc_bsp->dplanes[planenum];
	nc_splitval = nc_SplitSegment(nc_plane, start, end, mid);
	if (nc_splitval == SPLIT_FRONT)
		nc_ClipToHull_r(start, end, plane, front);
	else if (nc_splitval == SPLIT_BACK)
		nc_ClipToHull_r(start, end, plane, back);
	else if (nc_splitval == SPLIT_FRONTBACK) {
		nc_ClipToHull_r(start, mid, plane, front);
		nc_ClipToHull_r(mid, end, planenum, back);
	} else if (nc_splitval == SPLIT_BACKFRONT) {
		nc_ClipToHull_r(start, mid, plane, back);
		nc_ClipToHull_r(mid, end, planenum, front);
	}
}

static void nc_ClipToWater_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (nc_hitfound)
		return;
	if (node < 0) {
		if (!nc_usedrawhull) {
			if (node != CONTENTS_EMPTY) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		} else {
			nc_leafnum = -(node + 1);
			if (nc_bsp->dleafs[nc_leafnum].contents != CONTENTS_EMPTY) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		}
		return;
	}
	if (!nc_usedrawhull) {
		planenum = nc_bsp->dclipnodes[node].planenum;
		front = nc_bsp->dclipnodes[node].children[0];
		back = nc_bsp->dclipnodes[node].children[1];
	} else {
		planenum = nc_bsp->dnodes[node].planenum;
		front = nc_bsp->dnodes[node].children[0];
		back = nc_bsp->dnodes[node].children[1];
	}
	nc_plane = &nc_bsp->dplanes[planenum];
	nc_splitval = nc_SplitSegment(nc_plane, start, end, mid);
	if (nc_splitval == SPLIT_FRONT)
		nc_ClipToWater_r(start, end, plane, front);
	else if (nc_splitval == SPLIT_BACK)
		nc_ClipToWater_r(start, end, plane, back);
	else if (nc_splitval == SPLIT_FRONTBACK) {
		nc_ClipToWater_r(start, mid, plane, front);
		nc_ClipToWater_r(mid, end, planenum, back);
	} else if (nc_splitval == SPLIT_BACKFRONT) {
		nc_ClipToWater_r(start, mid, plane, back);
		nc_ClipToWater_r(mid, end, planenum, front);
	}
}

static void nc_ClipToAir_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (nc_hitfound)
		return;
	if (node < 0) {
		if (!nc_usedrawhull) {
			if (node == CONTENTS_EMPTY || node == CONTENTS_SOLID) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		} else {
			nc_leafnum = -(node + 1);
			if (nc_bsp->dleafs[nc_leafnum].contents == CONTENTS_EMPTY ||
			    nc_bsp->dleafs[nc_leafnum].contents == CONTENTS_SOLID) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		}
		return;
	}
	if (!nc_usedrawhull) {
		planenum = nc_bsp->dclipnodes[node].planenum;
		front = nc_bsp->dclipnodes[node].children[0];
		back = nc_bsp->dclipnodes[node].children[1];
	} else {
		planenum = nc_bsp->dnodes[node].planenum;
		front = nc_bsp->dnodes[node].children[0];
		back = nc_bsp->dnodes[node].children[1];
	}
	nc_plane = &nc_bsp->dplanes[planenum];
	nc_splitval = nc_SplitSegment(nc_plane, start, end, mid);
	if (nc_splitval == SPLIT_FRONT)
		nc_ClipToAir_r(start, end, plane, front);
	else if (nc_splitval == SPLIT_BACK)
		nc_ClipToAir_r(start, end, plane, back);
	else if (nc_splitval == SPLIT_FRONTBACK) {
		nc_ClipToAir_r(start, mid, plane, front);
		nc_ClipToAir_r(mid, end, planenum, back);
	} else if (nc_splitval == SPLIT_BACKFRONT) {
		nc_ClipToAir_r(start, mid, plane, back);
		nc_ClipToAir_r(mid, end, planenum, front);
	}
}

static void nc_ClipToNonSolid_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (nc_hitfound)
		return;
	if (node < 0) {
		if (!nc_usedrawhull) {
			if (node != CONTENTS_SOLID) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		} else {
			nc_leafnum = -(node + 1);
			if (nc_bsp->dleafs[nc_leafnum].contents != CONTENTS_SOLID) {
				nc_hitfound = 1;
				nc_hitplane = plane;
				VectorCopy(start, nc_hitpoint);
			}
		}
		return;
	}
	if (!nc_usedrawhull) {
		planenum = nc_bsp->dclipnodes[node].planenum;
		front = nc_bsp->dclipnodes[node].children[0];
		back = nc_bsp->dclipnodes[node].children[1];
	} else {
		planenum = nc_bsp->dnodes[node].planenum;
		front = nc_bsp->dnodes[node].children[0];
		back = nc_bsp->dnodes[node].children[1];
	}
	nc_plane = &nc_bsp->dplanes[planenum];
	nc_splitval = nc_SplitSegment(nc_plane, start, end, mid);
	if (nc_splitval == SPLIT_FRONT)
		nc_ClipToNonSolid_r(start, end, plane, front);
	else if (nc_splitval == SPLIT_BACK)
		nc_ClipToNonSolid_r(start, end, plane, back);
	else if (nc_splitval == SPLIT_FRONTBACK) {
		nc_ClipToNonSolid_r(start, mid, plane, front);
		nc_ClipToNonSolid_r(mid, end, planenum, back);
	} else if (nc_splitval == SPLIT_BACKFRONT) {
		nc_ClipToNonSolid_r(start, mid, plane, back);
		nc_ClipToNonSolid_r(mid, end, planenum, front);
	}
}

static void nc_Empty2Solid_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (nc_hitfound == 2)
		return;
	if (node < 0) {
		if (!nc_usedrawhull) {
			switch (nc_hitfound) {
			case 0:
				if (node == CONTENTS_SOLID)
					nc_hitfound = 1;
				break;
			case 1:
				if (node != CONTENTS_SOLID) {
					nc_hitfound = 2;
					nc_hitplane = plane;
					VectorCopy(start, nc_hitpoint);
				}
				break;
			}
		} else {
			nc_leafnum = -(node + 1);
			switch (nc_hitfound) {
			case 0:
				if (nc_bsp->dleafs[nc_leafnum].contents == CONTENTS_SOLID)
					nc_hitfound = 1;
				break;
			case 1:
				if (nc_bsp->dleafs[nc_leafnum].contents != CONTENTS_SOLID) {
					nc_hitfound = 2;
					nc_hitplane = plane;
					VectorCopy(start, nc_hitpoint);
				}
				break;
			}
		}
		return;
	}
	if (!nc_usedrawhull) {
		planenum = nc_bsp->dclipnodes[node].planenum;
		front = nc_bsp->dclipnodes[node].children[0];
		back = nc_bsp->dclipnodes[node].children[1];
	} else {
		planenum = nc_bsp->dnodes[node].planenum;
		front = nc_bsp->dnodes[node].children[0];
		back = nc_bsp->dnodes[node].children[1];
	}
	nc_plane = &nc_bsp->dplanes[planenum];
	nc_splitval = nc_SplitSegment(nc_plane, start, end, mid);
	if (nc_splitval == SPLIT_FRONT)
		nc_Empty2Solid_r(start, end, plane, front);
	else if (nc_splitval == SPLIT_BACK)
		nc_Empty2Solid_r(start, end, plane, back);
	else if (nc_splitval == SPLIT_FRONTBACK) {
		nc_Empty2Solid_r(start, mid, plane, front);
		nc_Empty2Solid_r(mid, end, planenum, back);
	} else if (nc_splitval == SPLIT_BACKFRONT) {
		nc_Empty2Solid_r(start, mid, plane, back);
		nc_Empty2Solid_r(mid, end, planenum, front);
	}
}

static void nc_Solid2Empty_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (nc_hitfound == 2)
		return;
	if (node < 0) {
		if (!nc_usedrawhull) {
			switch (nc_hitfound) {
			case 1:
				if (node != CONTENTS_SOLID)
					nc_hitfound = 0;
				break;
			case 0:
				if (node == CONTENTS_SOLID) {
					nc_hitfound = 2;
					nc_hitplane = plane;
					VectorCopy(start, nc_hitpoint);
				}
				break;
			}
		} else {
			nc_leafnum = -(node + 1);
			switch (nc_hitfound) {
			case 1:
				if (nc_bsp->dleafs[nc_leafnum].contents != CONTENTS_SOLID)
					nc_hitfound = 0;
				break;
			case 0:
				if (nc_bsp->dleafs[nc_leafnum].contents == CONTENTS_SOLID) {
					nc_hitfound = 2;
					nc_hitplane = plane;
					VectorCopy(start, nc_hitpoint);
				}
				break;
			}
		}
		return;
	}
	if (!nc_usedrawhull) {
		planenum = nc_bsp->dclipnodes[node].planenum;
		front = nc_bsp->dclipnodes[node].children[0];
		back = nc_bsp->dclipnodes[node].children[1];
	} else {
		planenum = nc_bsp->dnodes[node].planenum;
		front = nc_bsp->dnodes[node].children[0];
		back = nc_bsp->dnodes[node].children[1];
	}
	nc_plane = &nc_bsp->dplanes[planenum];
	nc_splitval = nc_SplitSegment(nc_plane, start, end, mid);
	if (nc_splitval == SPLIT_FRONT)
		nc_Solid2Empty_r(start, end, plane, front);
	else if (nc_splitval == SPLIT_BACK)
		nc_Solid2Empty_r(start, end, plane, back);
	else if (nc_splitval == SPLIT_FRONTBACK) {
		nc_Solid2Empty_r(start, mid, plane, front);
		nc_Solid2Empty_r(mid, end, planenum, back);
	} else if (nc_splitval == SPLIT_BACKFRONT) {
		nc_Solid2Empty_r(start, mid, plane, back);
		nc_Solid2Empty_r(mid, end, planenum, front);
	}
}

static int nc_HitBSPModel(dmodel_t *model, vec3_t start, vec3_t end, vec3_t hit)
{
	BSPEntity *entity;
	mat3_t inverse;
	vec3_t first, last;

	entity = &nc_bsp->entities[model->entity];
	if (entity->type == ENTTYPE_ROTATE) {
		Mat3_TransposeCopy(entity->rotation, inverse);
		VectorSubtract(start, entity->pivot, first);
		VectorSubtract(end, entity->pivot, last);
		asm_rotate_vec(first, first, inverse);
		asm_rotate_vec(last, last, inverse);
		VectorAdd(first, entity->pivot, first);
		VectorAdd(last, entity->pivot, last);
	} else {
		VectorSubtract(start, model->origin, first);
		VectorSubtract(end, model->origin, last);
	}
	nc_hitpoint = hit;
	switch (nc_clipType) {
	case HITTYPE_HULL:
		nc_hitfound = 0;
		nc_ClipToHull_r(first, last, -1, model->headnode[nc_hullnum]);
		if (!nc_hitfound)
			return HITPLANE_NONE;
		break;
	case HITTYPE_WATER:
		nc_hitfound = 0;
		nc_ClipToWater_r(first, last, -1, model->headnode[nc_hullnum]);
		if (!nc_hitfound)
			return HITPLANE_NONE;
		break;
	case HITTYPE_AIR:
		nc_hitfound = 0;
		nc_ClipToAir_r(first, last, -1, model->headnode[nc_hullnum]);
		if (!nc_hitfound)
			return HITPLANE_NONE;
		break;
	case HITTYPE_SOLID2EMPTY:
		nc_hitfound = 1;
		nc_Solid2Empty_r(first, last, -1, model->headnode[nc_hullnum]);
		if (nc_hitfound != 2)
			return HITPLANE_NONE;
		break;
	case HITTYPE_EMPTY2SOLID:
		nc_hitfound = 0;
		nc_Empty2Solid_r(first, last, -1, model->headnode[nc_hullnum]);
		if (nc_hitfound != 2)
			return HITPLANE_NONE;
		break;
	}
	if (entity->type == ENTTYPE_ROTATE) {
		VectorSubtract(hit, entity->pivot, hit);
		asm_rotate_vec(hit, hit, entity->rotation);
		VectorAdd(hit, entity->pivot, hit);
	} else {
		VectorAdd(hit, model->origin, hit);
	}
	return nc_hitplane;
}

static int nc_HitWorld(vec3_t start, vec3_t end, int hull)
{
	vec3_t bounds[2], hit, delta;
	float closest, dist;
	int i, bestmodel, bestplane, planenum;
	dmodel_t *model;

	nc_hullnum = hull;
	if (hull == 0) {
		nc_usedrawhull = 1;
	} else {
		nc_usedrawhull = 0;
		nc_cliphullnum = hull - 1;
	}
	nc_SetMoveBounds(bounds, start, end);
	VectorSubtract(end, start, delta);
	closest = nc_vecdist(delta);
	if (closest == 0)
		return HITPLANE_NONE;
	bestmodel = -1;
	bestplane = HITPLANE_NONE;
	for (i = 0; i < nc_bsp->nummodels; i++) {
		if (i == g_collSkipModel)
			continue;
		model = &nc_bsp->dmodels[i];
		if (!nc_BSPModelInBounds(model, bounds))
			continue;
		planenum = nc_HitBSPModel(model, start, end, hit);
		if (planenum == HITPLANE_NONE)
			continue;
		if (planenum == HITPLANE_START)
			return HITPLANE_START;
		VectorSubtract(hit, start, delta);
		dist = nc_vecdist(delta);
		if (dist < closest) {
			closest = dist;
			bestmodel = i;
			bestplane = planenum;
		}
		nc_clipType = HITTYPE_HULL;
	}
	if (bestplane >= 0) {
		nc_invert = nc_GetPlaneHitPt(&nc_bsp->dmodels[bestmodel], &nc_bsp->dplanes[bestplane], start, end, hit);
		VectorCopy(hit, end);
		nc_model = bestmodel;
	}
	return bestplane;
}

static int nc_Clip(BSPFile *bsp, vec3_t start, vec3_t end, int hull, int type)
{
	vec3_t delta;
	int i, planenum, flags = 0;
	dplane_t *plane;

	nc_clipType = type;
	VectorSubtract(end, start, delta);
	for (i = 0; i < 3; i++) {
		if (fabs(delta[i]) <= 0.04)
			delta[i] = 0;
	}
	if (delta[0] == 0 && delta[1] == 0 && delta[2] == 0) {
		VectorCopy(start, end);
		goto done;
	}
	VectorAdd(start, delta, end);
	nc_bsp = bsp;
	planenum = nc_HitWorld(start, end, hull);
	if (planenum == HITPLANE_START) {
		VectorCopy(start, end);
		flags |= CLIP_SOLID;
		goto done;
	}
	if (planenum == HITPLANE_NONE)
		goto done;
	flags |= CLIP_PLANE;
	plane = &bsp->dplanes[planenum];
	if (!nc_invert) {
		if (plane->normal[1] > 0) {
			flags |= CLIP_FLOOR;
			VectorCopy(plane->normal, g_floorVec);
			g_floorDist = plane->dist;
			g_floorType = 1;
		}
	} else {
		if (plane->normal[1] < 0) {
			flags |= CLIP_FLOOR;
			VectorCopy(plane->normal, g_floorVec);
			g_floorDist = plane->dist;
			g_floorType = 1;
		}
	}
	if (plane->normal[1] == 0)
		flags |= CLIP_WALL;
done:
	return flags;
}

int nc_CameraHit(Terrain *terrain, vec3_t start, vec3_t end, int hull, int type)
{
	vec3_t delta, localStart, localEnd;
	int hit = 0, flags;
	BSPFile *bsp;

	bsp = bspListBSP[InBSPArea(start)];
	if (bsp) {
		World2BspTrans(bsp, start, localStart);
		World2BspTrans(bsp, end, localEnd);
		VectorSubtract(localEnd, localStart, delta);
		if (!VectorCompare(delta, nada)) {
			flags = nc_Clip(bsp, localStart, localEnd, hull, type);
			if (flags) {
				Bsp2WorldTrans(bsp, localEnd, end);
				hit = flags;
			}
		}
		if (hit)
			return 1;
	}
	return 0;
}

void nc_SetCamera(Camera *camera, Monster *target)
{
	int yaw, area, pitch;
	vec3_t clipped, dir, delta, origin, desired;
	BSPFile *bsp;
	int angle;
	float xrot, dy;

	if (g_ncMouseZoomIn_Flag) {
		g_ncMouseZoom -= g_sysframetime * MOUSEZOOM_SPEED;
		if (g_ncMouseZoom < MIN_MOUSEZOOM)
			g_ncMouseZoom = MIN_MOUSEZOOM;
	}
	if (g_ncMouseZoomOut_Flag) {
		g_ncMouseZoom += g_sysframetime * MOUSEZOOM_SPEED;
		if (g_ncMouseZoom > MAX_MOUSEZOOM)
			g_ncMouseZoom = MAX_MOUSEZOOM;
	}
	g_FrustChange = 1;
	g_FrustChangeVal = 8;
	gResetRotationFlag = 1;
	VectorCopy(target->position, origin);
	angle = target->rotation[1] + g_ncMouseRot;
	angle &= ANGLE_MASK;
	dir[0] = gCos[angle];
	dir[1] = 0;
	dir[2] = gSin[angle];
	if (gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) {
		VectorScale(dir, g_ncCamDist, dir);
		VectorAdd(origin, dir, dir);
		dir[1] += CAMERA_HEIGHT + g_ncMouseZoom;
		VectorCopy(dir, clipped);
		VectorCopy(dir, desired);
		VectorNormalize(dir);
		if (nc_CameraHit(gTerrain, origin, clipped, 0, HITTYPE_HULL)) {
			g_FrustChange = 1;
			VectorSubtract(clipped, desired, delta);
			g_FrustChangeVal += VectorMagnitude(delta);
		}
		VectorCopy(desired, g_ncCamBase);
		s_quitrecursion = 0;
		area = (i16)InBSPArea(camera->position);
		if (area != -1) {
			bsp = bspListBSP[area];
			World2BspTrans(bsp, camera->position, bsp_cambase);
			bsp_find_current_leaf(bsp, camera, bsp->dmodels[0].headnode[0]);
		}
		VectorCopy(g_ncCamBase, camera->position);
	} else {
		VectorScale(dir, g_ncCamDist, dir);
		VectorAdd(origin, dir, dir);
		dir[1] += CAMERA_HEIGHT + g_ncMouseZoom;
		VectorCopy(dir, clipped);
		VectorCopy(dir, desired);
		VectorNormalize(dir);
		if (nc_CameraHit(gTerrain, origin, clipped, 0, HITTYPE_HULL)) {
			g_FrustChange = 1;
			VectorSubtract(clipped, desired, delta);
			g_FrustChangeVal += VectorMagnitude(delta);
			VectorCopy(desired, camera->position);
			if (nc_CameraHit(gTerrain, origin, camera->position, 0, HITTYPE_HULL)) {
				VectorSubtract(origin, camera->position, delta);
				VectorNormalize(delta);
				VectorAdd(delta, camera->position, camera->position);
			}
		}
		VectorCopy(desired, g_ncCamBase);
		s_quitrecursion = 0;
		area = (i16)InBSPArea(camera->position);
		bsp = bspListBSP[area];
		World2BspTrans(bsp, camera->position, bsp_cambase);
		bsp_find_current_leaf(bsp, camera, bsp->dmodels[0].headnode[0]);
		VectorCopy(g_ncCamBase, camera->position);
	}
	VectorSubtract(target->position, g_ncCamBase, delta);
	yaw = Get_Y_Angle(delta);
	dy = -delta[1];
	delta[1] = 0;
	pitch = atan(dy / VectorMagnitude(delta)) / 6.283185 * ANGLE_360;
	pitch %= ANGLE_360;
	xrot = pitch;
	camera->angle[1] = yaw;
	camera->angle[0] = xrot;
	Camera_UpdateMatrix(camera);
	target->object->visible = 1;
}

static void Vector_x_Matrix(vec3_t in, mat3_t m, vec3_t out)
{
	out[0] = m[0][0] * in[0] + m[1][0] * in[1] + m[2][0] * in[2];
	out[1] = m[0][1] * in[0] + m[1][1] * in[1] + m[2][1] * in[2];
	out[2] = m[0][2] * in[0] + m[1][2] * in[1] + m[2][2] * in[2];
}

static void Get3DMousePoint(Camera *camera, int x, int y, vec3_t point)
{
	vec3_t v;

	v[0] = x;
	v[1] = y;
	v[2] = 16384;
	v[0] -= camera->center_x;
	v[0] = v[0] / camera->scale * 16384;
	v[1] = -(v[1] - camera->center_y);
	v[1] = v[1] / camera->scale * 16384;
	Vector_x_Matrix(v, camera->basis, point);
	VectorAdd(point, camera->position, point);
}

static i16 BspBadSpace_r(BSPFile *bsp, vec3_t p, int hull, i16 node)
{
	i16 back, front;
	int planenum;
	dplane_t *plane;
	float d;

	if (node < 0) {
		if (hull)
			return node;
		return bsp->dleafs[-(node + 1)].contents;
	}
	if (hull) {
		planenum = bsp->dclipnodes[node].planenum;
		front = bsp->dclipnodes[node].children[0];
		back = bsp->dclipnodes[node].children[1];
	} else {
		planenum = bsp->dnodes[node].planenum;
		front = bsp->dnodes[node].children[0];
		back = bsp->dnodes[node].children[1];
	}
	plane = &bsp->dplanes[planenum];
	d = DotProduct(p, plane->normal);
	d -= plane->dist;
	if (d > 0)
		return BspBadSpace_r(bsp, p, hull, front);
	return BspBadSpace_r(bsp, p, hull, back);
}

static int IsBadSpace(vec3_t p, int hull)
{
	int area;
	BSPFile *bsp;
	vec3_t local;

	area = InBSPArea(p);
	if (area != -1) {
		bsp = bspListBSP[area];
		World2BspTrans(bsp, p, local);
		if (BspBadSpace_r(bsp, local, hull, bsp->dmodels[0].headnode[hull]) == CONTENTS_SOLID)
			return 1;
	}
	return 0;
}

int Fetch_WorldPoint(Camera *camera, int unused, int x, int y, vec3_t point)
{
	dplane_t plane;
	float dist, best;
	u32 i;
	vec3_t delta, start, p, end;
	int found, hit;

	VectorCopy(camera->position, start);
	Get3DMousePoint(camera, x, y, end);
	Vec3_MulMat3Copy(camera->planes[FRUSTUM_NEAR].local, camera->basis, plane.normal);
	VectorScale(plane.normal, g_FrustChangeVal + 6.4, p);
	VectorAdd(p, camera->position, p);
	plane.dist = DotProduct(p, plane.normal) + 0.001;
	hit = nc_SplitSegment(&plane, start, end, p);
	if (hit != SPLIT_BACK || hit != SPLIT_FRONT) {
		VectorCopy(p, start);
	}
	g_collRecord = 1;
	if (IsBadSpace(start, 0))
		hit = CameraHitBad(gTerrain, start, end, 0, 0, 0);
	else
		hit = CameraHit(gTerrain, start, end, 0, 0, 0);
	g_collRecord = 0;
	if (IsBadSpace(end, 0) || !(hit & COLLIDE_HIT))
		return 0;
	if (IsBadSpace(end, 1)) {
		VectorCopy(end, start);
		VectorScale(g_collNorm, TILE_SIZE, end);
		VectorAdd(start, end, end);
		hit = CameraHitNonSolid(gTerrain, start, end, 0, 0, 1);
		if (!(hit & COLLIDE_HIT) && g_collNorm[1] > 0.3) {
			start[1] += 48.0;
			g_collRecord = 1;
			found = 0;
			best = 2048;
			for (i = 0; i < ANGLE_360; i += ANGLE_45) {
				p[0] = gSin[i];
				p[2] = gCos[i];
				p[1] = 0;
				VectorScale(p, best, p);
				VectorAdd(start, p, p);
				if (CameraHitNonSolid(gTerrain, start, p, 0, 0, 1) & COLLIDE_HIT) {
					VectorSubtract(p, start, delta);
					dist = VectorMagnitude(delta);
					if (dist < best && dist > 1) {
						best = dist;
						VectorScale(g_collNorm, -4, end);
						VectorAdd(p, end, end);
						found = 1;
					}
				}
			}
			g_collRecord = 0;
			if (!found)
				return 0;
			VectorCopy(end, start);
		} else {
			VectorSubtract(end, start, p);
			VectorNormalize(p);
			VectorScale(p, 4, p);
			VectorAdd(p, end, start);
		}
		if (IsBadSpace(start, 1))
			return 0;
		VectorCopy(start, end);
		end[1] -= 16384;
		CameraHit(gTerrain, start, end, 0, 0, 1);
	}
	VectorCopy(end, point);
	return 1;
}
