#ifndef WW_BSP_H
#define WW_BSP_H

#include "d6types.h"
#include "mathlib.h"

extern BSPFile *BSPWorld;
extern vec3_t bsp_cambase;
extern u16 *oldfpucw;
extern u16 s_oldfpucw;
extern u8 s_quitrecursion;
extern int g_numwaterpolys;
extern int g_nosideh2o;

void MakeLightVecs(vec3_t vecs[2], const dplane_t *p);
void bsp_find_current_leaf(BSPFile *bsp, Camera *camera, i16 nodenum);
u8 bsp_sort(BSPFile *bsp, Camera *camera);
void bsp_DrawWater(BSPFile *bsp, Camera *camera);
int bsp_getleafcontents(const BSPFile *bsp, const vec3_t point);
int bsp_floatlava(const BSPFile *bsp, vec3_t point);
u8 bsp_3DCard_Draw(BSPFile *bsp, Camera *camera, int terrain);
void BSP_D3DWaterDraw(void);
void BSP_D3DTerPolyDraw(BSPFile *bsp, Camera *camera);

extern float *g_cambase;
extern float g_jhpxcenter;
extern float g_jhpycenter;
extern float g_maxscreenscaleinv;
extern float g_invz;
extern float (*g_viewmat)[3];

#endif
