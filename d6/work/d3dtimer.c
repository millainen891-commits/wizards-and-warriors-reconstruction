#include <windows.h>
#include <mmsystem.h>
#include <stddef.h>
#include "bsp.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "logfile.h"
#include "d3dtimer.h"

int g_bTimerFailed = 0;
int g_bTimerTryRestart = 0;
int g_bTimerCanRestart = 0;
static UINT s_Timer_iId = 0;
static int s_bCallbackActive = 0;
static DWORD s_dwTimerState = 0;
static volatile int s_bTimerChange = 0;
static volatile DWORD s_dwTimerChangeVal = 0;
static int s_bFirstTime = 1;
extern HRESULT Card_EndScene(void);
extern HRESULT Card_BackBufferToFrontBuffer(void);

static void D3DTimer_InitScene(void)
{
	RenderContext *context = g_DDapi.context;

	Card_StateDefaults();
	if (!g_CardSceneActive) {
		context->lpD3DDevice->lpVtbl->BeginScene(context->lpD3DDevice);
		if (g_CardOrderFlag < 0)
			Card_UpdateRects();
		Card_PurgeCardRects();
		g_CardSceneActive = 1;
	}
}

static void D3DTimer_CompleteScene(void)
{
	if (g_CardSceneActive) {
		BSP_D3DWaterDraw();
		Card_TWaterDraw();
		Card_EndScene();
		if (g_CardOrderFlag >= 0)
			Card_UpdateRects();
		Card_UpdateOverlays();
		Card_BlitSnapshot(g_PCSnapPTR);
		Card_PurgeCardRects();
		if (g_CardDupBackBuffer) {
			Card_BackBufferToFrontBuffer();
			g_CardDupBackBuffer = 0;
		}
		Card_RenderScene();
		g_CardSceneActive = 0;
	}
}

static void CALLBACK D3DTimer_Callback(UINT timer, UINT message, DWORD user, DWORD dw1, DWORD dw2)
{
	if (s_bFirstTime) {
		LogFile("D3DTimer_Callback(): FIRSTTIME");
		s_bFirstTime = 0;
	}
	if (s_bCallbackActive)
		return;
	s_bCallbackActive = 1;
	if (s_dwTimerState == 1) {
		D3DTimer_InitScene();
		D3DTimer_CompleteScene();
	}
	if (s_bTimerChange) {
		if (s_dwTimerChangeVal != s_dwTimerState)
			s_dwTimerState = s_dwTimerChangeVal;
		s_bTimerChange = 0;
	}
	s_bCallbackActive = 0;
}

int D3DTimer_Verify(void)
{
	DWORD deadline;

	if (!g_CardFlag)
		return 0;
	if (!s_Timer_iId)
		return 0;
	s_dwTimerChangeVal = 0;
	s_bTimerChange = 1;
	deadline = timeGetTime() + 5000;
	while (s_bTimerChange) {
		if (timeGetTime() > deadline)
			return 0;
	}
	return 1;
}

void D3DTimer_SetState(DWORD state)
{
	if (!g_CardFlag)
		return;
	if (!s_Timer_iId)
		return;
	s_dwTimerChangeVal = state;
	s_bTimerChange = 1;
	while (s_bTimerChange)
		;
}

DWORD D3DTimer_GetState(void)
{
	if (!g_CardFlag)
		return 0;
	if (!s_Timer_iId)
		return 0;
	return s_dwTimerState;
}

#define FORCED_DELAY() do { \
	DWORD deadline; \
	LogFile("ForcedDelay(): Begin"); \
	deadline = timeGetTime() + 100; \
	while (timeGetTime() < deadline) { } \
	LogFile("ForcedDelay(): Done"); \
} while (0)

int D3DTimer_Create(void)
{
	TIMECAPS caps;
	MSG message;
	UINT delay, resolution;

	LogFile("D3DTimer_Create(): Begin");
	if (!g_CardFlag)
		return 1;
	g_bTimerFailed = 0;
	s_Timer_iId = 0;
	s_bTimerChange = 0;
	s_bCallbackActive = 0;
	s_dwTimerState = 0;
	if (timeGetDevCaps(&caps, sizeof caps)) {
		LogFile("timeGetDevCaps(): FAIL");
		return 0;
	}
	delay = min(caps.wPeriodMax, 24);
	resolution = caps.wPeriodMin;
	LogFile("uDelay=%d   uResolution=%d", delay, resolution);
	s_Timer_iId = timeSetEvent(delay, resolution, D3DTimer_Callback, 0, TIME_PERIODIC);
	if (!s_Timer_iId) {
		LogFile("D3DTimer_Create(): FAIL");
		return 0;
	}
	LogFile("timeSetEvent(): Done");
	FORCED_DELAY();
	while (PeekMessage(&message, NULL, 0, 0, PM_NOREMOVE)) {
		if (GetMessage(&message, NULL, 0, 0)) {
			TranslateMessage(&message);
			DispatchMessage(&message);
		}
	}
	LogFile("Windows messaging loop: Done");
	FORCED_DELAY();
	LogFile("s_Timer_iId = %d", s_Timer_iId);
	LogFile("D3DTimer_Verify(): Begin");
	if (D3DTimer_Verify()) {
		LogFile("D3DTimer_Verify(): Done");
		return 1;
	}
	LogFile("D3DTimer_Verify(): FAIL");
	if (!timeKillEvent(s_Timer_iId)) {
		s_Timer_iId = 0;
		g_bTimerFailed = 1;
	}
	return 0;
}

int D3DTimer_Destroy(void)
{
	LogFile("D3DTimer_Destroy(): Begin");
	if (!g_CardFlag)
		return 1;
	D3DTimer_SetState(0);
	if (timeKillEvent(s_Timer_iId)) {
		LogFile("D3DTimer_Destroy(): FAIL");
		return 0;
	}
	s_Timer_iId = 0;
	return 1;
}
