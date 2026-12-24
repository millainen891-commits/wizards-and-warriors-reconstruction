#ifndef WW_LMOUSE_H
#define WW_LMOUSE_H

#include "d6types.h"
#include "mouse.h"

extern MousePointer *mousePtr[NUM_MOUSEPTRS];

void LoadPointers(void);
void FreePointers(void);

#endif
