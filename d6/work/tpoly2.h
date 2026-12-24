#ifndef WW_TPOLY2_H
#define WW_TPOLY2_H

#include "d6types.h"
#include "bitmap.h"
#include "canvas.h"
#include "mathlib.h"
#include "terrain.h"

#define SPRITEITEM_POLY (0)
#define SPRITEITEM_PART (1)
#define SPRITEITEM_TREE (2)

void Terrain_AddPoly(Bitmap *texture, TerMip *mip_source, const TerrainList *list, int kind, float depth, u8
	skip_fade, int mip, CardTexture *cardTexture);
void Terrain_DrawSortedPolys(Canvas *canvas, Canvas *depth);
void Terrain_NewerPoly(TerrainPoly *p, Canvas *canvas, Canvas *depth);
void Model_DrawPolyPerspect(ModelPoly *poly, Canvas *canvas, Canvas *depth, int flags);
void TPoly_AddSpriteItem(u32 kind, GraphObj *object, Part *part, PartPoly *face, const vec3_t center, PolyVert
	*verts, Bitmap *bitmap, CardTexture *texture, u32 flags, u32 shade, u32 skip);
void TPoly_DrawSpriteItems(Camera *camera);

#endif
