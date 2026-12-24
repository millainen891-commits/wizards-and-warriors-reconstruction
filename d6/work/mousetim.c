#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "mouse.h"
#include "screen.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "config.h"
#include "d6alloc.h"
#include "d6iosys.h"
#include "logfile.h"
#include "globals.h"
#include "d6glob.h"
#include "mousetim.h"

#define NUM_SPOOGES (3)
#define NUM_D3DSPOOGES (2)

volatile int gCleanMouse;
volatile int gMouseAnimate;
volatile int gMouseFreeze;
volatile int gMouseSetFreeze;
volatile int gOkToDraw;
int gMouseStillFrame;
volatile int gMouseNoDraw;
volatile int gMouseFreezeMode;
volatile int gMouseDrawing;
volatile int gFirstTime;
volatile u8 DispType;

volatile Point gMousepos;
volatile Point gMouseDelta;
volatile MousePointer gPointer;
volatile Point gMousepos0;
volatile Size gMouseSize;
volatile Point gMouseFreezePos;

extern LPDIRECTDRAWSURFACE lpDDSPrimary;
extern LPDIRECTDRAW lpDD;

typedef struct {
	LPDIRECTDRAWSURFACE4 surface;
	RECT src;
	RECT dst;
	long dirty;
} SavedCursor;

Point RBClip0, mCenter, RBClip, LTClip0, mousept, LTClip;
int animTime;
u16 *spooge[NUM_SPOOGES];
LPDIRECTDRAWSURFACE ddSpooge[NUM_SPOOGES];
int overlap;
UINT iId;
MSG msg;
int curFrame;

Point localDelta;
volatile TIMECAPS timecaps;

void Canvas_MouseDrawOverlap(void);
void Canvas_MouseDraw(void);
void D3D_MouseDraw(void);
void Canvas_MouseCleanUp(void);
void SetUpMouse(void);
void SetUpSpooge(void);
void FreeSpooge(void);
void memcpy8to16Mouse(u16 *, u8 *, u16 *, int);
void memcpy8to16(u16 *, u8 *, int);

SavedCursor d3dSpooge[NUM_D3DSPOOGES];
int animDiff, frameOffset, animTime0;

#define MOUSE_LOCK(s, d) do { \
	while (s->lpVtbl->Lock((s), NULL, &(d), 0, NULL) == DDERR_WASSTILLDRAWING) {} \
} while (0)

#define MOUSE_UNLOCK(s) s->lpVtbl->Unlock((s), NULL)

#define INIT_SPOOGE_SURFACE(index, d) do { \
	memset(&(d), 0, sizeof(d)); \
	(d).dwSize = sizeof(d); \
	(d).dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH; \
	(d).ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY; \
	(d).dwWidth = MAX_PTRSIZE; \
	(d).dwHeight = MAX_PTRSIZE; \
	lpDD->lpVtbl->CreateSurface(lpDD, &(d), &ddSpooge[index], NULL); \
	(d).dwSize = sizeof(d); \
	MOUSE_LOCK(ddSpooge[index], d); \
	spooge[index] = (d).lpSurface; \
	MOUSE_UNLOCK(ddSpooge[index]); \
} while (0)

#define COPY_POINTER_ROWS(pointer, image, src, dst, i) do { \
	src = (u16 *)(image)->surface; \
	dst = (pointer)->pixels; \
	for (i = 0; i < (pointer)->size.height; ++i) { \
		memcpy(dst, src, 2 * (image)->size.width); \
		dst += (pointer)->pitch; \
		src += (image)->size.width; \
	} \
} while (0)

#define CLIP_RIGHT_BOTTOM(leftPos, topPos, maxW, maxH) do { \
	if ((leftPos) > (maxW) - gMouseSize.width) \
		RBClip.x = (leftPos) - ((maxW) - gMouseSize.width); \
	else \
		RBClip.x = 0; \
	if ((topPos) > (maxH) - gMouseSize.height) \
		RBClip.y = (topPos) - ((maxH) - gMouseSize.height); \
	else \
		RBClip.y = 0; \
} while (0)

#define CLIP_LEFT_TOP(leftPos, topPos) do { \
	if ((leftPos) < 0) { \
		LTClip.x = -(leftPos); \
	} else { \
		LTClip.x = 0; \
	} \
	if ((topPos) < 0) { \
		LTClip.y = -(topPos); \
	} else { \
		LTClip.y = 0; \
	} \
} while (0)

#define CLIP_CURSOR(leftPos, topPos, maxW, maxH) do { \
	RBClip0.x = RBClip.x; \
	RBClip0.y = RBClip.y; \
	CLIP_RIGHT_BOTTOM(leftPos, topPos, maxW, maxH); \
	LTClip0.x = LTClip.x; \
	LTClip0.y = LTClip.y; \
	CLIP_LEFT_TOP(leftPos, topPos); \
} while (0)

#define CURSOR_RECTS(view, area, origin, lt, rb) do { \
	(view).left = (origin).x + (lt).x; \
	(view).top = (origin).y + (lt).y; \
	(view).right = (origin).x + gMouseSize.width - (rb).x; \
	(view).bottom = (origin).y + gMouseSize.height - (rb).y; \
	(area).left = (lt).x; \
	(area).top = (lt).y; \
	(area).right = gMouseSize.width - (rb).x; \
	(area).bottom = gMouseSize.height - (rb).y; \
} while (0)

