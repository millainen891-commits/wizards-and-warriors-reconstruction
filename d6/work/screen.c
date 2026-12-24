#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "rgb16.h"
#include <assert.h>
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "deep6.h"
#include "globals.h"
#include "lmouse.h"
#include "logfile.h"
#include "mousetim.h"
#include "msgreq.h"
#include "screen.h"




extern HWND gHWnd;




u8 gScreenType;
Size gScreenSize;
LPDIRECTDRAWSURFACE lpDDSPrimary;
int g_vidpitch;



LPDIRECTDRAWSURFACE lpDDSBack;
LPDIRECTDRAWPALETTE lpDDPal;
DDSURFACEDESC ddsdPri;



typedef struct {
	int left;
	int right;
	int top;
	int bottom;
} WorldArea;



Palette *gPalette = NULL;
u8 gScreenInUse = FALSE;
Canvas *gCanvas = NULL, *gCanvasPri = NULL;
LPDIRECTDRAW lpDD = NULL;
int scr_ForceClip = 0, scr_NoClip = 0;
static WorldArea scr_PartArea[NUM_WORLDWINS] = {
	{ WORLDVIEW_X, WORLDVIEW_X + WORLDVIEW_WIDTH, WORLDVIEW_Y, WORLDVIEW_Y + WORLDVIEW_HEIGHT },
	{ SMALLVIEW_X, SMALLVIEW_X + SMALLVIEW_WIDTH, SMALLVIEW_Y, SMALLVIEW_Y + SMALLVIEW_HEIGHT }
};



int scr_bWorldOverlay = 0;
struct CardRect;
struct CardRect *Card_MakeCardRects(Point, Size, int);
struct CardRect *Card_OverlayArea(Point, Size);










DDCOLORKEY ddsdColorKey;










int Screen_GetPixelDepth(void)
{
	DDPIXELFORMAT ddpf;
	long r, g, b;
	int i, red = 0, green = 0, blue = 0;




	if (!gScreenType)
		return gRGBGDI;
	if (!lpDDSPrimary)
		return 0;
	ddpf.dwSize = sizeof(ddpf);
	if (lpDDSPrimary->lpVtbl->GetPixelFormat(lpDDSPrimary, &ddpf))
		return gRGBGDI;
	for (r = ddpf.dwRBitMask, i = 0; i < 32; i++, r >>= 1)
		if (r & 1)
			red++;
	for (g = ddpf.dwGBitMask, i = 0; i < 32; i++, g >>= 1)
		if (g & 1)
			green++;
	for (b = ddpf.dwBBitMask, i = 0; i < 32; i++, b >>= 1)
		if (b & 1)
			blue++;
	return red * 100 + green * 10 + blue;
}

#define INIT_PRIMARY_DESC(ddsd) do { \
	memset(&(ddsd), 0, sizeof(ddsd)); \
	(ddsd).dwSize = sizeof(ddsd); \
	(ddsd).dwFlags = DDSD_CAPS; \
	(ddsd).ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE; \
} while (0)

#define LOCK_PRIMARY(ddsd) do { \
	(ddsd).dwSize = sizeof(ddsd); \
	while (lpDDSPrimary->lpVtbl->Lock(lpDDSPrimary, NULL, &(ddsd), 0, NULL) == DDERR_WASSTILLDRAWING) {} \
} while (0)

#define INIT_SCREEN_PALETTE() do { \
	gRGBBitsType = Screen_GetPixelDepth(); \
	gTLSwitch = gRGBBitsType != RGB_565; \
	if (!gPalette) gPalette = Palette_Load("deep6.pal"); \
	gDefaultPal16 = Pal16_Calculate(gPalette->colors); \
} while (0)

