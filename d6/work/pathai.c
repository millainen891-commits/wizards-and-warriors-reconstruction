#include <math.h>
#include <string.h>
#include <stdio.h>
#include <io.h>
#include <fcntl.h>
#include "graphobj.h"
#include "model.h"
#include "terrain.h"
#include "spoke.h"
#include "olist.h"
#include "collide.h"
#include "collisio.h"
#include "d6glob.h"
#include "deep6.h"
#include "drawhull.h"
#include "frate.h"
#include "genenc.h"
#include "msgreq.h"
#include "nav_sys.h"
#include "scenload.h"
#include "vector.h"
#include "winmain.h"
#include "pathai.h"

typedef struct {
	u8 unk_0000[8];
	vec3_t position;
} Wall;

GraphObj *PathOHEAD;
NavPoint *navPnt;

#define TWO_PI (6.283185307179586)
#define WALL_RADIUS (TILE_SIZE * 1.707106781)
#define ANGLE_BINS (64)
#define LINK_TERRAIN (16)
#define MAX_BSPLINK (64)
#define WALLBLOCK_ROWS (5)
#define MAX_WALLBLOCKS (WALLBLOCK_ROWS * WALLBLOCK_ROWS)

#define PATH_MARGIN (2.0)
#define PATH_NEXTRANGE (32.0f)
#define PATH_TNAVRANGE (1536.0f)
#define PATH_FAR (1000000.0f)
#define PATH_OBSTACLERANGE (4096.0f)
#define PATH_DIRECTRANGE (12288.0)
#define PATH_WAITTIME (5000)

#define NAV_RADIUS (512.0f)
#define NAV_MINRADIUS (384.0f)
#define NAV_MINHEIGHT (1024)
#define NAV_HEIGHT (1024.0)
#define NAV_HEIGHTRANGE (768.0)
#define NAV_FAUNARANGE (768.0f)
#define NAV_RNDDISTANCE (18432.0f)

int g_numwallblocks = 0;
int navPntCnt;
int gPathExclBits = 0;

extern int InBSPArea(const vec3_t);
extern int PathAIt2t(GraphObj *, PathRequest *);

extern int Random(int);

typedef struct {
	i16 nav[2];
	i16 bsp[2];
} BspNavLink;

typedef struct {
	i16 nav;
	i16 tnav;
	i16 bsp;
} TerrainNavLink;

typedef struct {
	int nav;
	int nextNav;
	int nextBsp;
} PathLink;

int gBTNavLinkN = 0, gBBNavLinkN = 0;
TerrainNavLink gBTNavLink[MAX_BSPLINK];
BspNavLink gBBNavLink[MAX_BSPLINK];

#define NO_BSP_ROUTES {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}

