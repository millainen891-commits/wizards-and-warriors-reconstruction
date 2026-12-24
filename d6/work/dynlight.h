#ifndef WW_DYNLIGHT_H
#define WW_DYNLIGHT_H

#include "d6types.h"
#include "mathlib.h"

void MarkDynLights(BSPFile *bsp);
void Add_DynamicLight(BSPFile *bsp, vec3_t pos, float radius, float intensity, vec3_t rgb);
void Reset_DynamicLights(BSPFile *bsp);
void Card_Reset_DynamicLights(BSPFile *bsp);
void AddDynamicLightsToSurf(BSPFile *bsp, int facenum);
void Card_AddDynamicLightsToSurf(BSPFile *bsp, int facenum, const vec3_t vecs[2]);

#endif