#define INIT_SCREEN_CANVAS(canvas) do { \
	(canvas)->size.width = gScreenSize.width <= SCREEN_WIDTH ? gScreenSize.width : SCREEN_WIDTH; \
	(canvas)->size.height = gScreenSize.height <= SCREEN_HEIGHT ? gScreenSize.height : SCREEN_HEIGHT; \
	(canvas)->floatWidth = (canvas)->size.width; \
	(canvas)->floatHeight = (canvas)->size.height; \
	(canvas)->halfWidth = (canvas)->size.width >> 1; \
	(canvas)->halfHeight = (canvas)->size.height >> 1; \
	(canvas)->pitch = SCREEN_PITCH; \
	(canvas)->clip.top = (canvas)->clip.left = 0; \
	(canvas)->clip.right = (canvas)->size.width; \
	(canvas)->clip.bottom = (canvas)->size.height; \
} while (0)










static u8 InitDDraw(void)
{
	DDSURFACEDESC ddsd;




	if (DirectDrawCreate(NULL, &lpDD, NULL))
		return FALSE;
	if (lpDD->lpVtbl->SetCooperativeLevel(lpDD, gHWnd, DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN)) {
		lpDD->lpVtbl->Release(lpDD);
		return FALSE;
	}

	if (lpDD->lpVtbl->SetDisplayMode(lpDD, SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_BPP)) {
		lpDD->lpVtbl->Release(lpDD);
		return FALSE;
	}

	INIT_PRIMARY_DESC(ddsd);
	if (lpDD->lpVtbl->CreateSurface(lpDD, &ddsd, &lpDDSPrimary, NULL)) {
		lpDD->lpVtbl->Release(lpDD);
		return FALSE;
	}

	LOCK_PRIMARY(ddsdPri);
	g_vidpitch = ddsdPri.lPitch;
	INIT_SCREEN_CANVAS(gCanvas);
	gCanvas->surface = D6malloc(SCREEN_HEIGHT * SCREEN_PITCH);
	memset(gCanvas->surface, 0, SCREEN_HEIGHT * SCREEN_PITCH);
	INIT_SCREEN_CANVAS(gCanvasPri);
	gCanvasPri->surface = ddsdPri.lpSurface;
	lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
	INIT_SCREEN_PALETTE();
	return TRUE;
}










ScreenBMI gBMI;
HBITMAP gHBitmap;










void ScreenMakeBMI(ScreenBMI *info)
{
	info->header.biSize = sizeof(info->header);
	info->header.biWidth = gScreenSize.width;
	info->header.biHeight = -gScreenSize.height;
	info->header.biPlanes = 1;
	info->header.biBitCount = SCREEN_BPP;
	info->header.biCompression = BI_BITFIELDS;
	info->header.biSizeImage = 0;
	info->header.biXPelsPerMeter = 0;
	info->header.biYPelsPerMeter = 0;
	info->header.biClrUsed = 0;
	info->header.biClrImportant = 0;
	if (gRGBBitsType == RGB_555) {
		info->masks[0] = RED555_MASK;
		info->masks[1] = GREEN555_MASK;
	} else {
		info->masks[0] = RED565_MASK;
		info->masks[1] = GREEN565_MASK;
	}

	info->masks[2] = BLUE565_MASK;
}










static u8 InitGDI(void)
{
	ScreenMakeBMI(&gBMI);
	gCanvas->size.width = gScreenSize.width;
	gCanvas->size.height = gScreenSize.height;
	gCanvas->pitch = gScreenSize.width * 2;
	gCanvas->clip.bottom = gScreenSize.height;
	gCanvas->clip.right = gScreenSize.width;
	gCanvas->clip.top = 0;
	gCanvas->clip.left = 0;
	gHBitmap = CreateDIBSection(GetDC(gHWnd), (BITMAPINFO *)&gBMI, DIB_RGB_COLORS, (void **)&gCanvas->surface, NULL, 0);
	gMouseDrawing = 0;
	gMouseNoDraw = 1;
	ShowCursor(1);
	INIT_SCREEN_PALETTE();
	return TRUE;
}

#define SCREEN_OPEN_FAILED() do { \
	free(gCanvas); \
	free(gCanvasPri); \
	gScreenInUse = FALSE; \
	return FALSE; \
} while (0)