#define CURSOR_FRAME(frame) do { \
	(frame).left = frameOffset + LTClip.x; \
	(frame).right = frameOffset + gMouseSize.width - RBClip.x; \
	(frame).top = LTClip.y; \
	(frame).bottom = gMouseSize.height - RBClip.y; \
} while (0)

#define COPY_PALETTE_ROWS(pointer, image, dst, src, row) do { \
	src = (image)->surface; \
	dst = (pointer)->pixels; \
	for (row = 0; row < (pointer)->size.height; ++row) { \
		memcpy8to16Mouse(dst, src, (pointer)->palette, (image)->size.width); \
		dst += (pointer)->pitch; \
		src += (image)->size.width; \
	} \
} while (0)

#define INSTALL_POINTER(pointer) do { \
	int i; \
	gMouseSize.width = (pointer)->size.width; \
	gMouseSize.height = (pointer)->size.height; \
	gPointer.hotspot.x = (pointer)->hotspot.x; \
	gPointer.hotspot.y = (pointer)->hotspot.y; \
	gPointer.spriteCount = (pointer)->spriteCount; \
	gPointer.size.width = (pointer)->size.width; \
	gPointer.size.height = (pointer)->size.height; \
	gPointer.pitch = (pointer)->pitch; \
	gPointer.surfaceHeight = (pointer)->surfaceHeight; \
	gPointer.software = (pointer)->software; \
	gPointer.pixels = (pointer)->pixels; \
	gPointer.frameCount = (pointer)->frameCount; \
	for (i = 0; i < MAX_PTRFRAMES; ++i) { \
		gPointer.durations[i] = (pointer)->durations[i]; \
		gPointer.frames[i] = (pointer)->frames[i]; \
	} \
	gPointer.hardware = (pointer)->hardware; \
	curFrame = 0; \
	gMouseAnimate = 1; \
	animTime = animTime0 = 0; \
} while (0)

#define RESTORE_CURSOR_BAND(view, area) \
	lpDDSPrimary->lpVtbl->Blt(lpDDSPrimary, &(view), ddSpooge[0], &(area), DDBLT_WAIT, NULL)

#define SAVE_CURSOR_BAND(view, area) \
	ddSpooge[1]->lpVtbl->Blt(ddSpooge[1], &(area), lpDDSPrimary, &(view), DDBLT_WAIT, NULL)

#define LIMIT_CURSOR_WIDTH(area, clip) do { \
	if ((area).right > gMouseSize.width - (clip).x) \
		(area).right = gMouseSize.width - (clip).x; \
} while (0)

#define LIMIT_CURSOR_HEIGHT(area, clip) do { \
	if ((area).bottom > gMouseSize.height - (clip).y) \
		(area).bottom = gMouseSize.height - (clip).y; \
} while (0)

#define OVERLAP_TO_LEFT(from, to, dx) do { \
	(from).left = LTClip0.x; \
	(from).right = gMouseSize.width + (dx); \
	LIMIT_CURSOR_WIDTH(from, RBClip0); \
	(to).left = LTClip0.x - (dx); \
	(to).right = gMouseSize.width - RBClip.x; \
} while (0)

#define OVERLAP_TO_RIGHT(from, to, dx) do { \
	(from).left = LTClip.x + (dx); \
	(from).right = gMouseSize.width - RBClip0.x; \
	(to).left = LTClip.x; \
	(to).right = gMouseSize.width - (dx); \
	LIMIT_CURSOR_WIDTH(to, RBClip); \
} while (0)

void MouseDrawToScreen(int draw)
{
	int x, y, oy, row, j, ox, i;
	Size size;
	DDSURFACEDESC ddsd;
	u16 *canvas, *cursor, *saved;

	if (g_CardFlag)
		return;
	x = gMousepos.x - gPointer.hotspot.x;
	y = gMousepos.y - gPointer.hotspot.y;
	ox = gMousepos0.x - gPointer.hotspot.x;
	oy = gMousepos0.y - gPointer.hotspot.y;
	CLIP_CURSOR(x, y, SCREEN_WIDTH, SCREEN_HEIGHT);
	ddsd.dwSize = sizeof(ddsd);
	MOUSE_LOCK(ddSpooge[0], ddsd);
	size.width = gMouseSize.width - LTClip.x - RBClip.x;
	size.height = gMouseSize.height - LTClip.y - RBClip.y;
	saved = spooge[0] + LTClip.y * MAX_PTRSIZE + LTClip.x;
	canvas = (u16 *)(gCanvas->surface + (y + LTClip.y) * (gCanvas->size.width * 2)) +
	    (x + LTClip.x);
	for (i = 0; i < size.height; i++) {
		memcpy(saved, canvas, size.width * 2);
		saved += MAX_PTRSIZE;
		canvas += gCanvas->size.width;
	}
	MOUSE_UNLOCK(ddSpooge[0]);
	if (draw) {
		ddsd.dwSize = sizeof(ddsd);
		MOUSE_LOCK(gPointer.software, ddsd);
		cursor = gPointer.pixels + LTClip.y * gPointer.pitch + LTClip.x + frameOffset;
		canvas = (u16 *)gCanvas->surface +
		    (y + LTClip.y) * gCanvas->size.width + (x + LTClip.x);
		for (row = 0; row < size.height; row++) {
			for (j = 0; j < size.width; j++)
				if (cursor[j])
					canvas[j] = cursor[j];
			canvas += gCanvas->size.width;
			cursor += gPointer.pitch;
		}
		MOUSE_UNLOCK(gPointer.software);
	}
}

