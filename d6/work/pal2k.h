#ifndef WW_PAL2K_H
#define WW_PAL2K_H

#include "d6types.h"
#include "bitmap.h"

Bmp2K *Bmp2K_LoadFromM2K(char *name);
void Bmp2K_Free(Bmp2K *bmp);

#endif