u8 Screen_Open(Size size, u8 type)
{
	LogFile("Screen_Open(): Begin");
	DispType = type;
	gCanvasPri = D6calloc(1, sizeof(*gCanvasPri));
	assert(gCanvasPri != NULL);
	gCanvas = D6calloc(1, sizeof(*gCanvas));

	assert(gCanvas != NULL);
	gCanvas->surface = NULL;
	gScreenType = type;
	gScreenInUse = TRUE;
	gScreenSize = size;





	switch (type) {
	case SCREENTYPE_GDI:
		if (!g_CardFlag) {
			if (!InitGDI())
				SCREEN_OPEN_FAILED();
		} else {
			if (!InitGDI())
				SCREEN_OPEN_FAILED();





			if (!Card_Init_DD_D3D() && !InitGDI())
				SCREEN_OPEN_FAILED();
		}











		break;
	case SCREENTYPE_DDRAW:
		if (!g_CardFlag) {
			if (!InitDDraw())
				SCREEN_OPEN_FAILED();
		} else {
			if (!Card_Init_DD_D3D()) {
				LogFile("Card_Init_DD_D3D(): ***FAIL***");





				if (!InitDDraw())
					SCREEN_OPEN_FAILED();
			}











			LogFile("Card_Init_DD_D3D(): Done");
		}











		ShowCursor(0);
		break;
	default:
		SCREEN_OPEN_FAILED();
	}











	return TRUE;
}

#define UPDATE_SIDE_PANELS(point, extent) do { \
	(point).x = 0; \
	(point).y = 0; \
	(extent).width = WORLDVIEW_X; \
	(extent).height = SCREEN_HEIGHT; \
	if (!Card_MakeCardRects(point, extent, PANELS_WORLDVIEW)) \
		return; \
	(point).x = WORLDVIEW_X; \
	(point).y = WORLDVIEW_HEIGHT; \
	(extent).width = WORLDVIEW_WIDTH; \
	(extent).height = SCREEN_HEIGHT - WORLDVIEW_HEIGHT; \
	if (!Card_MakeCardRects(point, extent, PANELS_WORLDVIEW)) \
		return; \
	(point).x = WORLDVIEW_X + WORLDVIEW_WIDTH; \
	(point).y = 0; \
	(extent).width = SCREEN_WIDTH - WORLDVIEW_X - WORLDVIEW_WIDTH; \
	(extent).height = SCREEN_HEIGHT; \
	Card_MakeCardRects(point, extent, PANELS_WORLDVIEW); \
} while (0)

































