void MouseDrawToScreenClean(void)
{
	int i, x, y;
	Size size;
	u16 *saved, *canvas;
	DDSURFACEDESC ddsd;

	if (g_CardFlag)
		return;
	x = gMousepos.x - gPointer.hotspot.x;
	y = gMousepos.y - gPointer.hotspot.y;
	ddsd.dwSize = sizeof(ddsd);
	MOUSE_LOCK(ddSpooge[0], ddsd);
	spooge[0] = ddsd.lpSurface;
	size.width = gMouseSize.width - LTClip.x - RBClip.x;
	size.height = gMouseSize.height - LTClip.y - RBClip.y;
	saved = spooge[0] + LTClip.y * MAX_PTRSIZE + LTClip.x;
	canvas = (u16 *)(gCanvas->surface + (y + LTClip.y) * (gCanvas->size.width * 2)) +
	    (x + LTClip.x);
	for (i = 0; i < size.height; i++) {
		memcpy(canvas, saved, size.width * 2);
		saved += MAX_PTRSIZE;
		canvas += gCanvas->size.width;
	}
	MOUSE_UNLOCK(ddSpooge[0]);
}

void Canvas_MouseDrawOverlap(void)
{
	Point delta, pos, previous;
	RECT screen, rect, next, old, cursor;

	if (g_CardFlag)
		return;
	pos.x = gMousepos.x - gPointer.hotspot.x;
	pos.y = gMousepos.y - gPointer.hotspot.y;
	previous.x = gMousepos0.x - gPointer.hotspot.x;
	previous.y = gMousepos0.y - gPointer.hotspot.y;
	delta.x = pos.x - previous.x;
	delta.y = pos.y - previous.y;
	CLIP_CURSOR(pos.x, pos.y, SCREEN_WIDTH, SCREEN_HEIGHT);
	if (delta.y <= 0) {
		old.top = LTClip0.y;
		old.bottom = gMouseSize.height + delta.y;
		LIMIT_CURSOR_HEIGHT(old, RBClip0);
		next.top = LTClip0.y - delta.y;
		next.bottom = gMouseSize.height - RBClip.y;

		screen.left = previous.x + LTClip0.x;
		screen.right = previous.x + gMouseSize.width - RBClip0.x;
		screen.top = pos.y + gMouseSize.height - RBClip.y;
		screen.bottom = previous.y + gMouseSize.height - RBClip0.y;
		rect.left = LTClip0.x;
		rect.right = gMouseSize.width - RBClip0.x;
		rect.top = gMouseSize.height + delta.y - RBClip.y;
		rect.bottom = gMouseSize.height - RBClip0.y;
		RESTORE_CURSOR_BAND(screen, rect);
		if (delta.x < 0) {
			OVERLAP_TO_LEFT(old, next, delta.x);

			screen.left = pos.x + gMouseSize.width;
			screen.right = previous.x + gMouseSize.width - RBClip0.x;
			screen.top = previous.y + LTClip0.y;
			screen.bottom = pos.y + gMouseSize.height - RBClip.y;
			rect.left = gMouseSize.width + delta.x;
			rect.right = gMouseSize.width - RBClip0.x;
			rect.top = LTClip0.y;
			rect.bottom = gMouseSize.height + delta.y;
			LIMIT_CURSOR_HEIGHT(rect, RBClip0);
			if (screen.right > screen.left)
				RESTORE_CURSOR_BAND(screen, rect);
		} else {
			OVERLAP_TO_RIGHT(old, next, delta.x);

			screen.left = previous.x + LTClip0.x;
			screen.right = pos.x;
			screen.top = previous.y + LTClip0.y;
			screen.bottom = pos.y + gMouseSize.height - RBClip.y;
			rect.left = LTClip0.x;
			rect.right = delta.x;
			rect.top = LTClip0.y;
			rect.bottom = gMouseSize.height + delta.y;
			LIMIT_CURSOR_HEIGHT(rect, RBClip0);
			RESTORE_CURSOR_BAND(screen, rect);
		}
	} else {
		old.top = LTClip.y + delta.y;
		old.bottom = gMouseSize.height - RBClip0.y;
		next.top = LTClip.y;
		next.bottom = gMouseSize.height - delta.y;
		LIMIT_CURSOR_HEIGHT(next, RBClip);

		screen.left = previous.x + LTClip0.x;
		screen.right = previous.x + gMouseSize.width - RBClip0.x;
		screen.top = previous.y + LTClip0.y;
		screen.bottom = pos.y;
		rect.left = LTClip0.x;
		rect.right = gMouseSize.width - RBClip0.x;
		rect.top = LTClip0.y;
		rect.bottom = delta.y;
		RESTORE_CURSOR_BAND(screen, rect);
		if (delta.x < 0) {
			OVERLAP_TO_LEFT(old, next, delta.x);

			screen.left = pos.x + gMouseSize.width;
			screen.right = previous.x + gMouseSize.width - RBClip0.x;
			screen.top = pos.y + LTClip.y;
			screen.bottom = previous.y + gMouseSize.height - RBClip0.y;
			rect.left = gMouseSize.width + delta.x;
			rect.right = gMouseSize.width - RBClip0.x;
			rect.top = LTClip.y + delta.y;
			rect.bottom = gMouseSize.height - RBClip0.y;
			if (screen.right > screen.left)
				RESTORE_CURSOR_BAND(screen, rect);
		} else {
			OVERLAP_TO_RIGHT(old, next, delta.x);

			screen.left = previous.x + LTClip0.x;
			screen.right = pos.x;
			screen.top = pos.y + LTClip.y;
			screen.bottom = previous.y + gMouseSize.height - RBClip0.y;
			rect.left = LTClip0.x;
			rect.right = delta.x;
			rect.top = LTClip.y + delta.y;
			rect.bottom = gMouseSize.height - RBClip0.y;
			RESTORE_CURSOR_BAND(screen, rect);
		}
	}
	ddSpooge[1]->lpVtbl->Blt(ddSpooge[1], &next, ddSpooge[0], &old, DDBLT_WAIT, NULL);

	if (delta.y <= 0) {
		screen.left = pos.x + LTClip.x;
		screen.right = pos.x + gMouseSize.width - RBClip.x;
		screen.top = pos.y + LTClip.y;
		screen.bottom = previous.y;
		rect.left = LTClip.x;
		rect.right = gMouseSize.width - RBClip.x;
		rect.top = LTClip.y;
		rect.bottom = -delta.y;
		if (rect.right > 0)
			SAVE_CURSOR_BAND(screen, rect);
		if (delta.x < 0) {
			screen.left = pos.x + LTClip.x;
			screen.right = previous.x;
			screen.top = previous.y + LTClip0.y;
			screen.bottom = pos.y + gMouseSize.height - RBClip.y;
			rect.left = LTClip.x;
			rect.right = -delta.x;
			rect.top = LTClip0.y - delta.y;
			rect.bottom = gMouseSize.height - RBClip.y;
			SAVE_CURSOR_BAND(screen, rect);
		} else {
			screen.left = previous.x + gMouseSize.width;
			screen.right = pos.x + gMouseSize.width - RBClip.x;
			screen.top = previous.y + LTClip0.y;
			screen.bottom = pos.y + gMouseSize.height - RBClip.y;
			rect.left = gMouseSize.width - delta.x;
			rect.right = gMouseSize.width - RBClip.x;
			rect.top = LTClip0.y - delta.y;
			rect.bottom = gMouseSize.height - RBClip.y;
			if (screen.right > screen.left)
				SAVE_CURSOR_BAND(screen, rect);
		}
	} else {
		screen.left = pos.x + LTClip.x;
		screen.right = pos.x + gMouseSize.width - RBClip.x;
		screen.top = previous.y + gMouseSize.height;
		screen.bottom = pos.y + gMouseSize.height - RBClip.y;
		rect.left = LTClip.x;
		rect.right = gMouseSize.width - RBClip.x;
		rect.top = gMouseSize.height - delta.y;
		rect.bottom = gMouseSize.height - RBClip.y;
		if (rect.top < rect.bottom)
			SAVE_CURSOR_BAND(screen, rect);
		if (delta.x < 0) {
			screen.left = pos.x + LTClip.x;
			screen.right = previous.x;
			screen.top = pos.y + LTClip.y;
			screen.bottom = previous.y + gMouseSize.height - RBClip0.y;
			rect.left = LTClip.x;
			rect.right = -delta.x;
			rect.top = LTClip.y;
			rect.bottom = gMouseSize.height - delta.y;
			LIMIT_CURSOR_HEIGHT(rect, RBClip);
			SAVE_CURSOR_BAND(screen, rect);
		} else {
			screen.left = previous.x + gMouseSize.width;
			screen.right = pos.x + gMouseSize.width - RBClip.x;
			screen.top = pos.y + LTClip.y;
			screen.bottom = previous.y + gMouseSize.height - RBClip0.y;
			rect.left = gMouseSize.width - delta.x;
			rect.right = gMouseSize.width - RBClip.x;
			rect.top = LTClip.y;
			rect.bottom = gMouseSize.height - delta.y;
			LIMIT_CURSOR_HEIGHT(rect, RBClip);
			if (rect.right > rect.left)
				SAVE_CURSOR_BAND(screen, rect);
		}
	}
	rect.left = rect.top = 0;
	rect.right = gMouseSize.width;
	rect.bottom = gMouseSize.height;
	next.left = next.top = 0;
	next.right = gMouseSize.width;
	next.bottom = gMouseSize.height;
	ddSpooge[0]->lpVtbl->Blt(ddSpooge[0], &rect, ddSpooge[1], &next, DDBLT_WAIT, NULL);
	cursor.left = frameOffset;
	cursor.right = frameOffset + gMouseSize.width;
	cursor.top = 0;
	cursor.bottom = gMouseSize.height;
	next.left = 0;
	next.right = gMouseSize.width;
	next.top = 0;
	next.bottom = gMouseSize.height;
	ddSpooge[1]->lpVtbl->Blt(ddSpooge[1], &next, gPointer.software, &cursor, DDBLT_WAIT | DDBLT_KEYSRC, NULL);
	screen.left = pos.x + LTClip.x;
	screen.right = pos.x + gMouseSize.width - RBClip.x;
	screen.top = pos.y + LTClip.y;
	screen.bottom = pos.y + gMouseSize.height - RBClip.y;
	rect.left = LTClip.x;
	rect.right = gMouseSize.width - RBClip.x;
	rect.top = LTClip.y;
	rect.bottom = gMouseSize.height - RBClip.y;
	lpDDSPrimary->lpVtbl->Blt(lpDDSPrimary, &screen, ddSpooge[1], &rect, DDBLT_WAIT, NULL);
}

