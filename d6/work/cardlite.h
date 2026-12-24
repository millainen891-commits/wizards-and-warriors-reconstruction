#ifndef WW_CARDLITE_H
#define WW_CARDLITE_H

#include "d6types.h"
#include "mathlib.h"

extern int g_numRGBconsidered;
extern int g_OldLightStyle;
extern int gNEWRGBCalculateFlag;

void Load_BSP_ColoredLights(BSPFile *w);
void Free_BSP_ColoredLights(BSPFile *w);
void RGBList_Add(LightObj *object, float distance, float radius);
void RGBList_Clear(void);
void RGBList_Calculate(const vec3_t at, float *red, float *green, float *blue, float *illum, vec3_t
	direction);
void DynRGB_Add(BSPFile *w, const DynLight *light, int index);
void DynRGB_Remove(BSPFile *w, int index);

#endif
