#ifndef WW_RPAL_H
#define WW_RPAL_H

#include "d6types.h"
#include "pal16.h"

extern int menubar_remap;

void RPal__Init(void);
void RPal__Fini(void);
void RPal__Add(Pal16 *palette);
void RPal__Del(Pal16 *palette);
void RPal__SetColor(u32 color, int amount);
void RPal__RemapTo(Pal16 *palette, u32 color, int percent);
void RPal__Update(unsigned int budget);

#endif
