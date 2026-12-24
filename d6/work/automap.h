#ifndef WW_AUTOMAP_H
#define WW_AUTOMAP_H

#include "d6types.h"
#include "rect.h"
#include "mathlib.h"
#include "bitmap.h"
#include <stdio.h>
#include "canvas.h"
#include "wbutton.h"

#define LEVELMAP_TYPE (0x4c4d)
#define MAX_WHITERUN (0xffff)
#define MAX_BLACKRUN (0xff)
#define MAPMASK_TYPE (0x534d)

#define AUTOMAP_SIZE (320)
#define AUTOMAP_VIEWDIST (40)
#define MAX_AUTOMAP_ENTRIES (128)
#define ENTRY_RED (0)
#define ENTRY_GREEN (1)
#define ENTRY_BLUE (2)

#define RADAROBJ_RED (0x80000000)
#define RADAROBJ_POSITION (0x7fffffff)
#define RADAROBJ_X(object) ((object) & 0xffff)
#define RADAROBJ_Y(object) (((object) & 0x7fff0000) >> 16)
#define MAKERADAROBJ(x, y) ((x) | ((y) << 16))

#define NUM_TERRBOUNDS (5)
#define MAX_MAPFILES (64)
#define MAX_MAPNAME (32)

#define MAPBLOCK_SIZE (128)
#define MAPBLOCK_SHIFT (7)
#define MAPBLOCK_PITCH (16)
#define MAPBLOCK_MASKSIZE (2048)

struct MapHeader {
	int type;
	int major;
	int minor;
	int revision;
};

struct TerrainBound {
	float level;
	float bsp;
	float map;
	vec3_t first;
	vec3_t second;
};

struct Automap {
	Bitmap *image;
	Bitmap *detail;
	Point extent;
	Bitmap *mask;
	Point viewer;
	Rect bounds;
	int orientation;
	int distance;
	int fov;
	vec3_t first;
	vec3_t second;
	AutomapEntry *markers[MAX_AUTOMAP_ENTRIES];
};

struct Levelmap {
	Automap *current;
	Automap **maps;
	int count;
	int world;
	int bsp;
	int current_index;
};

struct JHPMap {
	MapHeader header;
	FILE *file;
	int count;
	MapRegion *regions;
	MapRegion *current;
	int index;
	int level;
	int bsp;
	int pixelX;
	int pixelY;
	int x;
	int y;
	int orientation;
	int objCount;
	int *objects;
	Bitmap *bigView;
	u8 *visible;
};

typedef struct MapDirectoryEntry {
	vec3_t first;
	vec3_t second;
	int offset;
	int bsp;
} MapDirectoryEntry;

struct AutomapEntry {
	Point position;
	char *text;
	int color;
};

struct MapRegion {
	int imageOffset;
	int imageSize;
	int wallsOffset;
	int wallsSize;
	vec3_t min;
	vec3_t max;
	int bsp;
	int columns;
	int rows;
	int blockSize;
	int wallSize;
	u16 palette[256];
	u16 **walls;
	u8 **fog;
	AutomapEntry *markers[MAX_AUTOMAP_ENTRIES];
};

Button *Automap_LoadMarkers(void);
int Automap_UnloadMarkers(void);
int Automap_LoadFromStream(Automap *map, FILE *file);
void Automap_Draw(Automap *map, Canvas *canvas, Rect screen, Rect source, int option, int selection);
void Automap_SetViewerPosition(Automap *map, Point position);
void Automap_SetViewDistance(Automap *map, int distance);
void Automap_SetFOV(Automap *map, int fov);
void Automap_SetBoundingBox(Automap *map, vec3_t first, vec3_t second, int bsp);
void Automap_RWCToMapC(Automap *map, vec3_t world, Point *p);
int Automap_ValidPos(Automap *map, const vec3_t position);
int Automap_ValidPoint(Automap *map, Point p);
AutomapEntry *AutomapEntry_Create(void);
void AutomapEntry_Free(AutomapEntry *entry);
int Automap_AddEntry(Automap *map, Point position, int color, const char *text);
int Automap_EditMarker(Automap *map, int index, const char *text);
int Automap_MoveMarker(Automap *map, int index, Point position);
int Automap_DeleteMarker(Automap *map, int index);
int Automap_MarkerClick(Automap *map, Point p, char **text);
int Automap_SaveMask(Automap *map, int index, Rect area, const char *name);
int Automap_LoadMask(Automap *map, int index, Rect area, const char *name);
void Automap_LoadMarkerData(Automap *map, int bsp, int index);

#endif