i8 BspLinkList[16][17][17] = {
	{
		{0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, 5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, 8, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, 9, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 10, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 11, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 12, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 13, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 14, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 15, -1},
		{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		{0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, 5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, 8, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, 9, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 10, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 11, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 12, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 13, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 14, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 15, -1},
		{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1},
	},
	{
		{-1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, 3, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{2, 2, 2, 3, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{2, 2, 2, 2, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 1, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 2, 3, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 3, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 2, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 2, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{
		{0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, 3, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, 4, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, 5, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, 6, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, 7, -1, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, 8, -1, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, 9, -1, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 10, -1, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 11, -1, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 12, -1, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 13, -1, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 14, -1, -1},
		{-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 15, -1},
		{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1},
	},
	{
		NO_BSP_ROUTES,
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		{1, 1, 2, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 1},
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		NO_BSP_ROUTES,
		{1, 1, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
	},
	{{0}},
	{{0}},
	{{0}},
};

#undef NO_BSP_ROUTES

u8 cbm[ANGLE_BINS];
float cdm[ANGLE_BINS];
Wall g_wallblocks[MAX_WALLBLOCKS];
int g_wallblocker;

void OVec(GraphObj *from, GraphObj *to, vec4_t delta)
{
	DeltaVec(delta, from->collBase, to->collBase);
}

void wallOVec(GraphObj *from, Wall *to, vec4_t delta)
{
	DeltaVec(delta, from->collBase, to->position);
}

float PathNormalizeCopy(const vec3_t src, vec3_t dst)
{
	float length = sqrt(Vec3_DotProduct(src, src));
	float scale = 1.0f / length;

	dst[0] = src[0] * scale;
	dst[1] = src[1] * scale;
	dst[2] = src[2] * scale;
	return length;
}

void CreatePathWallList(GraphObj *object, const vec3_t target)
{
	int centerX, centerZ, x, z, row, column;
	Tile *center, *tile;

	g_numwallblocks = 0;
	if (gSpokeNumber != SPOKE_OUTDOOR0 && gSpokeNumber != SPOKE_OUTDOOR1 && gSpokeNumber != SPOKE_OUTDOOR2)
		return;
	centerX = object->collBase[0] / TILE_SIZE;
	centerZ = object->collBase[2] / TILE_SIZE;
	center = Terrain_XYToTile(gTerrain, centerX, centerZ);
	centerX -= WALLBLOCK_ROWS / 2;
	centerZ -= WALLBLOCK_ROWS / 2;
	for (row = 0; row < WALLBLOCK_ROWS; row++) {
		for (column = 0; column < WALLBLOCK_ROWS; column++) {
			x = centerX + column;
			z = centerZ + row;
			tile = Terrain_XYToTile(gTerrain, x, z);
			if (tile != center && tile->flags) {
				g_wallblocks[g_numwallblocks].position[0] = x * TILE_SIZE + TILE_SIZE / 2;
				g_wallblocks[g_numwallblocks].position[2] = z * TILE_SIZE + TILE_SIZE / 2;
				g_wallblocks[g_numwallblocks].position[1] = object->collBase[1];
				g_numwallblocks++;
			}
		}
	}
}

void CreatePathOList(GraphObj *self, const vec3_t target)
{
	u32 tag;
	vec4_t delta;
	int rejected, cx, fauna, x;
	vec3_t goal;
	u32 actor;
	GraphObj *other;
	int cz, z, low, high;

	fauna = (gMonster[self->objID & OBJID_INDEX].flags & MONF_FAUNA) != 0;
	PathOHEAD = 0;
	low = self->collBase[1] - self->model->height - PATH_MARGIN;
	high = self->collBase[1] + self->model->height + PATH_MARGIN;
	if (target[1] - PATH_MARGIN < low)
		low = target[1] - PATH_MARGIN;
	if (target[1] + PATH_MARGIN > high)
		high = target[1] + PATH_MARGIN;
	VectorCopy(target, goal);
	OListXZ(self->collBase, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (other = OListHeadXZ(x, z); other; other = FindOListNext(other)) {
				if (other == self || other->objID & OBJID_ITEM)
					continue;
				rejected = 0;
				if (other->model->radius < 1.0f)
					rejected = 1;
				else if (other->objID & OBJID_MONSTER) {
					tag = other->objID;
					actor = tag & OBJID_INDEX;
					if (!gMonster[actor].active || gMonster[actor].status >= STATUS_DEAD ||
					    (!fauna && (gMonster[actor].flags & MONF_FAUNA)) ||
					    gMonster[actor].flags & MONF_FOLLOWER || gMonster[actor].mount != -1)
						rejected = 1;
				}
				if (!rejected) {
					OVec(self, other, delta);
					delta[3] -= other->model->radius;
					if (delta[3] >= PATH_OBSTACLERANGE)
						rejected = 1;
					if (delta[3] < 0.0f)
						rejected = 1;
				}
				if (!rejected) {
					if (high < other->collBase[1] - other->model->height - PATH_MARGIN ||
					    low > other->collBase[1] + other->model->height + PATH_MARGIN)
						rejected = 1;
				}
				if (!rejected) {
					goal[1] = other->collBase[1];
					DeltaVec(delta, other->collBase, goal);
					if (delta[3] <= other->model->radius)
						rejected = 1;
				}
				if (!rejected) {
					other->link = PathOHEAD;
					PathOHEAD = other;
				}
			}
		}
	}
}

void ResetGroups(void)
{
	GraphObj *p;

	for (p = PathOHEAD; p; p = p->link) {
		p->pushNext = p;
		p->parent = p;
	}
}

void MergeGroups(GraphObj *actor)
{
	GraphObj *first, *second, *p;
	vec4_t separation;

	for (first = PathOHEAD; first; first = first->link) {
		for (second = first->link; second; second = second->link) {
			if (second->parent == first->parent)
				continue;
			OVec(first, second, separation);
			if (separation[3] - (first->model->radius + PATH_MARGIN) -
			    (second->model->radius + PATH_MARGIN) < (actor->model->radius + PATH_MARGIN) * 2.0) {
				p = second->pushNext;
				second->pushNext = first->pushNext;
				first->pushNext = p;
				for (; p != first; p = p->pushNext)
					p->parent = first->parent;
			}
		}
	}
}

void LinkParents(GraphObj *root)
{
	GraphObj *p;

	root->parent = 0;
	for (p = PathOHEAD; p; p = p->link) {
		if (p->parent == p) {
			p->parent = root->parent;
			root->parent = p;
		}
	}
}

void CreateGroups(GraphObj *root)
{
	root->pushNext = root;
	root->parent = root;
	ResetGroups();
	MergeGroups(root);
	LinkParents(root);
}

void LinkNavPoints(const char *name)
{
	BspNavLink link;
	int count, i, file, nav;

	gBTNavLinkN = 0;
	gBBNavLinkN = 0;
	file = open(name, O_RDONLY | O_BINARY);
	if (file == -1)
		return;
	lseek(file, 0, SEEK_SET);
	read(file, &count, sizeof(count));
	for (i = 1; i <= count; i++) {
		lseek(file, i * sizeof(link), SEEK_SET);
		read(file, &link, sizeof(link));
		if (link.bsp[0] == -1 && link.bsp[1] == -1)
			continue;
		if (link.bsp[0] == -1) {
			nav = terrnavid2idx[link.nav[0]];
			if (!nav)
				D6Err("DEEP6: BAD NAV INDEX");
			gBTNavLink[gBTNavLinkN].tnav = nav;
			if (link.bsp[1] >= bspListN) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d NOT LOADED", link.bsp[1]);
				D6Err(zStr);
			}
			if (!bspListBSP[link.bsp[1]]) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d IS NULL", link.bsp[1]);
				D6Err(zStr);
			}
			gBTNavLink[gBTNavLinkN].bsp = link.bsp[1];
			nav = GetNavPntIdx(bspListBSP[link.bsp[1]], link.nav[1]);
			if (!nav)
				D6Err("DEEP6: BAD NAV INDEX");
			gBTNavLink[gBTNavLinkN].nav = nav;
			gBTNavLinkN++;
		} else if (link.bsp[1] == -1) {
			nav = terrnavid2idx[link.nav[1]];
			if (!nav)
				D6Err("DEEP6: BAD NAV INDEX");
			gBTNavLink[gBTNavLinkN].tnav = nav;
			if (link.bsp[0] >= bspListN) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d NOT LOADED", link.bsp[0]);
				D6Err(zStr);
			}
			if (!bspListBSP[link.bsp[0]]) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d IS NULL", link.bsp[0]);
				D6Err(zStr);
			}
			gBTNavLink[gBTNavLinkN].bsp = link.bsp[0];
			nav = GetNavPntIdx(bspListBSP[link.bsp[0]], link.nav[0]);
			if (!nav)
				D6Err("DEEP6: BAD NAV INDEX");
			gBTNavLink[gBTNavLinkN].nav = nav;
			gBTNavLinkN++;
		} else {
			if (link.bsp[0] >= bspListN) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d NOT LOADED", link.bsp[0]);
				D6Err(zStr);
			}
			if (!bspListBSP[link.bsp[0]]) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d IS NULL", link.bsp[0]);
				D6Err(zStr);
			}
			gBBNavLink[gBBNavLinkN].bsp[0] = link.bsp[0];
			nav = GetNavPntIdx(bspListBSP[link.bsp[0]], link.nav[0]);
			if (!nav) {
				sprintf(zStr, "BAD NAV-0 Bsp:%d Nav:%d to Bsp:%d Nav:%d",
				    link.bsp[0], link.nav[0], link.bsp[1], link.nav[1]);
				D6Debug(zStr, 1);
			}
			gBBNavLink[gBBNavLinkN].nav[0] = nav;
			if (link.bsp[1] >= bspListN) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d NOT LOADED", link.bsp[1]);
				D6Err(zStr);
			}
			if (!bspListBSP[link.bsp[1]]) {
				sprintf(zStr, "DEEP6: LINKNAV BSP# %d IS NULL", link.bsp[1]);
				D6Err(zStr);
			}
			gBBNavLink[gBBNavLinkN].bsp[1] = link.bsp[1];
			nav = GetNavPntIdx(bspListBSP[link.bsp[1]], link.nav[1]);
			if (!nav) {
				sprintf(zStr, "BAD NAV-1 Bsp:%d Nav:%d to Bsp:%d Nav:%d",
				    link.bsp[0], link.nav[0], link.bsp[1], link.nav[1]);
				D6Debug(zStr, 1);
			}
			gBBNavLink[gBBNavLinkN].nav[1] = nav;
			gBBNavLinkN++;
		}
	}
	close(file);
}

