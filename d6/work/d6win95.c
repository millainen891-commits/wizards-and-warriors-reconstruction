#include <windows.h>
#include "d6glob.h"
#include "frate.h"
#include "globals.h"
#include "mp3play.h"
#include "playsam.h"
#include "wclock.h"
#include "d6win95.h"

int g_iScreenCaps = 0;

void CheckW95MsgOnly(void)
{
	MSG msg;

	while (PeekMessage(&msg, 0, 0, 0, 0)) {
		if (!GetMessage(&msg, 0, 0, 0)) {
			gErrFlag = msg.wParam;
			gEndDeep6 = 1;
		} else {
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}
	}
}

void CheckW95Msg(void)
{
	do {
		time_throttle = GetFrameRate_ms() / 45.0;
		CheckW95MsgOnly();
		if (gMusicFlag && gMusicStarted) {
			MP3Play_Handle();
			CheckMP3Music();
		}
		if (gMultiPlayer)
			Network_Receive();
		if ((!gMultiPlayer || gController) && gPCStatusFlag == 1)
			UpdateWorldClock(g_frameMS);
	} while (gWaitNetController);
}
