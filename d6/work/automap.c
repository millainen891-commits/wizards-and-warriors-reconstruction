#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "d6alloc.h"
#include "d6glob.h"
#include "jhpmap.h"
#include "msgreq.h"
#include "poly.h"
#include "screen.h"
#include "terrain.h"
#include "trig.h"
#include "palette.h"
#include "automap.h"

#define SMUDGE_RADIUS (3)
#define SMUDGE_SIZE (7)

Point g_AutoMapPoints[768];
int iNumPoints;
Button *g_pRedMarker = NULL, *g_pGreenMarker = NULL, *g_pBlueMarker = NULL;

Button *Automap_LoadMarkers(void)
{
	g_pRedMarker = Button_Create("maps/flag red off.bmp", "maps/flag red on.bmp");
	g_pGreenMarker = Button_Create("maps/flag green off.bmp", "maps/flag green on.bmp");
	g_pBlueMarker = Button_Create("maps/flag blue off.bmp", "maps/flag blue on.bmp");
	return g_pBlueMarker;
}

int Automap_UnloadMarkers(void)
{
	Button_Destroy(g_pRedMarker);
	Button_Destroy(g_pGreenMarker);
	return Button_Destroy(g_pBlueMarker);
}

int Automap_LoadFromStream(Automap *map, FILE *file)
{
	Size size;
	int has_detail;

	map->image = D6malloc(sizeof(Bitmap));
	if (!map->image) {
		D6Debug("Automap: out of memory", 1);
		return -1;
	}
	fread(&map->extent, sizeof(Point), 1, file);
	map->image->size.width = AUTOMAP_SIZE;
	map->image->size.height = AUTOMAP_SIZE;
	map->image->surface = NULL;
	fseek(file, map->extent.x * map->extent.y, SEEK_CUR);
	fseek(file, sizeof(Pal16), SEEK_CUR);
	map->image->palette = NULL;
	fread(&has_detail, sizeof(has_detail), 1, file);
	if (has_detail) {
		map->detail = D6malloc(sizeof(Bitmap));
		if (!map->detail) {
			D6Debug("Automap: out of memory", 1);
			return -4;
		}
		fread(&size, sizeof(size), 1, file);
		if (size.width != map->extent.x || size.height != map->extent.y)
			D6Debug("Automap: Detail map and mask size different!", 1);
		map->detail->size.width = AUTOMAP_SIZE;
		map->detail->size.height = AUTOMAP_SIZE;
		map->detail->surface = NULL;
		fseek(file, size.width * size.height, SEEK_CUR);
		fseek(file, sizeof(Pal16), SEEK_CUR);
		map->detail->palette = NULL;
	} else
		map->detail = NULL;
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

int Automap_SetDefaultMask(Automap *map)
{
	if (map->mask) {
		D6Debug("Automap: Already allocated mask!", 1);
		return -1;
	}
	if (!map->image) {
		D6Debug("Automap: Need to have a map loaded!", 1);
		return -2;
	}
	map->mask = Bitmap_Create(map->image->size);
	if (!map->mask) {
		D6Debug("Automap: Unable to load create bitmap mask!", 1);
		return -3;
	}
	map->mask->palette = NULL;
	memset(map->mask->surface, 255, map->mask->size.height * map->mask->size.width);
	return 0;
}

Automap *Automap_Load(const char *name)
{
	char path[64];
	Automap *map = D6calloc(1, sizeof(*map));

	if (!map) {
		D6Debug("Automap: Unable to alloc automap!", 1);
		return NULL;
	}
	strcpy(path, "");
	strcat(path, "maps/");
	strcat(path, name);
	strcat(path, ".bmp");
	map->image->size.width = AUTOMAP_SIZE;
	map->image->size.height = AUTOMAP_SIZE;
	map->image->surface = D6malloc(AUTOMAP_SIZE * AUTOMAP_SIZE);
	if (!map->image) {
		D6Debug("Automap: Unable to load automap bitmap!", 1);
		return NULL;
	}
	strcpy(path, "");
	strcat(path, "maps/");
	strcat(path, name);
	strcat(path, ".p16");
	map->image->palette = Pal16_Load(path);
	map->mask->size.width = AUTOMAP_SIZE;
	map->mask->size.height = AUTOMAP_SIZE;
	map->mask->surface = D6malloc(AUTOMAP_SIZE * AUTOMAP_SIZE);
	if (!map->mask) {
		D6Debug("Automap: Unable to load create bitmap mask!", 1);
		return NULL;
	}
	map->mask->palette = NULL;
	memset(map->mask->surface, 255, map->mask->size.height * map->mask->size.width);
	map->distance = AUTOMAP_VIEWDIST;
	map->orientation = 0;
	map->viewer.x = 0;
	map->viewer.y = 0;
	map->fov = ANGLE_90;
	map->detail = NULL;
	map->bounds.top = -1;
	map->bounds.left = -1;
	map->bounds.bottom = -1;
	map->bounds.right = -1;
	return map;
}

void Automap_Free(Automap *map)
{
	int i;

	if (map) {
		for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++)
			AutomapEntry_Free(map->markers[i]);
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
		if (map->mask) {
			if (map->mask->palette)
				Pal16_Free(map->mask->palette);
			if (map->mask->surface) {
				free(map->mask->surface);
				map->mask->surface = NULL;
			}
			free(map->mask);
			map->mask = NULL;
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
}

void AutoMap_Draw_Bitmap(Automap *map, Rect screen, Rect source, Canvas *canvas)
{
	float dx = (float)(source.right - source.left) / (screen.right - screen.left);
	float dy = (float)(source.bottom - source.top) / (screen.bottom - screen.top);
	float u, v;
	int x, y, sx, sy;
	u16 color;

	for (y = screen.top, v = source.top - map->bounds.top; y < screen.bottom; y++, v += dy) {
		x = screen.left;
		u = source.left - map->bounds.left;
		if (y >= 0 && v >= 0 && y < canvas->size.height && v < map->image->size.height) {
			while (x < screen.right) {
				if (x >= 0 && u >= 0 && x < canvas->size.width && u < map->image->size.width) {
					sy = (int)v;
					sx = (int)u;
					color = map->image->palette->shade[MAX_SHADE]
						[map->image->surface[sy * map->image->size.width + sx]];
					if (color)
						((u16 *)canvas->surface)[y * canvas->size.width + x] = color;
					else if (map->detail) {
						color = map->detail->palette->shade[MAX_SHADE]
							[map->detail->surface[sy * map->detail->size.width + sx]];
						((u16 *)canvas->surface)[y * canvas->size.width + x] = color;
					}
				}
				x++;
				u += dx;
			}
		}
	}
}

#define MAP_DRAW_SCALE(screen, source, first, last) \
	((float)((screen).last - (screen).first) / (float)((source).last - (source).first))

void Automap_Draw(Automap *map, Canvas *canvas, Rect screen, Rect source, int option, int selection)
{
	int index, i;
	JHPMap *overlay;
	Point point, dimensions;
	u16 color;

	if (!canvas) {
		D6Debug("Automap: NULL canvas!", 1);
		return;
	}
	jhpMap_Draw_Bitmap(map, screen, source, canvas);
	dimensions.x = g_pRedMarker->image[BUTTON_UP]->size.width;
	dimensions.y = g_pRedMarker->image[BUTTON_UP]->size.height;
	gMyClipL = screen.left;
	gMyClipT = screen.top;
	gMyClipR = screen.right;
	gMyClipB = screen.bottom;
	overlay = g_pJHPMap;
	if (overlay) {
		for (index = 0; index < overlay->objCount; index++) {
			point.x = RADAROBJ_X(overlay->objects[index]);
			point.y = RADAROBJ_Y(overlay->objects[index]);
			color = (overlay->objects[index] & RADAROBJ_RED) ? s_mapColor_RED : s_mapColor_WHITE;
			point.x -= source.left;
			point.y -= source.top;
			if (point.x >= 0 && point.y >= 0) {
				int mapWidth, screenWidth, screenHeight;

				screenWidth = screen.right - screen.left;
				mapWidth = source.right - source.left;
				point.x *= (float)screenWidth / (float)mapWidth;
				point.y *= (float)(screenHeight = screen.bottom - screen.top) /
						   (float)(source.bottom - source.top);
				point.x += ((float)screenWidth / (float)mapWidth) * 0.5;
				point.y += ((float)screenHeight / (float)(source.bottom - source.top)) * 0.5;
				point.x += screen.left;
				point.y += screen.top;
				if (point.x >= gMyClipL && point.x <= gMyClipR &&
				    point.y >= gMyClipT && point.y <= gMyClipB)
					*(u16 *)(canvas->surface + point.y * canvas->pitch + point.x * 2) = color;
			}
		}
	}
	for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++) {
		Point p;
		if (map->markers[i]) {
			p.x = map->markers[i]->position.x;
			p.y = map->markers[i]->position.y;
			p.x -= source.left;
			p.y -= source.top;
			if (p.x < 0 || p.y < 0)
				continue;
			p.x *= MAP_DRAW_SCALE(screen, source, left, right);
			p.y *= MAP_DRAW_SCALE(screen, source, top, bottom);
			p.x += MAP_DRAW_SCALE(screen, source, left, right) * 0.5;
			p.y += MAP_DRAW_SCALE(screen, source, top, bottom) * 0.5;
			p.x += screen.left;
			p.y += screen.top;
			p.x -= 7;
			p.y -= 7;
			if (p.x + dimensions.x < gMyClipL || p.x > gMyClipR ||
			    p.y + dimensions.y < gMyClipT || p.y > gMyClipB)
				continue;
			if (i == selection) {
				Button_SetState(g_pRedMarker, BUTTON_DOWN);
				Button_SetState(g_pBlueMarker, BUTTON_DOWN);
				Button_SetState(g_pGreenMarker, BUTTON_DOWN);
			} else {
				Button_SetState(g_pRedMarker, BUTTON_UP);
				Button_SetState(g_pBlueMarker, BUTTON_UP);
				Button_SetState(g_pGreenMarker, BUTTON_UP);
			}
			switch (map->markers[i]->color) {
			case ENTRY_RED:
				if (g_pRedMarker) {
					Button_SetPosition(g_pRedMarker, p);
					Button_Draw_Trans(g_pRedMarker);
				}
				break;
			case ENTRY_GREEN:
				if (g_pGreenMarker) {
					Button_SetPosition(g_pGreenMarker, p);
					Button_Draw_Trans(g_pGreenMarker);
				}
				break;
			case ENTRY_BLUE:
				if (g_pBlueMarker) {
					Button_SetPosition(g_pBlueMarker, p);
					Button_Draw_Trans(g_pBlueMarker);
				}
				break;
			}
		}
	}
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
}

#undef MAP_DRAW_SCALE

void Automap_DrawToScreen(Automap *map, Canvas *canvas, Rect screen, Size size, int option)
{
	Rect source;

	source.top = map->viewer.y - size.height / 2;
	source.bottom = map->viewer.y + size.height / 2;
	source.left = map->viewer.x - size.width / 2;
	source.right = map->viewer.x + size.width / 2;
	Automap_Draw(map, canvas, screen, source, option, 0);
}

void Automap_SetViewerPosition(Automap *map, Point position)
{
	map->viewer = position;
}

void Automap_SetViewerOrientation(Automap *map, int orientation)
{
	map->orientation = orientation;
}

void Automap_SetViewDistance(Automap *map, int distance)
{
	map->distance = distance;
}

void Automap_SmudgeMask(Bitmap *mask, Point pos)
{
	int brush[SMUDGE_SIZE * SMUDGE_SIZE] = {
		255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255,
		255, 255, 255,   0, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255,
		255, 255, 255, 255, 255, 255, 255
	};
	int x, y, col, row;

	for (y = -SMUDGE_RADIUS; y <= SMUDGE_RADIUS; y++) {
		if (pos.y + y >= 0 && pos.y + y < mask->size.height) {
			for (x = -SMUDGE_RADIUS, row = pos.y + y; x <= SMUDGE_RADIUS; x++) {
				col = pos.x + x;
				if (col >= 0 && col < mask->size.width) {
					if (mask->surface[row * mask->size.width + col] >
					    brush[(y + SMUDGE_RADIUS) * SMUDGE_SIZE + x + SMUDGE_RADIUS])
						mask->surface[row * mask->size.width + col] =
						    brush[(y + SMUDGE_RADIUS) * SMUDGE_SIZE + x + SMUDGE_RADIUS];
				}
			}
		}
	}
}

Point Automap_CastRayReturn(Bitmap *image, Bitmap *mask, Point start, Point end, int reveal)
{
	int y, x, step;
	u8 *pixel;
	unsigned offset;
	Point hit;

	x = start.x;
	y = start.y;
	if (abs(end.y - start.y) < abs(end.x - start.x)) {
		float slope = (float)(end.y - start.y) / (end.x - start.x);
		step = end.x < start.x ? -1 : 1;
		for (;;) {
			offset = y;
			if (x == end.x)
				break;
			if (x < 0 || y < 0 || x >= image->size.width || y >= image->size.height) {
				hit.x = x;
				hit.y = y;
				return hit;
			}
			offset = image->size.width * offset + x;
			pixel = image->surface + offset;
			if (*pixel) {
				hit.x = x;
				hit.y = y;
				Automap_SmudgeMask(mask, hit);
				return hit;
			}
			if (reveal) {
				hit.x = x;
				hit.y = y;
				Automap_SmudgeMask(mask, hit);
			}
			x += step;
			y = (int)(start.y + (x - start.x) * slope);
		}
	} else {
		float slope = (float)(end.x - start.x) / (end.y - start.y);
		step = end.y < start.y ? -1 : 1;
		for (;;) {
			offset = y;
			if (y == end.y)
				break;
			if (x < 0 || y < 0 || x >= image->size.width || y >= image->size.height) {
				hit.x = x;
				hit.y = y;
				return hit;
			}
			offset = image->size.width * offset + x;
			pixel = image->surface + offset;
			if (*pixel) {
				hit.x = x;
				hit.y = y;
				Automap_SmudgeMask(mask, hit);
				return hit;
			}
			if (reveal) {
				hit.x = x;
				hit.y = y;
				Automap_SmudgeMask(mask, hit);
			}
			y += step;
			x = (int)(start.x + (y - start.y) * slope);
		}
	}
	return end;
}

void Automap_CastRay(Bitmap *mask, Bitmap *image, Point start, Point end, u8 value)
{
	unsigned offset;
	float slope;
	u8 *pixel, *target;
	int y, x, step;

	x = start.x;
	y = start.y;
	if (abs(end.y - start.y) < abs(end.x - start.x)) {
		slope = (float)(end.y - start.y) / (end.x - start.x);
		step = end.x < start.x ? -1 : 1;
		for (;;) {
			offset = y;
			if (x == end.x)
				break;
			if (x < 0 || y < 0 || x >= mask->size.width || y >= mask->size.height)
				return;
			offset = mask->size.width * offset + x;
			pixel = image->surface + offset;
			if (*pixel) {
				target = mask->surface + offset;
				*target = value;
				return;
			}
			target = mask->surface + offset;
			*target = value;
			x += step;
			y = (int)(start.y + slope * (x - start.x));
		}
	} else {
		float slope = (float)(end.x - start.x) / (end.y - start.y);
		step = end.y < start.y ? -1 : 1;
		for (;;) {
			offset = y;
			if (y == end.y)
				break;
			if (x < 0 || y < 0 || x >= mask->size.width || y >= mask->size.height)
				return;
			offset = mask->size.width * offset + x;
			pixel = image->surface + offset;
			if (*pixel) {
				target = mask->surface + offset;
				*target = value;
				return;
			}
			target = mask->surface + offset;
			*target = value;
			y += step;
			x = (int)(start.x + slope * (y - start.y));
		}
	}
}

void Automap_UpdateMask(Automap *map)
{
	int angle = map->orientation - map->fov / 2;
	int last = map->orientation + map->fov / 2;
	Point end, hit, start;

	iNumPoints = 0;
	start.x = map->viewer.x - map->bounds.left;
	start.y = map->viewer.y - map->bounds.top;
	end.x = (int)(map->distance * gCos[angle & ANGLE_MASK]);
	end.y = (int)(map->distance * gSin[angle & ANGLE_MASK]);
	end.x += start.x;
	end.y += start.y;
	Automap_CastRayReturn(map->image, map->mask, start, end, 1);
	while ((angle & ANGLE_MASK) != (last & ANGLE_MASK)) {
		start.x = map->viewer.x - map->bounds.left;
		start.y = map->viewer.y - map->bounds.top;
		end.x = (int)(map->distance * gCos[angle & ANGLE_MASK]);
		end.y = (int)(map->distance * gSin[angle & ANGLE_MASK]);
		end.x += start.x;
		end.y += start.y;
		hit = Automap_CastRayReturn(map->image, map->mask, start, end, 0);
		if (iNumPoints) {
			if (g_AutoMapPoints[iNumPoints - 1].x != hit.x &&
			    g_AutoMapPoints[iNumPoints - 1].y != hit.y) {
				g_AutoMapPoints[iNumPoints].x = hit.x;
				g_AutoMapPoints[iNumPoints].y = hit.y;
				iNumPoints++;
			}
		} else {
			g_AutoMapPoints[iNumPoints].x = hit.x;
			g_AutoMapPoints[iNumPoints++].y = hit.y;
		}
		angle += 2;
	}
	Automap_CastRayReturn(map->image, map->mask, start, end, 1);
	g_AutoMapPoints[iNumPoints].x = map->viewer.x - map->bounds.left;
	g_AutoMapPoints[iNumPoints].y = map->viewer.y - map->bounds.top;
	iNumPoints++;
	Polygon_Draw(g_AutoMapPoints, iNumPoints, 0, 0, 0, map->mask);
}

void Automap_SetFOV(Automap *map, int fov)
{
	map->fov = fov;
}

void Automap_SetBoundingBox(Automap *map, vec3_t first, vec3_t second, int bsp)
{
	if (bsp != -1) {
		if (bsp == -5) {
			map->first[0] = first[0] + 322560.0f;
			map->first[1] = first[1] - 6144.0f;
			map->first[2] = first[2] + 105472.0f;
			map->second[0] = second[0] + 322560.0f;
			map->second[1] = second[1] - 6144.0f;
			map->second[2] = second[2] + 105472.0f;
		} else if (bsp == -7) {
			map->first[0] = first[0] + 414720.0f;
			map->first[1] = first[1] - 55296.0f;
			map->first[2] = first[2] + 154624.0f;
			map->second[0] = second[0] + 414720.0f;
			map->second[1] = second[1] - 55296.0f;
			map->second[2] = second[2] + 154624.0f;
		} else {
			VectorAdd(first, bspListBSP[bsp]->origin, map->first);
			VectorAdd(second, bspListBSP[bsp]->origin, map->second);
		}
	} else {
		VectorCopy(first, map->first);
		VectorCopy(second, map->second);
	}
}

void Automap_RWCToMapC(Automap *map, vec3_t world, Point *p)
{
	p->x = (int)(world[0] - map->first[0]);
	p->y = (int)(world[2] - map->second[2]);
	if (p->x < 0 || p->y < 0) {
		D6Debug("Automap: viewer in bad space!", 0);
		return;
	}
	p->x *= map->extent.x / (map->second[0] - map->first[0]);
	p->y *= map->extent.y / (map->first[2] - map->second[2]);
	p->y = map->extent.y - p->y;
}

void Automap_SetRWPos(Automap *map, vec3_t world)
{
	Point p;

	Automap_RWCToMapC(map, world, &p);
	map->viewer.x = p.x;
	map->viewer.y = p.y;
}

int Automap_ValidPos(Automap *map, const vec3_t position)
{
	if (map) {
		return position[0] > map->first[0] && position[0] <= map->second[0] &&
		    position[1] < map->first[1] && position[1] >= map->second[1] &&
		    position[2] < map->first[2] && position[2] >= map->second[2];
	}
	return 0;
}

int Automap_ValidPoint(Automap *map, Point p)
{
	return p.x >= 0 && p.x < map->image->size.width &&
	    p.y >= 0 && p.y < map->image->size.height;
}

AutomapEntry *AutomapEntry_Create(void)
{
	AutomapEntry *entry = D6calloc(1, sizeof(*entry));

	if (!entry) {
		D6Debug("AutomapEntry: Out of memory!", 1);
		return NULL;
	}
	return entry;
}

void AutomapEntry_Free(AutomapEntry *entry)
{
	if (entry) {
		if (entry->text) {
			free(entry->text);
			entry->text = NULL;
		}
		free(entry);
	}
}

int Automap_AddEntry(Automap *map, Point position, int color, const char *text)
{
	int index = 0;

	if (position.x < 0 || position.y < 0 || position.x >= map->extent.x || position.y >= map->extent.y)
		return -2;
	while (map->markers[index] && index < MAX_AUTOMAP_ENTRIES)
		index++;
	if (index < MAX_AUTOMAP_ENTRIES) {
		map->markers[index] = AutomapEntry_Create();
		map->markers[index]->text = D6malloc(strlen(text) + 1);
		if (!map->markers[index]->text) {
			D6Debug("automap: out of memory 1233", 1);
			return -2;
		}
		strcpy(map->markers[index]->text, text);
		map->markers[index]->position.x = position.x;
		map->markers[index]->position.y = position.y;
		map->markers[index]->color = color;
		return index;
	}
	return -1;
}

int Automap_EditMarker(Automap *map, int index, const char *text)
{
	if (index < 0 || index >= MAX_AUTOMAP_ENTRIES)
		return -1;
	if (!map)
		return -2;
	if (!map->markers[index])
		return -3;
	if (map->markers[index]->text) {
		free(map->markers[index]->text);
		map->markers[index]->text = NULL;
	}
	map->markers[index]->text = D6malloc(strlen(text) + 1);
	if (!map->markers[index]->text) {
		D6Debug("automap: out of memory 1267!", 1);
		return -4;
	}
	strcpy(map->markers[index]->text, text);
	return 0;
}

int Automap_MoveMarker(Automap *map, int index, Point position)
{
	if (index < 0 || index >= MAX_AUTOMAP_ENTRIES)
		return -1;
	if (!map)
		return -2;
	if (!map->markers[index])
		return -3;
	if (position.x < 0 || position.y < 0 ||
	    position.x >= map->image->size.width || position.y >= map->image->size.height)
		return -4;
	map->markers[index]->position.x = position.x;
	map->markers[index]->position.y = position.y;
	return 0;
}

int Automap_DeleteMarker(Automap *map, int index)
{
	if (index < 0 || index >= MAX_AUTOMAP_ENTRIES)
		return -1;
	if (!map)
		return -2;
	if (!map->markers[index])
		return -3;
	AutomapEntry_Free(map->markers[index]);
	map->markers[index] = NULL;
	return 0;
}

int Automap_MarkerClick(Automap *map, Point p, char **text)
{
	int i;
	Point center;

	for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++) {
		if (map->markers[i]) {
			center.x = map->markers[i]->position.x;
			center.y = map->markers[i]->position.y;
			if (center.x - 8 < p.x && center.x + 8 > p.x &&
			    center.y - 8 < p.y && center.y + 8 > p.y) {
				if (text)
					*text = map->markers[i]->text;
				return i;
			}
		}
	}
	if (text)
		*text = NULL;
	return -1;
}

