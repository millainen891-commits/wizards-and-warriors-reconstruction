#ifndef WW_TERBSP_H
#define WW_TERBSP_H

#include "d6types.h"
#include "bspdraw.h"
#include "canvas.h"

extern TerLeaf g_terleafs[256];
extern int g_tersortleafs[256];
extern int g_numtersortleafs;

void TerBSP_Calculate(Terrain *terrain);
void TerBSP_Sort(int num, int x, int z);
int TerBSP_CurLeaf(int num, int x, int z);
void TerBSP_DrawBSPPolyAsTerrain(BSPFile *bsp, BSPPoly *src, Camera *camera, Canvas *canvas, Canvas *zcanvas,
	int reverse);

#endif
