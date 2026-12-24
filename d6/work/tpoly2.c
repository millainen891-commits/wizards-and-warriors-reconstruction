#include <math.h>
#include <stdlib.h>
#include <stddef.h>
#include "graphobj.h"
#include "poly.h"
#include "camera.h"
#include "span.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "trans.h"
#include "wlight.h"
#include "fixed.h"
#include "tpoly2.h"

extern SpanKernel asm_PerspectiveScanline88, asm_PerspectiveScanline78, asm_PerspectiveScanline79;
extern SpanKernel Bsp_TexSpanSub16, Bsp_TexSpanSub16_Mip1, Bsp_TexSpanSub16_Mip2, Bsp_TexSpanSub16_Mip3;
extern SpanKernel Model_TexSpanSub16, Model_TexSpanSub16Trans;
extern void asm_TerrainFillZBuf(u16 *, int, int, int);

#define MAX_TERRAINPOLYS (1280)
#define MAX_TERRAINVERTS (4096)
#define MAX_SPRITEITEMS (256)

typedef struct {
	u32 kind;
	GraphObj *object;
	PartPoly *face;
	Part *part;
	vec3_t pos;
	PolyVert verts[4];
	Bitmap *bitmap;
	CardTexture *texture;
	u32 flags;
	u32 shade;
	u32 skip;
} SpriteItem;

typedef struct {
	int y;
	int height;
	int x;
	int xStep;
	int z;
	int light;
	int zStep;
	int lightStep;
} TerrainEdge;

static int s_fixMaxLight;
int dldy;
int dldx;
static int s_fixMinLight;
static TerrainVertex gTerrainVerts[MAX_TERRAINVERTS];

static int gNumTerrainPolys = 0;
static int gNumTerrainVerts = 0;
static int s_iNumSprites = 0;
extern int dzdx, dzdy;

extern float dOneOverZdX, dOneOverZdY, dUOverZdX, dUOverZdY, dVOverZdX, dVOverZdY;
float aVOverZ[3];
float aUOverZ[3];

static TerrainPoly gTerrainPolys[MAX_TERRAINPOLYS];

extern float originX, originY;

void Terrain_AddPoly(Bitmap *texture, TerMip *mip_source, const TerrainList *list, int kind, float depth,
	u8 skip_fade, int mip, CardTexture *cardTexture)
{
	TerrainVertex *v;
	int i;

	if (gNumTerrainPolys + 1 >= MAX_TERRAINPOLYS || gNumTerrainVerts + list->count >= MAX_TERRAINVERTS)
		return;
	gTerrainPolys[gNumTerrainPolys].count = list->count;
	gTerrainPolys[gNumTerrainPolys].kind = kind;
	gTerrainPolys[gNumTerrainPolys].verts = &gTerrainVerts[gNumTerrainVerts];
	gTerrainPolys[gNumTerrainPolys].mip = mip;
	gTerrainPolys[gNumTerrainPolys].texture = texture;
	gTerrainPolys[gNumTerrainPolys].depth = depth;
	gTerrainPolys[gNumTerrainPolys].cardTexture = cardTexture;
	gTerrainPolys[gNumTerrainPolys].mip_source = mip_source;
	v = &gTerrainVerts[gNumTerrainVerts];
	gNumTerrainPolys++;
	for (i = 0; i < list->count; i++) {
		*v = list->verts[i];
		if (!g_CardFlag && !skip_fade) {
			bsp_lightfade(&v->light, v->pos[2] * 16.0);
			if (v->light < 0.0f)
				v->light = 0.0f;
			if (v->light > 31.0f)
				v->light = 31.0f;
		}
		gNumTerrainVerts++;
		v++;
	}
}

static int gTerrainSorts[MAX_TERRAINPOLYS];

int tpolyCompare(const int *ai, const int *bi)
{
	float depth1, depth2;

	depth1 = gTerrainPolys[*ai].depth;
	depth2 = gTerrainPolys[*bi].depth;
	if (depth1 < depth2)
		return -1;
	if (depth1 > depth2)
		return 1;
	return 0;
}

int tpolyCardCompare(const int *ai, const int *bi)
{
	const TerrainPoly *a = &gTerrainPolys[*ai], *b = &gTerrainPolys[*bi];

	if (a->kind == TERPOLY_TREE) {
		if (b->kind != TERPOLY_TREE)
			return 1;
		if (a->depth > b->depth)
			return -1;
		if (b->depth > a->depth)
			return 1;
	} else if (b->kind == TERPOLY_TREE) {
		if (a->kind != TERPOLY_TREE)
			return -1;
		if (a->depth > b->depth)
			return -1;
		if (b->depth > a->depth)
			return 1;
	} else {
		if (a->depth < b->depth)
			return -1;
		if (a->depth > b->depth)
			return 1;
	}
	return 0;
}

extern void Terrain_DrawTriPerspectTrans(Bitmap *, Canvas *, Canvas *, TerrainVertex *,
	TerrainVertex *, TerrainVertex *);
extern void Terrain_DrawTriPerspectNoTrans(Bitmap *, Canvas *, Canvas *, TerrainVertex *,
	TerrainVertex *, TerrainVertex *);
extern void Terrain_DrawTriPerspect(Bitmap *, Canvas *, Canvas *, TerrainVertex *, TerrainVertex *, TerrainVertex *);
extern void Mipmap_DrawTriPerspect(TerMip *, Canvas *, Canvas *, TerrainVertex *, TerrainVertex *, TerrainVertex *, u8);
static void Terrain_DrawTri(Bitmap *, Canvas *, Canvas *, u8, TerrainVertex *, TerrainVertex *, TerrainVertex *);
static void Mipmap_DrawTri(TerMip *, Canvas *, Canvas *, u8, TerrainVertex *, TerrainVertex *, TerrainVertex *, int);
typedef int (*SortCompare)(const void *, const void *);

void Terrain_DrawSortedPolys(Canvas *canvas, Canvas *depth)
{
	TerrainPoly *p;
	int i;

	for (i = 0; i < gNumTerrainPolys; i++)
		gTerrainSorts[i] = i;
	if (!g_CardFlag)
		qsort(gTerrainSorts, gNumTerrainPolys, sizeof(int), (SortCompare)tpolyCompare);
	else
		qsort(gTerrainSorts, gNumTerrainPolys, sizeof(int), (SortCompare)tpolyCardCompare);
	for (i = 0; i < gNumTerrainPolys; i++) {
		p = &gTerrainPolys[gTerrainSorts[i]];
		if (p->kind == TERPOLY_TREE) {
			if (!g_CardFlag)
				Trans_DrawScaled((Trans *)p->texture, canvas, depth,
				    (int)p->verts[0].pos[0], (int)p->verts[0].pos[1],
				    (int)p->verts[1].pos[0], (int)p->verts[1].pos[1],
				    (u8)p->verts[0].light, (int)(p->depth * 32.0 * 65536.0));
			else
				Card_DrawTreeSprite(p->cardTexture, (Trans *)p->texture, canvas,
				    (int)p->verts[0].pos[0], (int)p->verts[0].pos[1],
				    (int)p->verts[1].pos[0], (int)p->verts[1].pos[1],
				    (u8)p->verts[0].light, p->depth);
		} else if (!g_CardFlag)
			Terrain_NewerPoly(p, canvas, depth);
		else if (p->kind == TERPOLY_WATER) {
			if (g_terrain_transwater)
				Card_StoreTWaterPoly(p, 128);
			else
				Card_StoreTWaterPoly(p, 255);
		} else
			Card_DrawTerrainPoly(p);
	}
	gNumTerrainVerts = gNumTerrainPolys = 0;
}

