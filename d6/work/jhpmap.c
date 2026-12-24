#include <windows.h>
#include <io.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "automap.h"
#include "events.h"
#include "graphobj.h"
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "globals.h"
#include "msgreq.h"
#include "olist.h"
#include "pcmodel.h"
#include "scenload.h"
#include "screen.h"
#include "terrain.h"
#include "trig.h"
#include "palette.h"
#include "rgb16.h"
#include "d6pc.h"
#include "jhpmap.h"

#define MAPBLOCK_COLUMNS (3)
#define MAX_MAPBLOCKS (MAPBLOCK_COLUMNS * MAPBLOCK_COLUMNS)
#define MAPBLOCK_RESET (1)
#define MAPBLOCK_LOADED (2)

#define RLE_COUNT (0x7fff)
#define RLE_FILLED (0x8000)

#define COPYBUFFER_SIZE (256)

#define FOG_RADIUS (32.0)
#define VIEW_DISTANCE (32)
#define PI (3.1415926535898)
#define RAYSTEP_X (0)
#define RAYSTEP_Y (1)
#define RAYSTEP_XY (2)

#define QUADRANT_NE (0)
#define QUADRANT_SE (1)
#define QUADRANT_SW (2)
#define QUADRANT_NW (3)

typedef struct {
	int count;
	int unk_0004;
	int unk_0008;
	u8 *steps;
} FogRay;

typedef struct {
	int flags;
	int index;
	MapRegion *region;
	u8 *pixels;
	u8 *fog;
	u8 *wall;
} MapBlock;

JHPMap *g_pJHPMap = NULL;
u16 s_mapColor_RED = 0xf800;
u16 s_mapColor_WHITE = 0xffff;
int g_bMapRadar = 0;
static char iNames[MAX_MAPFILES][MAX_MAPNAME];
static MapBlock s_BlockList[MAX_MAPBLOCKS];
static u16 s_RLETmp[MAPBLOCK_SIZE * MAPBLOCK_SIZE + 1];

#define MAP_BIT(x) (1 << (7 - ((x) & 7)))

static TerrainBound s_LevelDataTerrBounds[NUM_TERRBOUNDS] = {
	{0, 0, 1, {242688, -1024, 272384}, {286720, -14336, 231424}},
	{0, 0, 0, {40960, 256, 123904}, {54272, -14336, 113664}},
	{0, 3, 2, {163840, 8192, 65536}, {177152, -8192, 36864}},
	{0, 3, 1, {163840, 13000, 65536}, {177152, 8192, 36864}},
	{0, 3, 0, {163840, 18000, 65536}, {177152, 13000, 36864}}
};

static int s_iNumFogRays = 0;
static FogRay *s_pFogRays = NULL;

#define ADD_BOUNDS(x,y,z) do { \
	region->min[0] += (x); region->min[1] += (y); region->min[2] += (z); \
	region->max[0] += (x); region->max[1] += (y); region->max[2] += (z); \
} while (0)

#define PROJECT_AXIS(pixel, coordinate, scale, extent) do { \
	coordinate = fabs(coordinate) / scale; \
	pixel = (int)floor(coordinate + 0.5f); \
	if (pixel < 0) pixel = 0; \
	else if (pixel >= extent) pixel = extent - 1; \
} while (0)

static u8 *jhpMap_Decompress(const u16 *encoded, u8 *dest);

static double jhpMap_VecDist(double x, double y)
{
	return sqrt(x * x + y * y);
}

static void jhpMap_CalcRayTable(double radius)
{
	double cosine, distance, slope, across[128], down[128], delta, y, sine, x, angle;
	int down_index, across_count, count, down_count, i, across_index;
	FogRay *ray;
	u8 steps[256];

	distance = 2 * PI * radius / 4;
	s_iNumFogRays = (int)ceil(distance);
	s_pFogRays = D6calloc(s_iNumFogRays, sizeof(FogRay));
	if (!s_pFogRays) {
		D6Debug("Out of memory", 1);
		return;
	}
	delta = PI / 2 / s_iNumFogRays;
	for (angle = 0, i = 0; i < s_iNumFogRays; i++, angle += delta) {
		ray = &s_pFogRays[i];
		sine = sin(angle);
		cosine = cos(angle);
		if (sine == 0) {
			across_count = 0;
			down_count = 0;
			for (y = 1; y < radius; y++)
				down[down_count++] = y;
		} else if (cosine == 0) {
			across_count = 0;
			down_count = 0;
			for (x = 1; x < radius; x++)
				across[across_count++] = x;
		} else {
			slope = cosine / sine;
			for (x = 1, across_count = 0;; x++) {
				y = slope * x;
				distance = jhpMap_VecDist(x, y);
				if (distance >= radius)
					break;
				across[across_count++] = distance;
			}
			slope = sine / cosine;
			for (y = 1, down_count = 0;; y++) {
				x = slope * y;
				distance = jhpMap_VecDist(x, y);
				if (distance >= radius)
					break;
				down[down_count++] = distance;
			}
		}
		down_index = across_index = count = 0;
		for (;;) {
			if (down_index >= down_count) {
				while (across_index < across_count) {
					steps[count++] = RAYSTEP_X;
					across_index++;
				}
				break;
			}
			if (across_index >= across_count) {
				while (down_index < down_count) {
					steps[count++] = RAYSTEP_Y;
					down_index++;
				}
				break;
			}
			if (down[down_index] < across[across_index]) {
				steps[count++] = RAYSTEP_Y;
				down_index++;
			} else if (across[across_index] < down[down_index]) {
				steps[count++] = RAYSTEP_X;
				across_index++;
			} else if (down[down_index] == across[across_index]) {
				steps[count++] = RAYSTEP_XY;
				across_index++;
				down_index++;
			}
		}
		ray->unk_0004 = 0;
		ray->unk_0008 = 0;
		ray->count = count;
		if (ray->count) {
			if (!(ray->steps = D6calloc(ray->count, 1))) {
				D6Debug("Out of memory", 1);
				return;
			}
			memcpy(ray->steps, steps, ray->count);
		} else
			ray->steps = NULL;
	}
	for (i = 0; i < s_iNumFogRays; i++)
		ray = &s_pFogRays[i];
}

static void jhpMap_FreeRayTable(void)
{
	int i;

	if (!s_pFogRays)
		return;
	for (i = 0; i < s_iNumFogRays; i++)
		if (s_pFogRays[i].steps)
			D6free(s_pFogRays[i].steps);
	D6free(s_pFogRays);
	s_pFogRays = NULL;
	s_iNumFogRays = 0;
}

static int jhpMap_ValidPos(MapRegion *region, const vec3_t pos)
{
	int i;

	if (!region)
		return 0;
	for (i = 0; i < 3; i++) {
		if (pos[i] <= region->min[i] || pos[i] > region->max[i])
			return 0;
	}
	return 1;
}

