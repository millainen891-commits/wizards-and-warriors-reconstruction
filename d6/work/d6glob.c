#include <stdlib.h>
#include "bitmap.h"
#include "canvas.h"
#include "font.h"
#include "item.h"
#include "monster.h"
#include "npc.h"
#include "spoke.h"
#include "gamestat.h"
#include "network.h"
#include "audio.h"
#include "filepath.h"
#include "mouse.h"
#include "textmsg.h"
#include "d6const.h"

short gFontRemapColor[22];

int gMonsterSpawnFreq = SPAWNFREQ_AVERAGE;
int gMonsterDifficulty = DIFFICULTY_NORMAL;
int gHelpCursors = 1;
int gHelpLabels = 1;

int gMyClipT;
int gMyClipR;
int gMyClipL;
int gMyClipB;
Canvas *fontCanvas;
int nMouseFields;
Font *gFont[NUM_FONTS];
int gDebugFlag;
int gWipeX;
int gWipeY;
int gProcButtons;
char gSaveName[80];
short nMFx0[MAX_MOUSEFIELDS];
short nMFy0[MAX_MOUSEFIELDS];
char gFilePath[NUM_PATHS][MAX_PATHNAME];

int gTargetBufferDelay = 150;
int gGammaControl = 0;

Bmp16 *gMainLeft;
int gTerrainMouseY;
int gTerrainMouseX;
Bmp16 *gMainBott;
int gTerrainBSPONLY;
Bmp16 *gMainTTop;
Bmp16 *gNotReady;
int gTerrainBSPNUM;
unsigned short *gTerrainZBufAdr;
Bmp16 *gMainRost;
int gMoveArrowStatus[NUM_MOVEARROWS];
Bmp16 *gMoveArrow[MOVEARROWPIC_NUMOF];
int buttY[MAX_MOUSEFIELDS];
int buttX[MAX_MOUSEFIELDS];
Bmp16 *gPcstIcon[PCSTICON_NUMOF][NUM_BALLSTATES];
char *buttText[MAX_MOUSEFIELDS];
short nMFx1[MAX_MOUSEFIELDS];
short nMFy1[MAX_MOUSEFIELDS];
int buttVal[MAX_MOUSEFIELDS];
Bmp16 *gBallIcon[BALLICON_NUMOF][NUM_BALLSTATES];
Bmp16 *gStatBall[STATBALL_NUMOF][NUM_BALLSTATES];

int gFadeView = 1;
int gSoundVolumeControl[NUM_VOLUMES] = { 75, 75, 75, 75, 75 };
int gWorldStartTime = 0;
int gMoveArrowFlag = 1;

Bitmap *gButtTAB;
Bmp16 *gMenuBack;
u32 gOpWheel;
int gWorldViewSize;
u32 gModel;
Camera *gCamera;
u32 gEqCheck;
Bitmap *gLeatherBack;
int gWorldView_x;
int gWorldView_y;
Terrain *gTerrain;
int gWorldView_w;
int gWorldView_h;
Camera *EFX_Camera;
Bmp16 *gIconButt[2];
Bmp16 *gButtLO[2];
Bitmap *gArrwIcon[2];
Bitmap *gButtOP[2];
Bmp16 *gScrollButt[SCROLLBUTT_NUMOF];
Bmp16 *gPicButt[2];
Bmp16 *gSqButt[2];
Bitmap *gButtSEL[2];
Bmp16 *gPCNextButt[PCNEXTBUTT_NUMOF];

int gMoveArrowY = 0;
int gMoveArrowButtI = 0;

short gPCPortNum[MAX_PC];
u32 gOpenBook;
Bmp16 *gInv7Slot;
Bmp16 *gInvReqBack;
u32 gPCOverride;
int gLocalAckno;
short gLPCPortNum[MAX_PC];
u32 gSpellBook;
int gSRQInit;
u32 gNpcTBack;
vec3_t gMoveRVec;
vec3_t gMoveTVec;
Bmp16 *gLexiSkull;
Bmp16 *gMsgReqBack;
int gWorldViewStatus;
int gLocalAcknoData;
Bmp16 *gMsgReqIns;
Bmp16 *gLPCPortPic[MAX_PC];
Bmp16 *gPCPortPic[MAX_PC];
Bmp16 *gMsgButt[MSGBUTT_NUMOF][NUM_BUTTSTATES];
int SegHoldStatus[MAX_PLAYERS];