int Automap_AddDetailMap(Automap *map, const char *name)
{
	char path[64];

	if (map->detail)
		return -3;
	strcpy(path, "");
	strcat(path, "maps/");
	strcat(path, name);
	strcat(path, ".bmp");
	map->detail->size.width = AUTOMAP_SIZE;
	map->detail->size.height = AUTOMAP_SIZE;
	map->detail->surface = D6malloc(AUTOMAP_SIZE * AUTOMAP_SIZE);
	if (!map->detail) {
		D6Debug("Automap: Unable to load automap bitmap!", 1);
		return -2;
	}
	strcpy(path, "");
	strcat(path, "maps/");
	strcat(path, name);
	strcat(path, ".p16");
	map->detail->palette = Pal16_Load(path);
	if (!map->detail->palette) {
		D6Debug("Automap: Unable to detailmap palette!", 1);
		return -4;
	}
	return 0;
}

int Automap_SaveMask(Automap *map, int index, Rect area, const char *name)
{
	MapHeader header;
	int count, offset, i;
	u8 *pixels;
	Size size;
	FILE *file;

	if (!map)
		return -1;
	file = fopen(name, "r+b");
	fread(&header, 1, sizeof(header), file);
	if (header.type != MAPMASK_TYPE || header.major != 1 || header.minor != 0 || header.revision != 0) {
		D6Debug("automap: Invalid mask file.", 1);
		return -1;
	}
	fread(&count, 1, sizeof(count), file);
	if (index >= count) {
		D6Debug("Automap: invalid sm!", 1);
		return -2;
	}
	for (i = 0; i <= index; i++)
		fread(&offset, 1, sizeof(offset), file);
	fseek(file, offset, SEEK_SET);
	fread(&size, 1, sizeof(size), file);
	pixels = map->mask->surface;
	fseek(file, area.top * size.width + area.left, SEEK_CUR);
	for (i = area.top; i < area.bottom; i++) {
		fwrite(pixels, 1, area.right - area.left, file);
		fseek(file, size.width - area.right + area.left, SEEK_CUR);
		pixels += area.right - area.left;
	}
	fclose(file);
	return 0;
}

