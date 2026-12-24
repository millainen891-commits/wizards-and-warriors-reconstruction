#ifndef WW_AVI_H
#define WW_AVI_H

#include "d6types.h"

int Avi__Fini(void);
int Avi__FileFini(int file);
int Avi__FrameGet(int file, int stream, int frame);
void *Avi__GetBits(int file, int stream);

#endif
