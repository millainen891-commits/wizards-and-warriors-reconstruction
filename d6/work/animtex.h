#ifndef WW_ANIMTEX_H
#define WW_ANIMTEX_H

#include "d6types.h"

Anim *Anim_Load(const char *filename, u8 loadPalette, float scale);
Anim *Anim_CA_Load(const char *filename, u8 loadPalette, float scale);
void Anim_Free(Anim *anim);

#endif