int Automap_LoadMask(Automap *map, int index, Rect area, const char *name)
{
	MapHeader header;
	int count, offset, i;
	u8 *pixels;
	Size size;
	FILE *file;

	file = fopen(name, "rb");
	fread(&header, 1, sizeof(header), file);
	if (header.type != MAPMASK_TYPE || header.major != 1 || header.minor != 0 || header.revision != 0) {
		D6Debug("automap: Invalid mask file.", 1);
		return -1;
	}
	fread(&count, 1, sizeof(count), file);
	if (index >= count) {
		D6Debug("Automap: invalid sm!", 1);
		return -2;
	}
	for (i = 0; i <= index; i++)
		fread(&offset, 1, sizeof(offset), file);
	fseek(file, offset, SEEK_SET);
	fread(&size, 1, sizeof(size), file);
	pixels = map->mask->surface;
	fseek(file, area.top * size.width + area.left, SEEK_CUR);
	for (i = area.top; i < area.bottom; i++) {
		fread(pixels, 1, area.right - area.left, file);
		fseek(file, size.width - area.right + area.left, SEEK_CUR);
		pixels += area.right - area.left;
	}
	fclose(file);
	return 0;
}

void Automap_SaveMarkerData(Automap *map, int bsp, int index)
{
	char filename[64], text[256];
	Point position;
	int color, count, i;
	FILE *file;

	sprintf(filename, "maps/mm%db%d.lm", bsp, index);
	file = fopen(filename, "wb");
	if (file) {
		count = 0;
		fseek(file, 0, SEEK_SET);
		fwrite(&count, sizeof(count), 1, file);
		for (i = 0; i < MAX_AUTOMAP_ENTRIES; i++) {
			if (map->markers[i]) {
				position = map->markers[i]->position;
				color = map->markers[i]->color;
				strcpy(text, map->markers[i]->text);
				fwrite(&position, sizeof(position), 1, file);
				fwrite(&color, sizeof(color), 1, file);
				fwrite(text, sizeof(text), 1, file);
				count++;
			}
		}
		fseek(file, 0, SEEK_SET);
		fwrite(&count, sizeof(count), 1, file);
		fclose(file);
	}
}

