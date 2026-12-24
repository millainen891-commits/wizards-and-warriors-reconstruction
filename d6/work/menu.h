#ifndef WW_MENU_H
#define WW_MENU_H

#include "d6types.h"
#include "bitmap.h"
#include "canvas.h"
#include "rect.h"
#include "keybind.h"

extern char TranslateKey[NUM_KEYS][2];

unsigned long MMClockTicks(void);
void ClearKeyStates(void);
void ProcessKeyStroke(int key);
int MyKBHit(void);
u8 MyKBGet(void);
void MyKBClear(int mode);
void D6_Canvas_Line(Canvas *canvas, Point start, Point end, u8 color);
void D6_Canvas_OutLArea(Canvas *canvas, int x, int y, int width, int height, u8 color);
void D6_Canvas_ClearZBuffer(Canvas *c, int x, int y, int width, int height);
void D6_Canvas_FillArea(Canvas *c, int x, int y, int width, int height, u8 color);
void D6_Canvas_FillArea16(Canvas *c, int x, int y, int width, int height, int color);
void D6_Canvas_FillPattern16(Canvas *c, int x, int y, int width, int height, int period, const u32 *patterns);
void D6_Canvas_ShadeArea16(Canvas *c, int x, int y, int width, int height);
void D6_Canvas_WhiteArea16(Canvas *c, int x, int y, int width, int height);
void D6_Canvas_ColorArea16(Canvas *canvas, int x, int y, int width, int height, int rgb);
void D6_Canvas_SaveArea(Canvas *canvas, int x, int y, int width, int height, u8 *dest);
void D6_Bitmap_StencilSunMoon555(Bmp16 *image, int x, int y, int width, int height, Canvas *canvas, int
	dest_x, int dest_y);
void D6_Bitmap_StencilSunMoon565(Bmp16 *image, int x, int y, int width, int height, Canvas *canvas, int
	dest_x, int dest_y);
void D6_Bitmap_MultiMaskDraw16(Bmp16 *bitmap, Bitmap *mask, Canvas *canvas, int x, int y, const int *enabled);
void D6_Bitmap_DrawArea16(Bmp16 *bitmap, int x, int y, int width, int height, Canvas *canvas, int dest_x, int
	dest_y);
void D6_Bitmap_ScaleDrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height, Canvas *canvas, int
	dest_x, int dest_y, int light);
void D6_Bitmap_DrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height, Canvas *canvas, int
	dest_x, int dest_y, int light);
void D6_Bitmap_ScaleXDrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height, Canvas *canvas,
	int dest_x, int dest_y, int light);
void D6_Bitmap_XDrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height, Canvas *canvas, int
	dest_x, int dest_y, int light);
void D6_Bitmap_ScaleDrawAreaM2K(Bmp2K *bitmap, int x, int y, int width, int height, Canvas *canvas, int
	dest_x, int dest_y);
void D6_Bitmap_DrawAreaM2K(Bmp2K *bitmap, int x, int y, int width, int height, Canvas *canvas, int dest_x, int
	dest_y);
void D6_GhostDraw(Bmp16 *image, Canvas *canvas, Point at);
void D6_GhostArea(Canvas *c, int x, int y, int width, int height);
Bitmap *CreateShadeIcon16(Bmp16 *image, Bitmap *mask);
void Draw_ShadeIcon16(Bitmap *mask, Canvas *canvas, Point at);
void D6_Bitmap_ScaleAlphaXDraw555(Bmp16 *image, Bitmap *mask, Canvas *canvas, int x, int y, int width, int
	height);
void D6_Bitmap_ScaleAlphaXDraw565(Bmp16 *image, Bitmap *mask, Canvas *canvas, int x, int y, int width, int
	height);
void D6_Bitmap_AlphaXDraw555(Bmp16 *image, Bitmap *mask, Canvas *canvas, Point at);
void D6_Bitmap_AlphaXDraw565(Bmp16 *image, Bitmap *mask, Canvas *canvas, Point at);
void D6_Bitmap_Draw16(Bmp16 *bitmap, Canvas *canvas, Point at);
void D6_Bitmap_XDraw16(Bmp16 *bitmap, Canvas *canvas, Point at);
void D6_Bitmap_ScaleXDraw16(Bmp16 *bitmap, Canvas *canvas, int x, int y, int width, int height);
void D6_Bitmap_Draw(Bitmap *bitmap, Canvas *canvas, Point at);
void DrawBmp16(Bmp16 *bitmap, int x, int y);
void WipeUp(int x0, int y0, int w0, int h0);
void FadeOut(Canvas *canvas);
void FadeIn(Canvas *canvas);
void MakeOPButt(int slot, char *text, int x, int y);
void BlinkOPButt(int slot);
void MakeLOButt(int slot, char *text, int x, int y);
void BlinkLOButt(int slot);

#endif
