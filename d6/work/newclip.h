#ifndef WW_NEWCLIP_H
#define WW_NEWCLIP_H

#include "d6types.h"
#include "bspdraw.h"

extern CardWaterPoly s_bspwpolys[512];
extern WaterPoly s_waterpolys[128];
extern int s_numwpolys;
extern int g_skipfar;

u8 ClipBSPPolyToFrustum(const FrustumPlane *planes, const BSPPoly *in, BSPPoly *out);

#endif
