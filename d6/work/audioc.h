#ifndef WW_AUDIOC_H
#define WW_AUDIOC_H

#include "d6types.h"
#include <dsound.h>
#include "mathlib.h"

extern LPDIRECTSOUND Audio__DS;

int Audio__Fini(void);
int Audio__WaveFini(int handle);
int Audio__WaveFileClose(int handle);
int Audio__WaveInit(const char *name);
int Audio__WaveBufferStatus(LPDIRECTSOUNDBUFFER b, u32 *result);
int Audio__WaveStatus(int h, int d, u32 *status);
int Audio__WavePlay(int h, int play);
int Audio__WavePlay_Ex(int h, int play, int kind, int index, vec3_t offset);
int Audio__Update(const vec3_t pos, mat3_t orientation);
int Audio__WaveStopDup(int h, int d);

#endif
