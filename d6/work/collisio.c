#include <math.h>
#include <stdlib.h>
#include "d6glob.h"
#include "terbsp.h"
#include "collisio.h"
#include "frate.h"

#define MAX_COLLIDENODES (256)
#define MAX_COLLISIONS (1024)

typedef struct {
	i16 node;
	u8 front;
} CollideNode;

typedef struct CollisionPoint {
	struct CollisionPoint *prev;
	struct CollisionPoint *next;
	u8 active;
	vec3_t point;
	float distance;
	int plane;
} CollisionPoint;

i16 lastnode;

int g_numCList = 0;
int g_planesused = 0;
u8 prevplaneflag = 0;
int numcliptemp = 0;
vec3_t g_collisionpt;
int g_numCollidenodes;
u8 docollisiontest;
u8 stophulltrav;

CollideNode g_CollideList[MAX_COLLIDENODES];
i16 contents;

static void TraverseHull_r(const BSPFile *bsp, i16 num)
{
	u8 front;
	float d;
	int planenum;

	if (stophulltrav)
		return;

	if (num >= 0) {
		planenum = bsp->dclipnodes[num].planenum;
		d = DotProduct(g_collisionpt, bsp->dplanes[planenum].normal);
		d -= bsp->dplanes[planenum].dist;
		front = d > 0.0f;
		if (docollisiontest && g_numCList < MAX_COLLIDENODES) {
			g_CollideList[g_numCList].node = num;
			g_CollideList[g_numCList++].front = front;
			g_numCollidenodes++;
		}
		if (front)
			TraverseHull_r(bsp, bsp->dclipnodes[num].children[0]);
		else
			TraverseHull_r(bsp, bsp->dclipnodes[num].children[1]);
	} else {
		contents = num;
		stophulltrav = 1;
	}
}

static void TraverseDrawHull_r(const BSPFile *bsp, i16 num)
{
	u8 front;
	float d;
	int planenum;

	if (stophulltrav)
		return;

	if (num >= 0) {
		planenum = bsp->dnodes[num].planenum;
		d = DotProduct(g_collisionpt, bsp->dplanes[planenum].normal);
		d -= bsp->dplanes[planenum].dist;
		front = d > 0.0f;
		if (docollisiontest && g_numCList < MAX_COLLIDENODES && bsp->dnodes[num].numfaces) {
			g_CollideList[g_numCList].node = num;
			g_CollideList[g_numCList++].front = front;
		}
		if (front)
			TraverseDrawHull_r(bsp, bsp->dnodes[num].children[0]);
		else
			TraverseDrawHull_r(bsp, bsp->dnodes[num].children[1]);
	} else
		stophulltrav = 1;
}

u8 IsEmptySpace(const BSPFile *bsp, int model, int hull, u8 collide)
{
	i16 num;

	stophulltrav = 0;
	if (collide) {
		docollisiontest = 1;
		g_numCList = 0;
	} else
		docollisiontest = 0;

	g_numCollidenodes = 1;
	if (hull == 0)
		num = bsp->dmodels[model].headnode[1];
	else
		num = bsp->dmodels[model].headnode[2];
	TraverseHull_r(bsp, num);
	return contents != CONTENTS_EMPTY;
}

void TraverseDrawHull(const BSPFile *bsp, int model)
{
	i16 num;

	stophulltrav = 0;
	docollisiontest = 1;
	g_numCList = 0;
	num = bsp->dmodels[model].headnode[0];
	TraverseDrawHull_r(bsp, num);
}

CollisionPoint listHead;
CollisionPoint cList[MAX_COLLISIONS];
CollisionPoint listTail;
static int usedplanes[MAX_COLLISIONS];
CollisionPoint *newcl;
vec3_t g_startpt;

