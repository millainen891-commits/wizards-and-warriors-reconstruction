#ifndef WW_NEWCAM_H
#define WW_NEWCAM_H

#include "d6types.h"
#include "mathlib.h"

extern int g_NewCameraFlag;
extern float g_FrustChangeVal;
extern int g_FrustChange;
extern int g_ncMouseFlag;
extern float g_ncMouseRot;
extern int g_ncMouseZoomIn_Flag;
extern int g_ncMouseZoomOut_Flag;
extern float g_ncCamDist;

int nc_CameraHit(Terrain *terrain, vec3_t start, vec3_t end, int hull, int type);

#endif