static int jhpMap_CheckSpecialCases(JHPMap *map, int index, const vec3_t pos)
{
	int i;

	for (i = 0; i < NUM_TERRBOUNDS; i++) {
		if (map->level == s_LevelDataTerrBounds[i].level && map->bsp == s_LevelDataTerrBounds[i].bsp &&
		    pos[0] > s_LevelDataTerrBounds[i].first[0] && pos[1] < s_LevelDataTerrBounds[i].first[1] &&
		    pos[2] < s_LevelDataTerrBounds[i].first[2] && pos[0] < s_LevelDataTerrBounds[i].second[0] &&
		    pos[1] > s_LevelDataTerrBounds[i].second[1] && pos[2] > s_LevelDataTerrBounds[i].second[2]) {
			if (index == s_LevelDataTerrBounds[i].map)
				return 1;
			return 0;
		}
	}
	for (i = 0; i < NUM_TERRBOUNDS; i++)
		if (map->level == s_LevelDataTerrBounds[i].level && map->bsp == s_LevelDataTerrBounds[i].bsp &&
		    index == s_LevelDataTerrBounds[i].map)
			return 0;
	return 1;
}

static int jhpMap_FindAutomap(JHPMap *map, const vec3_t pos)
{
	int i;

	map->current = NULL;
	for (i = 0; i < map->count; i++) {
		if (jhpMap_ValidPos(&map->regions[i], pos) &&
		    jhpMap_CheckSpecialCases(map, i, pos)) {
			map->index = i;
			map->current = &map->regions[i];
			return i;
		}
	}
	return -1;
}

static void jhpMap_AdjustMinMax(MapRegion *region)
{
	if (region->bsp == -1)
		return;
	if (region->bsp == -5) {
		ADD_BOUNDS(322560.0f,-6144.0f,105472.0f);
	} else if (region->bsp == -7) {
		ADD_BOUNDS(414720.0f,-55296.0f,154624.0f);
	} else {
		ADD_BOUNDS(bspListBSP[region->bsp]->origin[0], bspListBSP[region->bsp]->origin[1],
			bspListBSP[region->bsp]->origin[2]);
	}
}

static int jhpMap_IsWall(int x, int y)
{
	int col = x >> MAPBLOCK_SHIFT, row = y >> MAPBLOCK_SHIFT;
	MapBlock *block = s_BlockList + row * MAPBLOCK_COLUMNS + col;
	u8 *cell;

	if (block->index < 0)
		return 1;
	y &= MAPBLOCK_SIZE - 1;
	x &= MAPBLOCK_SIZE - 1;
	cell = block->wall + y * MAPBLOCK_PITCH + (x >> 3);
	if (*cell & MAP_BIT(x))
		return 0;
	return 1;
}

static int jhpMap_IsFog(MapRegion *region, int x, int y)
{
	int col = x >> MAPBLOCK_SHIFT;
	int row = y >> MAPBLOCK_SHIFT;
	u8 *bits, *cell;

	if (row < 0 || col < 0 || row >= region->rows || col >= region->columns)
		return 1;
	bits = region->fog[row * region->columns + col];
	x &= MAPBLOCK_SIZE - 1;
	y &= MAPBLOCK_SIZE - 1;
	cell = bits + y * MAPBLOCK_PITCH + (x >> 3);
	if (*cell & MAP_BIT(x))
		return 0;
	return 1;
}

static void jhpMap_SetFogBit(int x, int y)
{
	int col = x >> MAPBLOCK_SHIFT, row = y >> MAPBLOCK_SHIFT;
	MapBlock *block = s_BlockList + row * MAPBLOCK_COLUMNS + col;
	u8 *cell;

	if (block->index < 0)
		return;
	y &= MAPBLOCK_SIZE - 1;
	x &= MAPBLOCK_SIZE - 1;
	cell = block->fog + y * MAPBLOCK_PITCH + (x >> 3);
	*cell |= MAP_BIT(x);
}

static FogRay *jhpMap_GetRayData(int angle, int *quadrant)
{
	int wrapped = angle % (4 * s_iNumFogRays);

	*quadrant = wrapped / s_iNumFogRays;
	wrapped %= s_iNumFogRays;
	return &s_pFogRays[wrapped];
}

static void jhpMap_SetRayStep(unsigned quadrant, int *x, int *y, u8 step)
{
	int dx, dy;

	switch (quadrant) {
	case QUADRANT_NE:
		dx = 1;
		dy = -1;
		break;
	case QUADRANT_SE:
		if (step < RAYSTEP_XY)
			step ^= 1;
		dx = 1;
		dy = 1;
		break;
	case QUADRANT_SW:
		dx = -1;
		dy = 1;
		break;
	case QUADRANT_NW:
		if (step < RAYSTEP_XY)
			step ^= 1;
		dx = -1;
		dy = -1;
		break;
	}
	if (step == RAYSTEP_X)
		*x += dx;
	else if (step == RAYSTEP_Y)
		*y += dy;
	else {
		*x += dx;
		*y += dy;
	}
}

static void jhp_UpdateFogMask(JHPMap *map)
{
	int x, y, quadrant, angle, i, j;
	FogRay *ray;
	u8 *step;

	jhpMap_SetFogBit(map->x, map->y);
	angle = map->orientation;
	for (i = 0; i < s_iNumFogRays; i++, angle++) {
		ray = jhpMap_GetRayData(angle, &quadrant);
		x = map->x;
		y = map->y;
		step = ray->steps;
		j = 0;
		do {
			jhpMap_SetRayStep(quadrant, &x, &y, *step);
			if (jhpMap_IsWall(x, y))
				break;
			jhpMap_SetFogBit(x, y);
			j++;
			step++;
		} while (j < ray->count);
	}
}