void Terrain_NewerPoly(TerrainPoly *p, Canvas *canvas, Canvas *depth)
{
	int i;
	u8 perspective = 0;
	float scale;

	if (p->texture)
		gPal16 = p->texture->palette;
	else
		gPal16 = p->mip_source->palette;
	if (p->kind != TERPOLY_SPRITE && p->kind != TERPOLY_WATER && p->kind != TERPOLY_BEHINDWATER) {
		for (i = 0; i < p->count; i++) {
			if (p->kind == TERPOLY_WALL) {
				if (p->verts[i].pos[2] > 1.0f / 8192.0f)
					perspective = 1;
			} else if (p->verts[i].pos[2] > 1.0 / 3072.0)
				perspective = 1;
		}
	}
	if (p->mip_source) {
		switch (p->mip) {
		case 0:
			scale = 1.0f;
			break;
		case 1:
			scale = 0.5f;
			break;
		case 2:
			scale = 0.25f;
			break;
		case 3:
			scale = 0.125f;
			break;
		}
		for (i = 0; i < p->count; i++) {
			p->verts[i].u *= scale;
			p->verts[i].v *= scale;
		}
	}
	for (i = 0; i < p->count - 2; i++) {
		if (p->mip_source) {
			if (perspective)
				Mipmap_DrawTriPerspect(p->mip_source, canvas, depth, p->verts,
				    p->verts + i + 1, p->verts + i + 2, p->mip);
			else
				Mipmap_DrawTri(p->mip_source, canvas, depth, p->kind, p->verts,
				    p->verts + i + 1, p->verts + i + 2, p->mip);
		} else if (perspective)
			Terrain_DrawTriPerspect(p->texture, canvas, depth, p->verts,
			    p->verts + i + 1, p->verts + i + 2);
		else
			Terrain_DrawTri(p->texture, canvas, depth, p->kind, p->verts,
			    p->verts + i + 1, p->verts + i + 2);
	}
}

float aOneOverZ[3];

void Model_DrawPolyPerspect(ModelPoly *poly, Canvas *canvas, Canvas *depth, int flags)
{
	int i;

	gPal16 = poly->texture->palette;
	for (i = 0; i < poly->count - 2; i++) {
		if (flags & 4)
			Terrain_DrawTriPerspectTrans(poly->texture, canvas, depth, poly->verts,
			    poly->verts + i + 1, poly->verts + i + 2);
		else
			Terrain_DrawTriPerspectNoTrans(poly->texture, canvas, depth, poly->verts,
			    poly->verts + i + 1, poly->verts + i + 2);
	}
}

static void SetupEdgeLeftPerspect(TerrainEdge *edge, const TerrainVertex *top,
	const TerrainVertex *bottom, int topIndex)
{
	float deltaX, slope;

	edge->y = (int)ceil(top->pos[1]);
	edge->height = (int)(ceil(bottom->pos[1]) - edge->y);
	if (edge->height < 1)
		return;

	deltaX = bottom->pos[0] - top->pos[0];
	slope = deltaX * (1.0f / (bottom->pos[1] - top->pos[1]));
	edge->x = (int)(65536.0 * (top->pos[0] + (edge->y - top->pos[1]) * slope));
	edge->xStep = (int)(65536.0 * slope);
	edge->z = (int)(top->pos[2] * 32.0 * 65536.0 * 65536.0);
	edge->zStep = (int)(dzdy + dzdx * slope);
	edge->light = (int)(65536.0 * top->light);
	edge->lightStep = (int)(dldy + dldx * slope);
}

static SpriteItem s_SpriteList[MAX_SPRITEITEMS];
static int s_iSpriteSort[MAX_SPRITEITEMS];

static void SetupEdgeRightPerspect(TerrainEdge *edge, const TerrainVertex *top, const TerrainVertex *bottom)
{
	float deltaX, slope;

	edge->y = (int)ceil(top->pos[1]);
	edge->height = (int)(ceil(bottom->pos[1]) - edge->y);
	if (edge->height < 1)
		return;

	deltaX = bottom->pos[0] - top->pos[0];
	slope = deltaX * (1.0f / (bottom->pos[1] - top->pos[1]));
	edge->x = (int)(65536.0 * (top->pos[0] + (edge->y - top->pos[1]) * slope));
	edge->xStep = (int)(65536.0 * slope);
	edge->light = (int)(65536.0 * top->light);
	edge->lightStep = (int)(dldy + dldx * slope);
}

static void EdgeStepLeftPerspect(TerrainEdge *e)
{
	e->x += e->xStep;
	e->y++;
	e->height--;
	e->z += e->zStep;
	e->light += e->lightStep;
}

static void EdgeStepRightPerspect(TerrainEdge *e)
{
	e->x += e->xStep;
	e->y++;
	e->height--;
	e->light += e->lightStep;
}

static void calcPerspGradients(TerrainVertex *a, TerrainVertex *b, TerrainVertex *c)
{
	float oneOverdX, oneOverdY;

	oneOverdX = 1.0 / (((b->pos[0] - c->pos[0]) * (a->pos[1] - c->pos[1])) -
	    ((a->pos[0] - c->pos[0]) * (b->pos[1] - c->pos[1])));
	oneOverdY = -oneOverdX;
	aOneOverZ[0] = a->pos[2];
	aUOverZ[0] = a->u * aOneOverZ[0];
	aVOverZ[0] = a->v * aOneOverZ[0];
	aOneOverZ[1] = b->pos[2];
	aUOverZ[1] = b->u * aOneOverZ[1];
	aVOverZ[1] = b->v * aOneOverZ[1];
	aOneOverZ[2] = c->pos[2];
	aUOverZ[2] = c->u * aOneOverZ[2];
	aVOverZ[2] = c->v * aOneOverZ[2];
	dOneOverZdX = (((aOneOverZ[1] - aOneOverZ[2]) * (a->pos[1] - c->pos[1])) -
	    ((aOneOverZ[0] - aOneOverZ[2]) * (b->pos[1] - c->pos[1]))) * oneOverdX;
	dOneOverZdY = (((aOneOverZ[1] - aOneOverZ[2]) * (a->pos[0] - c->pos[0])) -
	    ((aOneOverZ[0] - aOneOverZ[2]) * (b->pos[0] - c->pos[0]))) * oneOverdY;
	dUOverZdX = (((aUOverZ[1] - aUOverZ[2]) * (a->pos[1] - c->pos[1])) -
	    ((aUOverZ[0] - aUOverZ[2]) * (b->pos[1] - c->pos[1]))) * oneOverdX;
	dUOverZdY = (((aUOverZ[1] - aUOverZ[2]) * (a->pos[0] - c->pos[0])) -
	    ((aUOverZ[0] - aUOverZ[2]) * (b->pos[0] - c->pos[0]))) * oneOverdY;
	dVOverZdX = (((aVOverZ[1] - aVOverZ[2]) * (a->pos[1] - c->pos[1])) -
	    ((aVOverZ[0] - aVOverZ[2]) * (b->pos[1] - c->pos[1]))) * oneOverdX;
	dVOverZdY = (((aVOverZ[1] - aVOverZ[2]) * (a->pos[0] - c->pos[0])) -
	    ((aVOverZ[0] - aVOverZ[2]) * (b->pos[0] - c->pos[0]))) * oneOverdY;
	originX = a->pos[0];
	originY = a->pos[1];
}

