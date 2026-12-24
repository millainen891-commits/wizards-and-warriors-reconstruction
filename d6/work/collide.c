#include "rotobj.h"
#include "bsp.h"
#include "bsp_phys.h"
#include "collisio.h"
#include "d6glob.h"
#include "tnew.h"
#include "wcoll.h"
#include "collide.h"

#define MAX_COLLIDEPTS (1024)
#define COLLIDE_EPSILON (0.001)

static u8 s_searchdone;
static int temp_planes[MAX_COLLIDEPTS][2];
static vec3_t temp_points[MAX_COLLIDEPTS][2];
static int collideplane;
static vec3_t truestart;
static int num_temp_points;
static BSPFile *s_bsp;
static i16 s_contents;
static vec3_t nada = { 0, 0, 0 };
u8 g_usebody = 1, g_bspmaptype = 1, g_terrainmaptype = 1;
extern int InBSPArea(const vec3_t);

void collide_BSPvalidpoint_r(vec3_t p, i16 node)
{
	dplane_t *plane;
	float d;

	if (s_searchdone)
		return;
	if (node < 0) {
		s_contents = node;
		s_searchdone = 1;
		return;
	}
	plane = &s_bsp->dplanes[s_bsp->dclipnodes[node].planenum];
	d = DotProduct(p, plane->normal);
	d -= plane->dist;
	if (d > 0)
		collide_BSPvalidpoint_r(p, s_bsp->dclipnodes[node].children[0]);
	else
		collide_BSPvalidpoint_r(p, s_bsp->dclipnodes[node].children[1]);
}

static u8 wascollide;

static int ppflag;
static u8 s_mcoll;
static int numpp;

u8 collide_BSPvalidpoint(vec3_t p, int model, int hull)
{
	i16 head;

	if (model >= s_bsp->nummodels)
		return 0;
	if (hull < 1)
		hull = 1;
	else if (hull > 2)
		hull = 2;
	s_searchdone = 0;
	head = s_bsp->dmodels[model].headnode[hull];
	collide_BSPvalidpoint_r(p, head);
	if (s_contents == CONTENTS_EMPTY)
		return 1;
	return 0;
}

static u8 nClassifyPoint(vec3_t p, dplane_t *plane)
{
	float d;

	d = DotProduct(p, plane->normal);
	d -= plane->dist;
	if (d > 0)
		return 1;
	return 0;
}

