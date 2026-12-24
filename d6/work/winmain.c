#include <windows.h>
#include <mmsystem.h>
#include <ole2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "netmsg.h"
#include "gamestat.h"
#include "rgb16.h"
#include "screen.h"
#include "audioc.h"
#include "bspfile.h"
#include "cardctrl.h"
#include "cardlite.h"
#include "cardutil.h"
#include "config.h"
#include "conlex.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "deep6.h"
#include "globals.h"
#include "logfile.h"
#include "menu.h"
#include "mousetim.h"
#include "msgreq.h"
#include "sfxcache.h"
#include "trig.h"
#include "winmain.h"

#define MAX_CMDLINEARGS (32)
#define MAX_LIGHTVALUE (16)
#define DEF_WORLDSTARTTIME (600)

#define WM_MOVEMOUSE (WM_USER + 20)

extern HWND gHWnd;

HINSTANCE g_hInstance;
extern int Audio__Init(HWND);
extern int InitInstance(HINSTANCE, int);

u8 InitSystem(void)
{
	int status;
	Size size;

	LogFile("InitSystem(): Begin");
	CoInitialize(NULL);
	D6ClearAlloc();
	BuildTrigTables();
	SetGameMouseParams();
	if (!DI_Init())
		return 0;
	if (!DI_InitKeyboard())
		return 0;
	if (gVideoMode)
		if (!DI_InitMouse())
			return 0;
	Init_Bindings();
	ConLex_Process("exec default.kbd", 0);
	ConLex_Process("exec autoexec.kbd", 0);
	size.width = SCREEN_WIDTH;
	size.height = SCREEN_HEIGHT;
	Screen_Open(size, gVideoMode);
	LogFile("Screen_Open(): Done");
	SetUpMouseTimer();
	LogFile("SetupMouseTimer(): Done");
	gCDFailure = 0;
	status = Audio__Init(gHWnd);
	if (status < 0)
		gCDFailure = status;
	SFXCache_Create();
	if (g_CardFlag) {
		Card_Initialize();
		LogFile("Card_Initialize(): Done");
	}
	return 1;
}

void DoneSystem(void)
{
	LogFile("DoneSystem(): Begin");
	SFXCache_Free();
	LogFile("SFXCache(): Done");
	Audio__Fini();
	LogFile("Audio(): Done");
	Screen_Close();
	LogFile("Screen_Close(): Done");
	DI_Kill();
	LogFile("DirectInput Kill(): Done");
	RestoreSystemMouseParams();
	LogFile("RestoreMouse(): Done");
	CoUninitialize();
	LogFile("CoUninitialize(): Done");
}

void D6Err(const char *text)
{
	if (gScreenInUse) {
		D6DebugMessage(text, 0, 0x74);
		Screen_Update();
		WaitForReturn();
	} else {
		sprintf(zStr, "D6Err Fatal: %s", text);
		LogFile(zStr);
	}
	gGameState = GS_EXIT;
	gEndDeep6 = 1;
	exit(0);
}

void ParseCommandLine(const char *command)
{
	char buffer[256], *args[MAX_CMDLINEARGS];
	int begin, end, argc, finished, i;
	long v;

	strcpy(buffer, command);
	begin = 0;
	argc = 0;
	finished = 0;
	while (buffer[begin]) {
		end = begin;
		while (buffer[end] != ' ' && buffer[end]) {
			if (buffer[end] >= 'a' && buffer[end] <= 'z')
				buffer[end] -= 'a' - 'A';
			end++;
		}
		if (!buffer[end])
			finished = 1;
		if (end > begin) {
			args[argc++] = &buffer[begin];
			buffer[end] = 0;
			if (argc >= MAX_CMDLINEARGS) {
				D6Err("DEEP6: Too Many Command Line Args!");
				return;
			}
		}
		begin = end;
		if (!finished)
			begin++;
	}

	gNoTalkFlag = 0;
	gVideoMode = SCREENTYPE_DDRAW;
	gRGBBitsType = RGB_565;
	gRGBGDI = RGB_565;
	gServer = 0;
	gClient = 0;
	gMultiPlayer = 0;
	gController = 0;
	controllerIDidx = 0;
	gSpokeStart = 0;
	gNoSoftwareCache = 0;
	gNoMIPMapping = 0;
	gMouseConfigType = 0;
	gExpressLoadFlag = 0;
	gQuietFlag = 0;
	gWorldStartTime = DEF_WORLDSTARTTIME;
	gExpressLoadFile[0] = 0;
	gSafeMode = SAFEMODE_PCGUARD;

	for (i = 0; i < argc; i++) {
		if (*args[i] != '-')
			continue;
		if (!strncmp(args[i] + 1, "GDI", 3))
			gVideoMode = SCREENTYPE_GDI;
		else if (!strncmp(args[i] + 1, "DD", 2))
			gVideoMode = SCREENTYPE_DDRAW;
		else if (!strncmp(args[i] + 1, "D3D", 3)) {
			bForceDriver = 1;
			iForceDriverNum = 1;
		} else if (!strncmp(args[i] + 1, "SOFT", 3)) {
			bForceDriver = 1;
			iForceDriverNum = 0;
		} else if (!strncmp(args[i] + 1, "QS", 2))
			gQuietFlag |= QUIET_SOUND;
		else if (!strncmp(args[i] + 1, "QM", 2))
			gQuietFlag |= QUIET_MUSIC;
		else if (!strncmp(args[i] + 1, "Q", 1))
			gQuietFlag |= QUIET_SOUND | QUIET_MUSIC;
		else if (!strncmp(args[i] + 1, "555", 3))
			gRGBGDI = gRGBBitsType = RGB_555;
		else if (!strncmp(args[i] + 1, "XAMB", 4))
			gAmbientSounds = 0;
		else if (!strncmp(args[i] + 1, "LIGHT=", 6)) {
			v = atol(args[i] + 7);
			if (v < 0)
				v = 0;
			else if (v > MAX_LIGHTVALUE)
				v = MAX_LIGHTVALUE;
			gFuckLightValue = v;
			gNEWRGBCalculateFlag = 1;
		} else if (!strncmp(args[i] + 1, "XTALK", 5))
			gNoTalkFlag = 1;
	}
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR command, int show)
{
	LogFile_Init();
	LogFile("WinMain(): Begin");
	gGamePLoc = PLOC_TOWN;
	gSpokeStart = 0;
	gFuckLightValue = 0;
	gNEWRGBCalculateFlag = 0;
	gDaveLetMeIn = 0;
	gNoLoadFOL = 0;
	gQuietFlag = 0;
	gNoTalkFlag = 0;
	gNoHighDetail = 0;
	gNoSoftwareCache = 0;
	gNoMIPMapping = 0;
	gMouseConfigType = 0;
	gExpressLoadFlag = 0;
	gWorldStartTime = DEF_WORLDSTARTTIME;
	gSafeMode = SAFEMODE_PCGUARD;
	gExpressLoadFile[0] = 0;
	gCommandLine = command;
	ParseCommandLine(command);
	if (!InitInstance(instance, show))
		return 0;
	gErrFlag = 0;
	gKeyBuffer = 0;
	gEndDeep6 = 0;
	PlayDeep6();
	DoneSystem();
	LogFile("DoneSystem(): Done");
	DestroyWindow(gHWnd);
	return gErrFlag;
}

