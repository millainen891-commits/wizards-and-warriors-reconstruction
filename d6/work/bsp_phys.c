#include <math.h>
#include "bspfile.h"
#include "collide.h"
#include "vector.h"
#include "camera.h"
#include "cardctrl.h"
#include "globals.h"
#include "bsp_phys.h"
#include "menu.h"

#define MAX_CLIPPASSES (6)

static int ep_usedrawhull;
static BSPFile *ep_bsp;
static int ep_hullnum;

extern void asm_rotate_vec(const vec3_t, vec3_t, const mat3_t);
vec3_t g_floorVec;
static int ep_cliphullnum;

static vec3_t cliphull_size[3][2] = {
	{ { 0, 0, 0 }, { 0, 0, 0 } },
	{ { -32, -4, -32 }, { 32, 2, 32 } },
	{ { -32, -16, -32 }, { 32, 96, 32 } }
};

vec3_t cliphull_pad[2] = { { -8, -8, -8 }, { 8, 8, 8 } };
int gbsp_HitType = HITTYPE_HULL;
vec3_t g_collNorm = { 0 };
int g_collRecord = 0, g_collSkipModel = -1, g_floorType = 0, g_floorBSP = -1;
float g_floorDist = 0;
int g_SlopeCorrect = 1, g_fakeplane = 0, g_hitslope = 0;

void ep_SetMoveBounds(vec3_t bounds[2], vec3_t start, vec3_t end)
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
	VectorAdd(bounds[0], cliphull_pad[0], bounds[0]);
	VectorAdd(bounds[1], cliphull_pad[1], bounds[1]);
}

int ep_BSPModelInBounds(dmodel_t *model, vec3_t bounds[2])
{
	vec3_t maxs;
	int i;
	vec3_t mins;

	VectorAdd(model->mins, model->origin, mins);
	VectorAdd(model->maxs, model->origin, maxs);
	VectorAdd(cliphull_size[ep_hullnum][0], mins, mins);
	VectorAdd(cliphull_size[ep_hullnum][1], maxs, maxs);
	for (i = 0; i < 3; i++) {
		if (maxs[i] < bounds[0][i])
			return 0;
		if (mins[i] > bounds[1][i])
			return 0;
	}
	return 1;
}

int ep_SplitSegment(dplane_t *plane, vec3_t start, vec3_t end, vec3_t split)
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

static int ep_leafnum;
static dplane_t *ep_plane;
static int ep_hitfound;
static int ep_hitplane;
static int ep_splitval;
static float *ep_hitpoint;

void ep_ClipToHull_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (ep_hitfound)
		return;
	if (node < 0) {
		if (!ep_usedrawhull) {
			if (node == CONTENTS_SOLID) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		} else {
			ep_leafnum = -(node + 1);
			if (ep_bsp->dleafs[ep_leafnum].contents == CONTENTS_SOLID) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		}
		return;
	}
	if (!ep_usedrawhull) {
		planenum = ep_bsp->dclipnodes[node].planenum;
		front = ep_bsp->dclipnodes[node].children[0];
		back = ep_bsp->dclipnodes[node].children[1];
	} else {
		planenum = ep_bsp->dnodes[node].planenum;
		front = ep_bsp->dnodes[node].children[0];
		back = ep_bsp->dnodes[node].children[1];
	}
	ep_plane = &ep_bsp->dplanes[planenum];
	ep_splitval = ep_SplitSegment(ep_plane, start, end, mid);
	if (ep_splitval == SPLIT_FRONT)
		ep_ClipToHull_r(start, end, plane, front);
	else if (ep_splitval == SPLIT_BACK)
		ep_ClipToHull_r(start, end, plane, back);
	else if (ep_splitval == SPLIT_FRONTBACK) {
		ep_ClipToHull_r(start, mid, plane, front);
		ep_ClipToHull_r(mid, end, planenum, back);
	} else if (ep_splitval == SPLIT_BACKFRONT) {
		ep_ClipToHull_r(start, mid, plane, back);
		ep_ClipToHull_r(mid, end, planenum, front);
	}
}