static int SplitSegment(vec3_t start, vec3_t end, dplane_t *plane, vec3_t split)
{
	int counts[3], sides[2];
	float dists[2], frac;

	counts[0] = counts[1] = counts[2] = 0;
	dists[0] = DotProduct(start, plane->normal);
	dists[0] -= plane->dist;
	if (dists[0] > COLLIDE_EPSILON)
		sides[0] = SIDE_FRONT;
	else if (dists[0] < -COLLIDE_EPSILON)
		sides[0] = SIDE_BACK;
	else
		sides[0] = SIDE_ON;
	counts[sides[0]]++;
	dists[1] = DotProduct(end, plane->normal);
	dists[1] -= plane->dist;
	if (dists[1] > COLLIDE_EPSILON)
		sides[1] = SIDE_FRONT;
	else if (dists[1] < -COLLIDE_EPSILON)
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

static void FindBSPCollision_r(BSPFile *bsp, i16 node, vec3_t start, vec3_t end, int firstplane, int lastplane)
{
	int front, back, side, planenum;
	vec3_t mid;
	dplane_t *plane;

	if (wascollide)
		return;
	if (node < 0) {
		if (node == CONTENTS_SOLID) {
			wascollide = 1;
			collideplane = firstplane;
		}
		return;
	}
	planenum = bsp->dclipnodes[node].planenum;
	plane = &bsp->dplanes[planenum];
	side = SplitSegment(start, end, plane, mid);
	if (side == SPLIT_FRONT) {
		FindBSPCollision_r(bsp, bsp->dclipnodes[node].children[0], start, end, firstplane, lastplane);
		return;
	}
	if (side == SPLIT_BACK) {
		FindBSPCollision_r(bsp, bsp->dclipnodes[node].children[1], start, end, firstplane, lastplane);
		return;
	}
	front = num_temp_points++;
	back = num_temp_points++;
	if (side == SPLIT_FRONTBACK) {
		VectorCopy(start, temp_points[front][0]);
		VectorCopy(mid, temp_points[front][1]);
		VectorCopy(mid, temp_points[back][0]);
		VectorCopy(end, temp_points[back][1]);
		temp_planes[front][0] = firstplane;
		temp_planes[front][1] = planenum;
		temp_planes[back][0] = planenum;
		temp_planes[back][1] = lastplane;
	} else {
		VectorCopy(mid, temp_points[front][0]);
		VectorCopy(end, temp_points[front][1]);
		VectorCopy(start, temp_points[back][0]);
		VectorCopy(mid, temp_points[back][1]);
		temp_planes[front][0] = planenum;
		temp_planes[front][1] = lastplane;
		temp_planes[back][0] = firstplane;
		temp_planes[back][1] = planenum;
	}
	if (nClassifyPoint(truestart, plane)) {
		FindBSPCollision_r(bsp, bsp->dclipnodes[node].children[0], temp_points[front][0], temp_points[front][1], temp_planes[front][0], temp_planes[front][1]);
		FindBSPCollision_r(bsp, bsp->dclipnodes[node].children[1], temp_points[back][0], temp_points[back][1], temp_planes[back][0], temp_planes[back][1]);
	} else {
		FindBSPCollision_r(bsp, bsp->dclipnodes[node].children[1], temp_points[back][0], temp_points[back][1], temp_planes[back][0], temp_planes[back][1]);
		FindBSPCollision_r(bsp, bsp->dclipnodes[node].children[0], temp_points[front][0], temp_points[front][1], temp_planes[front][0], temp_planes[front][1]);
	}
}

u8 StopAtBSPCollision(BSPFile *bsp, vec3_t from, vec3_t to, int model)
{
	vec3_t start, delta, end;
	float t1, t2, offset, frac;
	i16 head;

	VectorCopy(to, end);
	VectorCopy(from, start);
	VectorCopy(start, truestart);
	if (!ValidBSPPoint(bsp, start, model, 0))
		return 0;
	head = bsp->dmodels[model].headnode[1];
	wascollide = 0;
	num_temp_points = 0;
	FindBSPCollision_r(bsp, head, start, end, -1, -1);
	if (wascollide && collideplane >= 0) {
		VectorCopy(to, end);
		VectorCopy(from, start);
		t1 = DotProduct(start, bsp->dplanes[collideplane].normal);
		if (t1 - bsp->dplanes[collideplane].dist <= 0)
			offset = -0.01f;
		else
			offset = 0.01f;
		t2 = DotProduct(end, bsp->dplanes[collideplane].normal);
		frac = (bsp->dplanes[collideplane].dist + offset - t1) / (t2 - t1);
		VectorSubtract(end, start, delta);
		VectorScale(delta, frac, delta);
		VectorAdd(delta, start, delta);
		VectorCopy(delta, to);
		return 1;
	}
	return 0;
}

float ModelCollisionDist(BSPFile *bsp, int model, vec3_t from, vec3_t to)
{
	float dist;
	vec3_t start, end, delta;

	VectorCopy(from, start);
	VectorCopy(to, end);
	if (StopAtBSPCollision(bsp, start, end, model)) {
		VectorSubtract(end, from, delta);
		s_mcoll = 1;
		dist = VectorMagnitude(delta);
	} else {
		s_mcoll = 0;
		dist = 999999.0f;
	}
	return dist;
}

int FindClosestModel(BSPFile *bsp, vec3_t from, vec3_t to)
{
	float best, dist;
	int best_model, i;
	vec3_t delta, start, end;
	dmodel_t *model;

	best_model = 0;
	VectorSubtract(to, from, delta);
	best = VectorMagnitude(delta);
	dist = ModelCollisionDist(bsp, 0, from, to);
	if (s_mcoll && best > dist)
		best = dist;
	for (i = 1; i < bsp->nummodels; i++) {
		model = &bsp->dmodels[i];
		VectorSubtract(from, model->origin, start);
		VectorSubtract(to, model->origin, end);
		dist = ModelCollisionDist(bsp, i, start, end);
		if (s_mcoll && best > dist) {
			best = dist;
			best_model = i;
		}
	}
	return best_model;
}

extern int g_clipflags;

extern int tadjb_value;

int collide_seg2world(Terrain *terrain, vec3_t from, vec3_t to, u8 slide, int adjust, float height)
{
	u8 inBsp, flags;
	vec3_t start, localStart;
	float dx;
	int i;
	u8 inBounds;
	int area, saved;
	vec3_t localEnd, delta, base;
	float boundDist;
	vec3_t target, bound;
	float dy;
	RotObj *object;
	float dz;
	vec3_t dist;

	saved = 0;
	inBsp = 0;
	inBounds = 0;
	flags = 0;
	VectorCopy(from, start);
	g_floorType = 0;
	g_clipflags = 0;
	if (g_bspmaptype) {
		area = InBSPArea(start);
		inBsp = area != -1 ? 1 : 0;
		if (!inBsp) {
			area = InBSPBounds(terrain, to);
			inBounds = area != -1 ? 1 : 0;
		} else {
			inBounds = 0;
		}
		if (inBsp || inBounds) {
			s_bsp = bspListBSP[area];
			g_floorBSP = area;
			if (height != 0) {
				World2BspTrans(s_bsp, from, base);
				start[1] += height;
				World2BspTrans(s_bsp, start, localStart);
				ep_Move(s_bsp, base, localStart, 1);
			} else {
				World2BspTrans(s_bsp, start, localStart);
			}
			World2BspTrans(s_bsp, to, localEnd);
			dz = localEnd[2] - localStart[2];
			dy = localEnd[1] - localStart[1];
			dx = localEnd[0] - localStart[0];
			if (slide) {
				delta[0] = dx;
				delta[1] = dy;
				delta[2] = dz;
				if (!VectorCompare(delta, nada)) {
					numpp = 0;
					ppflag = 0;
					VectorCopy(localEnd, target);
					if (!g_bSpecialHit)
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
					else
						flags |= ep_Move_Special(s_bsp, localStart, localEnd, 1);
					if (ValidBSPPoint(s_bsp, localEnd, 0, 0)) {
						Bsp2WorldTrans(s_bsp, localEnd, to);
					} else if (target[1] != localStart[1]) {
						localEnd[0] = localStart[0];
						localEnd[2] = localStart[2];
						localEnd[1] = target[1];
						if (!g_bSpecialHit)
							flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						else
							flags |= ep_Move_Special(s_bsp, localStart, localEnd, 1);
						if (ValidBSPPoint(s_bsp, localEnd, 0, 0)) {
							Bsp2WorldTrans(s_bsp, localEnd, to);
						} else {
							flags = CLIP_WALL;
							VectorCopy(from, to);
						}
					} else {
						flags = CLIP_WALL;
						VectorCopy(from, to);
					}
				}
			} else {
				delta[0] = dx;
				delta[1] = dy;
				delta[2] = dz;
				if (!VectorCompare(delta, nada)) {
					VectorCopy(localEnd, target);
					flags |= ep_Move(s_bsp, localStart, localEnd, 1);
					if (ValidBSPPoint(s_bsp, localEnd, 0, 0)) {
						Bsp2WorldTrans(s_bsp, localEnd, to);
					} else if (target[1] != localStart[1]) {
						localEnd[0] = localStart[0];
						localEnd[2] = localStart[2];
						localEnd[1] = target[1];
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (ValidBSPPoint(s_bsp, localEnd, 0, 0)) {
							Bsp2WorldTrans(s_bsp, localEnd, to);
						} else {
							flags = CLIP_WALL;
							VectorCopy(from, to);
						}
					} else {
						flags = CLIP_WALL;
						VectorCopy(from, to);
					}
				}
			}
			if (inBounds && flags) {
				VectorCopy(to, bound);
				saved = 1;
			}
		}
		if (GatherRotObjects(from, to)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, start, localStart);
				World2RotObjTrans(object, to, localEnd);
				if (height != 0) {
					World2RotObjTrans(object, from, base);
					localStart[1] += height / BSP_SCALE;
					ep_Move(s_bsp, base, localStart, 1);
				}
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (ValidBSPPoint(s_bsp, localEnd, 0, 0)) {
							RotObj2WorldTrans(object, localEnd, to);
						} else {
							RotObj2WorldTrans(object, localEnd, localEnd);
							if (RObj_FindFreeSpace(object, localEnd, to)) {
								flags = CLIP_WALL;
							} else {
								flags = CLIP_WALL;
								VectorCopy(from, to);
							}
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (ValidBSPPoint(s_bsp, localEnd, 0, 0)) {
							RotObj2WorldTrans(object, localEnd, to);
						} else {
							RotObj2WorldTrans(object, localEnd, localEnd);
							if (RObj_FindFreeSpace(object, localEnd, to)) {
								flags = CLIP_WALL;
							} else {
								flags = CLIP_WALL;
								VectorCopy(from, to);
							}
						}
					}
				}
			}
		}
		g_clipflags = flags;
	}
	if (g_terrainmaptype && !inBsp) {
		if (to[0] < 0)
			to[0] = 0;
		else if (to[0] >= terrain->width * TILE_SIZE)
			to[0] = terrain->width * TILE_SIZE - 1;
		if (to[2] < 0)
			to[2] = 0;
		else if (to[2] >= terrain->width * TILE_SIZE)
			to[2] = terrain->width * TILE_SIZE - 1;
		Terrain_AdjustBase(terrain, to, adjust);
		if (tadjb_value || adjust)
			g_clipflags = CLIP_FLOOR;
		if (inBounds && saved) {
			VectorSubtract(bound, from, dist);
			boundDist = VectorMagnitude(dist);
			VectorSubtract(to, from, dist);
			if (VectorMagnitude(dist) > boundDist) {
				VectorCopy(bound, to);
			}
		}
	}
	return (inBsp ? COLLIDE_INBSP : 0) | (inBounds ? COLLIDE_INBOUNDS : 0) | (flags ? COLLIDE_HIT : 0) | ((flags & CLIP_WALL) ? COLLIDE_WALL : 0);
}

