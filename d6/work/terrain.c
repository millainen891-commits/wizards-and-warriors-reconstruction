#include <stddef.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "camera.h"
#include "graphobj.h"
#include "rotobj.h"
#include "spoke.h"
#include "bsp.h"
#include "bspcache.h"
#include "bspobj.h"
#include "cardctrl.h"
#include "cardlite.h"
#include "collisio.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d_span.h"
#include "dirfind.h"
#include "frate.h"
#include "frustum.h"
#include "globals.h"
#include "mousetim.h"
#include "msgreq.h"
#include "nav_sys.h"
#include "newclip.h"
#include "pointlgt.h"
#include "rayterr.h"
#include "rpal.h"
#include "runtime.h"
#include "scenload.h"
#include "swcache.h"
#include "terbsp.h"
#include "texlist.h"
#include "tfast.h"
#include "tnew.h"
#include "tpoly2.h"
#include "trig.h"
#include "vector.h"
#include "warp.h"
#include "winmain.h"
#include "terrain.h"

int gTileBspSortNum;
int tadjb_value;

int gNumPostObjs;

#define MAX_TILE_NODES (256)
#define TILENODE_LEAF (0x8000)
#define TILENODE_INDEX (0x7fff)

typedef struct {
	u8 axis;
	int split;
	u16 child[2];
} TileNode;

typedef struct {
	int area;
	int minX;
	int minZ;
	int maxX;
	int maxZ;
} TileLeaf;

int g_terrain_transwater = 1;

int bspListN = 0, gNumTileNodes = 0, g_tlightadj = 0;
int gCurFrame = 0, gWireframe = 0;
GraphObj *gCursorObj = NULL;
float gWaterOffsetX = 0, gWaterOffsetZ = 0, gWaterOffsetY = 0;
static const char *gPaletteNames[MAX_TILE_PALETTES] = {
	"tiles/801/pal.p16", "tiles/802/pal.p16", "tiles/803/pal.p16",
	"tiles/804/pal.p16", "tiles/805/pal.p16", "tiles/806/pal.p16",
	"tiles/forest/forwal.p16", "tiles/forest/caswal.p16"
};

int g_clipsave, g_mathsave;

typedef struct {
	u16 texture;
	i16 height;
	u8 light[NUM_TILELIGHTS];
	i16 wallHeight;
	u8 flags;
	u8 water;
	u8 wallStyle;
	u8 pad;
} TileDisk;

int bspBounds[MAX_TERRAIN_BSPS][4];
GraphObj *gPostObjs[MAX_POST_OBJS];
BSPFile *bspListBSP[MAX_TERRAIN_BSPS];
struct {
	int width;
	int height;
	u8 pad[4088];
} gTomHead;

char gTomBLT[MAX_TERRAIN_TEXTURES][4];
char bspFileName[MAX_TERRAIN_BSPS][32];
int InBSPArea(const vec3_t);
void fpu_single_precision(void), fpu_full_precision(void);
static void Terrain_DrawLeaf(Terrain *,Camera *,int);

static void Terrain_LoadPage(Terrain *t, FILE *stream);
static void Terrain_CalcPagePlanes(Terrain *t);
void Tile_AddObject(Terrain *t, GraphObj *obj, short x, short y);
static int gDir, gXEnd, gYEnd, gXStart, gYStart, gYInc, gXInc;

TileNode gTileNodes[MAX_TILE_NODES];
TileLeaf gTileLeaves[MAX_TILE_NODES];
static Pal16 *gPalettes[MAX_TILE_PALETTES];
int gTileBspSorts[MAX_TILE_NODES];

static void Terrain_LoadPalettes(void)
{
	int i;

	for (i = 0; i < MAX_TILE_PALETTES; i++) {
		if (i == TILEPAL_FORWAL) {
			if (gSpokeNumber == SPOKE_OUTDOOR2)
				gPalettes[i] = Pal16_Load("tiles/forest/plmwal.p16");
			else
				gPalettes[i] = Pal16_Load("tiles/forest/forwal.p16");
		} else
			gPalettes[i] = Pal16_Load(gPaletteNames[i]);
		RPal__Add(gPalettes[i]);
	}
}

static int Terrain_NameToRotation(const char *name, char *best)
{
	u32 word = *(u32 *)name;
	int turn, minimum = 0;

	*(u32 *)best = word;
	for (turn = 1; turn < 4; turn++) {
		word = word << 8 | word >> 24;
		if (memcmp(&word, best, 4) < 0) {
			*(u32 *)best = word;
			minimum = turn;
		}
	}
	return minimum % 4;
}

static int Terrain_RotationalRedundancyCheck(const char *name,
	const char (*names)[4], int current, int *turns, char *best)
{
	char entry[4];
	int i;

	*turns = Terrain_NameToRotation(name, best);
	if (*turns == 0)
		return current;
	for (i = current; i >= 0; i--) {
		memcpy(entry, names[i], 4);
		entry[3] &= 0x7f;
		if (memcmp(entry, best, 4) == 0)
			return i;
	}
	D6Err("Rotation Redundancy Check Failure");
	return -1;
}

void TerMip_Free(TerMip *mip)
{
	int i;

	for (i = 0; i < MIPLEVELS; i++)
		free(mip->levels[i]);
	free(mip);
}

TerMip *Load_TerrainMipMap(const char *name)
{
	FILE *fp;
	TerMip *mip;
	int i;

	fp = fopen(name, "rb");
	if (!fp)
		return NULL;
	mip = D6malloc(sizeof(*mip));
	mip->width = mip->height = TERMIP_SIZE;
	for (i = 0; i < MIPLEVELS; i++) {
		mip->levels[i] = D6malloc((mip->width >> i) * (mip->height >> i));
		fread(mip->levels[i], 1, (mip->width >> i) * (mip->height >> i), fp);
	}
	mip->palette = NULL;
	mip->unk_001C = 0;
	mip->slot = NULL;
	fclose(fp);
	return mip;
}

