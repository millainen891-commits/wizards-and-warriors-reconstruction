#ifndef WW_TFAST_H
#define WW_TFAST_H

#include "d6types.h"
#include "mathlib.h"
#include "rect.h"
#include "terrain.h"

extern TPoint g_tpoints[TPOINT_SPAN*TPOINT_SPAN];
extern Point g_plist_base;

void tfast_resetpoints(void);
void tfast_use_point(Camera *camera, const vec3_t p, TPoint *dest);

#endif
