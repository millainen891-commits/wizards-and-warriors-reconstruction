#ifndef WW_WARP_H
#define WW_WARP_H

#include "d6types.h"

#define WARPTEX_SIZE (128)

extern int g_watercycle;
extern TexWad *g_waterwad;
extern u8 g_watersurf[WARPTEX_SIZE * WARPTEX_SIZE + 1];
extern u8 g_lavasurf[WARPTEX_SIZE * WARPTEX_SIZE + 1];

void Build128WarpTable(void);
void warp_advance(float elapsed);
void warp_start(void);

#endif