static void Terrain_LoadTextures(Terrain *terrain, const char (*names)[4])
{
	char best[5], current[5], path[256];
	int dir, slot, match, duplicate, turns, palette, load;
	long i;

	current[4] = 0;
	best[4] = 0;
	Terrain_LoadPalettes();
	InitDirList();
	LoadTilesFromDir(801, "*.mip");
	LoadTilesFromDir(802, "*.mip");
	LoadTilesFromDir(803, "*.mip");
	LoadTilesFromDir(804, "*.mip");
	LoadTilesFromDir(805, "*.mip");
	LoadTilesFromDir(806, "*.mip");
	terrain->mips = D6calloc(MAX_TERRAIN_TEXTURES, sizeof(*terrain->mips));
	terrain->textureRotations = D6calloc(MAX_TERRAIN_TEXTURES, 1);
	terrain->textureSources = D6calloc(MAX_TERRAIN_TEXTURES, 1);
	terrain->mips[0] = Load_TerrainMipMap("tiles/xxxx.mip");
	terrain->mips[0]->palette = gPalettes[0];
	terrain->textureRotations[0] = 0;
	terrain->textureSources[0] = 0;

	for (i = 0; i < MAX_TERRAIN_TEXTURES; i++) {
		if (!names[i][0])
			continue;
		memcpy(current, names[i], 4);
		duplicate = 0;
		load = 1;
		slot = i;
		if (current[0] == 'X' || current[0] == 'x')
			load = 0;
		if (current[3] & 0x80)
			load = 0;
		if (load) {
			match = Terrain_RotationalRedundancyCheck(current, names, i, &turns, best);
			if (match != i) {
				slot = match;
				if (terrain->mips[match])
					load = 0;
				duplicate = 1;
			}
		}
		if (load) {
			best[3] &= 0x7f;
			dir = TileDir(best);
			if (dir == -1) {
				sprintf(zStr, "DEEP6: Can't Find Tile %s In DirList", best);
				D6Err(zStr);
			}
			sprintf(path, "tiles/%d/%s.mip", dir, best);
			terrain->mips[slot] = Load_TerrainMipMap(path);
			if (!terrain->mips[slot]) {
				sprintf(zStr, "DEEP6: Terrain Load Error On %s", path);
				D6Err(zStr);
			}
			palette = dir - FIRST_TILEDIR;
			if (palette < 0 || palette > MAX_TILE_PALETTES) {
				sprintf(zStr, "DEEP6: Tile Texture Palette Error %d", palette);
				D6Err(zStr);
			}
			terrain->mips[slot]->palette = gPalettes[palette];
			terrain->textureRotations[slot] = 0;
		}
		if (duplicate) {
			terrain->mips[i] = terrain->mips[match];
			terrain->mips[i]->palette = terrain->mips[match]->palette;
			terrain->textureRotations[i] = turns;
		}
		terrain->textureSources[i] = match;
	}

	if (gSpokeNumber == SPOKE_OUTDOOR2) {
		terrain->images[0] = Bitmap_LoadFromBMP("tiles/forest/plmwal00.bmp");
		terrain->images[1] = Bitmap_LoadFromBMP("tiles/forest/plmwal01.bmp");
		terrain->images[2] = Bitmap_LoadFromBMP("tiles/forest/plmwal02.bmp");
		terrain->images[3] = Bitmap_LoadFromBMP("tiles/forest/plmwal03.bmp");
		terrain->images[4] = Bitmap_LoadFromBMP("tiles/forest/plmcan00.bmp");
	} else {
		terrain->images[0] = Bitmap_LoadFromBMP("tiles/forest/forwal00.bmp");
		terrain->images[1] = Bitmap_LoadFromBMP("tiles/forest/forwal01.bmp");
		terrain->images[2] = Bitmap_LoadFromBMP("tiles/forest/forwal02.bmp");
		terrain->images[3] = Bitmap_LoadFromBMP("tiles/forest/forwal03.bmp");
		terrain->images[4] = Bitmap_LoadFromBMP("tiles/forest/forcan00.bmp");
	}
	terrain->images[5] = Bitmap_LoadFromBMP("tiles/forest/caswal00.bmp");
	terrain->images[6] = Bitmap_LoadFromBMP("tiles/forest/cascan00.bmp");
	for (i = 0; i < WALL_CASWAL; i++)
		terrain->images[i]->palette = gPalettes[TILEPAL_FORWAL];
	for (i = WALL_CASWAL; i < MAX_WALL_IMAGES; i++)
		terrain->images[i]->palette = gPalettes[TILEPAL_CASWAL];
	if (g_CardFlag) {
		Card_LoadTreeWall(terrain->images[0], 0);
		Card_LoadTreeWall(terrain->images[1], 1);
		Card_LoadTreeWall(terrain->images[2], 2);
		Card_LoadTreeWall(terrain->images[3], 3);
		Card_LoadTreeWall(terrain->images[4], 4);
		Card_LoadTreeWall(terrain->images[5], 5);
		Card_LoadTreeWall(terrain->images[6], 6);
	}
	DoneDirList();
}

Terrain *Terrain_Null(void)
{
	Terrain *t = D6calloc(1, sizeof(*t));

	if (!t)
		D6Err("DEEP6: Calloc Error On Terrain_Null()");
	t->width = 0;
	t->height = 0;
	t->tiles = NULL;
	bspListN = 0;
	t->nBsps = 0;
	t->bsps = NULL;
	t->planes = NULL;
	t->objects = NULL;
	return t;
}

Terrain *Terrain_Load(const char *filename)
{
	Terrain *terrain = D6calloc(1, sizeof(*terrain));
	char path[256];
	FILE *file;
	int i;

	if (!terrain)
		D6Err("DEEP6: Calloc Error On Terrain Load");
	sprintf(path, "%s", filename);
	file = fopen(path, "rb");
	if (!file) {
		sprintf(zStr, "DEEP6: Open Error On %s", path);
		D6Err(zStr);
		free(terrain);
		return NULL;
	}
	fread(&gTomHead, sizeof(gTomHead), 1, file);
	terrain->width = gTomHead.width;
	terrain->height = gTomHead.height;
	if (terrain->width % ACRE_SIZE || terrain->height % ACRE_SIZE)
		D6Err("DEEP6: Terrain Map Does Not Conform To Acre Boundaries");
	fread(gTomBLT, sizeof(gTomBLT), 1, file);
	Terrain_LoadTextures(terrain, gTomBLT);
	terrain->tiles = D6calloc(terrain->width * terrain->height, sizeof(Tile));
	terrain->planes = D6malloc(sizeof(dplane_t) * (terrain->width * terrain->height * 2));
	terrain->objects = D6calloc(terrain->width * terrain->height, sizeof(*terrain->objects));
	Terrain_LoadPage(terrain, file);
	fclose(file);
	Terrain_CalcPagePlanes(terrain);
	bspListN = 0;
	terrain->nBsps = 0;
	terrain->bsps = D6calloc(MAX_TERRAIN_BSPS, sizeof(*terrain->bsps));
	for (i = 0; i < MAX_TERRAIN_BSPS; i++)
		terrain->bsps[i] = NULL;
	terlight_reset();
	return terrain;
}

void Terrain_LockLevel(Terrain *terrain)
{
	TerBSP_Calculate(terrain);
}

void Terrain_BSPNull(void)
{
	int i = bspListN++;

	strcpy(bspFileName[i], "BSPNULL.$$$");
	bspBounds[i][BOUND_X0] = 0;
	bspBounds[i][BOUND_Z0] = 0;
	bspBounds[i][BOUND_X1] = 0;
	bspListBSP[i] = NULL;
	bspBounds[i][BOUND_Z1] = 0;
}