static int BSPBoundGetMidPoint(vec3_t start, vec3_t end, dplane_t *planes, vec3_t mid)
{
	int i, side, hit;

	hit = 0;
	VectorCopy(end, mid);
	for (i = 0; i < 4; i++) {
		side = ep_SplitSegment(&planes[i], start, mid, mid);
		if (side != SPLIT_BACK && side != SPLIT_FRONT)
			hit = 1;
	}
	return hit;
}

static int BSPBoundGetSide(vec3_t p, dplane_t *planes)
{
	int i;
	float d;

	for (i = 0; i < 4; i++) {
		d = DotProduct(p, planes[i].normal);
		d -= planes[i].dist;
		if (d > SPLIT_EPSILON)
			return 1;
		if (d > -SPLIT_EPSILON)
			return 2;
	}
	return 0;
}

void ClipBSPBound(BSPFile *bsp, vec3_t start, vec3_t end)
{
	dplane_t planes[4];
	vec3_t mid;

	planes[0].normal[0] = -1;
	planes[0].normal[1] = 0;
	planes[0].normal[2] = 0;
	planes[0].dist = -bspBounds[bsp->id][BOUND_X0] * TILE_SIZE;
	planes[2].normal[0] = 1;
	planes[2].normal[1] = 0;
	planes[2].normal[2] = 0;
	planes[2].dist = bspBounds[bsp->id][BOUND_X1] * TILE_SIZE;
	planes[1].normal[0] = 0;
	planes[1].normal[1] = 0;
	planes[1].normal[2] = -1;
	planes[1].dist = -bspBounds[bsp->id][BOUND_Z0] * TILE_SIZE;
	planes[3].normal[0] = 0;
	planes[3].normal[1] = 0;
	planes[3].normal[2] = 1;
	planes[3].dist = bspBounds[bsp->id][BOUND_Z1] * TILE_SIZE;
	if (BSPBoundGetSide(start, planes) == 0 && BSPBoundGetSide(end, planes) == 1) {
		if (BSPBoundGetMidPoint(start, end, planes, mid)) {
			VectorCopy(mid, end);
		}
	}
}

