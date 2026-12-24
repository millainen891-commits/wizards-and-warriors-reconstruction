#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dinput.h>
#include "automap.h"
#include "soundfx.h"
#include "pcstatus.h"
#include "spoke.h"
#include "trig.h"
#include "rgb16.h"
#include "screen.h"
#include "wbutton.h"
#include "audioc.h"
#include "cardctrl.h"
#include "compass.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "jhpmap.h"
#include "lmouse.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "shopball.h"
#include "soundefx.h"
#include "townsmit.h"
#include "winmain.h"
#include "window.h"
#include "levelmap.h"

int gAMButtI;

Levelmap *g_pLevelmap = NULL;
float g_fLevelmapScale = 1.0f;

TerrainBound g_LevelmapTerrBounds[NUM_TERRBOUNDS] = {
	{0, 0, 1, {242688, -1024, 272384}, {286720, -14336, 231424}},
	{0, 0, 2, {40960, 256, 123904}, {54272, -14336, 113664}},
	{0, 3, 1, {163840, 8192, 65536}, {177152, -8192, 36864}},
	{0, 3, 2, {163840, 13000, 65536}, {177152, 8192, 36864}},
	{0, 3, 3, {163840, 18000, 65536}, {177152, 13000, 36864}}
};

#define MAPVIEW_IDLE (0)
#define MAPVIEW_EDIT (1)
#define MAPVIEW_DRAG (2)
#define MAPVIEW_PLACERED (3)
#define MAPVIEW_PLACEBLUE (4)
#define MAPVIEW_PLACEGREEN (5)

#define NUM_DIRARROWS (16)
#define DIRARROW_SIZE (7)

#define MOUSE_DOWN (0)
#define MOUSE_UP (1)

#define AMBUTT_ZOOMIN (0)
#define AMBUTT_ZOOMOUT (1)
#define AMBUTT_RED (2)
#define AMBUTT_GREEN (3)
#define AMBUTT_BLUE (4)
#define AMBUTT_SKULL (5)
#define AMBUTT_NUMOF (6)

#define AMBUTT_X (267)
#define AMBUTT_ZOOMIN_Y (37)
#define AMBUTT_ZOOMOUT_Y (63)
#define AMBUTT_RED_Y (108)
#define AMBUTT_GREEN_Y (133)
#define AMBUTT_BLUE_Y (158)
#define AMBUTT_SKULL_Y (199)
#define AMBUTT_SIZE (22)

typedef struct MapView {
	int state;
	float scale;
	Point center;
	Point unk_0010;
	Automap *map;
	Levelmap *level;
	Rect screen;
	Rect source;
	Point origin;
	Point imageSize;
	int color;
	char text[256];
	int length;
	int selected;
	int mouseState;
	u8 dirty;
	u8 close;
	int unk_0164;
	Button *red;
	Button *green;
	Button *blue;
	Button *skull;
	Button *zoomIn;
	Button *zoomOut;
	int unk_0180;
	int unk_0184;
	int unk_0188;
	Rect unk_018C;
	JHPMap *jhp;
} MapView;

int AMOpPress[AMBUTT_NUMOF];
Point PlayerMapPos;
extern u8 gProcButtons;
extern int gStatusPCIdx;
extern void D6_Bitmap_XDrawArea16(Bmp16 *, int, int, int, int, Canvas *, int, int);

extern int gPCNextButtI, gPCNextButtN;
extern int gPCNextPress[];
extern int gStatusPCCameraIdx, gWVFlag;

int Levelmap_LoadMask(Levelmap *level, Rect area);
int Levelmap_SaveMask(Levelmap *level, Rect area);
Point Levelmap_MapToScreen(Levelmap *level, Point point, Rect screen, Rect map);
int Levelmap_CheckSpecialCases(Levelmap *level, int index, const vec3_t pos);

void UpdateMapNoteCursor(void)
{
	if (!gTalkCursorFlag)
		gCursorFlag = 0;
	else {
		if (gTalkCursorFlag == -1) {
			gTalkCursorFlag = 1;
			gCursorFlag = 1;
			gCursorTimer = 200;
		}
		if (gCursorTimer > g_frameMS)
			gCursorTimer -= g_frameMS;
		else {
			gCursorFlag ^= 1;
			gCursorTimer = 200;
		}
	}
}

FILE *Levelmap_Open(const char *name)
{
	FILE *file = fopen(name, "rb");
	MapHeader header;

	if (!file)
		return NULL;
	fread(&header, sizeof(header), 1, file);
	if (header.type != LEVELMAP_TYPE) {
		D6Debug("Levelmap: wrong type!", 1);
		return NULL;
	}
	if (header.major != 1) {
		D6Debug("Levelmap: wrong version!", 1);
		return NULL;
	}
	if (header.minor != 0) {
		D6Debug("Levelmap: wrong version!", 1);
		return NULL;
	}
	if (header.revision != 0) {
		D6Debug("Levelmap: wrong version!", 1);
		return NULL;
	}
	return file;
}

int Levelmap_Load(Levelmap *level, const char *name)
{
	FILE *file;
	MapDirectoryEntry entry;
	int i, j, count;
	long pos;

	Automap_LoadMarkers();
	file = Levelmap_Open(name);
	if (!file)
		return -1;
	fread(&count, sizeof(count), 1, file);
	level->count = count;
	level->maps = D6malloc(count * sizeof(*level->maps));
	if (!level->maps) {
		D6Debug("Levelmap: Out of memory!", 1);
		return -6;
	}
	for (j = 0; j < level->count; j++)
		level->maps[j] = NULL;
	for (i = 0; i < count; i++) {
		level->maps[i] = D6malloc(sizeof(Automap));
		if (!level->maps[i]) {
			D6Debug("Levelmap: Out of memory!", 1);
			return -8;
		}
		memset(level->maps[i], 0, sizeof(Automap));
		fread(&entry, sizeof(entry), 1, file);
		Automap_SetBoundingBox(level->maps[i], entry.first, entry.second, entry.bsp);
		pos = ftell(file);
		fseek(file, entry.offset, SEEK_SET);
		if (Automap_LoadFromStream(level->maps[i], file) < 0) {
			D6Debug("Couldn't load automap file!", 1);
			return -7;
		}
		fseek(file, pos, SEEK_SET);
		Automap_LoadMarkerData(level->maps[i], level->bsp, i);
	}
	fclose(file);
	return 0;
}

Point g_Levelmap_MouseDown_Pos;

int gAMButtN;

char iNames[MAX_MAPFILES][MAX_MAPNAME];

Levelmap *Levelmap_Create(int level, int bsp)
{
	return NULL;
}

void Levelmap_Free(Levelmap *level)
{
}

int Levelmap_DeleteMarkerDataFiles(void)
{
	return 0;
}

int Levelmap_ResetMasks(void)
{
	return 0;
}

int Levelmap_SaveToStream(Levelmap *level, FILE *file)
{
	return 0;
}

int Levelmap_LoadFromStream(Levelmap *level, FILE *file)
{
	return 0;
}

void Levelmap_SetViewerOrientation(Levelmap *level, int orientation)
{
}

void Levelmap_Draw_DirArrow(float heading, int x, int y)
{
	int direction = (((int)heading & ANGLE_MASK) + ANGLE_360 + 32) % ANGLE_360 / 64;

	while (direction < 0)
		direction += NUM_DIRARROWS;
	while (direction > NUM_DIRARROWS - 1)
		direction -= NUM_DIRARROWS;
	D6_Bitmap_XDrawArea16(gDirArrow, DIRARROW_SIZE * direction, 0, DIRARROW_SIZE, DIRARROW_SIZE,
	    gCanvas, x, y);
}

