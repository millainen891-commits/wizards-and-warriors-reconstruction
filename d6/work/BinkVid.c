#include <stddef.h>
#include <string.h>
#include <bink.h>
#include <dinput.h>
#include "rgb16.h"
#include "screen.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "d6iosys.h"
#include "d6win95.h"
#include "globals.h"
#include "menu.h"
#include "mousetim.h"
#include "mpconn.h"
#include "binkvid.h"

extern LPDIRECTDRAWSURFACE lpDDSPrimary;

static HBINK hBinkVid = NULL;
static int iSurfType = 0;

void BinkVid_Init(void)
{
	BinkSoundUseDirectSound(NULL);
	iSurfType = gRGBBitsType == RGB_565 ? BINKSURFACE565 : BINKSURFACE555;
}

static int NextBinkFrame(void *pixels, int pitch, int height, int x, int y)
{
	DDSURFACEDESC2 ddsd2;
	DDSURFACEDESC ddsd;

	BinkDoFrame(hBinkVid);
	if (g_CardFlag) {
		memset(&ddsd2, 0, sizeof(ddsd2));
		ddsd2.dwSize = sizeof(ddsd2);
		if (!g_DDapi.lpFrontBuffer->lpVtbl->Lock(g_DDapi.lpFrontBuffer, NULL, &ddsd2, DDLOCK_WAIT, NULL)) {
			BinkCopyToBuffer(hBinkVid, ddsd2.lpSurface, ddsd2.lPitch, height, x, y, iSurfType);
			g_DDapi.lpFrontBuffer->lpVtbl->Unlock(g_DDapi.lpFrontBuffer, NULL);
		}
	} else {
		memset(&ddsd, 0, sizeof(ddsd));
		ddsd.dwSize = sizeof(ddsd);
		if (!lpDDSPrimary->lpVtbl->Lock(lpDDSPrimary, NULL, &ddsd, DDLOCK_WAIT, NULL)) {
			BinkCopyToBuffer(hBinkVid, ddsd.lpSurface, ddsd.lPitch, height, x, y, iSurfType);
			lpDDSPrimary->lpVtbl->Unlock(lpDDSPrimary, NULL);
		}
	}
	if (hBinkVid->FrameNum == hBinkVid->Frames)
		return 0;
	BinkNextFrame(hBinkVid);
	return 1;
}

int BinkVid_Play(const char *name, void *pixels, int pitch, int height, int x, int y, int track)
{
	if (gScreenType == SCREENTYPE_GDI)
		return 1;
	gCleanMouse = 0;
	ClearKeyStates();
	ClearMouseButtons();
	Card_SetTimerThread(CARDTIMER_STOP);
	if (g_CardFlag) {
		if (!Card_SetForMovie())
			return 0;
		iSurfType = BinkDDSurfaceType(g_DDapi.lpFrontBuffer);
		g_PCSnapPTR = NULL;
	} else {
		Screen_SetForMovie();
		iSurfType = BinkDDSurfaceType(lpDDSPrimary);
	}
	BinkSetSoundTrack(track);
	hBinkVid = BinkOpen(name, BINKSNDTRACK);
	if (!hBinkVid)
		return 0;
	for (;;) {
		CheckW95Msg();
		DI_FillKeyboardBuffer();
		if (IO_KeyDown(DIK_ESCAPE) & 1)
			break;
		if (!BinkWait(hBinkVid) && !NextBinkFrame(pixels, pitch, MOVIE_HEIGHT, x, y))
			break;
	}
	BinkClose(hBinkVid);
	hBinkVid = NULL;
	if (g_CardFlag) {
		if (!Card_SetForGame())
			return 0;
	} else {
		Screen_SetForGame();
	}
	gCleanMouse = 1;
	ClearKeyStates();
	ClearMouseButtons();
	while (GetAsyncKeyState(VK_ESCAPE))
		;
	Card_SetTimerThread(CARDTIMER_START);
	return 1;
}