void Terrain_SetBorderLights(Terrain *t, int area, u8 light)
{
	int width, height;
	int i, channel, x, y;
	Tile *tile;

	if (g_CardFlag)
		light <<= 3;
	width = bspBounds[area][BOUND_X1] - bspBounds[area][BOUND_X0];
	height = bspBounds[area][BOUND_Z1] - bspBounds[area][BOUND_Z0];
	x = bspBounds[area][BOUND_X0] - 1;
	y = bspBounds[area][BOUND_Z0];
	for (i = 0; i < height; i++) {
		tile = &t->tiles[y * t->width + x];
		for (channel = 0; channel < 3; channel++) {
			tile->light[TLIGHT_SE][channel] = tile->light[TLIGHT_NE][channel] = light;
		}
		y++;
	}
	tile = Terrain_XYToTile(t, x, y);
	for (channel = 0; channel < 3; channel++)
		tile->light[TLIGHT_SE][channel] = light;
	x = bspBounds[area][BOUND_X0];
	y = bspBounds[area][BOUND_Z0] - 1;
	for (i = 0; i < width; i++) {
		tile = Terrain_XYToTile(t, x, y);
		for (channel = 0; channel < 3; channel++) {
			tile->light[TLIGHT_NW][channel] = tile->light[TLIGHT_NE][channel] = light;
		}
		x++;
	}
	tile = &t->tiles[y * t->width + x];
	for (channel = 0; channel < 3; channel++)
		tile->light[TLIGHT_NW][channel] = light;
	x = bspBounds[area][BOUND_X1];
	y = bspBounds[area][BOUND_Z0];
	for (i = 0; i < height; i++) {
		tile = &t->tiles[y * t->width + x];
		for (channel = 0; channel < 3; channel++) {
			tile->light[TLIGHT_SW][channel] = tile->light[TLIGHT_NW][channel] = light;
		}
		y++;
	}
	tile = &t->tiles[y * t->width + x];
	for (channel = 0; channel < 3; channel++)
		tile->light[TLIGHT_SW][channel] = light;
	x = bspBounds[area][BOUND_X0];
	y = bspBounds[area][BOUND_Z1];
	for (i = 0; i < width; i++) {
		tile = &t->tiles[y * t->width + x];
		for (channel = 0; channel < 3; channel++) {
			tile->light[TLIGHT_SW][channel] = tile->light[TLIGHT_SE][channel] = light;
		}
		x++;
	}
	tile = Terrain_XYToTile(t, bspBounds[area][BOUND_X0] - 1, bspBounds[area][BOUND_Z0] - 1);
	for (channel = 0; channel < 3; channel++)
		tile->light[TLIGHT_NE][channel] = light;
}

void Terrain_BSPLoad(Terrain *terrain, const char *name, int x, int z,
	int width, int height, int offsetX, int offsetY, int offsetZ,
	int baseX, int baseZ, int bounded)
{
	char path[256];
	float extent;
	BSPFile *bsp;
	int index = bspListN;

	bspListN++;
	strcpy(bspFileName[index], name);
	sprintf(path, "%s.bsp", name);
	bsp = CreateBSPFile(path, index, bounded);
	if (!bsp) {
		sprintf(zStr, "DEEP6: Unable To Load BSP %s", path);
		D6Err(zStr);
	}
	bspListBSP[index] = bsp;
	if (bounded) {
		if (index != terrain->nBsps)
			D6Err("DEEP6: ERROR - TerrainBSPLoad nBsps!=bspnum");
		terrain->bsps[index] = bsp;
		terrain->nBsps++;
	}

	bspBounds[index][BOUND_X0] = x + baseX - offsetX;
	bspBounds[index][BOUND_Z0] = z + baseZ - offsetZ;
	bspBounds[index][BOUND_X1] = x + baseX - offsetX + width;
	bspBounds[index][BOUND_Z1] = z + baseZ - offsetZ + height;
	bsp->origin[0] = (x - offsetX) * 1024.0;
	bsp->origin[1] = (0.0 - offsetY) * 1024.0;
	bsp->origin[2] = (z - offsetZ) * 1024.0;
	LoadNavSystem(bsp, name);
	bsp->left = (x - 2) * 1024.0;
	bsp->right = (x + width + 2) * 1024.0;
	bsp->top = (z - 2) * 1024.0;
	bsp->bottom = (z + height + 2) * 1024.0;
	AdjustBspNavPnts(bsp);

	bsp->center[0] = bspBounds[index][BOUND_X1] - bspBounds[index][BOUND_X0];
	bsp->center[0] *= 0.5;
	extent = bsp->center[0];
	bsp->center[0] += bspBounds[index][BOUND_X0];
	bsp->center[0] *= 1024.0;
	bsp->center[2] = bspBounds[index][BOUND_Z1] - bspBounds[index][BOUND_Z0];
	bsp->center[2] *= 0.5;
	if (bsp->center[2] > extent)
		extent = bsp->center[2];
	bsp->center[2] += bspBounds[index][BOUND_Z0];
	bsp->center[2] *= 1024.0;
	bsp->center[1] = 0;
	bsp->radius = (extent + 24.0) * 1024.0;
	if (!bounded && !CompleteBSPFile(bsp)) {
		sprintf(zStr, "DEEP6: Unable To Load BSP %s", path);
		D6Err(zStr);
	}
}

Tile *Terrain_XYToTile(Terrain *t, int x, int y)
{
	return &t->tiles[y * t->width + x];
}

dplane_t *Terrain_XYToPlane(Terrain *t, int x, int y)
{
	return t->planes[y * t->width + x];
}

static void Terrain_LoadPage(Terrain *t, FILE *stream)
{
	TileDisk entry;
	Tile *tile = t->tiles;
	int x, y, i, channel;

	for (y = 0; y < t->height; y++) {
		for (x = 0; x < t->width; x++) {
			fread(&entry, sizeof(entry), 1, stream);
			tile->texture = entry.texture;
			tile->hasTexture = tile->texture > 0;
			for (i = 0; i < NUM_TILELIGHTS; i++) {
				for (channel = 0; channel < 3; channel++) {
					if (g_CardFlag)
						tile->light[i][channel] = entry.light[i] << 3;
					else
						tile->light[i][channel] = entry.light[i];
				}
			}
			tile->height = entry.height;
			tile->water = entry.water;
			tile->wallStyle = entry.wallStyle;
			tile->wallStyle &= ~TILE_INSIGHT;
			tile->wallHeight = entry.wallHeight;
			tile->flags = entry.flags;
			tile++;
		}
	}
}

