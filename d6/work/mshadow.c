#include <stddef.h>
#include <string.h>
#include "camera.h"
#include "graphobj.h"
#include "terrain.h"
#include "bsp.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "collide.h"
#include "d6glob.h"
#include "globals.h"
#include "mpoly.h"
#include "mshadow.h"

extern int shadowVal;
extern void asm_TriChunkSM_NoZ(void), asm_TriChunkSM_NoZ_555(void);
extern void asm_transform_vec(const vec3_t, vec3_t);
extern int InBSPArea(const vec3_t);

static vec3_t s_pnorm = { 0, 1, 0 };
static float s_splitnorm[2][3] = {
	{ 0.70710678f, 0, -0.70710678f },
	{ -0.70710678f, 0, -0.70710678f }
};

char g_shadowstring[MAX_SHADOWMAPS][16];
Bitmap *g_shadowmap[MAX_SHADOWMAPS];

void Load_ShadowTextures(void)
{
	g_shadowmap[0] = Bitmap_LoadFromBMP("shadow00.bmp");
}

void Init_ShadowTexture(void)
{
	int i;

	for (i = 0; i < MAX_SHADOWMAPS; i++) {
		g_shadowmap[i] = 0;
		memset(g_shadowstring[i], 0, sizeof g_shadowstring[i]);
	}
	strcpy(g_shadowstring[0], "shadow00.bmp");
}

void Set_ShadowTexture(int index)
{
	if (index < 0 || index >= MAX_SHADOWMAPS)
		return;
	if (!g_shadowmap[index]) {
		g_shadowmap[index] = Bitmap_LoadFromBMP(g_shadowstring[index]);
		if (g_CardFlag)
			Card_CreateShadowMap(index, g_shadowmap[index]);
	}
}

void Free_ShadowTextures(void)
{
	int i;

	for (i = 0; i < MAX_SHADOWMAPS; i++) {
		if (g_shadowmap[i]) {
			Bitmap_Free(g_shadowmap[i]);
			g_shadowmap[i] = 0;
		}
	}
	if (g_CardFlag)
		Card_FreeShadowMaps();
}

#define ON_EPSILON (0.01)

