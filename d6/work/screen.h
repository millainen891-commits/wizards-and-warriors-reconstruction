#ifndef WW_SCREEN_H
#define WW_SCREEN_H

#include "bmi.h"
#include "canvas.h"
#include "d6types.h"
#include "palette.h"
#include "rect.h"

#define SCREEN_WIDTH (640)
#define SCREEN_HEIGHT (480)
#define SCREEN_BPP (16)
#define SCREEN_PITCH (SCREEN_WIDTH * 2)

#define MOVIE_WIDTH (320)
#define MOVIE_HEIGHT (240)

#define SCREENTYPE_GDI (0)
#define SCREENTYPE_DDRAW (1)

#define WORLDVIEW_X (100)
#define WORLDVIEW_Y (0)
#define WORLDVIEW_WIDTH (440)
#define WORLDVIEW_HEIGHT (374)
#define WORLDVIEW_RIGHT (WORLDVIEW_X + WORLDVIEW_WIDTH)
#define WORLDVIEW_BOTTOM (WORLDVIEW_Y + WORLDVIEW_HEIGHT)

#define SMALLVIEW_X (392)
#define SMALLVIEW_Y (8)
#define SMALLVIEW_WIDTH (136)
#define SMALLVIEW_HEIGHT (111)
#define SMALLVIEW_RIGHT (SMALLVIEW_X + SMALLVIEW_WIDTH)
#define SMALLVIEW_BOTTOM (SMALLVIEW_Y + SMALLVIEW_HEIGHT)

#define WORLDWIN_NORMAL (0)
#define WORLDWIN_SMALL (1)
#define NUM_WORLDWINS (2)

#define PANELS_SCREEN (0)
#define PANELS_SMALLVIEW (1)
#define PANELS_WORLDVIEW (2)

extern u8 gScreenType;
extern Size gScreenSize;
extern Palette *gPalette;
extern u8 gScreenInUse;
extern Canvas *gCanvas;
extern Canvas *gCanvasPri;
extern int scr_ForceClip;
extern int scr_NoClip;
extern int scr_bWorldOverlay;

void ScreenMakeBMI(ScreenBMI *info);
u8 Screen_Open(Size size, u8 type);
void Screen_Update(void);
void Screen_UpdateArea(Point origin, Size size);
void Screen_Close(void);
void Screen_SetForMovie(void);
void Screen_SetForGame(void);

#endif