static int jhpMap_SetBlocks(JHPMap *map, const vec3_t pos)
{
	MapRegion *region;
	int py, y, i, px, ids[MAX_MAPBLOCKS], height, x, width, j, index;
	u8 *buffer;
	float step;
	vec3_t offset;
	MapBlock *block;

	if (!map->current)
		return 0;
	region = map->current;
	width = region->columns * MAPBLOCK_SIZE;
	height = region->rows * MAPBLOCK_SIZE;
	offset[0] = region->min[0];
	offset[1] = 0;
	offset[2] = region->max[2];
	VectorSubtract(pos, offset, offset);
	step = (region->max[0] - region->min[0]) / width;
	offset[0] = fabs(offset[0]) / step;
	px = (int)floor(offset[0] + 0.5f);
	if (px < 0)
		px = 0;
	else if (px >= width)
		px = width - 1;
	step = (region->max[2] - region->min[2]) / height;
	offset[2] = fabs(offset[2]) / step;
	py = (int)floor(offset[2] + 0.5f);
	if (py < 0)
		py = 0;
	else if (py >= height)
		py = height - 1;
	map->pixelX = px;
	map->pixelY = py;
	map->x = MAPBLOCK_SIZE + (px & (MAPBLOCK_SIZE - 1));
	map->y = MAPBLOCK_SIZE + (py & (MAPBLOCK_SIZE - 1));
	px >>= MAPBLOCK_SHIFT;
	py >>= MAPBLOCK_SHIFT;
	i = 0;
	for (y = py - 1; y <= py + 1; y++) {
		for (x = px - 1; x <= px + 1; x++) {
			if (y < 0 || x < 0 || y >= region->rows || x >= region->columns)
				ids[i++] = -1;
			else
				ids[i++] = y * region->columns + x;
		}
	}
	for (i = 0; i < MAX_MAPBLOCKS; i++)
		s_BlockList[i].flags &= ~MAPBLOCK_LOADED;
	for (i = 0; i < MAX_MAPBLOCKS; i++) {
		for (j = 0; j < MAX_MAPBLOCKS; j++) {
			if (s_BlockList[j].region == region && ids[i] != -1 && s_BlockList[j].index == ids[i]) {
				if (j != i) {
					buffer = s_BlockList[i].pixels;
					s_BlockList[i].pixels = s_BlockList[j].pixels;
					s_BlockList[j].pixels = buffer;
					buffer = s_BlockList[i].wall;
					s_BlockList[i].wall = s_BlockList[j].wall;
					s_BlockList[j].wall = buffer;
					buffer = s_BlockList[i].fog;
					s_BlockList[i].fog = s_BlockList[j].fog;
					s_BlockList[j].fog = buffer;
					index = s_BlockList[i].index;
					s_BlockList[i].index = s_BlockList[j].index;
					s_BlockList[j].index = index;
					s_BlockList[i].flags |= MAPBLOCK_LOADED;
				}
				s_BlockList[i].flags |= MAPBLOCK_LOADED;
			}
		}
	}
	for (i = 0, block = s_BlockList; i < MAX_MAPBLOCKS; i++, block++) {
		block->index = ids[i];
		block->region = region;
		if (!(block->flags & MAPBLOCK_LOADED) && block->index != -1) {
			fseek(map->file, region->imageOffset + region->blockSize * ids[i], SEEK_SET);
			fread(block->pixels, 1, region->blockSize, map->file);
			jhpMap_Decompress(region->walls[block->index], block->wall);
			block->fog = region->fog[block->index];
		}
	}
	jhp_UpdateFogMask(map);
	return 1;
}

static u8 *jhpMap_Decompress(const u16 *encoded, u8 *dest)
{
	u8 *dst = dest;
	const u16 *in = encoded;
	int at = 0, i, count, filled, bit;

	while (*in) {
		count = *in & RLE_COUNT;
		filled = (*in & RLE_FILLED) != 0;
		for (i = 0; i < count; i++, at++) {
			bit = 7 - (at & 7);
			if (filled)
				*dst |= 1 << bit;
			else
				*dst &= ~(1 << bit);
			if (bit == 0)
				dst++;
		}
		in++;
	}
	return dst;
}

static u16 *jhpMap_CompressAlloc(const u8 *in, int size, int *bytes)
{
	const u8 *src;
	u16 *out, *copy;
	int i, count, current, value, bit;

	src = in;
	out = s_RLETmp;
	*bytes = 0;
	count = 0;
	current = (*in & 0x80) != 0;

	for (i = 0; i < (size << 3); i++) {
		bit = 7 - (i & 7);
		value = (*src & (1 << bit)) != 0;
		if (value != current) {
			*out = current ? RLE_FILLED : 0;
			*out++ |= count;
			*bytes += 2;
			current = value;
			count = 0;
		}
		count++;
		if (bit == 0)
			src++;
	}

	*out = current ? RLE_FILLED : 0;
	*out++ |= count;
	*bytes += 2;
	*out = 0;
	*bytes += 2;
	copy = D6calloc(*bytes >> 1, sizeof(*copy));
	if (!copy) {
		D6Debug("Out of memory", 1);
		return NULL;
	}
	memcpy(copy, s_RLETmp, *bytes);
	return copy;
}

static u16 *jhpMap_Compress(const u8 *in, int size, int *bytes)
{
	const u8 *src;
	u16 *out;
	int i, count, current, value, bit;

	src = in;
	out = s_RLETmp;
	*bytes = 0;
	count = 0;
	current = (*in & 0x80) != 0;

	for (i = 0; i < (size << 3); i++) {
		bit = 7 - (i & 7);
		value = (*src & (1 << bit)) != 0;
		if (value != current) {
			*out = current ? RLE_FILLED : 0;
			*out++ |= count;
			*bytes += 2;
			current = value;
			count = 0;
		}
		count++;
		if (bit == 0)
			src++;
	}

	*out = current ? RLE_FILLED : 0;
	*out++ |= count;
	*bytes += 2;
	*out = 0;
	*bytes += 2;
	return s_RLETmp;
}

static int jhpMap_ClipRectToBlock(MapBlock *block, Point *min, Point *max)
{
	int right, bottom, row, col;
	Point first;

	if (block->index == -1)
		return 0;
	row = block->index / block->region->columns;
	col = block->index - row * block->region->columns;
	first.x = col * MAPBLOCK_SIZE;
	first.y = row * MAPBLOCK_SIZE;
	right = first.x + MAPBLOCK_SIZE;
	bottom = first.y + MAPBLOCK_SIZE;
	if (min->x >= right || min->y >= bottom || max->x <= first.x || max->y <= first.y)
		return 0;
	if (min->x < first.x)
		min->x = first.x;
	if (min->y < first.y)
		min->y = first.y;
	if (max->x > right)
		max->x = right;
	if (max->y > bottom)
		max->y = bottom;
	return 1;
}

static void jhpMap_DrawSpan(u16 *dst, const u8 *src, const u16 *palette,
	const u8 *a, const u8 *b, int bit, int count)
{
	do {
		if ((*a & (1 << bit)) && (*b & (1 << bit)))
			*dst = palette[*src];
		dst++;
		src++;
		if (--bit < 0) {
			bit = 7;
			a++;
			b++;
		}
	} while (--count);
}

static void jhpMap_DrawBlock(MapBlock *block, u16 *palette, Canvas *canvas, Point *dst,
	Point *src, Size *size)
{
	u8 *pixels = block->pixels + MAPBLOCK_SIZE * src->y + src->x;
	u8 *walls, *fog;
	u8 *line = canvas->surface + dst->y * canvas->pitch + dst->x * 2;
	int bit;

	walls = block->wall + MAPBLOCK_PITCH * src->y + (src->x >> 3);
	fog = block->fog + MAPBLOCK_PITCH * src->y + (src->x >> 3);
	bit = 7 - (src->x & 7);
	while (size->height > 0) {
		jhpMap_DrawSpan((u16 *)line, pixels, palette, walls, fog, bit, size->width);
		walls += MAPBLOCK_PITCH;
		line += canvas->pitch;
		fog += MAPBLOCK_PITCH;
		pixels += MAPBLOCK_SIZE;
		size->height--;
	}
}