void Automap_LoadMarkerData(Automap *map, int bsp, int index)
{
	char filename[64], text[256];
	Point position;
	int color, count, i;
	FILE *file;

	sprintf(filename, "maps/mm%db%d.lm", bsp, index);
	file = fopen(filename, "rb");
	if (file) {
		fseek(file, 0, SEEK_SET);
		fread(&count, sizeof(count), 1, file);
		for (i = 0; i < count; i++) {
			fread(&position, sizeof(position), 1, file);
			fread(&color, sizeof(color), 1, file);
			fread(text, sizeof(text), 1, file);
			Automap_AddEntry(map, position, color, text);
		}
		fclose(file);
	}
}

#define MASKERR_SOURCE (-1)
#define MASKERR_DEST (-2)
#define MASKERR_TYPE (-3)
#define MASKERR_READ (-4)
#define MASKERR_WRITE (-5)

int Automap_DecompressStream(FILE *input, FILE *output, int length)
{
	int status = 0, consumed = 0, i;
	u16 white;
	u8 black, pixel;

	while (consumed < length) {
		if (fread(&white, 2, 1, input) != 1) {
			status = MASKERR_READ;
			break;
		}
		pixel = 255;
		for (i = 0; i < white; i++) {
			if (fwrite(&pixel, 1, 1, output) != 1) {
				status = MASKERR_WRITE;
				goto done;
			}
		}
		consumed += white;
		if (fread(&black, 1, 1, input) != 1) {
			status = MASKERR_READ;
			break;
		}
		pixel = 0;
		for (i = 0; i < black; i++) {
			if (fwrite(&pixel, 1, 1, output) != 1) {
				status = MASKERR_WRITE;
				goto done;
			}
		}
		consumed += black;
	}
done:
	return status;
}