static void AddToCList(const BSPFile *bsp, const vec3_t start, const vec3_t end, int planenum, u8 front)
{
	CollisionPoint *cl;
	float d1, epsilon, d2, frac;
	vec3_t delta;
	int i;

	if (!front)
		epsilon = -0.01f;
	else
		epsilon = 0.01f;

	newcl->plane = planenum;
	d1 = DotProduct(start, bsp->dplanes[planenum].normal);
	d2 = DotProduct(end, bsp->dplanes[planenum].normal);
	frac = (bsp->dplanes[planenum].dist + epsilon - d1) / (d2 - d1);
	VectorSubtract(end, start, newcl->point);
	VectorScale(newcl->point, frac, newcl->point);
	VectorAdd(newcl->point, start, newcl->point);

	VectorSubtract(newcl->point, start, delta);
	newcl->distance = 0;
	for (i = 0; i < 3; i++)
		newcl->distance += delta[i] * delta[i];
	newcl->distance = sqrt(newcl->distance);

	cl = &listHead;
	while (newcl->distance > cl->distance)
		cl = cl->next;
	newcl->next = cl;
	newcl->prev = cl->prev;
	cl->prev->next = newcl;
	cl->prev = newcl;
	newcl->active = 1;
	if (newcl != &cList[MAX_COLLISIONS - 1])
		newcl++;
}

void BspCollision(const BSPFile *bsp, vec3_t to, const vec3_t from)
{
	CollisionPoint *cl;
	vec3_t end, dir, start;
	float offset, side, dist, length, d;
	vec3_t out, delta, scaled, normal;
	i16 node, crossednodes[MAX_COLLIDENODES];
	u8 front;
	int i, numcrossed, planenum;

	World2BspTrans(bsp, to, end);
	VectorCopy(end, g_collisionpt);
	if (!IsEmptySpace(bsp, 0, 0, 0))
		return;
	World2BspTrans(bsp, from, start);
	VectorCopy(start, g_collisionpt);
	if (IsEmptySpace(bsp, 0, 0, 1))
		return;

	numcrossed = 0;
	newcl = cList;
	listHead.distance = -1;
	listHead.active = 0;
	listHead.next = &listTail;
	listHead.prev = NULL;
	listTail.distance = 100000.0f;
	listTail.active = 0;
	listTail.next = NULL;
	listTail.prev = &listHead;

	for (i = g_numCList - 1; i >= 0; i--) {
		node = g_CollideList[i].node;
		planenum = bsp->dclipnodes[node].planenum;
		dist = bsp->dplanes[planenum].dist;
		d = DotProduct(end, bsp->dplanes[planenum].normal);
		side = d - dist;
		front = side > 0.0f;
		if (front != g_CollideList[i].front) {
			AddToCList(bsp, start, end, planenum, g_CollideList[i].front);
			crossednodes[numcrossed++] = node;
		}
	}

	VectorCopy(end, newcl->point);
	VectorSubtract(end, start, delta);
	newcl->distance = 0;
	for (i = 0; i < 3; i++)
		newcl->distance += delta[i] * delta[i];
	newcl->distance = sqrt(newcl->distance);
	newcl->next = &listTail;
	newcl->prev = newcl->next->prev;
	newcl->prev->next = newcl->next->prev = newcl;

	VectorSubtract(end, start, dir);
	VectorNormalize(dir);

	cl = listHead.next;
	if (cl == &listTail)
		return;
	while (cl->next != &listTail) {
		length = (cl->next->distance - cl->distance) * 0.5f;
		VectorScale(dir, length + cl->distance, g_collisionpt);
		VectorAdd(start, g_collisionpt, g_collisionpt);
		if (IsEmptySpace(bsp, 0, 0, 0)) {
			planenum = cl->plane;
			VectorCopy(cl->point, start);
			break;
		}
		cl = cl->next;
	}

	for (i = 0; i < g_planesused; i++) {
		if (planenum == usedplanes[i]) {
			VectorCopy(from, to);
			return;
		}
	}
	usedplanes[g_planesused++] = planenum;

	dist = bsp->dplanes[planenum].dist;
	d = DotProduct(end, bsp->dplanes[planenum].normal);
	side = d - dist;
	front = side > 0.0f;
	VectorCopy(bsp->dplanes[planenum].normal, normal);
	offset = dist - d;
	if (front)
		offset -= 0.01;
	else
		offset += 0.01;
	VectorScale(normal, offset, scaled);
	VectorAdd(scaled, end, out);
	Bsp2WorldTrans(bsp, out, to);
	Bsp2WorldTrans(bsp, start, start);
	BspCollision(bsp, to, start);
}