static void Shadow_TileSplitDraw(Camera *camera, PolyVert *verts, Bitmap *bitmap, CardTexture *texture)
{
	PolyVert front[MAX_POLY_VERTS], back[MAX_POLY_VERTS], *p1, *p2, mid;
	int counts[3], i, j, split, sides[MAX_POLY_VERTS + 1], nFront, nBack;
	float dot, dist, dists[MAX_POLY_VERTS + 1];
	Tile *tile;

	if (g_CardFlag) {
		s_TransFlag = TL_50 | TL_SHADOW;
		s_no3DLight = 1;
		s_no3DLightVal = 0;
	} else {
		if (!gTLSwitch)
			chunkPtr = asm_TriChunkSM_NoZ;
		else
			chunkPtr = asm_TriChunkSM_NoZ_555;
		shadowVal = TL_50;
	}
	tile = Terrain_XYToTile(gTerrain, (int)verts[3].v[0] >> TILE_SHIFT, (int)verts[3].v[2] >> TILE_SHIFT);
	if ((tile->flags & TILE_NW) || (tile->flags & TILE_SE)) {
		dist = DotProduct(verts[1].v, s_splitnorm[0]);
		split = 0;
	} else {
		dist = DotProduct(verts[0].v, s_splitnorm[1]);
		split = 1;
	}
	for (i = 0; i < 4; i++) {
		dot = DotProduct(verts[i].v, s_splitnorm[split]) - dist;
		dists[i] = dot;
		if (dot > ON_EPSILON)
			sides[i] = SIDE_FRONT;
		else if (dot < -ON_EPSILON)
			sides[i] = SIDE_BACK;
		else
			sides[i] = SIDE_ON;
		counts[sides[i]]++;
	}
	sides[4] = sides[0];
	dists[4] = dists[0];
	if (!counts[SIDE_FRONT] || !counts[SIDE_BACK]) {
		for (i = 0; i < 4; i++) {
			Terrain_AdjustBase(gTerrain, verts[i].v, 1);
			verts[i].v[1] += 80.0f;
			asm_transform_vec(verts[i].v, verts[i].v);
		}
		clipDrawPoly(verts, 4, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, texture, 0);
		if (g_CardFlag) {
			s_TransFlag = 0;
			s_no3DLight = 0;
		}
		return;
	}
	nBack = 0;
	nFront = 0;
	for (i = 0; i < 4; i++) {
		p1 = &verts[i];
		if (sides[i] == SIDE_ON) {
			back[nBack].v[0] = p1->v[0];
			back[nBack].v[1] = p1->v[1];
			back[nBack].v[2] = p1->v[2];
			back[nBack].v[3] = p1->v[3];
			back[nBack].v[4] = p1->v[4];
			nBack++;
			front[nFront].v[0] = p1->v[0];
			front[nFront].v[1] = p1->v[1];
			front[nFront].v[2] = p1->v[2];
			front[nFront].v[3] = p1->v[3];
			front[nFront].v[4] = p1->v[4];
			nFront++;
			continue;
		}
		if (sides[i] == SIDE_FRONT) {
			front[nFront].v[0] = p1->v[0];
			front[nFront].v[1] = p1->v[1];
			front[nFront].v[2] = p1->v[2];
			front[nFront].v[3] = p1->v[3];
			front[nFront].v[4] = p1->v[4];
			nFront++;
		} else {
			back[nBack].v[0] = p1->v[0];
			back[nBack].v[1] = p1->v[1];
			back[nBack].v[2] = p1->v[2];
			back[nBack].v[3] = p1->v[3];
			back[nBack].v[4] = p1->v[4];
			nBack++;
		}
		if (sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i])
			continue;
		p2 = &verts[(i + 1) % 4];
		dot = dists[i] / (dists[i] - dists[i + 1]);
		for (j = 0; j < 5; j++) {
			if (j < 3) {
				if (s_splitnorm[split][j] == 1.0f)
					mid.v[j] = dist;
				else if (s_splitnorm[split][j] == -1.0f)
					mid.v[j] = -dist;
				else
					mid.v[j] = p1->v[j] + dot * (p2->v[j] - p1->v[j]);
			} else
				mid.v[j] = p1->v[j] + dot * (p2->v[j] - p1->v[j]);
		}
		back[nBack].v[0] = mid.v[0];
		back[nBack].v[1] = mid.v[1];
		back[nBack].v[2] = mid.v[2];
		back[nBack].v[3] = mid.v[3];
		back[nBack].v[4] = mid.v[4];
		nBack++;
		front[nFront].v[0] = mid.v[0];
		front[nFront].v[1] = mid.v[1];
		front[nFront].v[2] = mid.v[2];
		front[nFront].v[3] = mid.v[3];
		front[nFront].v[4] = mid.v[4];
		nFront++;
	}
	if (nBack && nFront) {
		for (i = 0; i < nFront; i++) {
			Terrain_AdjustBase(gTerrain, front[i].v, 1);
			front[i].v[1] += 80.0f;
			asm_transform_vec(front[i].v, front[i].v);
		}
		clipDrawPoly(front, nFront, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, texture, 0);
		for (i = 0; i < nBack; i++) {
			Terrain_AdjustBase(gTerrain, back[i].v, 1);
			back[i].v[1] += 80.0f;
			asm_transform_vec(back[i].v, back[i].v);
		}
		clipDrawPoly(back, nBack, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, texture, 0);
	} else {
		for (i = 0; i < 4; i++) {
			Terrain_AdjustBase(gTerrain, verts[i].v, 1);
			verts[i].v[1] += 80.0f;
			asm_transform_vec(verts[i].v, verts[i].v);
		}
		clipDrawPoly(verts, 4, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, texture, 0);
	}
	if (g_CardFlag) {
		s_TransFlag = 0;
		s_no3DLight = 0;
	}
}

static void Shadow_TerrainDraw(Camera *camera, PolyVert *verts, Bitmap *bitmap, CardTexture *texture)
{
	PolyVert quad[4];
	int xmin, xmax, zmin, zmax;
	int x, z, nextX, nextZ;
	float width, height;
	float du, dv;
	float u0, u1, v0, v1;

	if (g_CardFlag && !texture)
		return;
	xmin = (int)verts[3].v[0];
	xmax = (int)verts[1].v[0];
	width = verts[2].v[3];
	height = verts[2].v[4];
	du = width / (xmax - xmin);
	zmin = (int)verts[3].v[2];
	zmax = (int)verts[1].v[2];
	dv = height / (zmin - zmax);
	v0 = height;
	z = zmin;
	while (z < zmax) {
		nextZ = (z + TILE_SIZE) >> TILE_SHIFT;
		nextZ *= TILE_SIZE;
		if (nextZ > zmax)
			nextZ = zmax;
		v1 = (nextZ - z) * dv + v0;
		u0 = 0;
		x = xmin;
		while (x < xmax) {
			nextX = (x + TILE_SIZE) >> TILE_SHIFT;
			nextX *= TILE_SIZE;
			if (nextX > xmax)
				nextX = xmax;
			u1 = (nextX - x) * du + u0;
			quad[0].v[0] = x;
			quad[0].v[1] = 0;
			quad[0].v[2] = nextZ;
			quad[0].v[3] = u0;
			quad[0].v[4] = v1;
			quad[1].v[0] = nextX;
			quad[1].v[1] = 0;
			quad[1].v[2] = nextZ;
			quad[1].v[3] = u1;
			quad[1].v[4] = v1;
			quad[2].v[0] = nextX;
			quad[2].v[1] = 0;
			quad[2].v[2] = z;
			quad[2].v[3] = u1;
			quad[2].v[4] = v0;
			quad[3].v[0] = x;
			quad[3].v[1] = 0;
			quad[3].v[2] = z;
			quad[3].v[3] = u0;
			quad[3].v[4] = v0;
			Shadow_TileSplitDraw(camera, quad, bitmap, texture);
			x = nextX;
			u0 = u1;
		}
		z = nextZ;
		v0 = v1;
	}
}

