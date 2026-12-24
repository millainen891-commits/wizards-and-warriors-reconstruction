#include <windows.h>
#include <io.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "automap.h"
#include "events.h"
#include "spoke.h"
#include "gamestat.h"
#include "d6glob.h"
#include "d6win95.h"
#include "globals.h"
#include "menu.h"
#include "msgreq.h"
#include "screen.h"
#include "winmain.h"
#include "worldobj.h"
#include "palette.h"
#include "rgb16.h"
#include "trig.h"

#define DISPLAY_MONS (1)
#define DISPLAY_ITEM (2)
#define DISPLAY_PROP (4)
#define DISPLAY_EVENT (8)
#define DISPLAY_ALL (15)

#define MAPPASS_ITEMS (0)
#define MAPPASS_PROPS (1)
#define MAPPASS_MONSTERS (2)
#define NUM_MAPPASSES (3)

#define MAX_MAPBSPS (32)
#define MAX_LABEL (22)

#define LABEL_CHARWIDTH (6)
#define LABEL_HEIGHT (8)
#define MAPOBJ_SCROLLSTEP (64)

typedef struct {
	Bitmap *image;
	Bitmap *detail;
	Size extent;
	Bitmap *mask;
	Point viewer;
	Rect bounds;
	int orientation;
	int distance;
	int fov;
	int bsp;
	vec3_t first;
	vec3_t second;
	AutomapEntry *markers[MAX_AUTOMAP_ENTRIES];
} Map;

typedef struct {
	Map *current;
	Map **maps;
	int count;
	int world;
	int bsp;
	int current_index;
} MapLevel;

extern int evdecl[], evdecldatacount[];

float gMapObjScale = 1.0f;
int gMapObjDisplayType = 0;
int gMapObjOffsetX = 0;
int gMapObjOffsetY = 0;
char *spokename[13] = {
	"Outdoor#0", "Crypt", "Temple", "Outdoor#1", "Shuru", "Mines", "Prison",
	"Caves", "Lich", "Sunken", "Shrine", "Outdoor#2", "Pyram"
};

static char mbspname[MAX_MAPBSPS][40];
static vec3_t mbsploca[MAX_MAPBSPS];
static int mbspnumber[MAX_MAPBSPS];
int prop_fd, ITEMIndex;
Map *gMapObjMap;
int MONSIndex, item_fd, TRIGIndex, trig_fd, PROPIndex, mons_fd;

int ReadMONS(int fd, int index, MonRec *record);
void FetchBspObjects(const char *name, const char *description, int area, const vec3_t origin);

void ReadTRIG(int fd, int index, TriggerRec *record)
{
	lseek(fd, index * sizeof(*record), SEEK_SET);
	read(fd, record, sizeof(*record));
	record->declaration = FindEventAddress(record->eventName);
	record->address = evdecl[record->declaration];
	record->data_count = evdecldatacount[record->declaration];
}

void EventMONS(int ordinal, int definition, int px, int py, int pz, int area)
{
	MonRec record;
	int x, y;
	char label[256];

	if (!(gMapObjDisplayType & DISPLAY_EVENT) || (gMapObjMap->bsp != -1 && area != gMapObjMap->bsp))
		return;
	if (px < gMapObjMap->first[0] || px > gMapObjMap->second[0] ||
	    pz < gMapObjMap->second[2] || pz > gMapObjMap->first[2] ||
	    py < gMapObjMap->second[1] || py > gMapObjMap->first[1])
		return;
	if (definition < 1)
		sprintf(zStr, "RANDOM_ENC");
	else {
		ReadMONS(mons_fd, definition, &record);
		strcpy(zStr, record.name);
		zStr[MAX_LABEL] = 0;
	}
	x = (px - gMapObjMap->first[0]) / 256;
	y = gMapObjMap->extent.height - (pz - gMapObjMap->second[2]) / 256;
	if (gMapObjScale != 0) {
		x *= gMapObjScale;
		y *= gMapObjScale;
	}
	x -= gMapObjOffsetX;
	y -= gMapObjOffsetY;
	sprintf(label, "E%d", ordinal);
	if (x >= 0 && y >= 0 && x + strlen(label) * LABEL_CHARWIDTH <= SCREEN_WIDTH && y + LABEL_HEIGHT <= SCREEN_HEIGHT)
		Text_DSTR(1, label, x, y, COLOR_WHITE, COLOR_GREEN, COLOR_BLACK, 1);
}