static void jhpMap_ClearFogData(JHPMap *map)
{
	int i, j, count;
	MapRegion *region;

	for (i = 0; i < map->count; i++) {
		region = &map->regions[i];
		count = region->columns * region->rows;
		for (j = 0; j < count; j++)
			memset(region->fog[j], 0, MAPBLOCK_MASKSIZE);
	}
}

static void jhpMap_SaveFogTempFile(JHPMap *map)
{
	char name[64];
	int i, j, count, bytes;
	FILE *file;
	MapRegion *region;
	u16 *encoded;

	sprintf(name, "maps/lm%db%d.fog", map->level, map->bsp);
	file = fopen(name, "wb");
	if (!file) {
		sprintf(zStr, "Couldn't open file %s", name);
		D6Debug(zStr, 1);
		return;
	}
	for (i = 0; i < map->count; i++) {
		region = &map->regions[i];
		count = region->columns * region->rows;
		for (j = 0; j < count; j++) {
			encoded = jhpMap_Compress(region->fog[j], MAPBLOCK_MASKSIZE, &bytes);
			fwrite(&bytes, sizeof(bytes), 1, file);
			fwrite(encoded, sizeof(u16), bytes >> 1, file);
		}
	}
	fclose(file);
}

static void jhpMap_ReadFogTempFile(JHPMap *map)
{
	int j, bytes, count, i;
	FILE *file;
	char name[64];
	MapRegion *region;

	sprintf(name, "maps/lm%db%d.fog", map->level, map->bsp);
	file = fopen(name, "rb");
	if (!file) {
		jhpMap_ClearFogData(map);
		return;
	}
	for (i = 0; i < map->count; i++) {
		region = &map->regions[i];
		count = region->columns * region->rows;
		for (j = 0; j < count; j++) {
			fread(&bytes, sizeof(bytes), 1, file);
			fread(s_RLETmp, sizeof(u16), bytes >> 1, file);
			jhpMap_Decompress(s_RLETmp, region->fog[j]);
		}
	}
	fclose(file);
}

static int jhpMap_AddEntry(MapRegion *region, Point pos, int color, const char *text)
{
	int width, height, i;

	i = 0;
	width = region->columns * MAPBLOCK_SIZE;
	height = region->rows * MAPBLOCK_SIZE;
	if (pos.x < 0 || pos.y < 0 || pos.x >= width || pos.y >= height)
		return -2;
	while (region->markers[i] && i < MAX_AUTOMAP_ENTRIES)
		i++;
	if (i < MAX_AUTOMAP_ENTRIES) {
		region->markers[i] = AutomapEntry_Create();
		region->markers[i]->text = D6calloc(strlen(text) + 1, 1);
		if (!region->markers[i]->text) {
			D6Debug("Out of memory", 1);
			return -2;
		}
		strcpy(region->markers[i]->text, text);
		region->markers[i]->position.x = pos.x;
		region->markers[i]->position.y = pos.y;
		region->markers[i]->color = color;
		return i;
	}
	return -1;
}

static void jhpMap_SaveMarkerTempFile(JHPMap *map)
{
	MapRegion *region;
	int marker, i, count, color;
	FILE *file;
	long j;
	char name[64], text[256];
	Point pos;

	sprintf(name, "maps/lm%db%d.mrk", map->level, map->bsp);
	file = fopen(name, "wb");
	if (!file) {
		sprintf(zStr, "Couldn't open file %s", name);
		D6Debug(zStr, 1);
		return;
	}
	for (i = 0; i < map->count; i++) {
		region = &map->regions[i];
		count = 0;
		for (j = 0; j < MAX_AUTOMAP_ENTRIES; j++)
			if (region->markers[j])
				count++;
		fwrite(&count, sizeof(count), 1, file);
		if (count) {
			for (marker = 0; marker < MAX_AUTOMAP_ENTRIES; marker++) {
				if (region->markers[marker]) {
					pos = region->markers[marker]->position;
					color = region->markers[marker]->color;
					strcpy(text, region->markers[marker]->text);
					fwrite(&pos, sizeof(pos), 1, file);
					fwrite(&color, sizeof(color), 1, file);
					fwrite(text, sizeof(text), 1, file);
				}
			}
		}
	}
	fclose(file);
}

static void jhpMap_ReadMarkerTempFile(JHPMap *map)
{
	char name[64], text[256];
	FILE *file;
	MapRegion *region;
	int i, j, count, color;
	Point pos;

	sprintf(name, "maps/lm%db%d.mrk", map->level, map->bsp);
	file = fopen(name, "rb");
	if (!file) {
		return;
	}
	for (i = 0; i < map->count; i++) {
		region = &map->regions[i];
		fread(&count, sizeof(count), 1, file);
		for (j = 0; j < count; j++) {
			fread(&pos, sizeof(pos), 1, file);
			fread(&color, sizeof(color), 1, file);
			fread(text, sizeof(text), 1, file);
			jhpMap_AddEntry(region, pos, color, text);
		}
	}
	fclose(file);
}

static void jhpMap_Handle555(u16 *palette, int format)
{
	int i, r, g, b, red = format % 1000 / 100, green = format % 100 / 10, blue = format % 10;

	if (red == 5 && green == 6 && blue == 5)
		return;
	for (i = 0; i < NUM_COLORS; i++) {
		r = (palette[i] >> 11) & 31;
		g = (palette[i] >> 5) & 63;
		b = palette[i] & 31;
		if (blue > 5)
			b <<= blue - 5;
		else if (blue < 5)
			b >>= 5 - blue;
		if (green > 6)
			g <<= green - 6;
		else if (green < 6)
			g >>= 6 - green;
		if (red > 5)
			r <<= red - 5;
		else if (red < 5)
			r >>= 5 - red;
		palette[i] = b | (g << blue) | (r << (blue + green));
	}
}

static int jhpMap_IsVisible(int x, int y)
{
	int stride = MAPBLOCK_PITCH * g_pJHPMap->current->columns;
	u8 *cell;

	cell = g_pJHPMap->visible + y * stride + (x >> 3);
	return (*cell & MAP_BIT(x)) != 0;
}

static void jhpMap_ResetBlocks(void)
{
	int i;
	MapBlock *b;

	for (i = 0; i < MAX_MAPBLOCKS; i++) {
		b = &s_BlockList[i];
		b->flags = MAPBLOCK_RESET;
		b->index = -1;
		b->region = NULL;
		b->fog = NULL;
	}
}

void jhpMap_ResetFogMasks(void)
{
	WIN32_FIND_DATAA found;
	char path[64];
	HANDLE handle;
	int i, count = 0;

	handle = FindFirstFileA("maps/*.fog", &found);
	if (handle != INVALID_HANDLE_VALUE) {
		do {
			strcpy(iNames[count++], found.cFileName);
		} while (FindNextFileA(handle, &found) == 1);
		FindClose(handle);
		for (i = 0; i < count; i++) {
			strcpy(path, "maps/");
			strcat(path, iNames[i]);
			remove(path);
		}
	}
}