int RayPathObs(const vec3_t from, float radius, const vec3_t to, const vec3_t obstacle,
	float otherRadius, float *distance)
{
	vec3_t direction, cross;
	vec4_t path, beyond, offset;
	double separation;

	*distance = 0;
	DeltaVec(path, from, to);
	if (path[3] == 0)
		return 0;
	DeltaVec(offset, from, obstacle);
	*distance = offset[3];
	if (offset[3] == 0)
		return 0;
	if (Vec3_DotProduct(path, offset) <= 0)
		return 0;
	DeltaVec(beyond, to, obstacle);
	if (beyond[3] == 0)
		return 0;
	if (Vec3_DotProduct(path, beyond) >= 0 && radius + otherRadius <= beyond[3])
		return 0;
	PathNormalizeCopy(path, direction);
	Vec3_CrossProduct(direction, offset, cross);
	separation = sqrt(Vec3_DotProduct(cross, cross));
	if (radius + otherRadius <= separation)
		return 0;
	return 1;
}

int FindNearestObstruction(GraphObj *object, const vec3_t dest, GraphObj **closest)
{
	GraphObj *other;
	float best, distance;
	int wall, i;

	best = 1.0e10f;
	*closest = 0;
	for (other = PathOHEAD; other; other = other->link) {
		if (RayPathObs(object->collBase, object->model->radius + PATH_MARGIN, dest,
		    other->collBase, other->model->radius + PATH_MARGIN, &distance)) {
			distance = distance - (object->model->radius + PATH_MARGIN) - (other->model->radius + PATH_MARGIN);
			if (distance < best) {
				*closest = other;
				best = distance;
			}
		}
	}
	wall = -1;
	for (i = 0; i < g_numwallblocks; i++) {
		if (RayPathObs(object->collBase, object->model->radius + PATH_MARGIN, dest,
		    g_wallblocks[i].position, WALL_RADIUS + PATH_MARGIN, &distance)) {
			distance = distance - (object->model->radius + PATH_MARGIN) - (WALL_RADIUS + PATH_MARGIN);
			if (distance < best) {
				wall = i;
				best = distance;
			}
		}
	}
	return wall;
}

void CalculatePassingTangents(GraphObj *object, GraphObj *other, float *lower,
	float *upper, float *distance)
{
	vec4_t delta;
	float angle, ratio, spread;

	OVec(object, other, delta);
	angle = atan2(delta[2], delta[0]);
	while (angle < 0)
		angle += TWO_PI;
	ratio = (object->model->radius + PATH_MARGIN + other->model->radius + PATH_MARGIN) / delta[3];
	if (ratio >= 1.0f)
		ratio = 1.0f;
	spread = asin(ratio);
	*lower = angle - spread;
	*upper = angle + spread;
	while (*lower > *upper)
		*upper += TWO_PI;
	while (*lower < 0 || *upper < 0) {
		*lower += TWO_PI;
		*upper += TWO_PI;
	}
	*distance = delta[3];
}

void CalculateWallPassingTangents(GraphObj *object, Wall *other, float *lower,
	float *upper, float *distance)
{
	vec4_t delta;
	float angle, ratio, spread;

	wallOVec(object, other, delta);
	angle = atan2(delta[2], delta[0]);
	while (angle < 0)
		angle += TWO_PI;
	ratio = (object->model->radius + PATH_MARGIN + WALL_RADIUS + PATH_MARGIN) / delta[3];
	if (ratio >= 1.0f)
		ratio = 1.0f;
	spread = asin(ratio);
	*lower = angle - spread;
	*upper = angle + spread;
	while (*lower > *upper)
		*upper += TWO_PI;
	while (*lower < 0 || *upper < 0) {
		*lower += TWO_PI;
		*upper += TWO_PI;
	}
	*distance = delta[3];
}

#define ANGLE_BIN(angle) ((unsigned)((angle) * ANGLE_BINS / TWO_PI) & (ANGLE_BINS - 1))

void cbmCreate(GraphObj *self, GraphObj *head)
{
	GraphObj *p;
	float lo, hi, distance;
	int i;
	int bin, end;

	memset(cbm, 0, sizeof(cbm));
	memset(cdm, 0, sizeof(cdm));
	if (head) {
		p = head;
		do {
			CalculatePassingTangents(self, p, &lo, &hi, &distance);
			bin = ANGLE_BIN(lo);
			end = ANGLE_BIN(hi);
			cbm[bin] = 1;
			cdm[bin] = distance;
			while (bin != end) {
				bin++;
				bin &= ANGLE_BINS - 1;
				cbm[bin] = 1;
				cdm[bin] = distance;
			}
			p = p->pushNext;
		} while (p != head);
	}
	for (i = 0; i < g_numwallblocks; i++) {
		CalculateWallPassingTangents(self, &g_wallblocks[i], &lo, &hi, &distance);
		bin = ANGLE_BIN(lo);
		end = ANGLE_BIN(hi);
		cbm[bin] = 1;
		cdm[bin] = distance;
		while (bin != end) {
			bin++;
			bin &= ANGLE_BINS - 1;
			cbm[bin] = 1;
			cdm[bin] = distance;
		}
	}
}

int cbmEscapeAngle(float angle, float *primary, float *primaryDistance, float *alternate,
	float *alternateDistance)
{
	unsigned i, up, down, upSteps, first, n;
	float upDistance, downDistance, upScore, downScore;

	down = ANGLE_BIN(angle);
	up = down;
	for (i = 0; i < ANGLE_BINS; i++) {
		if (!cbm[up])
			break;
		up = (up + 1) & (ANGLE_BINS - 1);
	}
	if (i == ANGLE_BINS)
		n = 0;
	else {
		upSteps = i;
		for (i = 0; i < ANGLE_BINS; i++) {
			if (!cbm[down])
				break;
			down = (down - 1) & (ANGLE_BINS - 1);
		}
		downDistance = cdm[(down + 1) & (ANGLE_BINS - 1)];
		upDistance = cdm[(up - 1) & (ANGLE_BINS - 1)];
		downScore = downDistance * i * i;
		upScore = upDistance * upSteps * upSteps;
		if (downScore < upScore) {
			first = down;
			*primaryDistance = downDistance;
			n = up;
			*alternateDistance = upDistance;
		} else if (downScore > upScore) {
			first = up;
			*primaryDistance = upDistance;
			n = down;
			*alternateDistance = downDistance;
		} else {
			first = up;
			*primaryDistance = upDistance;
			n = down;
			*alternateDistance = downDistance;
		}
		*primary = first * TWO_PI / ANGLE_BINS;
		*alternate = n * TWO_PI / ANGLE_BINS;
		n = 1;
	}
	return n;
}

