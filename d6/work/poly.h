#ifndef WW_POLY_H
#define WW_POLY_H

#include "d6types.h"
#include "mathlib.h"
#include "bitmap.h"
#include "rect.h"

#define POLYF_GROUP (0x1f)
#define POLYF_TL50 (0x20)
#define POLYF_MASKED (0x40)
#define POLYF_DOUBLESIDED (0x80)

#define DRAWMODE_MASKED (0)
#define DRAWMODE_TL75 (1)
#define DRAWMODE_TL50 (2)
#define DRAWMODE_TL25 (3)
#define DRAWMODE_ALPHA (4)
#define DRAWMODE_TRANSLUCENT (5)

struct PolyPoint {
	vec3_t xyz;
	float light;
	int marker;
};

struct PolyVert {
	float v[5];
};

typedef int RasterPoint[3];

struct RasterUV {
	i16 u;
	i16 v;
};

int Polygon_Draw(Point *points, int count, int color, int dx, int dy, Bitmap *bmp);

#endif