void Levelmap_Draw(Levelmap *level, Canvas *canvas, Rect screen, Size size, int option,
	int selection)
{
	Point arrow;
	Rect source;

	if (level && level->current) {
		source.left = level->current->viewer.x - size.width / 2;
		source.top = level->current->viewer.y - size.height / 2;
		source.right = level->current->viewer.x + size.width / 2;
		source.bottom = level->current->viewer.y + size.height / 2;
		Automap_Draw(level->current, canvas, screen, source, option, selection);
		arrow = Levelmap_MapToScreen(level, PlayerMapPos, screen, source);
		arrow.x -= 3;
		arrow.y -= 3;
		if (arrow.x + 7 >= screen.left && arrow.x < screen.right &&
		    arrow.y + 7 >= screen.top && arrow.y < screen.bottom) {
			gMyClipL = screen.left;
			gMyClipR = screen.right;
			gMyClipT = screen.top;
			gMyClipB = screen.bottom;
			Levelmap_Draw_DirArrow(gCamera->angle[1], arrow.x, arrow.y);
			gMyClipL = 0;
			gMyClipR = SCREEN_WIDTH;
			gMyClipT = 0;
			gMyClipB = SCREEN_HEIGHT;
		}
	}
}

void Levelmap_Draw_Scaled(Levelmap *level, Canvas *canvas, Rect screen, Size size,
	int option, int selection)
{
}

Rect Levelmap_RectSizeToRect(Levelmap *level, Size size)
{
	Rect r;

	r.left = -1;
	r.right = -1;
	r.top = -1;
	r.bottom = -1;
	if (level->current) {
		r.left = level->current->viewer.x - size.width / 2;
		r.top = level->current->viewer.y - size.height / 2;
		r.right = r.left + size.width;
		r.bottom = r.top + size.height;
	}
	return r;
}

void Levelmap_SetViewDistance(Levelmap *level, int distance)
{
	if (level->current)
		Automap_SetViewDistance(level->current, distance);
}

void Levelmap_SetFOV(Levelmap *level, int fov)
{
	if (level->current)
		Automap_SetFOV(level->current, fov);
}

void Levelmap_UpdateMask(void)
{
}

int Levelmap_FindAutomap(Levelmap *level, const vec3_t position)
{
	int i;

	level->current = NULL;
	for (i = 0; i < level->count; i++) {
		if (Automap_ValidPos(level->maps[i], position) &&
		    Levelmap_CheckSpecialCases(level, i, position)) {
			level->current = level->maps[i];
			level->current_index = i;
			return i;
		}
	}
	return -1;
}

void Levelmap_LoadMap(Levelmap *level, int index)
{
	char filename[64];
	FILE *file;
	MapDirectoryEntry entry;
	Size size;
	int detail, count;
	long i;

	sprintf(filename, "maps/lm%db%d.lm", level->world, level->bsp);
	file = Levelmap_Open(filename);
	if (!file)
		return;
	fread(&count, sizeof(count), 1, file);
	if (index >= count) {
		D6Debug("Levelmap: Specified map not in file", 1);
		return;
	}
	for (i = 0; i <= index; i++)
		fread(&entry, sizeof(entry), 1, file);
	fseek(file, entry.offset, SEEK_SET);
	fread(&level->maps[index]->extent, sizeof(size), 1, file);
	level->maps[index]->image->surface = D6malloc(level->maps[index]->image->size.width *
	    level->maps[index]->image->size.height);
	if (!level->maps[index]->image->surface) {
		D6Debug("Levelmap: out of memory!", 1);
		return;
	}
	fseek(file, level->maps[index]->extent.x * level->maps[index]->extent.y, SEEK_CUR);
	level->maps[index]->image->palette = D6malloc(sizeof(Pal16));
	if (!level->maps[index]->image->palette) {
		D6Debug("Levelmap: out of memory!", 1);
		return;
	}
	fread(level->maps[index]->image->palette, sizeof(Pal16), 1, file);
	if (gRGBBitsType != RGB_565)
		Pal16_ConvertRBGBits(level->maps[index]->image->palette, gRGBBitsType);
	fread(&detail, 1, sizeof(detail), file);
	if (detail) {
		if (!level->maps[index]->detail) {
			D6Debug("Levelmap: detailmap == NULL!", 1);
			return;
		}
		fread(&size, 1, sizeof(size), file);
		if (size.width != level->maps[index]->extent.x || size.height != level->maps[index]->extent.y) {
			D6Debug("Levelmap: Detail map size not equal to base!", 1);
			return;
		}
		level->maps[index]->detail->surface = D6malloc(level->maps[index]->detail->size.width *
		    level->maps[index]->detail->size.height);
		fseek(file, size.width * size.height, SEEK_CUR);
		level->maps[index]->detail->palette = D6malloc(sizeof(Pal16));
		if (!level->maps[index]->detail->palette) {
			D6Debug("Levelmap: Out of memory!", 1);
			return;
		}
		fread(level->maps[index]->detail->palette, 1, sizeof(Pal16), file);
		if (gRGBBitsType != RGB_565)
			Pal16_ConvertRBGBits(level->maps[index]->detail->palette, gRGBBitsType);
	} else
		level->maps[index]->detail = NULL;
	level->maps[index]->bounds.left = -1;
	level->maps[index]->bounds.top = -1;
	level->maps[index]->bounds.right = -1;
	level->maps[index]->bounds.bottom = -1;
	fclose(file);
}

void Levelmap_CreateDefaultMask(Levelmap *level, int index)
{
	if (!level || !level->maps[index]->image)
		return;
	if (!level->maps[index]->mask)
		level->maps[index]->mask = Bitmap_Create(level->maps[index]->image->size);
	if (!level->maps[index]->mask->surface)
		level->maps[index]->mask->surface = D6malloc(level->maps[index]->image->size.width *
		    level->maps[index]->image->size.height);
	if (!level->maps[index]->mask) {
		D6Debug("Levelmap: Unable to load create bitmap mask!", 1);
		return;
	}
	level->maps[index]->mask->palette = NULL;
	memset(level->maps[index]->mask->surface, 255,
	    level->maps[index]->mask->size.height * level->maps[index]->mask->size.width);
}

void Levelmap_CacheIn(Levelmap *level, int index)
{
	if (level && level->current && !level->current->image->surface) {
		Levelmap_LoadMap(level, index);
		Levelmap_CreateDefaultMask(level, index);
	}
}

void Levelmap_UnLoadMap(Levelmap *level, int index)
{
	if (!level || !level->maps[index])
		return;
	if (level->maps[index]->image) {
		if (level->maps[index]->image->surface) {
			free(level->maps[index]->image->surface);
			level->maps[index]->image->surface = NULL;
		}
		if (level->maps[index]->image->palette) {
			free(level->maps[index]->image->palette);
			level->maps[index]->image->palette = NULL;
		}
	}
	if (level->maps[index]->detail) {
		if (level->maps[index]->detail->surface) {
			free(level->maps[index]->detail->surface);
			level->maps[index]->detail->surface = NULL;
		}
		if (level->maps[index]->detail->palette) {
			free(level->maps[index]->detail->palette);
			level->maps[index]->detail->palette = NULL;
		}
	}
}

void Levelmap_UnLoadMask(Levelmap *level, int index)
{
	if (level && level->maps[index] && level->maps[index]->mask->surface) {
		Levelmap_SaveMask(level, level->current->bounds);
		free(level->maps[index]->mask->surface);
		level->maps[index]->mask->surface = NULL;
	}
}

void Levelmap_Cacheout(Levelmap *level, int index)
{
	if (level && level->current && level->current->image->surface) {
		Levelmap_UnLoadMap(level, index);
		Levelmap_UnLoadMask(level, index);
	}
}