void Canvas_MouseDraw(void)
{
	Point pos, old;
	RECT screen, rect, cursor;

	if (g_CardFlag)
		return;
	pos.x = gMousepos.x - gPointer.hotspot.x;
	pos.y = gMousepos.y - gPointer.hotspot.y;
	old.x = gMousepos0.x - gPointer.hotspot.x;
	old.y = gMousepos0.y - gPointer.hotspot.y;
	CLIP_CURSOR(pos.x, pos.y, SCREEN_WIDTH, SCREEN_HEIGHT);
	CURSOR_RECTS(screen, rect, old, LTClip0, RBClip0);
	lpDDSPrimary->lpVtbl->Blt(lpDDSPrimary, &screen, ddSpooge[0], &rect, DDBLT_WAIT, NULL);
	CURSOR_RECTS(screen, rect, pos, LTClip, RBClip);
	ddSpooge[0]->lpVtbl->Blt(ddSpooge[0], &rect, lpDDSPrimary, &screen, DDBLT_WAIT, NULL);
	CURSOR_FRAME(cursor);
	lpDDSPrimary->lpVtbl->Blt(lpDDSPrimary, &screen, gPointer.software, &cursor, DDBLT_WAIT | DDBLT_KEYSRC, NULL);
}

void D3D_EraseMouse(void)
{
	int index = g_DDapi.CurrBackBuffer;

	if (d3dSpooge[index].dirty) {
		g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &d3dSpooge[index].dst,
		    d3dSpooge[index].surface, &d3dSpooge[index].src, DDBLT_WAIT, NULL);
		d3dSpooge[index].dirty = 0;
	}
}