LRESULT CALLBACK WndProc(HWND window, UINT msg, WPARAM wparam, LPARAM lparam)
{
	switch (msg) {
	case WM_CREATE:
		gHWnd = window;
		LogFile("WndProc(): Got gHWnd");
		if (gVideoMode) {
			ShowCursor(0);
			PostMessage(window, WM_MOVEMOUSE, 0, 0);
		}
		break;
	case WM_DESTROY:
		PostQuitMessage(0);
		LogFile("WndProc(): WINDOW DESTROY");
		break;
	case WM_DEVICECHANGE:
	case WM_MOVEMOUSE:
		if (gVideoMode)
			mouse_event(MOUSEEVENTF_MOVE, 1, 1, 0, 0);
		break;
	case WM_SETCURSOR:
		if (gVideoMode)
			return 1;
		return DefWindowProc(window, msg, wparam, lparam);
	case WM_KEYDOWN:
		if (gKeyBuffer)
			ProcessKeyStroke(wparam);
		break;
	case WM_MOUSEMOVE:
		if (gVideoMode == SCREENTYPE_GDI) {
			gMousepos.x = LOWORD(lparam);
			gMousepos.y = HIWORD(lparam);
		}
		break;
	case MM_MCINOTIFY:
		break;
	default:
		return DefWindowProc(window, msg, wparam, lparam);
	}
	return 0;
}

int InitInstance(HINSTANCE instance, int show)
{
	WNDCLASS c;
	HWND window;
	DWORD deadline;

	gHWnd = 0;
	if (!CC_CheckForD3D()) {
		bForceDriver = 1;
		iForceDriverNum = 0;
	}
	ConfigGamma_Load();
	LogFile("ConfigGamma_Load(): Done");
	LogFile("Direct3D is %s", g_CardFlag ? "ON" : "OFF");
	c.style = 0;
	c.lpfnWndProc = WndProc;
	c.cbClsExtra = 0;
	c.cbWndExtra = 0;
	c.hInstance = instance;
	c.hIcon = LoadIcon(instance, IDI_APPLICATION);
	if (gVideoMode)
		c.hCursor = NULL;
	else
		c.hCursor = LoadCursor(NULL, IDC_ARROW);
	c.hbrBackground = GetStockObject(BLACK_BRUSH);
	c.lpszMenuName = NULL;
	c.lpszClassName = "Deep6";
	RegisterClass(&c);
	window = CreateWindow("Deep6", "Deep6", WS_POPUP, CW_USEDEFAULT, CW_USEDEFAULT,
	    g_CardWidth, g_CardHeight, NULL, NULL, instance, NULL);
	g_hInstance = instance;
	if (!window)
		return 0;
	ShowWindow(window, show);
	UpdateWindow(window);
	LogFile("CreateWindow(): Done");
	LogFile("Waiting For: gHWnd");
	deadline = timeGetTime() + 15000;
	while (!gHWnd && timeGetTime() < deadline)
		;
	sprintf(zStr, "Have gHWnd = %d", (int)gHWnd);
	LogFile(zStr);
	if (gVideoMode)
		ShowCursor(0);
	InitSystem();
	LogFile("InitSystem(): Done");
	return 1;
}
