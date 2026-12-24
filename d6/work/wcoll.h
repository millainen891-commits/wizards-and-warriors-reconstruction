#ifndef WW_WCOLL_H
#define WW_WCOLL_H

#include "d6types.h"
#include "mathlib.h"

extern GraphObj *g_latchptr;
extern float pl_gravity;
extern int g_bSpecialHit;

void DragMBody(GraphObj *object, vec3_t position);
void DragProp(GraphObj *object, vec3_t target, int lift);
void HandlePropPhysics(void);
void HandleItemPhysics(void);
void world_move(MoveRequest *request);
void BlastMonster(int index, vec3_t dir, float power);

#endif
