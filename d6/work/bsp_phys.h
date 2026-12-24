#ifndef WW_BSP_PHYS_H
#define WW_BSP_PHYS_H

#include "d6types.h"
#include "mathlib.h"

#define ENTHIT_SOLID (-1)
#define ENTHIT_NONE (0)
#define ENTHIT_BOTTOM (1)
#define ENTHIT_TOP (2)
#define ENTHIT_MIDDLE (3)

extern vec3_t g_floorVec;
extern int gbsp_HitType;
extern vec3_t g_collNorm;
extern int g_collRecord;
extern int g_collSkipModel;
extern int g_floorType;
extern int g_floorBSP;
extern float g_floorDist;
extern int g_SlopeCorrect;
extern int g_fakeplane;

int ep_SplitSegment(dplane_t *plane, vec3_t start, vec3_t end, vec3_t split);
int ep_Move_f(BSPFile *bsp, vec3_t start, vec3_t end, int hull);
int ep_Move_Special(BSPFile *bsp, vec3_t start, vec3_t end, int hull);
int ep_Move(BSPFile *bsp, vec3_t start, vec3_t end, int hull);
int entobj_hitmodel(BSPFile *bsp, dmodel_t *model, vec3_t pos, vec3_t delta, float height, int hull, int
	mode);
int rotobj_hitmodel(BSPFile *bsp, dmodel_t *model, vec3_t pos, vec3_t delta, float height, int hull);

#endif
