#ifndef WW_LEVELMAP_H
#define WW_LEVELMAP_H

#include "d6types.h"

extern Levelmap *g_pLevelmap;

Levelmap *Levelmap_Create(int level, int bsp);
void Levelmap_Free(Levelmap *level);
void Levelmap_Draw_DirArrow(float heading, int x, int y);
int Levelmap_DoMapView(void *player, int index, int camera);

#endif
