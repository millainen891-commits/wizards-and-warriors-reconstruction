#ifndef WW_SFXCACHE_H
#define WW_SFXCACHE_H

#include "d6types.h"

int SFXCache_CreateInstance(const char *filename);
int SFXCache_FetchReference(int handle);
void SFXCache_Create(void);
void SFXCache_Free(void);
void SFXCache_DeleteInstance(int handle);
int SFXCache_GetStatus(int handle, int d, u32 *status);
int SFXCache_Play(int handle, int d, int loop);
int SFXCache_WaveStop(int handle, int d);
int SFXCache_WaveStopRewind(int handle, int d);
int SFXCache_WaveRewind(int handle, int d);
int SFXCache_WaveSetVol(int handle, int d, int volume);
int SFXCache_WaveSetPan(int handle, int d, int pan);
void SFXCache_PurgeAll(void);
void SFXCache_PurgeToSize(u32 limit);

#endif