int gMoveArrowButtN = 0;
int gResetSkyFlag = 0;
int gBspLevelNum = -1;
int gResetRotationFlag = 0;

int gUPDFreq;
int gOpButtN;
int gOpButtI;
int UserPhaseClock;
int gOpIdx;
int gNetUPDMonFreq;
int gNetUPDMonTime;
int gUPDTime;
float UserPhaseMult;
int gOpVal[8];
char *gOpStr[8];

int gPCStatusFlag = 0;
int gPCDeleteFlag = 0;
int gMusicFlag = 1;
int gTownNumber = TOWN_VALEIA;
int gSpokeNumber = SPOKE_OUTDOOR0;
int gSegLoadSeg = 0;
int gSegLoadBsp = 0;
int gSegLoadSwitch = -1;
int gSegLoadStatus = 0;
int gSegLoadBounds = 0;
int gAutoJumpClock = 0;
u8 gPCRamping = 0, gMonstersRamping = 0, gRetainMonsterRamping = 0;

int scrollidx;
int scribeheight;
int scribeidx;
int sctextxdx;
int scribexdx;
int gMsgDelay;
int sctextidx;
int sctextFlag;
u8 sctextColor[NUM_SCRIBELINES];
int numActiveNpc;
int sctextheight;
u8 scribeColor[NUM_SCRIBELINES];
char scrollMsg[3072];
int gPCExpAcc[MAX_PC];
int gPCLatchProp[MAX_PC];
int gPCReadyTarg[MAX_PC];
int ActiveNpc[MAX_ACTIVENPC];
int gPCReadyMode[MAX_PC];
char scribeMsg[NUM_SCRIBELINES][MAX_TEXTLINE];
char sctextMsg[NUM_SCRIBELINES][MAX_TEXTLINE];
int gPCReadyData[MAX_PC];
int gPlayerReview[MAX_PLAYERS];
int gActionLock[MAX_PC];
int gPlayerPCAop[MAX_PLAYERS];
int gPCKeepSpell[MAX_PC];

int gNumItemIcons;
int gNumDragIcons;
int gNumItems;
int gPCInspectBits[MAX_PC];
int PCFireFlag[MAX_PC];
int gPCVampireBoon[MAX_PC];
Bmp16 *gItemIcon[300];
Bmp16 *gDragIcon[50];
int gPCSpecOpMode[MAX_PC];
int PCFireTime[MAX_PC];
int PCPoolTime[MAX_PC];
u32 gPCSpellMemory[MAX_PC][MAX_SPELLMEMORY];
int gPCTorchLight[MAX_PC];
Bmp16 *gI99Icon[300];
ReplyRec PCReply[MAX_PC];
int gPCInspectTrap[MAX_PC];
int gPCTorchBrite[MAX_PC];
int PCPoolFlag[MAX_PC];
int gPCInspectID[MAX_PC];
int gPCSpellLight[MAX_PC];
int PCFollow[MAX_PC];
LexiconRec PCLexicon[MAX_PC];
ItemRec Item[MAX_ITEMS];
int gPCDisarmLock[MAX_PC];

int gSafeMode = SAFEMODE_DEATHMATCH;

int Entry_Y;
int Entry_X;
int Entry_Z;
int gCamMan;
int gLocalButtN;
int gLocalButtI;
int gLocalN;
int gConPC;
int Entry_Dir;
int gPCaop;
int TACSelect;
int gPartyButtI;
int gPartyButtN;
int gPartyN;
int gPCidx;
int gPCSpiritEye[MAX_PC];
int gPCSpellBrite[MAX_PC];
int gLocalS[MAX_PC];
int gPortalHRet[MAX_PC];
int gLocalI[MAX_PC];
PC lpc[MAX_PC];
int gPortalFlag[16];
vec3_t gPortalHome[MAX_PC];
int gPartyI[MAX_PC];
vec3_t gPortalBase[16];

PC pc[MAX_PC];
Monster gMonster[MAX_MONSTER];
char zStr[256];
int gPartyS[MAX_PC];
int gPartyU[MAX_PC];
int gPartyF[MAX_PC];
vec3_t PCCamRotation[MAX_PC];

int gSafeModeOverride = 0;
int gPCPassFlag = 0;
int gPCSplitJoinFlag = 0;
int gCreaturesN = 6;
int gPCCamFlag = 0;