int PlaneHit(dplane_t *plane, vec3_t start, vec3_t end, vec3_t hit)
{
	float dists[2], frac;
	int counts[3], side;

	counts[0] = counts[1] = counts[2] = 0;
	dists[0] = DotProduct(start, plane->normal) - plane->dist;
	if (dists[0] > COLLIDE_EPSILON)
		side = SIDE_FRONT;
	else if (dists[0] < -COLLIDE_EPSILON)
		side = SIDE_BACK;
	else
		side = SIDE_ON;
	counts[side]++;
	dists[1] = DotProduct(end, plane->normal) - plane->dist;
	if (dists[1] > COLLIDE_EPSILON)
		side = SIDE_FRONT;
	else if (dists[1] < -COLLIDE_EPSILON)
		side = SIDE_BACK;
	else
		side = SIDE_ON;
	counts[side]++;
	if (!counts[SIDE_FRONT] || !counts[SIDE_BACK])
		return 0;
	frac = dists[0] / (dists[0] - dists[1]);
	VectorSubtract(end, start, hit);
	VectorScale(hit, frac, hit);
	VectorAdd(hit, start, hit);
	return 1;
}

int CameraTerrainHit(Terrain *terrain, vec3_t start, vec3_t end)
{
	int width, z0, x, z, dx, x0, z1, endz, x1, height, side, temp, tilex;
	int tilez, dz, endx;
	int hit = 0;
	vec3_t delta, best, cross;
	float length, nearest, dist;
	dplane_t *plane;
	u8 half;

	if (end[0] < 0) {
		hit = 1;
		end[0] = 0;
	} else if (end[0] >= terrain->width * TILE_SIZE) {
		end[0] = terrain->width * TILE_SIZE - 1;
		hit = 1;
	}
	if (end[2] < 0) {
		hit = 1;
		end[2] = 0;
	} else if (end[2] >= terrain->width * TILE_SIZE) {
		end[2] = terrain->width * TILE_SIZE - 1;
		hit = 1;
	}
	if (hit)
		return hit;
	x0 = (int)start[0] >> TILE_SHIFT;
	z0 = (int)start[2] >> TILE_SHIFT;
	x1 = (int)end[0] >> TILE_SHIFT;
	z1 = (int)end[2] >> TILE_SHIFT;
	if (x0 > x1) {
		temp = x0;
		x0 = x1;
		x1 = temp;
	}
	if (z0 > z1) {
		temp = z0;
		z0 = z1;
		z1 = temp;
	}
	width = x1 - x0;
	endx = x0 + width;
	height = z1 - z0;
	endz = height + z0;
	nearest = 999999;
	VectorCopy(end, best);
	for (z = z0; z <= endz; z++) {
		for (x = x0; x <= endx; x++) {
			plane = Terrain_XYToPlane(terrain, x, z);
			for (side = 0; side < 2; side++) {
				dist = DotProduct(start, plane->normal);
				dist -= plane->dist;
				if (dist < 0) {
					plane++;
					continue;
				}
				if (PlaneHit(plane, start, end, cross)) {
					tilex = (int)cross[0] >> TILE_SHIFT;
					tilez = (int)cross[2] >> TILE_SHIFT;
					if (tilex == x && tilez == z) {
						dx = cross[0] - x * TILE_SIZE;
						dz = cross[2] - z * TILE_SIZE;
						half = dx + dz > TILE_SIZE / 2;
						if (half != side) {
							plane++;
							continue;
						}
						VectorSubtract(cross, start, delta);
						length = VectorMagnitude(delta);
						if (length < nearest) {
							if (g_collRecord) {
								VectorCopy(plane->normal, g_collNorm);
							}
							nearest = length;
							VectorCopy(cross, best);
							hit = 1;
						}
					}
				}
				plane++;
			}
		}
	}
	VectorCopy(best, end);
	return hit;
}