void perspectScan(TerrainEdge *left, TerrainEdge *right, u16 *dest, Bitmap *texture)
{
	int width, remainder, spancount, end, x;
	float light, dVOverZdX16, dOneOverZdX16, oneOverZLeft, vOverZRight;
	float dUOverZdX16, dLight16, vOverZLeft, uOverZRight, oneOverZRight;
	float uOverZLeft;

	x = (left->x + 65535) >> 16;
	end = (right->x + 65535) >> 16;
	width = end - x;
	if (width < 1)
		return;
	spancount = width >> 4;
	remainder = width & 15;
	if (!remainder) {
		remainder = 16;
		spancount--;
	}
	uOverZLeft = dUOverZdY * (left->y - originY) + aUOverZ[0];
	vOverZLeft = dVOverZdY * (left->y - originY) + aVOverZ[0];
	oneOverZLeft = dOneOverZdY * (left->y - originY) + aOneOverZ[0];
	uOverZRight = dUOverZdX * (end - 1 - originX) + uOverZLeft;
	vOverZRight = dVOverZdX * (end - 1 - originX) + vOverZLeft;
	oneOverZRight = dOneOverZdX * (end - 1 - originX) + oneOverZLeft;
	uOverZLeft += dUOverZdX * (x - originX);
	vOverZLeft += dVOverZdX * (x - originX);
	oneOverZLeft += dOneOverZdX * (x - originX);
	light = left->light * 0.00001525878;
	if (light < 0.0f)
		light = 0.0f;
	if (light > 31.0f)
		light = 31.0f;
	dLight16 = right->light * 0.00001525878;
	if (dLight16 < 0.0f)
		dLight16 = 0.0f;
	if (dLight16 > 31.0f)
		dLight16 = 31.0f;
	dLight16 = (dLight16 - light) / width * 16.0f;
	dUOverZdX16 = dUOverZdX * 16.0f;
	dVOverZdX16 = dVOverZdX * 16.0f;
	dOneOverZdX16 = dOneOverZdX * 16.0f;
	if (texture->size.width == 128 && texture->size.height == 128)
		Bsp_TexSpanSub16(texture->surface, dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
	else if (texture->size.width == 256 && texture->size.height == 256)
		asm_PerspectiveScanline88(texture->surface, dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
	else if (texture->size.width == 128 && texture->size.height == 256)
		asm_PerspectiveScanline78(texture->surface, dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
	else if (texture->size.width == 128 && texture->size.height == 512)
		asm_PerspectiveScanline79(texture->surface, dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
}

void Mipmap_perspectScan(TerrainEdge *left, TerrainEdge *right, u16 *dest, TerMip *texture, u8 mip)
{
	float uOverZRight;
	int width, end;
	float dVOverZdX16, oneOverZLeft, dUOverZdX16;
	int x;
	float oneOverZRight, dLight16, uOverZLeft;
	int spancount, remainder;
	float vOverZLeft, vOverZRight, light, dOneOverZdX16;

	x = (left->x + 65535) >> 16;
	end = (right->x + 65535) >> 16;
	width = end - x;
	if (width < 1)
		return;
	spancount = width >> 4;
	remainder = width & 15;
	if (!remainder) {
		remainder = 16;
		spancount--;
	}
	uOverZLeft = dUOverZdY * (left->y - originY) + aUOverZ[0];
	vOverZLeft = dVOverZdY * (left->y - originY) + aVOverZ[0];
	oneOverZLeft = dOneOverZdY * (left->y - originY) + aOneOverZ[0];
	uOverZRight = dUOverZdX * (end - 1 - originX) + uOverZLeft;
	vOverZRight = dVOverZdX * (end - 1 - originX) + vOverZLeft;
	oneOverZRight = dOneOverZdX * (end - 1 - originX) + oneOverZLeft;
	uOverZLeft += dUOverZdX * (x - originX);
	vOverZLeft += dVOverZdX * (x - originX);
	oneOverZLeft += dOneOverZdX * (x - originX);
	light = left->light * 0.00001525878;
	if (light < 0.0f)
		light = 0.0f;
	if (light > 31.0f)
		light = 31.0f;
	dLight16 = right->light * 0.00001525878;
	if (dLight16 < 0.0f)
		dLight16 = 0.0f;
	if (dLight16 > 31.0f)
		dLight16 = 31.0f;
	dLight16 = (dLight16 - light) / width * 16.0f;
	dUOverZdX16 = dUOverZdX * 16.0f;
	dVOverZdX16 = dVOverZdX * 16.0f;
	dOneOverZdX16 = dOneOverZdX * 16.0f;
	switch (mip) {
	case 0:
		Bsp_TexSpanSub16(texture->levels[0], dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
		break;
	case 1:
		Bsp_TexSpanSub16_Mip1(texture->levels[1], dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
		break;
	case 2:
		Bsp_TexSpanSub16_Mip2(texture->levels[2], dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
		break;
	case 3:
		Bsp_TexSpanSub16_Mip3(texture->levels[3], dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
		    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
		    remainder, spancount, 0.0f, 0.0f, dLight16, light);
		break;
	}
}

extern u16 *modelp_zbufptr;
extern i32 modelp_zval, modelp_deltaz;
extern u16 modelp_width, modelp_height;
extern u32 modelp_maxsrc;

void perspectScanTrans(TerrainEdge *left, TerrainEdge *right, u16 *dest, Bitmap *texture,
	u16 *depth, i32 z, i32 dz)
{
	float light, dUOverZdX16, dVOverZdX16, dOneOverZdX16, dLight16;
	float uOverZLeft, vOverZLeft, oneOverZLeft, uOverZRight, vOverZRight;
	float oneOverZRight;
	int end, width, spancount, x, remainder;
	u32 maxsrc;

	x = (left->x + 65535) >> 16;
	end = (right->x + 65535) >> 16;
	width = end - x;
	if (width < 1)
		return;
	spancount = width >> 4;
	remainder = width & 15;
	if (!remainder) {
		remainder = 16;
		spancount--;
	}
	uOverZLeft = dUOverZdY * (left->y - originY) + aUOverZ[0];
	vOverZLeft = dVOverZdY * (left->y - originY) + aVOverZ[0];
	oneOverZLeft = dOneOverZdY * (left->y - originY) + aOneOverZ[0];
	uOverZRight = dUOverZdX * (end - 1 - originX) + uOverZLeft;
	vOverZRight = dVOverZdX * (end - 1 - originX) + vOverZLeft;
	oneOverZRight = dOneOverZdX * (end - 1 - originX) + oneOverZLeft;
	uOverZLeft += dUOverZdX * (x - originX);
	vOverZLeft += dVOverZdX * (x - originX);
	oneOverZLeft += dOneOverZdX * (x - originX);
	light = left->light * 0.00001525878;
	dLight16 = dldx * 0.00001525878 * 16.0;
	dUOverZdX16 = dUOverZdX * 16.0f;
	dVOverZdX16 = dVOverZdX * 16.0f;
	dOneOverZdX16 = dOneOverZdX * 16.0f;
	modelp_zbufptr = depth;
	modelp_zval = z;
	modelp_deltaz = dz;
	modelp_width = texture->size.width;
	modelp_height = texture->size.height;
	maxsrc = texture->size.width * texture->size.height;
	modelp_maxsrc = maxsrc;
	Model_TexSpanSub16Trans(texture->surface, dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
	    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
	    remainder, spancount, 0.0f, 0.0f, dLight16, light);
}

void perspectScanNoTrans(TerrainEdge *left, TerrainEdge *right, u16 *dest, Bitmap *texture,
	u16 *depth, i32 z, i32 dz)
{
	float light, dUOverZdX16, dVOverZdX16, dOneOverZdX16, dLight16;
	float uOverZLeft, vOverZLeft, oneOverZLeft, uOverZRight, vOverZRight;
	float oneOverZRight;
	int end, width, spancount, x, remainder;
	u32 maxsrc;

	x = (left->x + 65535) >> 16;
	end = (right->x + 65535) >> 16;
	width = end - x;
	if (width < 1)
		return;
	spancount = width >> 4;
	remainder = width & 15;
	if (!remainder) {
		remainder = 16;
		spancount--;
	}
	uOverZLeft = dUOverZdY * (left->y - originY) + aUOverZ[0];
	vOverZLeft = dVOverZdY * (left->y - originY) + aVOverZ[0];
	oneOverZLeft = dOneOverZdY * (left->y - originY) + aOneOverZ[0];
	uOverZRight = dUOverZdX * (end - 1 - originX) + uOverZLeft;
	vOverZRight = dVOverZdX * (end - 1 - originX) + vOverZLeft;
	oneOverZRight = dOneOverZdX * (end - 1 - originX) + oneOverZLeft;
	uOverZLeft += dUOverZdX * (x - originX);
	vOverZLeft += dVOverZdX * (x - originX);
	oneOverZLeft += dOneOverZdX * (x - originX);
	light = left->light * 0.00001525878;
	dLight16 = dldx * 0.00001525878 * 16.0;
	dUOverZdX16 = dUOverZdX * 16.0f;
	dVOverZdX16 = dVOverZdX * 16.0f;
	dOneOverZdX16 = dOneOverZdX * 16.0f;
	modelp_zbufptr = depth;
	modelp_zval = z;
	modelp_deltaz = dz;
	modelp_width = texture->size.width;
	modelp_height = texture->size.height;
	maxsrc = texture->size.width * texture->size.height;
	modelp_maxsrc = maxsrc;
	Model_TexSpanSub16(texture->surface, dest + x, uOverZLeft, vOverZLeft, oneOverZLeft,
	    dUOverZdX16, dVOverZdX16, dOneOverZdX16, uOverZRight, vOverZRight, oneOverZRight,
	    remainder, spancount, 0.0f, 0.0f, dLight16, light);
}

void Terrain_DrawTriPerspect(Bitmap *texture, Canvas *canvas, Canvas *depth,
	TerrainVertex *a, TerrainVertex *b, TerrainVertex *c)
{
	u16 *zbuf;
	int middleForCompare;
	float ay, la;
	int middleIsLeft;
	float za, ax;
	int topIndex, bottomForCompare;
	float oneOverdY;
	u16 *dest;
	TerrainEdge *left;
	TerrainVertex *middle;
	float zb;
	int middleIndex;
	TerrainEdge *right, topToMiddle;
	float lb;
	TerrainEdge topToBottom;
	float bx;
	TerrainVertex *top;
	float by;
	TerrainEdge middleToBottom;
	TerrainVertex *bottom;
	float oneOverdX;
	int end, height, x;

	s_fixMinLight = 0;
	s_fixMaxLight = 31 << 16;
	calcPerspGradients(a, b, c);
	if (a->pos[1] < b->pos[1]) {
		if (c->pos[1] < a->pos[1]) {
			top = c;
			middle = a;
			bottom = b;
			topIndex = 2;
			middleIndex = 0;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			topIndex = 0;
			top = a;
			if (b->pos[1] < c->pos[1]) {
				middle = b;
				bottom = c;
				middleIndex = 1;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = c;
				bottom = b;
				middleIndex = 2;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else if (c->pos[1] < b->pos[1]) {
		top = c;
		middle = b;
		bottom = a;
		topIndex = 2;
		middleIndex = 1;
		middleForCompare = 1;
		bottomForCompare = 0;
	} else {
		topIndex = 1;
		top = b;
		if (a->pos[1] < c->pos[1]) {
			middle = a;
			bottom = c;
			middleIndex = 0;
			middleForCompare = 3;
			bottomForCompare = 2;
		} else {
			middle = c;
			bottom = a;
			middleIndex = 2;
			middleForCompare = 2;
			bottomForCompare = 3;
		}
	}
	ax = a->pos[0] - c->pos[0];
	bx = b->pos[0] - c->pos[0];
	ay = a->pos[1] - c->pos[1];
	by = b->pos[1] - c->pos[1];
	if ((ax == 0.0 && ay == 0.0) || (bx == 0.0 && by == 0.0))
		return;
	oneOverdX = 1.0 / (bx * ay - ax * by);
	oneOverdY = 1.0 / (ax * by - bx * ay);
	la = a->light - c->light;
	lb = b->light - c->light;
	za = (int)((a->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	zb = (int)((b->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	dldx = (int)((lb * ay - la * by) * oneOverdX * 65536.0);
	dldy = (int)((lb * ax - la * bx) * oneOverdY * 65536.0);
	dzdx = (int)((zb * ay - za * by) * oneOverdX);
	dzdy = (int)((zb * ax - za * bx) * oneOverdY);
	dest = (u16 *)(canvas->surface + canvas->pitch * (int)top->pos[1]);
	zbuf = (u16 *)(depth->surface + depth->pitch * (int)top->pos[1]);
	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		left = &topToBottom;
		right = &topToMiddle;
		SetupEdgeLeftPerspect(&topToBottom, top, bottom, topIndex);
		SetupEdgeRightPerspect(&topToMiddle, top, middle);
		SetupEdgeRightPerspect(&middleToBottom, middle, bottom);
	} else {
		middleIsLeft = 1;
		left = &topToMiddle;
		right = &topToBottom;
		SetupEdgeRightPerspect(&topToBottom, top, bottom);
		SetupEdgeLeftPerspect(&topToMiddle, top, middle, topIndex);
		SetupEdgeLeftPerspect(&middleToBottom, middle, bottom, middleIndex);
	}
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			perspectScan(left, right, dest, texture);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			perspectScan(left, right, dest, texture);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
}

void Mipmap_DrawTriPerspect(TerMip *texture, Canvas *canvas, Canvas *depth,
	TerrainVertex *a, TerrainVertex *b, TerrainVertex *c, u8 mip)
{
	int topIndex, middleIsLeft;
	float ax;
	TerrainEdge *left, *right;
	int middleForCompare;
	TerrainEdge middleToBottom;
	int end;
	TerrainVertex *top;
	float bx;
	TerrainVertex *middle;
	u16 *zbuf;
	int height;
	float oneOverdX;
	TerrainVertex *bottom;
	float ay, la;
	TerrainEdge topToBottom;
	int middleIndex;
	float lb, zb;
	TerrainEdge topToMiddle;
	float za, by, oneOverdY;
	int bottomForCompare;
	u16 *dest;
	int x;

	s_fixMinLight = 0;
	s_fixMaxLight = 31 << 16;
	calcPerspGradients(a, b, c);
	if (a->pos[1] < b->pos[1]) {
		if (c->pos[1] < a->pos[1]) {
			top = c;
			middle = a;
			bottom = b;
			topIndex = 2;
			middleIndex = 0;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			topIndex = 0;
			top = a;
			if (b->pos[1] < c->pos[1]) {
				middle = b;
				bottom = c;
				middleIndex = 1;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = c;
				bottom = b;
				middleIndex = 2;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else if (c->pos[1] < b->pos[1]) {
		top = c;
		middle = b;
		bottom = a;
		topIndex = 2;
		middleIndex = 1;
		middleForCompare = 1;
		bottomForCompare = 0;
	} else {
		topIndex = 1;
		top = b;
		if (a->pos[1] < c->pos[1]) {
			middle = a;
			bottom = c;
			middleIndex = 0;
			middleForCompare = 3;
			bottomForCompare = 2;
		} else {
			middle = c;
			bottom = a;
			middleIndex = 2;
			middleForCompare = 2;
			bottomForCompare = 3;
		}
	}
	ax = a->pos[0] - c->pos[0];
	bx = b->pos[0] - c->pos[0];
	ay = a->pos[1] - c->pos[1];
	by = b->pos[1] - c->pos[1];
	if ((ax == 0.0 && ay == 0.0) || (bx == 0.0 && by == 0.0))
		return;
	oneOverdX = 1.0 / (bx * ay - ax * by);
	oneOverdY = 1.0 / (ax * by - bx * ay);
	la = a->light - c->light;
	lb = b->light - c->light;
	za = (int)((a->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	zb = (int)((b->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	dldx = (int)((lb * ay - la * by) * oneOverdX * 65536.0);
	dldy = (int)((lb * ax - la * bx) * oneOverdY * 65536.0);
	dzdx = (int)((zb * ay - za * by) * oneOverdX);
	dzdy = (int)((zb * ax - za * bx) * oneOverdY);
	dest = (u16 *)(canvas->surface + canvas->pitch * (int)top->pos[1]);
	zbuf = (u16 *)(depth->surface + depth->pitch * (int)top->pos[1]);
	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		left = &topToBottom;
		right = &topToMiddle;
		SetupEdgeLeftPerspect(&topToBottom, top, bottom, topIndex);
		SetupEdgeRightPerspect(&topToMiddle, top, middle);
		SetupEdgeRightPerspect(&middleToBottom, middle, bottom);
	} else {
		middleIsLeft = 1;
		left = &topToMiddle;
		right = &topToBottom;
		SetupEdgeRightPerspect(&topToBottom, top, bottom);
		SetupEdgeLeftPerspect(&topToMiddle, top, middle, topIndex);
		SetupEdgeLeftPerspect(&middleToBottom, middle, bottom, middleIndex);
	}
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			Mipmap_perspectScan(left, right, dest, texture, mip);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			Mipmap_perspectScan(left, right, dest, texture, mip);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
}

void Terrain_DrawTriPerspectTrans(Bitmap *texture, Canvas *canvas, Canvas *depth,
	TerrainVertex *a, TerrainVertex *b, TerrainVertex *c)
{
	TerrainEdge middleToBottom;
	int middleIndex;
	float ay, by;
	TerrainEdge *right, topToBottom;
	int height, topIndex;
	TerrainVertex *bottom;
	u16 *zbuf;
	int middleIsLeft, bottomForCompare;
	TerrainEdge topToMiddle;
	int x;
	float la, zb, za, lb;
	TerrainVertex *top;
	float bx, ax;
	int middleForCompare;
	float oneOverdX;
	u16 *dest;
	TerrainEdge *left;
	int end;
	TerrainVertex *middle;
	float oneOverdY;

	if ((int)a->pos[1] == canvas->clip.bottom)
		a->pos[1] += 1.0f;
	if ((int)b->pos[1] == canvas->clip.bottom)
		b->pos[1] += 1.0f;
	if ((int)c->pos[1] == canvas->clip.bottom)
		c->pos[1] += 1.0f;
	calcPerspGradients(a, b, c);
	if (a->pos[1] < b->pos[1]) {
		if (c->pos[1] < a->pos[1]) {
			top = c;
			middle = a;
			bottom = b;
			topIndex = 2;
			middleIndex = 0;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			topIndex = 0;
			top = a;
			if (b->pos[1] < c->pos[1]) {
				middle = b;
				bottom = c;
				middleIndex = 1;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = c;
				bottom = b;
				middleIndex = 2;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else if (c->pos[1] < b->pos[1]) {
		top = c;
		middle = b;
		bottom = a;
		topIndex = 2;
		middleIndex = 1;
		middleForCompare = 1;
		bottomForCompare = 0;
	} else {
		topIndex = 1;
		top = b;
		if (a->pos[1] < c->pos[1]) {
			middle = a;
			bottom = c;
			middleIndex = 0;
			middleForCompare = 3;
			bottomForCompare = 2;
		} else {
			middle = c;
			bottom = a;
			middleIndex = 2;
			middleForCompare = 2;
			bottomForCompare = 3;
		}
	}
	ax = a->pos[0] - c->pos[0];
	bx = b->pos[0] - c->pos[0];
	ay = a->pos[1] - c->pos[1];
	by = b->pos[1] - c->pos[1];
	if ((ax == 0.0f && ay == 0.0f) || (bx == 0.0f && by == 0.0f))
		return;
	oneOverdX = 1.0 / (bx * ay - ax * by);
	oneOverdY = 1.0 / (ax * by - bx * ay);
	la = a->light - c->light;
	lb = b->light - c->light;
	za = (int)((a->pos[2] - c->pos[2]) * 65536.0);
	zb = (int)((b->pos[2] - c->pos[2]) * 65536.0);
	dldx = (int)((lb * ay - la * by) * oneOverdX * 65536.0);
	dldy = (int)((lb * ax - la * bx) * oneOverdY * 65536.0);
	dzdx = (int)((zb * ay - za * by) * oneOverdX * 32.0 * 65536.0);
	dzdy = (int)((zb * ax - za * bx) * oneOverdY * 32.0 * 65536.0);
	dest = (u16 *)(canvas->surface + canvas->pitch * (int)top->pos[1]);
	zbuf = (u16 *)(depth->surface + depth->pitch * (int)top->pos[1]);
	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		left = &topToBottom;
		right = &topToMiddle;
		SetupEdgeLeftPerspect(&topToBottom, top, bottom, topIndex);
		SetupEdgeRightPerspect(&topToMiddle, top, middle);
		SetupEdgeRightPerspect(&middleToBottom, middle, bottom);
	} else {
		middleIsLeft = 1;
		left = &topToMiddle;
		right = &topToBottom;
		SetupEdgeRightPerspect(&topToBottom, top, bottom);
		SetupEdgeLeftPerspect(&topToMiddle, top, middle, topIndex);
		SetupEdgeLeftPerspect(&middleToBottom, middle, bottom, middleIndex);
	}
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			perspectScanTrans(left, right, dest, texture, zbuf + x, left->z, dzdx);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			perspectScanTrans(left, right, dest, texture, zbuf + x, left->z, dzdx);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
}

void Terrain_DrawTriPerspectNoTrans(Bitmap *texture, Canvas *canvas, Canvas *depth,
	TerrainVertex *a, TerrainVertex *b, TerrainVertex *c)
{
	TerrainEdge middleToBottom, *right, topToBottom, topToMiddle, *left;
	TerrainVertex *bottom;
	float ay, by, la, zb, za, lb, bx, ax, oneOverdX, oneOverdY;
	u16 *zbuf, *dest;
	TerrainVertex *middle, *top;
	int topIndex, middleIsLeft, height, end, middleIndex;
	int bottomForCompare, middleForCompare, x;

	if ((int)a->pos[1] == canvas->clip.bottom)
		a->pos[1] += 1.0f;
	if ((int)b->pos[1] == canvas->clip.bottom)
		b->pos[1] += 1.0f;
	if ((int)c->pos[1] == canvas->clip.bottom)
		c->pos[1] += 1.0f;
	calcPerspGradients(a, b, c);
	if (a->pos[1] < b->pos[1]) {
		if (c->pos[1] < a->pos[1]) {
			top = c;
			middle = a;
			bottom = b;
			topIndex = 2;
			middleIndex = 0;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			topIndex = 0;
			top = a;
			if (b->pos[1] < c->pos[1]) {
				middle = b;
				bottom = c;
				middleIndex = 1;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = c;
				bottom = b;
				middleIndex = 2;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else if (c->pos[1] < b->pos[1]) {
		top = c;
		middle = b;
		bottom = a;
		topIndex = 2;
		middleIndex = 1;
		middleForCompare = 1;
		bottomForCompare = 0;
	} else {
		topIndex = 1;
		top = b;
		if (a->pos[1] < c->pos[1]) {
			middle = a;
			bottom = c;
			middleIndex = 0;
			middleForCompare = 3;
			bottomForCompare = 2;
		} else {
			middle = c;
			bottom = a;
			middleIndex = 2;
			middleForCompare = 2;
			bottomForCompare = 3;
		}
	}
	ax = a->pos[0] - c->pos[0];
	bx = b->pos[0] - c->pos[0];
	ay = a->pos[1] - c->pos[1];
	by = b->pos[1] - c->pos[1];
	if ((ax == 0.0f && ay == 0.0f) || (bx == 0.0f && by == 0.0f))
		return;
	oneOverdX = 1.0 / (bx * ay - ax * by);
	oneOverdY = 1.0 / (ax * by - bx * ay);
	la = a->light - c->light;
	lb = b->light - c->light;
	za = (int)((a->pos[2] - c->pos[2]) * 65536.0);
	zb = (int)((b->pos[2] - c->pos[2]) * 65536.0);
	dldx = (int)((lb * ay - la * by) * oneOverdX * 65536.0);
	dldy = (int)((lb * ax - la * bx) * oneOverdY * 65536.0);
	dzdx = (int)((zb * ay - za * by) * oneOverdX * 32.0 * 65536.0);
	dzdy = (int)((zb * ax - za * bx) * oneOverdY * 32.0 * 65536.0);
	dest = (u16 *)(canvas->surface + canvas->pitch * (int)top->pos[1]);
	zbuf = (u16 *)(depth->surface + depth->pitch * (int)top->pos[1]);
	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		left = &topToBottom;
		right = &topToMiddle;
		SetupEdgeLeftPerspect(&topToBottom, top, bottom, topIndex);
		SetupEdgeRightPerspect(&topToMiddle, top, middle);
		SetupEdgeRightPerspect(&middleToBottom, middle, bottom);
	} else {
		middleIsLeft = 1;
		left = &topToMiddle;
		right = &topToBottom;
		SetupEdgeRightPerspect(&topToBottom, top, bottom);
		SetupEdgeLeftPerspect(&topToMiddle, top, middle, topIndex);
		SetupEdgeLeftPerspect(&middleToBottom, middle, bottom, middleIndex);
	}
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			perspectScanNoTrans(left, right, dest, texture, zbuf + x, left->z, dzdx);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		if (end > x) {
			perspectScanNoTrans(left, right, dest, texture, zbuf + x, left->z, dzdx);
		}
		EdgeStepLeftPerspect(left);
		EdgeStepRightPerspect(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
}

static void SetupEdgeLeft(TerrainEdge *edge, const TerrainVertex *top, const TerrainVertex *bottom)
{
	float x;
	float deltaX;
	float slope;

	edge->y = (int)ceil(top->pos[1]);
	edge->height = (int)(ceil(bottom->pos[1]) - edge->y);
	if (edge->height < 1)
		return;
	deltaX = bottom->pos[0] - top->pos[0];
	slope = deltaX * (1.0f / (bottom->pos[1] - top->pos[1]));
	x = (edge->y - top->pos[1]) * slope + top->pos[0];
	edge->x = (int)(x * 65536.0);
	edge->xStep = (int)(slope * 65536.0);
	edge->z = (int)(top->pos[2] * 32.0 * 65536.0 * 65536.0);
	edge->zStep = fixedMultiply(dzdx, edge->xStep) + dzdy;
	edge->light = (int)(top->light * 65536.0);
	edge->lightStep = fixedMultiply(dldx, edge->xStep) + dldy;
}

static void SetupEdgeRight(TerrainEdge *edge, const TerrainVertex *top, const TerrainVertex *bottom)
{
	float slope;
	float deltaX;
	float x;

	edge->y = (int)ceil(top->pos[1]);
	edge->height = (int)(ceil(bottom->pos[1]) - edge->y);
	if (edge->height < 1)
		return;
	deltaX = bottom->pos[0] - top->pos[0];
	slope = deltaX * (1.0f / (bottom->pos[1] - top->pos[1]));
	x = (edge->y - top->pos[1]) * slope + top->pos[0];
	edge->x = (int)(x * 65536.0);
	edge->xStep = (int)(slope * 65536.0);
	edge->light = (int)(top->light * 65536.0);
	edge->lightStep = fixedMultiply(dldx, edge->xStep) + dldy;
}

static void EdgeStepLeft(TerrainEdge *e)
{
	e->x += e->xStep;
	e->y++;
	e->height--;
	e->z += e->zStep;
	e->light += e->lightStep;
}

static void EdgeStepRight(TerrainEdge *e)
{
	e->x += e->xStep;
	e->y++;
	e->height--;
	e->light += e->lightStep;
}

typedef void TerrainColorSpan(int, int, int, int, int, int, u16 *, u8 *, int, int);
typedef void TerrainDepthSpan(u16 *, int, int, int);
extern TerrainColorSpan asm_TerrainScanline, asm_TerrainStipleOddScanline, asm_TerrainStipleEvenScanline;
extern TerrainDepthSpan asm_TerrainStipleOddFillZBuf, asm_TerrainStipleEvenFillZBuf;
extern void asm_SpriteScanline(int, int, int, int, int, int, u16 *, u8 *, int, u16 *, int);
extern int dudx, dudy, dvdx, dvdy;

static void Mipmap_DrawTri(TerMip *texture, Canvas *canvas, Canvas *depth, u8 kind,
	TerrainVertex *a, TerrainVertex *b, TerrainVertex *c, int mip)
{
	int u0, height, x, end;
	float ua, za, ub, by, oneOverdY, vb, ax;
	TerrainVertex *top, *middle;
	TerrainEdge *right;
	float zb, bx;
	TerrainEdge topToMiddle;
	int bottomForCompare;
	float va, lb;
	int middleIsLeft;
	TerrainEdge *left;
	u16 *zbuf;
	float ay, oneOverdX;
	int dy, parity;
	TerrainEdge middleToBottom;
	int dx, y0, u, size, row;
	u16 *dest;
	int phase, middleForCompare;
	float la;
	int v, v0, x0;
	TerrainVertex *bottom;
	TerrainEdge topToBottom;

	size = 128 >> mip;
	if (a->pos[1] < b->pos[1]) {
		if (c->pos[1] < a->pos[1]) {
			top = c;
			middle = a;
			bottom = b;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			top = a;
			if (b->pos[1] < c->pos[1]) {
				middle = b;
				bottom = c;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = c;
				bottom = b;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else if (c->pos[1] < b->pos[1]) {
		top = c;
		middle = b;
		bottom = a;
		middleForCompare = 1;
		bottomForCompare = 0;
	} else {
		top = b;
		if (a->pos[1] < c->pos[1]) {
			middle = a;
			bottom = c;
			middleForCompare = 3;
			bottomForCompare = 2;
		} else {
			middle = c;
			bottom = a;
			middleForCompare = 2;
			bottomForCompare = 3;
		}
	}
	ax = a->pos[0] - c->pos[0];
	bx = b->pos[0] - c->pos[0];
	ay = a->pos[1] - c->pos[1];
	by = b->pos[1] - c->pos[1];
	if ((ax == 0.0 && ay == 0.0) || (bx == 0.0 && by == 0.0))
		return;
	oneOverdX = 1.0 / (bx * ay - ax * by);
	oneOverdY = 1.0 / (ax * by - bx * ay);
	la = a->light - c->light;
	lb = b->light - c->light;
	ua = a->u - c->u;
	ub = b->u - c->u;
	va = a->v - c->v;
	vb = b->v - c->v;
	za = (int)((a->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	zb = (int)((b->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	dudx = (int)((ub * ay - ua * by) * oneOverdX * 65536.0);
	dudy = (int)((ub * ax - ua * bx) * oneOverdY * 65536.0);
	dvdx = (int)((vb * ay - va * by) * oneOverdX * 65536.0);
	dvdy = (int)((vb * ax - va * bx) * oneOverdY * 65536.0);
	dldx = (int)((lb * ay - la * by) * oneOverdX * 65536.0);
	dldy = (int)((lb * ax - la * bx) * oneOverdY * 65536.0);
	dzdx = (int)((zb * ay - za * by) * oneOverdX);
	dzdy = (int)((zb * ax - za * bx) * oneOverdY);
	row = (int)top->pos[1];
	x0 = (int)(a->pos[0] * 65536.0);
	y0 = (int)(a->pos[1] * 65536.0);
	u0 = (int)(a->u * 65536.0);
	v0 = (int)(a->v * 65536.0);
	dest = (u16 *)(canvas->surface + canvas->pitch * row);
	zbuf = (u16 *)(depth->surface + depth->pitch * row);
	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		left = &topToBottom;
		right = &topToMiddle;
		SetupEdgeLeft(&topToBottom, top, bottom);
		SetupEdgeRight(&topToMiddle, top, middle);
		SetupEdgeRight(&middleToBottom, middle, bottom);
	} else {
		middleIsLeft = 1;
		left = &topToMiddle;
		right = &topToBottom;
		SetupEdgeRight(&topToBottom, top, bottom);
		SetupEdgeLeft(&topToMiddle, top, middle);
		SetupEdgeLeft(&middleToBottom, middle, bottom);
	}
	if (kind == TERPOLY_SOLID)
		goto plain;
	if (kind == TERPOLY_BEHINDWATER) {
		phase = 0;
		goto stippled;
	}
	if (kind == TERPOLY_WATER) {
		if (g_terrain_transwater) {
			phase = 1;
			goto stippled;
		}
	} else if (kind == TERPOLY_SPRITE)
		return;
plain:
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= size << 16 && v <= size << 16 && end > x) {
			asm_TerrainScanline(v, u, dvdx, dudx, end - x, size, dest + x,
			    texture->levels[mip] + (v >> 16) * size + (u >> 16), left->light, dldx << 3);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= size << 16 && v <= size << 16 && end > x) {
			asm_TerrainScanline(v, u, dvdx, dudx, end - x, size, dest + x,
			    texture->levels[mip] + (v >> 16) * size + (u >> 16), left->light, dldx << 3);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	return;

stippled:
	row = (row + phase) & 1;
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= size << 16 && v <= size << 16 && end > x) {
			parity = row + x;
			if (parity & 1) {
				asm_TerrainStipleOddScanline(v, u, dvdx, dudx, end - x, size, dest + x,
				    texture->levels[mip] + (v >> 16) * size + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleOddFillZBuf(zbuf + x, left->z, dzdx, end - x);
			} else {
				asm_TerrainStipleEvenScanline(v, u, dvdx, dudx, end - x, size, dest + x,
				    texture->levels[mip] + (v >> 16) * size + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleEvenFillZBuf(zbuf + x, left->z, dzdx, end - x);
			}
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
		row ^= 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= size << 16 && v <= size << 16 && end > x) {
			parity = row + x;
			if (parity & 1) {
				asm_TerrainStipleOddScanline(v, u, dvdx, dudx, end - x, size, dest + x,
				    texture->levels[mip] + (v >> 16) * size + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleOddFillZBuf(zbuf + x, left->z, dzdx, end - x);
			} else {
				asm_TerrainStipleEvenScanline(v, u, dvdx, dudx, end - x, size, dest + x,
				    texture->levels[mip] + (v >> 16) * size + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleEvenFillZBuf(zbuf + x, left->z, dzdx, end - x);
			}
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
		row ^= 1;
	}
}

static void Terrain_DrawTri(Bitmap *texture, Canvas *canvas, Canvas *depth, u8 kind,
	TerrainVertex *a, TerrainVertex *b, TerrainVertex *c)
{
	float ax;
	TerrainEdge topToMiddle;
	float ua, lb;
	int height, middleForCompare, y0, row;
	float zb;
	int middleIsLeft, x, u0;
	float va;
	TerrainVertex *bottom;
	u16 *dest;
	TerrainEdge topToBottom;
	int end, v0;
	float la, ay, za, by;
	TerrainEdge *right;
	float ub;
	int phase;
	TerrainEdge *left;
	int u;
	TerrainVertex *middle;
	float oneOverdY, oneOverdX;
	TerrainVertex *top;
	float bx;
	int bottomForCompare, x0, dx;
	float vb;
	int dy, v;
	u16 *zbuf;
	int parity;
	TerrainEdge middleToBottom;

	if (a->pos[1] < b->pos[1]) {
		if (c->pos[1] < a->pos[1]) {
			top = c;
			middle = a;
			bottom = b;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			top = a;
			if (b->pos[1] < c->pos[1]) {
				middle = b;
				bottom = c;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = c;
				bottom = b;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else if (c->pos[1] < b->pos[1]) {
		top = c;
		middle = b;
		bottom = a;
		middleForCompare = 1;
		bottomForCompare = 0;
	} else {
		top = b;
		if (a->pos[1] < c->pos[1]) {
			middle = a;
			bottom = c;
			middleForCompare = 3;
			bottomForCompare = 2;
		} else {
			middle = c;
			bottom = a;
			middleForCompare = 2;
			bottomForCompare = 3;
		}
	}
	ax = a->pos[0] - c->pos[0];
	bx = b->pos[0] - c->pos[0];
	ay = a->pos[1] - c->pos[1];
	by = b->pos[1] - c->pos[1];
	if ((ax == 0.0 && ay == 0.0) || (bx == 0.0 && by == 0.0))
		return;
	oneOverdX = 1.0 / (bx * ay - ax * by);
	oneOverdY = 1.0 / (ax * by - bx * ay);
	la = a->light - c->light;
	lb = b->light - c->light;
	ua = a->u - c->u;
	ub = b->u - c->u;
	va = a->v - c->v;
	vb = b->v - c->v;
	za = (int)((a->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	zb = (int)((b->pos[2] - c->pos[2]) * 32.0 * 65536.0 * 65536.0);
	dudx = (int)((ub * ay - ua * by) * oneOverdX * 65536.0);
	dudy = (int)((ub * ax - ua * bx) * oneOverdY * 65536.0);
	dvdx = (int)((vb * ay - va * by) * oneOverdX * 65536.0);
	dvdy = (int)((vb * ax - va * bx) * oneOverdY * 65536.0);
	dldx = (int)((lb * ay - la * by) * oneOverdX * 65536.0);
	dldy = (int)((lb * ax - la * bx) * oneOverdY * 65536.0);
	dzdx = (int)((zb * ay - za * by) * oneOverdX);
	dzdy = (int)((zb * ax - za * bx) * oneOverdY);
	row = (int)top->pos[1];
	x0 = (int)(a->pos[0] * 65536.0);
	y0 = (int)(a->pos[1] * 65536.0);
	u0 = (int)(a->u * 65536.0);
	v0 = (int)(a->v * 65536.0);
	dest = (u16 *)(canvas->surface + canvas->pitch * row);
	zbuf = (u16 *)(depth->surface + depth->pitch * row);
	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		left = &topToBottom;
		right = &topToMiddle;
		SetupEdgeLeft(&topToBottom, top, bottom);
		SetupEdgeRight(&topToMiddle, top, middle);
		SetupEdgeRight(&middleToBottom, middle, bottom);
	} else {
		middleIsLeft = 1;
		left = &topToMiddle;
		right = &topToBottom;
		SetupEdgeRight(&topToBottom, top, bottom);
		SetupEdgeLeft(&topToMiddle, top, middle);
		SetupEdgeLeft(&middleToBottom, middle, bottom);
	}
	if (kind == TERPOLY_SOLID)
		goto plain;
	if (kind == TERPOLY_BEHINDWATER) {
		phase = 0;
		goto stippled;
	}
	if (kind == TERPOLY_WATER) {
		if (g_terrain_transwater) {
			phase = 1;
			goto stippled;
		}
	} else if (kind == TERPOLY_SPRITE)
		goto sprite;
plain:
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= texture->size.width << 16 && v <= texture->size.height << 16 && end > x) {
			asm_TerrainScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
			    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light, dldx << 3);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= texture->size.width << 16 && v <= texture->size.height << 16 && end > x) {
			asm_TerrainScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
			    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light, dldx << 3);
			asm_TerrainFillZBuf(zbuf + x, left->z, dzdx, end - x);
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	return;

sprite:
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= texture->size.width << 16 && v <= texture->size.height << 16 && end > x) {
			asm_SpriteScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
			    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light >> 16,
			    zbuf + x, left->z >> 16);
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= texture->size.width << 16 && v <= texture->size.height << 16 && end > x) {
			asm_SpriteScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
			    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light >> 16,
			    zbuf + x, left->z >> 16);
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
	}
	return;

stippled:
	row = (row + phase) & 1;
	height = topToMiddle.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= texture->size.width << 16 && v <= texture->size.height << 16 && end > x) {
			parity = row + x;
			if (parity & 1) {
				asm_TerrainStipleOddScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
				    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleOddFillZBuf(zbuf + x, left->z, dzdx, end - x);
			} else {
				asm_TerrainStipleEvenScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
				    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleEvenFillZBuf(zbuf + x, left->z, dzdx, end - x);
			}
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
		row ^= 1;
	}
	if (middleIsLeft) {
		left = &middleToBottom;
		right = &topToBottom;
	} else {
		left = &topToBottom;
		right = &middleToBottom;
	}
	height = middleToBottom.height;
	while (height--) {
		x = (left->x + 65535) >> 16;
		end = (right->x + 65535) >> 16;
		dx = (x << 16) - x0;
		dy = (left->y << 16) - y0;
		u = u0 + fixedMultiply(dx, dudx) + fixedMultiply(dy, dudy);
		v = v0 + fixedMultiply(dx, dvdx) + fixedMultiply(dy, dvdy);
		if (u >= 0 && v >= 0 && u <= texture->size.width << 16 && v <= texture->size.height << 16 && end > x) {
			parity = row + x;
			if (parity & 1) {
				asm_TerrainStipleOddScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
				    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleOddFillZBuf(zbuf + x, left->z, dzdx, end - x);
			} else {
				asm_TerrainStipleEvenScanline(v, u, dvdx, dudx, end - x, texture->size.width, dest + x,
				    texture->surface + (v >> 16) * texture->size.width + (u >> 16), left->light, dldx << 3);
				asm_TerrainStipleEvenFillZBuf(zbuf + x, left->z, dzdx, end - x);
			}
		}
		EdgeStepLeft(left);
		EdgeStepRight(right);
		dest += canvas->pitch >> 1;
		zbuf += depth->pitch >> 1;
		row ^= 1;
	}
}

void TPoly_AddSpriteItem(u32 kind, GraphObj *object, Part *part, PartPoly *face, const vec3_t center,
	PolyVert *verts, Bitmap *bitmap, CardTexture *texture, u32 flags, u32 shade, u32 skip)
{
	int i, j;
	SpriteItem *sprite;

	if (s_iNumSprites >= MAX_SPRITEITEMS)
		return;
	sprite = &s_SpriteList[s_iNumSprites++];
	sprite->kind = kind;
	switch (sprite->kind) {
	case SPRITEITEM_TREE:
		VectorCopy(center, sprite->pos);
		sprite->object = object;
		sprite->face = face;
		sprite->part = part;
		break;
	case SPRITEITEM_POLY:
		VectorCopy(center, sprite->pos);
		sprite->object = object;
		sprite->face = face;
		sprite->part = part;
		for (i = 0; i < 4; i++)
			for (j = 0; j < 5; j++)
				sprite->verts[i].v[j] = verts[i].v[j];
		sprite->bitmap = bitmap;
		sprite->texture = texture;
		sprite->flags = flags;
		sprite->shade = shade;
		sprite->skip = skip;
		break;
	case SPRITEITEM_PART:
		VectorCopy(center, sprite->pos);
		sprite->object = object;
		sprite->face = face;
		sprite->part = part;
		for (i = 0; i < 4; i++)
			for (j = 0; j < 5; j++)
				sprite->verts[i].v[j] = verts[i].v[j];
		sprite->bitmap = bitmap;
		sprite->texture = texture;
		sprite->flags = flags;
		sprite->shade = shade;
		sprite->skip = skip;
		break;
	default:
		s_iNumSprites--;
	}
}

static int tpolySpriteCompare(const int *ai, const int *bi)
{
	const SpriteItem *a = &s_SpriteList[*ai], *b = &s_SpriteList[*bi];

	if (a->kind > b->kind)
		return -1;
	if (a->kind < b->kind)
		return 1;
	if (a->pos[2] > b->pos[2])
		return -1;
	if (a->pos[2] < b->pos[2])
		return 1;
	return 0;
}

extern void clipDrawPolyPerspec(PolyVert *input, int count, Bitmap *bmp, Camera *camera, int flags, unsigned char shade,
	unsigned char skip, int option, CardTexture *texture, Model *light);

void TPoly_DrawSpriteItems(Camera *camera)
{
	SpriteItem *sprite;
	PolyVert corners[2];
	TerrainList projected;
	int i, width, height;
	CardTexture *texture;

	for (i = 0; i < s_iNumSprites; i++)
		s_iSpriteSort[i] = i;
	qsort(s_iSpriteSort, s_iNumSprites, sizeof(int), (SortCompare)tpolySpriteCompare);
	for (i = 0; i < s_iNumSprites; i++) {
		sprite = &s_SpriteList[s_iSpriteSort[i]];
		if (sprite->kind == SPRITEITEM_TREE) {
			width = sprite->part->corners[0][sprite->face->firstCorner].u;
			height = sprite->part->corners[0][sprite->face->firstCorner].v;
			corners[0].v[0] = sprite->pos[0] - ((width >> 1) << g_modtexmip);
			corners[0].v[1] = sprite->pos[1] + ((height >> 1) << g_modtexmip);
			corners[0].v[2] = sprite->pos[2];
			corners[1].v[0] = sprite->pos[0] + ((width >> 1) << g_modtexmip);
			corners[1].v[1] = sprite->pos[1] - ((height >> 1) << g_modtexmip);
			corners[1].v[2] = sprite->pos[2];
			projected.count = 2;
			Camera_ProjectVert3(camera, corners[0].v, projected.verts[0].pos);
			Camera_ProjectVert3(camera, corners[1].v, projected.verts[1].pos);
			projected.verts[0].light = -sprite->object->ambient;
			projected.verts[1].pos[0] -= projected.verts[0].pos[0];
			projected.verts[1].pos[1] -= projected.verts[0].pos[1];
			Card_DrawTreeSprite(sprite->part->cardTextures[sprite->face->texture], NULL, NULL,
			    (int)projected.verts[0].pos[0], (int)projected.verts[0].pos[1],
			    (int)projected.verts[1].pos[0], (int)projected.verts[1].pos[1],
			    (u8)projected.verts[0].light, projected.verts[0].pos[2]);
		} else if (sprite->kind == SPRITEITEM_PART) {
			Card_NewModelDraw(1);
			texture = sprite->part->cardTextures[sprite->face->texture];
			if (sprite->part->flags & PARTF_PERSPECTIVE)
				clipDrawPolyPerspec(sprite->verts, 4, sprite->bitmap, camera, POLYF_MASKED,
				    sprite->shade, CLIPF_FAR, 4, texture, NULL);
			else
				clipDrawPoly(sprite->verts, 4, sprite->bitmap, camera, POLYF_MASKED | POLYF_DOUBLESIDED,
				    (u8)sprite->shade, CLIPF_FAR, texture, NULL);
		} else if (sprite->kind == SPRITEITEM_POLY) {
			Card_NewModelDraw(1);
			texture = sprite->part->cardTextures[sprite->face->texture];
			clipDrawPoly(sprite->verts, 4, sprite->bitmap, camera, POLYF_MASKED, (u8)sprite->shade,
			    CLIPF_FAR, texture, NULL);
		}
	}
	s_iNumSprites = 0;
}