int FindPathCBM(GraphObj *actor, PathRequest *path, GraphObj *head, BSPFile *bsp)
{
	vec4_t delta;
	float angle, goalRange, first, second, firstRange, secondRange;
	vec3_t clipped;
	int status;

	cbmCreate(actor, head);
	DeltaVec(delta, actor->collBase, path->dest);
	goalRange = delta[3];
	angle = atan2(delta[2], delta[0]);
	first = angle;
	status = cbmEscapeAngle(angle, &first, &firstRange, &second, &secondRange);
	if (!status) {
		path->next[0] = path->dest[0];
		path->next[2] = path->dest[2];
		path->next[1] = path->dest[1];
		path->range = goalRange;
		return 0;
	}
	path->next[0] = actor->collBase[0] + cos(first) * firstRange;
	path->next[2] = actor->collBase[2] + sin(first) * firstRange;
	path->next[1] = path->dest[1];
	path->range = firstRange;
	if (!bsp)
		return status;
	VectorCopy(path->next, clipped);
	ClipBSPBound(bsp, actor->collBase, clipped);
	if (bsp_cansee(bsp, actor->collBase, clipped))
		return status;
	if (head && (head->objID & OBJID_MONSTER) && gMonster[head->objID & OBJID_INDEX].mode == MODE_MOVE) {
		path->next[0] = actor->collBase[0] + cos(first) * (firstRange * 0.5);
		path->next[2] = actor->collBase[2] + sin(first) * (firstRange * 0.5);
		path->next[1] = path->dest[1];
		path->range = firstRange * 0.5;
		VectorCopy(path->next, clipped);
		ClipBSPBound(bsp, actor->collBase, clipped);
		if (bsp_cansee(bsp, actor->collBase, clipped))
			return status;
		path->next[0] = path->dest[0];
		path->next[2] = path->dest[2];
		path->next[1] = path->dest[1];
		path->range = goalRange;
		return status;
	}
	path->next[0] = actor->collBase[0] + cos(second) * secondRange;
	path->next[2] = actor->collBase[2] + sin(second) * secondRange;
	path->next[1] = path->dest[1];
	path->range = secondRange;
	VectorCopy(path->next, clipped);
	ClipBSPBound(bsp, actor->collBase, clipped);
	if (bsp_cansee(bsp, actor->collBase, clipped))
		return status;
	path->next[0] = actor->collBase[0] + cos(first) * (firstRange * 0.5);
	path->next[2] = actor->collBase[2] + sin(first) * (firstRange * 0.5);
	path->next[1] = path->dest[1];
	path->range = firstRange * 0.5;
	VectorCopy(path->next, clipped);
	ClipBSPBound(bsp, actor->collBase, clipped);
	if (bsp_cansee(bsp, actor->collBase, clipped))
		return status;
	path->next[0] = actor->collBase[0] + cos(second) * (secondRange * 0.5);
	path->next[2] = actor->collBase[2] + sin(second) * (secondRange * 0.5);
	path->next[1] = path->dest[1];
	path->range = secondRange * 0.5;
	VectorCopy(path->next, clipped);
	ClipBSPBound(bsp, actor->collBase, clipped);
	if (bsp_cansee(bsp, actor->collBase, clipped))
		return status;
	path->next[0] = path->dest[0];
	path->next[2] = path->dest[2];
	path->next[1] = path->dest[1];
	path->range = goalRange;
	return status;
}

int PathAICalculate(GraphObj *actor, PathRequest *path, GraphObj *blocked, BSPFile *bsp)
{
	int status;

	if (blocked || g_wallblocker != -1) {
		CreateGroups(actor);
		status = FindPathCBM(actor, path, blocked, bsp);
		if (status)
			return 1;
	} else
		status = 1;
	VectorCopy(path->dest, path->next);
	return status;
}

int PathAIo2o(GraphObj *actor, PathRequest *path, BSPFile *bsp)
{
	vec4_t delta;
	vec3_t test;
	GraphObj *obstacle = 0, *previousObstacle = 0;
	int changed = 0;
	int wall;

	DeltaVec(delta, path->lastDest, path->dest);
	if (delta[3] != 0 || path->destRadius != path->lastDestRadius) {
		VectorCopy(path->dest, path->lastDest);
		path->lastDestRadius = path->destRadius;
		changed = 1;
	}
	CreatePathOList(actor, path->dest);
	CreatePathWallList(actor, path->dest);
	obstacle = 0;
	g_wallblocker = FindNearestObstruction(actor, path->dest, &obstacle);
	if (!obstacle && g_wallblocker == -1) {
		VectorCopy(path->dest, path->next);
		if (bsp) {
			VectorCopy(path->dest, test);
			ClipBSPBound(bsp, actor->collBase, test);
			if (dh_cansee(bsp, actor->collBase, test))
				return 1;
		} else
			return 1;
	}
	if (!changed) {
		VectorCopy(path->next, test);
		test[1] = actor->collBase[1];
		DeltaVec(delta, actor->collBase, test);
		if (delta[3] >= PATH_NEXTRANGE) {
			previousObstacle = 0;
			wall = FindNearestObstruction(actor, path->next, &previousObstacle);
			if (!previousObstacle && wall == -1) {
				if (bsp) {
					VectorCopy(path->next, test);
					ClipBSPBound(bsp, actor->collBase, test);
					if (dh_cansee(bsp, actor->collBase, test))
						return 1;
				} else
					return 1;
			}
		}
	}
	return PathAICalculate(actor, path, obstacle, bsp);
}

void AStarInsQ(int index)
{
	int prev, next;

	for (prev = 0; (next = navPnt[prev].next) != 0; prev = next) {
		if (navPnt[next].score >= navPnt[index].score)
			break;
	}
	navPnt[index].next = next;
	navPnt[prev].next = index;
	navPnt[index].flags |= NAV_QUEUED;
}

