#ifndef WW_POINTLGT_H
#define WW_POINTLGT_H

#include "d6types.h"
#include "mathlib.h"

void ptl_reset(BSPFile *model);
u8 ptl_add(BSPFile *model, const vec3_t pos, float radius, float strength);
void ptl_modify_lighttable(BSPFile *model);
void ptl_cleanup_lighttable(BSPFile *model);
void ptl_add_objlight(GraphObj *source, const vec3_t pos, float radius, float strength);
void ptl_clearobjlights(void);
void terlight_reset(void);
void terlight_cleanup(void);
void terlight_add(Terrain *terrain, float *pos, float radius, float strength);

#endif
