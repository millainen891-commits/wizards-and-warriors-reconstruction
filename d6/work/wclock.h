#ifndef WW_WCLOCK_H
#define WW_WCLOCK_H

#include "d6types.h"

extern u32 gWorldClock;
extern u32 gWorldClockTime;
extern u32 gWorldClockSecondsElapsed;
extern int gWorldClockSpeed;
extern u16 gNewHour;

void SetWorldClockSpeed(int speed);
u32 UpdateWorldClock(u32 ms);
u32 SetWorldClock(u32 time);
u32 SetWorldTime(u32 packed);

#endif