Rect Levelmap_FindViewRect(Levelmap *level, Size size)
{
	Rect r;

	r.top = level->current->viewer.y - size.height / 2;
	if (r.top < 0)
		r.top = 0;
	else if (r.top + size.height >= level->current->extent.y)
		r.top = level->current->extent.y - size.height - 1;
	r.bottom = r.top + size.height;
	r.left = level->current->viewer.x - size.width / 2;
	if (r.left < 0)
		r.left = 0;
	else if (r.left + size.width >= level->current->extent.x)
		r.left = level->current->extent.x - size.width - 1;
	r.right = r.left + size.width;
	return r;
}

int Levelmap_LoadEntireMap(Levelmap *level)
{
	char filename[64];
	MapDirectoryEntry entry;
	Size size;
	int i, count, detail, skip;
	Rect box;
	FILE *file;
	u8 *pixels;

	if (!level)
		return -1;
	if (!level->current)
		return -2;
	box.top = 0;
	box.bottom = box.top + level->current->image->size.height;
	box.left = 0;
	box.right = box.left + level->current->image->size.width;
	level->current->bounds.top = box.top;
	level->current->bounds.bottom = box.bottom;
	level->current->bounds.left = box.left;
	level->current->bounds.right = box.right;
	sprintf(filename, "maps/lm%db%d.lm", level->world, level->bsp);
	file = Levelmap_Open(filename);
	if (!file) {
		D6Debug("Levelmap: couldn't open levelmap for reading!", 1);
		return -3;
	}
	if (fread(&count, 1, sizeof(count), file) != sizeof(count))
		D6Debug("Levelmap: Read error!", 1);
	for (i = 0; i <= level->current_index; i++) {
		if (fread(&entry, 1, sizeof(entry), file) != sizeof(entry))
			D6Debug("Levelmap: Read error!", 1);
	}
	if (fseek(file, entry.offset, SEEK_SET))
		D6Debug("Levelmap: Seek error!", 1);
	if (fread(&size, 1, sizeof(size), file) != sizeof(size))
		D6Debug("Levemap: Read error!", 1);
	pixels = level->current->image->surface;
	if (fseek(file, box.top * size.width + box.left, SEEK_CUR))
		D6Debug("Levelmap: Seek error!", 1);
	for (i = box.top; i < box.bottom; i++) {
		if (box.right - box.left != fread(pixels, 1, box.right - box.left, file))
			D6Debug("Levelmap: Read error!", 1);
		if (fseek(file, size.width - box.right + box.left, SEEK_CUR))
			D6Debug("Levelmap: Seek error!", 1);
		pixels += box.right - box.left;
	}
	skip = (size.height - box.bottom - 1) * size.width + (size.width - box.left);
	if (fseek(file, skip, SEEK_CUR))
		D6Debug("Levelmap: Seek error!", 1);
	if (fseek(file, sizeof(Pal16), SEEK_CUR))
		D6Debug("Levelmap: seek error!", 1);
	if (fread(&detail, 1, sizeof(detail), file) != sizeof(detail))
		D6Debug("Levelmap: Read error!", 1);
	if (detail) {
		if (fread(&size, 1, sizeof(size), file) != sizeof(size))
			D6Debug("Levemap: Read error!", 1);
		if (size.width != level->current->extent.x || size.height != level->current->extent.y) {
			D6Debug("Levelmap: Detail and Mask sizes not equal!", 1);
			return -10;
		}
		pixels = level->current->detail->surface;
		if (fseek(file, box.top * size.width + box.left, SEEK_CUR))
			D6Debug("Levelmap: Seek error!", 1);
		for (i = box.top; i < box.bottom; i++) {
			if (box.right - box.left != fread(pixels, 1, box.right - box.left, file))
				D6Debug("Levelmap: Read error!", 1);
			if (fseek(file, size.width - box.right + box.left, SEEK_CUR))
				D6Debug("Levelmap: Seek error!", 1);
			pixels += box.right - box.left;
		}
		skip = (size.height - box.bottom - 1) * size.width + (size.width - box.left);
		if (fseek(file, skip, SEEK_CUR))
			D6Debug("Levelmap: Seek error!", 1);
	}
	fclose(file);
	Levelmap_LoadMask(level, level->current->bounds);
	return 0;
}

int Levelmap_LoadRegion(Levelmap *level)
{
	Size size;
	FILE *file;
	char filename[64];
	int i, count, detail, skip;
	Rect box;
	MapDirectoryEntry entry;
	u8 *pixels;

	if (!level)
		return -1;
	if (!level->current)
		return -2;
	box.top = level->current->viewer.y - level->current->image->size.height / 2;
	if (box.top < 0)
		box.top = 0;
	else if (box.top + level->current->image->size.height >= level->current->extent.y)
		box.top = level->current->extent.y - level->current->image->size.height - 1;
	box.bottom = box.top + level->current->image->size.height;
	box.left = level->current->viewer.x - level->current->image->size.width / 2;
	if (box.left < 0)
		box.left = 0;
	else if (box.left + level->current->image->size.width >= level->current->extent.x)
		box.left = level->current->extent.x - level->current->image->size.width - 1;
	box.right = box.left + level->current->image->size.width;
	level->current->bounds.top = box.top;
	level->current->bounds.bottom = box.bottom;
	level->current->bounds.left = box.left;
	level->current->bounds.right = box.right;
	sprintf(filename, "maps/lm%db%d.lm", level->world, level->bsp);
	file = Levelmap_Open(filename);
	if (!file) {
		D6Debug("Levelmap: couldn't open levelmap for reading!", 1);
		return -3;
	}
	if (fread(&count, 1, sizeof(count), file) != sizeof(count))
		D6Debug("Levelmap: Read error!", 1);
	for (i = 0; i <= level->current_index; i++) {
		if (fread(&entry, 1, sizeof(entry), file) != sizeof(entry))
			D6Debug("Levelmap: Read error!", 1);
	}
	if (fseek(file, entry.offset, SEEK_SET))
		D6Debug("Levelmap: Seek error!", 1);
	if (fread(&size, 1, sizeof(size), file) != sizeof(size))
		D6Debug("Levemap: Read error!", 1);
	pixels = level->current->image->surface;
	if (fseek(file, box.top * size.width + box.left, SEEK_CUR))
		D6Debug("Levelmap: Seek error!", 1);
	for (i = box.top; i < box.bottom; i++) {
		if (box.right - box.left != fread(pixels, 1, box.right - box.left, file))
			D6Debug("Levelmap: Read error!", 1);
		if (fseek(file, size.width - box.right + box.left, SEEK_CUR))
			D6Debug("Levelmap: Seek error!", 1);
		pixels += box.right - box.left;
	}
	skip = (size.height - box.bottom - 1) * size.width + (size.width - box.left);
	if (fseek(file, skip, SEEK_CUR))
		D6Debug("Levelmap: Seek error!", 1);
	if (fseek(file, sizeof(Pal16), SEEK_CUR))
		D6Debug("Levelmap: seek error!", 1);
	if (fread(&detail, 1, sizeof(detail), file) != sizeof(detail))
		D6Debug("Levelmap: Read error!", 1);
	if (detail) {
		if (fread(&size, 1, sizeof(size), file) != sizeof(size))
			D6Debug("Levemap: Read error!", 1);
		if (size.width != level->current->extent.x || size.height != level->current->extent.y) {
			D6Debug("Levelmap: Detail and Mask sizes not equal!", 1);
			return -10;
		}
		level->current->detail->size.width = AUTOMAP_SIZE;
		level->current->detail->size.height = AUTOMAP_SIZE;
		pixels = level->current->detail->surface;
		if (fseek(file, box.top * size.width + box.left, SEEK_CUR))
			D6Debug("Levelmap: Seek error!", 1);
		for (i = box.top; i < box.bottom; i++) {
			if (box.right - box.left != fread(pixels, 1, box.right - box.left, file))
				D6Debug("Levelmap: Read error!", 1);
			if (fseek(file, size.width - box.right + box.left, SEEK_CUR))
				D6Debug("Levelmap: Seek error!", 1);
			pixels += box.right - box.left;
		}
		skip = (size.height - box.bottom - 1) * size.width + (size.width - box.left);
		if (fseek(file, skip, SEEK_CUR))
			D6Debug("Levelmap: Seek error!", 1);
	}
	fclose(file);
	Levelmap_LoadMask(level, level->current->bounds);
	return 0;
}

