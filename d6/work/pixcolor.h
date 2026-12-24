#ifndef WW_PIXCOLOR_H
#define WW_PIXCOLOR_H

#include "d6types.h"

extern int g_PixColor_ACTIVE;
extern u8 g_Underwater_LAST;
extern int s_pixCalc_ACTIVE;

void Pix_ChangePixTables(int color, int percent, float fadeOff, float offset, int force);
void Pix_HandlePixChanges(void);

#endif
