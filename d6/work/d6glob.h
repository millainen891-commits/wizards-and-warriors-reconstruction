#ifndef WW_D6GLOB_H
#define WW_D6GLOB_H

#include "d6types.h"
#include "audio.h"
#include "bitmap.h"
#include "canvas.h"
#include "d6pc.h"
#include "filepath.h"
#include "font.h"
#include "item.h"
#include "mathlib.h"
#include "monster.h"
#include "mouse.h"
#include "network.h"
#include "npc.h"
#include "textmsg.h"
#include "d6const.h"

extern short gFontRemapColor[22];
extern int gMonsterSpawnFreq;
extern int gMonsterDifficulty;
extern int gHelpCursors;
extern int gHelpLabels;
extern int gMyClipT;
extern int gMyClipR;
extern int gMyClipL;
extern int gMyClipB;
extern Canvas *fontCanvas;
extern int nMouseFields;
extern Font *gFont[NUM_FONTS];
extern int gDebugFlag;
extern int gWipeX;
extern int gWipeY;
extern char gSaveName[80];
extern short nMFx0[MAX_MOUSEFIELDS];
extern short nMFy0[MAX_MOUSEFIELDS];
extern char gFilePath[NUM_PATHS][MAX_PATHNAME];
extern int gTargetBufferDelay;
extern int gGammaControl;
extern Bmp16 *gMainLeft;
extern int gTerrainMouseY;
extern int gTerrainMouseX;
extern Bmp16 *gMainBott;
extern int gTerrainBSPONLY;
extern Bmp16 *gMainTTop;
extern Bmp16 *gNotReady;
extern int gTerrainBSPNUM;
extern unsigned short *gTerrainZBufAdr;
extern Bmp16 *gMainRost;
extern int gMoveArrowStatus[NUM_MOVEARROWS];
extern Bmp16 *gMoveArrow[MOVEARROWPIC_NUMOF];
extern int buttY[MAX_MOUSEFIELDS];
extern int buttX[MAX_MOUSEFIELDS];
extern Bmp16 *gPcstIcon[PCSTICON_NUMOF][NUM_BALLSTATES];
extern char *buttText[MAX_MOUSEFIELDS];
extern short nMFx1[MAX_MOUSEFIELDS];
extern short nMFy1[MAX_MOUSEFIELDS];
extern int buttVal[MAX_MOUSEFIELDS];
extern Bmp16 *gBallIcon[BALLICON_NUMOF][NUM_BALLSTATES];
extern Bmp16 *gStatBall[STATBALL_NUMOF][NUM_BALLSTATES];
extern int gFadeView;
extern int gSoundVolumeControl[NUM_VOLUMES];
extern int gWorldStartTime;
extern int gMoveArrowFlag;
extern Bitmap *gButtTAB;
extern Bmp16 *gMenuBack;
extern u32 gOpWheel;
extern int gWorldViewSize;
extern u32 gModel;
extern Camera *gCamera;
extern u32 gEqCheck;
extern Bitmap *gLeatherBack;
extern int gWorldView_x;
extern int gWorldView_y;
extern Terrain *gTerrain;
extern int gWorldView_w;
extern int gWorldView_h;
extern Camera *EFX_Camera;
extern Bmp16 *gIconButt[2];
extern Bmp16 *gButtLO[2];
extern Bitmap *gArrwIcon[2];
extern Bitmap *gButtOP[2];
extern Bmp16 *gScrollButt[SCROLLBUTT_NUMOF];
extern Bmp16 *gSqButt[2];
extern Bitmap *gButtSEL[2];
extern Bmp16 *gPCNextButt[PCNEXTBUTT_NUMOF];
extern int gMoveArrowY;
extern int gMoveArrowButtI;
extern short gPCPortNum[MAX_PC];
extern u32 gOpenBook;
extern Bmp16 *gInv7Slot;
extern Bmp16 *gInvReqBack;
extern u32 gPCOverride;
extern int gLocalAckno;
extern short gLPCPortNum[MAX_PC];
extern u32 gSpellBook;
extern int gSRQInit;
extern u32 gNpcTBack;
extern vec3_t gMoveRVec;
extern vec3_t gMoveTVec;
extern Bmp16 *gLexiSkull;
extern Bmp16 *gMsgReqBack;
extern int gWorldViewStatus;
extern int gLocalAcknoData;
extern Bmp16 *gMsgReqIns;
extern Bmp16 *gLPCPortPic[MAX_PC];
extern Bmp16 *gPCPortPic[MAX_PC];
extern Bmp16 *gMsgButt[MSGBUTT_NUMOF][NUM_BUTTSTATES];
extern int SegHoldStatus[MAX_PLAYERS];
extern int gMoveArrowButtN;
extern int gResetSkyFlag;
extern int gBspLevelNum;
extern int gResetRotationFlag;
extern int gUPDFreq;
extern int gOpButtN;
extern int gOpButtI;
extern int UserPhaseClock;
extern int gOpIdx;
extern int gNetUPDMonFreq;
extern int gNetUPDMonTime;
extern int gUPDTime;
extern float UserPhaseMult;