static void Terrain_CalcPagePlanes(Terrain *t)
{
	long x;
	Tile *diagonal, *below, *right, *tile;
	dplane_t *planes;
	int y;
	vec3_t west, south, east, north, origin;
	float otherHeight;

	south[2] = TILE_SIZE;
	south[0] = 0;
	east[0] = TILE_SIZE;
	east[2] = 0;
	north[2] = -TILE_SIZE;
	north[0] = 0;
	west[0] = -TILE_SIZE;
	west[2] = 0;

	tile = t->tiles;
	planes = t->planes[0];
	for (y = 0; y < t->height; y++) {
		for (x = 0; x < t->width; x++) {
			below = tile + t->width;
			diagonal = below + 1;
			right = tile + 1;
			if (x == t->width - 1)
				diagonal = right = tile;
			if (y == t->height - 1)
				diagonal = below = tile;

			if ((tile->flags & TILE_NW) || (tile->flags & TILE_SE)) {
				origin[0] = x * TILE_SIZE;
				origin[2] = y * TILE_SIZE + TILE_SIZE;
				origin[1] = below->height;
				east[1] = diagonal->height;
				north[1] = tile->height;
				otherHeight = right->height;
				south[1] = east[1] - otherHeight;
				west[1] = north[1] - otherHeight;
				east[1] -= origin[1];
				north[1] -= origin[1];
				planes++;
				Vec3_CrossProduct(east, north, planes->normal);
				Vec3_Normalize(planes->normal);
				planes->dist = Vec3_DotProduct(origin, planes->normal);
				planes--;
				origin[0] += 1024.0f;
				origin[1] = otherHeight;
				origin[2] -= 1024.0f;
				Vec3_CrossProduct(west, south, planes->normal);
				Vec3_Normalize(planes->normal);
				planes->dist = Vec3_DotProduct(origin, planes->normal);
				planes += 2;
			} else {
				origin[0] = x * TILE_SIZE;
				origin[2] = y * TILE_SIZE;
				origin[1] = tile->height;
				south[1] = below->height;
				east[1] = right->height;
				otherHeight = diagonal->height;
				north[1] = east[1] - otherHeight;
				west[1] = south[1] - otherHeight;
				south[1] -= origin[1];
				east[1] -= origin[1];
				Vec3_CrossProduct(south, east, planes->normal);
				Vec3_Normalize(planes->normal);
				planes->dist = Vec3_DotProduct(origin, planes->normal);
				planes++;
				origin[0] += 1024.0f;
				origin[1] = otherHeight;
				origin[2] += 1024.0f;
				Vec3_CrossProduct(north, west, planes->normal);
				Vec3_Normalize(planes->normal);
				planes->dist = Vec3_DotProduct(origin, planes->normal);
				planes++;
			}
			tile++;
		}
	}
}

static void clipNode(const TileNode *candidate, int x, int z, int root,
	int *lower, int *upper)
{
	TileNode *n;

	if (root & TILENODE_LEAF)
		return;
	n = &gTileNodes[root];

	if (candidate->axis) {
		if (!n->axis) {
			if (z > n->split) {
				if (*lower < n->split)
					*lower = n->split;
			} else {
				if (*upper > n->split)
					*upper = n->split;
			}
		}
	} else {
		if (n->axis) {
			if (x > n->split) {
				if (*lower < n->split)
					*lower = n->split;
			} else {
				if (*upper > n->split)
					*upper = n->split;
			}
		}
	}

	if (n->axis) {
		if (x < n->split) {
			if (n->child[0])
				clipNode(candidate, x, z, n->child[0], lower, upper);
		} else {
			if (n->child[1])
				clipNode(candidate, x, z, n->child[1], lower, upper);
		}
	} else {
		if (z < n->split) {
			if (n->child[0])
				clipNode(candidate, x, z, n->child[0], lower, upper);
		} else {
			if (n->child[1])
				clipNode(candidate, x, z, n->child[1], lower, upper);
		}
	}
}

static u8 checkNode(const Terrain *t, const TileNode *split, int lo, int hi)
{
	int i;
	const int *r;

	for (i = 0; i < t->nBsps; i++) {
		r = bspBounds[i];
		if (split->axis) {
			if (split->split > r[BOUND_X0] && split->split < r[BOUND_X1]) {
				if (lo < r[BOUND_Z0] && hi > r[BOUND_Z0])
					return 0;
				if (lo < r[BOUND_Z1] && hi > r[BOUND_Z1])
					return 0;
			}
		} else {
			if (split->split > r[BOUND_Z0] && split->split < r[BOUND_Z1]) {
				if (lo < r[BOUND_X0] && hi > r[BOUND_X0])
					return 0;
				if (lo < r[BOUND_X1] && hi > r[BOUND_X1])
					return 0;
			}
		}
	}
	return 1;
}

static void addNode(const TileNode *candidate, int x, int z, int root)
{
	TileNode *n;

	if (root == TILENODE_LEAF)
		return;
	n = &gTileNodes[root];

	if (n->axis) {
		if (x < n->split) {
			if ((n->child[0] & TILENODE_LEAF) || !n->child[0]) {
				memcpy(&gTileNodes[gNumTileNodes], candidate, sizeof(*n));
				n->child[0] = gNumTileNodes++;
			} else {
				addNode(candidate, x, z, n->child[0]);
			}
		} else {
			if ((n->child[1] & TILENODE_LEAF) || !n->child[1]) {
				memcpy(&gTileNodes[gNumTileNodes], candidate, sizeof(*n));
				n->child[1] = gNumTileNodes++;
			} else {
				addNode(candidate, x, z, n->child[1]);
			}
		}
	} else {
		if (z < n->split) {
			if ((n->child[0] & TILENODE_LEAF) || !n->child[0]) {
				memcpy(&gTileNodes[gNumTileNodes], candidate, sizeof(*n));
				n->child[0] = gNumTileNodes++;
			} else {
				addNode(candidate, x, z, n->child[0]);
			}
		} else {
			if ((n->child[1] & TILENODE_LEAF) || !n->child[1]) {
				memcpy(&gTileNodes[gNumTileNodes], candidate, sizeof(*n));
				n->child[1] = gNumTileNodes++;
			} else {
				addNode(candidate, x, z, n->child[1]);
			}
		}
	}
}

static void createLeaves(int root, TileLeaf **cursor, int minX, int minZ,
	int maxX, int maxZ)
{
	Point lowMax, highMax, lowMin, highMin;
	TileNode *n;
	int leafIndex;

	if (root & TILENODE_LEAF)
		return;
	n = &gTileNodes[root];
	if (n->axis) {
		lowMin.x = minX;
		lowMax.y = maxZ;
		lowMin.y = minZ;
		lowMax.x = n->split;
		highMax.y = maxZ;
		highMin.x = n->split;
		highMin.y = minZ;
		highMax.x = maxX;
	} else {
		lowMin.x = minX;
		lowMax.y = n->split;
		lowMax.x = maxX;
		lowMin.y = minZ;
		highMin.x = minX;
		highMax.x = maxX;
		highMax.y = maxZ;
		highMin.y = n->split;
	}

	if (lowMax.x - lowMin.x > 0 && lowMax.y - lowMin.y > 0) {
		if (n->child[0]) {
			createLeaves(n->child[0], cursor, lowMin.x, lowMin.y,
			    lowMax.x, lowMax.y);
		} else {
			(*cursor)->area = -1;
			(*cursor)->minX = lowMin.x;
			(*cursor)->minZ = lowMin.y;
			(*cursor)->maxX = lowMax.x;
			(*cursor)->maxZ = lowMax.y;
			leafIndex = *cursor - gTileLeaves;
			n->child[0] = TILENODE_LEAF | leafIndex;
			(*cursor)++;
		}
	}

	if (highMax.x - highMin.x > 0 && highMax.y - highMin.y > 0) {
		if (n->child[1]) {
			createLeaves(n->child[1], cursor, highMin.x, highMin.y,
			    highMax.x, highMax.y);
		} else {
			(*cursor)->area = -1;
			(*cursor)->minX = highMin.x;
			(*cursor)->minZ = highMin.y;
			(*cursor)->maxX = highMax.x;
			(*cursor)->maxZ = highMax.y;
			leafIndex = *cursor - gTileLeaves;
			n->child[1] = TILENODE_LEAF | leafIndex;
			(*cursor)++;
		}
	}
}