int CameraHit(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull)
{
	int i, hit, area;
	vec3_t localEnd, start, localStart, delta, terrainStart, terrainEnd;
	int index, outsideFirst, endArea;
	u8 crosses, inBsp, flags;
	RotObj *object;

	inBsp = 1;
	hit = 0;
	flags = 0;
	g_clipflags = 0;
	VectorCopy(from, start);
	area = InBSPArea(start);
	endArea = InBSPArea(end);
	if (area != -1) {
		outsideFirst = 0;
		if (endArea == -1) {
			VectorCopy(end, terrainStart);
			ClipBSPBound(bspListBSP[area], start, terrainStart);
			VectorCopy(end, terrainEnd);
			VectorCopy(terrainStart, end);
			index = area;
			crosses = 1;
		} else {
			if (endArea != area)
				return 0;
			index = area;
			crosses = 0;
		}
	} else if (endArea != -1) {
		VectorCopy(start, terrainEnd);
		ClipBSPBound(bspListBSP[endArea], end, terrainEnd);
		VectorCopy(start, terrainStart);
		VectorCopy(terrainEnd, start);
		index = endArea;
		outsideFirst = 1;
		crosses = 1;
	} else {
		VectorCopy(start, terrainStart);
		VectorCopy(end, terrainEnd);
		crosses = 0;
		inBsp = 0;
	}
	if (outsideFirst == 1)
		goto checkTerrain;
checkBsp:
	if (inBsp || crosses) {
		s_bsp = bspListBSP[index];
		World2BspTrans(s_bsp, start, localStart);
		World2BspTrans(s_bsp, end, localEnd);
		if (slide) {
			VectorSubtract(localEnd, localStart, delta);
			if (!VectorCompare(delta, nada)) {
				numpp = 0;
				ppflag = 0;
				flags |= ep_Move_f(s_bsp, localStart, localEnd, hull);
				if (flags != 0) {
					Bsp2WorldTrans(s_bsp, localEnd, end);
					g_clipflags = flags;
					hit = 1;
				}
			}
		} else {
			VectorSubtract(localEnd, localStart, delta);
			if (!VectorCompare(delta, nada)) {
				flags |= ep_Move(s_bsp, localStart, localEnd, hull);
				if (flags != 0) {
					Bsp2WorldTrans(s_bsp, localEnd, end);
					g_clipflags = flags;
					hit = 1;
				}
			}
		}
		if (GatherRotObjects(start, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, start, localStart);
				World2RotObjTrans(object, end, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				}
			}
		}
		if (hit)
			goto done;
	}
	if (outsideFirst == 1)
		goto done;
checkTerrain:
	if (!inBsp || crosses) {
		if (CameraTerrainHit(terrain, terrainStart, terrainEnd)) {
			VectorCopy(terrainEnd, end);
			g_clipflags = CLIP_FLOOR;
			flags |= CLIP_FLOOR;
			hit = 1;
		} else if (outsideFirst != 1) {
			VectorCopy(terrainEnd, end);
		}
		if (GatherRotObjects(start, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, terrainStart, localStart);
				World2RotObjTrans(object, terrainEnd, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				}
			}
		}
		if (hit)
			goto done;
	}
	if (outsideFirst == 1)
		goto checkBsp;
done:
	return (inBsp ? COLLIDE_INBSP : 0) | (crosses ? COLLIDE_INBOUNDS : 0) | (flags ? COLLIDE_HIT : 0) | ((flags & CLIP_WALL) ? COLLIDE_WALL : 0);
}