#define PHASE_SCALE (UserPhaseMult / 10000)

extern int gOpVal[8];
extern char *gOpStr[8];
extern int gPCStatusFlag;
extern int gPCDeleteFlag;
extern int gMusicFlag;
extern int gTownNumber;
extern int gSpokeNumber;
extern int gSegLoadSeg;
extern int gSegLoadBsp;
extern int gSegLoadSwitch;
extern int gSegLoadStatus;
extern int gSegLoadBounds;
extern int gAutoJumpClock;
extern u8 gPCRamping;
extern u8 gMonstersRamping;
extern u8 gRetainMonsterRamping;
extern int scrollidx;
extern int scribeheight;
extern int scribeidx;
extern int sctextxdx;
extern int scribexdx;
extern int gMsgDelay;
extern int sctextidx;
extern int sctextFlag;
extern u8 sctextColor[NUM_SCRIBELINES];
extern int numActiveNpc;
extern int sctextheight;
extern u8 scribeColor[NUM_SCRIBELINES];
extern char scrollMsg[3072];
extern int gPCExpAcc[MAX_PC];
extern int gPCLatchProp[MAX_PC];
extern int gPCReadyTarg[MAX_PC];
extern int ActiveNpc[MAX_ACTIVENPC];
extern int gPCReadyMode[MAX_PC];
extern char scribeMsg[NUM_SCRIBELINES][MAX_TEXTLINE];
extern char sctextMsg[NUM_SCRIBELINES][MAX_TEXTLINE];
extern int gPCReadyData[MAX_PC];
extern int gPlayerReview[MAX_PLAYERS];
extern int gActionLock[MAX_PC];
extern int gPlayerPCAop[MAX_PLAYERS];
extern int gPCKeepSpell[MAX_PC];
extern int gNumItemIcons;
extern int gNumDragIcons;
extern int gNumItems;
extern int gPCInspectBits[MAX_PC];
extern int PCFireFlag[MAX_PC];
extern int gPCVampireBoon[MAX_PC];
extern Bmp16 *gItemIcon[300];
extern Bmp16 *gDragIcon[50];
extern int gPCSpecOpMode[MAX_PC];
extern int PCFireTime[MAX_PC];
extern int PCPoolTime[MAX_PC];
extern u32 gPCSpellMemory[MAX_PC][MAX_SPELLMEMORY];
extern int gPCTorchLight[MAX_PC];
extern Bmp16 *gI99Icon[300];
extern ReplyRec PCReply[MAX_PC];
extern int gPCInspectTrap[MAX_PC];
extern int gPCTorchBrite[MAX_PC];

#define TORCH_BRITE (3000)

extern int PCPoolFlag[MAX_PC];
extern int gPCInspectID[MAX_PC];
extern int gPCSpellLight[MAX_PC];
extern int PCFollow[MAX_PC];
extern LexiconRec PCLexicon[MAX_PC];
extern ItemRec Item[MAX_ITEMS];
extern int gPCDisarmLock[MAX_PC];
extern int gSafeMode;
extern int Entry_Y;
extern int Entry_X;
extern int Entry_Z;
extern int gCamMan;
extern int gLocalButtN;
extern int gLocalButtI;
extern int gLocalN;
extern int gConPC;
extern int Entry_Dir;
extern int gPCaop;
extern int TACSelect;
extern int gPartyButtI;
extern int gPartyButtN;
extern int gPartyN;
extern int gPCidx;
extern int gPCSpiritEye[MAX_PC];
extern int gPCSpellBrite[MAX_PC];
extern int gLocalS[MAX_PC];
extern int gPortalHRet[MAX_PC];
extern int gLocalI[MAX_PC];
extern PC lpc[MAX_PC];
extern int gPortalFlag[16];
extern vec3_t gPortalHome[MAX_PC];
extern int gPartyI[MAX_PC];
extern vec3_t gPortalBase[16];
extern PC pc[MAX_PC];
extern Monster gMonster[MAX_MONSTER];
extern char zStr[256];
extern int gPartyS[MAX_PC];
extern int gPartyU[MAX_PC];
extern int gPartyF[MAX_PC];
extern vec3_t PCCamRotation[MAX_PC];
extern int gSafeModeOverride;
extern int gPCPassFlag;
extern int gPCSplitJoinFlag;
extern int gCreaturesN;
extern int gPCCamFlag;

#define BUTT_FIELD(field, first, count) (abs(field) > (first) && abs(field) <= (first) + (count))

#endif
