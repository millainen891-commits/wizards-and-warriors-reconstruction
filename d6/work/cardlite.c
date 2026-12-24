#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "bspfile.h"
#include "d6alloc.h"
#include "deep6.h"
#include "fileutil.h"
#include "llist.h"
#include "trig.h"
#include "cardlite.h"

#define MAX_RGBENTRIES (128)

typedef struct RGBEntry RGBEntry;
struct RGBEntry {
	RGBEntry *next;
	RGBEntry *prev;
	ColoredLight *light;
	float illumination;
	float weight;
	u8 unk_0014[20];
};

RGBEntry g_RGBList[MAX_RGBENTRIES];

int g_numRGBconsidered = 0;
int g_OldLightStyle = 0;
RGBEntry *g_RGBListHEAD = 0;
int g_numRGBList = 0;
float g_RGBIllumTotal = 0.0f;
int gNEWRGBCalculateFlag = 0;

void Load_BSP_ColoredLights(BSPFile *w)
{
	char path[1024];
	vec3_t world;
	ColoredLight *light, *source;
	FILE *fp, *styles;
	unsigned color;
	int i;

	strcpy(path, w->filename);
	StripExtension(path);
	DefaultExtension(path, ".lgt");
	fp = fopen(path, "rb");
	if (!fp) {
		w->num_colored_lights = 0;
		w->colored_lights = NULL;
		return;
	}
	fseek(fp, 0, SEEK_END);
	w->num_colored_lights = ftell(fp);
	w->num_colored_lights /= 16;
	fseek(fp, 0, SEEK_SET);
	w->colored_lights = D6malloc(sizeof(ColoredLight) * w->num_colored_lights);
	for (i = 0; i < w->num_colored_lights; i++) {
		source = &w->colored_lights[i];
		fread(source->position, sizeof(float), 1, fp);
		fread(&source->position[1], sizeof(float), 1, fp);
		fread(&source->position[2], sizeof(float), 1, fp);
		fread(&source->radius, sizeof(float), 1, fp);
		source->radius *= 16.0;
		source->object = NULL;
	}
	fclose(fp);
	strcpy(path, w->filename);
	StripExtension(path);
	DefaultExtension(path, ".rgb");
	fp = fopen(path, "rb");
	if (!fp) {
		for (i = 0; i < w->num_colored_lights; i++)
			w->colored_lights[i].red = w->colored_lights[i].green = w->colored_lights[i].blue = 255.0f;
	} else {
		for (i = 0; i < w->num_colored_lights; i++) {
			fread(&color, sizeof(color), 1, fp);
			w->colored_lights[i].red = color & 0xff;
			w->colored_lights[i].green = (color & 0xff00) >> 8;
			w->colored_lights[i].blue = (color & 0xff0000) >> 16;
		}
		fclose(fp);
	}
	strcpy(path, w->filename);
	StripExtension(path);
	DefaultExtension(path, ".int");
	styles = fopen(path, "rb");
	if (!styles) {
		for (i = 0; i < w->num_colored_lights; i++)
			w->colored_lights[i].style = 0;
	} else {
		for (i = 0; i < w->num_colored_lights; i++)
			fread(&w->colored_lights[i].style, sizeof(int), 1, styles);
		fclose(styles);
	}
	for (i = 0; i < w->num_colored_lights; i++) {
		light = &w->colored_lights[i];
		Bsp2WorldTrans(w, light->position, world);
		light->object = LightObj_Create(0, world, light, w);
	}
}

void Free_BSP_ColoredLights(BSPFile *w)
{
	int i;

	for (i = 0; i < w->num_colored_lights; i++)
		LightObj_Free(w->colored_lights[i].object);
	w->colored_lights = NULL;
	if (w->colored_lights) {
		free(w->colored_lights);
		w->colored_lights = NULL;
	}
}

void RGBList_Add(LightObj *object, float distance, float radius)
{
	RGBEntry *entry;

	if (g_numRGBList < MAX_RGBENTRIES) {
		entry = &g_RGBList[g_numRGBList++];
		if (!g_RGBListHEAD) {
			g_RGBListHEAD = entry;
			g_RGBListHEAD->prev = NULL;
			g_RGBListHEAD->next = NULL;
		} else {
			entry->next = NULL;
			entry->prev = g_RGBListHEAD;
			g_RGBListHEAD->next = entry;
			g_RGBListHEAD = entry;
		}
		entry->illumination = 1.0f - distance / radius;
		g_RGBIllumTotal += entry->illumination;
		entry->light = object->owner;
	}
}

void RGBList_Clear(void)
{
	g_RGBListHEAD = NULL;
	g_numRGBList = 0;
	g_RGBIllumTotal = 0;
}