int AStarRemQ(void)
{
	int head = navPnt[0].next;

	navPnt[0].next = navPnt[head].next;
	navPnt[head].flags &= ~NAV_QUEUED;
	return head;
}

float AStarDist(int first, int second)
{
	vec4_t delta;

	VectorSubtract(navPnt[first].xyz, navPnt[second].xyz, delta);
	return sqrt(Vec3_DotProduct(delta, delta));
}

int AStar(int start, int dest, float radius)
{
	int current, next, i, allow;
	float distance;

	for (i = 1; i < navPntCnt; i++)
		navPnt[i].flags &= ~(NAV_QUEUED | NAV_VISITED);
	allow = (navPnt[start].flags & NAV_LAVA) != 0;
	navPnt[start].distance = 0;
	navPnt[start].score = AStarDist(start, dest);
	navPnt[start].parent = 0;
	navPnt[0].next = 0;
	AStarInsQ(start);
	while (current = AStarRemQ()) {
		if (current == dest)
			return 1;
		for (i = 0; i < MAX_NAVLINKS; i++) {
			next = navPnt[current].neighbours[i];
			if (!next)
				break;
			if (navPnt[next].flags & NAV_WATER) {
				if (gPathExclBits & PATHEXCL_WATER)
					continue;
			} else if (gPathExclBits & PATHEXCL_LAND)
				continue;
			if ((navPnt[next].flags & NAV_LAVA) && !allow)
				continue;
			if (navPnt[next].clearance && navPnt[next].clearance < radius)
				continue;
			distance = navPnt[current].distance + AStarDist(current, next);
			if ((navPnt[next].flags & (NAV_QUEUED | NAV_VISITED)) && navPnt[next].distance <= distance)
				continue;
			navPnt[next].parent = current;
			navPnt[next].distance = distance;
			navPnt[next].score = distance + AStarDist(next, dest);
			navPnt[next].flags &= ~NAV_VISITED;
			if (!(navPnt[next].flags & NAV_QUEUED))
				AStarInsQ(next);
		}
		navPnt[current].flags |= NAV_VISITED;
	}
	return 0;
}

int TraceNavOOSight(BSPFile *bsp, int start, float radius)
{
	int i, next, current;
	float distance;

	for (i = 1; i < navPntCnt; i++)
		navPnt[i].flags &= ~(NAV_QUEUED | NAV_VISITED);
	navPnt[start].distance = 0;
	navPnt[start].score = 0;
	navPnt[start].parent = 0;
	navPnt[0].next = 0;
	AStarInsQ(start);
	while (current = AStarRemQ()) {
		if (BaseOOSight(bsp, navPnt[current].xyz)) {
			for (i = 0; i < MAX_NAVLINKS; i++) {
				next = navPnt[current].neighbours[i];
				if (!next)
					break;
				if (navPnt[next].flags & NAV_BLOCKED)
					continue;
				if (navPnt[next].flags & NAV_NOSTOP)
					continue;
				if (navPnt[next].flags & NAV_PASSAGE)
					continue;
				if (navPnt[next].flags & NAV_LAVA)
					continue;
				if (navPnt[next].clearance && navPnt[next].clearance < radius)
					continue;
				if (BaseOOSight(bsp, navPnt[next].xyz))
					return next;
			}
		}
		for (i = 0; i < MAX_NAVLINKS; i++) {
			next = navPnt[current].neighbours[i];
			if (!next)
				break;
			if (navPnt[next].flags & NAV_BLOCKED)
				continue;
			if (navPnt[next].flags & NAV_NOSTOP)
				continue;
			if (navPnt[next].flags & NAV_PASSAGE)
				continue;
			if (navPnt[next].flags & NAV_LAVA)
				continue;
			if (navPnt[next].clearance && navPnt[next].clearance < radius)
				continue;
			distance = navPnt[current].distance + AStarDist(current, next);
			if ((navPnt[next].flags & (NAV_QUEUED | NAV_VISITED)) && navPnt[next].distance <= distance)
				continue;
			navPnt[next].parent = current;
			navPnt[next].distance = distance;
			navPnt[next].score = distance;
			navPnt[next].flags &= ~NAV_VISITED;
			if (!(navPnt[next].flags & NAV_QUEUED))
				AStarInsQ(next);
		}
		navPnt[current].flags |= NAV_VISITED;
	}
	return 0;
}

int FindNavOOSight(const vec3_t position, vec3_t out, BSPFile *bsp)
{
	NavPoint *point;
	int index;

	if (!bsp)
		return 0;
	gPathExclBits = 0;
	navPnt = bsp->navpnts;
	if (!navPnt)
		return 0;
	navPntCnt = bsp->numnavpnts;
	point = FindCurrentNavPt(bsp, position);
	if (!point)
		return 0;
	index = TraceNavOOSight(bsp, point - navPnt, NAV_RADIUS);
	if (index) {
		VectorCopy(navPnt[index].xyz, out);
		return 1;
	}
	return 0;
}

int TraceRNDNavDest(int start, float radius)
{
	int choices[MAX_NAVLINKS], current, count, allow, i, last, next;
	float distance;

	for (i = 1; i < navPntCnt; i++)
		navPnt[i].flags &= ~(NAV_QUEUED | NAV_VISITED);
	allow = (navPnt[start].flags & NAV_LAVA) != 0;
	current = start;
	if (navPnt[current].flags & NAV_BLOCKED)
		return 0;
	navPnt[current].flags |= NAV_VISITED;
	distance = 0;
	do {
		last = current;
		count = 0;
		for (i = 0; i < MAX_NAVLINKS; i++) {
			next = navPnt[current].neighbours[i];
			if (!next)
				break;
			if (navPnt[next].flags & NAV_BLOCKED)
				continue;
			if (navPnt[next].flags & NAV_NOSTOP)
				continue;
			if (navPnt[next].flags & NAV_PASSAGE)
				continue;
			if (navPnt[next].flags & NAV_WATER) {
				if (gPathExclBits & PATHEXCL_WATER)
					continue;
			} else if (gPathExclBits & PATHEXCL_LAND)
				continue;
			if ((navPnt[next].flags & NAV_LAVA) && !allow)
				continue;
			if (navPnt[next].clearance && navPnt[next].clearance < radius)
				continue;
			if (!(navPnt[next].flags & NAV_VISITED)) {
				navPnt[next].flags |= NAV_VISITED;
				choices[count++] = next;
			}
		}
		if (count > 0) {
			current = choices[Random(count)];
			distance += AStarDist(last, current);
			if (distance > NAV_RNDDISTANCE)
				return current;
		}
	} while (count > 0);
	return current;
}