int Automap_DecompressMask(const char *source, const char *dest)
{
	MapHeader header;
	int count, offset, i;
	int status = 0;
	FILE *input, *output;
	Size size;

	input = fopen(source, "rb");
	if (!input) {
		status = MASKERR_SOURCE;
		goto done;
	}
	output = fopen(dest, "wb");
	if (!output) {
		status = MASKERR_DEST;
		goto done;
	}
	if (fread(&header, 1, sizeof(header), input) != sizeof(header)) {
		status = MASKERR_READ;
		goto done;
	}
	if (header.type != MAPMASK_TYPE || header.major != 1 || header.minor || header.revision) {
		status = MASKERR_TYPE;
		goto done;
	}
	if (fwrite(&header, 1, sizeof(header), output) != sizeof(header)) {
		status = MASKERR_WRITE;
		goto done;
	}
	if (fread(&count, 1, sizeof(count), input) != sizeof(count)) {
		status = MASKERR_READ;
		goto done;
	}
	if (fwrite(&count, 1, sizeof(count), output) != sizeof(count)) {
		status = MASKERR_WRITE;
		goto done;
	}
	for (i = 0; i < count; i++) {
		if (fread(&offset, 1, sizeof(offset), input) != sizeof(offset)) {
			status = MASKERR_READ;
			goto done;
		}
		if (fwrite(&offset, 1, sizeof(offset), output) != sizeof(offset)) {
			status = MASKERR_WRITE;
			goto done;
		}
	}
	for (i = 0; i < count; i++) {
		if (fread(&size, 1, sizeof(size), input) != sizeof(size)) {
			status = MASKERR_READ;
			goto done;
		}
		if (fwrite(&size, 1, sizeof(size), output) != sizeof(size)) {
			status = MASKERR_WRITE;
			goto done;
		}
		Automap_DecompressStream(input, output, size.width * size.height);
	}
done:
	if (input)
		fclose(input);
	if (output)
		fclose(output);
	return status;
}

