#ifndef WW_SMCOLL_H
#define WW_SMCOLL_H

#include "d6types.h"
#include "mathlib.h"

extern int smcoll_bHit;

int SM_TreeWall_Collide(vec3_t position);
int AI_SM_Line_Collide(GraphObj *self, vec3_t base, vec3_t dest);
int SM_Model_Collide(GraphObj *obj, vec3_t base, vec3_t dest, int source, int target, int flags);

#endif
