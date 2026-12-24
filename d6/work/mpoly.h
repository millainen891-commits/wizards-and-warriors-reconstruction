#ifndef WW_MPOLY_H
#define WW_MPOLY_H

#include "d6types.h"
#include "bitmap.h"
#include "canvas.h"
#include "mathlib.h"
#include "poly.h"

extern int gTargetId;
extern GraphObj *gCurGraphObj;
extern void (*chunkPtr)(void);

void drawTriPerspec(const vec3_t *p, const RasterUV *uv, Bitmap *texture, Canvas *canvas, Canvas *depth, u8
	light, int unused, int flags);
void drawTri(const RasterPoint *p, const RasterUV *uv, Bitmap *texture, Canvas *canvas, Canvas *depth, u8
	light, u8 twosided);
void Model_InitPolyGlobals(void);

#endif