void jhpMap_DeleteMarkerDataFiles(void)
{
	WIN32_FIND_DATAA found;
	char path[64];
	HANDLE handle;
	int i, count = 0;

	handle = FindFirstFileA("maps/*.mrk", &found);
	if (handle != INVALID_HANDLE_VALUE) {
		do {
			strcpy(iNames[count++], found.cFileName);
		} while (FindNextFileA(handle, &found) == 1);
		FindClose(handle);
		for (i = 0; i < count; i++) {
			strcpy(path, "maps/");
			strcat(path, iNames[i]);
			remove(path);
		}
	}
}

JHPMap *jhpMap_Create(int level, int bsp)
{
	u8 buffer[MAPBLOCK_MASKSIZE];
	int i, j, size;
	long saved;
	JHPMap *map;
	MapRegion *region;
	char path[64];
	FILE *file;

	sprintf(path, "maps/lm%db%d.lm", level, bsp);
	file = fopen(path, "rb");
	if (!file) {
		sprintf(zStr, "Couldn't open file %s", path);
		D6Debug(zStr, 1);
		return NULL;
	}
	map = D6calloc(1, sizeof(*map));
	if (!map) {
		D6Debug("Out of memory", 1);
		fclose(file);
		return NULL;
	}
	memset(map, 0, sizeof(*map));
	fread(&map->header, sizeof(map->header), 1, file);
	if (map->header.type != LEVELMAP_TYPE) {
		D6Debug("Incorrect map type", 1);
		fclose(file);
		return NULL;
	}
	fread(&map->count, sizeof(map->count), 1, file);
	if (!(map->regions = D6calloc(map->count, sizeof(MapRegion)))) {
		D6Debug("Out of memory", 1);
		fclose(file);
		return NULL;
	}
	for (i = 0; i < map->count; i++) {
		region = &map->regions[i];
		fread(region, offsetof(MapRegion, walls), 1, file);
		jhpMap_Handle555(region->palette, gRGBBitsType);
		saved = ftell(file);
		jhpMap_AdjustMinMax(region);
		for (j = 0; j < MAX_AUTOMAP_ENTRIES; j++)
			region->markers[j] = NULL;
		if (!(region->walls = D6calloc(region->columns * region->rows, sizeof(*region->walls)))) {
			D6Debug("Out of memory", 1);
			fclose(file);
			return NULL;
		}
		fseek(file, region->wallsOffset, SEEK_SET);
		for (j = 0; j < region->columns * region->rows; j++) {
			fread(buffer, 1, region->wallSize, file);
			region->walls[j] = jhpMap_CompressAlloc(buffer, region->wallSize, &size);
		}
		if (!(region->fog = D6calloc(region->columns * region->rows, sizeof(*region->fog)))) {
			D6Debug("Out of memory", 1);
			fclose(file);
			return NULL;
		}
		for (j = 0; j < region->columns * region->rows; j++) {
			if (!(region->fog[j] = D6calloc(MAPBLOCK_MASKSIZE, 1))) {
				D6Debug("Out of memory", 1);
				fclose(file);
				return NULL;
			}
		}
		fseek(file, saved, SEEK_SET);
	}
	map->file = file;
	map->bigView = NULL;
	map->level = level;
	map->bsp = bsp;
	map->visible = NULL;
	jhpMap_ReadFogTempFile(map);
	jhpMap_ReadMarkerTempFile(map);
	jhpMap_ResetBlocks();
	if (gRGBBitsType == RGB_555) {
		s_mapColor_RED = 0x7c00;
		s_mapColor_WHITE = 0x7fff;
	}
	if (g_CardFlag)
		s_mapColor_WHITE = PCMMaskVal;
	return map;
}

void jhpMap_Destroy(JHPMap *map)
{
	int i, j;
	MapRegion *region;

	if (!map)
		return;
	jhpMap_SaveFogTempFile(map);
	jhpMap_SaveMarkerTempFile(map);
	for (i = 0, region = map->regions; i < map->count; i++, region++) {
		for (j = 0; j < MAX_AUTOMAP_ENTRIES; j++)
			AutomapEntry_Free(region->markers[j]);
		for (j = 0; j < region->columns * region->rows; j++) {
			D6free(region->walls[j]);
			region->walls[j] = NULL;
			D6free(region->fog[j]);
			region->fog[j] = NULL;
		}
		D6free(region->walls);
		region->walls = NULL;
		D6free(region->fog);
		region->fog = NULL;
	}
	if (map->file)
		fclose(map->file);
	D6free(map->regions);
	D6free(map);
	jhpMap_ResetBlocks();
}

void jhpMap_UpdateMapPos(JHPMap *map, const vec3_t pos)
{
	if (!map)
		return;
	if (map->current &&
	    (!jhpMap_ValidPos(map->current, pos) ||
	     !jhpMap_CheckSpecialCases(map, map->index, pos))) {
		map->current = NULL;
		map->index = -1;
	}
	if (!map->current) {
		jhpMap_FindAutomap(map, pos);
		if (!map->current)
			return;
	}
	jhpMap_SetBlocks(map, pos);
}

void jhpMap_InitBlocks(void)
{
	int i;
	MapBlock *b;
	u8 *buffer;

	for (i = 0; i < MAX_MAPBLOCKS; i++) {
		b = &s_BlockList[i];
		buffer = D6calloc(MAPBLOCK_SIZE * MAPBLOCK_SIZE, 1);
		b->pixels = buffer;
		if (!buffer) {
			sprintf(zStr, "jhpMap_InitBlocks(): Out of memory");
			D6Debug(zStr, 1);
			return;
		}
		buffer = D6calloc(MAPBLOCK_MASKSIZE, 1);
		b->wall = buffer;
		if (!buffer) {
			sprintf(zStr, "jhpMap_InitBlocks(): Out of memory");
			D6Debug(zStr, 1);
			return;
		}
		b->index = -1;
		b->flags = MAPBLOCK_RESET;
		b->region = NULL;
		b->fog = NULL;
	}
	jhpMap_CalcRayTable(FOG_RADIUS);
}

void jhpMap_FreeBlocks(void)
{
	int i;
	MapBlock *b;

	jhpMap_FreeRayTable();
	for (i = 0; i < MAX_MAPBLOCKS; i++) {
		b = &s_BlockList[i];
		if (b->pixels)
			D6free(b->pixels);
		if (b->wall)
			D6free(b->wall);
		b->pixels = NULL;
		b->wall = NULL;
		b->fog = NULL;
		b->region = NULL;
		b->index = -1;
		b->flags = 0;
	}
}