void D3D_MouseDraw(void)
{
	int index = g_DDapi.CurrBackBuffer;
	Point pos;
	RECT cursor;

	if (!g_CardFlag)
		return;
	pos.x = (int)floor(gMousepos.x * g_CardResScale + 0.5);
	pos.x -= gPointer.hotspot.x;
	pos.y = (int)floor(gMousepos.y * g_CardResScale + 0.5);
	pos.y -= gPointer.hotspot.x;
	CLIP_CURSOR(pos.x, pos.y, g_CardWidth, g_CardHeight);
	CURSOR_RECTS(d3dSpooge[index].dst, d3dSpooge[index].src, pos, LTClip, RBClip);
	d3dSpooge[index].surface->lpVtbl->Blt(d3dSpooge[index].surface, &d3dSpooge[index].src,
	    g_DDapi.lpBackBuffer, &d3dSpooge[index].dst, DDBLT_WAIT, NULL);
	d3dSpooge[index].dirty = 1;
	CURSOR_FRAME(cursor);
	g_DDapi.lpBackBuffer->lpVtbl->Blt(g_DDapi.lpBackBuffer, &d3dSpooge[index].dst, gPointer.hardware, &cursor,
	    DDBLT_WAIT | DDBLT_KEYSRC, NULL);
}

void Canvas_MouseCleanUp(void)
{
	Point pos, old;
	RECT screen, rect;

	if (g_CardFlag)
		return;
	pos.x = gMousepos.x - gPointer.hotspot.x;
	pos.y = gMousepos.y - gPointer.hotspot.y;
	old.x = gMousepos0.x - gPointer.hotspot.x;
	old.y = gMousepos0.y - gPointer.hotspot.y;
	CLIP_CURSOR(pos.x, pos.y, SCREEN_WIDTH, SCREEN_HEIGHT);
	CURSOR_RECTS(screen, rect, old, LTClip0, RBClip0);
	lpDDSPrimary->lpVtbl->Blt(lpDDSPrimary, &screen, ddSpooge[0], &rect, DDBLT_WAIT, NULL);
}

Point *GetMouseDelta(Point *out)
{
	out->x = gMouseDelta.x;
	out->y = gMouseDelta.y;
	gMouseDelta.x = 0;
	gMouseDelta.y = 0;
	return out;
}

