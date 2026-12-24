#include <stddef.h>
#include "d6types.h"
#include "graphobj.h"
#include "poly.h"
#include "terrain.h"
#include "bitmap.h"
#include "canvas.h"
#include "rect.h"
#include "mathlib.h"
#include "rgb.h"
#include "fixed.h"
#include "d6glob.h"
#include "tpoly2.h"
#include "mpoly.h"

typedef struct {
	int quotient;
	int remainder;
} adivtab_t;

static adivtab_t divTable[32 * 32] = {
#include "adivtab.h"
};

extern int right_height, right_num, right_den, right_xStep, right_x, right_errorTerm;

int gTargetId, gTarObjHiLite;
GraphObj *gCurGraphObj;
void (*chunkPtr)(void) = 0;
extern u8 lightTable, *bmpSurf, *destPtr, *zbufPtr, *srcPtr;
extern int dudx, dudy, dvdx, dvdy, dzdx, dzdy;
extern int bmpWidth, destRowBytes, zbufRowBytes, chunkHeight;
extern int left_height, left_x, left_xStep, left_num, left_den, left_errorTerm;
extern int left_u, left_v, left_z, left_uStep, left_vStep, left_zStep;
extern int xintSteps, uvintSteps;
extern u32 xfracSteps, uvfracSteps, fracVal;

static void SetupEdgeLeft(const RasterPoint *p, const RasterUV *uv, int top, int bottom);
static void SetupEdgeRight(const RasterPoint *p, int top, int bottom);

void drawTriPerspec(const vec3_t *p, const RasterUV *uv, Bitmap *texture,
					Canvas *canvas, Canvas *depth, u8 light, int unused, int flags)
{
	TerrainVertex verts[3];
	ModelPoly poly;
	TPoint cache;
	u16 zbuf_mval;

	cache.pos[0] = 0.0f;
	cache.pos[1] = 0.0f;
	cache.pos[2] = 0.0f;
	cache.mask = 0;
	cache.projected = 1;

	VectorCopy(p[0], verts[0].pos);
	verts[0].light = light;
	verts[0].u = uv[0].u;
	verts[0].v = uv[0].v;
	verts[0].cache = &cache;

	VectorCopy(p[1], verts[1].pos);
	verts[1].light = light;
	verts[1].u = uv[1].u;
	verts[1].v = uv[1].v;
	verts[1].cache = &cache;

	VectorCopy(p[2], verts[2].pos);
	verts[2].light = light;
	verts[2].u = uv[2].u;
	verts[2].v = uv[2].v;
	verts[2].cache = &cache;

	poly.texture = texture;
	poly.verts = verts;
	poly.count = 3;
	poly.kind = 0;
	poly.depth = 0.0f;
	gPal16 = texture->palette;

	zbuf_mval = *gTerrainZBufAdr;
	Model_DrawPolyPerspect(&poly, canvas, depth, flags);
	if (gCurGraphObj && zbuf_mval < *gTerrainZBufAdr)
		gTargetId = gCurGraphObj->objID;
}

