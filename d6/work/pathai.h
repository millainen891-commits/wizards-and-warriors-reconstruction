#ifndef WW_PATHAI_H
#define WW_PATHAI_H

#include "d6types.h"
#include "mathlib.h"

void LinkNavPoints(const char *name);
int FindNavOOSight(const vec3_t position, vec3_t out, BSPFile *bsp);
int FindRNDNavDest(const vec3_t position, vec3_t out, BSPFile *bsp, int exclude);
int FindRNDTerrNavDest(const vec3_t position, vec3_t out, int exclude);
int FindClosestTNavPt(const vec3_t position);
int PathAIi2i(GraphObj *object, PathRequest *path, BSPFile *bsp);
int PathAI(GraphObj *actor, PathRequest *path, int exclude);

#endif
