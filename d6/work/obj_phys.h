#ifndef WW_OBJ_PHYS_H
#define WW_OBJ_PHYS_H

#include "d6types.h"

extern int g_collNumSkipObj;
extern int g_oskip;
extern GraphObj *g_SkipObj;
extern int g_ohit_top;
extern int g_ohit_bottom;
extern GraphObj *g_collSkipObj[32];

int ObjectCollision_nof(GraphObj *self, vec3_t start, int outside);
int SM_ObjectCollision_nof(GraphObj *self, vec3_t origin, vec3_t end, float radius, float height,
	int outside, int source, int target, int filters);
int ObjectCollision_f(GraphObj *self, vec3_t start, int outside);
int Point2StaticObj(GraphObj *self, vec3_t start, vec3_t end, int outside);
int Point2TreeWall(GraphObj *self, vec3_t start, vec3_t end, int outside);
int AvoidMonsters(GraphObj *self, vec3_t point);

#endif