void Shadow_Draw(GraphObj *object, Camera *camera, float width, float height)
{
	PolyVert quad[4];
	vec3_t hit, start;
	Bitmap *bitmap;
	int area;
	unsigned actor;
	void *texture;
	float dist, dot;

	width = width * 0.5;
	height = height * 0.5;
	if (object->shadow < 0 || object->shadow >= MAX_SHADOWMAPS)
		return;
	if (g_CardFlag) {
		texture = g_DDapi.context->shadow[object->shadow];
		if (!texture)
			return;
	} else
		texture = 0;
	if (!g_shadowmap[object->shadow])
		return;
	bitmap = g_shadowmap[object->shadow];
	g_viewmat = camera->transpose;
	g_cambase = camera->position;
	actor = object->objID & OBJID_INDEX;
	if (object->objID & OBJID_MONSTER) {
		VectorCopy(gMonster[actor].position, hit);
	} else {
		VectorCopy(object->position, hit);
	}
	area = InBSPArea(hit);
	VectorCopy(hit, start);
	start[1] += 1024.0f;
	hit[1] -= 16384.0f;
	if (!(CameraHit(gTerrain, start, hit, 0, 0, 0) & COLLIDE_HIT))
		return;
	hit[1] += 64.0f;
	start[1] -= 1024.0f;
	dist = start[1] - hit[1];
	if (dist < 0)
		dist = 0;
	if (dist > 4096.0f)
		dist = 4096.0f;
	dist = 1.0f + dist / 4096.0 * 2.0;
	width *= dist;
	height *= dist;
	dot = DotProduct(hit, s_pnorm);
	dot -= hit[1];
	if (dot < 0)
		return;
	VectorCopy(hit, quad[0].v);
	VectorCopy(hit, quad[1].v);
	VectorCopy(hit, quad[2].v);
	VectorCopy(hit, quad[3].v);
	quad[0].v[0] -= width;
	quad[0].v[2] += height;
	quad[0].v[3] = 0;
	quad[0].v[4] = 0;
	quad[1].v[0] += width;
	quad[1].v[2] += height;
	quad[1].v[3] = bitmap->size.width - 1;
	quad[1].v[4] = 0;
	quad[2].v[0] += width;
	quad[2].v[2] -= height;
	quad[2].v[3] = bitmap->size.width - 1;
	quad[2].v[4] = bitmap->size.height - 1;
	quad[3].v[0] -= width;
	quad[3].v[2] -= height;
	quad[3].v[3] = 0;
	quad[3].v[4] = bitmap->size.height - 1;
	if (area == -1)
		Shadow_TerrainDraw(camera, quad, bitmap, texture);
	else {
		asm_transform_vec(quad[0].v, quad[0].v);
		asm_transform_vec(quad[1].v, quad[1].v);
		asm_transform_vec(quad[2].v, quad[2].v);
		asm_transform_vec(quad[3].v, quad[3].v);
		if (g_CardFlag) {
			s_TransFlag = TL_50 | TL_SHADOW;
			s_no3DLight = 1;
			s_no3DLightVal = 0;
			clipDrawPoly(quad, 4, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, texture, 0);
			s_TransFlag = 0;
			s_no3DLight = 0;
		} else {
			if (!gTLSwitch)
				chunkPtr = asm_TriChunkSM_NoZ;
			else
				chunkPtr = asm_TriChunkSM_NoZ_555;
			shadowVal = TL_50;
			clipDrawPoly(quad, 4, bitmap, camera, 0, MAX_SHADE, CLIPF_NEAR | CLIPF_FAR, 0, 0);
		}
	}
}