static int jhpMap_ObjectFilter(GraphObj *obj, vec3_t pos, u16 *color)
{
	int id;
	PropRec *prop;

	if (!obj)
		return 0;
	if (obj->objID & OBJID_PROP) {
		VectorCopy(obj->position, pos);
		*color = s_mapColor_WHITE;
		id = obj->objID & OBJID_INDEX;
		if (!gTerrObj[id])
			return 0;
		prop = Prop[gTerrObjData[id]];
		if (!(prop->flags & PROPF_SELECT) && !(prop->flags & PROPF_SWITCH) && !(prop->flags & PROPF_FOUNTAIN) &&
		    !(prop->flags & PROPF_CHEST) && !(prop->flags & PROPF_SMASH))
			return 0;
	} else if (obj->objID & OBJID_ITEM) {
		VectorCopy(obj->position, pos);
		*color = s_mapColor_WHITE;
	} else if (obj->objID & OBJID_MONSTER) {
		id = obj->objID & OBJID_INDEX;
		if (id < MAX_PC)
			return 0;
		if (!gMonster[id].active || gMonster[id].status >= STATUS_DEAD || (gMonster[id].flags & MONF_FOLLOWER) ||
		    gMonster[id].mode == MODE_HOLD)
			return 0;
		*color = s_mapColor_RED;
		VectorCopy(gMonster[id].position, pos);
	}
	return 1;
}

void jhpMap_ShowWizObjects(JHPMap *map, Canvas *canvas, const vec3_t world, Rect view, Size size)
{
	GraphObj *obj;
	u8 *screen;
	int height, sx, width, cy, cx;
	long x;
	vec3_t pos, origin;
	float step[2];
	int sy, top, y, left;
	u16 color;
	MapRegion *region;

	if (!g_bMapRadar)
		return;
	if (!map->current)
		return;
	screen = canvas->surface + view.top * canvas->pitch + 2 * view.left;
	region = map->current;
	width = region->columns * MAPBLOCK_SIZE;
	height = region->rows * MAPBLOCK_SIZE;
	step[0] = (region->max[0] - region->min[0]) / width;
	step[1] = (region->max[2] - region->min[2]) / height;
	origin[0] = region->min[0];
	origin[1] = 0;
	origin[2] = region->max[2];
	left = map->pixelX - (size.width >> 1);
	top = map->pixelY - (size.height >> 1);
	OListXZ(world, &cx, &cy);
	for (y = cy - 1; y <= cy + 1; y++) {
		if (y < 0 || y >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, y); obj; obj = FindOListNext(obj)) {
				if (!jhpMap_ObjectFilter(obj, pos, &color) || !jhpMap_ValidPos(region, pos))
					continue;
				VectorSubtract(pos, origin, pos);
				pos[0] = fabs(pos[0]) / step[0];
				sx = (int)(float)floor(pos[0] + 0.5f);
				if (sx < 0)
					sx = 0;
				else if (sx >= width)
					sx = width - 1;
				pos[2] = fabs(pos[2]) / step[1];
				sy = (int)(float)floor(pos[2] + 0.5f);
				if (sy < 0)
					sy = 0;
				else if (sy >= height)
					sy = height - 1;
				if (jhpMap_IsFog(region, sx, sy))
					continue;
				sx -= left;
				sy -= top;
				if (sx >= 0 && sx < size.width && sy >= 0 && sy < size.height)
					*(u16 *)(screen + sy * canvas->pitch + sx * 2) = color;
			}
		}
	}
}

static void jhpMap_RecordObjects(JHPMap *map)
{
	MapRegion *region;
	int width, height, sx, sy;
	float step[2];
	vec3_t origin, pos;
	u16 color;
	int i, encoded, count = 0;

	if (!map->current || !map->objects)
		return;
	region = map->current;

	width = region->columns << MAPBLOCK_SHIFT;
	height = region->rows << MAPBLOCK_SHIFT;
	step[0] = (region->max[0] - region->min[0]) / width;
	step[1] = (region->max[2] - region->min[2]) / height;
	origin[0] = region->min[0];
	origin[1] = 0;
	origin[2] = region->max[2];

	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (count >= map->objCount)
			return;
		if (!gTerrObj[i])
			continue;
		if (!jhpMap_ObjectFilter(gTerrObj[i], pos, &color) || !jhpMap_ValidPos(region, pos))
			continue;
		VectorSubtract(pos, origin, pos);
		PROJECT_AXIS(sx, pos[0], step[0], width);
		PROJECT_AXIS(sy, pos[2], step[1], height);
		if (jhpMap_IsFog(region, sx, sy))
			continue;
		encoded = MAKERADAROBJ(sx, sy);
		if (color == s_mapColor_RED)
			encoded |= RADAROBJ_RED;
		else
			encoded &= RADAROBJ_POSITION;
		map->objects[count++] = encoded;
	}

	for (i = 0; i < gCreaturesN; i++) {
		if (count >= map->objCount)
			return;
		if (!jhpMap_ObjectFilter(gMonster[i].object, pos, &color) || !jhpMap_ValidPos(region, pos))
			continue;
		VectorSubtract(pos, origin, pos);
		PROJECT_AXIS(sx, pos[0], step[0], width);
		PROJECT_AXIS(sy, pos[2], step[1], height);
		if (jhpMap_IsFog(region, sx, sy))
			continue;
		encoded = MAKERADAROBJ(sx, sy);
		if (color == s_mapColor_RED)
			encoded |= RADAROBJ_RED;
		else
			encoded &= RADAROBJ_POSITION;
		map->objects[count++] = encoded;
	}
}

static void jhpMap_CountObjects(JHPMap *map)
{
	MapRegion *region;
	int width, height, sx, sy, i;
	float step[2];
	vec3_t pos, origin;
	u16 color;

	if (!map->current)
		return;
	map->objCount = 0;
	region = map->current;

	width = region->columns << MAPBLOCK_SHIFT;
	height = region->rows << MAPBLOCK_SHIFT;
	step[0] = (region->max[0] - region->min[0]) / width;
	step[1] = (region->max[2] - region->min[2]) / height;
	origin[0] = region->min[0];
	origin[1] = 0;
	origin[2] = region->max[2];

	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (!gTerrObj[i])
			continue;
		if (!jhpMap_ObjectFilter(gTerrObj[i], pos, &color) || !jhpMap_ValidPos(region, pos))
			continue;
		VectorSubtract(pos, origin, pos);
		PROJECT_AXIS(sx, pos[0], step[0], width);
		PROJECT_AXIS(sy, pos[2], step[1], height);
		if (jhpMap_IsFog(region, sx, sy))
			continue;
		map->objCount++;
	}

	for (i = 0; i < gCreaturesN; i++) {
		if (!jhpMap_ObjectFilter(gMonster[i].object, pos, &color) || !jhpMap_ValidPos(region, pos))
			continue;
		VectorSubtract(pos, origin, pos);
		PROJECT_AXIS(sx, pos[0], step[0], width);
		PROJECT_AXIS(sy, pos[2], step[1], height);
		if (jhpMap_IsFog(region, sx, sy))
			continue;
		map->objCount++;
	}
}

