#ifndef WW_TERRAIN_H
#define WW_TERRAIN_H

#include "d6types.h"
#include "mathlib.h"
#include "bitmap.h"
#include "bspfile.h"
#include <stddef.h>

#define TILE_SHIFT (10)
#define TILE_SIZE (1024)

#define TILE_NE (0x01)
#define TILE_NW (0x02)
#define TILE_SW (0x04)
#define TILE_SE (0x08)
#define TILE_BLOCK (0x0f)
#define TILE_WALL_E (0x10)
#define TILE_WALL_N (0x20)
#define TILE_WALL_W (0x40)
#define TILE_WALL_S (0x80)
#define TILE_WALLS (0xf0)

#define TLIGHT_SW (0)
#define TLIGHT_NW (1)
#define TLIGHT_SE (2)
#define TLIGHT_NE (4)
#define NUM_TILELIGHTS (6)

#define WALLSTYLE_FOREST (1)
#define WALLSTYLE_CASTLE (2)
#define WALLSTYLE_MASK (0x03)
#define TILE_INSIGHT (0x80)

#define TERMIP_SIZE (128)
#define ACRE_SIZE (32)
#define TPOINT_SPAN (32)
#define MAX_TERRAIN_TEXTURES (1024)
#define MAX_WALL_IMAGES (7)
#define MAX_WATER_TABLES (7)
#define MAX_POST_OBJS (512)

#define BOUND_X0 (0)
#define BOUND_Z0 (1)
#define BOUND_X1 (2)
#define BOUND_Z1 (3)

#define FIRST_TILEDIR (801)
#define MAX_TILE_PALETTES (8)
#define TILEPAL_FORWAL (6)
#define TILEPAL_CASWAL (7)

#define WALL_FORWAL (0)
#define WALL_FORCAN (4)
#define WALL_CASWAL (5)
#define WALL_CASCAN (6)

#define WATERSIDE_BELOW (0)
#define WATERSIDE_ABOVE (1)
#define WATERSIDE_BOTH (2)

#define TERPOLY_SOLID (0)
#define TERPOLY_SPRITE (1)
#define TERPOLY_TREE (2)
#define TERPOLY_WALL (3)
#define TERPOLY_WATER (4)
#define TERPOLY_BEHINDWATER (5)

struct TileBounds {
	int x0;
	int z0;
	int x1;
	int z1;
};

struct Terrain {
	int width;
	int height;
	Tile *tiles;
	u8 unk_000C[4];
	TerMip **mips;
	int mipCount;
	u8 *textureRotations;
	u8 *textureSources;
	BSPFile **bsps;
	int nBsps;
	Bitmap *baseBitmap;
	Bitmap *images[MAX_WALL_IMAGES];
	dplane_t (*planes)[2];
	GraphObj **objects;
};

struct Tile {
	u16 texture;
	i16 height;
	i16 wallHeight;
	u8 light[NUM_TILELIGHTS][3];
	u8 water;
	u8 wallStyle;
	u8 flags;
	u8 hasTexture;
};

struct TerrainPoly {
	Bitmap *texture;
	TerrainVertex *verts;
	u8 count;
	u8 kind;
	float depth;
	TerMip *mip_source;
	u8 mip;
	CardTexture *cardTexture;
};

struct ModelPoly {
	Bitmap *texture;
	TerrainVertex *verts;
	u8 count;
	u8 kind;
	float depth;
};

struct TerrainVertex {
	vec3_t pos;
	float light;
	float u;
	float v;
	vec3_t color;
	TPoint *cache;
};

struct TPoint {
	vec3_t pos;
	u8 mask;
	u8 projected;
};

struct WaterTable {
	int base;
	int amplitude;
	float speedX;
	float speedZ;
};

struct TerMip {
	int width;
	int height;
	u8 *levels[MIPLEVELS];
	Pal16 *palette;
	u32 unk_001C;
	WorldSlot *slot;
};

#define MAX_LISTVERTS (24)

typedef struct {
	int count;
	TerrainVertex verts[MAX_LISTVERTS];
} TerrainList;

extern int gNumPostObjs;
extern int g_terrain_transwater;
extern int bspListN;
extern int g_tlightadj;
extern int bspBounds[MAX_TERRAIN_BSPS][4];
extern GraphObj *gPostObjs[MAX_POST_OBJS];
extern BSPFile *bspListBSP[MAX_TERRAIN_BSPS];

Terrain *Terrain_Null(void);
Terrain *Terrain_Load(const char *filename);
void Terrain_LockLevel(Terrain *terrain);
void Terrain_BSPNull(void);
void Terrain_BSPLoad(Terrain *terrain, const char *name, int x, int z, int width, int height, int offsetX, int
	offsetY, int offsetZ, int baseX, int baseZ, int bounded);
Tile *Terrain_XYToTile(Terrain *t, int x, int y);
dplane_t *Terrain_XYToPlane(Terrain *t, int x, int y);
u8 Terrain_IsWaterTile(Terrain *t, const vec3_t position, float *height);
u8 Terrain_IsUnderwater(Terrain *t, const vec3_t v, float *height);
void Terrain_Update(Terrain *t, Camera *camera);
void Terrain_AdjustBase(const Terrain *t, vec3_t v, int force);
void Terrain_Draw(Terrain *terrain, Camera *camera);
void Terrain_Free(Terrain *t);
void Terrain_MoveObject(Terrain *t, GraphObj *obj, const vec3_t v);
void Tile_RemoveObject(Terrain *t, GraphObj *obj);
extern int g_clipsave;
extern int g_mathsave;
void Terrain_FlushObjects(Terrain *t);
int Terrain_LowestTileCornerZ(const Terrain *t, int x, int y, const Tile *tile);

#endif
