#ifndef WW_FRATE_H
#define WW_FRATE_H

#define MINUTE (60000)

#include "d6types.h"

extern int framerate;
extern int g_frameMS;
extern float g_sysframetime;
extern float time_throttle;

u32 InitTimeThrottleClock(u32 offset);
int GetFrameRate_ms(void);
void IgnoreTime(void);

#endif
