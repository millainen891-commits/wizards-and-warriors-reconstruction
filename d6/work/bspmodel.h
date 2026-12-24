#ifndef WW_BSPMODEL_H
#define WW_BSPMODEL_H

#include "d6types.h"

#define MAX_NODEORDER (32768)

extern i16 g_nodeorder[MAX_NODEORDER];

void AddEntities(BSPFile *bsp, Camera *camera);

#endif