void jhpMap_DrawWizardEye(JHPMap *map, Canvas *canvas, Rect view, Size size)
{
	Point dst, extent, high, low;
	int i, row, col;
	int halfW, halfH;
	MapRegion *region;
	MapBlock *block;

	if (!map->current)
		return;
	halfW = size.width >> 1;
	halfH = size.height >> 1;
	for (i = 0; i < MAX_MAPBLOCKS; i++) {
		block = &s_BlockList[i];
		region = block->region;
		if (region != map->current)
			continue;
		low.x = map->pixelX - halfW;
		low.y = map->pixelY - halfH;
		high.x = low.x + size.width;
		high.y = low.y + size.height;
		if (!jhpMap_ClipRectToBlock(block, &low, &high))
			continue;
		extent.x = high.x - low.x;
		extent.y = high.y - low.y;
		dst.x = map->pixelX - halfW;
		dst.x = low.x - dst.x;
		dst.x += view.left;
		dst.y = map->pixelY - halfH;
		dst.y = low.y - dst.y;
		dst.y += view.top;
		row = block->index / region->columns;
		col = block->index - region->columns * row;
		low.x -= col * MAPBLOCK_SIZE;
		low.y -= row * MAPBLOCK_SIZE;
		jhpMap_DrawBlock(block, region->palette, canvas, &dst, &low, &extent);
	}
}

void jhpMap_SetViewerOrientation(JHPMap *map, int heading)
{
	float fraction;

	heading = (heading - ANGLE_45) & ANGLE_MASK;
	fraction = heading * (1.0f / ANGLE_360);
	map->orientation = (int)((s_iNumFogRays * 4.0f) * fraction);
}

void jhpMap_WriteAllFogMasks(FILE *archive)
{
	long count = 0;
	char path[64], buffer[COPYBUFFER_SIZE];
	HANDLE handle;
	int i, left, sizes[MAX_MAPFILES], bytes;
	FILE *file;
	WIN32_FIND_DATAA found;

	handle = FindFirstFileA("maps/*.fog", &found);
	if (handle != INVALID_HANDLE_VALUE) {
		do {
			strcpy(iNames[count], found.cFileName);
			sizes[count] = found.nFileSizeHigh * MAXDWORD + found.nFileSizeLow;
			count++;
		} while (FindNextFileA(handle, &found) == 1);
	}
	FindClose(handle);
	fwrite(&count, sizeof(count), 1, archive);
	if (count) {
		fwrite(sizes, sizeof(sizes[0]), count, archive);
		for (i = 0; i < count; i++) {
			fwrite(iNames[i], 1, sizeof(iNames[i]), archive);
			strcpy(path, "maps/");
			strcat(path, iNames[i]);
			file = fopen(path, "rb");
			if (!file) {
				sprintf(buffer, "Open File Error on %s", iNames[i]);
				D6Debug(buffer, 1);
			}
			left = sizes[i];
			while (left > 0) {
				bytes = left > COPYBUFFER_SIZE ? COPYBUFFER_SIZE : left;
				fread(buffer, 1, bytes, file);
				fwrite(buffer, 1, bytes, archive);
				left -= bytes;
			}
			fclose(file);
		}
	}
}

void jhpMap_ReadAllFogMasks(FILE *archive)
{
	int count = 0;
	int sizes[MAX_MAPFILES], i, left, bytes;
	char path[64], name[64], buffer[COPYBUFFER_SIZE];
	FILE *file;

	fread(&count, sizeof(count), 1, archive);
	if (count) {
		for (i = 0; i < count; i++)
			fread(&sizes[i], sizeof(sizes[i]), 1, archive);
		for (i = 0; i < count; i++) {
			fread(name, 1, MAX_MAPNAME, archive);
			strcpy(path, "maps/");
			strcat(path, name);
			file = fopen(path, "wb");
			if (!file) {
				sprintf(buffer, "Create File Error on %s", name);
				D6Debug(buffer, 1);
			}
			left = sizes[i];
			while (left > 0) {
				bytes = left > COPYBUFFER_SIZE ? COPYBUFFER_SIZE : left;
				fread(buffer, 1, bytes, archive);
				fwrite(buffer, 1, bytes, file);
				left -= bytes;
			}
			fclose(file);
		}
	}
}

void jhpMap_WriteAllMarkers(FILE *archive)
{
	long count = 0;
	char path[64], buffer[COPYBUFFER_SIZE];
	HANDLE handle;
	int i, left, sizes[MAX_MAPFILES], bytes;
	FILE *file;
	WIN32_FIND_DATAA found;

	handle = FindFirstFileA("maps/*.mrk", &found);
	if (handle != INVALID_HANDLE_VALUE) {
		do {
			strcpy(iNames[count], found.cFileName);
			sizes[count] = found.nFileSizeHigh * MAXDWORD + found.nFileSizeLow;
			count++;
		} while (FindNextFileA(handle, &found) == 1);
	}
	FindClose(handle);
	fwrite(&count, sizeof(count), 1, archive);
	if (count) {
		fwrite(sizes, sizeof(sizes[0]), count, archive);
		for (i = 0; i < count; i++) {
			fwrite(iNames[i], 1, sizeof(iNames[i]), archive);
			strcpy(path, "maps/");
			strcat(path, iNames[i]);
			file = fopen(path, "rb");
			if (!file) {
				sprintf(buffer, "Open File Error on %s", iNames[i]);
				D6Debug(buffer, 1);
			}
			left = sizes[i];
			while (left > 0) {
				bytes = left > COPYBUFFER_SIZE ? COPYBUFFER_SIZE : left;
				fread(buffer, 1, bytes, file);
				fwrite(buffer, 1, bytes, archive);
				left -= bytes;
			}
			fclose(file);
		}
	}
}

void jhpMap_ReadAllMarkers(FILE *archive)
{
	int count = 0;
	int sizes[MAX_MAPFILES], i, left, bytes;
	char path[64], name[64], buffer[COPYBUFFER_SIZE];
	FILE *file;

	fread(&count, sizeof(count), 1, archive);
	if (count) {
		for (i = 0; i < count; i++)
			fread(&sizes[i], sizeof(sizes[i]), 1, archive);
		for (i = 0; i < count; i++) {
			fread(name, 1, MAX_MAPNAME, archive);
			strcpy(path, "maps/");
			strcat(path, name);
			file = fopen(path, "wb");
			if (!file) {
				sprintf(buffer, "Create File Error on %s", name);
				D6Debug(buffer, 1);
			}
			left = sizes[i];
			while (left > 0) {
				bytes = left > COPYBUFFER_SIZE ? COPYBUFFER_SIZE : left;
				fread(buffer, 1, bytes, archive);
				fwrite(buffer, 1, bytes, file);
				left -= bytes;
			}
			fclose(file);
		}
	}
}