void CALLBACK TimerProc(UINT uID, UINT uMsg, DWORD dwUser, DWORD dw1, DWORD dw2)
{
	if (!gOkToDraw || gMouseDrawing)
		return;
	gMouseDrawing = 1;
	DI_ParseMouseBuffer();
	localDelta.x = g_DImouseMove.x;
	localDelta.y = g_DImouseMove.y;
	gMouseDelta.x += localDelta.x;
	gMouseDelta.y += localDelta.y;
	if (!gMouseNoDraw && gPointer.software) {
		if (gMouseFreeze) {
			gMousepos.x = gMouseFreezePos.x;
			gMousepos.y = gMouseFreezePos.y;
		} else {
			gMousepos.x += localDelta.x;
			gMousepos.y += localDelta.y;
			if (gSliderMBoundOn) {
				if (gMousepos.x > gSliderMBound_MaxX)
					gMousepos.x = gSliderMBound_MaxX;
				if (gMousepos.x < gSliderMBound_MinX)
					gMousepos.x = gSliderMBound_MinX;
				gMousepos.y = gSliderMBound_YHold;
			}
		}
		if (gMousepos.x >= SCREEN_WIDTH - 1)
			gMousepos.x = SCREEN_WIDTH - 1;
		if (gMousepos.x < 0)
			gMousepos.x = 0;
		if (gMousepos.y >= SCREEN_HEIGHT - 1)
			gMousepos.y = SCREEN_HEIGHT - 1;
		if (gMousepos.y < 0)
			gMousepos.y = 0;
		if (gMouseAnimate && gPointer.frameCount > 1) {
			animTime = timeGetTime();
			animDiff = animTime - animTime0;
			if (animDiff > gPointer.durations[curFrame]) {
				curFrame = (curFrame + 1) % gPointer.frameCount;
				frameOffset = gPointer.frames[curFrame] * gMouseSize.width;
				animTime0 = animTime;
			}
		} else {
			curFrame = gMouseStillFrame;
			frameOffset = 0;
		}
		if (localDelta.x < gMouseSize.width && localDelta.x > -gMouseSize.width &&
		    localDelta.y < gMouseSize.height && localDelta.y > -gMouseSize.height) {
			Canvas_MouseDrawOverlap();
			overlap = 1;
		}
		if (!overlap)
			Canvas_MouseDraw();
	}
	gMousepos0.x = gMousepos.x;
	gMousepos0.y = gMousepos.y;
	overlap = 0;
	gMouseDrawing = 0;
}

void D3D_MouseProc(void)
{
	if (!gOkToDraw || gMouseDrawing)
		return;
	gMouseDrawing = 1;
	DI_ParseMouseBuffer();
	localDelta.x = g_DImouseMove.x;
	localDelta.y = g_DImouseMove.y;
	gMouseDelta.x += localDelta.x;
	gMouseDelta.y += localDelta.y;
	if (!gMouseNoDraw && gPointer.hardware) {
		if (gMouseFreeze) {
			gMousepos.x = gMouseFreezePos.x;
			gMousepos.y = gMouseFreezePos.y;
		} else {
			gMousepos.x += localDelta.x;
			gMousepos.y += localDelta.y;
			if (gSliderMBoundOn) {
				if (gMousepos.x > gSliderMBound_MaxX)
					gMousepos.x = gSliderMBound_MaxX;
				if (gMousepos.x < gSliderMBound_MinX)
					gMousepos.x = gSliderMBound_MinX;
				gMousepos.y = gSliderMBound_YHold;
			}
		}
		if (gMousepos.x >= SCREEN_WIDTH - 1)
			gMousepos.x = SCREEN_WIDTH - 1;
		if (gMousepos.x < 0)
			gMousepos.x = 0;
		if (gMousepos.y >= SCREEN_HEIGHT - 1)
			gMousepos.y = SCREEN_HEIGHT - 1;
		if (gMousepos.y < 0)
			gMousepos.y = 0;
		if (gMouseAnimate && gPointer.frameCount > 1) {
			animTime = timeGetTime();
			animDiff = animTime - animTime0;
			if (animDiff > gPointer.durations[curFrame]) {
				curFrame = (curFrame + 1) % gPointer.frameCount;
				frameOffset = gPointer.frames[curFrame] * gMouseSize.width;
				animTime0 = animTime;
			}
		} else {
			curFrame = gMouseStillFrame;
			frameOffset = 0;
		}
		D3D_MouseDraw();
	}
	gMousepos0.x = gMousepos.x;
	gMousepos0.y = gMousepos.y;
	overlap = 0;
	gMouseDrawing = 0;
}

void SetUpMouse(void)
{
}

void SetUpMouseTimer(void)
{
	LogFile("SetupMouseTimer(): Begin");
	gMouseDrawing = 0;
	overlap = 0;
	gOkToDraw = 0;
	gMouseNoDraw = 1;
	gFirstTime = 1;
	gCleanMouse = 1;
	gMouseStillFrame = 0;
	gMouseFreeze = 0;
	gMouseSetFreeze = 0;
	gMouseFreezeMode = 0;
	gMouseFreezePos.x = 0;
	gMouseFreezePos.y = 0;
	mCenter.x = SCREEN_WIDTH / 2;
	mCenter.y = SCREEN_HEIGHT / 2;
	LTClip0.x = LTClip0.y = RBClip0.x = RBClip0.y = 0;
	gMousepos.x = gMousepos0.x = SCREEN_WIDTH / 2;
	gMousepos.y = gMousepos0.y = SCREEN_HEIGHT / 2;
	if (!g_CardFlag) {
		timeGetDevCaps((LPTIMECAPS)&timecaps, sizeof(timecaps));
		iId = timeSetEvent(MOUSE_PERIOD, timecaps.wPeriodMin, TimerProc, 0, TIME_PERIODIC);
	}
	if (DispType == SCREENTYPE_DDRAW || g_CardFlag)
		SetUpSpooge();
	else if (!DispType)
		gOkToDraw = 1;
}

void KillMouseTimer(void)
{
	LogFile("KillMouseTimer(): Begin");
	if (!g_CardFlag)
		timeKillEvent(iId);
	if (DispType == SCREENTYPE_DDRAW || g_CardFlag)
		FreeSpooge();
}

