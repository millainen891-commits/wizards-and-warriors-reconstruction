#ifndef WW_PUSHY_H
#define WW_PUSHY_H

#include "d6types.h"
#include "mathlib.h"

#define MAX_STACKLIST (64)
#define STACK_MARGIN (2.0)

extern GraphObj *g_pushlist;

int liftpush_r(GraphObj *object, int axis, float distance);
int rotpush_r(GraphObj *object, const vec3_t delta);
void push_addpushlist(GraphObj *obj);
float object_weight(GraphObj *object);
void PushObjects(GraphObj *obj, vec3_t delta);

#endif