void Terrain_CalcBsp(const Terrain *t)
{
	u8 done[MAX_TILE_NODES];
	Size size;
	TileLeaf *leaf, *cursor = gTileLeaves;
	TileNode candidates[MAX_TILE_NODES];
	int i, accepted[MAX_TERRAIN_BSPS], k, lower, j, upper, total = 0, count = 0, completed = 0;

	size.width = t->width;
	size.height = t->height;

	for (i = 0; i < t->nBsps; i++) {
		if (bspBounds[i][BOUND_X0] < size.width && bspBounds[i][BOUND_X1] >= 0 &&
		    bspBounds[i][BOUND_Z0] < size.height && bspBounds[i][BOUND_Z1] >= 0)
			accepted[count++] = i;
	}
	if (!count) {
		gTileNodes[0].axis = 0;
		gTileNodes[0].split = 0;
		gTileNodes[0].child[0] = TILENODE_LEAF;
		gTileNodes[0].child[1] = TILENODE_LEAF | 1;
		gTileLeaves[1].area = -1;
		gTileLeaves[1].minX = 0;
		gTileLeaves[1].minZ = 0;
		gTileLeaves[1].maxX = t->width;
		gTileLeaves[1].maxZ = t->height;
		return;
	}

	memset(candidates, 0, sizeof(candidates));
	memset(done, 0, sizeof(done));
	cursor++;
	for (i = 0; i < count; i++) {
		cursor->area = accepted[i];
		cursor->minX = bspBounds[accepted[i]][BOUND_X0];
		cursor->minZ = bspBounds[accepted[i]][BOUND_Z0];
		cursor->maxX = bspBounds[accepted[i]][BOUND_X1];
		cursor->maxZ = bspBounds[accepted[i]][BOUND_Z1];
		cursor++;
	}
	for (j = 0; j < count; j++) {
		i = accepted[j];
		for (k = 0; k < 4; k++) {
			candidates[i * 4 + k].axis = !(k & 1);
			candidates[i * 4 + k].split = bspBounds[i][k];
			if (k < 2)
				candidates[i * 4 + k].child[1] = TILENODE_LEAF | (i + 1);
			else
				candidates[i * 4 + k].child[0] = TILENODE_LEAF | (i + 1);
			total++;
		}
	}

	i = 0;
	gTileNodes[0].axis = 0;
	gTileNodes[0].split = 0;
	gTileNodes[0].child[0] = TILENODE_LEAF;
	gTileNodes[0].child[1] = TILENODE_LEAF;
	gNumTileNodes = 1;

	do {
		if (!done[i]) {
			if (candidates[i].child[0])
				leaf = &gTileLeaves[candidates[i].child[0] & TILENODE_INDEX];
			else
				leaf = &gTileLeaves[candidates[i].child[1] & TILENODE_INDEX];
			lower = 0;
			if (!candidates[i].axis)
				upper = t->height;
			else
				upper = t->width;
			clipNode(&candidates[i], (leaf->minX + leaf->maxX) >> 1,
			    (leaf->minZ + leaf->maxZ) >> 1, 0, &lower, &upper);
			if (checkNode(t, &candidates[i], lower, upper)) {
				if (candidates[i].axis)
					addNode(&candidates[i], candidates[i].split,
					    (upper + lower) >> 1, 0);
				else
					addNode(&candidates[i], (upper + lower) >> 1,
					    candidates[i].split, 0);
				done[i] = 1;
				completed++;
			}
		}
		if (++i >= total)
			i = 0;
	} while (completed < total);
	createLeaves(0, &cursor, 0, 0, t->width, t->height);
}

void CalcPlane(dplane_t *p, const vec3_t corners[4], int second)
{
	int base, first, last;
	vec3_t u, v, point;

	if (!second) {
		base = 0;
		first = 1;
		last = 2;
	} else {
		base = 2;
		first = 3;
		last = 0;
	}
	VectorSubtract(corners[first], corners[base], u);
	VectorSubtract(corners[last], corners[base], v);
	Vec3_CrossProduct(u, v, p->normal);
	Vec3_Normalize(p->normal);
	VectorCopy(corners[base], point);
	p->dist = Vec3_DotProduct(point, p->normal);
}

u8 Terrain_IsWaterTile(Terrain *t, const vec3_t position, float *height)
{
	int x = (int)position[0] >> TILE_SHIFT, y = (int)position[2] >> TILE_SHIFT;
	int tileWidth, water;
	WaterTable *params;

	*height = 0.0f;
	if (x >= 0) {
		tileWidth = t->width;
		if (x < tileWidth && y >= 0 && y < t->height) {
			water = t->tiles[y * tileWidth + x].water;
			if (water) {
				if (water < MAX_WATER_TABLES)
					params = &gWaterTables[water];
				else
					params = &gWaterTables[1];
				*height = params->base;
				return 1;
			}
		}
	}
	return 0;
}

u8 Terrain_IsUnderwater(Terrain *t, const vec3_t v, float *height)
{
	int z, x, a, b, wave[4];
	long i;
	const WaterTable *params;
	vec3_t corners[4];
	dplane_t surface;

	x = (int)v[0] >> TILE_SHIFT;
	z = (int)v[2] >> TILE_SHIFT;
	*height = 0;
	if (x >= 0 && x < t->width && z >= 0 && z < t->height) {
		wave[3] = Terrain_XYToTile(t, x, z)->water;
		if (wave[3]) {
			a = Terrain_XYToTile(t, x, z + 1)->water;
			b = x + 1;
			b = Terrain_XYToTile(t, b, z)->water;
			wave[0] = a & 1;
			wave[1] = Terrain_XYToTile(t, x + 1, z + 1)->water & 1;
			wave[2] = b & 1;
			if (wave[3] < MAX_WATER_TABLES)
				params = &gWaterTables[wave[3]];
			else
				params = &gWaterTables[1];
			wave[3] &= 1;
			if (!Terrain_XYToTile(t, x - 1, z)->water)
				wave[3] = wave[0] = 0;
			if (!Terrain_XYToTile(t, x, z - 1)->water)
				wave[3] = wave[2] = 0;
			if (!Terrain_XYToTile(t, x - 1, z - 1)->water)
				wave[3] = 0;
			if (!Terrain_XYToTile(t, x + 1, z - 1)->water)
				wave[2] = 0;
			if (!Terrain_XYToTile(t, x - 1, z + 1)->water)
				wave[0] = 0;
			if (!a)
				wave[1] = wave[0] = 0;
			if (!b)
				wave[2] = wave[1] = 0;

			a = x * TILE_SIZE;
			b = z * TILE_SIZE;
			corners[0][0] = a;
			corners[0][2] = b + TILE_SIZE;
			corners[1][0] = a + TILE_SIZE;
			corners[1][2] = b + TILE_SIZE;
			corners[2][0] = a + TILE_SIZE;
			corners[2][2] = b;
			corners[3][0] = a;
			corners[3][2] = b;

			for (i = 0; i < 4; i++) {
				if (wave[i]) {
					int ix, iz;

					a = (int)corners[i][0];
					b = (int)corners[i][2];
					ix = ((int)(gWavePhase * params->speedX) + (a >> 4)) & ANGLE_MASK;
					iz = ((int)(gWavePhase * params->speedZ) + (b >> 4)) & ANGLE_MASK;
					corners[i][1] = (gSin[ix] + gCos[iz]) * params->amplitude + params->base;
				} else
					corners[i][1] = params->base;
			}

			if ((int)v[0] + (int)v[2] > TILE_SIZE / 2)
				CalcPlane(&surface, corners, 0);
			else
				CalcPlane(&surface, corners, 1);
			*height = (surface.dist - v[0] * surface.normal[0] -
			    v[2] * surface.normal[2]) / surface.normal[1];
			if (Vec3_DotProduct(v, surface.normal) >= surface.dist)
				return 0;
			return 1;
		}
	}
	return 0;
}