MousePointer *CreateMousePointer(const char *descriptor)
{
	MousePointer *mouse = D6calloc(1, sizeof(MousePointer));
	FILE *file = fopen(descriptor, "rt");
	DDCOLORKEY ddck;
	char name[16];
	DDSURFACEDESC2 ddsd2;
	DDSURFACEDESC ddsd;
	int i, row;
	Bitmap *bitmap;

	if (!file)
		return NULL;
	fscanf(file, "%s\n", name);
	bitmap = Bitmap_LoadFromBMP(name);
	if (!bitmap)
		return NULL;
	mouse->palette = MakeRGB16FromBMP(name);
	fscanf(file, "%ld\n", &mouse->hotspot.x);
	fscanf(file, "%ld\n", &mouse->hotspot.y);
	fscanf(file, "%ld\n", &mouse->spriteCount);
	fscanf(file, "%ld\n", &mouse->size.width);
	fscanf(file, "%ld\n", &mouse->size.height);
	fscanf(file, "%ld\n", &mouse->frameCount);
	if (mouse->size.width > MAX_PTRSIZE)
		mouse->size.width = MAX_PTRSIZE;
	if (mouse->size.height > MAX_PTRSIZE)
		mouse->size.height = MAX_PTRSIZE;
	if (mouse->size.width * mouse->spriteCount > bitmap->size.width)
		return NULL;
	if (bitmap->size.height < mouse->size.height)
		return NULL;
	if (mouse->hotspot.x > mouse->size.width || mouse->hotspot.x < 0)
		mouse->hotspot.x = 0;
	if (mouse->hotspot.y > mouse->size.height || mouse->hotspot.y < 0)
		mouse->hotspot.y = 0;
	if (mouse->frameCount > MAX_PTRFRAMES)
		mouse->frameCount = MAX_PTRFRAMES;
	for (i = 0; i < mouse->frameCount; i++) {
		fscanf(file, "%ld %ld\n", &mouse->frames[i], &mouse->durations[i]);
		if (mouse->durations[i] < MIN_PTRDURATION || mouse->durations[i] > MAX_PTRDURATION)
			mouse->durations[i] = DEF_PTRDURATION;
		if (mouse->frames[i] < 0 || mouse->frames[i] >= mouse->frameCount)
			mouse->frames[i] = 0;
	}
	fclose(file);
	if (!g_CardFlag) {
		u16 *dst;
		u8 *src;
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
		ddsd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
		ddsd.dwWidth = bitmap->size.width + (4 - bitmap->size.width % 4);
		ddsd.dwHeight = mouse->size.height;
		mouse->pitch = ddsd.dwWidth;
		mouse->surfaceHeight = ddsd.dwHeight;
		lpDD->lpVtbl->CreateSurface(lpDD, &ddsd, &mouse->software, NULL);
		ddck.dwColorSpaceLowValue = 0;
		ddck.dwColorSpaceHighValue = 0;
		mouse->software->lpVtbl->SetColorKey(mouse->software, DDCKEY_SRCBLT, &ddck);
		ddsd.dwSize = sizeof(ddsd);
		MOUSE_LOCK(mouse->software, ddsd);
		mouse->pixels = ddsd.lpSurface;
		COPY_PALETTE_ROWS(mouse, bitmap, dst, src, row);
		MOUSE_UNLOCK(mouse->software);
	} else {
		u8 *src;
		u16 *dst;
		memset(&ddsd2, 0, sizeof(ddsd2));
		ddsd2.dwSize = sizeof(ddsd2);
		ddsd2.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_CKSRCBLT;
		ddsd2.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
		ddsd2.ddckCKSrcBlt.dwColorSpaceLowValue = 0;
		ddsd2.ddckCKSrcBlt.dwColorSpaceHighValue = 0;
		ddsd2.dwWidth = bitmap->size.width + (4 - bitmap->size.width % 4);
		ddsd2.dwHeight = mouse->size.height;
		mouse->pitch = ddsd2.dwWidth;
		mouse->surfaceHeight = ddsd2.dwHeight;
		g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd2, &mouse->hardware, NULL);
		ddck.dwColorSpaceLowValue = 0;
		ddck.dwColorSpaceHighValue = 0;
		mouse->hardware->lpVtbl->SetColorKey(mouse->hardware, DDCKEY_SRCBLT, &ddck);
		memset(&ddsd2, 0, sizeof(ddsd2));
		ddsd2.dwSize = sizeof(ddsd2);
		MOUSE_LOCK(mouse->hardware, ddsd2);
		mouse->pixels = ddsd2.lpSurface;
		COPY_PALETTE_ROWS(mouse, bitmap, dst, src, row);
		MOUSE_UNLOCK(mouse->hardware);
	}
	Bitmap_Free(bitmap);
	return mouse;
}

void FreeMousePointer(MousePointer *mouse)
{
	if (!g_CardFlag) {
		if (mouse->software)
			mouse->software->lpVtbl->Release(mouse->software);
	} else if (mouse->hardware) {
		RELEASE(mouse->hardware);
	}
	free(mouse);
}

