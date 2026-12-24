#ifndef WW_ENTITY_H
#define WW_ENTITY_H

#include "d6types.h"
#include "mathlib.h"

extern vec3_t g_entCenter;
extern int g_EntityStopFlag;

void GetEntityWorldPos(BSPFile *bsp, int entnum, vec3_t pos);
int MoveEntity(BSPFile *bsp, int entnum, float step, int hull, u8 mode, float *position);

#endif