void ep_ClipToBad_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (ep_hitfound == 2)
		return;
	if (node < 0) {
		if (!ep_usedrawhull) {
			switch (ep_hitfound) {
			case 1:
				if (node != CONTENTS_SOLID)
					ep_hitfound = 0;
				break;
			case 0:
				if (node == CONTENTS_SOLID) {
					ep_hitfound = 2;
					ep_hitplane = plane;
					VectorCopy(start, ep_hitpoint);
				}
				break;
			}
		} else {
			ep_leafnum = -(node + 1);
			switch (ep_hitfound) {
			case 1:
				if (ep_bsp->dleafs[ep_leafnum].contents != CONTENTS_SOLID)
					ep_hitfound = 0;
				break;
			case 0:
				if (ep_bsp->dleafs[ep_leafnum].contents == CONTENTS_SOLID) {
					ep_hitfound = 2;
					ep_hitplane = plane;
					VectorCopy(start, ep_hitpoint);
				}
				break;
			}
		}
		return;
	}
	if (!ep_usedrawhull) {
		planenum = ep_bsp->dclipnodes[node].planenum;
		front = ep_bsp->dclipnodes[node].children[0];
		back = ep_bsp->dclipnodes[node].children[1];
	} else {
		planenum = ep_bsp->dnodes[node].planenum;
		front = ep_bsp->dnodes[node].children[0];
		back = ep_bsp->dnodes[node].children[1];
	}
	ep_plane = &ep_bsp->dplanes[planenum];
	ep_splitval = ep_SplitSegment(ep_plane, start, end, mid);
	if (ep_splitval == SPLIT_FRONT)
		ep_ClipToBad_r(start, end, plane, front);
	else if (ep_splitval == SPLIT_BACK)
		ep_ClipToBad_r(start, end, plane, back);
	else if (ep_splitval == SPLIT_FRONTBACK) {
		ep_ClipToBad_r(start, mid, plane, front);
		ep_ClipToBad_r(mid, end, planenum, back);
	} else if (ep_splitval == SPLIT_BACKFRONT) {
		ep_ClipToBad_r(start, mid, plane, back);
		ep_ClipToBad_r(mid, end, planenum, front);
	}
}

void ep_ClipToWater_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (ep_hitfound)
		return;
	if (node < 0) {
		if (!ep_usedrawhull) {
			if (node != CONTENTS_EMPTY) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		} else {
			ep_leafnum = -(node + 1);
			if (ep_bsp->dleafs[ep_leafnum].contents != CONTENTS_EMPTY) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		}
		return;
	}
	if (!ep_usedrawhull) {
		planenum = ep_bsp->dclipnodes[node].planenum;
		front = ep_bsp->dclipnodes[node].children[0];
		back = ep_bsp->dclipnodes[node].children[1];
	} else {
		planenum = ep_bsp->dnodes[node].planenum;
		front = ep_bsp->dnodes[node].children[0];
		back = ep_bsp->dnodes[node].children[1];
	}
	ep_plane = &ep_bsp->dplanes[planenum];
	ep_splitval = ep_SplitSegment(ep_plane, start, end, mid);
	if (ep_splitval == SPLIT_FRONT)
		ep_ClipToWater_r(start, end, plane, front);
	else if (ep_splitval == SPLIT_BACK)
		ep_ClipToWater_r(start, end, plane, back);
	else if (ep_splitval == SPLIT_FRONTBACK) {
		ep_ClipToWater_r(start, mid, plane, front);
		ep_ClipToWater_r(mid, end, planenum, back);
	} else if (ep_splitval == SPLIT_BACKFRONT) {
		ep_ClipToWater_r(start, mid, plane, back);
		ep_ClipToWater_r(mid, end, planenum, front);
	}
}

void ep_ClipToAir_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (ep_hitfound)
		return;
	if (node < 0) {
		if (!ep_usedrawhull) {
			if (node == CONTENTS_EMPTY || node == CONTENTS_SOLID) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		} else {
			ep_leafnum = -(node + 1);
			if (ep_bsp->dleafs[ep_leafnum].contents == CONTENTS_EMPTY ||
			    ep_bsp->dleafs[ep_leafnum].contents == CONTENTS_SOLID) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		}
		return;
	}
	if (!ep_usedrawhull) {
		planenum = ep_bsp->dclipnodes[node].planenum;
		front = ep_bsp->dclipnodes[node].children[0];
		back = ep_bsp->dclipnodes[node].children[1];
	} else {
		planenum = ep_bsp->dnodes[node].planenum;
		front = ep_bsp->dnodes[node].children[0];
		back = ep_bsp->dnodes[node].children[1];
	}
	ep_plane = &ep_bsp->dplanes[planenum];
	ep_splitval = ep_SplitSegment(ep_plane, start, end, mid);
	if (ep_splitval == SPLIT_FRONT)
		ep_ClipToAir_r(start, end, plane, front);
	else if (ep_splitval == SPLIT_BACK)
		ep_ClipToAir_r(start, end, plane, back);
	else if (ep_splitval == SPLIT_FRONTBACK) {
		ep_ClipToAir_r(start, mid, plane, front);
		ep_ClipToAir_r(mid, end, planenum, back);
	} else if (ep_splitval == SPLIT_BACKFRONT) {
		ep_ClipToAir_r(start, mid, plane, back);
		ep_ClipToAir_r(mid, end, planenum, front);
	}
}

