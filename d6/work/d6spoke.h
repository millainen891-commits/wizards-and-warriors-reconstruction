#ifndef WW_D6SPOKE_H
#define WW_D6SPOKE_H

#include "d6const.h"
#include "d6types.h"
#include "bitmap.h"
#include "spoke.h"

#define MAX_DRAWLIST (16)
#define MAX_CAMPITCH (290)

#define SKYTYPE_NONE (-1)
#define SKYTYPE_OUTDOOR (0)
#define SKYTYPE_BSP (1)
#define SKYTYPE_WATER (2)

#define DAYLIGHT (198)

#define AMB_DAWN (0)
#define AMB_MORNING (1)
#define AMB_DAY (2)
#define AMB_SUNSET (3)
#define AMB_DUSK (4)
#define AMB_NIGHT (5)

#define TORCH_LIGHT (1000)

#define SPECPTR_NONE (0)
#define SPECPTR_POINT (1)
#define SPECPTR_TARGET (2)
#define SPECPTR_FREEZE (3)

#define PTRTYPE_TARGET (0)
#define PTRTYPE_BLUETARGET (1)
#define PTRTYPE_NOTARGET (2)
#define PTRTYPE_NOBLUETARGET (3)

#define LEXI_X (10)
#define LEXI_Y (336)
#define LEXI_W (80)
#define LEXI_H (86)
#define LEXI_ROWS (8)

#define PCNEXT_X (12)
#define PCNEXT_Y (176)
#define PCNEXT_DX (52)

#define MOVEARROW_X (466)
#define MOVEARROW_Y (328)
#define MOVEARROW_SIZE (17)
#define MOVESLIDER_RANGE (36)

#define NAMETAG_X0 (108)
#define NAMETAG_X1 (532)
#define ROSTERTAG_X0 (542)
#define ROSTERTAG_X1 (638)

#define TRAPBAR_WIDTH (103)

void SetDefaultSpecOpMode(int owner);
void AdvanceSpellMemory(int owner, int direction);
void ScrollShopOption(int owner, int delta);
void InitShopOption(int owner);
void ReturnToTown(int reason);
void PCFlyMode(int owner, int quiet);
void SetActionCursor(int owner);
int SetDialogSkull(int owner, int slot);
void SetBallGlow(int owner);
void InitPCAOPNextOrder(int owner);
int SelectNewPC(int old, int owner);
int PCPrevButton(int owner);
int PCNextButton(int owner);
int PlotScrollName(char *name, int y, int font);
void DrawShadedItemIcon(int icon, int y);
void UpdateReadyData(int owner);
void Deep6Spoke(const char *filename, int restore);
void Card_InitLightFade(void);
extern int gLexiButtI;
extern int gLexiButtN;
extern char gTagStr[80];
extern int gLexiRefresh;
extern int gLexiClear;
extern int gLexiHiLite;

extern int gSkullButtN;
extern int gSkullButtI;
extern i16 gBallGlow[HOTKEY_NUMOF];
extern i16 gBallGlowON[HOTKEY_NUMOF];
extern int gSpokeEntryNum;
extern int gEventMovieFlag;
extern int gSpecialPointer;
extern int gRefreshScreen;
extern int gDrawMain;
extern int gDragFlag;
extern int gPCCombatID[MAX_PC];
extern int gPCNextOrder[MAX_PC];
extern int gPCStealSlot[MAX_PC];
extern int gPCStealData[MAX_PC];
extern int gPCStealTime[MAX_PC];
extern int gBannerLeader[MAX_PC];
extern int gJewelFlag[MAX_PC];
extern int hotkeyMODE;
extern int g_WorldWinSize;
extern int maxDialogScroll[3];
extern int gAmbientSounds;
extern int gViewDist;

extern int gSkyType;
extern int gSkyColor;
extern int gSkyColorPerc;
extern int gD6StarHorizonClip;
extern int gD6TreeHorizonTop;
extern Bmp16 *sunMap;
extern Bmp16 *moonMap[4];
extern void *gSkyOrigPalette;
extern Bitmap *gTreeDrop;
extern Bmp2K *gSkyDrop;
extern Bitmap *gTreeDropTop;
extern Bitmap *sunAlpha;
extern float gLightFullOff;
extern float gLightFadeOff;

void ClearTarget(void);
void StopAllPCActions(void);
void SetPCReadyMode(int owner, int mode, int data, int target);
void AssignPartyFollow(int selected);
void AssignBannerFollowLeader(int banner);
void InitSpoke(void);
void CheckPCNEXTFields(void);
void UpdatePCPREVNEXT(int button, int x, int y, int state);
int SetPCNEXTButtons(int slot);
void ClearPCLexiReq(int owner, int all);
void DrawPCScroll(void);
void LexiRefresh(void);
void AssignPartyCamera(int player);
void GetMonsterRamping(void);
void MaxMoveJumpClock(int owner, int flag);
int SpiritEyeStatus(int owner);
void D6PCStatusProcessSpoke(Camera *camera, int owner);
void D6StatusUpdateWorldView(void);
void ProcessLoopCycle(int tick, int refresh);
void ProcessPCStatusLoopCycle(int tick, int refresh);

#endif
