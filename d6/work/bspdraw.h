#ifndef WW_BSPDRAW_H
#define WW_BSPDRAW_H

#include "d6types.h"
#include "poly.h"
#include "terrain.h"

#define BACKFACE_EPSILON (0.01)
#define MAX_POLY_VERTS (32)
#define MAX_BSPTERPOLYS (1024)
#define MAX_WATERPOLYS (128)
#define MAX_CARDWATERPOLYS (512)

#define LIQUID_NONE (0)
#define LIQUID_WATER (1)
#define LIQUID_LAVA (2)

struct BSPPoly {
	int numverts;
	PolyPoint verts[MAX_POLY_VERTS];
};

struct CardWaterPoly {
	BSPPoly polygon;
	vec2_t uv[MAX_POLY_VERTS];
	int type;
	int alpha;
};

struct TerLeaf {
	TileBounds bounds;
	int area;
};

struct WaterPoly {
	BSPPoly polygon;
	dface_t *face;
	dplane_t *plane;
	int mip;
	int key;
	int facenum;
};

#define MAX_SPANS (8192)
#define MAX_EDGES (8192)
#define MAX_SURFS (4096)
#define MAX_SCREEN_HEIGHT (480)
#define ZISCALE (32.0 * 0x10000 * 0x10000 / BSP_SCALE)

struct span_t {
	span_t *pnext;
	int x;
	int y;
	int count;
	float light;
	float lightstep;
};

struct edge_t {
	int x;
	int xstep;
	int leading;
	float light;
	float lightstep;
	surf_t *psurf;
	edge_t *pnext;
	edge_t *pprev;
	edge_t *pnextremove;
};

struct surf_t {
	surf_t *pnext;
	surf_t *pprev;
	span_t *spans;
	span_t *newspans;
	dmodel_t *model;
	int visxstart;
	int key;
	int state;
	int unused;
	int leadx;
	float leadlight;
	float zinv00;
	float zinvstepx;
	float zinvstepy;
	u32 izistep;
	i16 texinfo;
	u16 entity;
	int mip;
	int facenum;
};

#endif
