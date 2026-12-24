#ifndef WW_BINKVID_H
#define WW_BINKVID_H

#include "d6types.h"

void BinkVid_Init(void);
int BinkVid_Play(const char *name, void *pixels, int pitch, int height, int x, int y, int track);

#endif