void ep_ClipToNonSolid_r(vec3_t start, vec3_t end, int plane, i16 node)
{
	vec3_t mid;
	int planenum;
	i16 front, back;

	if (ep_hitfound)
		return;
	if (node < 0) {
		if (!ep_usedrawhull) {
			if (node != CONTENTS_SOLID) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		} else {
			ep_leafnum = -(node + 1);
			if (ep_bsp->dleafs[ep_leafnum].contents != CONTENTS_SOLID) {
				ep_hitfound = 1;
				ep_hitplane = plane;
				VectorCopy(start, ep_hitpoint);
			}
		}
		return;
	}
	if (!ep_usedrawhull) {
		planenum = ep_bsp->dclipnodes[node].planenum;
		front = ep_bsp->dclipnodes[node].children[0];
		back = ep_bsp->dclipnodes[node].children[1];
	} else {
		planenum = ep_bsp->dnodes[node].planenum;
		front = ep_bsp->dnodes[node].children[0];
		back = ep_bsp->dnodes[node].children[1];
	}
	ep_plane = &ep_bsp->dplanes[planenum];
	ep_splitval = ep_SplitSegment(ep_plane, start, end, mid);
	if (ep_splitval == SPLIT_FRONT)
		ep_ClipToNonSolid_r(start, end, plane, front);
	else if (ep_splitval == SPLIT_BACK)
		ep_ClipToNonSolid_r(start, end, plane, back);
	else if (ep_splitval == SPLIT_FRONTBACK) {
		ep_ClipToNonSolid_r(start, mid, plane, front);
		ep_ClipToNonSolid_r(mid, end, planenum, back);
	} else if (ep_splitval == SPLIT_BACKFRONT) {
		ep_ClipToNonSolid_r(start, mid, plane, back);
		ep_ClipToNonSolid_r(mid, end, planenum, front);
	}
}

float ep_vecdist(vec3_t v)
{
	int i;
	float dist;

	dist = 0;
	for (i = 0; i < 3; i++)
		dist += v[i] * v[i];
	return dist;
}

int ep_HitBSPModel(dmodel_t *model, vec3_t start, vec3_t end, vec3_t hit)
{
	BSPEntity *entity;
	mat3_t inverse;
	vec3_t first, last;

	entity = &ep_bsp->entities[model->entity];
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
	ep_hitfound = 0;
	ep_hitpoint = hit;
	switch (gbsp_HitType) {
	case HITTYPE_HULL:
		ep_ClipToHull_r(first, last, -1, model->headnode[ep_hullnum]);
		break;
	case HITTYPE_WATER:
		ep_ClipToWater_r(first, last, -1, model->headnode[ep_hullnum]);
		break;
	case HITTYPE_AIR:
		ep_ClipToAir_r(first, last, -1, model->headnode[ep_hullnum]);
		break;
	case HITTYPE_BAD:
		ep_hitfound = 1;
		ep_ClipToBad_r(first, last, -1, model->headnode[ep_hullnum]);
		if (ep_hitfound != 2)
			ep_hitfound = 0;
		break;
	case HITTYPE_NONSOLID:
		ep_ClipToNonSolid_r(first, last, -1, model->headnode[ep_hullnum]);
		break;
	}
	if (!ep_hitfound)
		return HITPLANE_NONE;
	if (entity->type == ENTTYPE_ROTATE) {
		VectorSubtract(hit, entity->pivot, hit);
		asm_rotate_vec(hit, hit, entity->rotation);
		VectorAdd(hit, entity->pivot, hit);
	} else {
		VectorAdd(hit, model->origin, hit);
	}
	return ep_hitplane;
}