int CameraHitBad(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull)
{
	int i, hit, area;
	vec3_t localEnd, start, localStart, delta, terrainStart, terrainEnd;
	int index, outsideFirst, endArea;
	u8 crosses, inBsp, flags;
	RotObj *object;

	inBsp = 1;
	hit = 0;
	flags = 0;
	g_clipflags = 0;
	VectorCopy(from, start);
	area = InBSPArea(start);
	endArea = InBSPArea(end);
	if (area != -1) {
		outsideFirst = 0;
		if (endArea == -1) {
			VectorCopy(end, terrainStart);
			ClipBSPBound(bspListBSP[area], start, terrainStart);
			VectorCopy(end, terrainEnd);
			VectorCopy(terrainStart, end);
			index = area;
			crosses = 1;
		} else {
			if (endArea != area)
				return 0;
			index = area;
			crosses = 0;
		}
	} else if (endArea != -1) {
		VectorCopy(start, terrainEnd);
		ClipBSPBound(bspListBSP[endArea], end, terrainEnd);
		VectorCopy(start, terrainStart);
		VectorCopy(terrainEnd, start);
		index = endArea;
		outsideFirst = 1;
		crosses = 1;
	} else {
		VectorCopy(start, terrainStart);
		VectorCopy(end, terrainEnd);
		crosses = 0;
		inBsp = 0;
	}
	if (outsideFirst == 1)
		goto checkTerrain;
checkBsp:
	if (inBsp || crosses) {
		gbsp_HitType = HITTYPE_BAD;
		s_bsp = bspListBSP[index];
		World2BspTrans(s_bsp, start, localStart);
		World2BspTrans(s_bsp, end, localEnd);
		if (slide) {
			VectorSubtract(localEnd, localStart, delta);
			if (!VectorCompare(delta, nada)) {
				numpp = 0;
				ppflag = 0;
				flags |= ep_Move_f(s_bsp, localStart, localEnd, hull);
				if (flags != 0) {
					Bsp2WorldTrans(s_bsp, localEnd, end);
					g_clipflags = flags;
					hit = 1;
				}
			}
		} else {
			VectorSubtract(localEnd, localStart, delta);
			if (!VectorCompare(delta, nada)) {
				flags |= ep_Move(s_bsp, localStart, localEnd, hull);
				if (flags != 0) {
					Bsp2WorldTrans(s_bsp, localEnd, end);
					g_clipflags = flags;
					hit = 1;
				}
			}
		}
		gbsp_HitType = HITTYPE_HULL;
		if (GatherRotObjects(start, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, start, localStart);
				World2RotObjTrans(object, end, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				}
			}
		}
		if (hit)
			goto done;
	}
	if (outsideFirst == 1)
		goto done;
checkTerrain:
	if (!inBsp || crosses) {
		if (CameraTerrainHit(terrain, terrainStart, terrainEnd)) {
			VectorCopy(terrainEnd, end);
			g_clipflags = CLIP_FLOOR;
			flags |= CLIP_FLOOR;
			hit = 1;
		} else if (outsideFirst != 1) {
			VectorCopy(terrainEnd, end);
		}
		if (GatherRotObjects(start, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, terrainStart, localStart);
				World2RotObjTrans(object, terrainEnd, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				}
			}
		}
		if (hit)
			goto done;
	}
	if (outsideFirst == 1)
		goto checkBsp;
done:
	return (inBsp ? COLLIDE_INBSP : 0) | (crosses ? COLLIDE_INBOUNDS : 0) | (flags ? COLLIDE_HIT : 0) | ((flags & CLIP_WALL) ? COLLIDE_WALL : 0);
}

int CameraHitNonSolid(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull)
{
	int i, hit, area;
	vec3_t localEnd, start, localStart, delta, terrainStart, terrainEnd;
	int index, outsideFirst, endArea;
	u8 crosses, inBsp, flags;
	RotObj *object;

	inBsp = 1;
	hit = 0;
	flags = 0;
	g_clipflags = 0;
	VectorCopy(from, start);
	area = InBSPArea(start);
	endArea = InBSPArea(end);
	if (area != -1) {
		outsideFirst = 0;
		if (endArea == -1) {
			VectorCopy(end, terrainStart);
			ClipBSPBound(bspListBSP[area], start, terrainStart);
			VectorCopy(end, terrainEnd);
			VectorCopy(terrainStart, end);
			index = area;
			crosses = 1;
		} else {
			if (endArea != area)
				return 0;
			index = area;
			crosses = 0;
		}
	} else if (endArea != -1) {
		VectorCopy(start, terrainEnd);
		ClipBSPBound(bspListBSP[endArea], end, terrainEnd);
		VectorCopy(start, terrainStart);
		VectorCopy(terrainEnd, start);
		index = endArea;
		outsideFirst = 1;
		crosses = 1;
	} else {
		VectorCopy(start, terrainStart);
		VectorCopy(end, terrainEnd);
		crosses = 0;
		inBsp = 0;
	}
	if (outsideFirst == 1)
		goto checkTerrain;
checkBsp:
	if (inBsp || crosses) {
		gbsp_HitType = HITTYPE_NONSOLID;
		s_bsp = bspListBSP[index];
		World2BspTrans(s_bsp, start, localStart);
		World2BspTrans(s_bsp, end, localEnd);
		if (slide) {
			VectorSubtract(localEnd, localStart, delta);
			if (!VectorCompare(delta, nada)) {
				numpp = 0;
				ppflag = 0;
				flags |= ep_Move_f(s_bsp, localStart, localEnd, hull);
				if (flags != 0) {
					Bsp2WorldTrans(s_bsp, localEnd, end);
					g_clipflags = flags;
					hit = 1;
				}
			}
		} else {
			VectorSubtract(localEnd, localStart, delta);
			if (!VectorCompare(delta, nada)) {
				flags |= ep_Move(s_bsp, localStart, localEnd, hull);
				if (flags != 0) {
					Bsp2WorldTrans(s_bsp, localEnd, end);
					g_clipflags = flags;
					hit = 1;
				}
			}
		}
		gbsp_HitType = HITTYPE_HULL;
		if (GatherRotObjects(start, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, start, localStart);
				World2RotObjTrans(object, end, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				}
			}
		}
		if (hit)
			goto done;
	}
	if (outsideFirst == 1)
		goto done;