int jhpMap_InitBigView(JHPMap *map)
{
	MapRegion *region;
	Bitmap *bitmap;
	int x, y, i, j, pixels, pitch;
	u8 *line, *fog;

	if (!map)
		return 0;
	if (map->bigView || map->visible || !map->current || map->objects)
		return 0;
	region = map->current;
	map->bigView = D6calloc(1, sizeof(Bitmap));
	bitmap = map->bigView;
	pixels = (region->columns << MAPBLOCK_SHIFT) * (region->rows << MAPBLOCK_SHIFT);
	bitmap->surface = D6calloc(pixels, 1);
	bitmap->palette = D6calloc(1, sizeof(Pal16));
	memcpy(bitmap->palette->shade[MAX_SHADE], region->palette, sizeof(region->palette));
	bitmap->size.height = region->rows << MAPBLOCK_SHIFT;
	bitmap->size.width = region->columns << MAPBLOCK_SHIFT;
	for (y = 0; y < region->rows; y++) {
		for (x = 0; x < region->columns; x++) {
			line = bitmap->surface + bitmap->size.width * (y * MAPBLOCK_SIZE) + x * MAPBLOCK_SIZE;
			fseek(map->file, region->imageOffset + (y * region->columns + x) * region->blockSize, SEEK_SET);
			for (i = 0; i < MAPBLOCK_SIZE; i++) {
				fread(line, 1, MAPBLOCK_SIZE, map->file);
				line += bitmap->size.width;
			}
		}
	}
	if (g_bMapRadar) {
		jhpMap_CountObjects(map);
		map->objects = D6calloc(map->objCount, sizeof(*map->objects));
		jhpMap_RecordObjects(map);
	} else {
		map->objects = NULL;
		map->objCount = 0;
	}
	pixels >>= 3;
	map->visible = D6calloc(pixels, 1);
	pitch = region->columns * MAPBLOCK_PITCH;
	for (y = 0; y < region->rows; y++) {
		for (x = 0; x < region->columns; x++) {
			line = map->visible + y * MAPBLOCK_SIZE * pitch + x * MAPBLOCK_PITCH;
			fseek(map->file, region->wallsOffset + (y * region->columns + x) * region->wallSize, SEEK_SET);
			fog = region->fog[y * region->columns + x];
			for (i = 0; i < MAPBLOCK_SIZE; i++) {
				fread(line, 1, MAPBLOCK_PITCH, map->file);
				for (j = 0; j < MAPBLOCK_PITCH; j++)
					line[j] &= fog[j];
				line += pitch;
				fog += MAPBLOCK_PITCH;
			}
		}
	}
	return 1;
}

void jhpMap_FreeBigView(JHPMap *map)
{
	if (!map)
		return;
	if (map->bigView) {
		D6free(map->bigView->surface);
		D6free(map->bigView->palette);
		D6free(map->bigView);
	}
	if (map->objects)
		D6free(map->objects);
	if (map->visible)
		D6free(map->visible);
	map->bigView = NULL;
	map->objects = NULL;
	map->visible = NULL;
}

Levelmap *jhpMap_InitDedrickSupport(JHPMap *map)
{
	Automap *view;
	Levelmap *legacy;
	MapRegion *region;
	int i;

	if (!jhpMap_InitBigView(map)) {
		view = D6calloc(1, sizeof(*view));
		view->image = NULL;
		view->mask = NULL;
		view->detail = NULL;
		view->extent.x = 0;
		view->extent.y = 0;
		view->viewer.x = 0;
		view->viewer.y = 0;
		view->bounds.left = 0;
		view->bounds.top = 0;
		view->bounds.right = 0;
		view->bounds.bottom = 0;
		view->orientation = 0;
		view->distance = VIEW_DISTANCE;
		view->fov = ANGLE_90;
		view->first[0] = 0;
		view->first[1] = 0;
		view->first[2] = 0;
		view->second[0] = 0;
		view->second[1] = 0;
		view->second[2] = 0;
		for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++)
			view->markers[i] = NULL;
		legacy = D6calloc(1, sizeof(*legacy));
		legacy->count = 1;
		legacy->world = 0;
		legacy->bsp = 0;
		legacy->current_index = 0;
		legacy->maps = NULL;
		legacy->current = view;
		Automap_LoadMarkers();
		return legacy;
	}
	region = map->current;
	view = D6calloc(1, sizeof(*view));
	view->mask = map->bigView;
	view->image = map->bigView;
	view->detail = map->bigView;
	view->extent.x = map->bigView->size.width;
	view->extent.y = map->bigView->size.height;
	view->viewer.x = map->pixelX;
	view->viewer.y = map->pixelY;
	view->bounds.left = 0;
	view->bounds.top = 0;
	view->bounds.right = map->bigView->size.width;
	view->bounds.bottom = map->bigView->size.height;
	view->orientation = 0;
	view->distance = VIEW_DISTANCE;
	view->fov = ANGLE_90;
	view->first[0] = region->min[0];
	view->first[1] = region->max[1];
	view->first[2] = region->max[2];
	view->second[0] = region->max[0];
	view->second[1] = region->min[1];
	view->second[2] = region->min[2];
	for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++)
		view->markers[i] = region->markers[i];
	legacy = D6calloc(1, sizeof(*legacy));
	legacy->count = map->count;
	legacy->world = map->level;
	legacy->bsp = map->bsp;
	legacy->current_index = map->index;
	legacy->maps = NULL;
	legacy->current = view;
	Automap_LoadMarkers();
	return legacy;
}

void jhpMap_FreeDedrickSupport(JHPMap *map, Levelmap *legacy)
{
	int i;
	MapRegion *region;
	Automap *source;

	Automap_UnloadMarkers();
	if (map) {
		region = map->current;
		if (legacy) {
			source = legacy->current;
			for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++)
				region->markers[i] = source->markers[i];
			D6free(legacy->current);
			D6free(legacy);
		}
	} else {
		D6free(legacy->current);
		D6free(legacy);
	}
	jhpMap_FreeBigView(map);
}

void jhpMap_Draw_Bitmap(Automap *view, Rect dest, Rect src, Canvas *canvas)
{
	float row, col, dx, dy;
	int x, y, sx, sy;
	u16 color;

	if (!g_pJHPMap)
		return;
	dx = (float)(src.right - src.left) / (dest.right - dest.left);
	dy = (float)(src.bottom - src.top) / (dest.bottom - dest.top);
	y = dest.top;
	row = src.top - view->bounds.top;
	for (; y < dest.bottom; y++, row += dy) {
		x = dest.left;
		col = src.left - view->bounds.left;
		if (y < 0 || row < 0 || y >= canvas->size.height || row >= view->image->size.height)
			continue;
		while (x < dest.right) {
			if (x >= 0 && col >= 0 && x < canvas->size.width && col < view->image->size.width) {
				sx = (int)col;
				sy = (int)row;
				if (jhpMap_IsVisible(sx, sy)) {
					color = view->image->palette->shade[MAX_SHADE]
						[view->image->surface[sy * view->image->size.width + sx]];
					((u16 *)canvas->surface)[y * canvas->size.width + x] = color;
				}
			}
			x++;
			col += dx;
		}
	}
}