void drawTri(const RasterPoint *p, const RasterUV *uv, Bitmap *texture,
			 Canvas *canvas, Canvas *depth, u8 light, u8 twosided)
{
	u16 zbuf_mval;
	int ua, bottom, by, ax, middleIsLeft, ub, va, za, bottomForCompare, top, ay, middle, vb, zb, bx, middleForCompare;
	float inv_x, inv_y, area;

	if (p[0][1] < p[1][1]) {
		if (p[2][1] < p[0][1]) {
			top = 2;
			middle = 0;
			bottom = 1;
			middleForCompare = 0;
			bottomForCompare = 1;
		} else {
			top = 0;
			if (p[1][1] < p[2][1]) {
				middle = 1;
				bottom = 2;
				middleForCompare = 1;
				bottomForCompare = 2;
			} else {
				middle = 2;
				bottom = 1;
				middleForCompare = 2;
				bottomForCompare = 1;
			}
		}
	} else {
		if (p[2][1] < p[1][1]) {
			top = 2;
			middle = 1;
			bottom = 0;
			middleForCompare = 1;
			bottomForCompare = 0;
		} else {
			top = 1;
			if (p[0][1] < p[2][1]) {
				middle = 0;
				bottom = 2;
				middleForCompare = 3;
				bottomForCompare = 2;
			} else {
				middle = 2;
				bottom = 0;
				middleForCompare = 2;
				bottomForCompare = 3;
			}
		}
	}

	ax = p[0][0] - p[2][0];
	bx = p[1][0] - p[2][0];
	ay = p[0][1] - p[2][1];
	by = p[1][1] - p[2][1];
	area = ax * by - bx * ay;
	if (area <= 0.0) {
		if (!twosided)
			return;
		middleForCompare ^= bottomForCompare;
		bottomForCompare ^= middleForCompare;
		middleForCompare ^= bottomForCompare;
	}

	lightTable = light;
	inv_x = 1.0 / (bx * ay - ax * by);
	inv_y = 1.0 / area;
	ua = uv[0].u - uv[2].u;
	ub = uv[1].u - uv[2].u;
	va = uv[0].v - uv[2].v;
	vb = uv[1].v - uv[2].v;
	za = p[0][2] - p[2][2];
	zb = p[1][2] - p[2][2];
	dudx = (ub * ay - ua * by) * inv_x * 65536.0;
	dudy = (ub * ax - ua * bx) * inv_y * 65536.0;
	dvdx = (vb * ay - va * by) * inv_x * 65536.0;
	dvdy = (vb * ax - va * bx) * inv_y * 65536.0;
	dzdx = ((float)zb * ay - (float)za * by) * inv_x * 65536.0;
	dzdy = ((float)zb * ax - (float)za * bx) * inv_y * 65536.0;

	zbuf_mval = *gTerrainZBufAdr;
	gPal16 = texture->palette;
	bmpSurf = texture->surface;
	bmpWidth = texture->size.width;
	destPtr = canvas->surface + canvas->pitch * p[top][1];
	zbufPtr = depth->surface + depth->pitch * p[top][1];

	if (bottomForCompare > middleForCompare) {
		middleIsLeft = 0;
		SetupEdgeLeft(p, uv, top, bottom);
		SetupEdgeRight(p, top, middle);
		chunkHeight = right_height;
	} else {
		middleIsLeft = 1;
		SetupEdgeRight(p, top, bottom);
		SetupEdgeLeft(p, uv, top, middle);
		chunkHeight = left_height;
	}

	destRowBytes = canvas->pitch;
	zbufRowBytes = depth->pitch;
	xintSteps = bmpWidth * (dvdx >> 16) + (dudx >> 16);
	xfracSteps = (dudx << 16) | ((dvdx & 0xffff) >> 1);
	uvintSteps = bmpWidth * (left_vStep >> 16) + (left_uStep >> 16);
	uvfracSteps = (left_uStep << 16) | ((left_vStep & 0xffff) >> 1);
	srcPtr = bmpSurf + bmpWidth * (left_v >> 16) + (left_u >> 16);
	fracVal = (left_u << 16) | ((left_v & 0xffff) >> 1);
	chunkPtr();

	if (middleIsLeft) {
		SetupEdgeLeft(p, uv, middle, bottom);
		chunkHeight = left_height;
		uvintSteps = bmpWidth * (left_vStep >> 16) + (left_uStep >> 16);
		uvfracSteps = (left_uStep << 16) | ((left_vStep & 0xffff) >> 1);
		srcPtr = bmpSurf + bmpWidth * (left_v >> 16) + (left_u >> 16);
		fracVal = (left_u << 16) | ((left_v & 0xffff) >> 1);
	} else {
		SetupEdgeRight(p, middle, bottom);
		chunkHeight = right_height;
	}
	chunkPtr();

	if (gCurGraphObj && zbuf_mval < *gTerrainZBufAdr)
		gTargetId = gCurGraphObj->objID;
}

static void FloorDivMod(int num, int den, int *floor, int *mod)
{
	adivtab_t *ptemp;

	if (((num <= 16) && (num >= -15)) && ((den <= 16) && (den >= -15))) {
		ptemp = &divTable[((num + 15) << 5) + (den + 15)];
		*floor = ptemp->quotient;
		*mod = ptemp->remainder;
	} else if (num >= 0) {
		*floor = num / den;
		*mod = num % den;
	} else {
		*floor = -((-num) / den);
		*mod = (-num) % den;
		if (*mod) {
			(*floor)--;
			*mod = den - *mod;
		}
	}
}

static void SetupEdgeLeft(const RasterPoint *p, const RasterUV *uv, int top, int bottom)
{
	int width;

	left_height = p[bottom][1] - p[top][1];
	width = p[bottom][0] - p[top][0];
	if (left_height) {
		FloorDivMod(width, left_height, &left_xStep, &left_num);
		left_den = left_height;
		left_x = p[top][0];
		left_errorTerm = left_height - 1;
		left_u = (uv[top].u << 16) + 0x8000;
		left_v = (uv[top].v << 16) + 0x8000;
		left_z = p[top][2] << 16;
		left_uStep = fixedMultiply(dudx, left_xStep << 16) + dudy;
		left_vStep = fixedMultiply(dvdx, left_xStep << 16) + dvdy;
		left_zStep = dzdx * left_xStep + dzdy;
	}
}

static void SetupEdgeRight(const RasterPoint *p, int top, int bottom)
{
	int width;

	right_height = p[bottom][1] - p[top][1];
	width = p[bottom][0] - p[top][0];
	if (right_height) {
		FloorDivMod(width, right_height, &right_xStep, &right_num);
		right_den = right_height;
		right_x = p[top][0];
		right_errorTerm = right_height - 1;
	}
}

void Model_InitPolyGlobals(void)
{
}

void Model_FreePolyGlobals(void)
{
}

void Model_Poly(int count, TerrainVertex *vertices, Bitmap *bmp, Canvas *canvas, int *depth, int shade)
{
}