void ListEventMONS(int area)
{
	int i;
	TriggerRec trigger;

	if (gMapObjDisplayType & DISPLAY_EVENT) {
		for (i = 0; i < TRIGIndex; i++) {
			ReadTRIG(trig_fd, i + 1, &trigger);
			if (!strnicmp(trigger.eventName, "@MAKEMONSTER", 12)) {
				if (trigger.operands[4] == area)
					EventMONS(i, trigger.operands[0], trigger.operands[1], trigger.operands[2],
					    trigger.operands[3], area);
			} else if (!strnicmp(trigger.eventName, "@SPAWNAMONSTER", 14)) {
				if (trigger.operands[4] == area)
					EventMONS(i, trigger.operands[0], trigger.operands[1], trigger.operands[2],
					    trigger.operands[3], area);
			}
		}
	}
}

void OpenTRIG(int n)
{
	char name[80];

	LoadEventDCL("EVENTS.DCL");
	sprintf(name, "D6TRIG%02d.DAT", n);
	trig_fd = open(name, O_BINARY | O_RDWR);
	if (trig_fd == -1) {
		sprintf(zStr, "ERROR: Can't Open %s", name);
		D6Err(zStr);
	} else {
		lseek(trig_fd, 0, SEEK_SET);
		read(trig_fd, &TRIGIndex, sizeof(TRIGIndex));
	}
}

int ReadMONS(int fd, int index, MonRec *record)
{
	lseek(fd, index * sizeof(*record), SEEK_SET);
	return read(fd, record, sizeof(*record));
}

void OpenMONS(void)
{
	char name[80];

	strcpy(name, "D6MONS.DAT");
	mons_fd = open(name, O_BINARY | O_RDWR);
	if (mons_fd == -1) {
		sprintf(zStr, "ERROR: Can't Open %s", name);
		D6Err(zStr);
	} else {
		lseek(mons_fd, 0, SEEK_SET);
		read(mons_fd, &MONSIndex, sizeof(MONSIndex));
	}
}

void DisplayMONS(int ordinal, int definition, const vec3_t pos, int kind, int area)
{
	MonRec record;
	char label[256];
	int x, y, color;

	if (!(gMapObjDisplayType & DISPLAY_MONS) || (gMapObjMap->bsp != -1 && area != gMapObjMap->bsp))
		return;
	if (pos[0] < gMapObjMap->first[0] || pos[0] > gMapObjMap->second[0] ||
	    pos[2] < gMapObjMap->second[2] || pos[2] > gMapObjMap->first[2] ||
	    pos[1] < gMapObjMap->second[1] || pos[1] > gMapObjMap->first[1])
		return;
	ReadMONS(mons_fd, definition, &record);
	strcpy(zStr, record.name);
	zStr[MAX_LABEL] = 0;
	x = (pos[0] - gMapObjMap->first[0]) / 256;
	y = gMapObjMap->extent.height - (pos[2] - gMapObjMap->second[2]) / 256;
	if (gMapObjScale != 0) {
		x *= gMapObjScale;
		y *= gMapObjScale;
	}
	x -= gMapObjOffsetX;
	y -= gMapObjOffsetY;
	sprintf(label, "%d", ordinal);
	if (x >= 0 && y >= 0 && x + strlen(label) * LABEL_CHARWIDTH <= SCREEN_WIDTH && y + LABEL_HEIGHT <= SCREEN_HEIGHT) {
		color = (gMapObjMap->bsp == -1 && area != -1) ? COLOR_KEY : COLOR_RED;
		Text_DSTR(1, label, x, y, COLOR_WHITE, color, COLOR_BLACK, 1);
	}
}

int ReadITEM(int fd, int index, ItemRec *record)
{
	lseek(fd, index * sizeof(*record), SEEK_SET);
	return read(fd, record, sizeof(*record));
}

void OpenITEM(void)
{
	char name[80];

	strcpy(name, "D6ITEM.DAT");
	item_fd = open(name, O_BINARY | O_RDWR);
	if (item_fd == -1) {
		sprintf(zStr, "ERROR: Can't Open %s", name);
		D6Err(zStr);
	} else {
		lseek(item_fd, 0, SEEK_SET);
		read(item_fd, &ITEMIndex, sizeof(ITEMIndex));
	}
}