void UseMousePointer(MousePointer *mouse)
{
	Point pos, old;
	RECT rect, screen;

	if (!mouse)
		return;
	if (DispType != SCREENTYPE_DDRAW && !g_CardFlag)
		return;
	gOkToDraw = 0;
	if (!g_CardFlag)
		while (gMouseDrawing)
			;
	if (gFirstTime) {
		mCenter.x = SCREEN_WIDTH / 2;
		mCenter.y = SCREEN_HEIGHT / 2;
		gMousepos0.x = mCenter.x;
		gMousepos.x = gMousepos0.x;
		gMousepos0.y = mCenter.y;
		gMousepos.y = gMousepos0.y;
		INSTALL_POINTER(mouse);
		RBClip.x = 0;
		RBClip.y = 0;
		gMouseNoDraw = 0;
	}
	old.x = gMousepos0.x - gPointer.hotspot.x;
	old.y = gMousepos0.y - gPointer.hotspot.y;
	RBClip0.x = RBClip.x;
	RBClip0.y = RBClip.y;
	LTClip0.x = LTClip.x;
	LTClip0.y = LTClip.y;
	if (!gFirstTime) {
		CURSOR_RECTS(screen, rect, old, LTClip0, RBClip0);
		if (!g_CardFlag)
			lpDDSPrimary->lpVtbl->Blt(lpDDSPrimary, &screen, ddSpooge[0], &rect, DDBLT_WAIT, NULL);
		INSTALL_POINTER(mouse);
	}
	pos.x = gMousepos.x - gPointer.hotspot.x;
	pos.y = gMousepos.y - gPointer.hotspot.y;
	CLIP_RIGHT_BOTTOM(pos.x, pos.y, SCREEN_WIDTH, SCREEN_HEIGHT);
	CLIP_LEFT_TOP(pos.x, pos.y);
	CURSOR_RECTS(screen, rect, pos, LTClip, RBClip);
	if (!g_CardFlag)
		ddSpooge[0]->lpVtbl->Blt(ddSpooge[0], &rect, lpDDSPrimary, &screen, DDBLT_WAIT, NULL);
	gFirstTime = 0;
	gOkToDraw = 1;
}

void LoadMousePointer(const char *filename)
{
	Bitmap *bitmap = Bitmap_LoadFromBMP(filename);
	int i;
	u16 *dst;
	u8 *src;
	DDSURFACEDESC ddsd;
	DDCOLORKEY ddck;

	gMouseSize.width = bitmap->size.width;
	gMouseSize.height = bitmap->size.height;
	if (!g_CardFlag) {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
		ddsd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
		ddsd.dwWidth = MAX_PTRSIZE;
		ddsd.dwHeight = MAX_PTRSIZE;
		lpDD->lpVtbl->CreateSurface(lpDD, &ddsd, &gPointer.software, NULL);
		ddck.dwColorSpaceHighValue = ddck.dwColorSpaceLowValue = 0;
		gPointer.software->lpVtbl->SetColorKey(gPointer.software, DDCKEY_SRCBLT, &ddck);
		ddsd.dwSize = sizeof(ddsd);
		MOUSE_LOCK(gPointer.software, ddsd);
		gPointer.pixels = ddsd.lpSurface;
		src = bitmap->surface;
		dst = gPointer.pixels;
		for (i = 0; i < gMouseSize.height; i++) {
			memcpy8to16(dst, src, gMouseSize.width);
			dst += MAX_PTRSIZE;
			src += gMouseSize.width;
		}
		MOUSE_UNLOCK(gPointer.software);
	}
	gPointer.hotspot.x = gMouseSize.width >> 1;
	gPointer.hotspot.y = gMouseSize.height >> 1;
	Bitmap_Free(bitmap);
	gOkToDraw = 1;
}

void SetUpSpooge(void)
{
	DDSURFACEDESC ddsd;
	DDSURFACEDESC2 ddsd2;
	int i;

	if (g_CardFlag) {
		for (i = 0; i < NUM_D3DSPOOGES; i++) {
			memset(&ddsd2, 0, sizeof(ddsd2));
			ddsd2.dwSize = sizeof(ddsd2);
			ddsd2.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
			ddsd2.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
			ddsd2.dwWidth = MAX_PTRSIZE;
			ddsd2.dwHeight = MAX_PTRSIZE;
			g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd2, &d3dSpooge[i].surface, NULL);
			d3dSpooge[i].dirty = 0;
		}
	} else {
		INIT_SPOOGE_SURFACE(0, ddsd);
		INIT_SPOOGE_SURFACE(1, ddsd);
		INIT_SPOOGE_SURFACE(2, ddsd);
	}
}

void FreeSpooge(void)
{
	int i;

	if (!g_CardFlag) {
		for (i = 0; i < NUM_SPOOGES; i++)
			if (ddSpooge[i])
				ddSpooge[i]->lpVtbl->Release(ddSpooge[i]);
	} else {
		for (i = 0; i < NUM_D3DSPOOGES; i++) {
			if (d3dSpooge[i].surface) {
				RELEASE(d3dSpooge[i].surface);
			}
		}
	}
}

void Bmp16ToMousePointer(MousePointer *mouse, Bmp16 *bitmap)
{
	DDSURFACEDESC ddsd;
	DDSURFACEDESC2 ddsd2;
	int i;
	u16 *dst, *src;

	if (!mouse)
		return;
	if (!g_CardFlag) {
		ddsd.dwSize = sizeof(ddsd);
		MOUSE_LOCK(mouse->software, ddsd);
		COPY_POINTER_ROWS(mouse, bitmap, src, dst, i);
		MOUSE_UNLOCK(mouse->software);
	} else {
		ddsd2.dwSize = sizeof(ddsd2);
		MOUSE_LOCK(mouse->hardware, ddsd2);
		COPY_POINTER_ROWS(mouse, bitmap, src, dst, i);
		MOUSE_UNLOCK(mouse->hardware);
	}
}
