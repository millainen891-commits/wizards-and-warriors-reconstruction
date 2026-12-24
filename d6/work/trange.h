#ifndef WW_TRANGE_H
#define WW_TRANGE_H

#include "d6types.h"

#define TOUCH_OBJECT (0)
#define TOUCH_MONSTER (1)
#define TOUCH_HEIGHT (512.0)

int InTouchRange(int owner, int tag, int range, int type);
int InWeaponRange(int owner, int target);
int CombatWeaponRange(int owner, int target, int item);
int InOptionRange(int owner, int target, float range);

#endif