static void TravHull_r(const BSPFile *bsp, i16 num, const vec3_t p)
{
	u8 front;
	float d;
	int planenum;
	int *nodes;

	if (stophulltrav)
		return;

	if (num >= 0) {
		planenum = bsp->dclipnodes[num].planenum;
		d = DotProduct(p, bsp->dplanes[planenum].normal);
		d -= bsp->dplanes[planenum].dist;
		front = d > 0.0f;
		if (docollisiontest && g_numCList < MAX_COLLIDENODES) {
			nodes = &g_numCollidenodes;
			g_CollideList[g_numCList].node = num;
			(*nodes)++;
			g_CollideList[g_numCList++].front = front;
		}
		if (front)
			TravHull_r(bsp, bsp->dclipnodes[num].children[0], p);
		else
			TravHull_r(bsp, bsp->dclipnodes[num].children[1], p);
	} else {
		contents = num;
		stophulltrav = 1;
	}
}

u8 ValidBSPPoint(const BSPFile *bsp, const vec3_t p, int model, u8 collide)
{
	i16 num;

	stophulltrav = 0;
	if (collide) {
		docollisiontest = 1;
		g_numCList = 0;
	} else {
		docollisiontest = 0;
	}
	g_numCollidenodes = 1;
	num = bsp->dmodels[model].headnode[1];
	TravHull_r(bsp, num, p);
	if (contents == CONTENTS_EMPTY)
		return 1;
	return 0;
}

static int numprevplanes;
static int prevplane;

void Collision_r(const BSPFile *bsp, vec3_t to, const vec3_t from)
{
	i16 node, crossednodes[MAX_COLLIDENODES];
	vec3_t p, end, scaled;
	float dist, d, length;
	vec3_t start, delta;
	float offset;
	vec3_t out, normal;
	float side;
	vec3_t dir;
	int planenum, i, numcrossed;
	u8 front;
	CollisionPoint *cl;

	World2BspTrans(bsp, to, end);
	if (ValidBSPPoint(bsp, end, 0, 0))
		return;
	World2BspTrans(bsp, from, start);
	if (!ValidBSPPoint(bsp, start, 0, 1))
		return;

	numcrossed = 0;
	newcl = cList;
	listHead.distance = -1;
	listHead.active = 0;
	listHead.next = &listTail;
	listHead.prev = NULL;
	listTail.distance = 100000.0f;
	listTail.active = 0;
	listTail.next = NULL;
	listTail.prev = &listHead;

	for (i = g_numCList - 1; i >= 0; i--) {
		node = g_CollideList[i].node;
		planenum = bsp->dclipnodes[node].planenum;
		dist = bsp->dplanes[planenum].dist;
		d = DotProduct(end, bsp->dplanes[planenum].normal);
		side = d - dist;
		front = side > 0.0f;
		if (front != g_CollideList[i].front) {
			AddToCList(bsp, start, end, planenum, g_CollideList[i].front);
			crossednodes[numcrossed++] = node;
		}
	}

	VectorCopy(end, newcl->point);
	VectorSubtract(end, start, delta);
	newcl->distance = 0;
	for (i = 0; i < 3; i++)
		newcl->distance += delta[i] * delta[i];
	newcl->distance = sqrt(newcl->distance);
	newcl->next = &listTail;
	newcl->prev = newcl->next->prev;
	newcl->prev->next = newcl->next->prev = newcl;

	VectorSubtract(end, start, dir);
	VectorNormalize(dir);

	cl = listHead.next;
	if (cl == &listTail)
		return;
	while (cl->next != &listTail) {
		length = (cl->next->distance - cl->distance) * 0.5f;
		VectorScale(dir, length + cl->distance, p);
		VectorAdd(start, p, p);
		if (!ValidBSPPoint(bsp, p, 0, 0)) {
			planenum = cl->plane;
			VectorCopy(cl->point, start);
			break;
		}
		cl = cl->next;
	}

	if (!prevplaneflag) {
		dist = bsp->dplanes[planenum].dist;
		d = DotProduct(end, bsp->dplanes[planenum].normal);
		side = d - dist;
		front = side > 0.0f;
		VectorCopy(bsp->dplanes[planenum].normal, normal);
		offset = dist - d;
		if (front)
			offset -= 0.01;
		else
			offset += 0.01;
		VectorScale(normal, offset, scaled);
		VectorAdd(scaled, end, out);
		Bsp2WorldTrans(bsp, out, to);
		Bsp2WorldTrans(bsp, start, start);
	} else if (numprevplanes != 1) {
		Bsp2WorldTrans(bsp, start, to);
		return;
	} else {
		CrossProduct(bsp->dplanes[planenum].normal, bsp->dplanes[prevplane].normal, p);
		VectorNormalize(p);
		dist = DotProduct(start, p);
		d = DotProduct(end, p);
		offset = d - dist;
		VectorScale(p, offset, scaled);
		VectorAdd(scaled, start, out);
		Bsp2WorldTrans(bsp, out, to);
		Bsp2WorldTrans(bsp, start, start);
	}

	prevplaneflag = 1;
	prevplane = planenum;
	numprevplanes++;
	Collision_r(bsp, to, start);
}

