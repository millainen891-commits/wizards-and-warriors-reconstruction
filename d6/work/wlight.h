#ifndef WW_WLIGHT_H
#define WW_WLIGHT_H

#include "d6types.h"

float terrain_lightfade(float light, float dist);
void bsp_lightfade(float *light, float zi);
float GetFogPercent(float zi);
float jhp_bsp_lightfade(float light, float dist);
void SetWorldFadeOff(float fardist, float neardist);

#endif