checkTerrain:
	if (!inBsp || crosses) {
		if (CameraTerrainHit(terrain, terrainStart, terrainEnd)) {
			VectorCopy(terrainEnd, end);
			g_clipflags = CLIP_FLOOR;
			flags |= CLIP_FLOOR;
			hit = 1;
		} else if (outsideFirst != 1) {
			VectorCopy(terrainEnd, end);
		}
		if (GatherRotObjects(start, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, terrainStart, localStart);
				World2RotObjTrans(object, terrainEnd, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						if (flags != 0) {
							RotObj2WorldTrans(object, localEnd, end);
							g_clipflags = flags;
							hit = 1;
						}
					}
				}
			}
		}
		if (hit)
			goto done;
	}
	if (outsideFirst == 1)
		goto checkBsp;
done:
	return (inBsp ? COLLIDE_INBSP : 0) | (crosses ? COLLIDE_INBOUNDS : 0) | (flags ? COLLIDE_HIT : 0) | ((flags & CLIP_WALL) ? COLLIDE_WALL : 0);
}

int CameraHitWater(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull, float height)
{
	RotObj *object;
	int i, x, z, water, area;
	vec3_t hit, start, localStart, delta, localEnd;
	WaterTable *table;
	dplane_t plane;
	u8 inBounds, inBsp, flags;

	g_clipflags = 0;
	inBounds = 0;
	flags = 0;
	inBsp = 0;
	VectorCopy(from, start);
	if (g_bspmaptype) {
		area = InBSPArea(start);
		inBsp = area != -1 ? 1 : 0;
		if (!inBsp) {
			area = InBSPBounds(terrain, end);
			inBounds = area != -1 ? 1 : 0;
		} else {
			inBounds = 0;
		}
		if (inBsp || inBounds) {
			s_bsp = bspListBSP[area];
			World2BspTrans(s_bsp, start, localStart);
			World2BspTrans(s_bsp, end, localEnd);
			gbsp_HitType = HITTYPE_WATER;
			if (slide) {
				VectorSubtract(localEnd, localStart, delta);
				if (!VectorCompare(delta, nada)) {
					numpp = 0;
					ppflag = 0;
					flags |= ep_Move_f(s_bsp, localStart, localEnd, hull);
					Bsp2WorldTrans(s_bsp, localEnd, end);
				}
			} else {
				VectorSubtract(localEnd, localStart, delta);
				if (!VectorCompare(delta, nada)) {
					flags |= ep_Move(s_bsp, localStart, localEnd, hull);
					Bsp2WorldTrans(s_bsp, localEnd, end);
				}
			}
			gbsp_HitType = HITTYPE_HULL;
		}
		if (GatherRotObjects(from, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, start, localStart);
				World2RotObjTrans(object, end, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						RotObj2WorldTrans(object, localEnd, end);
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						RotObj2WorldTrans(object, localEnd, end);
					}
				}
			}
		}
		g_clipflags = flags;
	}
	if (g_terrainmaptype && !inBsp) {
		if (end[0] < 0)
			end[0] = 0;
		else if (end[0] > terrain->width * TILE_SIZE)
			end[0] = terrain->width * TILE_SIZE - 1;
		if (end[2] < 0)
			end[2] = 0;
		else if (end[2] > terrain->width * TILE_SIZE)
			end[2] = terrain->width * TILE_SIZE - 1;
		x = (int)end[0] >> TILE_SHIFT;
		z = (int)end[2] >> TILE_SHIFT;
		water = Terrain_XYToTile(terrain, x, z)->water;
		if (!water) {
			x = (int)from[0] >> TILE_SHIFT;
			z = (int)from[2] >> TILE_SHIFT;
			water = Terrain_XYToTile(terrain, x, z)->water;
		}
		if (water < MAX_WATER_TABLES)
			table = &gWaterTables[water];
		else
			table = &gWaterTables[1];
		plane.dist = table->base;
		plane.normal[0] = plane.normal[2] = 0;
		plane.normal[1] = 1;
		if (table->base > from[1]) {
			VectorCopy(from, end);
			flags |= CLIP_SOLID;
			g_clipflags = CLIP_SOLID;
		} else if (PlaneHit(&plane, from, end, hit)) {
			VectorCopy(hit, end);
			g_clipflags = CLIP_FLOOR;
			flags |= CLIP_FLOOR;
		}
		if (CameraTerrainHit(terrain, from, end)) {
			g_clipflags = CLIP_FLOOR;
			flags |= CLIP_FLOOR;
		}
	}
	return (inBsp ? COLLIDE_INBSP : 0) | (inBounds ? COLLIDE_INBOUNDS : 0) | (flags ? COLLIDE_HIT : 0) | ((flags & CLIP_WALL) ? COLLIDE_WALL : 0);
}