void Screen_Update(void)
{
	DDSURFACEDESC ddsd;
	u8 *src, *dst;
	int y;
	Point origin;
	Size size;























	if (g_CardFlag) {
		if ((!gPCStatusFlag && !scr_ForceClip) || scr_NoClip) {
			origin.x = origin.y = 0;
			size.width = SCREEN_WIDTH;
			size.height = SCREEN_HEIGHT;
			Card_MakeCardRects(origin, size, PANELS_SCREEN);
		} else if (scr_ForceClip) {
			UPDATE_SIDE_PANELS(origin, size);
		} else if (g_WorldWinSize == WORLDWIN_NORMAL) {
			UPDATE_SIDE_PANELS(origin, size);
		} else if (g_WorldWinSize == WORLDWIN_SMALL) {
			origin.x = 0;
			origin.y = 0;
			size.width = SCREEN_WIDTH;
			size.height = SMALLVIEW_Y;





			if (!Card_MakeCardRects(origin, size, PANELS_SMALLVIEW))
				return;
			origin.x = 0;
			origin.y = SMALLVIEW_Y;
			size.width = SMALLVIEW_X;
			size.height = SMALLVIEW_HEIGHT;





			if (!Card_MakeCardRects(origin, size, PANELS_SMALLVIEW))
				return;
			origin.x = SMALLVIEW_X + SMALLVIEW_WIDTH;
			origin.y = SMALLVIEW_Y;
			size.width = SCREEN_WIDTH - SMALLVIEW_X - SMALLVIEW_WIDTH;
			size.height = SMALLVIEW_HEIGHT;





			if (!Card_MakeCardRects(origin, size, PANELS_SMALLVIEW))
				return;
			origin.x = 0;
			origin.y = SMALLVIEW_Y + SMALLVIEW_HEIGHT;
			size.width = SCREEN_WIDTH;
			size.height = SCREEN_HEIGHT - SMALLVIEW_Y - SMALLVIEW_HEIGHT;
			Card_MakeCardRects(origin, size, PANELS_SMALLVIEW);
		}











		return;
	}










	if (gFadeInFlag)
		return;
	assert(gScreenInUse == TRUE);


	switch (gScreenType) {
	case SCREENTYPE_DDRAW:
		if (!gMouseNoDraw) {
			gOkToDraw = 0;


			while (gMouseDrawing) {}
			MouseDrawToScreen(1);
		}




		LOCK_PRIMARY(ddsd);
		src = gCanvas->surface;
		dst = gCanvasPri->surface;


		for (y = 0; y < gCanvas->size.height; y++) {
			memcpy(dst, src, gCanvas->pitch);
			dst += g_vidpitch;
			src += gCanvas->pitch;
		}




		lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);


		if (gCleanMouse)
			MouseDrawToScreenClean();


		if (!gMouseNoDraw)
			gOkToDraw = 1;
		break;
	case SCREENTYPE_GDI:
		SetDIBitsToDevice(GetDC(gHWnd), 0, 0, gScreenSize.width, gScreenSize.height,
			0, 0, 0, gScreenSize.height, gCanvas->surface, (BITMAPINFO *)&gBMI, DIB_RGB_COLORS);
		break;
	}
}

























void Screen_PartitionArea(Point origin, Size size)
{
	Point pos;
	Size strip;
	int boundary;
	int mode = g_WorldWinSize == WORLDWIN_NORMAL ? PANELS_WORLDVIEW : PANELS_SMALLVIEW;









	if (origin.x >= scr_PartArea[g_WorldWinSize].right ||
	    origin.x + size.width <= scr_PartArea[g_WorldWinSize].left ||
	    origin.y >= scr_PartArea[g_WorldWinSize].bottom ||
	    origin.y + size.height <= scr_PartArea[g_WorldWinSize].top) {
		Card_MakeCardRects(origin, size, mode);
		return;
	}




	if (scr_bWorldOverlay &&
	    origin.x + size.width > scr_PartArea[g_WorldWinSize].left &&
	    origin.x < scr_PartArea[g_WorldWinSize].right &&
	    origin.y + size.height > scr_PartArea[g_WorldWinSize].top &&
	    origin.y < scr_PartArea[g_WorldWinSize].bottom) {
		if (origin.x < scr_PartArea[g_WorldWinSize].left)
			pos.x = scr_PartArea[g_WorldWinSize].left;
		else
			pos.x = origin.x;
		strip.width = size.width - (pos.x - origin.x);


		if (strip.width + pos.x > scr_PartArea[g_WorldWinSize].right)
			strip.width = scr_PartArea[g_WorldWinSize].right - pos.x;


		if (origin.y < scr_PartArea[g_WorldWinSize].top)
			pos.y = scr_PartArea[g_WorldWinSize].top;
		else
			pos.y = origin.y;
		strip.height = size.height - (pos.y - origin.y);


		if (strip.height + pos.y > scr_PartArea[g_WorldWinSize].bottom)
			strip.height = scr_PartArea[g_WorldWinSize].bottom - pos.y;
		Card_OverlayArea(pos, strip);
	}




	boundary = scr_PartArea[g_WorldWinSize].left;


	if (origin.x + size.width > boundary && origin.x < boundary) {
		pos.x = origin.x;
		strip.width = boundary - origin.x;
		pos.y = origin.y;
		strip.height = size.height;
		size.width = origin.x + size.width - boundary;
		origin.x = boundary;


		if (!Card_MakeCardRects(pos, strip, mode))
			return;
	}




	boundary = scr_PartArea[g_WorldWinSize].right;


	if (origin.x + size.width > boundary && origin.x < boundary) {
		pos.x = boundary;
		strip.width = origin.x + size.width - boundary;
		pos.y = origin.y;
		strip.height = size.height;
		size.width = boundary - origin.x;


		if (!Card_MakeCardRects(pos, strip, mode))
			return;
	}




	boundary = scr_PartArea[g_WorldWinSize].top;

	if (origin.y + size.height > boundary && origin.y < boundary) {
		pos.y = origin.y;
		strip.height = boundary - origin.y;
		pos.x = origin.x;
		strip.width = size.width;
		size.height = origin.y + size.height - boundary;
		origin.y = boundary;

		if (!Card_MakeCardRects(pos, strip, mode))
			return;
	}




	boundary = scr_PartArea[g_WorldWinSize].bottom;

	if (origin.y + size.height > boundary && origin.y < boundary) {
		pos.y = boundary;
		strip.height = origin.y + size.height - boundary;
		pos.x = origin.x;
		strip.width = size.width;
		size.height = boundary - origin.y;
		Card_MakeCardRects(pos, strip, mode);
	}
}

