void Terrain_Update(Terrain *t, Camera *camera)
{
	int area;

	gUnderwater = 0;
	area = InBSPArea(camera->position);
	if (area != -1) {
		if (bsp_getleafcontents(bspListBSP[area], camera->position) == CONTENTS_WATER ||
		    (bspListBSP[area]->exterior &&
		    gSpokeNumber == SPOKE_OUTDOOR2 &&
		    Terrain_IsUnderwater(t, camera->position, &camera->waterHeight)))
			gUnderwater = 1;
	} else if (Terrain_IsUnderwater(t, camera->position, &camera->waterHeight))
		gUnderwater = 1;
	gWavePhase += (int)(512.0 * g_sysframetime);
}

void Terrain_AdjustBase(const Terrain *t, vec3_t v, int force)
{
	int x, z, tileX, tileZ, index;
	const dplane_t *plane;
	const Tile *tile;
	float height, dz, dx;

	x = (int)v[0];
	z = (int)v[2];
	tileX = x >> TILE_SHIFT;
	tileZ = z >> TILE_SHIFT;
	if (tileX < 0 || tileZ < 0 || tileX >= t->width || tileZ >= t->height)
		return;
	index = tileZ * t->width + tileX;
	plane = t->planes[index];
	tile = &t->tiles[index];
	if ((tile->flags & TILE_NW) || (tile->flags & TILE_SE)) {
		x = tileX * TILE_SIZE;
		z = tileZ * TILE_SIZE;
		dx = v[0] - x;
		dz = v[2] - z;
	} else {
		z = (tileX + 1) * TILE_SIZE;
		dx = fabs(v[0] - z);
		z = tileZ * TILE_SIZE;
		dz = v[2] - z;
	}
	if (dz > dx)
		plane++;
	height = (plane->dist - plane->normal[0] * v[0] - plane->normal[2] * v[2]) / plane->normal[1];
	tadjb_value = 0;
	if (!force && v[1] >= height)
		return;
	tadjb_value = 1;
	v[1] = height;
}

void sortTileBsp(int root, int x, int z)
{
	TileNode *n = &gTileNodes[root];
	u8 forward;

	if (root & TILENODE_LEAF) {
		if (root & TILENODE_INDEX) {
			if (gTileBspSortNum >= MAX_TILE_NODES)
				D6Debug("sortTileBsp MAX_TILE_NODES EXCEEDED!", 1);
			else
				gTileBspSorts[gTileBspSortNum++] = root & ~TILENODE_LEAF;
		}
		return;
	}
	switch (n->axis) {
	case 0:
		if (z < n->split)
			forward = 0;
		else
			forward = 1;
		break;
	case 1:
		if (x < n->split)
			forward = 0;
		else
			forward = 1;
		break;
	}
	if (forward) {
		sortTileBsp(n->child[0], x, z);
		sortTileBsp(n->child[1], x, z);
	} else {
		sortTileBsp(n->child[1], x, z);
		sortTileBsp(n->child[0], x, z);
	}
}

int findTileBspLeaf(int index, int x, int y)
{
	TileNode *node = &gTileNodes[index];

	if (index & TILENODE_LEAF)
		return index & ~TILENODE_LEAF;
	if (node->axis == 0) {
		if (y < node->split)
			return findTileBspLeaf(node->child[0], x, y);
		return findTileBspLeaf(node->child[1], x, y);
	}
	if (x < node->split)
		return findTileBspLeaf(node->child[0], x, y);
	return findTileBspLeaf(node->child[1], x, y);
}