int CameraHitAir(Terrain *terrain, vec3_t from, vec3_t end, u8 slide, int unused, int hull, float height)
{
	vec3_t localEnd, delta, hit, start, localStart;
	dplane_t plane;
	int x, z, water, area, i;
	RotObj *object;
	WaterTable *table;
	u8 inBsp, flags, inBounds;

	g_clipflags = 0;
	inBounds = 0;
	flags = 0;
	inBsp = 0;
	VectorCopy(from, start);
	if (g_bspmaptype) {
		area = InBSPArea(start);
		inBsp = area != -1 ? 1 : 0;
		if (!inBsp) {
			area = InBSPBounds(terrain, end);
			inBounds = area != -1 ? 1 : 0;
		} else {
			inBounds = 0;
		}
		if (inBsp || inBounds) {
			s_bsp = bspListBSP[area];
			World2BspTrans(s_bsp, start, localStart);
			World2BspTrans(s_bsp, end, localEnd);
			gbsp_HitType = HITTYPE_AIR;
			if (slide) {
				VectorSubtract(localEnd, localStart, delta);
				if (!VectorCompare(delta, nada)) {
					numpp = 0;
					ppflag = 0;
					flags |= ep_Move_f(s_bsp, localStart, localEnd, hull);
					Bsp2WorldTrans(s_bsp, localEnd, end);
				}
			} else {
				VectorSubtract(localEnd, localStart, delta);
				if (!VectorCompare(delta, nada)) {
					flags |= ep_Move(s_bsp, localStart, localEnd, hull);
					Bsp2WorldTrans(s_bsp, localEnd, end);
				}
			}
			gbsp_HitType = HITTYPE_HULL;
		}
		if (GatherRotObjects(from, end)) {
			for (i = 0; i < g_nRotObjs; i++) {
				object = g_RotObjList[i];
				s_bsp = object->bsp;
				World2RotObjTrans(object, start, localStart);
				World2RotObjTrans(object, end, localEnd);
				if (slide) {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						numpp = 0;
						ppflag = 0;
						flags |= ep_Move_f(s_bsp, localStart, localEnd, 1);
						RotObj2WorldTrans(object, localEnd, end);
					}
				} else {
					VectorSubtract(localEnd, localStart, delta);
					if (!VectorCompare(delta, nada)) {
						flags |= ep_Move(s_bsp, localStart, localEnd, 1);
						RotObj2WorldTrans(object, localEnd, end);
					}
				}
			}
		}
		g_clipflags = flags;
	}
	if (g_terrainmaptype && !inBsp) {
		if (end[0] < 0)
			end[0] = 0;
		else if (end[0] > terrain->width * TILE_SIZE)
			end[0] = terrain->width * TILE_SIZE - 1;
		if (end[2] < 0)
			end[2] = 0;
		else if (end[2] > terrain->width * TILE_SIZE)
			end[2] = terrain->width * TILE_SIZE - 1;
		x = (int)end[0] >> TILE_SHIFT;
		z = (int)end[2] >> TILE_SHIFT;
		water = Terrain_XYToTile(terrain, x, z)->water;
		if (!water) {
			x = (int)from[0] >> TILE_SHIFT;
			z = (int)from[2] >> TILE_SHIFT;
			water = Terrain_XYToTile(terrain, x, z)->water;
		}
		if (water < MAX_WATER_TABLES)
			table = &gWaterTables[water];
		else
			table = &gWaterTables[1];
		plane.dist = table->base;
		plane.normal[0] = plane.normal[2] = 0;
		plane.normal[1] = 1;
		if (PlaneHit(&plane, from, end, hit)) {
			VectorCopy(hit, end);
		}
		if (CameraTerrainHit(terrain, from, end)) {
			g_clipflags = CLIP_FLOOR;
			flags |= CLIP_FLOOR;
		}
	}
	return (inBsp ? COLLIDE_INBSP : 0) | (inBounds ? COLLIDE_INBOUNDS : 0) | (flags ? COLLIDE_HIT : 0) | ((flags & CLIP_WALL) ? COLLIDE_WALL : 0);
}

float Collide_BspWaterY(vec3_t point)
{
	int area;
	vec3_t top, start, end;

	area = InBSPArea(point);
	if (area == -1)
		return 0;
	VectorCopy(point, top);
	top[1] += 10000.0;
	s_bsp = bspListBSP[area];
	World2BspTrans(s_bsp, point, start);
	World2BspTrans(s_bsp, top, end);
	gbsp_HitType = HITTYPE_AIR;
	ep_Move(s_bsp, start, end, 0);
	Bsp2WorldTrans(s_bsp, end, top);
	gbsp_HitType = HITTYPE_HULL;
	return top[1];
}

int IsLiquid(vec3_t point)
{
	int area, contents;
	float height;

	area = InBSPArea(point);
	if (area == -1)
		area = InBSPBounds(gTerrain, point);
	if (area != -1) {
		contents = bsp_getleafcontents(bspListBSP[area], point);
		if (contents == CONTENTS_WATER || contents == CONTENTS_LAVA)
			return 1;
	} else if (Terrain_IsUnderwater(gTerrain, point, &height)) {
		return 1;
	}
	return 0;
}
