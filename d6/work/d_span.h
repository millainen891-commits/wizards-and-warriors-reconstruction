#ifndef WW_D_SPAN_H
#define WW_D_SPAN_H

#include "d6types.h"

extern int g_fill_sentinel;
extern int g_BSPMouseClear;

void r_BlitSpans(BSPFile *bsp, Camera *camera, u8 reset);
void r_scBlitSpans(BSPFile *bsp, Camera *camera, u8 reset);

#endif
