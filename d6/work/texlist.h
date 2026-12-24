#ifndef WW_TEXLIST_H
#define WW_TEXLIST_H

#include "d6types.h"

void Texlist_Init(void);
void Texlist_Free(void);
int Texlist_LoadBSPWadfile(BSPFile *bsp);
void Texlist_FreeBSPWadfile(BSPFile *bsp);
void Texlist_Purge(void);

#endif
