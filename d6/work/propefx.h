#ifndef WW_PROPEFX_H
#define WW_PROPEFX_H

#include "d6types.h"

void PropEFX_Init(void);
void PropEFX_Destroy(void);
void PropEFX_DrawEmitter(short i, Camera *ctx);
void PropEFX_DestroyEmitter(short *slot);
void PropEFX_ModelDrawON(short i, int enabled);
int PropEFX_ModelDrawSTATUS(short i);
void PropEFX_AnimateEmitters(void);

#endif