void Levelmap_SetRWPos(Levelmap *level, int x, int y)
{
}

int Levelmap_LoadMask(Levelmap *level, Rect area)
{
	char name[64];

	sprintf(name, "maps/smu%db%d.lm", level->world, level->bsp);
	return Automap_LoadMask(level->current, level->current_index, area, name);
}

int Levelmap_SaveMask(Levelmap *level, Rect area)
{
	char name[64];

	if (!level)
		return -1;
	sprintf(name, "maps/smu%db%d.lm", level->world, level->bsp);
	return Automap_SaveMask(level->current, level->current_index, area, name);
}

Point Levelmap_ScreenToMap(Levelmap *level, Point point, Rect screen, Rect map)
{
	Point result;

	result.x = point.x - screen.left;
	result.y = point.y - screen.top;
	result.x /= (float)(screen.right - screen.left) / (float)(map.right - map.left);
	result.y /= (float)(screen.bottom - screen.top) / (float)(map.bottom - map.top);
	result.x += map.left;
	result.y += map.top;
	return result;
}

Point Levelmap_MapToScreen(Levelmap *level, Point point, Rect screen, Rect map)
{
	Point result;

	result.x = point.x;
	result.y = point.y;
	result.x -= map.left;
	result.y -= map.top;
	result.x *= (float)(screen.right - screen.left) / (float)(map.right - map.left);
	result.y *= (float)(screen.bottom - screen.top) / (float)(map.bottom - map.top);
	result.x += ((float)(screen.right - screen.left) / (float)(map.right - map.left)) * 0.5;
	result.y += ((float)(screen.bottom - screen.top) / (float)(map.bottom - map.top)) * 0.5;
	result.x += screen.left;
	result.y += screen.top;
	return result;
}

MapView *CreateMapView(Levelmap *level)
{
	Size size;
	MapView *view = D6malloc(sizeof(*view));

	if (!view) {
		D6Debug("levelmap: out of memory!", 1);
		return NULL;
	}
	view->state = MAPVIEW_IDLE;
	view->jhp = g_pJHPMap;
	view->scale = g_fLevelmapScale;
	view->map = level->current;
	if (view->map->image) {
		view->imageSize.x = view->map->image->size.width;
		view->imageSize.y = view->map->image->size.height;
	} else {
		view->imageSize.x = 0;
		view->imageSize.y = 0;
	}
	view->center.x = level->current->viewer.x;
	view->center.y = level->current->viewer.y;
	view->level = level;
	view->map = level->current;
	view->screen.left = 119;
	view->screen.top = 153;
	view->screen.right = 342;
	view->screen.bottom = 348;
	size.height = view->screen.bottom - view->screen.top;
	size.width = view->screen.right - view->screen.left;
	size.height *= view->scale;
	size.width *= view->scale;
	view->origin.x = 100;
	view->origin.y = 136;
	view->source = Levelmap_RectSizeToRect(level, size);
	view->color = ENTRY_RED;
	view->length = 0;
	view->selected = -1;
	view->dirty = 1;
	view->close = 0;
	view->mouseState = MOUSE_UP;
	view->unk_0180 = 0;
	view->unk_0184 = 0;
	view->unk_0188 = 0;
	view->unk_018C.top = -1;
	view->unk_018C.bottom = -1;
	view->unk_018C.right = -1;
	view->unk_018C.left = -1;
	strcpy(view->text, "");
	view->red = Button_Create("maps/buttons/red flag up.bmp", "maps/buttons/red flag dwn.bmp");
	view->green = Button_Create("maps/buttons/green flag up.bmp", "maps/buttons/green flag dwn.bmp");
	view->blue = Button_Create("maps/buttons/blue flag up.bmp", "maps/buttons/blue flag dwn.bmp");
	view->skull = Button_Create("maps/buttons/skull up.bmp", "maps/buttons/skull dwn.bmp");
	view->zoomIn = Button_Create("maps/buttons/zoomin up.bmp", "maps/buttons/zoomin dwn.bmp");
	view->zoomOut = Button_Create("maps/buttons/zoomout up.bmp", "maps/buttons/zoomout dwn.bmp");
	return view;
}

void DeleteMapView(MapView *view)
{
	if (view) {
		g_fLevelmapScale = view->scale;
		Button_Destroy(view->red);
		Button_Destroy(view->green);
		Button_Destroy(view->blue);
		Button_Destroy(view->skull);
		Button_Destroy(view->zoomIn);
		Button_Destroy(view->zoomOut);
		free(view);
	}
}

int Levelmap_SetMFields(MapView *view, int field)
{
	gAMButtI = field;
	if (view) {
		buttX[field] = view->origin.x + AMBUTT_X;
		buttY[field] = view->origin.y + AMBUTT_ZOOMIN_Y;
		buttVal[field] = AMBUTT_ZOOMIN;
		SetMField(buttX[field], buttY[field], buttX[field] + AMBUTT_SIZE, buttY[field] + AMBUTT_SIZE);
		field++;
		buttX[field] = view->origin.x + AMBUTT_X;
		buttY[field] = view->origin.y + AMBUTT_ZOOMOUT_Y;
		buttVal[field] = AMBUTT_ZOOMOUT;
		SetMField(buttX[field], buttY[field], buttX[field] + AMBUTT_SIZE, buttY[field] + AMBUTT_SIZE);
		field++;
		buttX[field] = view->origin.x + AMBUTT_X;
		buttY[field] = view->origin.y + AMBUTT_RED_Y;
		buttVal[field] = AMBUTT_RED;
		SetMField(buttX[field], buttY[field], buttX[field] + AMBUTT_SIZE, buttY[field] + AMBUTT_SIZE);
		field++;
		buttX[field] = view->origin.x + AMBUTT_X;
		buttY[field] = view->origin.y + AMBUTT_GREEN_Y;
		buttVal[field] = AMBUTT_GREEN;
		SetMField(buttX[field], buttY[field], buttX[field] + AMBUTT_SIZE, buttY[field] + AMBUTT_SIZE);
		field++;
		buttX[field] = view->origin.x + AMBUTT_X;
		buttY[field] = view->origin.y + AMBUTT_BLUE_Y;
		buttVal[field] = AMBUTT_BLUE;
		SetMField(buttX[field], buttY[field], buttX[field] + AMBUTT_SIZE, buttY[field] + AMBUTT_SIZE);
		field++;
		buttX[field] = view->origin.x + AMBUTT_X;
		buttY[field] = view->origin.y + AMBUTT_SKULL_Y;
		buttVal[field] = AMBUTT_SKULL;
		SetMField(buttX[field], buttY[field], buttX[field] + AMBUTT_SIZE, buttY[field] + AMBUTT_SIZE);
		field++;
	}
	gAMButtN = field - gAMButtI;
	return field;
}