u8 ClassifyPoint(const vec3_t p, const dplane_t *plane)
{
	float d;

	d = DotProduct(p, plane->normal);
	d -= plane->dist;
	return d > 0.0f;
}

int planetemp[MAX_COLLISIONS][2];
vec3_t cliptemp[MAX_COLLISIONS][2];
int iplane;
i16 cLeaf;
u8 stopipttrav;
u8 wasipt;

void FindInvalidSpace_r(const BSPFile *bsp, i16 num, vec3_t start, vec3_t end,
						int startplane, int endplane)
{
	const dclipnode_t *node;
	int startside, endside;
	float dists[2], frac;
	const dplane_t *plane;
	vec3_t mid;
	int clip[2], counts[3], planenum;

	if (stopipttrav)
		return;

	if (num < 0) {
		if (num != CONTENTS_EMPTY) {
			stopipttrav = 1;
			wasipt = 1;
			iplane = startplane;
		}
		return;
	}

	counts[0] = counts[1] = counts[2] = 0;
	node = &bsp->dclipnodes[num];
	planenum = node->planenum;

	plane = &bsp->dplanes[planenum];
	dists[0] = DotProduct(start, plane->normal) - plane->dist;
	if (dists[0] > EQUAL_EPSILON)
		startside = SIDE_FRONT;
	else if (dists[0] < -EQUAL_EPSILON)
		startside = SIDE_BACK;
	else
		startside = SIDE_ON;
	counts[startside]++;

	plane = &bsp->dplanes[planenum];
	dists[1] = DotProduct(end, plane->normal) - plane->dist;
	if (dists[1] > EQUAL_EPSILON)
		endside = SIDE_FRONT;
	else if (dists[1] < -EQUAL_EPSILON)
		endside = SIDE_BACK;
	else
		endside = SIDE_ON;
	counts[endside]++;

	if (!counts[SIDE_FRONT]) {
		FindInvalidSpace_r(bsp, bsp->dclipnodes[num].children[1], start, end, startplane, endplane);
		return;
	}
	if (!counts[SIDE_BACK]) {
		FindInvalidSpace_r(bsp, bsp->dclipnodes[num].children[0], start, end, startplane, endplane);
		return;
	}

	frac = dists[0] / (dists[0] - dists[1]);
	VectorSubtract(end, start, mid);
	VectorScale(mid, frac, mid);
	VectorAdd(mid, start, mid);

	clip[0] = numcliptemp++;
	clip[1] = numcliptemp++;
	if (startside != SIDE_BACK) {
		VectorCopy(start, cliptemp[clip[0]][0]);
		VectorCopy(mid, cliptemp[clip[0]][1]);
		VectorCopy(mid, cliptemp[clip[1]][0]);
		VectorCopy(end, cliptemp[clip[1]][1]);
		planetemp[clip[0]][0] = startplane;
		planetemp[clip[0]][1] = planenum;
		planetemp[clip[1]][0] = planenum;
		planetemp[clip[1]][1] = endplane;
	} else {
		VectorCopy(mid, cliptemp[clip[0]][0]);
		VectorCopy(end, cliptemp[clip[0]][1]);
		VectorCopy(start, cliptemp[clip[1]][0]);
		VectorCopy(mid, cliptemp[clip[1]][1]);
		planetemp[clip[0]][0] = planenum;
		planetemp[clip[0]][1] = endplane;
		planetemp[clip[1]][0] = startplane;
		planetemp[clip[1]][1] = planenum;
	}

	if (ClassifyPoint(g_startpt, &bsp->dplanes[planenum])) {
		FindInvalidSpace_r(bsp, bsp->dclipnodes[num].children[0],
		                   cliptemp[clip[0]][0], cliptemp[clip[0]][1],
		                   planetemp[clip[0]][0], planetemp[clip[0]][1]);
		FindInvalidSpace_r(bsp, bsp->dclipnodes[num].children[1],
		                   cliptemp[clip[1]][0], cliptemp[clip[1]][1],
		                   planetemp[clip[1]][0], planetemp[clip[1]][1]);
	} else {
		FindInvalidSpace_r(bsp, bsp->dclipnodes[num].children[1],
		                   cliptemp[clip[1]][0], cliptemp[clip[1]][1],
		                   planetemp[clip[1]][0], planetemp[clip[1]][1]);
		FindInvalidSpace_r(bsp, bsp->dclipnodes[num].children[0],
		                   cliptemp[clip[0]][0], cliptemp[clip[0]][1],
		                   planetemp[clip[0]][0], planetemp[clip[0]][1]);
	}
}

