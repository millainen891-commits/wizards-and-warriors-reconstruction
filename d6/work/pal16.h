#ifndef WW_PAL16_H
#define WW_PAL16_H

#include "d6types.h"
#include "palette.h"
#include "rgb.h"

typedef struct {
	u16 shade[NUM_SHADES][NUM_COLORS];
} Pal16;

typedef struct PalRef PalRef;

typedef struct {
	Pal16 pal;
	PalRef *ref;
} RefPal16;

extern Pal16 *gDefaultPal16;
extern int g_GammaVal;

RefPal16 *RefPal16_LoadShared(const char *name);
void RefPal16_ConvertRBGBits(RefPal16 *p, int format);
void RefPal16_CalculateCopy(const RGB *rgb, RefPal16 *p);
RefPal16 *RefPal16_Create(void);
void RefPal16_Free(RefPal16 *p);
Pal16 *Pal16_Load(const char *name);
void Pal16_ConvertRBGBits(Pal16 *p, int format);
Pal16 *Pal16_Calculate(const RGB *rgb);
void Pal16_Free(Pal16 *p);
void Pal16_SetRGBGamma(Pal16 *p, int gamma);

#endif
