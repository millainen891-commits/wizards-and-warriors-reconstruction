#ifndef WW_JHPMAP_H
#define WW_JHPMAP_H

#include "d6types.h"
#include <stdio.h>
#include "canvas.h"
#include "mathlib.h"
#include "rect.h"

extern JHPMap *g_pJHPMap;
extern u16 s_mapColor_RED;
extern u16 s_mapColor_WHITE;
extern int g_bMapRadar;

void jhpMap_ResetFogMasks(void);
void jhpMap_DeleteMarkerDataFiles(void);
JHPMap *jhpMap_Create(int level, int bsp);
void jhpMap_Destroy(JHPMap *map);
void jhpMap_UpdateMapPos(JHPMap *map, const vec3_t pos);
void jhpMap_InitBlocks(void);
void jhpMap_FreeBlocks(void);
void jhpMap_ShowWizObjects(JHPMap *map, Canvas *canvas, const vec3_t world, Rect view, Size size);
void jhpMap_DrawWizardEye(JHPMap *map, Canvas *canvas, Rect view, Size size);
void jhpMap_SetViewerOrientation(JHPMap *map, int heading);
void jhpMap_WriteAllFogMasks(FILE *archive);
void jhpMap_ReadAllFogMasks(FILE *archive);
void jhpMap_WriteAllMarkers(FILE *archive);
void jhpMap_ReadAllMarkers(FILE *archive);
Levelmap *jhpMap_InitDedrickSupport(JHPMap *map);
void jhpMap_FreeDedrickSupport(JHPMap *map, Levelmap *legacy);
void jhpMap_Draw_Bitmap(Automap *view, Rect dest, Rect src, Canvas *canvas);

#endif