void DisplayITEM(int ordinal, int definition, const vec3_t pos, int area)
{
	ItemRec record;
	char label[256];
	int x, y;

	if (!(gMapObjDisplayType & DISPLAY_ITEM) || (gMapObjMap->bsp != -1 && gMapObjMap->bsp != area))
		return;
	if (pos[0] < gMapObjMap->first[0] || pos[0] > gMapObjMap->second[0] ||
	    pos[2] < gMapObjMap->second[2] || pos[2] > gMapObjMap->first[2] ||
	    pos[1] < gMapObjMap->second[1] || pos[1] > gMapObjMap->first[1])
		return;
	ReadITEM(item_fd, definition, &record);
	strcpy(zStr, record.name);
	zStr[MAX_LABEL] = 0;
	x = (pos[0] - gMapObjMap->first[0]) / 256;
	y = gMapObjMap->extent.height - (pos[2] - gMapObjMap->second[2]) / 256;
	if (gMapObjScale != 0) {
		x *= gMapObjScale;
		y *= gMapObjScale;
	}
	x -= gMapObjOffsetX;
	y -= gMapObjOffsetY;
	sprintf(label, "%d", ordinal);
	if (x >= 0 && y >= 0 && x + strlen(label) * LABEL_CHARWIDTH <= SCREEN_WIDTH && y + LABEL_HEIGHT <= SCREEN_HEIGHT)
		Text_DSTR(1, label, x, y, COLOR_WHITE, COLOR_BLUE, COLOR_BLACK, 1);
}

int ReadPROP(int fd, int index, PropRec *record)
{
	lseek(fd, index * sizeof(*record), SEEK_SET);
	return read(fd, record, sizeof(*record));
}

void OpenPROP(void)
{
	char name[80];

	strcpy(name, "D6PROP.DAT");
	prop_fd = open(name, O_BINARY | O_RDWR);
	if (prop_fd == -1) {
		sprintf(zStr, "ERROR: Can't Open %s", name);
		D6Err(zStr);
	} else {
		lseek(prop_fd, 0, SEEK_SET);
		read(prop_fd, &PROPIndex, sizeof(PROPIndex));
	}
}

void DisplayPROP(int ordinal, int definition, const vec3_t pos, int kind, int flags, int area)
{
	PropRec record;
	int x, y;
	char label[256];

	if (!(gMapObjDisplayType & DISPLAY_PROP) || (gMapObjMap->bsp != -1 && area != gMapObjMap->bsp))
		return;
	if (pos[0] < gMapObjMap->first[0] || pos[0] > gMapObjMap->second[0] ||
	    pos[2] < gMapObjMap->second[2] || pos[2] > gMapObjMap->first[2] ||
	    pos[1] < gMapObjMap->second[1] || pos[1] > gMapObjMap->first[1])
		return;
	ReadPROP(prop_fd, definition, &record);
	if (!(record.flags & 16))
		return;
	strcpy(zStr, record.name);
	zStr[MAX_LABEL] = 0;
	x = (pos[0] - gMapObjMap->first[0]) / 256;
	y = gMapObjMap->extent.height - (pos[2] - gMapObjMap->second[2]) / 256;
	if (gMapObjScale != 0) {
		x *= gMapObjScale;
		y *= gMapObjScale;
	}
	x -= gMapObjOffsetX;
	y -= gMapObjOffsetY;
	sprintf(label, "%d", ordinal);
	if (x >= 0 && y >= 0) {
		if (x + strlen(label) * LABEL_CHARWIDTH <= SCREEN_WIDTH && y + LABEL_HEIGHT <= SCREEN_HEIGHT)
			Text_DSTR(1, label, x, y, COLOR_WHITE, COLOR_GOLD, COLOR_BLACK, 1);
	}
}