void Terrain_Draw(Terrain *terrain, Camera *camera)
{
	double pitch;
	int x, i, j, leaf, k, z;
	Canvas *depth;
	BSPFile *bsp;

	warp_advance(g_frameMS * 0.001);
	gNumPostObjs = 0;
	if (gWorldViewSize) {
		gTerrainMouseX = (gMousepos.x - gWorldView_x) / 2 + gWorldView_x;
		gTerrainMouseY = (gMousepos.y - gWorldView_y) / 2 + gWorldView_y;
	} else {
		gTerrainMouseX = gMousepos.x;
		gTerrainMouseY = gMousepos.y;
	}
	depth = camera->depth;
	gTerrainZBufAdr = (u16 *)(depth->surface +
	    depth->pitch * gTerrainMouseY) + gTerrainMouseX;
	i = InBSPOnly(camera->position);
	gTerrainBSPNUM = i;
	gTerrainBSPONLY = i;
	if (i != -1) {
		g_skipfar = 0;
		if (g_CardFlag) {
			g_OldLightStyle = 0;
			Card_SetAlphaType(ALPHATYPE_MODULATE);
			bsp_3DCard_Draw(bspListBSP[i], camera, 0);
			Card_SetAlphaType(ALPHATYPE_BLEND);
		} else {
			bsp = bspListBSP[i];
			g_fill_sentinel = 1;
			fpu_single_precision();
			g_nosideh2o = 0;
			bsp_sort(bsp, camera);
			ael_scan_edges(bsp, camera);
			if (bsp->light_flag && bsp->mipmap)
				r_scBlitSpans(bsp, camera, 1);
			else
				r_BlitSpans(bsp, camera, 1);
			if (g_numwaterpolys) {
				g_BSPMouseClear = 0;
				g_fill_sentinel = 0;
				bsp_DrawWater(bsp, camera);
				ael_scan_edges(bsp, camera);
				if (bsp->light_flag && bsp->mipmap)
					r_scBlitSpans(bsp, camera, 1);
				else
					r_BlitSpans(bsp, camera, 1);
				g_fill_sentinel = 1;
				g_BSPMouseClear = 1;
			}
			fpu_full_precision();
		}
	} else {
		if (g_CardFlag)
			g_OldLightStyle = 1;
		g_fill_sentinel = 0;
		g_mathsave = 0;
		g_clipsave = 0;
		x = camera->position[0] / 1024.0f;
		z = camera->position[2] / 1024.0f;
		g_numtersortleafs = 0;
		TerBSP_Sort(0, x, z);
		if (camera->basis[2][0] > 0.0f) {
			if (camera->basis[2][2] > 0.0f) {
				if (fabs(camera->basis[2][2]) > fabs(camera->basis[2][0])) {
					gDir = 1;
					gXStart = x + gViewDist;
					gXEnd = x - gViewDist;
					gXInc = -1;
					gYStart = z + gViewDist;
					gYEnd = z - 2;
					gYInc = -1;
				} else {
					gDir = 0;
					gXStart = x + gViewDist;
					gXEnd = x - 2;
					gXInc = -1;
					gYStart = z + gViewDist;
					gYEnd = z - gViewDist;
					gYInc = -1;
				}
			} else {
				if (fabs(camera->basis[2][2]) > fabs(camera->basis[2][0])) {
					gDir = 6;
					gXStart = x + gViewDist;
					gXEnd = x - gViewDist;
					gXInc = -1;
					gYStart = z - gViewDist;
					gYEnd = z + 2;
					gYInc = 1;
				} else {
					gDir = 7;
					gXStart = x + gViewDist;
					gXEnd = x - 2;
					gXInc = -1;
					gYStart = z - gViewDist;
					gYEnd = z + gViewDist;
					gYInc = 1;
				}
			}
		} else {
			if (camera->basis[2][2] > 0.0f) {
				if (fabs(camera->basis[2][2]) > fabs(camera->basis[2][0])) {
					gDir = 2;
					gXStart = x - gViewDist;
					gXEnd = x + gViewDist;
					gXInc = 1;
					gYStart = z + gViewDist;
					gYEnd = z - 2;
					gYInc = -1;
				} else {
					gDir = 3;
					gXStart = x - gViewDist;
					gXEnd = x + 2;
					gXInc = 1;
					gYStart = z + gViewDist;
					gYEnd = z - gViewDist;
					gYInc = -1;
				}
			} else {
				if (fabs(camera->basis[2][2]) > fabs(camera->basis[2][0])) {
					gDir = 5;
					gXStart = x - gViewDist;
					gXEnd = x + gViewDist;
					gXInc = 1;
					gYStart = z - gViewDist;
					gYEnd = z + 2;
					gYInc = 1;
				} else {
					gDir = 4;
					gXStart = x - gViewDist;
					gXEnd = x + 2;
					gXInc = 1;
					gYStart = z - gViewDist;
					gYEnd = z + gViewDist;
					gYInc = 1;
				}
			}
		}
		pitch = camera->basis[2][1];
		if (pitch < -0.7071 || pitch > 0.7071) {
			gXStart = x - gViewDist;
			gXEnd = x + gViewDist;
			gXInc = 1;
			gYStart = z - gViewDist;
			gYEnd = z + gViewDist;
			gYInc = 1;
		}
		CreateWorldFrustum_terrain(camera);
		tfast_resetpoints();
		g_plist_base.x = x - TPOINT_SPAN / 2;
		g_plist_base.y = z - TPOINT_SPAN / 2;
		RayTerr_InitCam(camera->position);
		for (i = 0; i < g_numtersortleafs; i++) {
			leaf = g_tersortleafs[i];
			Terrain_DrawLeaf(terrain, camera, leaf);
			Terrain_DrawSortedPolys(camera->canvas, camera->depth);
		}
	}
	if (GatherRotObjects(camera->position, camera->position)) {
		for (i = 0; i < g_nRotObjs; i++) {
			for (j = 0; j < gNumPostObjs; j++) {
				if (gPostObjs[j] == g_RotObjList[i]->object)
					break;
			}
			if (j == gNumPostObjs && gNumPostObjs < MAX_POST_OBJS)
				gPostObjs[gNumPostObjs++] = g_RotObjList[i]->object;
		}
	}
	for (k = gNumPostObjs - 1; k >= 0; k--) {
		if (GraphObj_GetTL(gPostObjs[k]) != 8)
			Model_Draw(gPostObjs[k]->model, camera, gPostObjs[k]);
	}
	if (g_CardFlag)
		TPoly_DrawSpriteItems(camera);
}

static void Terrain_DrawLeaf(Terrain *terrain, Camera *camera, int index)
{
	const TerLeaf *leaf = &g_terleafs[index];
	int z0, x0;
	int z1, dx, x1, dz;
	int left, right, top, bottom;
	int x, z, thin;
	Tile *tile;
	vec3_t position;

	x0 = gXStart;
	dx = gXInc;
	z0 = gYStart;
	dz = gYInc;
	x1 = gXEnd;
	z1 = gYEnd;
	left = leaf->bounds.x0;
	top = leaf->bounds.z0;
	right = leaf->bounds.x1;
	bottom = leaf->bounds.z1;
	if (right - left == 1 || bottom - top == 1) {
		thin = 1;
		if (x0 < left && x1 < left)
			thin = 0;
		if (x0 >= right && x1 >= right)
			thin = 0;
		if (z0 < top && z1 < top)
			thin = 0;
		if (z0 >= bottom && z1 >= bottom)
			thin = 0;
	} else {
		thin = 0;
	}
	if (x0 < left)
		x0 = left;
	if (x0 >= right)
		x0 = right - 1;
	if (x1 < left)
		x1 = left;
	if (x1 >= right)
		x1 = right - 1;
	if (z0 < top)
		z0 = top;
	if (z0 >= bottom)
		z0 = bottom - 1;
	if (z1 < top)
		z1 = top;
	if (z1 >= bottom)
		z1 = bottom - 1;
	if ((x0 - x1 == 0 || z0 - z1 == 0) && !thin)
		return;
	if (leaf->area != -1) {
		gTerrainBSPNUM = leaf->area;
		if (g_CardFlag) {
			Card_SetAlphaType(ALPHATYPE_BLEND);
			BSPWorld = terrain->bsps[leaf->area];
			g_skipfar = !BSPWorld->yon_clip;
			g_nosideh2o = 1;
			Card_SetAlphaType(ALPHATYPE_MODULATE);
			bsp_3DCard_Draw(BSPWorld, camera, 0);
			Card_SetAlphaType(ALPHATYPE_BLEND);
			BSP_D3DTerPolyDraw(BSPWorld, camera);
			g_skipfar = 0;
		} else {
			fpu_single_precision();
			BSPWorld = terrain->bsps[leaf->area];
			g_skipfar = !BSPWorld->yon_clip;
			g_nosideh2o = 1;
			bsp_sort(BSPWorld, camera);
			g_skipfar = 0;
		}
		CreateWorldFrustum_terrain(camera);
		if (!g_CardFlag) {
			ael_scan_edges(BSPWorld, camera);
			if (BSPWorld->light_flag && BSPWorld->mipmap)
				r_scBlitSpans(BSPWorld, camera, 1);
			else
				r_BlitSpans(BSPWorld, camera, 1);
			if (g_numwaterpolys) {
				g_fill_sentinel = g_BSPMouseClear = 0;
				bsp_DrawWater(BSPWorld, camera);
				ael_scan_edges(BSPWorld, camera);
				if (BSPWorld->light_flag && BSPWorld->mipmap)
					r_scBlitSpans(BSPWorld, camera, 1);
				else
					r_BlitSpans(BSPWorld, camera, 1);
				g_BSPMouseClear = 1;
			}
			fpu_full_precision();
		}
	}
	if (g_CardFlag)
		Card_SetAlphaType(ALPHATYPE_BLEND);
	switch (gDir) {
	case 1: case 2: case 5: case 6:
		for (z = z0; z != z1 + dz; z += dz) {
			tile = Terrain_XYToTile(terrain, x0, z);
			for (x = x0; x != x1 + dx; x += dx) {
				if (tile->hasTexture) {
					position[0] = x << TILE_SHIFT;
					position[2] = z << TILE_SHIFT;
					position[1] = 0;
					RenderTile(terrain, camera, x, z, position, leaf->area != -1);
				}
				tile += dx;
			}
		}
		break;
	case 0: case 3: case 4: case 7:
		for (x = x0; x != x1 + dx; x += dx) {
			tile = Terrain_XYToTile(terrain, x, z0);
			for (z = z0; z != z1 + dz; z += dz) {
				if (tile->hasTexture) {
					position[0] = x << TILE_SHIFT;
					position[2] = z << TILE_SHIFT;
					position[1] = 0;
					RenderTile(terrain, camera, x, z, position, leaf->area != -1);
				}
				tile += terrain->width * dz;
			}
		}
		break;
	}
}

