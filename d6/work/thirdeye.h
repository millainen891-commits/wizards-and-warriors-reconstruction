#ifndef WW_THIRDEYE_H
#define WW_THIRDEYE_H

#include "d6types.h"
#include "mathlib.h"

extern int g_third_lock;
extern int third_I_left;
extern int third_I_right;

void ResetRemoteCamera(Camera *camera);
int Get_Y_Angle(const vec3_t direction);
void SetCombatCamera(int index, int target, int status);
void CC_Copy(int src, int dest);
void SetRemoteCamera(Camera *camera, Monster *actor);

#endif
