#ifndef WW_FRUSTUM_H
#define WW_FRUSTUM_H

#include "d6types.h"

extern float gYonDist;

void InitFrustum(Camera *camera, float fov);
void SetUpFrustum(Camera *camera);
void CreateWorldFrustum(const BSPFile *bsp, Camera *camera);
void CreateWorldFrustum_terrain(Camera *camera);

#endif