int FindRNDNavDest(const vec3_t position, vec3_t out, BSPFile *bsp, int exclude)
{
	NavPoint *point;
	int index;

	if (!bsp)
		return 0;
	navPnt = bsp->navpnts;
	if (!navPnt)
		return 0;
	gPathExclBits = exclude;
	navPntCnt = bsp->numnavpnts;
	point = FindCurrentNavPt(bsp, position);
	if (!point)
		return 0;
	index = TraceRNDNavDest(point - navPnt, NAV_RADIUS);
	if (index) {
		VectorCopy(navPnt[index].xyz, out);
		return 1;
	}
	return 0;
}

int FindRNDTerrNavDest(const vec3_t position, vec3_t out, int exclude)
{
	int index;

	navPnt = TnavPnt;
	if (!navPnt) {
		D6Debug("DEEP6: PATHAI-FindRNDTerrNavDest TERRNAVPNTS==NULL", 1);
		return 0;
	}
	gPathExclBits = exclude;
	navPntCnt = gTerrNavN;
	index = FindClosestTNavPt(position);
	if (!index)
		return 0;
	index = TraceRNDNavDest(index, NAV_RADIUS);
	if (index) {
		VectorCopy(navPnt[index].xyz, out);
		return 1;
	}
	return 0;
}

int FindTerrLinkNav(int from, int to, GraphObj *object, PathLink *link)
{
	int tnav = 0, nav = 0, next, i;
	vec4_t delta;
	float best;

	if (from == -1)
		from = LINK_TERRAIN;
	else
		D6Err("DEEP6: FindTerrLinkNav NOT IN TERRAIN!");
	best = PATH_FAR;
	next = BspLinkList[gSpokeNumber][from][to];
	for (i = 0; i < gBTNavLinkN; i++) {
		if (gBTNavLink[i].bsp != next)
			continue;
		DeltaVec(delta, TnavPnt[gBTNavLink[i].tnav].xyz, object->collBase);
		if (delta[3] < best) {
			best = delta[3];
			tnav = gBTNavLink[i].tnav;
			nav = gBTNavLink[i].nav;
		}
	}
	link->nav = tnav;
	link->nextBsp = next;
	link->nextNav = nav;
	return tnav;
}

int FindBspLinkNav(int from, int to, GraphObj *object, PathRequest *path, PathLink *link)
{
	int next;
	int nav = 0;
	int nextNav = 0;
	int i;
	float best;
	vec4_t delta;
	NavPoint *points;

	if (to == -1)
		to = LINK_TERRAIN;
	next = BspLinkList[gSpokeNumber][from][to];
	if (next == -1) {
		best = PATH_FAR;
		for (i = 0; i < gBTNavLinkN; i++) {
			if (gBTNavLink[i].bsp != from)
				continue;
			DeltaVec(delta, TnavPnt[gBTNavLink[i].tnav].xyz, path->dest);
			if (delta[3] < best) {
				best = delta[3];
				nextNav = gBTNavLink[i].tnav;
				nav = gBTNavLink[i].nav;
			}
		}
		link->nav = nav;
		link->nextBsp = next;
		link->nextNav = nextNav;
		return nav;
	}
	if (!bspListBSP[from]) {
		D6Debug("FINDBSPLINKNAV: BSP IS NULL!", 1);
	} else {
		points = bspListBSP[from]->navpnts;
		best = PATH_FAR;
		for (i = 0; i < gBBNavLinkN; i++) {
			if (gBBNavLink[i].bsp[0] != from || gBBNavLink[i].bsp[1] != next)
				continue;
			DeltaVec(delta, points[gBBNavLink[i].nav[0]].xyz, object->collBase);
			if (delta[3] < best) {
				best = delta[3];
				nextNav = gBBNavLink[i].nav[1];
				nav = gBBNavLink[i].nav[0];
			}
		}
	}
	link->nav = nav;
	link->nextBsp = next;
	link->nextNav = nextNav;
	return nav;
}

int FindClosestTNavPt(const vec3_t position)
{
	vec4_t delta;
	float nearest = 131072.0f;
	int i, result = 0;

	for (i = 1; i < gTerrNavN; i++) {
		if (TnavPnt[i].flags & NAV_WATER) {
			if (gPathExclBits & PATHEXCL_WATER)
				continue;
		} else if (gPathExclBits & PATHEXCL_LAND)
			continue;
		DeltaVec(delta, position, TnavPnt[i].xyz);
		if (delta[3] < nearest) {
			nearest = delta[3];
			result = i;
		}
	}
	return result;
}

int PathAIi2x(GraphObj* actor, PathRequest* path, int from, int to)
{
	vec3_t point;
	int status;
	PathLink link;
	vec4_t delta;
	BSPFile * bsp;
	int blocked, node;
	NavPoint *local, *other;
	vec3_t saved;

	VectorCopy(path->dest, point);
	point[1] = actor->collBase[1];
	DeltaVec(delta, actor->collBase, point);
	if (delta[3] < PATH_DIRECTRANGE) {
		VectorCopy(path->dest, point);
		blocked = 0;
		if (CameraHit(gTerrain, actor->collBase, point, 0, 0, 1) & (COLLIDE_HIT | COLLIDE_WALL))
			blocked = 1;
		if (!blocked)
			return PathAIo2o(actor, path, 0);
	}
	node = FindBspLinkNav(from, to, actor, path, &link);
	if (!node)
		return 0;
	bsp = bspListBSP[from];
	local = bsp->navpnts;
	if (link.nextBsp == -1)
		other = TnavPnt;
	else
		other = bspListBSP[link.nextBsp]->navpnts;
	path->linkNav = link.nextNav;
	VectorCopy(path->dest, saved);
	VectorCopy(local[node].xyz, point);
	if (!(gPathExclBits & PATHEXCL_GROUND) || (gPathExclBits & PATHEXCL_HEIGHT))
		point[1] = actor->collBase[1];
	DeltaVec(delta, actor->collBase, point);
	if (delta[3] <= actor->model->radius)
		path->lastTnav = node;
	if (path->lastNav == node) {
		if (link.nextBsp != -1)
			return 0;
		VectorCopy(other[link.nextNav].xyz, path->dest);
		status = PathAIo2o(actor, path, bsp);
		VectorCopy(saved, path->dest);
		return status;
	}
	if (path->destNav == node) {
		VectorCopy(local[node].xyz, point);
		if (!(gPathExclBits & PATHEXCL_GROUND) || (gPathExclBits & PATHEXCL_HEIGHT))
			point[1] = actor->collBase[1];
		DeltaVec(delta, actor->collBase, point);
		if (delta[3] > actor->model->radius) {
			VectorCopy(local[node].xyz, path->dest);
		} else {
			path->lastNav = node;
			VectorCopy(other[link.nextNav].xyz, path->dest);
		}
		status = PathAIo2o(actor, path, bsp);
		VectorCopy(saved, path->dest);
		return status;
	}
	VectorCopy(local[node].xyz, path->dest);
	status = PathAIi2i(actor, path, bsp);
	if (status == 2) {
		if (path->lastNav != node) {
			path->destNav = node;
			VectorCopy(local[node].xyz, path->dest);
		} else {
			VectorCopy(other[link.nextNav].xyz, path->dest);
		}
		status = PathAIo2o(actor, path, bsp);
	} else if (!status) {
		VectorCopy(path->dest, path->next);
	}
	VectorCopy(saved, path->dest);
	return status;
}