int ep_GetPlaneHitPt(dmodel_t *model, dplane_t *plane, vec3_t start, vec3_t end, vec3_t hit)
{
	BSPEntity *entity;
	mat3_t inverse;
	vec3_t first, last;
	float t1, t2, offset, frac;
	int invert;

	entity = &ep_bsp->entities[model->entity];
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

int ep_model;
int ep_invert;

int ep_HitWorld(vec3_t start, vec3_t end, int hull)
{
	vec3_t bounds[2], hit, delta;
	float closest, dist;
	int i, count, bestmodel, bestplane, planenum;
	dmodel_t *model;

	ep_hullnum = hull;
	if (hull == 0) {
		ep_usedrawhull = 1;
	} else {
		ep_usedrawhull = 0;
		ep_cliphullnum = hull - 1;
	}
	ep_SetMoveBounds(bounds, start, end);
	VectorSubtract(end, start, delta);
	closest = ep_vecdist(delta);
	if (closest == 0)
		return HITPLANE_NONE;
	bestmodel = -1;
	bestplane = HITPLANE_NONE;
	count = ep_bsp->nummodels;
	for (i = 0; i < count; i++) {
		if (i == g_collSkipModel)
			continue;
		model = &ep_bsp->dmodels[i];
		if (!ep_BSPModelInBounds(model, bounds))
			continue;
		planenum = ep_HitBSPModel(model, start, end, hit);
		if (planenum == HITPLANE_NONE)
			continue;
		if (planenum == HITPLANE_START)
			return HITPLANE_START;
		VectorSubtract(hit, start, delta);
		dist = ep_vecdist(delta);
		if (dist < closest) {
			closest = dist;
			bestmodel = i;
			bestplane = planenum;
		}
		gbsp_HitType = HITTYPE_HULL;
	}
	if (bestplane >= 0) {
		ep_invert = ep_GetPlaneHitPt(&ep_bsp->dmodels[bestmodel], &ep_bsp->dplanes[bestplane], start, end, hit);
		VectorCopy(hit, end);
		ep_model = bestmodel;
	}
	return bestplane;
}

dplane_t newfake;
dplane_t fakeplane;

int ep_Move_f(BSPFile *bsp, vec3_t start, vec3_t end, int hull)
{
	dplane_t *plane;
	int i, slope, pass, flags = 0, lastplane = 0;
	BSPEntity *entity;
	vec3_t desired, projected, delta;
	float frac, dist;
	dmodel_t *model;
	mat3_t inverse;

	ep_bsp = bsp;
	for (pass = 0; pass < MAX_CLIPPASSES; pass++) {
		VectorSubtract(end, start, delta);
		for (i = 0; i < 3; i++) {
			if (fabs(delta[i]) <= 0.04)
				delta[i] = 0;
		}
		if (delta[0] == 0 && delta[1] == 0 && delta[2] == 0) {
			VectorCopy(start, end);
			break;
		}
		VectorAdd(start, delta, end);
		VectorCopy(end, desired);
		i = ep_HitWorld(start, end, hull);
		if (i == HITPLANE_START) {
			VectorCopy(start, end);
			flags |= CLIP_SOLID;
			break;
		}
		if (i == HITPLANE_NONE)
			break;
		flags |= CLIP_PLANE;
		plane = &bsp->dplanes[i];
		model = &bsp->dmodels[ep_model];
		entity = &bsp->entities[model->entity];
		if (entity->type)
			flags |= CLIP_ENTITY;
		slope = 0;
		if (!ep_invert) {
			if (g_collRecord) {
				VectorCopy(plane->normal, g_collNorm);
			}
			if (plane->normal[1] > 0) {
				flags |= CLIP_FLOOR;
				if (plane->normal[1] < 0.2) {
					if (g_SlopeCorrect) {
						flags |= CLIP_SLOPE;
						slope = 1;
						g_hitslope = 1;
					}
				}
				VectorCopy(plane->normal, g_floorVec);
				g_floorDist = plane->dist;
				g_floorType = 1;
			}
		} else {
			if (g_collRecord) {
				VectorCopy(plane->normal, g_collNorm);
				VectorInverse(g_collNorm);
			}
			if (plane->normal[1] < 0) {
				flags |= CLIP_FLOOR;
				if (plane->normal[1] > -0.2) {
					if (g_SlopeCorrect) {
						flags |= CLIP_SLOPE;
						slope = 1;
						g_hitslope = 1;
					}
				}
				VectorCopy(plane->normal, g_floorVec);
				g_floorDist = plane->dist;
				g_floorType = 1;
			}
		}
		if (plane->normal[1] == 0)
			flags |= CLIP_WALL;
		entity = &ep_bsp->entities[model->entity];
		Mat3_TransposeCopy(entity->rotation, inverse);
		if (pass == 0) {
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, inverse);
				asm_rotate_vec(end, end, inverse);
				asm_rotate_vec(start, start, inverse);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorSubtract(desired, model->origin, desired);
				VectorSubtract(end, model->origin, end);
				VectorSubtract(start, model->origin, start);
			}
			if (!g_fakeplane) {
				frac = DotProduct(desired, plane->normal);
				frac -= plane->dist;
				frac = -frac;
				if (frac < 0)
					frac += -DIST_EPSILON;
				else
					frac += DIST_EPSILON;
				if (!slope) {
					VectorCopy(end, start);
					VectorScale(plane->normal, frac, end);
					VectorAdd(end, desired, end);
				} else {
					VectorScale(plane->normal, frac, projected);
					VectorAdd(projected, desired, projected);
					if (projected[1] > end[1]) {
						VectorCopy(plane->normal, fakeplane.normal);
						fakeplane.normal[1] = 0;
						VectorNormalize(fakeplane.normal);
						fakeplane.dist = DotProduct(end, fakeplane.normal);
						CrossProduct(plane->normal, fakeplane.normal, delta);
						VectorNormalize(delta);
						dist = DotProduct(end, delta);
						frac = DotProduct(desired, delta);
						frac -= dist;
						VectorCopy(end, start);
						VectorScale(delta, frac, end);
						VectorAdd(end, start, end);
						flags |= CLIP_CREASE;
						pass++;
					} else {
						VectorCopy(end, start);
						VectorCopy(projected, end);
					}
				}
			} else {
				VectorCopy(plane->normal, fakeplane.normal);
				fakeplane.dist = plane->dist;
				if (fakeplane.normal[1] < 1.0 && fakeplane.normal[1] > -1.0) {
					fakeplane.normal[1] = 0;
					VectorNormalize(fakeplane.normal);
					fakeplane.dist = DotProduct(end, fakeplane.normal);
				}
				frac = DotProduct(desired, fakeplane.normal);
				frac -= fakeplane.dist;
				frac = -frac;
				if (frac < 0)
					frac += -DIST_EPSILON;
				else
					frac += DIST_EPSILON;
				VectorCopy(end, start);
				VectorScale(fakeplane.normal, frac, end);
				VectorAdd(end, desired, end);
			}
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, entity->rotation);
				asm_rotate_vec(end, end, entity->rotation);
				asm_rotate_vec(start, start, entity->rotation);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorAdd(desired, model->origin, desired);
				VectorAdd(end, model->origin, end);
				VectorAdd(start, model->origin, start);
			}
		} else if (pass == 1) {
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, inverse);
				asm_rotate_vec(end, end, inverse);
				asm_rotate_vec(start, start, inverse);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorSubtract(desired, model->origin, desired);
				VectorSubtract(end, model->origin, end);
				VectorSubtract(start, model->origin, start);
			}
			if (!g_fakeplane) {
				CrossProduct(plane->normal, ep_bsp->dplanes[lastplane].normal, delta);
				VectorNormalize(delta);
				dist = DotProduct(end, delta);
				frac = DotProduct(desired, delta);
				frac -= dist;
				if (!slope) {
					VectorCopy(end, start);
					VectorScale(delta, frac, end);
					VectorAdd(end, start, end);
				} else {
					VectorScale(delta, frac, projected);
					VectorAdd(projected, end, projected);
					if (projected[1] > end[1]) {
						VectorCopy(plane->normal, newfake.normal);
						newfake.normal[1] = 0;
						VectorNormalize(newfake.normal);
						newfake.dist = DotProduct(end, newfake.normal);
						CrossProduct(newfake.normal, ep_bsp->dplanes[lastplane].normal, delta);
						VectorNormalize(delta);
						dist = DotProduct(end, delta);
						frac = DotProduct(desired, delta);
						frac -= dist;
						VectorCopy(end, start);
						VectorScale(delta, frac, end);
						VectorAdd(end, start, end);
						flags |= CLIP_CREASE;
					} else {
						VectorCopy(end, start);
						VectorCopy(projected, end);
					}
				}
			} else {
				VectorCopy(plane->normal, newfake.normal);
				newfake.dist = plane->dist;
				if (newfake.normal[1] < 1.0 && newfake.normal[1] > -1.0) {
					newfake.normal[1] = 0;
					VectorNormalize(newfake.normal);
					newfake.dist = DotProduct(end, newfake.normal);
				}
				CrossProduct(newfake.normal, fakeplane.normal, delta);
				VectorNormalize(delta);
				dist = DotProduct(end, delta);
				frac = DotProduct(desired, delta);
				frac -= dist;
				VectorCopy(end, start);
				VectorScale(delta, frac, end);
				end[1] = 0;
				VectorAdd(end, start, end);
			}
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, entity->rotation);
				asm_rotate_vec(end, end, entity->rotation);
				asm_rotate_vec(start, start, entity->rotation);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorAdd(desired, model->origin, desired);
				VectorAdd(end, model->origin, end);
				VectorAdd(start, model->origin, start);
			}
		} else {
			break;
		}
		lastplane = i;
	}
	return flags;
}