void WrapMarkerText(MapView *view, Canvas *canvas, int refresh)
{
	char *text = view->text;
	char line[256];
	Point at;
	Size size;
	int end_x, end_y, used, length;

	at.x = view->origin.x + 297;
	at.y = view->origin.y + 40;
	if (*text) {
		used = 0;
		do {
			while (text[used] == ' ')
				used++;
			length = Font_StrMax(3, text + used, 123);
			if (length < strlen(text + used)) {
				while (length > 0 && text[used + length - 1] != ' ')
					length--;
				if (length <= 0)
					length = Font_StrMax(3, text + used, 123);
			}
			if (length > 0) {
				strncpy(line, text + used, length);
				line[length] = 0;
				Text_FGSTR(3, line, at.x, at.y, COLOR_LIGHTGRAY);
				at.y += 12;
				used += length;
			}
		} while (text[used]);
		Text_GetXY(&end_x, &end_y);
		at.x = end_x + 2;
		at.y = end_y;
	}
	D6_Bitmap_DrawArea16(gOvlydrop, at.x - 100, at.y - 136, 10, 10, canvas, at.x, at.y);
	if (gCursorFlag) {
		Text_XY(at.x, at.y);
		Font_FgBgSg(3, COLOR_LIGHTGRAY, COLOR_BLACK, COLOR_BLACK);
		Font_DrawChar(gFont[3], 127);
	}
	if (!refresh) {
		size.width = 10;
		size.height = 10;
		Screen_UpdateArea(at, size);
	}
}

void Levelmap_DrawMapView(MapView *view, Canvas *canvas, int refresh)
{
	Size size;
	Point at;

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	Automap_SetViewerPosition(view->map, view->center);
	if (refresh)
		DrawOvlydrop(OVLYDROP_AUTOMAP);
	size.height = view->screen.bottom - view->screen.top;
	size.width = view->screen.right - view->screen.left;
	size.height *= view->scale;
	size.width *= view->scale;
	if (refresh)
		Levelmap_Draw(view->level, canvas, view->screen, size, 0, view->selected);
	at.x = view->origin.x + AMBUTT_X;
	at.y = view->origin.y + AMBUTT_ZOOMIN_Y;
	Button_SetPosition(view->zoomIn, at);
	Button_Draw(view->zoomIn);
	at.y = view->origin.y + AMBUTT_ZOOMOUT_Y;
	Button_SetPosition(view->zoomOut, at);
	Button_Draw(view->zoomOut);
	at.y = view->origin.y + AMBUTT_RED_Y;
	Button_SetPosition(view->red, at);
	Button_Draw(view->red);
	at.y = view->origin.y + AMBUTT_GREEN_Y;
	Button_SetPosition(view->green, at);
	Button_Draw(view->green);
	at.y = view->origin.y + AMBUTT_BLUE_Y;
	Button_SetPosition(view->blue, at);
	Button_Draw(view->blue);
	at.y = view->origin.y + AMBUTT_SKULL_Y;
	Button_SetPosition(view->skull, at);
	Button_Draw(view->skull);
	WrapMarkerText(view, canvas, refresh);
}

void Levelmap_OnMouseMove(MapView *view, Point point)
{
	Point pos;

	if (view->state == MAPVIEW_DRAG && view->selected >= 0 &&
	    abs(point.x - g_Levelmap_MouseDown_Pos.x) + abs(point.y - g_Levelmap_MouseDown_Pos.y) > 0) {
		pos = Levelmap_ScreenToMap(view->level, point, view->screen, view->source);
		if (Automap_ValidPoint(view->map, pos))
			Automap_MoveMarker(view->map, view->selected, pos);
		else
			view->state = MAPVIEW_IDLE;
		view->dirty = 1;
	}
}

void TerminateEdit(MapView *view)
{
	if (view->state == MAPVIEW_EDIT) {
		if (view->selected >= 0)
			Automap_EditMarker(view->map, view->selected, view->text);
		view->state = MAPVIEW_IDLE;
		gTalkCursorFlag = 0;
		MyKBClear(0);
		ClearKeyStates();
		view->dirty = 1;
	}
}

void Levelmap_OnMouseDown(MapView *view, Point point)
{
	Point pos;
	char *text;
	int index;

	g_Levelmap_MouseDown_Pos.x = point.x;
	g_Levelmap_MouseDown_Pos.y = point.y;
	if (point.x >= view->screen.left && point.y >= view->screen.top &&
	    point.x < view->screen.right && point.y < view->screen.bottom) {
		pos = Levelmap_ScreenToMap(view->level, point, view->screen, view->source);
		if (!Automap_ValidPoint(view->map, pos))
			return;
		if (view->state == MAPVIEW_PLACERED || view->state == MAPVIEW_PLACEGREEN || view->state == MAPVIEW_PLACEBLUE) {
			view->selected = Automap_AddEntry(view->map, pos, view->color, "");
			if (view->selected >= 0) {
				view->state = MAPVIEW_EDIT;
				strcpy(view->text, "");
				view->length = strlen(view->text);
				gTalkCursorFlag = -1;
				ClearKeyStates();
				MyKBClear(1);
			} else
				D6WarnSpoke(journalstr[13], gStatusPCIdx, MSGREQ_STATUS);
			Button_SetState(view->red, BUTTON_UP);
			Button_SetState(view->green, BUTTON_UP);
			Button_SetState(view->blue, BUTTON_UP);
			view->dirty = 1;
		} else {
			index = Automap_MarkerClick(view->map, pos, &text);
			if (index >= 0) {
				strcpy(view->text, text);
				view->length = strlen(view->text);
				view->selected = index;
				view->state = MAPVIEW_DRAG;
				Button_SetState(view->red, BUTTON_UP);
				Button_SetState(view->green, BUTTON_UP);
				Button_SetState(view->blue, BUTTON_UP);
				view->dirty = 1;
			}
		}
	} else if (view->selected >= 0 &&
	    point.x >= view->origin.x + 294 && point.x < view->origin.x + 427 &&
	    point.y >= view->origin.y + 37 && point.y < view->origin.y + 220) {
		view->state = MAPVIEW_EDIT;
		gTalkCursorFlag = -1;
		ClearKeyStates();
		MyKBClear(1);
		view->dirty = 1;
	}
}

void Levelmap_OnMouseUp(MapView *view, Point point)
{
	if (view->state == MAPVIEW_DRAG)
		view->state = MAPVIEW_IDLE;
}

void Levelmap_ChangeSelectedColor(MapView *view, int color)
{
	TerminateEdit(view);
	view->state = MAPVIEW_IDLE;
	if (view->selected >= 0) {
		view->selected = -1;
		strcpy(view->text, "");
		view->length = strlen(view->text);
	}
	view->color = color;
	switch (color) {
	case ENTRY_RED: view->state = MAPVIEW_PLACERED; break;
	case ENTRY_GREEN: view->state = MAPVIEW_PLACEGREEN; break;
	case ENTRY_BLUE: view->state = MAPVIEW_PLACEBLUE; break;
	}
	view->dirty = 1;
}

void Levelmap_MapViewIOAbs(MapView *view, int mouse_state)
{
	if (mouse_state == view->mouseState)
		return;
	view->mouseState = mouse_state;
	if (mouse_state == MOUSE_DOWN) {
		Levelmap_OnMouseDown(view, gMousepos);
	} else if (mouse_state == MOUSE_UP) {
		Levelmap_OnMouseUp(view, gMousepos);
	}
}