void Screen_UpdateArea(Point origin, Size size)
{
	DDSURFACEDESC ddsd;
	u8 *dst, *src;
	int clean, y, alignment, width, rows, saved;
	Point mouse;









	if (g_CardFlag) {
		if ((!gPCStatusFlag && !scr_ForceClip) || scr_NoClip) {
			Card_MakeCardRects(origin, size, PANELS_SCREEN);
		} else if (scr_ForceClip) {
			saved = g_WorldWinSize;
			g_WorldWinSize = WORLDWIN_NORMAL;
			Screen_PartitionArea(origin, size);
			g_WorldWinSize = saved;
		} else {
			Screen_PartitionArea(origin, size);
		}




		return;
	}




	clean = 0;

	if (gFadeInFlag)
		return;
	assert(gScreenInUse == TRUE);



	switch (gScreenType) {
	case SCREENTYPE_DDRAW:
		if (!gMouseNoDraw) {
			gOkToDraw = 0;



			while (gMouseDrawing) {}
			mouse.x = gMousepos.x - gPointer.hotspot.x;
			mouse.y = gMousepos.y - gPointer.hotspot.y;


			if (mouse.x < origin.x + size.width && mouse.y < origin.y + size.height
			    && mouse.x >= origin.x - gMouseSize.width && mouse.y >= origin.y - gMouseSize.height) {
				MouseDrawToScreen(1);
				clean = gCleanMouse;
			}
		}





		LOCK_PRIMARY(ddsd);
		alignment = origin.x & 3;
		size.width += alignment;
		origin.x -= alignment;
		src = gCanvas->surface + gCanvas->pitch * origin.y + origin.x * 2;
		dst = gCanvasPri->surface + g_vidpitch * origin.y + origin.x * 2;
		rows = size.height;
		width = size.width * 2;


		for (y = 0; y < rows; y++) {
			memcpy(dst, src, width);
			dst += g_vidpitch;
			src += gCanvas->pitch;
		}





		lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);


		if (clean)
			MouseDrawToScreenClean();


		if (!gMouseNoDraw)
			gOkToDraw = 1;
		break;
	case SCREENTYPE_GDI:
		SetDIBitsToDevice(GetDC(gHWnd), origin.x, origin.y, size.width, size.height,
			origin.x, gScreenSize.height - size.height, origin.y, gScreenSize.height,
			gCanvas->surface, (BITMAPINFO *)&gBMI, DIB_RGB_COLORS);
		break;
	}
}