vec3_t g_vSpecialDir;

int ep_Move_Special(BSPFile *bsp, vec3_t start, vec3_t end, int hull)
{
	int flags = 0, i, pass, slope, lastplane = 0;
	dplane_t *plane;
	float frac, dist;
	dmodel_t *model;
	vec3_t delta, desired, projected;
	BSPEntity *entity;
	mat3_t inverse;

	ep_bsp = bsp;
	for (pass = 0; pass < MAX_CLIPPASSES; pass++) {
		VectorSubtract(end, start, delta);
		for (i = 0; i < 3; i++) {
			if (fabs(delta[i]) <= 0.04)
				delta[i] = 0;
		}
		if (delta[0] == 0 && delta[1] == 0 && delta[2] == 0) {
			VectorCopy(start, end);
			break;
		}
		VectorAdd(start, delta, end);
		VectorCopy(end, desired);
		VectorSubtract(end, start, g_vSpecialDir);
		i = ep_HitWorld(start, end, hull);
		if (i == HITPLANE_START) {
			VectorCopy(start, end);
			flags |= CLIP_SOLID;
			break;
		}
		if (i == HITPLANE_NONE)
			break;
		flags |= CLIP_PLANE;
		plane = &bsp->dplanes[i];
		model = &bsp->dmodels[ep_model];
		slope = 0;
		if (!ep_invert) {
			if (g_collRecord) {
				VectorCopy(plane->normal, g_collNorm);
			}
			if (plane->normal[1] > 0) {
				flags |= CLIP_FLOOR;
				if (plane->normal[1] < 0.2) {
					if (g_SlopeCorrect) {
						flags |= CLIP_SLOPE;
						slope = 1;
						g_hitslope = 1;
					}
				}
				VectorCopy(plane->normal, g_floorVec);
				g_floorDist = plane->dist;
				g_floorType = 1;
			}
		} else {
			if (g_collRecord) {
				VectorCopy(plane->normal, g_collNorm);
				VectorInverse(g_collNorm);
			}
			if (plane->normal[1] < 0) {
				flags |= CLIP_FLOOR;
				if (plane->normal[1] > -0.2) {
					if (g_SlopeCorrect) {
						flags |= CLIP_SLOPE;
						slope = 1;
						g_hitslope = 1;
					}
				}
				VectorCopy(plane->normal, g_floorVec);
				g_floorDist = plane->dist;
				g_floorType = 1;
			}
		}
		if (plane->normal[1] == 0)
			flags |= CLIP_WALL;
		if (fabs(plane->normal[1]) != 0 || fabs(plane->normal[1]) != 1)
			return flags;
		entity = &ep_bsp->entities[model->entity];
		Mat3_TransposeCopy(entity->rotation, inverse);
		if (pass == 0) {
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, inverse);
				asm_rotate_vec(end, end, inverse);
				asm_rotate_vec(start, start, inverse);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorSubtract(desired, model->origin, desired);
				VectorSubtract(end, model->origin, end);
				VectorSubtract(start, model->origin, start);
			}
			frac = DotProduct(desired, plane->normal);
			frac -= plane->dist;
			frac = -frac;
			if (frac < 0)
				frac += -DIST_EPSILON;
			else
				frac += DIST_EPSILON;
			if (!slope) {
				VectorCopy(end, start);
				VectorScale(plane->normal, frac, end);
				VectorAdd(end, desired, end);
			} else {
				VectorScale(plane->normal, frac, projected);
				VectorAdd(projected, desired, projected);
				if (projected[1] > end[1]) {
					VectorCopy(plane->normal, fakeplane.normal);
					fakeplane.normal[1] = 0;
					VectorNormalize(fakeplane.normal);
					fakeplane.dist = DotProduct(end, fakeplane.normal);
					CrossProduct(plane->normal, fakeplane.normal, delta);
					VectorNormalize(delta);
					dist = DotProduct(end, delta);
					frac = DotProduct(desired, delta);
					frac -= dist;
					VectorCopy(end, start);
					VectorScale(delta, frac, end);
					VectorAdd(end, start, end);
					flags |= CLIP_CREASE;
					pass++;
				} else {
					VectorCopy(end, start);
					VectorCopy(projected, end);
				}
			}
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, entity->rotation);
				asm_rotate_vec(end, end, entity->rotation);
				asm_rotate_vec(start, start, entity->rotation);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorAdd(desired, model->origin, desired);
				VectorAdd(end, model->origin, end);
				VectorAdd(start, model->origin, start);
			}
		} else if (pass == 1) {
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, inverse);
				asm_rotate_vec(end, end, inverse);
				asm_rotate_vec(start, start, inverse);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorSubtract(desired, model->origin, desired);
				VectorSubtract(end, model->origin, end);
				VectorSubtract(start, model->origin, start);
			}
			CrossProduct(plane->normal, ep_bsp->dplanes[lastplane].normal, delta);
			VectorNormalize(delta);
			dist = DotProduct(end, delta);
			frac = DotProduct(desired, delta);
			frac -= dist;
			if (!slope) {
				VectorCopy(end, start);
				VectorScale(delta, frac, end);
				VectorAdd(end, start, end);
			} else {
				VectorScale(delta, frac, projected);
				VectorAdd(projected, end, projected);
				if (projected[1] > end[1]) {
					VectorCopy(plane->normal, newfake.normal);
					newfake.normal[1] = 0;
					VectorNormalize(newfake.normal);
					newfake.dist = DotProduct(end, newfake.normal);
					CrossProduct(newfake.normal, ep_bsp->dplanes[lastplane].normal, delta);
					VectorNormalize(delta);
					dist = DotProduct(end, delta);
					frac = DotProduct(desired, delta);
					frac -= dist;
					VectorCopy(end, start);
					VectorScale(delta, frac, end);
					VectorAdd(end, start, end);
					flags |= CLIP_CREASE;
				} else {
					VectorCopy(end, start);
					VectorCopy(projected, end);
				}
			}
			if (entity->type == ENTTYPE_ROTATE) {
				VectorSubtract(desired, entity->pivot, desired);
				VectorSubtract(end, entity->pivot, end);
				VectorSubtract(start, entity->pivot, start);
				asm_rotate_vec(desired, desired, entity->rotation);
				asm_rotate_vec(end, end, entity->rotation);
				asm_rotate_vec(start, start, entity->rotation);
				VectorAdd(desired, entity->pivot, desired);
				VectorAdd(end, entity->pivot, end);
				VectorAdd(start, entity->pivot, start);
			} else {
				VectorAdd(desired, model->origin, desired);
				VectorAdd(end, model->origin, end);
				VectorAdd(start, model->origin, start);
			}
		} else {
			break;
		}
		lastplane = i;
	}
	return flags;
}