static int Get_Y_Angle(const vec3_t direction)
{
	vec3_t flat;
	float num, den;
	int quadrant, offset, angle;

	if (direction[0] == 0 && direction[2] == 0)
		return 0;
	VectorCopy(direction, flat);
	flat[1] = 0;
	VectorNormalize(flat);
	if (flat[2] > 0 && flat[0] >= 0)
		quadrant = 0;
	else if (flat[0] > 0 && flat[2] <= 0)
		quadrant = 1;
	else if (flat[2] < 0 && flat[0] <= 0)
		quadrant = 2;
	else if (flat[0] < 0 && flat[2] >= 0)
		quadrant = 3;
	else
		return 0;
	VectorScale(flat, 100.0f, flat);
	switch (quadrant) {
	case 0:
		num = fabs(flat[0]);
		den = fabs(flat[2]);
		offset = 0;
		break;
	case 1:
		num = fabs(flat[2]);
		den = fabs(flat[0]);
		offset = ANGLE_90;
		break;
	case 2:
		num = fabs(flat[0]);
		den = fabs(flat[2]);
		offset = ANGLE_180;
		break;
	case 3:
		num = fabs(flat[2]);
		den = fabs(flat[0]);
		offset = ANGLE_270;
		break;
	}
	if (den == 0)
		return 0;
	angle = ((int)(atan(num / den) / 6.283185 * 1024.0) + offset) % ANGLE_360;
	if (angle > ANGLE_180)
		angle -= ANGLE_360;
	return angle;
}

void RGBList_Calculate(const vec3_t at, float *red, float *green,
	float *blue, float *illum, vec3_t direction)
{
	RGBEntry *entry, *brightest;
	vec3_t delta;
	float maximum, angleDelta;
	int angle, heading;

	if (!g_RGBListHEAD) {
		*red = *green = *blue = 0;
		*illum = 0.05f;
		direction[2] = 1;
		direction[0] = direction[1] = 0;
		return;
	}
	*illum = *red = *green = *blue = 0;
	maximum = -99999;
	for (entry = g_RGBListHEAD; entry; entry = entry->prev) {
		entry->weight = entry->illumination / g_RGBIllumTotal;
		if (!gNEWRGBCalculateFlag) {
			*red += entry->light->red * entry->weight;
			*green += entry->light->green * entry->weight;
			*blue += entry->light->blue * entry->weight;
			*illum += entry->illumination * entry->weight;
		}
		if (entry->illumination > maximum) {
			brightest = entry;
			maximum = entry->illumination;
		}
	}
	VectorSubtract(brightest->light->object->position, at, delta);
	angle = Get_Y_Angle(delta);
	angleDelta = 0;
	if (gNEWRGBCalculateFlag) {
		*illum = brightest->illumination;
		*red = brightest->light->red * brightest->illumination;
		*green = brightest->light->green * brightest->illumination;
		*blue = brightest->light->blue * brightest->illumination;
	}
	for (entry = g_RGBListHEAD; entry; entry = entry->prev) {
		if (entry != brightest) {
			if (gNEWRGBCalculateFlag) {
				*illum += entry->illumination * entry->weight;
				*red += entry->light->red * entry->illumination;
				*green += entry->light->green * entry->illumination;
				*blue += entry->light->blue * entry->illumination;
			}
			VectorSubtract(entry->light->object->position, at, delta);
			heading = Get_Y_Angle(delta);
			angleDelta += VecAngleDif(angle, heading) * entry->weight;
		}
	}
	if (gNEWRGBCalculateFlag) {
		if (*illum > 1)
			*illum = 1;
		if (*red > 255)
			*red = 255;
		if (*green > 255)
			*green = 255;
		if (*blue > 255)
			*blue = 255;
	}
	angle = (angle + (int)angleDelta) & ANGLE_MASK;
	direction[0] = gCos[angle];
	direction[2] = gSin[angle];
	direction[1] = 0.25f;
	VectorNormalize(direction);
	*illum = 1.0f - *illum;
}

void DynRGB_Add(BSPFile *w, const DynLight *light, int index)
{
	ColoredLight *desc = &w->dynrgb[index];
	LightObj *node;
	vec3_t world;

	desc->radius = light->radius * 16.0;
	desc->style = 0;
	VectorCopy(light->position, desc->position);
	desc->red = light->rgb[0];
	desc->green = light->rgb[1];
	desc->blue = light->rgb[2];
	desc->object = NULL;
	Bsp2WorldTrans(w, desc->position, world);
	node = &w->dynrgb_objs[index];
	node->id = 0;
	VectorCopy(world, node->position);
	node->prev = NULL;
	node->next = NULL;
	node->owner = desc;
	node->world = w;
	AddLList(node, node->position);
	desc->object = node;
}

void DynRGB_Remove(BSPFile *w, int index)
{
	ColoredLight *desc = &w->dynrgb[index];
	LightObj *node = &w->dynrgb_objs[index];

	if (desc->object)
		RemLList(node, node->position);
	desc->object = NULL;
}