int Levelmap_MapViewHandleKeys(MapView *view)
{
	int changed = 0;
	int down, right, left, up, width, height;
	Point distance;

	if (view) {
		down = 0;
		left = 0;
		right = 0;
		up = 0;
		if ((gProcButtons & (PROCBUTT_LEFTHELD | PROCBUTT_RIGHTHELD)) && gMousepos.x >= view->screen.left &&
		    gMousepos.x < view->screen.right && gMousepos.y >= view->screen.top &&
		    gMousepos.y < view->screen.bottom) {
			width = view->screen.right - view->screen.left;
			height = view->screen.bottom - view->screen.top;
			distance.x = gMousepos.x - view->screen.left;
			distance.x /= width / 4;
			if (distance.x == 0)
				left = 1;
			else if (distance.x == 3)
				right = 1;
			distance.y = gMousepos.y - view->screen.top;
			distance.y /= height / 4;
			if (distance.y == 0)
				up = 1;
			else if (distance.y == 3)
				down = 1;
		}
		if (IO_KeyDown(DIK_UP) || up) {
			view->center.y -= view->scale * 16.0f * g_frameMS * 0.01f;
			changed = 1;
		}
		if (IO_KeyDown(DIK_DOWN) || down) {
			view->center.y += view->scale * 16.0f * g_frameMS * 0.01f;
			changed = 1;
		}
		if (IO_KeyDown(DIK_LEFT) || left) {
			view->center.x -= view->scale * 16.0f * g_frameMS * 0.01f;
			changed = 1;
		}
		if (IO_KeyDown(DIK_RIGHT) || right) {
			view->center.x += view->scale * 16.0f * g_frameMS * 0.01f;
			changed = 1;
		}
	}
	return changed;
}

int Levelmap_MapViewHandleBufferedKeys(MapView *view)
{
	int done;
	u8 ch;

	if (view->state == MAPVIEW_EDIT) {
		done = 0;
		while (MyKBHit() && !done) {
			ch = MyKBGet();
			switch (ch) {
			case VK_RETURN:
				view->dirty = 1;
				Automap_EditMarker(view->map, view->selected, view->text);
				done = 1;
				view->state = MAPVIEW_IDLE;
				gTalkCursorFlag = 0;
				MyKBClear(0);
				ClearKeyStates();
				break;
			case VK_BACK:
				view->dirty = 1;
				if (view->length) {
					view->length--;
					view->text[view->length] = 0;
				}
				break;
			default:
				view->dirty = 1;
				if (view->length < 255) {
					view->text[view->length++] = ch;
					view->text[view->length] = 0;
				}
			}
		}
	}
	return 0;
}

int Levelmap_DoMouseFieldInput(MapView *view, int hit)
{
	int result = 0;
	int field, value, op;

	if (!hit)
		return 0;
	if (hit > 0) {
		TerminateEdit(view);
		view->state = MAPVIEW_IDLE;
	}
	if (BUTT_FIELD(hit, gPartyButtI, gPartyButtN)) {
		if (hit > 0) {
			hit = abs(hit) - 1;
			value = buttVal[hit];
			if (gPCStatusFlag == 1) {
				gStatusJumpPC = gStatusPCIdx;
				if (PCOKToSelect(gPartyI[value])) {
					gStatusJumpPC = gPartyI[value];
					if (gStatusJumpPC == gStatusPCIdx)
						Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
				} else
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			} else if (gPCStatusFlag == 0) {
				gStatusJumpPC = gLocalI[value];
				if (gStatusJumpPC == gStatusPCIdx)
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
			}
			if (gStatusJumpPC != gStatusPCIdx)
				result = PCPAGE_NEWPC | PCPAGE_AUTOMAP;
		} else {
			hit = abs(hit) - 1;
			value = buttVal[hit];
			if (gProcButtons & PROCBUTT_RIGHT) {
				gProcButtons &= ~PROCBUTT_RIGHT;
				if (gPCStatusFlag == 1) {
					gStatusJumpPC = gStatusPCIdx;
					if (PCOKToSelect(gPartyI[value]))
						gStatusJumpPC = gPartyI[value];
					else
						Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				} else if (gPCStatusFlag == 0)
					gStatusJumpPC = gLocalI[value];
				if (gStatusJumpPC != gStatusPCIdx)
					result = PCPAGE_NEWPC | PCPAGE_AUTOMAP;
			}
		}
	} else if (BUTT_FIELD(hit, gPCNextButtI, gPCNextButtN)) {
		if (hit > 0) {
			Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
			hit = abs(hit) - 1;
			value = buttVal[hit];
			gPCNextPress[value] = 200;
			UpdatePCPREVNEXT(value, buttX[hit], buttY[hit], 1);
			if (gPCStatusFlag == 1) {
				if (value)
					gStatusJumpPC = PCSTATUSNextButton(gStatusPCIdx);
				else
					gStatusJumpPC = PCSTATUSPrevButton(gStatusPCIdx);
				if (gStatusJumpPC != gStatusPCIdx)
					result = PCPAGE_NEWPC | PCPAGE_AUTOMAP;
			} else if (gPCStatusFlag == 0) {
				if (value)
					gStatusJumpPC = LPCSTATUSNextButton(gStatusPCIdx);
				else
					gStatusJumpPC = LPCSTATUSPrevButton(gStatusPCIdx);
				if (gStatusJumpPC != gStatusPCIdx)
					result = PCPAGE_NEWPC | PCPAGE_AUTOMAP;
			}
		}
	} else if (BUTT_FIELD(hit, gBookButtI, gBookButtN)) {
		gTagFlag = 1;
		if (abs(hit) != SB_Tag.field) {
			field = abs(hit) - 1;
			strcpy(gTagStr, bopstr[193 + buttVal[field]]);
			ButtonTag(field, gPcstIcon[buttVal[field]][0]->size.width / 2, 5, gTagStr);
		}
		if (hit > 0) {
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			value = buttVal[abs(hit) - 1];
			gBookPress[value] = 200;
			switch (value) {
			case PCBOOK_STATS: result = PCPAGE_SWITCH | PCPAGE_STATS; break;
			case PCBOOK_INVENTORY: result = PCPAGE_SWITCH | PCPAGE_INVENTORY; break;
			case PCBOOK_SPELLBOOK: result = PCPAGE_SWITCH | PCPAGE_SPELLBOOK; break;
			case PCBOOK_SKILLS: result = PCPAGE_SWITCH | PCPAGE_SKILLS; break;
			case PCBOOK_JOURNAL: result = PCPAGE_SWITCH | PCPAGE_JOURNAL; break;
			case PCBOOK_AUTOMAP: result = PCPAGE_SWITCH | PCPAGE_AUTOMAP; break;
			}
		}
	} else if (BUTT_FIELD(hit, gAMButtI, gAMButtN)) {
		if (!view)
			D6Err("DEEP6: DoMouseField AUTOMAP pMapView==NULL!");
		if (hit > 0) {
			value = buttVal[abs(hit) - 1];
			result = 1;
			switch (value) {
			case AMBUTT_ZOOMIN:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				if (view->scale >= 0.125)
					view->scale /= 2.0;
				Button_SetState(view->zoomIn, BUTTON_DOWN);
				Button_Draw(view->zoomIn);
				AMOpPress[AMBUTT_ZOOMIN] = 200;
				break;
			case AMBUTT_ZOOMOUT:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				if (view->scale <= 4.0)
					view->scale *= 2.0;
				Button_SetState(view->zoomOut, BUTTON_DOWN);
				Button_Draw(view->zoomOut);
				AMOpPress[AMBUTT_ZOOMOUT] = 200;
				break;
			case AMBUTT_RED:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				Levelmap_ChangeSelectedColor(view, ENTRY_RED);
				Button_SetState(view->red, BUTTON_DOWN);
				Button_Draw(view->red);
				Button_SetState(view->blue, BUTTON_UP);
				Button_SetState(view->green, BUTTON_UP);
				Button_SetState(view->skull, BUTTON_UP);
				break;
			case AMBUTT_GREEN:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				Levelmap_ChangeSelectedColor(view, ENTRY_GREEN);
				Button_SetState(view->green, BUTTON_DOWN);
				Button_Draw(view->green);
				Button_SetState(view->blue, BUTTON_UP);
				Button_SetState(view->red, BUTTON_UP);
				Button_SetState(view->skull, BUTTON_UP);
				break;
			case AMBUTT_BLUE:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				Levelmap_ChangeSelectedColor(view, ENTRY_BLUE);
				Button_SetState(view->blue, BUTTON_DOWN);
				Button_Draw(view->blue);
				Button_SetState(view->green, BUTTON_UP);
				Button_SetState(view->red, BUTTON_UP);
				Button_SetState(view->skull, BUTTON_UP);
				break;
			case AMBUTT_SKULL:
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				Button_SetState(view->green, BUTTON_UP);
				Button_SetState(view->red, BUTTON_UP);
				Button_SetState(view->blue, BUTTON_UP);
				Button_SetState(view->skull, BUTTON_DOWN);
				Button_Draw(view->skull);
				AMOpPress[AMBUTT_SKULL] = 200;
				if (view->selected >= 0) {
					Automap_DeleteMarker(view->map, view->selected);
					view->selected = -1;
					strcpy(view->text, "");
					view->length = strlen(view->text);
				}
				break;
			}
		}
	} else if (BUTT_FIELD(hit, gExitButtI, gExitButtN)) {
		if (hit > 0) {
			hit = abs(hit) - 1;
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			gJumpModule = SHOPOP_DONE;
			gJumpTime = 200;
			result = 1;
		}
	} else if (BUTT_FIELD(hit, gShopOpButtI, gShopOpButtN)) {
		gTagFlag = 1;
		if (abs(hit) != SB_Tag.field) {
			value = buttVal[abs(hit) - 1];
			ShopTag(abs(hit) - 1, value);
		}
		if (hit > 0) {
			hit = abs(hit) - 1;
			value = buttVal[hit];
			op = gShopOpVal[value];
			ClearShopOpGlow();
			gShopOpGlow[value] = 1;
			gShopOpPress[value] = 200;
			UpdateShopBalls(gShopOpButtI, gShopOpButtN, 1);
			SB_DrawTag(1);
			UpdateRefList();
			SB_EraseTag(0);
			Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
			switch (op) {
			case SHOPOP_RENAMEPC: case SHOPOP_DELETEPC: case SHOPOP_LEVELUP:
				gJumpModule = op;
				gJumpTime = 200;
				break;
			case SHOPOP_POOLGOLD:
				if (gPCStatusFlag == 0) {
					PoolPCGold(&lpc[gStatusPCIdx], -1);
					gShopOpGlow[value] = 0;
				}
				break;
			case SHOPOP_DONE:
				gJumpModule = SHOPOP_DONE;
				gJumpTime = 200;
				break;
			}
			result = 1;
		}
	}
	return result;
}