int Automap_CompressStream(FILE *input, FILE *output, int length)
{
	u8 pixel;
	u8 black_run;
	u16 white_run;
	int black, white;
	int consumed;
	int status = 0;

	consumed = 0;
	if (fread(&pixel, 1, 1, input) != 1) {
		status = MASKERR_READ;
		goto done;
	}
	while (consumed < length) {
		white = 0;
		while (pixel) {
			white += 1;
			if (++consumed >= length)
				break;
			if (fread(&pixel, 1, 1, input) != 1) {
				status = MASKERR_READ;
				goto done;
			}
		}
		while (white > MAX_WHITERUN) {
			white_run = MAX_WHITERUN;
			if (fwrite(&white_run, 2, 1, output) != 1) {
				status = MASKERR_WRITE;
				goto done;
			}
			white -= MAX_WHITERUN;
			black_run = 0;
			if (fwrite(&black_run, 1, 1, output) != 1) {
				status = MASKERR_WRITE;
				goto done;
			}
		}
		white_run = white;
		if (fwrite(&white_run, 2, 1, output) != 1) {
			status = MASKERR_WRITE;
			goto done;
		}
		black = 0;
		while (!pixel) {
			black += 1;
			if (++consumed >= length)
				break;
			if (fread(&pixel, 1, 1, input) != 1) {
				status = MASKERR_READ;
				goto done;
			}
		}
		while (black > MAX_BLACKRUN) {
			black_run = MAX_BLACKRUN;
			if (fwrite(&black_run, 1, 1, output) != 1) {
				status = MASKERR_WRITE;
				goto done;
			}
			black -= MAX_BLACKRUN;
			black_run = 0;
			if (fwrite(&black_run, 1, 1, output) != 1) {
				status = MASKERR_WRITE;
				goto done;
			}
		}
		black_run = black;
		if (fwrite(&black_run, 1, 1, output) != 1) {
			status = MASKERR_WRITE;
			goto done;
		}
	}
done:
	return status;
}

