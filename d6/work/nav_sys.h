#ifndef WW_NAV_SYS_H
#define WW_NAV_SYS_H

#include "d6types.h"
#include "mathlib.h"

int GetNavPntIdx(BSPFile *bsp, int id);
void LoadNavSystem(BSPFile *bsp, const char *name);
NavPoint *FindCurrentNavPt(BSPFile *bsp, const vec3_t position);
u8 bsp_cansee(BSPFile *bsp, const vec3_t from, const vec3_t to);

#endif