int PathAIt2i(GraphObj *actor, PathRequest *path, int from, int to)
{
	int status, blocked, node;
	vec4_t delta;
	vec3_t point, saved;
	NavPoint *local, *other;
	PathLink link;

	VectorCopy(path->dest, point);
	point[1] = actor->collBase[1];
	DeltaVec(delta, actor->collBase, point);
	if (delta[3] < PATH_DIRECTRANGE) {
		VectorCopy(path->dest, point);
		blocked = 0;
		if (CameraHit(gTerrain, actor->collBase, point, 0, 0, 1) & (COLLIDE_HIT | COLLIDE_WALL))
			blocked = 1;
		if (!blocked)
			return PathAIo2o(actor, path, 0);
	}
	node = FindTerrLinkNav(from, to, actor, &link);
	if (!node)
		return 0;
	local = TnavPnt;
	if (link.nextBsp == -1)
		D6Err("DEEP6: FindTerrLinkNav LINKBSP==-1");
	if (!bspListBSP[link.nextBsp]) {
		D6Debug("PATH_T2I BSP IS NULL", 1);
		return 0;
	}
	other = bspListBSP[link.nextBsp]->navpnts;
	path->linkNav = link.nextNav;
	VectorCopy(path->dest, saved);
	VectorCopy(local[node].xyz, point);
	if (!(gPathExclBits & PATHEXCL_GROUND) || (gPathExclBits & PATHEXCL_HEIGHT))
		point[1] = actor->collBase[1];
	DeltaVec(delta, actor->collBase, point);
	if (delta[3] <= actor->model->radius)
		path->lastTnav = node;
	if (path->lastTnav == node) {
		VectorCopy(other[link.nextNav].xyz, path->dest);
		status = PathAIo2o(actor, path, 0);
		VectorCopy(saved, path->dest);
		return status;
	}
	if (path->destTnav == node) {
		VectorCopy(local[node].xyz, point);
		if (!(gPathExclBits & PATHEXCL_GROUND) || (gPathExclBits & PATHEXCL_HEIGHT))
			point[1] = actor->collBase[1];
		DeltaVec(delta, actor->collBase, point);
		if (delta[3] > actor->model->radius) {
			VectorCopy(local[node].xyz, path->dest);
		} else {
			path->lastTnav = node;
			VectorCopy(other[link.nextNav].xyz, path->dest);
		}
		status = PathAIo2o(actor, path, 0);
		VectorCopy(saved, path->dest);
		return status;
	}
	VectorCopy(local[node].xyz, path->dest);
	status = PathAIt2t(actor, path);
	if (!status) {
		VectorCopy(path->dest, path->next);
	}
	VectorCopy(saved, path->dest);
	return status;
}

int PathAIt2t(GraphObj *actor, PathRequest *path)
{
	int goal, active, next, previous, parent, blocked;
	vec3_t point;
	vec4_t delta;

	VectorCopy(path->dest, point);
	point[1] = actor->collBase[1];
	DeltaVec(delta, actor->collBase, point);
	if (delta[3] < PATH_DIRECTRANGE) {
		VectorCopy(path->dest, point);
		blocked = 0;
		if (CameraHit(gTerrain, actor->collBase, point, 0, 0, 1) & (COLLIDE_HIT | COLLIDE_WALL))
			blocked = 1;
		if (!blocked)
			return PathAIo2o(actor, path, 0);
	}
	navPnt = TnavPnt;
	if (!navPnt)
		D6Err("DEEP6: PATHAI-t2t TERRNAVPNTS==NULL");
	navPntCnt = gTerrNavN;
	active = FindClosestTNavPt(actor->collBase);
	goal = FindClosestTNavPt(path->dest);
	if (!path->destTnav)
		path->destTnav = active;
	if (active != path->lastTnav)
		path->destTnav = active;
	active = path->destTnav;
	if (active != path->lastTnav) {
		VectorCopy(TnavPnt[active].xyz, point);
		if (!(gPathExclBits & PATHEXCL_GROUND) || (gPathExclBits & PATHEXCL_HEIGHT))
			point[1] = actor->collBase[1];
		DeltaVec(delta, actor->collBase, point);
		if (delta[3] > PATH_TNAVRANGE) {
			next = active;
			goto set_waypoint;
		}
	}
	path->lastTnav = active;
	if (active == goal) {
		path->destTnav = 0;
		goto calculate_path;
	}
	if (!AStar(active, goal, actor->model->radius)) {
		next = active;
	} else {
		for (previous = goal, next = goal; (parent = navPnt[next].parent) != 0; next = parent) {
			navPnt[next].parent = previous;
			previous = next;
			if (parent == active)
				break;
		}
	}
set_waypoint:
	path->destTnav = next;
	VectorCopy(navPnt[next].xyz, path->dest);
calculate_path:
	return PathAIo2o(actor, path, 0);
}

void ClearDestNav(PathRequest *path)
{
	path->destNav = 0;
	path->lastNav = 0;
	path->waitNav = 0;
	path->waitTime = 0;
}