int UpdateAMOpButtons(MapView *view)
{
	int i, changed = 0;

	for (i = 0; i < AMBUTT_NUMOF; i++) {
		if (AMOpPress[i]) {
			if (AMOpPress[i] > g_frameMS)
				AMOpPress[i] -= g_frameMS;
			else {
				AMOpPress[i] = 0;
				changed = 1;
				if (view) {
					switch (i) {
					case AMBUTT_ZOOMIN: Button_SetState(view->zoomIn, BUTTON_UP); break;
					case AMBUTT_ZOOMOUT: Button_SetState(view->zoomOut, BUTTON_UP); break;
					case AMBUTT_SKULL: Button_SetState(view->skull, BUTTON_UP); break;
					}
				}
			}
		}
	}
	return changed;
}

void Levelmap_InitBigView(void)
{
}

void Levelmap_DeinitBigView(void)
{
}

int Levelmap_DoMapView(void *player, int index, int camera)
{
	char name[256];
	vec3_t position, playerPosition;
	Size size;
	MapView *view;
	int actor, dirty, done, result, field, header, hit, keys, action;

	g_pLevelmap = jhpMap_InitDedrickSupport(g_pJHPMap);
	if (!g_pLevelmap)
		return 1;
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	gStatusPCIdx = index;
	gTalkCursorFlag = 0;
	ClearKeyStates();
	ClearMouseButtons();
	InitPCStatusHeader(player);
	gWVFlag = 0;
	gTHWVFlag = 0;
	if (gPCStatusFlag == 1) {
		gWVFlag = 1;
		gStatusPCCameraIdx = camera;
		InitWVCamera(camera);
		EFX_Camera = &WVCamera;
	} else if (gTownThumb)
		gTHWVFlag = 1;

	actor = index;
	if (!g_pLevelmap)
		return 1;
	if (gPCStatusFlag == 1) {
		VectorCopy(gMonster[actor].position, position);
		D6_AdjustBase(gTerrain, position, 0.0f);
	} else {
		position[0] = position[1] = position[2] = 0.0f;
	}
	jhpMap_UpdateMapPos(g_pJHPMap, position);
	view = CreateMapView(g_pLevelmap);
	Automap_SetViewerPosition(g_pLevelmap->current, view->center);
	if (gPCStatusFlag == 1) {
		VectorCopy(gMonster[actor].position, playerPosition);
		D6_AdjustBase(gTerrain, playerPosition, 0.0f);
		Automap_RWCToMapC(g_pLevelmap->current, playerPosition, &PlayerMapPos);
	} else {
		playerPosition[0] = playerPosition[1] = playerPosition[2] = 0.0f;
		PlayerMapPos.x = PlayerMapPos.y = 0;
	}

	gNewInfoReady = 1;
	memset(AMOpPress, 0, sizeof AMOpPress);
	gSpecialPointer = -1;
	dirty = 1;
	result = 1;
	gJumpModule = -1;
	gJumpTime = 0;
	done = 0;

	do {
		if (g_CardFlag) {
			g_CardOrderFlag = -1;
			Card_InitScene();
		}
		CheckW95Msg();
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		header = 0;
		if (dirty) {
			DrawPCStatusHeader(player);
			header = 1;
		}
		if (gWVFlag)
			ShowWorldView(0);
		else if (gTHWVFlag)
			DrawTownThumb(gTownThumb);
		dirty = gNewInfoReady;
		dirty |= UpdatePcstBookFields();
		dirty |= UpdateAMOpButtons(view);
		for (;;) {
			ClearTarget();
			nMouseFields = 0;
			if (!gPCStatusFlag) {
				DrawScrollGold(gStatusPCIdx);
				if (!gLexiRefresh)
					gLexiRefresh = gNewInfoReady;
				field = LPCStatusUpdate(gStatusPCIdx, 0);
			} else if (gPCStatusFlag == 1)
				field = PCUpdateCheck(gStatusPCIdx, 0);
			if (gPCStatusFlag == 1)
				DrawCompass(gMonster[gStatusPCIdx].rotation[1]);
			gMoveArrowButtI = 0;
			gMoveArrowButtN = 0;
			DrawMainLip();
			field = Levelmap_SetMFields(view, field);
			field = SetPcstBookFields(field, PCBOOK_AUTOMAP, dirty | header);
			field = SetSTATButtons(player, field);
			field = SetPCNEXTButtons(field);
			hit = ProcessMouseIO(IOMODE_MENU);
			ProcessKeyboardIO(IOMODE_MENU);
			UpdateMapNoteCursor();
			if (gJumpModule != -1) {
				if (gJumpTime > g_frameMS) {
					if (SB_Tag.field)
						gTagFlag = 1;
					gJumpTime -= g_frameMS;
				} else {
					if (SB_Tag.field)
						SB_FreeTag();
					switch (gJumpModule) {
					case SHOPOP_RENAMEPC:
						if (gPCDeleteFlag) {
							strcpy(name, journalstr[12]);
							GetPCName(player, name);
						}
						gShopOpGlow[0] = 0;
						break;
					case SHOPOP_DELETEPC:
						if (gPCDeleteFlag && DeletePC(player, gStatusPCIdx))
							done = result = 1;
						gShopOpGlow[1] = 0;
						break;
					case SHOPOP_LEVELUP:
						PCLevelUp(player, gStatusPCIdx);
						gShopOpGlow[2] = 0;
						break;
					case SHOPOP_DONE:
						done = result = 1;
						gShopOpGlow[4] = 0;
						break;
					}
					gJumpModule = -1;
					gJumpTime = 0;
					gNewInfoReady = 1;
					gShopOpButtN = 0;
				}
				break;
			}
			if (view) {
				Automap_SetViewerPosition(g_pLevelmap->current, view->center);
				size.width = view->screen.right - view->screen.left;
				size.height = view->screen.bottom - view->screen.top;
				size.height *= view->scale;
				size.width *= view->scale;
				view->source = Levelmap_RectSizeToRect(view->level, size);
				if (view->state == MAPVIEW_EDIT)
					Levelmap_MapViewHandleBufferedKeys(view);
				else {
					keys = Levelmap_MapViewHandleKeys(view);
					if (keys & 2)
						done = 1;
					if (keys)
						dirty = 1;
				}
				action = Levelmap_DoMouseFieldInput(view, hit);
				if (action & PCPAGE_NEWPC) {
					result = action;
					done = 1;
				} else if (action & PCPAGE_SWITCH) {
					done = 1;
					result = action;
				} else if (action) {
					if (!dirty) {
						D6StatusUpdateWorldView();
						dirty = 1;
						continue;
					}
				} else {
					if (gProcButtons & (PROCBUTT_LEFT | PROCBUTT_LEFTHELD)) {
						gProcButtons &= ~PROCBUTT_LEFT;
						Levelmap_MapViewIOAbs(view, MOUSE_DOWN);
					} else
						Levelmap_MapViewIOAbs(view, MOUSE_UP);
					Levelmap_OnMouseMove(view, gMousepos);
				}
				if (view->dirty && !dirty) {
					D6StatusUpdateWorldView();
					dirty = 1;
					continue;
				}
				Levelmap_DrawMapView(view, gCanvas, dirty);
				done |= view->close;
				view->dirty = 0;
			} else {
				if (dirty)
					DrawOvlydrop(OVLYDROP_AUTOMAP);
				keys = Levelmap_MapViewHandleKeys(view);
				if (keys & 2)
					done = 1;
				if (keys) {
					D6StatusUpdateWorldView();
					dirty = 1;
					continue;
				}
				action = Levelmap_DoMouseFieldInput(view, hit);
				if (action & PCPAGE_NEWPC) {
					result = action;
					done = 1;
				} else if (action & PCPAGE_SWITCH) {
					done = 1;
					result = action;
				} else if (action && !dirty) {
					D6StatusUpdateWorldView();
					dirty = 1;
					continue;
				}
			}
			break;
		}
		if (gSpecialPointer == -1) {
			UseMousePointer(mousePtr[MPTR_POINT]);
			gSpecialPointer = 1;
		}
		LexiRefresh();
		UpdateShopBalls(gShopOpButtI, gShopOpButtN, dirty);
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (dirty)
			D6StatusUpdateWorldView();
		else if (gWVFlag || gTHWVFlag)
			UpdateWVWindow();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!done);

	if (g_CardFlag) {
		scr_ForceClip = 1;
		Card_InitScene();
		g_CardOrderFlag = 1;
		Card_CompleteScene(SCENE_NOVIEW);
	}
	if (SB_Tag.field)
		SB_FreeTag();
	nMouseFields = 0;
	SetPcstBookFields(0, PCBOOK_AUTOMAP, 1);
	gTalkCursorFlag = 0;
	MyKBClear(0);
	if (view) {
		TerminateEdit(view);
		view->state = MAPVIEW_IDLE;
		DeleteMapView(view);
	}
	DonePCStatusHeader(player);
	if (gPCStatusFlag == 1)
		EFX_Camera = gCamera;
	DoneOvlydrop();
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	hotkeyMODE = HOTKEY_NONE;
	jhpMap_FreeDedrickSupport(g_pJHPMap, g_pLevelmap);
	g_pLevelmap = NULL;
	if (g_CardFlag)
		scr_ForceClip = 0;
	return result;
}

