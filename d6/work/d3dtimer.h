#ifndef WW_D3DTIMER_H
#define WW_D3DTIMER_H

#include "d6types.h"

extern int g_bTimerFailed;
extern int g_bTimerTryRestart;
extern int g_bTimerCanRestart;

int D3DTimer_Create(void);
int D3DTimer_Destroy(void);

#endif