int PathAIi2i(GraphObj *object, PathRequest *path, BSPFile *bsp)
{
	vec4_t delta;
	vec3_t self, test;
	float startDistance, radius, height;
	int fauna, current, offset, parent;
	int index = object->objID & OBJID_INDEX;
	int previous, goal;
	NavPoint *active, *point, *destination;

	fauna = (gMonster[index].flags & MONF_FAUNA) != 0;
	VectorCopy(object->collBase, self);
	radius = object->model->radius;
	height = object->model->height;
	if (!(gMonster[index].motion & MOTION_FLY) && !(gMonster[index].motion & MOTION_UNDERWATER) &&
	    !(gMonster[index].motion & MOTION_WATER)) {
		offset = self[1] - gMonster[index].position[1];
		if (offset < NAV_MINHEIGHT)
			offset = NAV_MINHEIGHT;
		if (height < offset)
			height = offset;
		if (radius < NAV_MINRADIUS)
			radius = NAV_MINRADIUS;
		self[1] = gMonster[index].position[1] + offset;
	}
	navPnt = bsp->navpnts;
	if (!navPnt)
		D6Err("DEEP6: PATHAI-i2i BSP->NAVPNTS==NULL");
	navPntCnt = bsp->numnavpnts;
	if (path->destNav < 1 || path->destNav >= navPntCnt)
		ClearDestNav(path);
	if (path->destNav) {
		active = &navPnt[path->destNav];
		if (active->flags & NAV_BLOCKED) {
			if (fauna)
				ClearDestNav(path);
			else {
				if (path->waitNav == path->destNav) {
					if (path->waitTime > g_frameMS) {
						path->waitTime -= g_frameMS;
						VectorCopy(object->collBase, path->dest);
						return 0;
					}
					ClearDestNav(path);
					return 0;
				}
				path->waitNav = path->destNav;
				path->waitTime = PATH_WAITTIME;
				VectorCopy(object->collBase, path->dest);
				return 0;
			}
		} else {
			if (!(active->flags & NAV_EXACT) && !(active->flags & NAV_PASSAGE) && bsp_cansee(bsp, self, path->dest)) {
				if (gPathExclBits & PATHEXCL_GROUND) {
					ClearDestNav(path);
					return 2;
				}
				if (fabs(self[1] - height + NAV_HEIGHT - path->dest[1]) <= NAV_HEIGHTRANGE) {
					ClearDestNav(path);
					return 2;
				}
			}
			if (!fauna && !dh_cansee(bsp, self, navPnt[path->destNav].xyz))
				ClearDestNav(path);
		}
	}
	if (!path->destNav && dh_cansee(bsp, self, path->dest)) {
		if (gPathExclBits & PATHEXCL_GROUND) {
			ClearDestNav(path);
			return 2;
		}
		if (fabs(self[1] - height + NAV_HEIGHT - path->dest[1]) <= NAV_HEIGHTRANGE) {
			ClearDestNav(path);
			return 2;
		}
	}
	point = FindCurrentNavPt(bsp, self);
	if (!point) {
		if (path->destNav)
			point = &navPnt[path->destNav];
		else
			return 0;
	}
	destination = FindCurrentNavPt(bsp, path->dest);
	if (!destination) {
		if (!path->destNav)
			destination = point;
		else
			destination = &navPnt[path->destNav];
	}
	current = point - navPnt;
	goal = destination - navPnt;
	if (!path->destNav) {
		if (!fauna && current != goal && !(navPnt[current].flags & NAV_EXACT) &&
		    !(navPnt[current].flags & NAV_PASSAGE) && AStar(current, goal, object->model->radius)) {
			for (previous = goal, index = goal; (parent = navPnt[index].parent) != 0; index = parent) {
				navPnt[index].parent = previous;
				previous = index;
				if (parent == current)
					break;
			}
			if (!(navPnt[index].flags & NAV_BLOCKED) && bsp_cansee(bsp, self, navPnt[index].xyz)) {
				DeltaVec(delta, self, navPnt[index].xyz);
				startDistance = delta[3];
				DeltaVec(delta, navPnt[current].xyz, navPnt[index].xyz);
				if (startDistance < delta[3]) {
					if (gPathExclBits & PATHEXCL_GROUND)
						current = index;
					else if (fabs(self[1] - height + NAV_HEIGHT - navPnt[index].xyz[1]) <= NAV_HEIGHTRANGE)
						current = index;
				}
			}
		}
		path->lastNav = 0;
		path->destNav = current;
	}
	current = path->destNav;
	if (current != path->lastNav) {
		VectorCopy(navPnt[current].xyz, test);
		if (!(gPathExclBits & PATHEXCL_GROUND) || (gPathExclBits & PATHEXCL_HEIGHT))
			test[1] = self[1];
		DeltaVec(delta, self, test);
		if (fauna) {
			delta[3] -= NAV_FAUNARANGE;
			if (delta[3] < 0)
				delta[3] = 0;
		}
		if (delta[3] > radius) {
			index = current;
			goto set_waypoint;
		}
	}
	path->lastNav = current;
	if (current == goal) {
		ClearDestNav(path);
		return 2;
	}
	if (!AStar(current, goal, object->model->radius))
		index = current;
	else {
		for (previous = goal, index = goal; (parent = navPnt[index].parent) != 0; index = parent) {
			navPnt[index].parent = previous;
			previous = index;
			if (parent == current)
				break;
		}
		if (!fauna && !dh_cansee(bsp, self, navPnt[index].xyz))
			index = path->destNav;
	}
set_waypoint:
	path->destNav = index;
	VectorCopy(navPnt[index].xyz, path->dest);
	if (fauna) {
		VectorCopy(path->dest, test);
		test[0] += Random(1024) - 512;
		test[2] += Random(1024) - 512;
		World2BspTrans(bsp, test, self);
		if (ValidBSPPoint(bsp, self, 0, 0))
			VectorCopy(test, path->dest);
	}
	return PathAIo2o(object, path, bsp);
}

int PathAI(GraphObj *actor, PathRequest *path, int exclude)
{
	int from, to, result;
	BSPFile *bsp;

	gPathExclBits = exclude;
	path->linkNav = 0;
	from = InBSPArea(actor->collBase);
	to = InBSPArea(path->dest);
	if (from == to) {
		if (from == -1) {
			result = PathAIt2t(actor, path);
			if (!result) {
				VectorCopy(path->dest, path->next);
			}
			return result;
		}
		bsp = bspListBSP[from];
		result = PathAIi2i(actor, path, bsp);
		if (result == 2)
			result = PathAIo2o(actor, path, bsp);
		else if (!result) {
			VectorCopy(path->dest, path->next);
		}
		return result;
	}
	if (from == -1 && to != -1)
		return PathAIt2i(actor, path, from, to);
	return PathAIi2x(actor, path, from, to);
}