void FetchTerrainObjects(const char *name)
{
	FILE *file = fopen(name, "rb");
	WorldObjRec record;
	int count, last, i, id, type;
	long pass;
	char description[80];

	if (!file)
		return;
	fread(&record, sizeof(record), 1, file);
	count = 0;
	last = record.tag - 1;
	for (pass = MAPPASS_ITEMS; pass < NUM_MAPPASSES; pass++) {
		for (i = 1; i <= last; i++) {
			fseek(file, i * sizeof(record), SEEK_SET);
			fread(&record, sizeof(record), 1, file);
			type = WORLDREC_TYPE(record.tag);
			id = WORLDREC_NUMBER(record.tag);
			switch (type) {
			case WORLDREC_ITEM:
				if (pass == MAPPASS_ITEMS)
					DisplayITEM(i, id, record.position, -1);
				break;
			case WORLDREC_PROP:
				if (pass == MAPPASS_PROPS)
					DisplayPROP(i, id, record.position, record.param[0], record.param[3], -1);
				break;
			case WORLDREC_MONSTER:
				if (pass == MAPPASS_MONSTERS)
					DisplayMONS(i, id, record.position, record.param[0], -1);
				break;
			case WORLDREC_BSP:
				if (pass == MAPPASS_ITEMS) {
					sprintf(mbspname[count], "%s.bol", record.name);
					mbspnumber[count] = record.param[0];
					mbsploca[count][0] = record.position[0] - record.param[1] * 1024.0;
					mbsploca[count][1] = record.position[1] - record.param[2] * 1024.0;
					mbsploca[count][2] = record.position[2] - record.param[3] * 1024.0;
					count++;
				}
				break;
			}
		}
		if (pass == MAPPASS_MONSTERS)
			ListEventMONS(-1);
	}
	fclose(file);
	for (i = 0; i < count; i++) {
		sprintf(description, "%s TERR-BSP", name);
		FetchBspObjects(mbspname[i], description, mbspnumber[i], mbsploca[i]);
	}
}

void FetchBspObjects(const char *name, const char *description, int area, const vec3_t origin)
{
	WorldObjRec record;
	vec3_t p;
	long pass;
	int i, id, last, type;
	FILE *file = fopen(name, "rb");

	if (!file)
		return;
	fread(&record, sizeof(record), 1, file);
	last = record.tag - 1;
	for (pass = MAPPASS_ITEMS; pass < NUM_MAPPASSES; pass++) {
		for (i = 1; i <= last; i++) {
			fseek(file, i * sizeof(record), SEEK_SET);
			fread(&record, sizeof(record), 1, file);
			type = WORLDREC_TYPE(record.tag);
			id = WORLDREC_NUMBER(record.tag);
			switch (type) {
			case WORLDREC_BSP:
				break;
			case WORLDREC_ITEM:
				if (pass == MAPPASS_ITEMS) {
					VectorAdd(record.position, origin, p);
					DisplayITEM(i, id, p, area);
				}
				break;
			case WORLDREC_PROP:
				if (pass == MAPPASS_PROPS) {
					VectorAdd(record.position, origin, p);
					DisplayPROP(i, id, p, record.param[0], record.param[3], area);
				}
				break;
			case WORLDREC_MONSTER:
				if (pass == MAPPASS_MONSTERS) {
					VectorAdd(record.position, origin, p);
					DisplayMONS(i, id, p, record.param[0], area);
				}
				break;
			}
		}
		if (pass == MAPPASS_MONSTERS)
			ListEventMONS(area);
	}
	fclose(file);
}

