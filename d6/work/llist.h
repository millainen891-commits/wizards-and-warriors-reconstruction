#ifndef WW_LLIST_H
#define WW_LLIST_H

#include "d6types.h"
#include "mathlib.h"

void InitLList(void);
void AddLList(LightObj *light, const vec3_t position);
void RemLList(LightObj *light, const vec3_t position);
LightObj *LightObj_Create(int id, const vec3_t position, ColoredLight *owner, BSPFile *world);
void LightObj_Free(LightObj *light);
void LightsInRadius(const vec3_t position, float unused);
void LListFreeAll(void);

#endif