int ep_Move(BSPFile *bsp, vec3_t start, vec3_t end, int hull)
{
	vec3_t delta;
	int i, flags = 0;
	dplane_t *plane;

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
	ep_bsp = bsp;
	i = ep_HitWorld(start, end, hull);
	if (i == HITPLANE_START) {
		VectorCopy(start, end);
		flags |= CLIP_SOLID;
		goto done;
	}
	if (i == HITPLANE_NONE)
		goto done;
	flags |= CLIP_PLANE;
	plane = &bsp->dplanes[i];
	if (!ep_invert) {
		if (g_collRecord) {
			VectorCopy(plane->normal, g_collNorm);
		}
		if (plane->normal[1] > 0) {
			flags |= CLIP_FLOOR;
			VectorCopy(plane->normal, g_floorVec);
			g_floorDist = plane->dist;
			g_floorType = 1;
		}
	} else {
		if (g_collRecord) {
			VectorCopy(plane->normal, g_collNorm);
			VectorInverse(g_collNorm);
		}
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

int entobj_hitmodel(BSPFile *bsp, dmodel_t *model, vec3_t pos, vec3_t delta, float height, int hull, int mode)
{
	vec3_t hit, start, end, saved;
	vec3_t bounds[2];
	int planenum;

	ep_bsp = bsp;
	ep_hullnum = hull;
	if (hull == 0) {
		ep_usedrawhull = 1;
	} else {
		ep_usedrawhull = 0;
		ep_cliphullnum = hull - 1;
	}
	VectorCopy(pos, start);
	VectorAdd(start, delta, end);
	if (mode != ENTTYPE_ROTATE) {
		ep_SetMoveBounds(bounds, start, end);
		if (!ep_BSPModelInBounds(model, bounds))
			goto top;
	}
	planenum = ep_HitBSPModel(model, start, end, hit);
	if (planenum == HITPLANE_NONE) {
		VectorCopy(end, saved);
	} else if (planenum == HITPLANE_START) {
		return ENTHIT_SOLID;
	} else if (planenum >= 0) {
		ep_GetPlaneHitPt(model, &bsp->dplanes[planenum], start, end, hit);
		VectorCopy(hit, pos);
		return ENTHIT_BOTTOM;
	}
top:
	VectorCopy(pos, start);
	start[1] += height;
	VectorAdd(start, delta, end);
	if (mode != ENTTYPE_ROTATE) {
		ep_SetMoveBounds(bounds, start, end);
		if (!ep_BSPModelInBounds(model, bounds))
			return ENTHIT_NONE;
	}
	planenum = ep_HitBSPModel(model, start, end, hit);
	if (planenum == HITPLANE_NONE) {
		if (mode != ENTTYPE_ROTATE)
			return ENTHIT_NONE;
	} else if (planenum == HITPLANE_START) {
		return ENTHIT_SOLID;
	} else if (planenum >= 0) {
		ep_GetPlaneHitPt(model, &bsp->dplanes[planenum], start, end, hit);
		VectorCopy(hit, pos);
		pos[1] -= height;
		return ENTHIT_TOP;
	}
	if (mode == ENTTYPE_ROTATE) {
		VectorCopy(saved, start);
		VectorCopy(saved, end);
		end[1] += height;
		if (ep_HitBSPModel(model, start, end, hit) >= 0)
			return ENTHIT_MIDDLE;
	}
	return ENTHIT_NONE;
}

int rotobj_hitmodel(BSPFile *bsp, dmodel_t *model, vec3_t pos, vec3_t delta, float height, int hull)
{
	vec3_t end, hit, start;
	int planenum;

	ep_bsp = bsp;
	ep_hullnum = hull;
	if (hull == 0) {
		ep_usedrawhull = 1;
	} else {
		ep_usedrawhull = 0;
		ep_cliphullnum = hull - 1;
	}
	VectorCopy(pos, start);
	VectorAdd(start, delta, end);
	planenum = ep_HitBSPModel(model, start, end, hit);
	if (planenum == HITPLANE_NONE) {
	} else if (planenum == HITPLANE_START) {
		return ENTHIT_SOLID;
	} else if (planenum >= 0) {
		ep_GetPlaneHitPt(model, &bsp->dplanes[planenum], start, end, hit);
		VectorCopy(hit, pos);
		return ENTHIT_BOTTOM;
	}

	VectorCopy(pos, start);
	start[1] += height;
	VectorAdd(start, delta, end);
	planenum = ep_HitBSPModel(model, start, end, hit);
	if (planenum == HITPLANE_NONE) {
		return ENTHIT_NONE;
	} else if (planenum == HITPLANE_START) {
		return ENTHIT_SOLID;
	} else if (planenum >= 0) {
		ep_GetPlaneHitPt(model, &bsp->dplanes[planenum], start, end, hit);
		VectorCopy(hit, pos);
		pos[1] -= height;
		return ENTHIT_TOP;
	}
	return ENTHIT_NONE;
}