void FetchObjects(int spoke)
{
	vec3_t origin;

	origin[0] = 0;
	origin[1] = 0;
	origin[2] = 0;
	OpenMONS();
	OpenITEM();
	OpenPROP();
	OpenTRIG(spoke);
	switch (spoke) {
	case SPOKE_OUTDOOR0:
		FetchTerrainObjects("SPOKE00.TOL");
		break;
	case SPOKE_CRYPT:
		FetchBspObjects("crypta.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("cryptb.bol", "BSP-ONLY", 2, origin);
		break;
	case SPOKE_TEMPLE:
		FetchBspObjects("templea.bol", "BSP-ONLY", 2, origin);
		FetchBspObjects("templeb.bol", "BSP-ONLY", 1, origin);
		break;
	case SPOKE_OUTDOOR1:
		FetchTerrainObjects("SPOKE03.TOL");
		break;
	case SPOKE_SHURU:
		FetchBspObjects("shuru.bol", "BSP-ONLY", 1, origin);
		break;
	case SPOKE_MINES:
		FetchBspObjects("minesa.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("minesb.bol", "BSP-ONLY", 2, origin);
		FetchBspObjects("minesc.bol", "BSP-ONLY", 3, origin);
		FetchBspObjects("minesd.bol", "BSP-ONLY", 4, origin);
		break;
	case SPOKE_PRISON:
		FetchBspObjects("ogrea.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("ogreb.bol", "BSP-ONLY", 2, origin);
		FetchBspObjects("ogrec.bol", "BSP-ONLY", 3, origin);
		break;
	case SPOKE_CAVES:
		FetchBspObjects("dragona.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("dragonb.bol", "BSP-ONLY", 2, origin);
		FetchBspObjects("dragonc.bol", "BSP-ONLY", 3, origin);
		break;
	case SPOKE_LICH:
		FetchBspObjects("licha.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("lichb.bol", "BSP-ONLY", 2, origin);
		break;
	case SPOKE_SUNKEN:
		FetchBspObjects("sunkena.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("sunkenb.bol", "BSP-ONLY", 2, origin);
		break;
	case SPOKE_SHRINE:
		FetchBspObjects("shrinea.bol", "BSP-ONLY", 1, origin);
		break;
	case SPOKE_OUTDOOR2:
		FetchTerrainObjects("SPOKE11.TOL");
		break;
	case SPOKE_PYRAMID:
		FetchBspObjects("pyrama.bol", "BSP-ONLY", 1, origin);
		FetchBspObjects("pyramb.bol", "BSP-ONLY", 2, origin);
		break;
	}
	close(trig_fd);
	close(prop_fd);
	close(item_fd);
	close(mons_fd);
}

void MapObj_SetBoundingBox(Map *map, const vec3_t first, const vec3_t second, int bsp)
{
	map->bsp = bsp;
	if (bsp == -1) {
		VectorCopy(first, map->first);
		VectorCopy(second, map->second);
	} else {
		VectorCopy(first, map->first);
		VectorCopy(second, map->second);
	}
}

int MapObj_LoadFromStream(Map *map, FILE *file)
{
	int detail;

	map->image = malloc(sizeof(Bitmap));
	if (!map->image) {
		D6Debug("Automap: out of memory", 1);
		return -1;
	}
	fread(&map->image->size, sizeof(Size), 1, file);
	map->extent = map->image->size;
	map->image->surface = malloc(map->image->size.width * map->image->size.height);
	if (!map->image->surface) {
		D6Debug("Automap: out of memory!!!", 1);
		return -2;
	}
	fread(map->image->surface, map->image->size.width * map->image->size.height, 1, file);
	map->image->palette = malloc(sizeof(Pal16));
	if (!map->image->palette) {
		D6Debug("Automap out of memory", 1);
		return -3;
	}
	fread(map->image->palette, sizeof(Pal16), 1, file);
	if (gRGBBitsType != RGB_565)
		Pal16_ConvertRBGBits(map->image->palette, gRGBBitsType);
	fread(&detail, sizeof(detail), 1, file);
	if (detail) {
		map->detail = malloc(sizeof(Bitmap));
		if (!map->detail) {
			D6Debug("Automap: out of memory", 1);
			return -4;
		}
		fread(&map->detail->size, sizeof(Size), 1, file);
		map->detail->surface = malloc(map->detail->size.width * map->detail->size.height);
		if (!map->detail->surface) {
			D6Debug("Automap: out of memory!!!", 1);
			return -5;
		}
		fread(map->detail->surface, map->detail->size.width * map->detail->size.height, 1, file);
		map->detail->palette = malloc(sizeof(Pal16));
		if (!map->detail->palette) {
			D6Debug("Automap out of memory", 1);
			return -6;
		}
		fread(map->detail->palette, sizeof(Pal16), 1, file);
		if (gRGBBitsType != RGB_565)
			Pal16_ConvertRBGBits(map->detail->palette, gRGBBitsType);
	} else {
		map->detail = NULL;
	}
	map->bounds.top = -1;
	map->bounds.left = -1;
	map->bounds.bottom = -1;
	map->bounds.right = -1;
	map->distance = AUTOMAP_VIEWDIST;
	map->orientation = 0;
	map->viewer.x = 0;
	map->viewer.y = 0;
	map->fov = ANGLE_90;
	return 0;
}

void MapObj_Free(Map *map)
{
	if (!map)
		return;
	if (map->image) {
		if (map->image->palette) {
			Pal16_Free(map->image->palette);
			map->image->palette = NULL;
		}
		if (map->image->surface)
			free(map->image->surface);
		free(map->image);
		map->image = NULL;
	}
	if (map->detail) {
		if (map->detail->surface)
			free(map->detail->surface);
		if (map->detail->palette) {
			Pal16_Free(map->detail->palette);
			map->detail->palette = NULL;
		}
		free(map->detail);
		map->detail = NULL;
	}
}

FILE *MapObj_Open(const char *name)
{
	MapHeader header;
	FILE *file = fopen(name, "rb");

	if (!file) {
		sprintf(zStr, "levelmap %s not found!", name);
		D6Debug(zStr, 1);
		return NULL;
	}
	fread(&header, sizeof(header), 1, file);
	if (header.type != LEVELMAP_TYPE) {
		D6Debug("Levelmap: wrong type!", 1);
		return NULL;
	}
	if (header.major != 1) {
		D6Debug("Levelmap: wrong version!", 1);
		return NULL;
	}
	if (header.minor) {
		D6Debug("Levelmap: wrong version!", 1);
		return NULL;
	}
	if (header.revision) {
		D6Debug("Levelmap: wrong version!", 1);
		return NULL;
	}
	return file;
}

int MapObj_Load(MapLevel *level, const char *name)
{
	FILE *file;
	MapDirectoryEntry entry;
	int count, i;
	long saved;

	file = MapObj_Open(name);
	if (!file)
		return -1;
	fread(&count, sizeof(count), 1, file);
	level->count = count;
	level->maps = malloc(count * sizeof(*level->maps));
	if (!level->maps) {
		D6Debug("Levelmap: Out of memory!", 1);
		return -6;
	}
	for (i = 0; i < level->count; i++)
		level->maps[i] = NULL;
	for (i = 0; i < count; i++) {
		level->maps[i] = malloc(sizeof(Map));
		if (!level->maps[i]) {
			D6Debug("Levelmap: Out of memory!", 1);
			return -8;
		}
		memset(level->maps[i], 0, sizeof(Map));
		fread(&entry, sizeof(entry), 1, file);
		MapObj_SetBoundingBox(level->maps[i], entry.first, entry.second, entry.bsp);
		saved = ftell(file);
		fseek(file, entry.offset, SEEK_SET);
		if (MapObj_LoadFromStream(level->maps[i], file) < 0) {
			D6Debug("Couldn't load automap file!", 1);
			return -7;
		}
		fseek(file, saved, SEEK_SET);
	}
	fclose(file);
	return 0;
}

MapLevel *MapObj_Create(int world, int bsp)
{
	char name[64];
	MapLevel *level = malloc(sizeof(*level));

	if (!level) {
		D6Debug("Out of memory!!!", 1);
		return NULL;
	}
	sprintf(name, "../levelmap/lm%db%d.lm", world, bsp);
	if (MapObj_Load(level, name) < 0) {
		free(level);
		return NULL;
	}
	level->current = NULL;
	level->current_index = -1;
	level->world = world;
	level->bsp = bsp;
	return level;
}

void MapObj_FreeMap(MapLevel *level)
{
	int i;

	if (!level)
		return;
	level->current = NULL;
	level->current_index = -1;
	if (level->count > 0 && level->maps) {
		for (i = 0; i < level->count; i++) {
			if (level->maps[i]) {
				MapObj_Free(level->maps[i]);
				level->maps[i] = NULL;
			}
		}
		free(level->maps);
	}
	level->maps = NULL;
	level->count = 0;
}

int MapObj_SetMap(MapLevel *level, int index)
{
	if (index < 0 || index >= level->count)
		index = 0;
	level->current = level->maps[index];
	level->current_index = index;
	return index;
}

void DrawArea8PalScale(Bitmap *bitmap, int x, int y, int width, int height,
	int scaledHeight, Canvas *canvas, int destX, int destY, int bank)
{
	float yStep = (float)bitmap->size.height / scaledHeight, xStep = yStep, sourceY = y * yStep;
	float sourceX;
	u8 *dst = canvas->surface + destY * canvas->pitch + 2 * destX;
	u8 *row;
	int startX = (int)(x * xStep);
	u16 *palette = bitmap->palette->shade[0] + (bank << 8);

	while (height > 0) {
		row = bitmap->surface + (int)sourceY * bitmap->size.width + startX;
		sourceX = 0;
		for (x = 0; x < width; x++) {
			((u16 *)dst)[x] = palette[row[(int)sourceX]];
			sourceX += xStep;
		}
		sourceY += yStep;
		dst += canvas->pitch;
		height--;
	}
}

void DrawPMap(Bitmap *bitmap, int left, int top, int areaWidth, int areaHeight)
{
	Size scaled;
	int x, y, width, height;

	if (gMapObjScale != 0) {
		scaled.width = (int)(bitmap->size.width * gMapObjScale);
		scaled.height = (int)(bitmap->size.height * gMapObjScale);
	} else {
		scaled.width = bitmap->size.width;
		scaled.height = bitmap->size.height;
	}

	x = left;
	y = top;
	width = areaWidth;
	height = areaHeight;
	if (x + width > SCREEN_WIDTH)
		width = SCREEN_WIDTH - x;
	if (y + height > SCREEN_HEIGHT)
		height = SCREEN_HEIGHT - y;
	if (width > scaled.width) {
		gMapObjOffsetX = 0;
		width = scaled.width;
	} else if (gMapObjOffsetX > scaled.width - width)
		gMapObjOffsetX = scaled.width - width;
	if (height > scaled.height) {
		gMapObjOffsetY = 0;
		height = scaled.height;
	} else if (gMapObjOffsetY > scaled.height - height)
		gMapObjOffsetY = scaled.height - height;
	DrawArea8PalScale(bitmap, gMapObjOffsetX, gMapObjOffsetY, width, height, scaled.height, gCanvas, x, y, 0);
}

void DisplayMapInfo(Map *map, int number, int count, int spoke)
{
	char info[256];

	sprintf(zStr, "%s%s%s%s", gMapObjDisplayType & DISPLAY_EVENT ? "U" : "-",
	    gMapObjDisplayType & DISPLAY_ITEM ? "I" : "-", gMapObjDisplayType & DISPLAY_MONS ? "O" : "-", gMapObjDisplayType & DISPLAY_PROP ? "P" : "-");
	sprintf(info, "%s Map#%d%c%d Bsp#:%d ULT:%6.2f,%6.2f,%6.2f LRB:%6.2f,%6.2f,%6.2f  %s",
		spokename[spoke], number, '/', count, map->bsp, map->first[0], map->first[1], map->first[2],
		map->second[0], map->second[1], map->second[2], zStr);
	Text_DSTR(1, info, 2, 460, COLOR_WHITE, COLOR_BLACK, COLOR_BLACK, 1);
}

void MapObj_Map(void)
{
	Bitmap *image;
	int layer, requested, count;
	MapLevel *maps, *view;
	int index, spoke, selected, dirty;

	gEndDeep6 = 0;
	gGameState = GS_MAIN;
	ClearKeyStates();
	ClearMouseButtons();
	gMapObjDisplayType = DISPLAY_ALL;
	spoke = SPOKE_OUTDOOR0;
	requested = SPOKE_OUTDOOR0;
	layer = 1;
	maps = MapObj_Create(0, spoke);
	selected = 0;
	count = maps->count;
	MapObj_SetMap(maps, 0);
	gMapObjMap = maps->current;
	gMapObjOffsetX = 0;
	gMapObjOffsetY = 0;
	dirty = 1;
	while (!gEndDeep6) {
		CheckW95Msg();
		if (GetAsyncKeyState(VK_ESCAPE))
			gEndDeep6 = 1;
		if (GetAsyncKeyState('Y') & 1) {
			if (gMapObjDisplayType)
				gMapObjDisplayType = 0;
			else
				gMapObjDisplayType = DISPLAY_ALL;
			dirty = 1;
		}
		if (GetAsyncKeyState('U') & 1) {
			if (gMapObjDisplayType & DISPLAY_EVENT)
				gMapObjDisplayType &= ~DISPLAY_EVENT;
			else
				gMapObjDisplayType |= DISPLAY_EVENT;
			dirty = 1;
		}
		if (GetAsyncKeyState('I') & 1) {
			if (gMapObjDisplayType & DISPLAY_ITEM)
				gMapObjDisplayType &= ~DISPLAY_ITEM;
			else
				gMapObjDisplayType |= DISPLAY_ITEM;
			dirty = 1;
		}
		if (GetAsyncKeyState('O') & 1) {
			if (gMapObjDisplayType & DISPLAY_MONS)
				gMapObjDisplayType &= ~DISPLAY_MONS;
			else
				gMapObjDisplayType |= DISPLAY_MONS;
			dirty = 1;
		}
		if (GetAsyncKeyState('P') & 1) {
			if (gMapObjDisplayType & DISPLAY_PROP)
				gMapObjDisplayType &= ~DISPLAY_PROP;
			else
				gMapObjDisplayType |= DISPLAY_PROP;
			dirty = 1;
		}
		if (GetAsyncKeyState('Z') & 1) {
			gMapObjOffsetX = (gMapObjOffsetX + SCREEN_WIDTH / 2) * 2 - SCREEN_WIDTH / 2;
			gMapObjOffsetY = (gMapObjOffsetY + SCREEN_HEIGHT / 2) * 2 - SCREEN_HEIGHT / 2;
			gMapObjScale *= 2.0f;
			dirty = 1;
		}
		if (GetAsyncKeyState('X') & 1) {
			gMapObjOffsetX = (gMapObjOffsetX + SCREEN_WIDTH / 2) / 2 - SCREEN_WIDTH / 2;
			if (gMapObjOffsetX < 0)
				gMapObjOffsetX = 0;
			gMapObjOffsetY = (gMapObjOffsetY + SCREEN_HEIGHT / 2) / 2 - SCREEN_HEIGHT / 2;
			if (gMapObjOffsetY < 0)
				gMapObjOffsetY = 0;
			gMapObjScale *= 0.5f;
			dirty = 1;
		}
		if (GetAsyncKeyState('Q') & 1)
			requested = SPOKE_OUTDOOR0;
		if (GetAsyncKeyState('1') & 1)
			requested = SPOKE_CRYPT;
		if (GetAsyncKeyState('2') & 1)
			requested = SPOKE_TEMPLE;
		if (GetAsyncKeyState('3') & 1)
			requested = SPOKE_OUTDOOR1;
		if (GetAsyncKeyState('4') & 1)
			requested = SPOKE_SHURU;
		if (GetAsyncKeyState('5') & 1)
			requested = SPOKE_MINES;
		if (GetAsyncKeyState('6') & 1)
			requested = SPOKE_PRISON;
		if (GetAsyncKeyState('7') & 1)
			requested = SPOKE_CAVES;
		if (GetAsyncKeyState('8') & 1)
			requested = SPOKE_LICH;
		if (GetAsyncKeyState('9') & 1)
			requested = SPOKE_SUNKEN;
		if (GetAsyncKeyState('0') & 1)
			requested = SPOKE_SHRINE;
		if (GetAsyncKeyState('W') & 1)
			requested = SPOKE_OUTDOOR2;
		if (GetAsyncKeyState('E') & 1)
			requested = SPOKE_PYRAMID;
		if (requested != spoke) {
			MapObj_FreeMap(maps);
			spoke = requested;
			maps = MapObj_Create(0, spoke);
			count = maps->count;
			layer = 1;
			selected = 0;
			MapObj_SetMap(maps, 0);
			gMapObjMap = maps->current;
			gMapObjOffsetX = 0;
			gMapObjOffsetY = 0;
			dirty = 1;
		}
		if (GetAsyncKeyState('M') & 1) {
			layer ^= 1;
			dirty = 1;
		}
		if (GetAsyncKeyState(VK_NUMPAD4)) {
			gMapObjOffsetX -= MAPOBJ_SCROLLSTEP;
			if (gMapObjOffsetX < 0)
				gMapObjOffsetX = 0;
			dirty = 1;
		}
		if (GetAsyncKeyState(VK_NUMPAD6)) {
			gMapObjOffsetX += MAPOBJ_SCROLLSTEP;
			dirty = 1;
		}
		if (GetAsyncKeyState(VK_NUMPAD8)) {
			gMapObjOffsetY -= MAPOBJ_SCROLLSTEP;
			if (gMapObjOffsetY < 0)
				gMapObjOffsetY = 0;
			dirty = 1;
		}
		if (GetAsyncKeyState(VK_NUMPAD2)) {
			gMapObjOffsetY += MAPOBJ_SCROLLSTEP;
			dirty = 1;
		}
		if (GetAsyncKeyState(VK_LEFT) & 1) {
			selected = (selected - 1 + count) % count;
			view = maps;
			index = selected;
			if (index < 0 || index >= view->count)
				index = 0;
			view->current = view->maps[index];
			view->current_index = index;
			gMapObjMap = maps->current;
			dirty = 1;
		}
		if (GetAsyncKeyState(VK_RIGHT) & 1) {
			selected = (selected + 1) % count;
			MapObj_SetMap(maps, selected);
			gMapObjMap = maps->current;
			dirty = 1;
		}
		if (dirty) {
			D6_Canvas_FillArea16(gCanvas, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0);
			image = layer ? maps->current->detail : maps->current->image;
			DrawPMap(image, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
			FetchObjects(spoke);
			DisplayMapInfo(maps->current, selected, count, spoke);
			Screen_Update();
			dirty = 0;
		}
	}
	MapObj_FreeMap(maps);
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
}
