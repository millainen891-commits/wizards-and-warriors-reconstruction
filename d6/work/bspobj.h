#ifndef WW_BSPOBJ_H
#define WW_BSPOBJ_H

#include "d6types.h"
#include "mathlib.h"

void bsp_flush_objects(BSPFile *bsp);
void bsp_remove_object(BSPFile *bsp, GraphObj *object);
void bsp_move_object(BSPFile *bsp, GraphObj *object, i16 area, const vec3_t pos);

#endif