int Automap_CompressMask(const char *source, const char *dest)
{
	MapHeader header;
	int count, offset, i;
	int status = 0;
	FILE *input, *output;
	Size size;

	input = fopen(source, "rb");
	if (!input) {
		status = MASKERR_SOURCE;
		goto done;
	}
	output = fopen(dest, "wb");
	if (!output) {
		status = MASKERR_DEST;
		goto done;
	}
	if (fread(&header, 1, sizeof(header), input) != sizeof(header)) {
		status = MASKERR_READ;
		goto done;
	}
	if (header.type != MAPMASK_TYPE || header.major != 1 || header.minor || header.revision) {
		status = MASKERR_TYPE;
		goto done;
	}
	if (fwrite(&header, 1, sizeof(header), output) != sizeof(header)) {
		status = MASKERR_WRITE;
		goto done;
	}
	if (fread(&count, 1, sizeof(count), input) != sizeof(count)) {
		status = MASKERR_READ;
		goto done;
	}
	if (fwrite(&count, 1, sizeof(count), output) != sizeof(count)) {
		status = MASKERR_WRITE;
		goto done;
	}
	for (i = 0; i < count; i++) {
		if (fread(&offset, 1, sizeof(offset), input) != sizeof(offset)) {
			status = MASKERR_READ;
			goto done;
		}
		if (fwrite(&offset, 1, sizeof(offset), output) != sizeof(offset)) {
			status = MASKERR_WRITE;
			goto done;
		}
	}
	for (i = 0; i < count; i++) {
		if (fread(&size, 1, sizeof(size), input) != sizeof(size)) {
			status = MASKERR_READ;
			goto done;
		}
		if (fwrite(&size, 1, sizeof(size), output) != sizeof(size)) {
			status = MASKERR_WRITE;
			goto done;
		}
		Automap_CompressStream(input, output, size.width * size.height);
	}
done:
	if (input)
		fclose(input);
	if (output)
		fclose(output);
	return status;
}