void Screen_Close(void)
{
	LogFile("Screen_Close(): Begin");
	assert(gScreenInUse == TRUE);




	switch (gScreenType) {
	case SCREENTYPE_DDRAW:
		gOkToDraw = 0;



		while (gMouseDrawing) {}
		if (g_CardFlag) {
			Card_Destroy_DD_D3D();
			LogFile("Card_Destroy_DD_D3D(): Done");
			KillMouseTimer();
			LogFile("KillMouseTimer(): Done");
			FreePointers();
			Palette_Free(gPalette);
			gPalette = NULL;
		} else {
			KillMouseTimer();
			FreePointers();
			Palette_Free(gPalette);
			gPalette = NULL;



			if (gCanvas->surface) {
				free(gCanvas->surface);
				gCanvas->surface = NULL;
			}








			assert(lpDD != NULL);
			lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
			if (lpDDSPrimary)
				lpDDSPrimary->lpVtbl->Release(lpDDSPrimary);
			if (lpDDPal)
				lpDDPal->lpVtbl->Release(lpDDPal);
			lpDD->lpVtbl->RestoreDisplayMode(lpDD);
			lpDD->lpVtbl->SetCooperativeLevel(lpDD, gHWnd, DDSCL_NORMAL);
			lpDD->lpVtbl->Release(lpDD);
		}
		break;
	case SCREENTYPE_GDI:
		if (g_CardFlag) {
			Card_Destroy_DD_D3D();
			DeleteObject(gHBitmap);
		} else {
			DeleteObject(gHBitmap);
		}
		Palette_Free(gPalette);
		gPalette = NULL;
		break;
	}
	if (gCanvas)
		free(gCanvas);
	if (gCanvasPri)
		free(gCanvasPri);
	gScreenInUse = FALSE;
}

void Screen_SetForMovie(void)
{
	DDSURFACEDESC ddsd;

	memset(&ddsd, 0, sizeof(ddsd));
	LOCK_PRIMARY(ddsd);
	memset(ddsd.lpSurface, 0, ddsd.lPitch * ddsd.dwHeight);
	lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
	if (gCanvas->surface)
		memset(gCanvas->surface, 0, SCREEN_HEIGHT * SCREEN_PITCH);
	if (lpDDSPrimary) {
		lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
		lpDDSPrimary->lpVtbl->Release(lpDDSPrimary);
	}
	if (lpDD->lpVtbl->SetDisplayMode(lpDD, MOVIE_WIDTH, MOVIE_HEIGHT, 32)
	    && lpDD->lpVtbl->SetDisplayMode(lpDD, MOVIE_WIDTH, MOVIE_HEIGHT, SCREEN_BPP))
		return;
	INIT_PRIMARY_DESC(ddsd);
	lpDD->lpVtbl->CreateSurface(lpDD, &ddsd, &lpDDSPrimary, NULL);
}

void Screen_SetForGame(void)
{
	DDSURFACEDESC ddsd;

	memset(&ddsd, 0, sizeof(ddsd));
	LOCK_PRIMARY(ddsd);
	memset(ddsd.lpSurface, 0, ddsd.lPitch * ddsd.dwHeight);
	lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
	if (lpDDSPrimary) {
		lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
		lpDDSPrimary->lpVtbl->Release(lpDDSPrimary);
	}
	if (lpDD->lpVtbl->SetDisplayMode(lpDD, SCREEN_WIDTH, SCREEN_HEIGHT, SCREEN_BPP)) {
		D6Debug("Could NOT change video modes", 1);
		return;
	}
	INIT_PRIMARY_DESC(ddsd);
	if (lpDD->lpVtbl->CreateSurface(lpDD, &ddsd, &lpDDSPrimary, NULL)) {
		D6Debug("Could NOT create primary surf", 1);
		return;
	}
	memset(&ddsdPri, 0, sizeof(ddsdPri));
	LOCK_PRIMARY(ddsdPri);
	gCanvasPri->surface = ddsdPri.lpSurface;
	memset(ddsdPri.lpSurface, 0, ddsdPri.lPitch * ddsdPri.dwHeight);
	lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
	if (gCanvas->surface)
		memset(gCanvas->surface, 0, SCREEN_HEIGHT * SCREEN_PITCH);
}
