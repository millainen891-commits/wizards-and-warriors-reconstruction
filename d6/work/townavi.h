#ifndef WW_TOWNAVI_H
#define WW_TOWNAVI_H

#include "d6types.h"

extern int TownAVI_fieldTyp;
extern int TownAVI_fieldVal;
extern int TownAVI_pointerType;

int TownAVI_Init(const char *main, const char *mask);
int TownAVI_Fini(int slot);
void TownAVI_SetInnCenter(void);
int TownAVI_Update(int slot);

#endif