void Terrain_Free(Terrain *t)
{
	long i;

	if (g_CardFlag) {
		Card_FlushLCache();
		Card_FlushWCache();
	} else
		swc_FlushCache();
	if (!t->width) {
		for (i = 0; i < bspListN; i++) {
			if (bspListBSP[i])
				FreeBSPFile(bspListBSP[i]);
			bspListBSP[i] = NULL;
		}
		bspCache_InitLists();
		bspListN = 0;
		Texlist_Purge();
		free(t);
		return;
	}
	free(t->objects);
	free(t->planes);
	free(t->tiles);
	for (i = 0; i < MAX_WALL_IMAGES; i++) {
		if (t->images[i])
			Bitmap_Free(t->images[i]);
	}
	if (t->baseBitmap) {
		Pal16_Free(t->baseBitmap->palette);
		Bitmap_Free(t->baseBitmap);
	}
	for (i = 0; i < t->mipCount; i++)
		if (t->mips[i])
			TerMip_Free(t->mips[i]);
	free(t->mips);
	free(t->textureRotations);
	free(t->textureSources);
	for (i = 0; i < MAX_TILE_PALETTES; i++)
		Pal16_Free(gPalettes[i]);
	for (i = 0; i < bspListN; i++) {
		if (bspListBSP[i])
			FreeBSPFile(bspListBSP[i]);
		bspListBSP[i] = NULL;
	}
	bspCache_InitLists();
	bspListN = 0;
	Texlist_Purge();
	free(t->bsps);
	free(t);
}

void Terrain_MoveObject(Terrain *t, GraphObj *obj, const vec3_t v)
{
	vec3_t pos;
	int z, x;
	short area;

	VectorCopy(v, pos);
	z = (int)(pos[2] / 1024.0f);
	x = (int)(pos[0] / 1024.0f);
	if (x < 0 || x >= t->width || z < 0 || z >= t->height) {
		area = InBSPOnly(pos);
		if (area == -1) {
			obj->visible = 0;
			obj->position[0] = 0;
			obj->position[1] = 0;
			obj->position[2] = 0;
		} else {
			if (obj->tileX != -1 && obj->tileY != -1)
				Tile_RemoveObject(t, obj);
			bsp_move_object(bspListBSP[area], obj, area, pos);
		}
		return;
	}
	if (obj->tileX == x && obj->tileY == z)
		return;
	if (obj->leaf != -1 && obj->area != -1)
		bsp_remove_object(bspListBSP[obj->area], obj);
	if (obj->tileX != -1 && obj->tileY != -1)
		Tile_RemoveObject(t, obj);
	Tile_AddObject(t, obj, x, z);
}

void Terrain_SetAmbient(Terrain *t, GraphObj *obj)
{
	Tile *tile = Terrain_XYToTile(t, obj->tileX, obj->tileY);
	float total;
	int target, i;

	if (!g_CardFlag)
		total = tile->light[TLIGHT_SW][0] + tile->light[TLIGHT_NW][0] +
		    tile->light[TLIGHT_SE][0] + tile->light[TLIGHT_NE][0];
	else
		total = (tile->light[TLIGHT_SW][0] + tile->light[TLIGHT_NW][0] +
		    tile->light[TLIGHT_SE][0] + tile->light[TLIGHT_NE][0]) * 0.125f;
	target = (int)(total * 0.25) + g_tlightadj;
	if (obj->flags & OBJF_FULLBRIGHT)
		obj->ambient = MAX_SHADE;
	else {
		if ((obj->flags & OBJF_STATIC) && !(obj->objID & OBJID_MONSTER)) {
			obj->ambient = target;
			if (obj->ambient > MAX_SHADE)
				obj->ambient = MAX_SHADE;
			if (obj->ambient < 0)
				obj->ambient = 0;
		} else {
			if (target > MAX_SHADE)
				target = MAX_SHADE;
			if (target < 0)
				target = 0;
			target -= obj->ambient;
			if (target > 2)
				target = 2;
			if (target < -2)
				target = -2;
			obj->ambient += target;
			if (obj->ambient > MAX_SHADE)
				obj->ambient = MAX_SHADE;
			if (obj->ambient < 0)
				obj->ambient = 0;
		}
	}
	for (i = 0; i < obj->model->nAttachments; i++)
		if (obj->attachments[i])
			obj->attachments[i]->ambient = obj->ambient;
}

void Tile_AddObject(Terrain *t, GraphObj *obj, short x, short y)
{
	GraphObj **cell, *p;

	obj->tileX = x;
	obj->tileY = y;
	Terrain_SetAmbient(t, obj);
	obj->next = NULL;
	cell = &t->objects[t->width * y + x];
	if (*cell == NULL)
		*cell = obj;
	else {
		p = *cell;
		while (p->next) {
			if (p == obj)
				return;
			p = p->next;
		}
		p->next = obj;
	}
}

void Tile_RemoveObject(Terrain *t, GraphObj *obj)
{
	GraphObj **cell = &t->objects[t->width * obj->tileY + obj->tileX];
	GraphObj *previous;

	if (*cell == obj) {
		*cell = obj->next;
		obj->tileX = -1;
		obj->tileY = -1;
		obj->next = NULL;
		return;
	}
	previous = *cell;
	while (previous->next) {
		if (previous->next == obj) {
			previous->next = obj->next;
			obj->tileX = -1;
			obj->tileY = -1;
			obj->next = NULL;
			return;
		}
		previous = previous->next;
	}
}

void Terrain_FlushObjects(Terrain *t)
{
	memset(t->objects, 0, t->width * t->height * sizeof(*t->objects));
}

int Terrain_LowestTileCornerZ(const Terrain *t, int x, int y, const Tile *tile)
{
	const Tile *diagonal, *right, *lower;
	int h;

	lower = tile + t->width;
	diagonal = tile + t->width + 1;
	right = tile + 1;
	if (x >= t->width - 1)
		diagonal = right = tile;
	if (y >= t->height - 1)
		diagonal = lower = tile;
	h = tile->height;
	if (h > lower->height)
		h = lower->height;
	if (h > right->height)
		h = right->height;
	if (h > diagonal->height)
		h = diagonal->height;
	return h;
}