int Levelmap_ValidRect(Levelmap *level)
{
	Size size;
	Automap *map;
	Rect view, *bounds;

	size.width = 75;
	size.height = 75;
	map = level->current;
	view = Levelmap_FindViewRect(level, size);
	bounds = &map->bounds;
	if (view.top < bounds->top || view.left < bounds->left ||
	    view.right >= bounds->right || view.bottom >= bounds->bottom)
		return 0;
	return 1;
}

void MakeMask(const char *filename, Size *sizes, int count)
{
	FILE *file;
	MapHeader header;
	int maps, offset, i, remaining;
	u16 run;
	u8 color;

	header.type = MAPMASK_TYPE;
	header.major = 1;
	header.revision = header.minor = 0;
	file = fopen(filename, "wb");
	fwrite(&header, 1, sizeof(header), file);
	maps = count;
	fwrite(&maps, 1, sizeof(maps), file);
	offset = sizeof(header) + sizeof(maps) + maps * sizeof(offset);
	for (i = 0; i < maps; i++) {
		fwrite(&offset, 1, sizeof(offset), file);
		offset += sizeof(Point);
		offset += sizes[i].width * sizes[i].height;
	}
	for (i = 0; i < maps; i++) {
		fwrite(&sizes[i], 1, sizeof(Point), file);
		remaining = sizes[i].height * sizes[i].width;
		while (remaining > MAX_WHITERUN) {
			run = MAX_WHITERUN;
			color = 0;
			fwrite(&run, sizeof(run), 1, file);
			fwrite(&color, 1, 1, file);
			remaining -= MAX_WHITERUN;
		}
		run = remaining;
		color = 0;
		fwrite(&run, sizeof(run), 1, file);
		fwrite(&color, 1, 1, file);
	}
	fclose(file);
}

void Levelmap_CleanUp(void)
{
	WIN32_FIND_DATAA data;
	char filename[64];
	HANDLE handle = FindFirstFileA("maps/smu*.lm", &data);

	if (handle != INVALID_HANDLE_VALUE) {
		do {
			strcpy(filename, "maps/");
			strcat(filename, data.cFileName);
			DeleteFileA(filename);
		} while (FindNextFileA(handle, &data) == 1);
	}
}

int Levelmap_CheckSpecialCases(Levelmap *level, int index, const vec3_t pos)
{
	int i;

	for (i = 0; i < NUM_TERRBOUNDS; i++) {
		if (level->world == g_LevelmapTerrBounds[i].level &&
		    level->bsp == g_LevelmapTerrBounds[i].bsp &&
		    pos[0] > g_LevelmapTerrBounds[i].first[0] &&
		    pos[1] < g_LevelmapTerrBounds[i].first[1] &&
		    pos[2] < g_LevelmapTerrBounds[i].first[2] &&
		    pos[0] < g_LevelmapTerrBounds[i].second[0] &&
		    pos[1] > g_LevelmapTerrBounds[i].second[1] &&
		    pos[2] > g_LevelmapTerrBounds[i].second[2]) {
			if (index == g_LevelmapTerrBounds[i].map)
				return 1;
			return 0;
		}
	}
	for (i = 0; i < NUM_TERRBOUNDS; i++)
		if (level->world == g_LevelmapTerrBounds[i].level &&
		    level->bsp == g_LevelmapTerrBounds[i].bsp && index == g_LevelmapTerrBounds[i].map)
			return 0;
	return 1;
}
