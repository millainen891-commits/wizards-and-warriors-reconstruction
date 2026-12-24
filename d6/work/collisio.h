#ifndef WW_COLLISIO_H
#define WW_COLLISIO_H

#include "d6types.h"
#include "mathlib.h"

u8 ValidBSPPoint(const BSPFile *bsp, const vec3_t p, int model, u8 collide);
int InBSPOnly(const vec3_t pos);
int InBSPBounds(const Terrain *terrain, const vec3_t pos);

#endif