void NewCollision(const BSPFile *bsp, vec3_t to, const vec3_t from)
{
	vec3_t start, end, delta;
	i16 num;
	float d2, d1, frac, epsilon;

	World2BspTrans(bsp, to, end);
	World2BspTrans(bsp, from, start);
	VectorCopy(start, g_startpt);
	if (!ValidBSPPoint(bsp, start, 0, 0))
		return;

	num = bsp->dmodels[0].headnode[1];
	wasipt = 0;
	stopipttrav = 0;
	numcliptemp = 0;
	FindInvalidSpace_r(bsp, num, start, end, -1, -1);
	if (!wasipt)
		return;

	World2BspTrans(bsp, to, end);
	World2BspTrans(bsp, from, start);
	d1 = DotProduct(start, bsp->dplanes[iplane].normal);
	epsilon = d1 - bsp->dplanes[iplane].dist <= 0 ? -0.01f : 0.01f;
	d2 = DotProduct(end, bsp->dplanes[iplane].normal);
	frac = (bsp->dplanes[iplane].dist + epsilon - d1) / (d2 - d1);
	VectorSubtract(end, start, delta);
	VectorScale(delta, frac, delta);
	VectorAdd(delta, start, delta);
	Bsp2WorldTrans(bsp, delta, to);
}

void BspCollision2(const BSPFile *bsp, vec3_t to, const vec3_t from)
{
	prevplaneflag = 0;
	numprevplanes = 0;
	Collision_r(bsp, to, from);
}

int InBSPOnly(const vec3_t pos)
{
	int x, i, z;

	x = pos[0] / TILE_SIZE;
	z = pos[2] / TILE_SIZE;
	for (i = gTerrain->nBsps; i < bspListN; i++) {
		if (x >= bspBounds[i][BOUND_X0] && x < bspBounds[i][BOUND_X1] &&
		    z >= bspBounds[i][BOUND_Z0] && z < bspBounds[i][BOUND_Z1])
			return i;
	}
	return -1;
}

int InBSPArea(const vec3_t pos)
{
	int index, x, z, area;
	const TerLeaf *leaf;

	area = InBSPOnly(pos);
	if (area != -1)
		return area;

	x = pos[0] / TILE_SIZE;
	z = pos[2] / TILE_SIZE;
	if (x < 0 || x >= gTerrain->width || z < 0 || z >= gTerrain->height)
		return -1;

	index = TerBSP_CurLeaf(0, x, z);
	leaf = &g_terleafs[index];
	index = leaf->area;
	return index;
}

int InBSPBounds(const Terrain *terrain, const vec3_t pos)
{
	int i;
	BSPFile *bsp;

	if (pos[0] < 0 || pos[0] >= terrain->width * TILE_SIZE ||
	    pos[2] < 0 || pos[2] >= terrain->height * TILE_SIZE)
		return -1;

	for (i = 0; i < terrain->nBsps; i++) {
		bsp = terrain->bsps[i];
		if (pos[0] > bsp->left && pos[0] < bsp->right &&
		    pos[2] > bsp->top && pos[2] < bsp->bottom)
			return i;
	}
	return -1;
}
