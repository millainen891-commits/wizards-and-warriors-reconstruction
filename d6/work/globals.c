#include <windows.h>
#include "gamestat.h"
#include "rgb16.h"
#include "screen.h"
#include "mpconn.h"
#include "globals.h"

int gPlayerWaitFlag[MAX_PLAYERS];
char gLocalName[MAX_PLAYERNAME];
char gPlayerName[MAX_PLAYERS][MAX_PLAYERNAME];
int gPlayerLoc[MAX_PLAYERS];
int gPlayerIds[MAX_PLAYERS];
int controllerIDidx;
int gWaitConFlag;
int gNewInfoReady;
int gWaitNetController;
int gGamePLoc;
int gLocalPlayer;

HWND gHWnd = 0;
u8 gVideoMode = SCREENTYPE_DDRAW;
u8 gServer = 0;
u8 gClient = 0;
u8 gMultiPlayer = 0;
u8 gController = 0;
int gDaveLetMeIn = 0;
int gNoLoadFOL = 0;
int gQuietFlag = 0;
int gCDFailure = 0;
int gNoTalkFlag = 0;
int gNoSoftwareCache = 0;
int gNoHighDetail = 0;
int gNoMIPMapping = 0;
int gMouseConfigType = 0;
int gMDLTextureDetail = 0;
int gExpressLoadFlag = 0;
int gEndDeep6 = 0;
int gErrFlag = 0;
int gKeyBuffer = 0;
int gGameState = GS_MAIN;
int gSpokeStart = 0;
int gRGBBitsType = RGB_565;
int gTLSwitch = 0;
int gRGBGDI = RGB_565;
u8 gUnderwater = 0;
u8 gScreenUnderwater = 0;
int g_cacheactive = 0;

char gExpressLoadFile[80];
char *gCommandLine;
