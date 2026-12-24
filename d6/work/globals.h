#ifndef WW_GLOBALS_H
#define WW_GLOBALS_H

#include "d6types.h"
#include "network.h"

extern u8 gVideoMode;
extern u8 gServer;
extern u8 gClient;
extern u8 gMultiPlayer;
extern u8 gController;
extern int gDaveLetMeIn;
extern int gNoLoadFOL;
extern int gQuietFlag;
extern int gCDFailure;
extern int gNoTalkFlag;
extern int gNoSoftwareCache;
extern int gNoHighDetail;
extern int gNoMIPMapping;
extern int gMouseConfigType;
extern int gMDLTextureDetail;
extern int gExpressLoadFlag;
extern int gEndDeep6;
extern int gErrFlag;
extern int gPlayerWaitFlag[MAX_PLAYERS];
extern char gLocalName[MAX_PLAYERNAME];
extern char gPlayerName[MAX_PLAYERS][MAX_PLAYERNAME];
extern int gPlayerLoc[MAX_PLAYERS];
extern int gPlayerIds[MAX_PLAYERS];
extern int controllerIDidx;
extern int gWaitConFlag;
extern int gNewInfoReady;
extern int gWaitNetController;
extern int gGamePLoc;
extern int gLocalPlayer;
extern char gExpressLoadFile[80];
extern char *gCommandLine;
extern int gKeyBuffer;
extern int gGameState;
extern int gSpokeStart;
extern int gRGBBitsType;
extern int gTLSwitch;
extern int gRGBGDI;
extern u8 gUnderwater;
extern u8 gScreenUnderwater;
extern int g_cacheactive;

#endif
