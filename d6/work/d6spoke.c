#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "graphobj.h"
#include "netmsg.h"
#include "soundfx.h"
#include "spells.h"
#include "aset.h"
#include "screen.h"
#include "window.h"
#include "pcstatus.h"
#include "spoke.h"
#include "asets.h"
#include "atmos.h"
#include "atqlist.h"
#include "audioc.h"
#include "bentname.h"
#include "bmp16.h"
#include "body.h"
#include "bspcache.h"
#include "bspobj.h"
#include "cardctrl.h"
#include "cardlite.h"
#include "cardutil.h"
#include "collide.h"
#include "collisio.h"
#include "color.h"
#include "combat.h"
#include "compass.h"
#include "config.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6string.h"
#include "d6win95.h"
#include "deep6.h"
#include "dialog.h"
#include "dynlight.h"
#include "efx.h"
#include "efxcache.h"
#include "fountain.h"
#include "frate.h"
#include "frustum.h"
#include "genenc.h"
#include "globals.h"
#include "jentry.h"
#include "jhp_part.h"
#include "jhpmap.h"
#include "langutil.h"
#include "levelmap.h"
#include "llist.h"
#include "lmouse.h"
#include "menu.h"
#include "missile.h"
#include "mousetim.h"
#include "mpoly.h"
#include "msgreq.h"
#include "monmdl.h"
#include "newcam.h"
#include "newclip.h"
#include "olist.h"
#include "pal2k.h"
#include "palmap.h"
#include "particle.h"
#include "pathai.h"
#include "pccreate.h"
#include "pcinvent.h"
#include "pcmodel.h"
#include "pcmounts.h"
#include "pcorders.h"
#include "pcskill.h"
#include "pctalk.h"
#include "pixcolor.h"
#include "pointlgt.h"
#include "ppdrawl.h"
#include "rotobj.h"
#include "rpal.h"
#include "scenload.h"
#include "segwrite.h"
#include "sfxcache.h"
#include "shopball.h"
#include "smartcam.h"
#include "soundefx.h"
#include "spelleff.h"
#include "sr_game.h"
#include "stars.h"
#include "swcache.h"
#include "textmsg.h"
#include "thirdeye.h"
#include "trange.h"
#include "traps.h"
#include "treasure.h"
#include "trig.h"
#include "vector.h"
#include "warp.h"
#include "wclock.h"
#include "wcoll.h"
#include "winmain.h"
#include "wlight.h"
#include "texture.h"
#include "rgb16.h"
#include "d6spoke.h"

typedef struct {
	Bmp16 *image;
	Point at;
	i16 transparent;
} DrawEntry;

extern int gProcButtons;

int Random(int);
struct CardRect *Card_OverlayArea(Point, Size);
int InBSPArea(const vec3_t);
void Pix_MixRGB(Canvas *color, Canvas *depth, Point pos, Size size);

int gWizardEye = 0;
int gSpokeEntryNum = 0;
int gGameUnloaded = 0;
int gEventMovieFlag = 0;
float camH = 64.0f;
float camZ = -2072.0f;
float camSH = 6.0f;
float camSZ = 7.4f;

int gSkyType = SKYTYPE_NONE;
int origSkyRGB[4][3] = { {49, 107, 193}, {159, 36, 15}, {0, 0, 21}, {120, 83, 28} };
Bmp16 *sunMap;
Bmp16 *moonMap[4];
void *gSkyOrigPalette;
Bitmap *gTreeDrop;
Bmp2K *gSkyDrop;
Bitmap *gTreeDropTop;
Bitmap *sunAlpha;

int gDimBright = 0;
int gLastDimBright = 1;
int gDimBrightRED = 0;
int gDimBrightGREEN = 0;
int gDimBrightBLUE = 0;
int gWaterColor = 536134;
int gBspSkyColor = 0;
int gSkyColor = 0;
int gSkyPerc = 255;
int gSkyColorPerc = 255;
int gLastSkyColor = 0;
int gLastSkyPerc = 255;
int gLastSkyColorPerc = 0;
int gFadeColor = 0;
int gFogPerc = 0;
int gFogColor = 0;
int gLastFogColor = 0;
int gLastFogPerc = 0;
int gStarColor = 16777215;
float gStarBrite = 1.0f;
int gD6StarHorizonClip = 0;
int gD6TreeHorizonTop = 0;
int gViewDist = 16;
float gLightFullOff;
float gLightFadeOff;

int gRestTime = 0;
int gRestMinute = 0;

int ambSound = 0;
int gAmbientSounds = 1;
int ambD1Sfx[6] = {
	SFX_AMBDUNG1, SFX_AMBDUNG2, SFX_CHAINRATTLE_3, SFX_EERIE_9, SFX_AMBRATS, SFX_CAVEDRIP1
};

int ambD2Sfx[6] = {
	SFX_AMBGHOSTS, SFX_AMBDEMONS, SFX_HAUNT_5, SFX_VOICE_2, SFX_VOICE_8, SFX_CAVEDRIP3
};

int ambC1Sfx[5] = {
	SFX_AMBRATS, SFX_BATWING9, SFX_BUBBLE_3, SFX_CAVEDRIP1, SFX_CAVEDRIP3
};

int ambT1Sfx[4] = {
	SFX_FOOTSTEPSONSTAIRS, SFX_TORTURED_FEM3, SFX_TORTURED_FEM2, SFX_TORTURED_MALE2
};

int ambN1Sfx[7] = {
	SFX_AMBCRICKET, SFX_AMBCRICKET, SFX_AMBFROG, SFX_AMBFROG, SFX_BATWING9, SFX_AMBOWL, SFX_WOLF_3
};

int gNumTolls = 0;
u32 gLastTollTime = 0;

int gUseItemListFlag = 0;
int gMenuBarFlag = 0;
int gSpecialPointer = SPECPTR_NONE;
int gRefreshScreen = 0;
int gRefreshModeButtons = 0;
int gRefreshStoneButtons = 0;
int gDrawMain = 0;
float gMoveAccum = 0.0f;
float manaAccum[MAX_PC];
int bashSfx[8] = {
	SFX_ARMOR, SFX_ARMORB, SFX_ARMORC, SFX_GLANCE, SFX_HIT, SFX_HITC, SFX_ARMOR_HIT_HARD_1,
	SFX_ARMOR_HIT_HARD_2
};

int gDrawListFlag = 0;
int gDrawListIDX = 0;

i16 gBallGlow[HOTKEY_NUMOF];
i16 gBallGlowON[HOTKEY_NUMOF];
i16 gBallPress[HOTKEY_NUMOF];
int gSkullButtI;
int gSkullButtN = 0;
int gLexiButtI;
int gLexiButtN;
int gLexiRefresh = 0;
int gLexiClear = 0;
int gLexiHiLite = 0;
int gLastHiLite = 0;
char gTagStr[80];
int gDragFlag = 0;

int partyDir[MAX_PC] = {0, 170, -170, 340, -340, 512};
int gPCCombatID[MAX_PC] = { 0, 0, 0, 0, 0, 0 };
int gPCNextOrder[MAX_PC] = { 0, 0, 0, 0, 0, 0 };
int gPCStealSlot[MAX_PC] = {0};
int gPCStealData[MAX_PC] = {0};
int gPCStealTime[MAX_PC] = {0};
int gBannerLeader[BANNER_NUMOF] = { 0, 0, 0, 0, 0, 0 };
int gJewelFlag[MAX_PC] = {0};
int HiLiteFlag = 0;

extern int gWVFlag;
extern int gMouseFreeze;
extern int gLexiconList[];
extern PCAction PCActionQ[];

u32 treePatternRGB[2][2][3] = {{{41, 33, 0}, {41, 24, 0}}, {{31, 19, 0}, {47, 33, 0}}};
u32 treeFillPatterns565[] = {0x290028c0, 0x20c03100};
u32 treeFillPatterns555[] = {0x150014c0, 0x10c01900};

int gHPBarButtI;
int gHPBarButtN;
int gShieldButtI;
int gShieldButtN;
int gBannerButtI;
int gBannerButtN;
int gTrapPress[TRAPBUTT_NUMOF];
int gDragButtI;
u8 deviceState[11];
int gDragButtN;
int gDragBox;
int gDragY;
int gModeButtI;
int gModeButtN;
int gSpecOpButtI;
int gSpecOpButtN;
int gStoneButtI;
int gStoneButtN;
int gStonePress[11];
int gStoneRefresh[11];
int gPCNextButtI;
int gPCNextButtN;
int gPCNextPress[2];
int gPCNextRefresh[2];
int gScrollButtI;
int gScrollButtN;
int gScrollPress[2];
int gScrollRefresh[2];
int gRepeatButtI;
int gRepeatButtN;
i16 gBallRefresh[HOTKEY_NUMOF];
DrawEntry gDrawList[MAX_DRAWLIST];
u8 deviceFrame[TRAPDEV_NUMOF];
int hotkeyMODE = HOTKEY_NONE;
int skyandtreeFlag = 0;
int refreshTagFlag = 0;
u8 deviceMaxFrames[TRAPDEV_NUMOF] = {2, 2, 2, 2, 2, 2, 2, 2, 2};
u32 mask565[] = {248, 252, 248};
u32 mask555[] = {248, 248, 248};

u32 gClockTicks;
int gLastTargetId;
int gLastTargetTimer;
int gTalkReadyMode[MAX_PC];
int gTalkReadyData[MAX_PC];
int gTalkReadyTarg[MAX_PC];

int gLastAmbient = -1;
int gLastAmbientTwo = -1;
int gLastAmbDup = 0;
int gLastAmbTwoDup = 0;
int ambTime = 0;
int ambTimeTwo = 0;
int g_WorldWinSize = WORLDWIN_NORMAL;

int gUseItemIDX = 0;
int gUseItemCount = 0;
int gShopItemIDX = 0;
int gShopItemCount = 0;
int maxDialogScroll[DIALOGSIZE_NUMOF] = {50, 125, 68};
Bitmap *gIconShade = 0;
int gGraveTime = 5000;

void CheckPartyWipe(void);
void D6ProcessSpoke(int);
void D6UpdateWorldView(void);
void DrawReadyData(int);
void ProcessModeOp(int, int);
void SetPCAOP(int);

int gUseItemList[INVENTORY_NUMOF];
int gShopItemList[INVENTORY_NUMOF];
static int trapFrameClock;
static int s_nRGBcons;
int MaybeSelectNewPC(int, int);
int MoveArrows(int, int);
void ProcessAction(int, int);
void DrawTargetName(int owner, int defaultCursor);
void MenuBar(void);
void D6ProcessMoveIO(int owner);
void D6HandleDrawList(void);
void SendTalk(int owner, int npc);
void ScrollDialog(int owner);
void ScrollTrapReqDialog(int owner, int object, int trap, int option, int mode);
void ProcessLexicon(int key, int row);
void ScrollCamUD(int owner);
void NextPCAOPNextOrder(void);

void ClearTarget(void)
{
	gTargetId = 0;
	gLastTargetId = 0;
	gLastTargetTimer = 0;
	g_NumModSel = 0;
}

void ClearActionQ(int owner)
{
	int i, member;

	ClearPCOrders(owner);
	if (owner >= 0) {
		gActionLock[owner] = 0;
		PCActionQ[owner].action = -1;
		PCActionQ[owner].target = -1;
		PCActionQ[owner].option = 0;
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	} else if (owner == -1) {
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (pc[member].owner == gLocalPlayer) {
				gActionLock[member] = 0;
				PCActionQ[member].action = -1;
				PCActionQ[member].target = -1;
				PCActionQ[member].option = 0;
				gMonster[member].target = -1;
				gMonster[member].inCombat = 0;
			}
		}
	} else {
		for (i = 0; i < MAX_PC; i++) {
			gActionLock[i] = 0;
			PCActionQ[i].action = -1;
			PCActionQ[i].target = -1;
			PCActionQ[i].option = 0;
			gMonster[i].target = -1;
			gMonster[i].inCombat = 0;
		}
	}
}

void StopAllPCActions(void)
{
	ClearActionQ(-1);
	sprintf(zStr, "Interrupting Actions...");
	QueueCombatMsg(zStr, 1000, COLOR_WHITE);
}

void SetPCReadyMode(int owner, int mode, int data, int target)
{
	gLexiClear = 1;
	if (gPCReadyMode[owner] == ACTION_DISARM || mode == ACTION_DISARM) {
		if (mode != ACTION_DISARM)
			gLexiClear = 1;
		else if (gPCReadyMode[owner] != ACTION_DISARM && gPCReadyMode[owner] != ACTION_TALK) {
			gTalkReadyMode[owner] = gPCReadyMode[owner];
			gTalkReadyData[owner] = gPCReadyData[owner];
			gTalkReadyTarg[owner] = gPCReadyTarg[owner];
		}
		gLexiRefresh = 2;
	}
	if (gPCReadyMode[owner] == ACTION_TALK || mode == ACTION_TALK) {
		if (mode != ACTION_TALK)
			gLexiClear = 1;
		else if (gPCReadyMode[owner] != ACTION_TALK && gPCReadyMode[owner] != ACTION_DISARM) {
			gTalkReadyMode[owner] = gPCReadyMode[owner];
			gTalkReadyData[owner] = gPCReadyData[owner];
			gTalkReadyTarg[owner] = gPCReadyTarg[owner];
		}
		gLexiRefresh = 2;
	}
	gPCReadyMode[owner] = mode;
	gPCReadyData[owner] = data;
	gPCReadyTarg[owner] = target;
}

int gLastTargetType;
int gLastSkyClock;

int CheckHOTMODE(void)
{
	int mode;

	if (hotkeyMODE == HOTKEY_NONE)
		return 0;
	mode = hotkeyMODE;
	hotkeyMODE = HOTKEY_NONE;
	if (!gMonster[gPCaop].active || gMonster[gPCaop].status)
		return 0;
	ProcessModeOp(gPCaop, mode);
	return 1;
}

void AssignPartyFollow(int selected)
{
	int i, member;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].orderOps.banner == pc[selected].orderOps.banner)
			PCFollow[member] = selected;
	}
	gBannerLeader[pc[selected].orderOps.banner] = selected;
}

void AssignBannerFollowLeader(int banner)
{
	int i, member;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].orderOps.banner == banner) {
			AssignPartyFollow(member);
			return;
		}
	}
}

void SetCamMan(int selected)
{
	if (gPCCamFlag)
		gMonster[gCamMan].object->visible = 1;
	else if (gCamMan < MAX_PC && selected < MAX_PC && pc[gCamMan].orderOps.banner != pc[selected].orderOps.banner)
		gMonster[gCamMan].object->visible = 1;
	gCamMan = selected;
	gMonster[gCamMan].object->visible = 0;
}

void PCToCam(int owner, Camera *camera)
{
	vec3_t color, eye, lamp, head, origin;
	int i, group, banner, inside, light[6], area;
	int mounted = 0, leader, member;
	float next, delta, scale;
	Monster *mount;

	if (gMonster[owner].mount != -1) {
		mount = &gMonster[gMonster[owner].mount];
		if (mount->definition && (mount->definition->flags & MONREC_MOUNT) && mount->status != STATUS_INANIMATE)
			mounted = 1;
	}
	bspCache_UpdateList(gMonster[owner].position);
	if (owner < MAX_PC) {
		camera->angle[1] = gMonster[owner].rotation[1];
		camera->angle[0] = PCCamRotation[owner][0];
		camera->angle[2] = PCCamRotation[owner][2];
	} else {
		camera->angle[1] = gMonster[owner].rotation[1];
		camera->angle[0] = gMonster[owner].rotation[0];
		camera->angle[2] = gMonster[owner].rotation[2];
	}
	if (!mounted) {
		VectorCopy(gMonster[owner].position, camera->position);
		VectorCopy(camera->position, origin);
		VectorCopy(camera->position, head);
		camera->position[1] += 1536.0f;
		head[1] = camera->position[1];
	} else {
		VectorCopy(gMonster[gMonster[owner].mount].position, camera->position);
		VectorCopy(camera->position, origin);
		VectorCopy(gMonster[owner].position, head);
		camera->position[1] = head[1];
		camera->position[1] += 768.0f;
		head[1] += 768.0f;
	}
	LightsInRadius(camera->position, 0);
	s_nRGBcons = g_numRGBconsidered;
	VectorCopy(camera->position, eye);
	VectorCopy(eye, lamp);
	inside = InBSPArea(eye) != -1;
	if (inside) {
		collide_seg2world(gTerrain, origin, eye, 0, 0, 0);
		if (mounted) {
			collide_seg2world(gTerrain, eye, head, 0, 0, 0);
			VectorCopy(head, eye);
		}
	} else if (mounted) {
		VectorCopy(head, eye);
	}
	g_FrustChange = 0;
	if (gPCCamFlag) {
		VectorCopy(eye, camera->position);
		if (!g_NewCameraFlag) {
			SetRemoteCamera(camera, &gMonster[owner]);
		} else {
			scam_Init(camera, gMonster[owner].object);
			scam_Process();
		}
	} else {
		delta = eye[1] - g_fLastCamBase;
		if ((gMonster[owner].object->physFlags & PHYSF_ONGROUND) && !(gMonster[owner].object->physFlags & PHYSF_ENTITY) && !mounted) {
			if (delta > 0) {
				if (delta > 1400.0f)
					g_fCamCatchSpeed = 0;
				else {
					scale = (player_run ? 2.0f : 1.0f) * fabs(camera->basis[1][1]);
					g_fCamCatchSpeed += scale * 8000.0f * g_sysframetime;
					if (g_fCamCatchSpeed > scale * 1900.0f)
						g_fCamCatchSpeed = scale * 1900.0f;
					next = g_fLastCamBase + g_fCamCatchSpeed * g_sysframetime;
					if (next < eye[1])
						eye[1] = next;
					else
						g_fCamCatchSpeed = 0;
				}
			} else
				g_fCamCatchSpeed = 0;
		}
		g_fLastCamBase = eye[1];
		VectorCopy(eye, camera->position);
		gMonster[owner].object->visible = 0;
		if (!MountedOnBoat(&gMonster[owner])) {
			camera->position[1] += g_bob_table[g_it_bob] * 6.0f * gCos[(int)camera->angle[0] & ANGLE_MASK];
			camera->angle[2] -= g_lean_table[g_it_left] * 0.75;
			camera->angle[2] += g_lean_table[g_it_right] * 0.75;
		}
	}
	Camera_UpdateMatrix(camera);
	memset(light, 0, sizeof(light));
	if (OKHasTrait(owner, TRAIT_NIGHTVISION) && light[pc[owner].orderOps.banner] < TORCH_BRITE)
		light[pc[owner].orderOps.banner] = TORCH_BRITE;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active) {
			if (gPCTorchLight[member] > 0) {
				group = pc[member].orderOps.banner;
				if (light[group] < gPCTorchBrite[member])
					light[group] = gPCTorchBrite[member];
			}
			if (gPCSpellLight[member] > 0) {
				group = pc[member].orderOps.banner;
				if (light[group] < gPCSpellBrite[member])
					light[group] = gPCSpellBrite[member];
			}
		}
	}
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active) {
			banner = pc[member].orderOps.banner;
			if (light[banner] > 0) {
				leader = gBannerLeader[banner];
				VectorCopy(gMonster[leader].position, lamp);
				lamp[1] += 1024.0f;
				area = InBSPArea(lamp);
				if (area == -1)
					area = InBSPBounds(gTerrain, lamp);
				if (area != -1) {
					if (g_CardFlag || bspListBSP[area]->light_flag) {
						color[0] = color[1] = color[2] = 255.0f;
						Add_DynamicLight(bspListBSP[area], lamp, light[banner] / 16, 1.0f, color);
					} else
						ptl_add(bspListBSP[area], lamp, light[banner] / 16, 1.0f);
					if (bspListBSP[area]->exterior)
						terlight_add(gTerrain, lamp, light[banner], 1.0f);
				} else
					terlight_add(gTerrain, lamp, light[banner], 1.0f);
				ptl_add_objlight(gMonster[leader].object, lamp, 2048.0f, 1.0f);
			}
			light[banner] = 0;
		}
	}
}

char *SpokeFile(char *out, const char *suffix)
{
	sprintf(out, "SPOKE%02d%s", gSpokeNumber, suffix);
	return out;
}

void InitSkyAndTree(void)
{
	skyandtreeFlag = 0;
	gSkyDrop = 0;
	gSkyOrigPalette = 0;
	gTreeDrop = 0;
	gTreeDropTop = 0;
	sunMap = 0;
	sunAlpha = 0;
	moonMap[0] = 0;
	moonMap[1] = 0;
	moonMap[2] = 0;
	moonMap[3] = 0;
	gD6StarHorizonClip = WORLDVIEW_HEIGHT;
	gD6TreeHorizonTop = WORLDVIEW_HEIGHT;
}

void LoadSkyAndTree(void)
{
	if (!skyandtreeFlag && (gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2)) {
		gSkyDrop = Bmp2K_LoadFromM2K("SKYDROP.M2K");
		gSkyOrigPalette = D6malloc(4096);
		memcpy(gSkyOrigPalette, gSkyDrop->palette, 4096);
		switch (gSpokeNumber) {
		case SPOKE_OUTDOOR0:
		case SPOKE_OUTDOOR1:
			gTreeDrop = Bitmap_LoadFromBMP("TREEDROP.BMP");
			gTreeDrop->palette = Pal16_Load("TREEDROP.P16");
			gTreeDropTop = Bitmap_LoadFromBMP("TTOPDROP.BMP");
			gTreeDropTop->palette = Pal16_Load("TTOPDROP.P16");
			break;
		case SPOKE_OUTDOOR2:
			gTreeDrop = Bitmap_LoadFromBMP("PALMDROP.BMP");
			gTreeDrop->palette = Pal16_Load("PALMDROP.P16");
			gTreeDropTop = Bitmap_LoadFromBMP("PTOPDROP.BMP");
			gTreeDropTop->palette = Pal16_Load("PTOPDROP.P16");
			break;
		}
		sunMap = Bmp16_LoadFromBMP("SUNMAP.BMP");
		sunAlpha = Bitmap_LoadFromBMP("SUNALPHA.BMP");
		moonMap[0] = Bmp16_MaskLoadFromBMP("MOONMAP.BMP", 0xff0000);
		moonMap[1] = 0;
		moonMap[2] = 0;
		moonMap[3] = 0;
		RPal__Add(gTreeDropTop->palette);
		RPal__Add(gTreeDrop->palette);
		if (g_CardFlag || g_PixColor_ACTIVE) {
			Card_RPal_Add(gTreeDropTop->palette);
			Card_RPal_Add(gTreeDrop->palette);
		}
		skyandtreeFlag = 1;
	}
}

void UnloadSkyAndTree(void)
{
	if (skyandtreeFlag) {
		Bitmap_Free(sunMap);
		Bitmap_Free(moonMap[0]);
		Bitmap_Free(gTreeDropTop);
		Bitmap_Free(gTreeDrop);
		free(gSkyOrigPalette);
		Bmp2K_Free(gSkyDrop);
		skyandtreeFlag = 0;
	}
}

void LoadSpokeSegment(void)
{
	char file[256];

	gSkyType = SKYTYPE_NONE;
	gDrawListFlag = 0;
	gDrawListIDX = 0;
	g_terrain_transwater = 1;
	RPal__Init();
	InitSkyAndTree();
	LoadSkyAndTree();
	InitGenEnc();
	InitWorldItemList();
	InitOList();
	InitLList();
	InitMonsters();
	InitPCMounts();
	InitSpellAccum();
	ClearEFX();
	ClearParticleSystem();
	StormSpell_Clear();
	jp_ResetEmitterSys();
	NpcInitSpoke();
	Missile_Init();
	InitATQList();
	ClearPCOrders(-2);
	g_waterwad = LoadTexWad("syswat.twd");
	gTerrain = 0;
	g_NewCameraFlag = 1;
	switch (gSpokeNumber) {
	case SPOKE_OUTDOOR2:
		g_terrain_transwater = 0;
	case SPOKE_OUTDOOR0:
	case SPOKE_OUTDOOR1:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		SpokeFile(file, ".TMR");
		gTerrain = Terrain_Load(file);
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Load Error");
		SpokeFile(file, ".NAV");
		LoadTerrainNavPnts(file);
		SpokeFile(file, ".TOL");
		LoadTerrainBsps(file);
		Terrain_LockLevel(gTerrain);
		if (gSpokeNumber == SPOKE_OUTDOOR0) {
			bspListBSP[4]->yon_clip = 1;
			bspListBSP[5]->yon_clip = 1;
		} else if (gSpokeNumber == SPOKE_OUTDOOR1) {
			bspListBSP[0]->yon_clip = 1;
			bspListBSP[1]->yon_clip = 1;
			bspListBSP[2]->yon_clip = 1;
			bspListBSP[3]->yon_clip = 1;
			bspListBSP[4]->yon_clip = 1;
			bspListBSP[5]->yon_clip = 1;
			bspListBSP[11]->yon_clip = 1;
		} else if (gSpokeNumber == SPOKE_OUTDOOR2) {
			bspListBSP[2]->transwater = 0;
			bspListBSP[4]->transwater = 0;
			bspListBSP[5]->transwater = 0;
			bspListBSP[6]->transwater = 0;
			bspListBSP[8]->transwater = 0;
		}
		break;
	case SPOKE_CRYPT:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "CRYPTA");
		Terrain_BSPLoad(gTerrain, file, 257, 143, 150, 119, -63, 0, -50, -68, -61, 0);
		strcpy(file, "CRYPTB");
		Terrain_BSPLoad(gTerrain, file, 257, 280, 100, 111, -63, 0, -50, -124, -72, 0);
		break;
	case SPOKE_TEMPLE:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "TEMPLEB");
		Terrain_BSPLoad(gTerrain, file, 110, 290, 113, 83, -67, -27, -32, -99, -9, 0);
		strcpy(file, "TEMPLEA");
		Terrain_BSPLoad(gTerrain, file, 340, 290, 146, 108, 19, -5, 12, -106, -36, 0);
		break;
	case SPOKE_SHURU:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "SHURU");
		Terrain_BSPLoad(gTerrain, file, 100, 100, 69, 39, -9, 0, -6, -26, -3, 0);
		break;
	case SPOKE_MINES:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "MINESA");
		Terrain_BSPLoad(gTerrain, file, 90, 120, 74, 104, -115, 54, -31, -84, -117, 0);
		strcpy(file, "MINESB");
		Terrain_BSPLoad(gTerrain, file, 290, 120, 145, 181, -115, 54, -31, -90, -94, 0);
		strcpy(file, "MINESC");
		Terrain_BSPLoad(gTerrain, file, 120, 340, 91, 105, -115, 54, -31, -118, -40, 0);
		strcpy(file, "MINESD");
		Terrain_BSPLoad(gTerrain, file, 330, 400, 98, 150, -115, 54, -31, 28, -61, 0);
		break;
	case SPOKE_PRISON:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "OGREA");
		Terrain_BSPLoad(gTerrain, file, 200, 120, 162, 75, 38, 16, -39, -92, -32, 0);
		strcpy(file, "OGREB");
		Terrain_BSPLoad(gTerrain, file, 400, 120, 103, 80, 85, 6, 17, -6, -7, 0);
		strcpy(file, "OGREC");
		Terrain_BSPLoad(gTerrain, file, 200, 340, 67, 97, 38, 16, -39, -66, -93, 0);
		break;
	case SPOKE_CAVES:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "DRAGONA");
		Terrain_BSPLoad(gTerrain, file, 150, 100, 93, 73, -47, -2, -5, -26, -25, 0);
		strcpy(file, "DRAGONB");
		Terrain_BSPLoad(gTerrain, file, 400, 100, 82, 55, -47, -2, -5, 9, -32, 0);
		strcpy(file, "DRAGONC");
		Terrain_BSPLoad(gTerrain, file, 150, 350, 94, 67, -47, -2, -5, -9, 5, 0);
		break;
	case SPOKE_LICH:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "LICHA");
		Terrain_BSPLoad(gTerrain, file, 100, 120, 78, 111, -7, 0, -27, -36, -2, 0);
		strcpy(file, "LICHB");
		Terrain_BSPLoad(gTerrain, file, 300, 120, 91, 69, -7, 0, -27, -42, -2, 0);
		break;
	case SPOKE_SUNKEN:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "SUNKENA");
		Terrain_BSPLoad(gTerrain, file, 200, 120, 150, 65, -35, 0, -53, -105, -33, 0);
		strcpy(file, "SUNKENB");
		Terrain_BSPLoad(gTerrain, file, 200, 320, 87, 81, -35, 0, -53, -13, 10, 0);
		break;
	case SPOKE_SHRINE:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "SHRINEA");
		Terrain_BSPLoad(gTerrain, file, 200, 200, 73, 180, -19, 4, 64, -56, -109, 0);
		break;
	case SPOKE_PYRAMID:
		if (!gNoSoftwareCache)
			swc_ActivateCache(1);
		gTerrain = Terrain_Null();
		if (!gTerrain)
			D6Err("DEEP6: Terrain_Null Error");
		LoadTerrainNavPnts(0);
		Terrain_BSPNull();
		strcpy(file, "PYRAMA");
		Terrain_BSPLoad(gTerrain, file, 150, 100, 108, 74, 16, 16, 4, -32, -7, 0);
		strcpy(file, "PYRAMB");
		Terrain_BSPLoad(gTerrain, file, 150, 320, 119, 91, 16, 16, 4, -7, -79, 0);
		break;
	}
	AdjustTerrainNavPnts();
	sprintf(file, "D6LINK%02d.DAT", gSpokeNumber);
	LinkNavPoints(file);
	InitEvents();
	InitSpokeTraps();
	InitWorldObjects();
	if (!gNoLoadFOL) {
		SpokeFile(file, ".FOL");
		LoadStaticObjects(file);
	}
	if (!gMultiPlayer || gController) {
		sprintf(file, "D6SEG%02d.GAM", gSpokeNumber);
		if (SegRead_Segment(file) == -1) {
			switch (gSpokeNumber) {
			case SPOKE_OUTDOOR0:
			case SPOKE_OUTDOOR1:
			case SPOKE_OUTDOOR2:
				SpokeFile(file, ".TOL");
				LoadTerrainObjects(file);
				LoadAllBspObjects();
				break;
			case SPOKE_CRYPT:
				gBspObjFirst[0] = 0;
				strcpy(file, "CRYPTA");
				LoadBspObjects(file, 1);
				strcpy(file, "CRYPTB");
				LoadBspObjects(file, 2);
				break;
			case SPOKE_TEMPLE:
				gBspObjFirst[0] = 0;
				strcpy(file, "TEMPLEB");
				LoadBspObjects(file, 1);
				strcpy(file, "TEMPLEA");
				LoadBspObjects(file, 2);
				break;
			case SPOKE_SHURU:
				gBspObjFirst[0] = 0;
				strcpy(file, "SHURU");
				LoadBspObjects(file, 1);
				break;
			case SPOKE_MINES:
				gBspObjFirst[0] = 0;
				strcpy(file, "MINESA");
				LoadBspObjects(file, 1);
				strcpy(file, "MINESB");
				LoadBspObjects(file, 2);
				strcpy(file, "MINESC");
				LoadBspObjects(file, 3);
				strcpy(file, "MINESD");
				LoadBspObjects(file, 4);
				break;
			case SPOKE_PRISON:
				gBspObjFirst[0] = 0;
				strcpy(file, "OGREA");
				LoadBspObjects(file, 1);
				strcpy(file, "OGREB");
				LoadBspObjects(file, 2);
				strcpy(file, "OGREC");
				LoadBspObjects(file, 3);
				break;
			case SPOKE_CAVES:
				gBspObjFirst[0] = 0;
				strcpy(file, "DRAGONA");
				LoadBspObjects(file, 1);
				strcpy(file, "DRAGONB");
				LoadBspObjects(file, 2);
				strcpy(file, "DRAGONC");
				LoadBspObjects(file, 3);
				break;
			case SPOKE_LICH:
				gBspObjFirst[0] = 0;
				strcpy(file, "LICHA");
				LoadBspObjects(file, 1);
				strcpy(file, "LICHB");
				LoadBspObjects(file, 2);
				break;
			case SPOKE_SUNKEN:
				gBspObjFirst[0] = 0;
				strcpy(file, "SUNKENA");
				LoadBspObjects(file, 1);
				strcpy(file, "SUNKENB");
				LoadBspObjects(file, 2);
				break;
			case SPOKE_SHRINE:
				gBspObjFirst[0] = 0;
				strcpy(file, "SHRINEA");
				LoadBspObjects(file, 1);
				break;
			case SPOKE_PYRAMID:
				gBspObjFirst[0] = 0;
				strcpy(file, "PYRAMA");
				LoadBspObjects(file, 1);
				strcpy(file, "PYRAMB");
				LoadBspObjects(file, 2);
				break;
			}
		}
	} else {
		gSRQInit = 0;
		NetMsg_SRQINIT();
		while (!gSRQInit) {
			if (g_CardFlag)
				Card_InitScene();
			CheckW95Msg();
			if (g_CardFlag)
				Card_CompleteScene(SCENE_NOVIEW);
		}
	}
	LoadBSPEntitySFX();
	g_pLevelmap = Levelmap_Create(0, gSpokeNumber);
	g_pJHPMap = jhpMap_Create(0, gSpokeNumber);
	DrawMain();
	gNewInfoReady = 1;
	gRefreshScreen = 1;
	gDrawMain = 1;
	gLexiClear = 1;
	gWizardEye = 0;
	gSkyType = SKYTYPE_NONE;
	gResetSkyFlag = 1;
	g_Underwater_LAST = 255;
	warp_start();
	ClearTarget();
	gObjectHiLite = 0;
	HiLiteFlag = 0;
	ClearMouseButtons();
}

void UnloadSpokeSegment(void)
{
	int i;

	s_numwpolys = 0;
	s_NumTWater = 0;
	DoneDialogWindow();
	if (g_CardFlag) {
		Card_FlushLCache();
		Card_FlushWCache();
	} else
		swc_FlushCache();
	LListFreeAll();
	FreeTexWad(g_waterwad);
	g_waterwad = 0;
	pCurTerBSP = 0;
	RPal__Fini();
	Missile_Done();
	DoneSpellAccum();
	ClearEFX();
	ClearParticleSystem();
	StormSpell_Clear();
	jp_ResetEmitterSys();
	DoneSpokeTraps();
	DoneEvents();
	for (i = 0; i < bspListN; i++)
		if (bspListBSP[i])
			bsp_flush_objects(bspListBSP[i]);
	if (gTerrain->width > 0)
		Terrain_FlushObjects(gTerrain);
	DoneMonsters();
	UnloadNonResidentSounds();
	FreeTerrainObjects();
	Terrain_Free(gTerrain);
	gTerrain = 0;
	if (g_cacheactive)
		swc_UnloadCache();
	Levelmap_Free(g_pLevelmap);
	g_pLevelmap = 0;
	jhpMap_Destroy(g_pJHPMap);
	g_pJHPMap = 0;
	SFXCache_PurgeAll();
	FXC_PurgeAll();
	UnloadSkyAndTree();
	if (g_CardFlag)
		CC_AvailVidMemEx("UnloadSpokeSegment: DONE");
}

void InitSpoke(void)
{
	long i;
	int j, rotation;

	s_numwpolys = 0;
	s_NumTWater = 0;
	if (g_CardFlag)
		CC_AvailVidMemEx("InitSpoke: BEGIN");

	InitSkyAndTree();
	gRestTime = 0;
	gRestMinute = 0;
	gSkyType = SKYTYPE_NONE;
	gResetSkyFlag = 1;
	gWizardEye = 0;
	gDrawListFlag = 0;
	gDrawListIDX = 0;
	hotkeyMODE = HOTKEY_NONE;
	gSegLoadSeg = gSpokeNumber;
	gSegLoadBsp = 0;
	gSegLoadSwitch = -1;
	gSegLoadStatus = 0;
	gSegLoadBounds = 0;
	gLightFullOff = 8192;
	gLightFadeOff = gViewDist * TILE_SIZE;
	gD6StarHorizonClip = WORLDVIEW_HEIGHT;
	gD6TreeHorizonTop = WORLDVIEW_HEIGHT;

	gMoveArrowButtI = 0;
	gMoveArrowButtN = 0;
	for (i = 0; i < MAX_PC; i++)
		gMoveArrowStatus[i] = 0;
	for (i = 0; i < HOTKEY_NUMOF; i++) {
		gBallGlow[i] = 0;
		gBallGlowON[i] = 0;
		gBallPress[i] = 0;
		gBallRefresh[i] = 0;
	}
	for (i = 0; i < TRAPBUTT_NUMOF; i++)
		gTrapPress[i] = 0;

	for (i = 0, rotation = 0; i < MAX_PC; rotation++, i++) {
		manaAccum[i] = 0;
		gPartyF[i] = 0;
		gPCDisarmLock[i] = 0;
		gPCInspectBits[i] = 0;
		gPCInspectTrap[i] = 0;
		gPCInspectID[i] = 0;
		gPCVampireBoon[i] = 0;
		gPCSpecOpMode[i] = SPECOP_DRAGONFIRE;
		gPCTorchLight[i] = 0;
		gPCTorchBrite[i] = 0;
		gPCSpellLight[i] = 0;
		gPCSpellBrite[i] = 0;
		gPCSpiritEye[i] = 0;
		gPCKeepSpell[i] = -1;
		gPCLatchProp[i] = 0;
		gPCExpAcc[i] = 0;
		gPCStealSlot[i] = 0;
		gPCStealData[i] = 0;
		gPCStealTime[i] = 0;
		gActionLock[i] = 0;
		PCCamRotation[rotation][0] = 0;
		PCCamRotation[rotation][1] = 0;
		PCCamRotation[rotation][2] = 0;
		gTalkReadyMode[i] = ACTION_FIGHT;
		gTalkReadyData[i] = 0;
		gTalkReadyTarg[i] = TARGET_OTHER;
		gJewelFlag[i] = 0;
		for (j = 0; j < MAX_SPELLMEMORY; j++)
			gPCSpellMemory[i][j] = -1;
		pc[i].orderOps.stoneOp = STONEOP_NORMAL;
		pc[i].orderOps.follow = 1;
		pc[i].orderOps.unk_0003 = 0;
		for (j = 0; j < OPTION_NUMOF; j++)
			pc[i].orderOps.option[j] = 0;
		SetPCReadyMode(i, ACTION_FIGHT, 0, TARGET_OTHER);
	}

	EFX_Camera = gCamera;
	gPCStatusFlag = 1;
	gScribeFlag = 0;
	gAutoJumpClock = 0;
	gObjectHiLite = 0;
	HiLiteFlag = 0;
	gPCCamFlag = 0;
	gPCPassFlag = 0;
	gResetRotationFlag = 0;
	gDragFlag = 0;
	gNumTolls = 0;
	TACSelect = -1;
	if (gMultiPlayer) {
		UserPhaseClock = 100;
		UserPhaseMult = 10000;
	} else {
		UserPhaseClock = 1000;
		UserPhaseMult = 1000000;
	}

	InitPartyMonsters();
	InitTextMessages();
	InitDialogWindow();
	InitSpellAccum();
	ClearEFX();
	ClearParticleSystem();
	StormSpell_Clear();
	jp_ResetEmitterSys();
	LoadSpokeSegment();
	ClearKeyStates();
	ClearMouseButtons();
}

void ReSpell(int owner)
{
	int i;

	for (i = 0; i < SCHOOL_NUMOF; i++)
		pc[owner].mana[i] = pc[owner].maxMana[i];
}

void ResetAffli(int owner)
{
	pc[owner].affliction[AFFLICT_ASLEEP] = 0;
	pc[owner].affliction[AFFLICT_PARALYZED] = 0;
	pc[owner].affliction[AFFLICT_SILENCED] = 0;
	pc[owner].affliction[AFFLICT_POISONTIMER] = 0;
}

int CheckPCItemCurses(int owner, int minute)
{
	int changed = 0;
	int elapsed = gWorldClockTime / 60;
	int i, id, loss, stat;
	char message[256];

	if (gMonster[owner].affliction[AFFLICT_DISEASED] > 0) {
		if (elapsed % 360 == Random(360)) {
			stat = Random(ABILITY_NUMOF);
			if (pc[owner].ability[stat] > 1) {
				sprintf(zStr, combatstr[205], MyName(owner), abilstr[stat]);
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
				gMonster[owner].ability[stat] =
				    --pc[owner].ability[stat];
				changed = 1;
			}
		}
		if (elapsed % 360 == Random(360) && pc[owner].maxHP > 1) {
			loss = Random(3) + 1;
			if (pc[owner].maxHP - loss < 1)
				loss = pc[owner].maxHP - 1;
			if (loss == 1)
				sprintf(zStr, combatstr[206], MyName(owner), loss);
			else
				sprintf(zStr, combatstr[207], MyName(owner), loss);
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
			pc[owner].maxHP -= loss;
			if (pc[owner].maxHP < 1)
				pc[owner].maxHP = 1;
			pc[owner].currentHP -= loss;
			if (pc[owner].currentHP < 1)
				pc[owner].currentHP = 1;
			gMonster[owner].maxHP = pc[owner].maxHP;
			gMonster[owner].currentHP = pc[owner].currentHP;
			changed |= 1;
		}
		if (changed) {
			NetMsg_PCDATA(owner);
			gPartyU[owner] = 1;
		}
	}
	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		i16 period;
		u8 kind;

		id = pc[owner].inventory[i].id;
		if (!id)
			continue;
		if (pc[owner].inventory[i].enchant.regen > 0 && !OKHasTrait(owner, TRAIT_VAMPIRISM) && minute % 3 == 0) {
			pc[owner].currentHP += pc[owner].inventory[i].enchant.regen;
			if (pc[owner].currentHP > pc[owner].maxHP)
				pc[owner].currentHP = pc[owner].maxHP;
			gMonster[owner].currentHP = pc[owner].currentHP;
			gPartyU[owner] = 1;
			changed |= 1;
		}
		if (!(pc[owner].inventory[i].flags & INV_CURSED))
			continue;
		if (Item[id].cursed != 1)
			continue;
		period = Item[id].curseInterval;
		kind = Item[id].curseKind;
		if (kind <= 0)
			continue;
		if (kind != 1 || period < 1 || minute % period)
			continue;
		if (gMonster[owner].currentHP > 1) {
			pc[owner].currentHP = --gMonster[owner].currentHP;
			sprintf(zStr, spokestr[125], MyName(owner), InvName(&pc[owner].inventory[i]));
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
		} else {
			gMonster[owner].currentHP = 1;
			DamageMonster(owner, 1000, -1, message, -1, -1);
			if (gMonster[owner].status) {
				sprintf(zStr, spokestr[124], MyName(owner), InvName(&pc[owner].inventory[i]));
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
			}
		}
		gPartyU[owner] = 1;
		changed |= 3;
	}
	return changed;
}

void KillTorches(int owner)
{
	if (gPCTorchLight[owner]) {
		gPCTorchLight[owner] = 0;
		gPCTorchBrite[owner] = 0;
		NetMsg_TORCHLIGHT(owner);
	}
}

void DrainTorches(int owner)
{
	int item = pc[owner].inventory[SLOT_SHIELD].id;

	if (!item) {
		KillTorches(owner);
		return;
	}
	if (Item[item].type != ITEMTYPE_LIGHT) {
		KillTorches(owner);
		return;
	}
	if (pc[owner].inventory[SLOT_SHIELD].quantity > 1) {
		if (gPCTorchLight[owner] < TORCH_LIGHT || gPCTorchBrite[owner] != TORCH_BRITE) {
			gPCTorchLight[owner] = TORCH_LIGHT;
			gPCTorchBrite[owner] = TORCH_BRITE;
			NetMsg_TORCHLIGHT(owner);
		}
		pc[owner].inventory[SLOT_SHIELD].quantity--;
		NetMsg_INVCHARGES(owner, SLOT_SHIELD);
	} else {
		NetMsg_ZEROINVITEM(owner, SLOT_SHIELD);
		KillTorches(owner);
	}
}

void RestUp(void)
{
	int i, owner, changed, interval, cost, school, fast;
	char message[256];
	float recovered;
	float accumulated;

	if ((gMultiPlayer && !gController) || gMonstersRamping)
		return;
	gRestTime += g_frameMS;
	cost = 60000 / gWorldClockSpeed;
	if (gRestTime < cost)
		return;
	if (gRestMinute % 2 == 0) {
		for (i = 0; i < NPC_NUMOF; i++)
			gNpcMBits[i] &= ~(1u << Random(31));
	}
	FountainUpdate();
	gRestTime -= cost;
	gRestMinute++;
	for (i = 0; i < gPartyN; i++) {
		owner = gPartyI[i];
		if (!gMonster[owner].active)
			continue;
		DrainTorches(owner);
		if (pc[owner].status)
			continue;
		changed = CheckPCItemCurses(owner, gRestMinute);
		if (gMonster[owner].fatigue > pc[owner].maxFatigue)
			gMonster[owner].fatigue = pc[owner].maxFatigue;
		if (gMonster[owner].fatigue > 0)
			--gMonster[owner].fatigue;
		else
			gMonster[owner].fatigue = 0;
		pc[owner].fatigue = gMonster[owner].fatigue;
		if (OKHasTrait(owner, TRAIT_VAMPIRISM)) {
			interval = pc[owner].ability[ABILITY_FORTITUDE] / 2;
			if (interval < 1)
				interval = 1;
			else if (interval > 10)
				interval = 10;
			if (gRestMinute % interval == 0) {
				if (gMonster[owner].currentHP > 1) {
					pc[owner].currentHP = --gMonster[owner].currentHP;
					if (gMonster[owner].currentHP < 20) {
						sprintf(zStr, spokestr[89], MyName(owner));
						CombatMessage(0, zStr, 1000, COLOR_WHITE);
					}
				} else {
					gMonster[owner].currentHP = 1;
					DamageMonster(owner, 1000, -1, message, -1, -1);
					if (gMonster[owner].status) {
						sprintf(zStr, spokestr[88], MyName(owner));
						CombatMessage(0, zStr, 1000, COLOR_WHITE);
					}
				}
				gPartyU[owner] = 1;
				changed = 1;
			}
		} else if (pc[owner].currentHP < pc[owner].maxHP && pc[owner].ability[ABILITY_FORTITUDE] > 0 &&
		    !gMonster[owner].affliction[AFFLICT_POISONED] && !gMonster[owner].affliction[AFFLICT_DISEASED] && !(changed & 2)) {
			interval = 60 / pc[owner].ability[ABILITY_FORTITUDE];
			if (OKHasTrait(owner, TRAIT_REGENERATION))
				interval /= 2;
			if (interval < 1)
				interval = 1;
			else if (interval > 60)
				interval = 60;
			if (gRestMinute % interval == 0) {
				pc[owner].currentHP++;
				if (pc[owner].currentHP > pc[owner].maxHP)
					pc[owner].currentHP = pc[owner].maxHP;
				gMonster[owner].currentHP = pc[owner].currentHP;
				gPartyU[owner] = 1;
				changed = 1;
			}
		}
		if (pc[owner].ability[ABILITY_SPIRITUALITY] > 0 && !(changed & 4)) {
			interval = 60 / pc[owner].ability[ABILITY_SPIRITUALITY];
			if (interval < 1)
				interval = 1;
			else if (interval > 60)
				interval = 60;
			fast = 0;
			if (OKHasTrait(owner, TRAIT_MANASEED))
				fast = 1;
			if (fast)
				interval -= interval / 4;
			accumulated = manaAccum[owner] += (float)(10.0 / interval);
			recovered = floor(accumulated);
			if (recovered >= 1.0f) {
				manaAccum[owner] -= recovered;
				for (school = 0; school < SCHOOL_NUMOF; school++) {
					if (pc[owner].maxMana[school] > 0) {
						pc[owner].mana[school] += recovered;
						if (pc[owner].mana[school] > pc[owner].maxMana[school])
							pc[owner].mana[school] = pc[owner].maxMana[school];
						gPartyU[owner] = 1;
						changed = 1;
					}
				}
			}
		}
		if (changed) {
			if (pc[owner].owner == gLocalPlayer)
				gLexiClear = 1;
			NetMsg_PMAN(owner);
		}
	}
}

void CheckPCNEXTFields(void)
{
	int i, refresh;
	Point pos;
	Size size;

	for (i = 0; i < 2; i++) {
		if (gPCNextPress[i]) {
			if (gPCNextPress[i] > g_frameMS)
				gPCNextPress[i] -= g_frameMS;
			else {
				gPCNextPress[i] = 0;
				refresh = 1;
			}
			if (refresh) {
				pos.x = PCNEXT_X + PCNEXT_DX * i;
				pos.y = PCNEXT_Y;
				size.width = gPCNextButt[i * 2]->size.width;
				size.height = gPCNextButt[i * 2]->size.height;
				D6_Bitmap_Draw16(gPCNextButt[i * 2], gCanvas, pos);
				Screen_UpdateArea(pos, size);
			}
		}
	}
}

void UpdatePCPREVNEXT(int button, int x, int y, int state)
{
	int image = button * 2;
	Point at;
	Size size;

	at.x = x;
	at.y = y;
	size.width = gPCNextButt[button * 2]->size.width;
	size.height = gPCNextButt[button * 2]->size.height;
	refreshTagFlag = 1;
	D6_Bitmap_Draw16(gPCNextButt[image + state], gCanvas, at);
	Screen_UpdateArea(at, size);
}

int SetPCNEXTField(int button, int x, int y, int slot)
{
	Point at;
	Size size;
	int base = button * 2, redraw, pressed;

	at.x = x;
	at.y = y;
	redraw = gRefreshScreen;
	size.width = gPCNextButt[base]->size.width;
	size.height = gPCNextButt[base]->size.height;

	buttY[slot] = y;
	buttX[slot] = x;
	buttVal[slot] = button;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + size.width, buttY[slot] + size.height);

	pressed = 0;
	if (gPCNextPress[button]) {
		if (gPCNextPress[button] > g_frameMS)
			gPCNextPress[button] -= g_frameMS;
		else
			gPCNextPress[button] = 0;
		gPCNextRefresh[button] = 1;
		pressed = redraw = 1;
	} else if (gPCNextRefresh[button]) {
		redraw = 1;
		gPCNextRefresh[button] = 0;
	}

	if (redraw) {
		refreshTagFlag = 1;
		D6_Bitmap_Draw16(gPCNextButt[base + pressed], gCanvas, at);
		Screen_UpdateArea(at, size);
	}
	return slot + 1;
}

int SetPCNEXTButtons(int slot)
{
	gPCNextButtI = slot;
	slot = SetPCNEXTField(0, PCNEXT_X, PCNEXT_Y, slot);
	slot = SetPCNEXTField(1, PCNEXT_X + PCNEXT_DX, PCNEXT_Y, slot);
	gPCNextButtN = slot - gPCNextButtI;
	return slot;
}

int SetSCROLLField(int button, int x, int y, int slot)
{
	Point at;
	Size size;
	int base = button * 2, redraw, pressed;

	at.x = x;
	at.y = y;
	redraw = gRefreshScreen;
	size.width = gScrollButt[base]->size.width;
	size.height = gScrollButt[base]->size.height;

	buttY[slot] = y;
	buttX[slot] = x;
	buttVal[slot] = button;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + size.width, buttY[slot] + size.height);

	pressed = 0;
	if (gScrollPress[button]) {
		if (gScrollPress[button] > g_frameMS)
			gScrollPress[button] -= g_frameMS;
		else
			gScrollPress[button] = 0;
		gScrollRefresh[button] = 1;
		pressed = redraw = 1;
	} else if (gScrollRefresh[button]) {
		redraw = 1;
		gScrollRefresh[button] = 0;
	}

	if (redraw) {
		refreshTagFlag = 1;
		D6_Bitmap_Draw16(gScrollButt[base + pressed], gCanvas, at);
		Screen_UpdateArea(at, size);
	}
	return slot + 1;
}

int SetREPEATField(int action, int x, int y, int width, int height, int slot)
{
	buttX[slot] = x;
	buttVal[slot] = action;
	buttY[slot] = y;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + width, buttY[slot] + height);
	return slot + 1;
}

int SetSTONEField(int button, int x, int y, int slot)
{
	Size size;
	Point pos;
	int state, refresh;

	pos.x = x;
	pos.y = y;
	refresh = gRefreshScreen || gRefreshStoneButtons;
	size.width = gSqButt[0]->size.width;
	size.height = gSqButt[0]->size.height;

	buttY[slot] = y;
	buttX[slot] = x;
	buttVal[slot] = button;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + size.width, buttY[slot] + size.height);

	state = 0;
	if (gStonePress[button] < 0) {
		state = 1;
		if (!gStoneRefresh[button]) {
			gStoneRefresh[button] = 1;
			refresh = 1;
		}
	} else if (gStonePress[button] > 0) {
		if (gStonePress[button] > g_frameMS)
			gStonePress[button] -= g_frameMS;
		else
			gStonePress[button] = 0;
		gStoneRefresh[button] = 1;
		state = refresh = 1;
	} else if (gStoneRefresh[button]) {
		refresh = 1;
		gStoneRefresh[button] = 0;
	}

	if (refresh) {
		refreshTagFlag = 1;
		D6_Bitmap_Draw16(gSqButt[state], gCanvas, pos);
		Screen_UpdateArea(pos, size);
	}
	return slot + 1;
}

int SetMODEOPField(int button, int x, int y, int slot, int draw_x, int draw_y)
{
	Size size;
	Point pos;
	int refresh, state;

	pos.x = draw_x;
	pos.y = draw_y;
	refresh = gRefreshScreen || gRefreshModeButtons;
	if (gBallGlow[button]) {
		if (!gBallGlowON[button]) {
			refresh = 1;
			gBallGlowON[button] = 1;
		}
		if (gBallGlow[button] < 0)
			gBallGlow[button]++;
	} else if (gBallGlowON[button]) {
		refresh = 1;
		gBallGlowON[button] = 0;
	}
	size.width = gBallIcon[button][BALL_UP]->size.width;
	size.height = gBallIcon[button][BALL_UP]->size.height;

	buttY[slot] = y;
	buttX[slot] = x;
	buttVal[slot] = button;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + size.width, buttY[slot] + size.height);

	state = gBallGlowON[button];
	if (gBallPress[button]) {
		if (gBallPress[button] < 0)
			gBallPress[button]++;
		gBallRefresh[button] = 1;
		refresh = 1;
		state = BALL_DOWN;
	} else if (gBallRefresh[button]) {
		refresh = 1;
		gBallRefresh[button] = 0;
	}

	if (refresh) {
		refreshTagFlag = 1;
		D6_Bitmap_XDraw16(gBallIcon[button][state], gCanvas, pos);
		Screen_UpdateArea(pos, size);
	}
	return slot + 1;
}

int CheckSorceryOK(int owner)
{
	long i;

	for (i = 0; i < SCHOOL_NUMOF; i++) {
		if (pc[owner].maxMana[i] > 0)
			return 1;
	}
	return 0;
}

void SetSpecOpIcon(int owner)
{
	int mode = gPCSpecOpMode[owner];

	VectorCopy(gSpecOpBall[mode], gBallIcon[HOTKEY_SPECOP]);
}

int SetRepeatButtons(int slot)
{
	gRepeatButtI = slot;
	gRepeatButtN = 0;
	slot = SetREPEATField(0, 16, 409, 24, 10, slot);
	slot = SetREPEATField(1, 48, 409, 35, 10, slot);
	gRepeatButtN = slot - gRepeatButtI;
	return slot;
}

int SetStoneButtons(int owner, int slot)
{
	int flight, sneak;

	gStoneButtI = slot;
	gStoneButtN = 0;
	refreshTagFlag = 0;
	gStonePress[0] = 0;
	gStonePress[1] = 0;
	gStonePress[2] = 0;
	gStonePress[3] = 0;
	gStonePress[pc[owner].orderOps.stoneOp] = -1;
	gStonePress[4] = pc[owner].orderOps.follow ? 0 : -1;
	gStonePress[7] = gPCCamFlag ? 0 : -1;
	flight = 0;
	if (HasTrait(owner, TRAIT_FAERYWINGS))
		flight = 1;
	gStonePress[6] = (gMonster[owner].motion & MOTION_FLY) ? -1 : 0;
	sneak = 0;
	if (HasTrait(owner, TRAIT_CLOAKOFNIGHT))
		sneak = 1;
	gStonePress[5] = (gMonster[owner].flags & MONF_HIDDEN) ? -1 : 0;
	slot = SetSTONEField(0, 109, 443, slot);
	slot = SetSTONEField(1, 143, 443, slot);
	slot = SetSTONEField(2, 177, 443, slot);
	slot = SetSTONEField(3, 211, 443, slot);
	slot = SetSTONEField(4, 257, 443, slot);
	if (sneak)
		slot = SetSTONEField(5, 291, 443, slot);
	if (flight)
		slot = SetSTONEField(6, 325, 443, slot);
	slot = SetSTONEField(7, 371, 443, slot);
	slot = SetSTONEField(8, 417, 443, slot);
	slot = SetSTONEField(9, 451, 443, slot);
	slot = SetSTONEField(10, 497, 443, slot);
	gStoneButtN = slot - gStoneButtI;
	gRefreshStoneButtons = 0;
	if (refreshTagFlag) {
		if (SB_Tag.field) {
			SB_DrawTag(1);
			UpdateRefList();
			SB_EraseTag(0);
		}
		refreshTagFlag = 0;
	}
	return slot;
}

int SetModeButtons(int owner, int slot)
{
	gModeButtI = slot;
	gModeButtN = 0;
	refreshTagFlag = 0;
	SetSpecOpIcon(owner);
	slot = SetMODEOPField(HOTKEY_FIGHT, 7, 208, slot, 7, 208);
	slot = SetMODEOPField(HOTKEY_SPELL, 52, 208, slot, 52, 208);
	slot = SetMODEOPField(HOTKEY_THIEF, 3, 252, slot, 3, 252);
	slot = SetMODEOPField(HOTKEY_TALK, 35, 252, slot, 35, 252);
	slot = SetMODEOPField(HOTKEY_USE, 67, 252, slot, 67, 252);
	slot = SetMODEOPField(HOTKEY_DRAG, 3, 286, slot, 3, 286);
	slot = SetMODEOPField(HOTKEY_SPECOP, 35, 286, slot, 35, 286);
	slot = SetMODEOPField(HOTKEY_ORDERS, 67, 286, slot, 67, 286);
	gModeButtN = slot - gModeButtI;
	gRefreshModeButtons = 0;
	slot = SetPCNEXTButtons(slot);
	gScrollButtI = slot;
	gScrollButtN = 0;
	slot = SetSCROLLField(0, 4, 320, slot);
	slot = SetSCROLLField(1, 4, 424, slot);
	gScrollButtN = slot - gScrollButtI;
	gRepeatButtI = slot;
	gRepeatButtN = 0;
	if (refreshTagFlag) {
		if (SB_Tag.field) {
			SB_DrawTag(1);
			UpdateRefList();
			SB_EraseTag(0);
		}
		refreshTagFlag = 0;
	}
	return slot;
}

void ExecSystemOption(int owner, int option)
{
	if (option == OP_NONE)
		return;
	KillMoveSFX();
	switch (option) {
	case OP_SAVEGAME:
		if (!gMultiPlayer) {
			if (SB_Tag.field)
				SB_FreeTag();
			SaveRestore_Display(&pc[owner], owner, owner, 0);
		}
		break;
	case OP_OPTIONS:
		if (SB_Tag.field)
			SB_FreeTag();
		ConFig_Display(&pc[owner], owner, owner);
		break;
	case OP_LEAVE:
		if (!gMultiPlayer) {
			if (SB_Tag.field)
				SB_FreeTag();
			if (SaveRestore_Display(&pc[owner], owner, owner, 0)) {
				g_CardNoUnderwater = 1;
				if (YNReqSpoke(spokestr[3], owner, MSGREQ_SPOKE))
					gGameState = GS_QUITSPOKE;
				g_CardNoUnderwater = 0;
			} else
				gGameState = GS_QUITSPOKE;
		} else {
			if (SB_Tag.field)
				SB_FreeTag();
			gGameState = GS_LEAVESPOKE;
		}
		break;
	}
}

void ClearPCLexiReq(int owner, int all)
{
	if (all)
		PCLexicon[owner].top = 0;
	PCLexicon[owner].key = -1;
	gLexiRefresh = 2;
	gLexiInKey[0] = 0;
}

void DrawPCScroll(void)
{
	D6_Bitmap_DrawArea16(gMainLeft, LEXI_X, LEXI_Y, LEXI_W, LEXI_H, gCanvas, LEXI_X, LEXI_Y);
}

void LexiRefresh(void)
{
	Point at;
	Size size;

	if (gLexiRefresh > 0) {
		gLexiRefresh--;
		at.x = LEXI_X;
		at.y = LEXI_Y;
		size.width = LEXI_W;
		size.height = LEXI_H;
		Screen_UpdateArea(at, size);
	}
}

int ReplyReq(int slot, int owner)
{
	int x = LEXI_X, y = LEXI_Y;

	gLexiButtI = slot;
	if (gLexiRefresh)
		D6_Bitmap_DrawArea16(gMainLeft, x, y, LEXI_W, LEXI_H, gCanvas, x, y);
	slot = SetReplyButts(PCReply[owner].actor, slot, owner, x + 2, y + 2);
	DrawReplyWord(PCReply[owner].actor, PCReply[owner].response,
	    PCLexicon[owner].key, owner);
	gLexiButtN = slot - gLexiButtI;
	return slot;
}

void AdvancePCLexicon(int owner, int step)
{
	LexiconRec *request = &PCLexicon[owner];
	int page = request->top / LEXI_ROWS;
	int previous;

	page += step;
	if (page < 0)
		page = 0;
	else if (page > gLexiconListIDX / LEXI_ROWS)
		page = gLexiconListIDX / LEXI_ROWS;
	previous = request->top;
	request->top = page * LEXI_ROWS;
	if (previous != request->top) {
		gLexiRefresh = 2;
		gLexiHiLite = 0;
	}
}

int LexiReq(int slot, int owner)
{
	int x = LEXI_X, y = LEXI_Y;
	char word[256];
	LexiconRec *request;

	gLexiButtI = slot;
	if (gLexiRefresh)
		D6_Bitmap_DrawArea16(gMainLeft, x, y, LEXI_W, LEXI_H, gCanvas, x, y);
	request = &PCLexicon[owner];
	slot = SetLexiButts(slot, owner, x + 2, y + 2);
	word[0] = 0;
	DrawLexiWord(word, request->key, gLexiInKey, owner);
	gLexiButtN = slot - gLexiButtI;
	return slot;
}

int CheckTerminateGameLoop(void)
{
	int i;

	CheckPartyWipe();
	if (gGameState != GS_SPOKE)
		return 1;
	if (gMultiPlayer && !gController) {
		i = PlayerIndex(gLocalPlayer);
		if (i != -1 && SegHoldStatus[i] == SEGHOLD_HOLD)
			return 1;
	}
	if (gSegLoadSeg != gSpokeNumber)
		return 1;
	return 0;
}

void InputKeyStr(int owner, int limit)
{
	char *input;
	LexiconRec *request;
	int row, button, field, slot, cursor, member, restore, key, length, option, selection, finished;

	input = gLexiInKey;
	request = &PCLexicon[owner];
	request->key = -1;
	ClearMouseButtons();
	ClearKeyStates();
	MyKBClear(1);
	gTalkCursorFlag = -1;
	ClearTarget();
	finished = 0;
	option = -1;
	selection = 0;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		member = -1;
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		gLexiHiLite = 0;
		GetMonsterRamping();
		D6ProcessMoveIO(owner);
		D6ProcessSpoke(owner);
		if (gPCReadyMode[owner] == ACTION_DISARM || gPCReadyMode[owner] == ACTION_TRADE) {
			request->key = -1;
			input[0] = 0;
			finished = 1;
		}
		if (gLexiClear) {
			gLexiClear = 0;
			gLexiRefresh = 1;
			gLexiHiLite = 0;
			DrawPCScroll();
		}
		UpdateOps();
		AddOp(OP_LEAVE, 0, spokestr[0]);
		AddOp(OP_OPTIONS, 1, spokestr[1]);
		if (!gMultiPlayer)
			AddOp(OP_SAVEGAME, 2, spokestr[2]);
		else
			AddOp(OP_NONE, 2, NULL);
		nMouseFields = 0;
		slot = PCUpdateCheck(owner, 0);
		while (MyKBHit() && !finished) {
			key = MyKBGet();
			length = strlen(gLexiInKey);
			switch (key) {
			case '\r':
				if (!length && request->key == -1)
					finished = 1;
				else
					SendTalk(owner, -1);
				break;
			case '\b':
				request->key = -1;
				if (length > 0)
					input[length-1] = 0;
				break;
			case 27:
				request->key = -1;
				input[0] = 0;
				finished = 1;
				break;
			default:
				if (key && length < limit && !finished) {
					request->key = -1;
					input[length+1] = 0;
					input[length] = key;
				}
				break;
			}
		}
		cursor = 0;
		DrawCompass(gMonster[owner].rotation[1]);
		if (gMousepos.x < WORLDVIEW_X || gMousepos.y < WORLDVIEW_Y ||
		    gMousepos.x >= WORLDVIEW_X + WORLDVIEW_WIDTH || gMousepos.y >= WORLDVIEW_Y + WORLDVIEW_HEIGHT) {
			cursor = 1;
			ClearTarget();
		}
		if (gDialogYSizeIndex == DIALOGSIZE_LARGE && gMousepos.y >= 289) {
			cursor = 1;
			ClearTarget();
		}
		if (PCReply[owner].active)
			slot = ReplyReq(slot, owner);
		else
			slot = LexiReq(slot, owner);
		if (gMoveArrowFlag)
			slot = MoveArrows(owner, slot);
		DrawMainLip();
		slot = SetModeButtons(owner, slot);
		SetDialogSkull(owner, slot);
		field = ProcessMouseIO(IOMODE_GAME);
		ProcessKeyboardIO(IOMODE_GAME);
		if (gResetRotationFlag) {
			PCCamRotation[owner][0] = 0;
			PCCamRotation[owner][2] = 0;
			gResetRotationFlag = 0;
		}
		MenuBar();
		DrawTargetName(owner, cursor);
		if (!field) {
			if (gTargetId && (gProcButtons & PROCBUTT_LEFT)) {
				gProcButtons &= ~PROCBUTT_LEFT;
				ProcessAction(owner, gTargetId);
				if (gPCReadyMode[owner] == ACTION_DISARM) {
					request->key = -1;
					input[0] = 0;
					finished = 1;
				}
			}
		} else if (BUTT_FIELD(field, gMoveArrowButtI, gMoveArrowButtN)) {
			ClearTarget();
			if (field > 0) {
				button = buttVal[abs(field) - 1];
				if (button == MOVEARROWPIC_SLIDER)
					ScrollCamUD(owner);
			}
		} else if (BUTT_FIELD(field, gModeButtI, gModeButtN)) {
			gTagFlag = 1;
			if (abs(field) != SB_Tag.field) {
				button = abs(field) - 1;
				if (buttVal[button] == HOTKEY_SPECOP)
					strcpy(gTagStr, specOpStr[gPCSpecOpMode[owner]]);
				else
					strcpy(gTagStr, modeOpStr[buttVal[button]]);
				ButtonTag(button, gBallIcon[buttVal[button]][BALL_UP]->size.width / 2, 5, gTagStr);
			}
			if (!gMonster[owner].status && field > 0) {
				slot = 1;
				if (buttVal[abs(field) - 1] == HOTKEY_SPELL)
					slot = CheckSorceryOK(owner);
				if (slot) {
					Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
					hotkeyMODE = buttVal[abs(field) - 1];
					if (hotkeyMODE == HOTKEY_TALK)
						hotkeyMODE = HOTKEY_NONE;
				} else
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			}
		} else if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
			selection = 0;
			if (field > 0) {
				if (gSafeModeOverride) {
					row = buttVal[abs(field) - 1];
					ProcessAction(owner, gPartyI[row] + OBJID_MONSTER);
				} else {
					row = buttVal[abs(field) - 1];
					if (owner == gPartyI[row]) {
						Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
						ClearActionQ(owner);
					} else
						selection = SelectNewPC(owner, gPartyI[row]);
				}
			} else if (gProcButtons & PROCBUTT_RIGHT) {
				gProcButtons &= ~PROCBUTT_RIGHT;
				row = buttVal[abs(field) - 1];
				selection = SelectNewPC(owner, gPartyI[row]);
				if (selection)
					selection |= 2;
			}
			if (selection) {
				member = gPartyI[row];
				request->key = -1;
				input[0] = 0;
				finished = 1;
			}
		} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
			if (field > 0) {
				Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
				button = buttVal[abs(field) - 1];
				gPCNextPress[button] = 200;
				if (button)
					row = PCNextButton(owner);
				else
					row = PCPrevButton(owner);
				if (row != owner) {
					member = row;
					request->key = -1;
					input[0] = 0;
					finished = 1;
				}
			}
		} else if (BUTT_FIELD(field, gOpButtI, gOpButtN)) {
			gTagFlag = 1;
			if (abs(field) != SB_Tag.field) {
				button = abs(field) - 1;
				strcpy(gTagStr, gOpStr[button - gOpButtI]);
				ButtonTag(button, gOpBall[button - gOpButtI][BALL_UP]->size.width / 2, 5, gTagStr);
			}
			if (field > 0) {
				field = abs(field) - 1;
				button = buttVal[field];
				PressOp(field - gOpButtI);
				option = button;
				finished = 1;
			}
		} else if (BUTT_FIELD(field, gScrollButtI, gScrollButtN)) {
			if (field > 0) {
				Audio__WavePlay(sfxHandle[SFX_RQPAGE], 0);
				button = buttVal[abs(field) - 1];
				gScrollPress[button] = 200;
				AdvancePCLexicon(owner, button ? 1 : -1);
			}
		} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
			if (PCReply[owner].active || gPCReadyMode[owner] == ACTION_TALK)
				ProcessLexicon(field, abs(field) - 1 - gLexiButtI);
		} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN))
			ScrollDialog(owner);
		if (gLexiHiLite != gLastHiLite) {
			gLastHiLite = gLexiHiLite;
			if (!gLexiRefresh)
				gLexiRefresh = 1;
		}
		if (hotkeyMODE == HOTKEY_TALK)
			hotkeyMODE = HOTKEY_NONE;
		if (hotkeyMODE != HOTKEY_NONE) {
			request->key = -1;
			input[0] = 0;
			finished = 1;
		}
		if (CheckTerminateGameLoop()) {
			request->key = -1;
			input[0] = 0;
			finished = 1;
		}
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		if (gLexiRefresh > 0) {
			Point pos;
			Size size;

			gLexiRefresh--;
			pos.x = LEXI_X;
			pos.y = LEXI_Y;
			size.width = LEXI_W;
			size.height = LEXI_H;
			Screen_UpdateArea(pos, size);
		}
		D6UpdateWorldView();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	} while (!finished);
	if (SB_Tag.field)
		SB_EraseTag(0);
	gTalkCursorFlag = 0;
	MyKBClear(0);
	ClearKeyStates();
	nMouseFields = 0;
	ClearMouseButtons();
	ClearTarget();
	restore = 1;
	if (gPCReadyMode[owner] == ACTION_DISARM || gPCReadyMode[owner] == ACTION_TRADE) {
		hotkeyMODE = HOTKEY_NONE;
		request->key = -1;
		input[0] = 0;
		if (SB_Tag.field)
			SB_FreeTag();
		restore = 0;
	} else if (hotkeyMODE != HOTKEY_NONE) {
		request->key = -1;
		input[0] = 0;
		if (SB_Tag.field)
			SB_FreeTag();
		if (CheckHOTMODE())
			restore = 0;
	}
	if (restore) {
		if (gTalkReadyMode[owner] != ACTION_SPELL && gTalkReadyMode[owner] != ACTION_USE &&
		    gTalkReadyMode[owner] != ACTION_GIVE && gTalkReadyMode[owner] != ACTION_LATCH &&
		    gTalkReadyMode[owner] != ACTION_SPECOP && gTalkReadyMode[owner] != ACTION_STEAL &&
		    gTalkReadyMode[owner] != ACTION_WIZARDEYE) {
			gTalkReadyMode[owner] = ACTION_FIGHT;
			gTalkReadyData[owner] = 0;
			gTalkReadyTarg[owner] = TARGET_OTHER;
		}
		SetPCReadyMode(owner, gTalkReadyMode[owner], gTalkReadyData[owner], gTalkReadyTarg[owner]);
		gPartyU[owner] = 1;
		SetBallGlow(owner);
		SetActionCursor(owner);
	}
	if (option != -1)
		ExecSystemOption(owner, option);
	if (member != -1) {
		ClearActionQ(member);
		if (member != gPCaop)
			SetPCAOP(member);
		if (selection & 2)
			PCStatusSwitchBox(&pc[gPCaop], gPCaop, gPCaop, PCPAGE_INVENTORY);
	}
}

void SetMonsterWait(int owner, int wait)
{
	if (gMonster[owner].mode == MODE_DISARM) {
		gMonster[owner].mode = MODE_WAIT;
		gMonster[owner].nextMode = MODE_WAIT;
		gMonster[owner].action = 0;
		gMonster[owner].animation = wait;
		gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
		IntrMonsterAnimSet(owner, gMonster[owner].animation, Anim_Ready(owner, ASET_COMBATREADY), -1, -1);
	} else if (gMonster[owner].nextMode == MODE_DISARM) {
		gMonster[owner].nextMode = MODE_WAIT;
		gMonster[owner].action = 0;
		gMonster[owner].animation = wait;
		gMonster[owner].timer = MonsterRampTime(owner) * PHASE_SCALE;
	}
}

int InitTrapDevices(int owner, int type, int difficulty)
{
	int mask = gTrapDevices[type];
	int i, remaining, bit;

	if (!type) {
		remaining = 2 + difficulty / 2;
		if (remaining < 2)
			remaining = 2;
		else if (remaining > TRAPDEV_NUMOF)
			remaining = TRAPDEV_NUMOF;
		mask = 0;
		while (remaining > 0) {
			bit = 1 << Random(TRAPDEV_NUMOF);
			if (!(mask & bit)) {
				remaining--;
				mask |= bit;
			}
		}
	}
	for (i = 0; i < TRAPDEV_NUMOF; i++) {
		deviceState[i] = TRAPDEV_NORMAL;
		deviceFrame[i] = 0;
	}
	return mask;
}

void DrawTrapDevices(void)
{
	int i;
	Point at;

	for (i = 0; i < TRAPDEV_NUMOF; i++) {
		at.x = 448 + 27 * (i % 3);
		at.y = 388 + 27 * (i / 3);
		switch (deviceState[i]) {
		case TRAPDEV_DARK:
			D6_Bitmap_Draw16(gTrapDev[deviceState[i]][i], gCanvas, at);
			break;
		case TRAPDEV_TWEAK:
			if (trapFrameClock > g_frameMS)
				trapFrameClock -= g_frameMS;
			else {
				deviceFrame[i] = (deviceFrame[i] + 1) % deviceMaxFrames[i];
				trapFrameClock = 100;
			}
			if (deviceFrame[i])
				D6_Bitmap_Draw16(gTrapDev[TRAPDEV_NORMAL][i], gCanvas, at);
			else
				D6_Bitmap_Draw16(gTrapDev[deviceState[i]][i], gCanvas, at);
			break;
		case TRAPDEV_GOOD:
			D6_Bitmap_Draw16(gTrapDev[deviceState[i]][i], gCanvas, at);
			break;
		case TRAPDEV_NORMAL:
			D6_Bitmap_Draw16(gTrapDev[deviceState[i]][i], gCanvas, at);
			break;
		}
	}
}

int SetTRAPField(int button, int x, int y, int slot)
{
	Point at;
	int pressed;
	Size size;

	size.width = gTrapButt[button][BUTT_UP]->size.width;
	size.height = gTrapButt[button][BUTT_UP]->size.height;
	at.x = x;
	at.y = y;
	buttX[slot] = x;
	buttY[slot] = y;
	buttVal[slot] = button;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + size.width, buttY[slot] + size.height);

	pressed = 0;
	if (gTrapPress[button] > 0) {
		if (gTrapPress[button] > g_frameMS)
			gTrapPress[button] -= g_frameMS;
		else
			gTrapPress[button] = 0;
		pressed = 1;
	}
	D6_Bitmap_Draw16(gTrapButt[button][pressed], gCanvas, at);
	return slot + 1;
}

int DisarmTrapReq(int slot, int owner, int type, int difficulty, int percent, int refresh)
{
	Point at, size;
	int i, width, stars, color, bar;

	gTrapButtI = slot;
	at.x = WORLDVIEW_X;
	at.y = WORLDVIEW_Y + WORLDVIEW_HEIGHT;
	D6_Bitmap_Draw16(gTrapBack, gCanvas, at);
	if (!type) {
		width = Font_StrWidth(7, spokestr[116]) / 2;
		Text_FGSTR(7, spokestr[116], 382 - width, 375, COLOR_WHITE);
		sprintf(zStr, gTrapName[type], difficulty);
		Text_FGSTR(3, zStr, 329, 398, COLOR_WHITE);
	} else {
		width = Font_StrWidth(7, spokestr[107]) / 2;
		Text_FGSTR(7, spokestr[107], 382 - width, 375, COLOR_WHITE);
		strcpy(zStr, gTrapName[type]);
		Text_FGSTR(3, zStr, 329, 398, COLOR_WHITE);
	}
	stars = difficulty / 3 + 1;
	if (stars < 1)
		stars = 1;
	else if (stars > 8)
		stars = 8;
	for (i = 0; i < stars; i++) {
		size.y = at.y + 41;
		size.x = at.x + 324 - i * 11;
		D6_Bitmap_XDraw16(gTrapStar, gCanvas, size);
	}
	bar = percent * TRAPBAR_WIDTH / 100;
	if (bar > TRAPBAR_WIDTH)
		bar = TRAPBAR_WIDTH;
	else if (bar < 0)
		bar = 0;
	if (bar > 68)
		color = COLOR_GREEN;
	else if (bar > 34)
		color = COLOR_YELLOW;
	else
		color = COLOR_RED;
	if (bar > 0)
		D6_Canvas_FillArea(gCanvas, at.x + 229, at.y + 51, bar, 6, color);
	if (bar < TRAPBAR_WIDTH)
		D6_Canvas_FillArea(gCanvas, at.x + 229 + bar, at.y + 51, TRAPBAR_WIDTH - bar, 6, COLOR_BLACK);
	DrawTrapDevices();
	slot = SetTRAPField(TRAPBUTT_DISARM, at.x + 225, at.y + 66, slot);
	slot = SetTRAPField(TRAPBUTT_BASH, at.x + 264, at.y + 66, slot);
	slot = SetTRAPField(TRAPBUTT_STOP, at.x + 303, at.y + 66, slot);
	gTrapButtN = slot - gTrapButtI;
	DisplayDialogTrapReqText(1);
	if (refresh) {
		size.x = gTrapBack->size.width;
		size.y = gTrapBack->size.height;
		Screen_UpdateArea(at, size);
	}
	return slot;
}

void DisarmTrapLoop(int owner)
{
	long current;
	int trap, difficulty, target, action, result, success, bits;
	int remaining, percent, interval, timeout, skill, row, bit, button;
	int field, member, slot, cursor, index, selection, finished, option;

	SetDialogWindow(DIALOGSIZE_TRAP);
	row = 0;
	while (row < TRAPBUTT_NUMOF)
		gTrapPress[row++] = 0;
	trap = gPCInspectTrap[owner];
	difficulty = gPCInspectBits[owner];
	target = gPCInspectID[owner];
	nMouseFields = 0;
	ClearMouseButtons();
	ClearKeyStates();
	ClearTarget();
	option = -1;
	member = -1;
	selection = 0;
	gPCDisarmLock[owner] = 1;
	percent = 100;
	remaining = 10000;
	trapFrameClock = 100;
	action = 0;
	result = 0;
	success = 0;
	finished = 0;
	bits = InitTrapDevices(owner, trap, difficulty);
	do {
		current = Random(TRAPDEV_NUMOF);
	} while (deviceState[current]);
	while (!finished) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		if (action) {
			percent = remaining * 100 / 10000;
			remaining -= g_frameMS;
			if (percent > 100)
				percent = 100;
			if (percent > 0) {
				deviceState[current] = TRAPDEV_TWEAK;
				if (timeout > g_frameMS)
					timeout -= g_frameMS;
				else {
					timeout = interval;
					trapFrameClock = 100;
					if (action == 2) {
						percent = 0;
						result = TRIPF_FORCE;
						finished = 1;
						if (!bits)
							result = TRIPF_FORCE | TRIPF_OPENED;
					} else if (Random(100) < skill) {
						bit = 1 << current;
						if (bits & bit)
							deviceState[current] = TRAPDEV_GOOD;
						else
							deviceState[current] = TRAPDEV_DARK;
						bits &= ~bit;
						if (bits > 0) {
							do {
								current = Random(TRAPDEV_NUMOF);
							} while (deviceState[current]);
						} else {
							success = 1;
							finished = 1;
						}
					} else if (Random(50) > percent && 100 - skill > Random(100)) {
						percent = 0;
						result = TRIPF_FAILED;
						finished = 1;
					}
				}
			} else {
				percent = 0;
				result = TRIPF_FAILED;
				finished = 1;
			}
		}
		member = -1;
		gTagFlag = 0;
		if (SB_Tag.field)
			SB_EraseTag(0);
		GetMonsterRamping();
		D6ProcessMoveIO(owner);
		D6ProcessSpoke(owner);
		if (gLexiClear) {
			gLexiClear = 0;
			gLexiRefresh = 1;
			gLexiHiLite = 0;
			DrawPCScroll();
			DrawReadyData(owner);
		}
		UpdateOps();
		AddOp(OP_LEAVE, 0, spokestr[0]);
		AddOp(OP_OPTIONS, 1, spokestr[1]);
		if (!gMultiPlayer)
			AddOp(OP_SAVEGAME, 2, spokestr[2]);
		else
			AddOp(OP_NONE, 2, NULL);
		nMouseFields = 0;
		slot = PCUpdateCheck(owner, 0);
		cursor = 0;
		DrawCompass(gMonster[owner].rotation[1]);
		if (gMousepos.x < WORLDVIEW_X || gMousepos.y < WORLDVIEW_Y) {
			cursor = 1;
			ClearTarget();
		} else if (gMousepos.x >= WORLDVIEW_X + WORLDVIEW_WIDTH || gMousepos.y >= WORLDVIEW_Y + WORLDVIEW_HEIGHT) {
			cursor = 1;
			ClearTarget();
		}
		if (gDialogYSizeIndex == DIALOGSIZE_LARGE && gMousepos.y >= 289) {
			cursor = 1;
			ClearTarget();
		}
		gLexiButtI = 0;
		gLexiButtN = 0;
		gTrapButtI = 0;
		gTrapButtN = 0;
		if (PCReply[owner].active)
			slot = ReplyReq(slot, owner);
		else
			slot = DisarmTrapReq(slot, owner, trap, difficulty, action == 2 ? 0 : percent, 1);
		gMoveArrowButtI = 0;
		gMoveArrowButtN = 0;
		DrawMainLip();
		slot = SetModeButtons(owner, slot);
		slot = SetDialogSkull(owner, slot);
		field = ProcessMouseIO(IOMODE_MENU);
		ProcessKeyboardIO(IOMODE_MENU);
		if (gResetRotationFlag) {
			PCCamRotation[owner][0] = 0;
			PCCamRotation[owner][2] = 0;
			gResetRotationFlag = 0;
		}
		DrawTargetName(owner, cursor);
		if (field) {
			if (BUTT_FIELD(field, gModeButtI, gModeButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field) {
					button = abs(field) - 1;
					if (buttVal[button] == HOTKEY_SPECOP)
						strcpy(gTagStr, specOpStr[gPCSpecOpMode[owner]]);
					else
						strcpy(gTagStr, modeOpStr[buttVal[button]]);
					ButtonTag(button, gBallIcon[buttVal[button]][BALL_UP]->size.width / 2, 5, gTagStr);
				}
				if (!gMonster[owner].status && field > 0) {
					slot = 1;
					if (buttVal[abs(field) - 1] == HOTKEY_SPELL)
						slot = CheckSorceryOK(owner);
					if (slot) {
						Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
						hotkeyMODE = buttVal[abs(field) - 1];
					} else
						Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				}
			} else if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
				selection = 0;
				if (field > 0) {
					if (gSafeModeOverride)
						Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
					else {
						row = buttVal[abs(field) - 1];
						if (owner == gPartyI[row]) {
							Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
							ClearActionQ(owner);
						} else
							selection = SelectNewPC(owner, gPartyI[row]);
					}
				} else if (gProcButtons & PROCBUTT_RIGHT) {
					gProcButtons &= ~PROCBUTT_RIGHT;
					row = buttVal[abs(field) - 1];
					selection = SelectNewPC(owner, gPartyI[row]);
					if (selection)
						selection |= 2;
				}
				if (selection) {
					member = gPartyI[row];
					finished = 1;
				}
			} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
				if (field > 0) {
					Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
					button = buttVal[abs(field) - 1];
					gPCNextPress[button] = 200;
					if (button)
						row = PCNextButton(owner);
					else
						row = PCPrevButton(owner);
					if (row != owner) {
						member = row;
						finished = 1;
					}
				}
			} else if (BUTT_FIELD(field, gOpButtI, gOpButtN)) {
				gTagFlag = 1;
				if (abs(field) != SB_Tag.field) {
					index = abs(field) - 1;
					strcpy(gTagStr, gOpStr[index - gOpButtI]);
					ButtonTag(index, gOpBall[index - gOpButtI][BALL_UP]->size.width / 2, 5, gTagStr);
				}
				if (field > 0) {
					field = abs(field) - 1;
					button = buttVal[field];
					PressOp(field - gOpButtI);
					option = button;
					finished = 1;
				}
			} else if (BUTT_FIELD(field, gScrollButtI, gScrollButtN)) {
				if (field > 0) {
					Audio__WavePlay(sfxHandle[SFX_RQPAGE], 0);
					button = buttVal[abs(field) - 1];
					gScrollPress[button] = 200;
				}
			} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
				if (PCReply[owner].active || gPCReadyMode[owner] == ACTION_TALK)
					ProcessLexicon(field, abs(field) - 1 - gLexiButtI);
			} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN))
				ScrollTrapReqDialog(owner, trap, difficulty, percent, action);
			else if (BUTT_FIELD(field, gTrapButtI, gTrapButtN)) {
				if (field > 0) {
					button = buttVal[abs(field) - 1];
					switch (button) {
					case TRAPBUTT_DISARM:
						if (!action) {
							Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
							gTrapPress[TRAPBUTT_DISARM] = 500;
							skill = DisarmSkill(owner, difficulty);
							action = 1;
							timeout = interval = 1200 - skill * 10;
						}
						break;
					case TRAPBUTT_BASH:
						if (!action) {
							Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
							gTrapPress[TRAPBUTT_BASH] = 500;
							NetMsg_SFX_Ex(SFX_FALL_2, SFXKIND_MONSTER, owner, 0);
							NetMsg_SFX_Ex(bashSfx[Random(8)], SFXKIND_MONSTER, owner, 0);
							action = 2;
							skill = pc[owner].ability[ABILITY_STRENGTH] * 3;
							skill += pc[owner].ability[ABILITY_STRENGTH] / 2;
							if (pc[owner].role == ROLE_BARBARIAN)
								skill += pc[owner].ability[ABILITY_STRENGTH];
							if (pc[owner].role == ROLE_WARRIOR)
								skill += pc[owner].ability[ABILITY_STRENGTH] / 2;
							skill += (ClassExpLevel(&pc[owner], ROLE_BARBARIAN) - difficulty) * 3;
							timeout = interval = 1200;
							for (current = 0; current < TRAPDEV_NUMOF; current++) {
								if (!deviceState[current] && Random(100) < skill) {
									bit = 1 << current;
									if (bits & bit)
										deviceState[current] = TRAPDEV_GOOD;
									else
										deviceState[current] = TRAPDEV_DARK;
									bits &= ~bit;
								}
							}
						}
						break;
					case TRAPBUTT_STOP:
						if (action != 2 && !finished) {
							Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
							gTrapPress[TRAPBUTT_STOP] = 500;
							finished = -1;
						}
						break;
					}
				}
			}
		}
		if (hotkeyMODE != HOTKEY_NONE)
			finished = 1;
		if (gMonster[owner].status)
			finished = 1;
		if (!gPCDisarmLock[owner])
			finished = 1;
		if (CheckTerminateGameLoop())
			finished = 1;
		if (SB_Tag.field) {
			if (!gTagFlag)
				SB_FreeTag();
			else
				SB_DrawTag(1);
		}
		UpdateRefList();
		LexiRefresh();
		D6UpdateWorldView();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	if (result)
		NetMsg_DISARMTRAP(owner, target, trap, result);
	else if (success)
		NetMsg_DISARMTRAP(owner, target, action == 2 ? 0 : trap, 0);
	gDrawMain = 1;
	gLexiClear = 1;
	SetDialogWindow(DIALOGSIZE_SMALL);
	gPCDisarmLock[owner] = 0;
	if (SB_Tag.field)
		SB_EraseTag(0);
	gTalkCursorFlag = 0;
	nMouseFields = 0;
	ClearKeyStates();
	ClearMouseButtons();
	ClearTarget();
	slot = 1;
	if (hotkeyMODE != HOTKEY_NONE) {
		if (SB_Tag.field)
			SB_FreeTag();
		if (CheckHOTMODE())
			slot = 0;
	}
	if (slot) {
		if (gTalkReadyMode[owner] != ACTION_SPELL && gTalkReadyMode[owner] != ACTION_USE &&
		    gTalkReadyMode[owner] != ACTION_GIVE && gTalkReadyMode[owner] != ACTION_LATCH &&
		    gTalkReadyMode[owner] != ACTION_SPECOP && gTalkReadyMode[owner] != ACTION_STEAL &&
		    gTalkReadyMode[owner] != ACTION_WIZARDEYE) {
			gTalkReadyMode[owner] = ACTION_FIGHT;
			gTalkReadyData[owner] = 0;
			gTalkReadyTarg[owner] = TARGET_OTHER;
		}
		SetPCReadyMode(owner, gTalkReadyMode[owner], gTalkReadyData[owner], gTalkReadyTarg[owner]);
		gPartyU[owner] = 1;
		SetBallGlow(owner);
		SetActionCursor(owner);
	}
	SetMonsterWait(owner, 173);
	if (option != -1)
		ExecSystemOption(owner, option);
	if (member != -1) {
		ClearActionQ(member);
		if (member != gPCaop)
			SetPCAOP(member);
		if (selection & 2)
			PCStatusSwitchBox(&pc[gPCaop], gPCaop, gPCaop, PCPAGE_INVENTORY);
	}
}

int TargetPointerType(int owner, int target, int *blocked)
{
	int item, active, spell, id, object, alternate, kind;

	id = target & OBJID_INDEX;
	if (target & OBJID_SHIPWHEEL) {
		if (gMonster[id].definition->flags & MONREC_WARSHIP)
			return PTRTYPE_BLUETARGET;
		return PTRTYPE_NOBLUETARGET;
	}
	active = 1;
	*blocked = 0;
	spell = -1;
	kind = MAGIC_BAD;
	switch (gPCReadyMode[owner]) {
	case ACTION_FIGHT:
	case ACTION_STEAL:
		kind = MAGIC_BAD;
		break;
	case ACTION_SPELL:
		spell = gMonster[owner].selectedSpell;
		kind = GoodBadMagic(gMonster[owner].selectedSpell);
		break;
	case ACTION_USE:
		item = gMonster[owner].selectedItem;
		object = pc[owner].inventory[item].id;
		if (object) {
			if (pc[owner].inventory[item].enchant.spell > 0) {
				spell = ItemSpell(pc[owner].inventory[item].enchant.spell);
				kind = GoodBadMagic(spell);
			} else
				kind = MAGIC_BAD;
		}
		break;
	case ACTION_LATCH:
		kind = -1;
		break;
	case ACTION_SPECOP:
		switch (gPCSpecOpMode[owner]) {
		case SPECOP_DRAGONFIRE:
			break;
		case SPECOP_EVILEYE:
			break;
		case SPECOP_VAMPIREBREATH:
			break;
		case SPECOP_VAMPIREBITE:
			break;
		case SPECOP_SHADOWCLOAK:
			kind = MAGIC_GOOD;
			break;
		}
		break;
	case ACTION_GIVE:
		kind = MAGIC_GOOD;
		break;
	case ACTION_TALK:
		kind = MAGIC_GOOD;
		break;
	case ACTION_TRADE:
		kind = MAGIC_GOOD;
		break;
	case ACTION_DISARM:
		break;
	case ACTION_WIZARDEYE:
		kind = MAGIC_BAD;
		break;
	}
	if (kind)
		alternate = 1;
	else
		alternate = 0;
	if (target & OBJID_MONSTER) {
		if (kind == MAGIC_CHEST)
			active = 0;
		else if (gPCReadyMode[owner] == ACTION_DISARM)
			active = 0;
		else if (gPCReadyMode[owner] == ACTION_LATCH) {
			if (gMonster[id].status == STATUS_OK || gMonster[id].status == STATUS_INANIMATE)
				active = 0;
		} else if (id == owner) {
			if (gPCReadyTarg[owner] == TARGET_OTHER)
				active = 0;
		} else if (id < MAX_PC) {
			if (gPCReadyTarg[owner] == TARGET_SELF)
				active = 0;
			if (gSafeMode > SAFEMODE_DEATHMATCH && (kind == MAGIC_BAD || kind == -1) && (gSafeMode > SAFEMODE_PCGUARD || !gSafeModeOverride)) {
				active = 0;
				*blocked = 1;
			}
		} else {
			if (gMonster[id].definition->flags & MONREC_WARSHIP)
				return PTRTYPE_BLUETARGET;
			if (gMonster[id].definition->flags & MONREC_RAFT)
				return PTRTYPE_BLUETARGET;
			if (gMonster[id].definition->flags & MONREC_SHIPWRECK)
				return PTRTYPE_NOBLUETARGET;
			if (gMonster[id].definition->flags & MONREC_MOUNT)
				return PTRTYPE_BLUETARGET;
			if (gSafeMode > SAFEMODE_DEATHMATCH) {
				if (gMonster[id].npc && !(gNpcMBits[gMonster[id].npcId] & NPCMBIT_NOSAFEMODE) &&
				    gMonster[id].npc->enemy == -1 && !kind && !gSafeModeOverride) {
					active = 0;
					*blocked = 1;
				}
				if (kind != MAGIC_BAD && kind != MAGIC_GOOD && kind != MAGIC_LEECH && !gSafeModeOverride) {
					active = 0;
					*blocked = 1;
				}
			}
			if (gPCReadyTarg[owner] == TARGET_SELF) {
				active = 0;
				*blocked = 0;
			}
		}
		if (gMonster[id].status >= STATUS_DEAD && gPCReadyMode[owner] != ACTION_LATCH && gPCReadyMode[owner] != ACTION_STEAL &&
		    (spell == -1 || gSpellData[spell].goodBad != MAGIC_RAISE)) {
			active = 0;
			*blocked = 0;
		}
	} else if (target & OBJID_ITEM) {
		if (target & OBJID_MISSILE)
			return PTRTYPE_NOBLUETARGET;
		return PTRTYPE_BLUETARGET;
	} else if (target & OBJID_PROP) {
		if (gPCReadyMode[owner] == ACTION_LATCH)
			return PTRTYPE_BLUETARGET;
		if (Prop[gTerrObjData[id]]->flags & PROPF_CHEST)
			return PTRTYPE_BLUETARGET;
		if (Prop[gTerrObjData[id]]->flags & PROPF_SWITCH)
			return PTRTYPE_BLUETARGET;
		if (Prop[gTerrObjData[id]]->flags & PROPF_SMASH)
			return PTRTYPE_TARGET;
		if (Prop[gTerrObjData[id]]->flags & PROPF_FOUNTAIN)
			return PTRTYPE_BLUETARGET;
		alternate = 1;
		active = 0;
	} else if (target & TARGET_BSPENTITY)
		return PTRTYPE_BLUETARGET;
	if (active) {
		if (!alternate)
			return PTRTYPE_TARGET;
		return PTRTYPE_BLUETARGET;
	}
	if (!alternate)
		return PTRTYPE_NOTARGET;
	return PTRTYPE_NOBLUETARGET;
}

void DrawTargetName(int owner, int defaultCursor)
{
	char status[80], name[80];
	int w, monster, id, type, blocked, y, x;
	int scale, h, color, fill, mx, barColor;
	Size size;
	Point pos;

	if (!gTargetId || gMouseFreeze) {
noTarget:
		if (gMouseSetFreeze) {
			if (gMouseSetFreeze != gMouseFreezeMode) {
				gMouseFreeze = 1;
				gMouseFreezePos.x = gMousepos.x;
				gMouseFreezePos.y = gMousepos.y;
				gMouseFreezeMode = gMouseSetFreeze;
				switch (gMouseFreezeMode) {
				case 2:
					UseMousePointer(mousePtr[MPTR_WALK]);
					break;
				case 1:
					UseMousePointer(mousePtr[MPTR_LOOK]);
					break;
				}
				gSpecialPointer = SPECPTR_FREEZE;
			}
		} else if (!gMouseFreeze) {
			if (defaultCursor) {
				if (gSpecialPointer != SPECPTR_POINT) {
					UseMousePointer(mousePtr[MPTR_POINT]);
					gSpecialPointer = SPECPTR_POINT;
				}
			} else if (gSpecialPointer) {
				SetActionCursor(owner);
				gSpecialPointer = SPECPTR_NONE;
			}
		}
		return;
	}

	monster = 0;
	id = gTargetId & OBJID_INDEX;
	status[0] = name[0] = 0;
	if (gTargetId & OBJID_SHIPWHEEL)
		strcpy(name, spokestr[7]);
	else if (gTargetId & OBJID_MONSTER) {
		if (gMonster[id].definition && (gMonster[id].definition->flags & MONREC_WARSHIP))
			goto noTarget;
		strcpy(name, MyName(id));
		monster = 1;
		if (gMonster[id].status >= STATUS_DEAD)
			strcpy(status, spokestr[8]);
		else if (gMonster[id].status == STATUS_STONE)
			strcpy(status, spokestr[9]);
		else if (gMonster[id].affliction[AFFLICT_PARALYZED])
			strcpy(status, spokestr[10]);
		else if (gMonster[id].affliction[AFFLICT_ASLEEP])
			strcpy(status, spokestr[11]);
	} else if (gTargetId & OBJID_ITEM)
		strcpy(name, Item[gTerrObjData[id]].alternateName);
	else if (gTargetId & OBJID_PROP) {
		if (!(Prop[gTerrObjData[id]]->flags & PROPF_SELECT))
			goto noTarget;
		strcpy(name, Prop[gTerrObjData[id]]->name);
	}
	if (gTargetId & TARGET_BSPENTITY) {
		GetBspEntityName((gTargetId & OBJID_INDEX) + TARGET_BSP(gTargetId) * 100000, name);
		if (!name[0])
			goto noTarget;
	}

	type = TargetPointerType(owner, gTargetId, &blocked);
	color = COLOR_WHITE;
	if ((type == PTRTYPE_NOBLUETARGET || type == PTRTYPE_NOTARGET) && blocked) {
		strcpy(status, spokestr[159]);
		color = type == PTRTYPE_NOBLUETARGET ? COLOR_BLUE : COLOR_RED;
	}

	if (gSpecialPointer != SPECPTR_TARGET || type != gLastTargetType) {
		switch (type) {
		case PTRTYPE_TARGET:
			UseMousePointer(mousePtr[MPTR_TARGET]);
			break;
		case PTRTYPE_BLUETARGET:
			UseMousePointer(mousePtr[MPTR_BLUETARGET]);
			break;
		case PTRTYPE_NOTARGET:
			UseMousePointer(mousePtr[MPTR_NOTARGET]);
			break;
		case PTRTYPE_NOBLUETARGET:
			UseMousePointer(mousePtr[MPTR_NOBLUETARGET]);
			break;
		}
		gLastTargetType = type;
		gSpecialPointer = SPECPTR_TARGET;
	}

	if (!name[0])
		return;
	UpperAllName(name);
	mx = gMousepos.x;
	y = gMousepos.y;
	w = Font_StrWidth(4, name);
	x = mx - w / 2;
	y += 20;
	if (x < NAMETAG_X0)
		x = NAMETAG_X0;
	else if (x + w >= NAMETAG_X1)
		x = NAMETAG_X1 - w;

	h = 4;
	if (monster)
		h = 12;
	if (status[0])
		h += 11;
	if (y < 4)
		y = 4;
	else if (y + 10 + h >= 370)
		y = 360 - h;

	if (g_CardFlag) {
		size.width = w;
		size.height = Font_Height(4);
		D6_Canvas_FillArea(gCanvas, x, y, size.width, size.height, COLOR_KEY);
		pos.x = x;
		pos.y = y;
		Card_OverlayArea(pos, size);
	}
	Text_FGSGSTR(4, name, x, y, COLOR_WHITE, COLOR_BLACK);
	if (!monster)
		return;

	fill = gMonster[id].maxHP;
	w = fill / 4;
	if (w < 12)
		w = 12;
	else if (w > 50)
		w = 50;

	scale = w;
	fill = gMonster[id].currentHP * scale / gMonster[id].maxHP;
	if (fill <= 0) {
		if (gMonster[id].currentHP > 0)
			fill = 1;
		else
			fill = 0;
	} else if (fill > w) {
		fill = w;
	}

	scale = gMonster[id].maxHP / 3;
	barColor = COLOR_RED;
	if (gMonster[id].currentHP > scale)
		barColor = COLOR_YELLOW;
	if (gMonster[id].currentHP > scale * 2)
		barColor = COLOR_GREEN;

	x = mx - w / 2;
	if (x - 1 < NAMETAG_X0)
		x = NAMETAG_X0 + 1;
	else if (x + w + 1 >= NAMETAG_X1)
		x = NAMETAG_X1 - w - 1;
	y += 13;
	D6_Canvas_FillArea(gCanvas, x - 1, y - 1, w + 2, 5, COLOR_BLACK);
	if (fill > 0)
		D6_Canvas_FillArea(gCanvas, x, y, fill, 3, barColor);
	if (g_CardFlag) {
		pos.x = x - 1;
		pos.y = y - 1;
		size.width = w + 2;
		size.height = 5;
		Card_OverlayArea(pos, size);
	}

	if (status[0]) {
		w = Font_StrWidth(4, status);
		x = mx - w / 2;
		y += 6;
		if (x < NAMETAG_X0)
			x = NAMETAG_X0;
		else if (x + w >= NAMETAG_X1)
			x = NAMETAG_X1 - w;
		if (g_CardFlag && w) {
			size.width = w;
			size.height = Font_Height(4);
			D6_Canvas_FillArea(gCanvas, x, y, size.width, size.height, COLOR_KEY);
			pos.x = x;
			pos.y = y;
			Card_OverlayArea(pos, size);
		}
		Text_FGSGSTR(4, status, x, y, color, COLOR_BLACK);
	}
}

int RosterPointerType(int owner, int member, int *enabled)
{
	int alternate, object, kind, active, item, spell;

	*enabled = 0;
	spell = -1;
	active = 1;
	kind = MAGIC_BAD;
	switch (gPCReadyMode[owner]) {
	case ACTION_FIGHT:
	case ACTION_STEAL:
		kind = MAGIC_BAD;
		active = 0;
		break;
	case ACTION_SPELL:
		spell = gMonster[owner].selectedSpell;
		kind = GoodBadMagic(gMonster[owner].selectedSpell);
		break;
	case ACTION_USE:
		item = gMonster[owner].selectedItem;
		object = pc[owner].inventory[item].id;
		if (object && pc[owner].inventory[item].enchant.spell > 0) {
			spell = ItemSpell(pc[owner].inventory[item].enchant.spell);
			kind = GoodBadMagic(spell);
		}
		break;
	case ACTION_LATCH:
		kind = -1;
		active = 0;
		break;
	case ACTION_SPECOP:
		switch (gPCSpecOpMode[owner]) {
		case SPECOP_DRAGONFIRE:
		case SPECOP_EVILEYE:
		case SPECOP_VAMPIREBREATH:
		case SPECOP_VAMPIREBITE:
			active = 0;
			break;
		case SPECOP_SHADOWCLOAK:
			kind = MAGIC_GOOD;
			break;
		}
		break;
	case ACTION_GIVE:
		kind = MAGIC_GOOD;
		break;
	case ACTION_TALK:
		kind = MAGIC_GOOD;
		break;
	case ACTION_TRADE:
		kind = MAGIC_GOOD;
		active = 0;
		break;
	case ACTION_DISARM:
	case ACTION_WIZARDEYE:
		active = 0;
		break;
	}
	if (kind)
		alternate = 1;
	else
		alternate = 0;
	if (kind == MAGIC_CHEST)
		active = 0;
	else if (gPCReadyMode[owner] == ACTION_DISARM)
		active = 0;
	else if (gPCReadyMode[owner] == ACTION_LATCH)
		active = 0;
	else if (owner == member) {
		if (gPCReadyTarg[owner] == TARGET_OTHER)
			active = 0;
	} else if (member < MAX_PC) {
		if (gPCReadyTarg[owner] == TARGET_SELF)
			active = 0;
		if (gSafeMode > SAFEMODE_DEATHMATCH && (kind == MAGIC_BAD || kind == -1) && (gSafeMode > SAFEMODE_PCGUARD || !gSafeModeOverride))
			active = 0;
	} else
		active = 0;

	if (gMonster[member].status >= STATUS_DEAD && (spell == -1 || gSpellData[spell].goodBad != MAGIC_RAISE))
		active = 0;

	if (gSafeModeOverride) {
		if (active) {
			if (!alternate)
				return PTRTYPE_TARGET;
			return PTRTYPE_BLUETARGET;
		}
		if (!alternate)
			return PTRTYPE_NOTARGET;
		return PTRTYPE_NOBLUETARGET;
	}
	if (active)
		*enabled = 1;
	if (!alternate)
		return -1;
	return -2;
}

void DrawRosterTargetName(int owner, int member, int selected, int defaultCursor)
{
	int barX, barY, frameH;
	char *hintText;
	int minWidth;
	char status[80];
	int color, statusBoxY, statusBoxX, nameBoxW;
	char *statusText;
	int labelColor, frameY, barW, hintBoxY, barColor;
	int frameX, frameColor, hintBoxW, hintBoxX, nameBoxH;
	char name[80];
	int nameBoxY, statusBoxW, barH;
	int hintColor, actionColor, nameColor, enabled, hintBoxH;
	char hint[80];
	int mx, x, y, w, height, anchorX, frameW;
	int extentX, fill, third, statusColor, type;
	char *nameText;
	int nameBoxX, left, top, bottom, minLeft, statusBoxH;

	name[0] = 0;
	status[0] = 0;
	hint[0] = 0;
	strcpy(name, MyName(member));
	if (gMonster[member].status >= STATUS_DEAD)
		strcpy(status, spokestr[8]);
	else if (gMonster[member].status == STATUS_STONE)
		strcpy(status, spokestr[9]);
	else if (gMonster[member].affliction[AFFLICT_PARALYZED])
		strcpy(status, spokestr[10]);
	else if (gMonster[member].affliction[AFFLICT_ASLEEP])
		strcpy(status, spokestr[11]);
	else
		sprintf(status, "%d%c%d", gMonster[member].currentHP, '/', gMonster[member].maxHP);

	type = RosterPointerType(owner, member, &enabled);
	statusColor = COLOR_WHITE;
	hintColor = COLOR_RED;
	if (type < 0) {
		if (selected && enabled)
			strcpy(hint, spokestr[159]);
		else if (owner == member) {
			strcpy(hint, spokestr[161]);
			hintColor = COLOR_BRIGHTGOLD;
		} else if (!gMonster[member].mode || gMonster[member].mode == MODE_MOVE) {
			strcpy(hint, spokestr[160]);
			hintColor = COLOR_BRIGHTGOLD;
		}
	}
	if (type >= 0) {
		if (gSpecialPointer != SPECPTR_TARGET || type != gLastTargetType) {
			switch (type) {
			case PTRTYPE_TARGET:
				UseMousePointer(mousePtr[MPTR_TARGET]);
				break;
			case PTRTYPE_BLUETARGET:
				UseMousePointer(mousePtr[MPTR_BLUETARGET]);
				break;
			case PTRTYPE_NOTARGET:
				UseMousePointer(mousePtr[MPTR_NOTARGET]);
				break;
			case PTRTYPE_NOBLUETARGET:
				UseMousePointer(mousePtr[MPTR_NOBLUETARGET]);
				break;
			}
			gLastTargetType = type;
			gSpecialPointer = SPECPTR_TARGET;
		}
	} else if (defaultCursor && gSpecialPointer != SPECPTR_POINT) {
		UseMousePointer(mousePtr[MPTR_POINT]);
		gSpecialPointer = SPECPTR_POINT;
	}

	if (!name[0])
		return;
	UpperAllName(name);
	mx = gMousepos.x;
	y = gMousepos.y;
	minWidth = Font_StrWidth(4, spokestr[159]);
	minLeft = mx - minWidth / 2;
	if (minLeft < ROSTERTAG_X0)
		minLeft = ROSTERTAG_X0;
	else if (minLeft + minWidth >= ROSTERTAG_X1)
		minLeft = ROSTERTAG_X1 - minWidth;

	w = Font_StrWidth(4, name);
	x = mx - w / 2;
	y += 22;
	if (x < ROSTERTAG_X0)
		x = ROSTERTAG_X0;
	else if (x + w >= ROSTERTAG_X1)
		x = ROSTERTAG_X1 - w;
	height = 23;
	if (hint[0])
		height = 32;
	if (y < 4)
		y = 4;
	else if (y + height >= 478)
		y = 478 - height;
	nameBoxX = x;
	nameText = name;
	nameBoxY = y;
	nameBoxH = Font_Height(4);
	nameBoxW = w;
	nameColor = COLOR_WHITE;

	extentX = gMonster[member].maxHP / 4;
	if (extentX < 12)
		extentX = 12;
	else if (extentX > 50)
		extentX = 50;

	fill = gMonster[member].currentHP * extentX / gMonster[member].maxHP;
	if (fill <= 0) {
		if (gMonster[member].currentHP > 0)
			fill = 1;
		else
			fill = 0;
	} else if (fill > extentX) {
		fill = extentX;
	}

	third = gMonster[member].maxHP / 3;
	color = COLOR_RED;
	if (gMonster[member].currentHP > third)
		color = COLOR_YELLOW;
	if (gMonster[member].currentHP > third * 2)
		color = COLOR_GREEN;

	anchorX = mx - extentX / 2;
	if (anchorX - 1 < ROSTERTAG_X0)
		anchorX = ROSTERTAG_X0 + 1;
	else if (anchorX + extentX + 1 >= ROSTERTAG_X1)
		anchorX = ROSTERTAG_X1 - extentX - 1;
	y += 11;
	frameX = anchorX - 1;
	frameY = y - 1;
	frameW = extentX + 2;
	frameH = 5;
	frameColor = COLOR_BLACK;
	barW = 0;
	if (fill > 0) {
		barX = anchorX;
		barY = y;
		barW = fill;
		barH = 3;
		barColor = color;
	}

	statusBoxW = 0;
	if (status[0]) {
		w = Font_StrWidth(4, status);
		x = mx - w / 2;
		y += 4;
		if (x < ROSTERTAG_X0)
			x = ROSTERTAG_X0;
		else if (x + w >= ROSTERTAG_X1)
			x = ROSTERTAG_X1 - w;
		statusBoxX = x;
		statusText = status;
		statusBoxY = y;
		statusBoxH = Font_Height(4);
		statusBoxW = w;
		labelColor = statusColor;
	}

	hintBoxW = 0;
	if (hint[0]) {
		w = Font_StrWidth(4, hint);
		x = mx - w / 2;
		y += 9;
		if (x < ROSTERTAG_X0)
			x = ROSTERTAG_X0;
		else if (x + w >= ROSTERTAG_X1)
			x = ROSTERTAG_X1 - w;
		hintBoxX = x;
		hintText = hint;
		hintBoxY = y;
		hintBoxH = Font_Height(4);
		hintBoxW = w;
		actionColor = hintColor;
	}

	left = nameBoxX;
	top = nameBoxY;
	extentX = left + nameBoxW;
	bottom = top + nameBoxH;
	if (frameX < left)
		left = frameX;
	if (top > frameY)
		top = frameY;
	if (extentX < frameX + frameW)
		extentX = frameX + frameW;
	if (bottom < frameY + frameH)
		bottom = frameY + frameH;
	if (barW) {
		if (left > barX)
			left = barX;
		if (top > barY)
			top = barY;
		if (extentX < barX + barW)
			extentX = barX + barW;
		if (bottom < barY + barH)
			bottom = barY + barH;
	}
	if (statusBoxW) {
		if (left > statusBoxX)
			left = statusBoxX;
		if (top > statusBoxY)
			top = statusBoxY;
		if (extentX < statusBoxX + statusBoxW)
			extentX = statusBoxX + statusBoxW;
		if (bottom < statusBoxY + statusBoxH)
			bottom = statusBoxY + statusBoxH;
	}
	if (hintBoxW) {
		if (left > hintBoxX)
			left = hintBoxX;
		if (top > hintBoxY)
			top = hintBoxY;
		if (extentX < hintBoxX + hintBoxW)
			extentX = hintBoxX + hintBoxW;
		if (bottom < hintBoxY + hintBoxH)
			bottom = hintBoxY + hintBoxH;
	}
	if (left > minLeft)
		left = minLeft;
	if (extentX < minLeft + minWidth)
		extentX = minLeft + minWidth;
	w = extentX - left + 1;
	height = bottom - top + 1;
	if (left + w > SCREEN_WIDTH)
		w = SCREEN_WIDTH - left;
	if (top + height > SCREEN_HEIGHT)
		height = SCREEN_HEIGHT - top;

	SB_MakeTagArea(-1, left, top, w, height);

	anchorX = left + w / 2;
	x = anchorX - nameBoxW / 2;
	Text_FGSGSTR(4, nameText, x, nameBoxY, nameColor, COLOR_BLACK);
	x = anchorX - frameW / 2;
	D6_Canvas_FillArea(gCanvas, x, frameY, frameW, frameH, frameColor);
	if (barW) {
		x = anchorX - barW / 2;
		D6_Canvas_FillArea(gCanvas, x, barY, barW, barH, barColor);
	}
	if (status[0]) {
		x = left + w / 2 - statusBoxW / 2;
		Text_FGSGSTR(4, statusText, x, statusBoxY, labelColor, COLOR_BLACK);
	}
	if (hint[0]) {
		x = left + w / 2 - hintBoxW / 2;
		Text_FGSGSTR(4, hintText, x, hintBoxY, actionColor, COLOR_BLACK);
	}
	SB_DoneTagArea(1);
}

int SetRosterPointer(int action, int defaultCursor)
{
	int valid, row, selected;

	if (gMouseFreeze)
		return 0;
	if (!action)
		return 0;

	valid = 0;
	if (BUTT_FIELD(action, gDragButtI, gDragButtN))
		valid = 1;
	if (BUTT_FIELD(action, gPartyButtI, gPartyButtN))
		valid = 1;
	if (!valid)
		return 0;

	selected = 0;
	row = buttVal[abs(action) - 1];
	if (row < 0 || row >= gPartyN)
		return 0;
	if (!gSafeModeOverride) {
		if (gPCaop == gPartyI[row])
			selected = 1;
		else
			selected = MaybeSelectNewPC(gPCaop, gPartyI[row]);
	}
	DrawRosterTargetName(gPCaop, gPartyI[row], selected, defaultCursor);
	return 1;
}

void MenuBar(void)
{
	Point at;
	Size size;
	int x, y, z, hour, minute;

	if (!gMenuBarFlag || gLatchItem != -1 || gLatchMon != -1)
		return;
	at.x = 104;
	at.y = 298;
	size.width = 120;
	size.height = 72;
	D6_Canvas_FillArea(gCanvas, at.x, at.y, size.width, size.height, COLOR_DARKGREEN);
	D6_Canvas_OutLArea(gCanvas, at.x, at.y, size.width, size.height, COLOR_WHITE);
	x = gMonster[gCamMan].position[0];
	y = gMonster[gCamMan].position[1];
	z = gMonster[gCamMan].position[2];
	sprintf(zStr, "X: %d.%d", x / TILE_SIZE, x % TILE_SIZE);
	Text_FGSTR(3, zStr, at.x + 2, at.y + 4, COLOR_WHITE);
	sprintf(zStr, "Y: %d.%d", z / TILE_SIZE, z % TILE_SIZE, y);
	Text_FGSTR(3, zStr, at.x + 2, at.y + 14, COLOR_WHITE);
	sprintf(zStr, "Elev: %d  View: %d", y, gViewDist);
	Text_FGSTR(3, zStr, at.x + 2, at.y + 24, COLOR_WHITE);
	hour = gWorldClock / 100 % 12;
	if (!hour)
		hour = 12;
	minute = gWorldClock % 100;
	sprintf(zStr, "%02d:%02d%sM  %d", hour, minute, gWorldClock < 1200 ? "A" : "P", (int)gCamera->angle[1]);
	Text_FGSTR(3, zStr, at.x + 2, at.y + 34, COLOR_WHITE);
	if (g_PixColor_ACTIVE)
		sprintf(zStr, "CPU: %4d %s%s", g_frameMS, gDebugFlag ? "DB" : "", s_pixCalc_ACTIVE ? "*" : "");
	else
		sprintf(zStr, "CPU: %4d %s%s", g_frameMS, gDebugFlag ? "DB" : "", menubar_remap ? "*" : "");
	menubar_remap = 0;
	Text_FGSTR(3, zStr, at.x + 2, at.y + 44, COLOR_WHITE);
	sprintf(zStr, "MOUSE: %d,%d %d%d%d%d", gMousepos.x, gMousepos.y,
		(gProcButtons & PROCBUTT_LEFT) != 0, (gProcButtons & PROCBUTT_RIGHT) != 0, (gProcButtons & PROCBUTT_LEFTHELD) != 0, (gProcButtons & PROCBUTT_RIGHTHELD) != 0);
	Text_FGSTR(3, zStr, at.x + 2, at.y + 54, COLOR_WHITE);
	if (g_CardFlag)
		Card_OverlayArea(at, size);
	else
		Screen_UpdateArea(at, size);
}

void GetEntryPosition(void)
{
	switch (gSpokeNumber) {
	case SPOKE_OUTDOOR0:
		switch (gSpokeEntryNum) {
		case 0:
			Entry_X = 217600;
			Entry_Z = 83456;
			Entry_Y = 0;
			Entry_Dir = ANGLE_90;
			break;
		case 1:
			Entry_X = 185856;
			Entry_Z = 74240;
			Entry_Y = 0;
			Entry_Dir = ANGLE_270;
			break;
		case 2:
			Entry_X = 10752;
			Entry_Z = 281600;
			Entry_Y = 7168;
			Entry_Dir = ANGLE_90;
			break;
		}
		break;
	case SPOKE_CRYPT:
		Entry_X = 290304;
		Entry_Z = 152320;
		Entry_Y = 2080;
		Entry_Dir = ANGLE_90;
		break;
	case SPOKE_TEMPLE:
		Entry_X = 345600;
		Entry_Z = 307712;
		Entry_Y = 5160;
		Entry_Dir = ANGLE_270;
		break;
	case SPOKE_OUTDOOR1:
		switch (gSpokeEntryNum) {
		case 1:
			Entry_X = 284160;
			Entry_Z = 10752;
			Entry_Y = 1090;
			Entry_Dir = ANGLE_270;
			break;
		case 0:
			Entry_X = 7954;
			Entry_Z = 284160;
			Entry_Y = 3072;
			Entry_Dir = ANGLE_90;
			break;
		}
		break;
	case SPOKE_SHURU:
		Entry_X = 113152;
		Entry_Z = 110592;
		Entry_Y = 1024;
		Entry_Dir = 0;
		break;
	case SPOKE_MINES:
		Entry_X = 131072;
		Entry_Z = 128000;
		Entry_Y = -2816;
		Entry_Dir = ANGLE_90;
		break;
	case SPOKE_PRISON:
		Entry_X = 215808;
		Entry_Z = 146176;
		Entry_Y = -15104;
		Entry_Dir = 0;
		break;
	case SPOKE_CAVES:
		Entry_X = 180736;
		Entry_Z = 117248;
		Entry_Y = -2048;
		Entry_Dir = 0;
		break;
	case SPOKE_LICH:
		Entry_X = 109568;
		Entry_Z = 154112;
		Entry_Y = 1024;
		Entry_Dir = 0;
		break;
	case SPOKE_SUNKEN:
		Entry_X = 211456;
		Entry_Z = 147456;
		Entry_Y = -2304;
		Entry_Dir = 0;
		break;
	case SPOKE_SHRINE:
		Entry_X = 224256;
		Entry_Z = 209920;
		Entry_Y = -5120;
		Entry_Dir = ANGLE_180;
		break;
	case SPOKE_OUTDOOR2:
		Entry_X = 382976;
		Entry_Z = 25600;
		Entry_Y = 1024;
		Entry_Dir = ANGLE_270;
		break;
	case SPOKE_PYRAMID:
		Entry_X = 170496;
		Entry_Z = 139776;
		Entry_Y = -5376;
		Entry_Dir = 0;
		break;
	}
}

void AssignPartyCamera(int player)
{
	vec3_t candidate, test;
	void *place;
	float x, y, z;
	int i, j, base, angle, distance = 1280, found, bsp;

	GetEntryPosition();
	base = Entry_Dir;
	angle = (base + ANGLE_180) & ANGLE_MASK;
	x = Entry_X + gSin[angle] * 1280.0f;
	y = Entry_Y;
	z = Entry_Z + gCos[angle] * 1280.0f;

	for (i = 0; i < gPartyN; i++) {
		if (pc[gPartyI[i]].owner != player)
			continue;
		found = 0;
		do {
			for (j = 0; j < MAX_PC && !found; j++) {
				angle = (base - partyDir[j]) & ANGLE_MASK;
				candidate[0] = x + distance * gSin[angle];
				candidate[2] = z + distance * gCos[angle];
				candidate[1] = y;
				D6_AdjustBase(gTerrain, candidate, 0);
				bsp = InBSPArea(candidate);
				place = bsp != -1 ? bspListBSP[bsp] : 0;
				VectorCopy(candidate, test);
				test[1] += gMonster[gPartyI[i]].object->model->height;
				if (ObjectSpaceOK(test, 512.0f, place)) {
					RemOList(gMonster[gPartyI[i]].object, gMonster[gPartyI[i]].position);
					VectorCopy(candidate, gMonster[gPartyI[i]].position);
					D6_AdjustBase(gTerrain, gMonster[gPartyI[i]].position, 0);
					gMonster[gPartyI[i]].rotation[0] = 0;
					gMonster[gPartyI[i]].rotation[2] = 0;
					gMonster[gPartyI[i]].rotation[1] = base;
					Monster_UpdateMatrix(&gMonster[gPartyI[i]]);
					PCCamRotation[gPartyI[i]][1] = base;
					PCCamRotation[gPartyI[i]][0] = 0;
					PCCamRotation[gPartyI[i]][2] = 0;
					AddOList(gMonster[gPartyI[i]].object, gMonster[gPartyI[i]].position);
					GraphObj_CalcCollBase(gMonster[gPartyI[i]].object, gMonster[gPartyI[i]].position);
					gMonster[gPartyI[i]].goal[0] = gMonster[gPartyI[i]].position[0];
					gMonster[gPartyI[i]].goal[1] = gMonster[gPartyI[i]].position[1];
					gMonster[gPartyI[i]].goal[2] = gMonster[gPartyI[i]].position[2];
					gMonster[gPartyI[i]].goal[1] += gMonster[gPartyI[i]].object->model->height;
					found = 1;
				}
			}
			if (!found)
				distance += TILE_SIZE;
		} while (distance < 10 * TILE_SIZE && !found);
		if (!found)
			D6Err("DEEP6: Unable To Assign New PC valid Location");
	}
}

void TargetHiLite(void)
{
	if (gObjectHiLite)
		gObjectHiLite = 0;
}

void D6GetHorizon(Camera *camera)
{
	vec3_t view, horizon, sample;
	vec2_t screen;
	float surface;
	int angle, height, top;

	if (gBspLevelNum != -1)
		return;

	angle = (int)camera->angle[1] & ANGLE_MASK;
	horizon[0] = camera->position[0] + gSin[angle] * 16384.0;
	horizon[2] = camera->position[2] + gCos[angle] * 16384.0;
	horizon[1] = 0;

	VectorCopy(horizon, sample);
	if (sample[0] < 0)
		sample[0] = 0;
	else if (sample[0] >= gTerrain->width * TILE_SIZE)
		sample[0] = gTerrain->width * TILE_SIZE - 1;
	if (sample[2] < 0)
		sample[2] = 0;
	else if (sample[2] >= gTerrain->width * TILE_SIZE)
		sample[2] = gTerrain->width * TILE_SIZE - 1;

	if (Terrain_IsWaterTile(gTerrain, sample, &surface))
		sample[1] = surface;
	else
		Terrain_AdjustBase(gTerrain, sample, 1);
	horizon[1] = sample[1];

	Camera_TransformVert(camera, horizon, view);
	Camera_ProjectVert(camera, view, screen);
	if (g_CardFlag && g_CardResScale != 1.0)
		screen[1] /= g_CardResScale;

	height = gTreeDrop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
	top = gTreeDropTop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
	gD6TreeHorizonTop = (int)screen[1] + 24 * gWorldView_h / WORLDVIEW_HEIGHT - height - top;
	gD6StarHorizonClip = gD6TreeHorizonTop - 78 * gWorldView_h / WORLDVIEW_HEIGHT;
	if (gD6StarHorizonClip < 0) {
		if (camera->angle[0] < -64.0) {
			gD6StarHorizonClip = 10000;
			gD6TreeHorizonTop = 10000;
		}
	} else if (gD6StarHorizonClip > 10000 && camera->angle[0] > 0) {
		gD6StarHorizonClip = -10000;
		gD6TreeHorizonTop = -10000;
	}
}

void D6DrawHorizonSKY(Camera *camera)
{
	int height, angle, width;

	if (gUnderwater || gBspLevelNum != -1)
		return;

	gMyClipL = gWorldView_x;
	gMyClipR = gWorldView_x + gWorldView_w;
	gMyClipT = gWorldView_y;
	gMyClipB = gWorldView_y + gWorldView_h;

	height = gSkyDrop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
	angle = (int)camera->angle[1] & ANGLE_MASK;

	if (gD6StarHorizonClip >= gWorldView_y - height && gD6StarHorizonClip < gWorldView_y + gWorldView_h) {
		if (height == gSkyDrop->size.height) {
			width = (gSkyDrop->size.width - angle) * gWorldView_h / WORLDVIEW_HEIGHT;
			if (width > gWorldView_w)
				width = gWorldView_w;
			D6_Bitmap_DrawAreaM2K(gSkyDrop, angle, 0, width, height, gCanvas, gWorldView_x, gD6StarHorizonClip);
			if (width < gWorldView_w)
				D6_Bitmap_DrawAreaM2K(gSkyDrop, 0, 0, gWorldView_w - width, height, gCanvas, gWorldView_x + width, gD6StarHorizonClip);
		} else {
			width = (gSkyDrop->size.width - angle) * gWorldView_h / WORLDVIEW_HEIGHT;
			if (width > gWorldView_w)
				width = gWorldView_w;
			D6_Bitmap_ScaleDrawAreaM2K(gSkyDrop, angle, 0, width, height, gCanvas, gWorldView_x, gD6StarHorizonClip);
			if (width < gWorldView_w)
				D6_Bitmap_ScaleDrawAreaM2K(gSkyDrop, 0, 0, gWorldView_w - width, height, gCanvas, gWorldView_x + width, gD6StarHorizonClip);
		}
	}

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
}

void D6DrawHorizonTREES(Camera *camera)
{
	int span, bottomX, topHeight, begin, width, height, offset, angle, topX, y;

	if (gUnderwater || gBspLevelNum != -1)
		return;

	gMyClipL = gWorldView_x;
	gMyClipR = gWorldView_x + gWorldView_w;
	gMyClipT = gWorldView_y;
	gMyClipB = gWorldView_y + gWorldView_h;
	angle = (int)camera->angle[1] & ANGLE_MASK;
	height = gTreeDrop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
	topHeight = gTreeDropTop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
	begin = (angle * 2) % gTreeDrop->size.width;

	if (gD6TreeHorizonTop >= gWorldView_y - topHeight && gD6TreeHorizonTop < gMyClipB) {
		offset = begin;
		topX = 0;
		do {
			span = gTreeDropTop->size.width;

			width = (span - offset) * gWorldView_h / WORLDVIEW_HEIGHT;
			if (topX + width > gWorldView_w)
				width = gWorldView_w - topX;
			if (topHeight == gTreeDropTop->size.height)
				D6_Bitmap_XDrawArea8PalLight(gTreeDropTop, offset, 0, width, topHeight, gCanvas, gWorldView_x + topX, gD6TreeHorizonTop, 0);
			else
				D6_Bitmap_ScaleXDrawArea8PalLight(gTreeDropTop, offset, 0, width, topHeight, gCanvas, gWorldView_x + topX, gD6TreeHorizonTop, 0);
			topX += width;
			offset = 0;
		} while (topX < gWorldView_w);
	}

	y = gD6TreeHorizonTop + topHeight;
	if (y >= gWorldView_y - height && y < gWorldView_y + gWorldView_h) {
		offset = begin;
		bottomX = 0;
		do {
			width = (gTreeDrop->size.width - offset) * gWorldView_h / WORLDVIEW_HEIGHT;
			if (bottomX + width > gWorldView_w)
				width = gWorldView_w - bottomX;
			if (height == gTreeDrop->size.height)
				D6_Bitmap_DrawArea8PalLight(gTreeDrop, offset, 0, width, height, gCanvas, gWorldView_x + bottomX, y, 0);
			else
				D6_Bitmap_ScaleDrawArea8PalLight(gTreeDrop, offset, 0, width, height, gCanvas, gWorldView_x + bottomX, y, 0);
			bottomX += width;
			offset = 0;
		} while (bottomX < gWorldView_w);
	}

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
}

void MakeSkyPal2K565(Bmp2K *bitmap, u16 *palette)
{
	u16 pixel;
	int g, i, mixR, red, mixB, blue, addG, addB, b, mixG, green, r, color;
	int addR;

	struct {
		int red;
		int green;
		int blue;
	} delta;

	red = (gSkyColor >> 16) & 255;
	green = (gSkyColor >> 8) & 255;
	blue = gSkyColor & 255;
	delta.red = red - (origSkyRGB[0][0] & 0xf8);
	delta.green = green - (origSkyRGB[0][1] & 0xfc);
	delta.blue = blue - (origSkyRGB[0][2] & 0xf8);
	if (gDimBright) {
		addR = (red * gDimBrightRED) >> 8;
		addG = (green * gDimBrightGREEN) >> 8;
		addB = (blue * gDimBrightBLUE) >> 8;
		mixR = 256 - gDimBrightRED;
		mixG = 256 - gDimBrightGREEN;
		mixB = 256 - gDimBrightBLUE;
	}
	for (i = 0; i < bitmap->nColors; i++) {
		color = palette[i];
		r = ((color >> 11) << 3) & 255;
		g = ((color >> 5) << 2) & 255;
		b = (color << 3) & 255;
		r += delta.red;
		g += delta.green;
		b += delta.blue;
		if (gDimBright) {
			r = ((r * mixR) >> 8) + addR;
			g = ((g * mixG) >> 8) + addG;
			b = ((b * mixB) >> 8) + addB;
		}
		if (r < 0)
			r = 0;
		else if (r > 255)
			r = 255;
		if (g < 0)
			g = 0;
		else if (g > 255)
			g = 255;
		if (b < 0)
			b = 0;
		else if (b > 255)
			b = 255;
		pixel = ((r >> 3) << 11) + ((g >> 2) << 5) + (b >> 3);
		bitmap->palette[i] = pixel;
	}
}

void MakeSkyPal2K555(Bmp2K *bitmap, u16 *palette)
{
	u16 pixel;
	int g, i, mixR, red, mixB, blue, addG, addB, b, mixG, green, r, color;
	int addR;

	struct {
		int red;
		int green;
		int blue;
	} delta;

	red = (gSkyColor >> 16) & 255;
	green = (gSkyColor >> 8) & 255;
	blue = gSkyColor & 255;
	delta.red = red - (origSkyRGB[0][0] & 0xf8);
	delta.green = green - (origSkyRGB[0][1] & 0xf8);
	delta.blue = blue - (origSkyRGB[0][2] & 0xf8);
	if (gDimBright) {
		addR = (red * gDimBrightRED) >> 8;
		addG = (green * gDimBrightGREEN) >> 8;
		addB = (blue * gDimBrightBLUE) >> 8;
		mixR = 256 - gDimBrightRED;
		mixG = 256 - gDimBrightGREEN;
		mixB = 256 - gDimBrightBLUE;
	}
	for (i = 0; i < bitmap->nColors; i++) {
		color = palette[i];
		r = ((color >> 10) << 3) & 255;
		g = ((color >> 5) << 3) & 255;
		b = (color << 3) & 255;
		r += delta.red;
		g += delta.green;
		b += delta.blue;
		if (gDimBright) {
			r = ((r * mixR) >> 8) + addR;
			g = ((g * mixG) >> 8) + addG;
			b = ((b * mixB) >> 8) + addB;
		}
		if (r < 0)
			r = 0;
		else if (r > 255)
			r = 255;
		if (g < 0)
			g = 0;
		else if (g > 255)
			g = 255;
		if (b < 0)
			b = 0;
		else if (b > 255)
			b = 255;
		pixel = ((r >> 3) << 10) + ((g >> 3) << 5) + (b >> 3);
		bitmap->palette[i] = pixel;
	}
}

void MakeSkyPal2K(void)
{
	if (gRGBBitsType == RGB_555)
		MakeSkyPal2K555(gSkyDrop, gSkyOrigPalette);
	else
		MakeSkyPal2K565(gSkyDrop, gSkyOrigPalette);
}

void RemapFillPatterns(u32 color, int weight)
{
	u32 target[3], channels[2][3], *mask;
	long pattern, component, pixel;

	if (gRGBBitsType == RGB_555)
		mask = mask555;
	else
		mask = mask565;
	target[0] = (color >> 16) & 255;
	target[1] = (color >> 8) & 255;
	target[2] = color & 255;
	target[0] = (target[0] * weight) >> 8;
	target[1] = (target[1] * weight) >> 8;
	target[2] = (target[2] * weight) >> 8;
	for (pattern = 0; pattern < 2; pattern++) {
		for (pixel = 0; pixel < 2; pixel++) {
			for (component = 0; component < 3; component++) {
				channels[pixel][component] = ((treePatternRGB[pattern][pixel][component] & mask[component]) *
				    (255 - weight)) >> 8;
				channels[pixel][component] = (channels[pixel][component] + target[component]) & 255;
			}
		}
		treeFillPatterns565[pattern] = ((((channels[0][0] >> 3) << 11) +
		    ((channels[0][1] >> 2) << 5) + (channels[0][2] >> 3)) << 16) +
		    (((channels[1][0] >> 3) << 11) + ((channels[1][1] >> 2) << 5) +
		    (channels[1][2] >> 3));
		treeFillPatterns555[pattern] = ((((channels[0][0] >> 3) << 10) +
		    ((channels[0][1] >> 3) << 5) + (channels[0][2] >> 3)) << 16) +
		    (((channels[1][0] >> 3) << 10) + ((channels[1][1] >> 3) << 5) +
		    (channels[1][2] >> 3));
	}
}

void D6ReadyCanvas(Camera *camera)
{
	int y, topHeight, fillHeight, treeHeight;
	u16 color;

	if (gDrawMain) {
		DrawMain();
		gLexiClear = gRefreshScreen = gNewInfoReady = 1;
		gDrawMain = 0;
	}
	if (gBspLevelNum == -1) {
		treeHeight = gTreeDrop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
		topHeight = gTreeDropTop->size.height * gWorldView_h / WORLDVIEW_HEIGHT;
		if (gUnderwater) {
			color = Color__24to16(gWaterColor);
			D6_Canvas_FillArea16(gCanvas, gWorldView_x, gWorldView_y, gWorldView_w,
				gWorldView_h, color);
		} else {
			fillHeight = gD6StarHorizonClip - gWorldView_y;
			if (fillHeight > gWorldView_h)
				fillHeight = gWorldView_h;
			if (fillHeight > 0) {
				color = Color__24to16(gSkyColor);
				D6_Canvas_FillArea16(gCanvas, gWorldView_x, gWorldView_y, gWorldView_w,
					fillHeight, color);
			}
			if (gD6StarHorizonClip < 1000) {
				y = topHeight + gD6TreeHorizonTop + treeHeight;
				fillHeight = gWorldView_h - (y - gWorldView_y);
				if (y < gWorldView_y) {
					fillHeight -= gWorldView_y - y;
					y = gWorldView_y;
				}
				if (fillHeight > 0) {
					if (gRGBBitsType == RGB_555)
						D6_Canvas_FillPattern16(gCanvas, gWorldView_x, y, gWorldView_w, fillHeight, 2,
							treeFillPatterns555);
					else
						D6_Canvas_FillPattern16(gCanvas, gWorldView_x, y, gWorldView_w, fillHeight, 2,
							treeFillPatterns565);
				}
			}
		}
		if (g_CardFlag)
			Card_ClearBuffers(CARDCLEAR_ZBUFFER, gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h, 0, 0, 0, 0);
		else
			D6_Canvas_ClearZBuffer(camera->depth, gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h);
	} else if (g_CardFlag)
		Card_ClearBuffers(CARDCLEAR_ALL, gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h, 0, 0, 0, 0);
}

int TollTheBell(int remaining)
{
	vec3_t position;
	u32 now = MMClockTicks();

	if (now - gLastTollTime > 1500) {
		gLastTollTime = now;
		remaining--;
		position[0] = 210944;
		position[1] = 32;
		position[2] = 83968;
		NetMsg_SFX_Ex(SFX_BELLTOLL, SFXKIND_BELL, -1, position);
	}
	return remaining;
}

void SetSkyFade(void)
{
	int factor, full;
	float halfFade;

	if (gUnderwater) {
		g_tlightadj = 0;
		gLightFadeOff = gViewDist * TILE_SIZE;
		gLightFullOff = 0;
		gYonDist = gViewDist * TILE_SIZE;
		SetWorldFadeOff(gLightFadeOff, gLightFullOff);
		return;
	}

	factor = (255 - gSkyPerc) * (255 - gFogPerc) / 255;
	g_tlightadj = 0;
	StarsSetColors(gSkyColor, gStarColor, gStarBrite);

	full = 1024 + factor * 7168 / 128;
	gLightFadeOff = (gViewDist * TILE_SIZE) * 0.8 +
	    ((gViewDist * TILE_SIZE) - (gViewDist * TILE_SIZE) * 0.8) * factor / 128.0;
	gLightFadeOff -= gLightFadeOff * 0.5f * gFogPerc / 255.0f;
	halfFade = gLightFadeOff * 0.5f;

	full -= gFogPerc * (full / 2) / 255;
	gLightFullOff = full;
	if (gLightFullOff > halfFade)
		gLightFullOff = halfFade;

	gYonDist = gViewDist * TILE_SIZE;
	SetWorldFadeOff(gLightFadeOff, gLightFullOff);
}

void CreateSkyColor(int first, int second, int step, int span)
{
	int weight, total;

	struct {
		int red;
		int green;
		int blue;
	} color, delta, fog;

	delta.red = origSkyRGB[second][0] - origSkyRGB[first][0];
	delta.green = origSkyRGB[second][1] - origSkyRGB[first][1];
	delta.blue = origSkyRGB[second][2] - origSkyRGB[first][2];
	color.red = origSkyRGB[first][0] + delta.red * step / span;
	color.green = origSkyRGB[first][1] + delta.green * step / span;
	color.blue = origSkyRGB[first][2] + delta.blue * step / span;

	if (gFogPerc) {
		weight = (gSkyPerc - 128) * 384 / 127;
		total = weight + 128;
		fog.red = (gFogColor >> 16) & 255;
		fog.green = (gFogColor >> 8) & 255;
		fog.blue = gFogColor & 255;
		color.red = (color.red * weight + fog.red * 128) / total;
		color.green = (fog.green * 128 + color.green * weight) / total;
		color.blue = (fog.blue * 128 + color.blue * weight) / total;
	}

	gSkyColor = (color.red << 16) + (color.green << 8) + color.blue;
	gSkyColor &= 0xfcfcfc;
}

void CreateFadeColor(int color)
{
	RGB rgb;
	HSV hsv;
	float fade = 0.5 - (255 - gSkyColorPerc) / 255.0;
	float scale;

	if (fade < 0.0)
		fade = 0;
	else if (fade > 0.5)
		fade = 0.5;
	scale = fade + 0.5;
	if (scale < 0.5)
		scale = 0.5;
	else if (scale >= 1.0)
		scale = 1.0;
	rgb.r = (color >> 16) & 255;
	rgb.g = (color >> 8) & 255;
	rgb.b = color & 255;
	RGB_to_HSV(&rgb, &hsv);
	hsv.s *= scale;
	if (hsv.s <= 0)
		hsv.h = -1;
	hsv.v *= 1.0 - fade;
	HSV_to_RGB(&hsv, &rgb);
	gFadeColor = (rgb.r << 16) + (rgb.g << 8) + rgb.b;
}

void SetSkyColor(void)
{
	int light, minutes, twilight, sunriseMinutes;

	if (gWorldClock == gLastSkyClock && !gFogPerc)
		return;
	gLastSkyClock = gWorldClock;
	gDimBright = 0;

	if (gWorldClock >= 600 && gWorldClock < 700) {
		ambSound = AMB_DAWN;
		sunriseMinutes = gWorldClock % 100 + (gWorldClock / 100 - 6) * 60;
		light = sunriseMinutes;
		if (light > DAYLIGHT)
			light = DAYLIGHT;
		CreateSkyColor(2, 3, sunriseMinutes, 60);
	} else if (gWorldClock >= 700 && gWorldClock < 900) {
		ambSound = AMB_MORNING;
		minutes = gWorldClock % 100 + (gWorldClock / 100 - 7) * 60;
		light = minutes + 60;
		if (light > DAYLIGHT)
			light = DAYLIGHT;
		CreateSkyColor(3, 0, minutes, 120);
	} else if (gWorldClock >= 900 && gWorldClock < 1700) {
		ambSound = AMB_DAY;
		light = DAYLIGHT;
		CreateSkyColor(0, 0, 0, 600);
	} else if (gWorldClock >= 1700 && gWorldClock < 1800) {
		ambSound = AMB_SUNSET;
		minutes = gWorldClock % 100 + (gWorldClock / 100 - 17) * 60;
		light = DAYLIGHT - minutes;
		if (light < 0)
			light = 0;
		CreateSkyColor(0, 1, minutes, 60);
	} else if (gWorldClock >= 1800 && gWorldClock < 2000) {
		ambSound = AMB_DUSK;
		minutes = gWorldClock % 100 + (gWorldClock / 100 - 18) * 60;
		light = DAYLIGHT - minutes - 60;
		if (light < 0)
			light = 0;
		CreateSkyColor(1, 2, minutes, 120);
	} else {
		ambSound = AMB_NIGHT;
		light = 0;
		CreateSkyColor(2, 2, 0, 600);
		if (gWorldClock >= 500 && gWorldClock < 600) {
			twilight = gWorldClock % 100 + (gWorldClock / 100 - 5) * 60;
			gDimBright = 1;
			gDimBrightRED = 255.0 - twilight * 4.25;
			gDimBrightGREEN = 240 - twilight * 4;
			gDimBrightBLUE = 240 - twilight * 4;
		} else if (gWorldClock >= 2000 && gWorldClock < 2100) {
			twilight = gWorldClock % 100 + (gWorldClock / 100 - 20) * 60;
			gDimBright = 1;
			gDimBrightRED = twilight * 4.25;
			gDimBrightGREEN = twilight * 4;
			gDimBrightBLUE = twilight * 4;
		} else if (gDimBright != -1) {
			gDimBright = -1;
			gDimBrightRED = 255;
			gDimBrightGREEN = 240;
			gDimBrightBLUE = 240;
		}
	}

	gSkyPerc = 255 - light;
	if (gSkyPerc > 255)
		gSkyPerc = 255;
	else if (gSkyPerc < 128)
		gSkyPerc = 128;
	gSkyColorPerc = gSkyPerc + gFogPerc;
	if (gSkyColorPerc > 255)
		gSkyColorPerc = 255;
	else if (gSkyColorPerc < 128)
		gSkyColorPerc = 128;

	if (light == DAYLIGHT)
		gStarBrite = 0;
	else {
		twilight = 255 - gSkyPerc;
		gStarBrite = 1.0 - twilight * 1.33 / 127.0;
	}
	if (gStarBrite < 0)
		gStarBrite = 0;
}

void ResetTheSky(int bsp)
{
	gLastSkyClock = -1;
	if (g_CardFlag) {
		Card_FlushLCache();
		Card_FlushWCache();
	} else
		swc_FlushCache();
	if (gUnderwater) {
		if (gSkyType != SKYTYPE_WATER) {
			gSkyColor = gWaterColor;
			gSkyPerc = bsp != -1 ? 255 : 225;
			gSkyColorPerc = gSkyPerc;
			DoRadialFog(gCamMan);
			gLastSkyColor = gSkyColor;
			gLastSkyPerc = gSkyPerc;
			gLastSkyColorPerc = gSkyColorPerc;
			gLastFogColor = gFogColor;
			gLastFogPerc = gFogPerc;
			gFadeColor = gSkyColor;
			RPal__SetColor(gFadeColor, gSkyColorPerc);
			if (g_CardFlag)
				Card_SetFogColor(bsp != -1 ? 0 : gFadeColor);
			SetSkyFade();
			gSkyType = SKYTYPE_WATER;
		}
	} else if (bsp != -1) {
		if (gSkyType != SKYTYPE_BSP) {
			gDimBright = 0;
			gLastDimBright = 0;
			gSkyColor = gBspSkyColor;
			gSkyPerc = 255;
			gSkyColorPerc = 255;
			DoRadialFog(gCamMan);
			gLastSkyColor = gSkyColor;
			gLastSkyPerc = gSkyPerc;
			gLastSkyColorPerc = gSkyColorPerc;
			gLastFogColor = gFogColor;
			gLastFogPerc = gFogPerc;
			CreateFadeColor(gSkyColor);
			RPal__SetColor(gFadeColor, gSkyColorPerc);
			if (g_CardFlag)
				Card_SetFogColor(gFadeColor);
			gStarBrite = 0;
			StarsSetColors(gSkyColor, gStarColor, gStarBrite);
			g_tlightadj = 0;
			gLightFullOff = 10240;
			gLightFadeOff = 16384;
			gYonDist = 16384;
			SetWorldFadeOff(gLightFadeOff, gLightFullOff);
			gSkyType = SKYTYPE_BSP;
		}
	} else {
		SetSkyColor();
		DoRadialFog(gCamMan);
		if (gSkyType != SKYTYPE_OUTDOOR) {
			gLastSkyColor = gSkyColor;
			gLastSkyPerc = gSkyPerc;
			gLastSkyColorPerc = gSkyColorPerc;
			gLastFogColor = gFogColor;
			gLastFogPerc = gFogPerc;
			if (gDimBright > 0)
				gDimBright = 0;
			gLastDimBright = gDimBright;
			CreateFadeColor(gSkyColor);
			RPal__SetColor(gFadeColor, gSkyColorPerc);
			RemapFillPatterns(gFadeColor, gSkyColorPerc);
			MakeSkyPal2K();
			if (g_CardFlag)
				Card_SetFogColor(gFadeColor);
			SetSkyFade();
			gSkyType = SKYTYPE_OUTDOOR;
		}
	}
}

void TollTownBell(void)
{
	if (gNewHour) {
		gNumTolls = gWorldClock / 100 % 12;
		if (!gNumTolls)
			gNumTolls = 12;
		gLastTollTime = 0;
		gNewHour = 0;
	}
	if (gNumTolls > 0)
		gNumTolls = TollTheBell(gNumTolls);
}

void SkyUpdate(int bsp)
{
	if (gResetSkyFlag) {
		ResetTheSky(bsp);
		gResetSkyFlag = 0;
	}
	if (gUnderwater) {
		if (gSkyType != SKYTYPE_WATER) {
			ResetTheSky(bsp);
			gResetSkyFlag = 0;
			gSkyType = SKYTYPE_WATER;
		}
		gLastSkyClock = -1;
	} else if (bsp != -1) {
		if (gSkyType != SKYTYPE_BSP) {
			ResetTheSky(bsp);
			gResetSkyFlag = 0;
			gSkyType = SKYTYPE_BSP;
		}
		gLastSkyClock = -1;
	} else {
		TollTownBell();
		SetSkyColor();
		DoRadialFog(gCamMan);
		if (gSkyColor != gLastSkyColor || gSkyPerc != gLastSkyPerc || gSkyColorPerc != gLastSkyColorPerc ||
		    gFogColor != gLastFogColor || gFogPerc != gLastFogPerc) {
			gLastSkyColor = gSkyColor;
			gLastSkyPerc = gSkyPerc;
			gLastSkyColorPerc = gSkyColorPerc;
			gLastFogColor = gFogColor;
			gLastFogPerc = gFogPerc;
			CreateFadeColor(gSkyColor);
			RPal__SetColor(gFadeColor, gSkyColorPerc);
			RemapFillPatterns(gFadeColor, gSkyColorPerc);
			MakeSkyPal2K();
			if (g_CardFlag)
				Card_SetFogColor(gFadeColor);
			SetSkyFade();
		} else if (gLastDimBright != gDimBright) {
			MakeSkyPal2K();
			if (gDimBright > 0)
				gDimBright = 0;
			gLastDimBright = gDimBright;
		}
		gSkyType = SKYTYPE_OUTDOOR;
	}
	RPal__Update(1024);
}

int CheckAmbient(int wave, int duplicate)
{
	u32 status;
	int result, finished;

	result = Audio__WaveStatus(wave, duplicate, &status);
	if (status == 'STOP' || status == 'LOST' || result < 0) {
		finished = 1;
	} else {
		finished = 0;
	}
	return finished;
}

void PlayAmbientsBSP(void)
{
	vec3_t position;
	int play;

	if (ambTime > g_frameMS)
		ambTime -= g_frameMS;
	else {
		ambTime = 3000 + Random(3000);
		play = 1;
		if (gLastAmbient != -1)
			play = CheckAmbient(sfxHandle[gLastAmbient], gLastAmbDup);
		if (play) {
			if (gSpokeNumber == SPOKE_MINES || gSpokeNumber == SPOKE_PRISON || gSpokeNumber == SPOKE_CAVES)
				gLastAmbient = ambC1Sfx[Random(5)];
			else if ((gSpokeNumber == SPOKE_TEMPLE || gSpokeNumber == SPOKE_LICH || gSpokeNumber == SPOKE_PYRAMID) && !Random(10))
				gLastAmbient = ambT1Sfx[Random(4)];
			else
				gLastAmbient = ambD1Sfx[Random(6)];
			position[0] = 6144.0 + Random(8) * 768.0;
			position[1] = 6144.0 + Random(8) * 768.0;
			position[2] = 6144.0 + Random(8) * 768.0;
			VectorAdd(gCamera->position, position, position);
			gLastAmbDup = Audio__WavePlay_Ex(sfxHandle[gLastAmbient], 0, SFXKIND_AMBIENT, -1, position);
		}
	}
	if (ambTimeTwo > g_frameMS)
		ambTimeTwo -= g_frameMS;
	else {
		ambTimeTwo = 3000 + Random(3000);
		play = 1;
		if (gLastAmbientTwo != -1)
			play = CheckAmbient(sfxHandle[gLastAmbientTwo], gLastAmbTwoDup);
		if (play) {
			position[0] = 6144.0 + Random(8) * 768.0;
			position[1] = 6144.0 + Random(8) * 768.0;
			position[2] = 6144.0 + Random(8) * 768.0;
			if ((gSpokeNumber == SPOKE_MINES || gSpokeNumber == SPOKE_PRISON || gSpokeNumber == SPOKE_CAVES) && Random(2)) {
				gLastAmbientTwo = SFX_CAVEDRIP1 + Random(2);
				position[0] = 3072.0 + Random(4) * 768.0;
				position[1] = 3072.0 + Random(4) * 768.0;
				position[2] = 3072.0 + Random(4) * 768.0;
			} else
				gLastAmbientTwo = ambD2Sfx[Random(6)];
			VectorAdd(gCamera->position, position, position);
			gLastAmbTwoDup = Audio__WavePlay_Ex(sfxHandle[gLastAmbientTwo], 0, SFXKIND_AMBIENT, -1, position);
		}
	}
}

void PlayAmbients(void)
{
	vec3_t position;
	int play;

	if (!gAmbientSounds || gUnderwater)
		return;
	if (gBspLevelNum != -1) {
		PlayAmbientsBSP();
		return;
	}
	if (ambTime > g_frameMS)
		ambTime -= g_frameMS;
	else {
		ambTime = 3000 + Random(3000);
		play = 1;
		if (gLastAmbient != -1)
			play = CheckAmbient(sfxHandle[gLastAmbient], gLastAmbDup);
		if (play) {
			switch (ambSound) {
			case AMB_DAWN:
			case AMB_MORNING:
			case AMB_DUSK:
				gLastAmbient = SFX_AMBDUSK;
				break;
			case AMB_DAY:
			case AMB_SUNSET:
				gLastAmbient = SFX_AMBDAY1 + Random(2);
				break;
			case AMB_NIGHT:
				gLastAmbient = SFX_AMBNITE1 + Random(2);
				break;
			}
			position[0] = 6144.0 + Random(8) * 768.0;
			position[1] = 6144.0 + Random(8) * 768.0;
			position[2] = 6144.0 + Random(8) * 768.0;
			VectorAdd(gCamera->position, position, position);
			gLastAmbDup = Audio__WavePlay_Ex(sfxHandle[gLastAmbient], 0, SFXKIND_AMBIENT, -1, position);
		}
	}
	if (ambTimeTwo > g_frameMS)
		ambTimeTwo -= g_frameMS;
	else {
		ambTimeTwo = 3000 + Random(3000);
		play = 1;
		if (gLastAmbientTwo != -1)
			play = CheckAmbient(sfxHandle[gLastAmbientTwo], gLastAmbTwoDup);
		if (play) {
			switch (ambSound) {
			case AMB_DAWN:
			case AMB_MORNING:
			case AMB_DUSK:
				if ((gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) && !Random(5))
					gLastAmbientTwo = 613 + !Random(3);
				else
					gLastAmbientTwo = Random(2) ? SFX_AMBROOK : 612;
				break;
			case AMB_DAY:
			case AMB_SUNSET:
				if ((gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) && !Random(5))
					gLastAmbientTwo = 613 + !Random(2);
				else
					gLastAmbientTwo = Random(2) ? SFX_AMBBIRD : 616;
				break;
			case AMB_NIGHT:
				gLastAmbientTwo = ambN1Sfx[Random(7)];
				break;
			}
			position[0] = 6144.0 + Random(8) * 768.0;
			position[1] = 6144.0 + Random(8) * 768.0;
			position[2] = 6144.0 + Random(8) * 768.0;
			VectorAdd(gCamera->position, position, position);
			gLastAmbTwoDup = Audio__WavePlay_Ex(sfxHandle[gLastAmbientTwo], 0, SFXKIND_AMBIENT, -1, position);
		}
	}
}

void GetMonsterRamping(void)
{
	int i, moving;

	gMonstersRamping = 0;
	for (i = MAX_PC; i < gCreaturesN; i++) {
		if (!gMonster[i].active || gMonster[i].status)
			continue;
		if (gMonster[i].mode == MODE_MOVE || gMonster[i].mode == MODE_HOLD ||
		    gMonster[i].mode == MODE_GUARD || gMonster[i].mode == MODE_DIDDLEA ||
		    gMonster[i].mode == MODE_DIDDLEB)
			continue;
		moving = gMonster[i].mode || gMonster[i].timer;
		if (moving) {
			if (!gMonster[i].npcId)
				gMonstersRamping = 1;
			else if (gMonster[i].npc->enemy != -1)
				gMonstersRamping = 1;
		}
	}
	RestUp();
}

void MaxMoveJumpClock(int owner, int flag)
{
	int i, member;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		gMonster[member].movement =
		    gMonster[member].speed * 16.0f * 2.0f;
		if (flag && pc[member].owner == pc[owner].owner)
			gMonster[member].flags |= 0x20000;
	}
	gAutoJumpClock = 2000 * PHASE_SCALE;
}

void D6ProcessMoveIO(int owner)
{
	int remaining;
	float distance;

	if (gMonster[owner].mode == MODE_WAIT || gMonster[owner].status)
		gMoveTVec[2] = gMoveTVec[1] = gMoveTVec[0] = 0.0f;
	if (gMonstersRamping) {
		if (VectorMagnitude(gMoveTVec) > gMonster[owner].movement) {
			remaining = (&gMonster[owner])->movement;
			MaxMoveJumpClock(owner, 1);
			gMonster[owner].movement += remaining;
		}
		distance = MoveInTheWorld(owner, gMoveRVec, gMoveTVec);
		gMonster[owner].movement -= distance;
		if (gMonster[owner].movement < 0.0f)
			gMonster[owner].movement = 0.0f;
	} else {
		gMoveAccum += MoveInTheWorld(owner, gMoveRVec, gMoveTVec);
		if (gMoveAccum > gGenEncDistance) {
			gMoveAccum = 0;
			if (!gMultiPlayer || gController)
				RollForRandomEncounter(owner, 1);
		}
	}
}

int SpiritEyeStatus(int owner)
{
	int i, member;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].orderOps.banner == pc[owner].orderOps.banner && gPCSpiritEye[member] > 0)
			return 1;
	}
	return 0;
}

void D6ProcessAutomap(int owner, int refresh)
{
	vec3_t position;
	Rect view;
	Point at;
	Size size;

	VectorCopy(gMonster[owner].position, position);
	D6_AdjustBase(gTerrain, position, 0);
	jhpMap_SetViewerOrientation(g_pJHPMap, gCamera->angle[1]);
	jhpMap_UpdateMapPos(g_pJHPMap, position);

	if (gPCReadyMode[owner] == ACTION_WIZARDEYE && gWizardEye && !PCReply[owner].active) {
		view.left = 13;
		view.top = 353;
		view.right = 87;
		view.bottom = 419;
		at.x = 13;
		at.y = 353;
		size.width = 74;
		size.height = 66;

		D6_Bitmap_DrawArea16(gMainLeft, 12, 352, 76, 68, gCanvas, 12, 352);
		D6_Canvas_OutLArea(gCanvas, 12, 352, 76, 68, COLOR_UMBER);
		jhpMap_DrawWizardEye(g_pJHPMap, gCanvas, view, size);
		g_bMapRadar = SpiritEyeStatus(owner);
		jhpMap_ShowWizObjects(g_pJHPMap, gCanvas, position, view, size);
		Levelmap_Draw_DirArrow(gCamera->angle[1], 47, 383);
		if (refresh)
			Screen_UpdateArea(at, size);
	}
}

void CheckTarget(void)
{
	int keep, id;

	if (!gTargetId) {
		keep = 0;
		if (gLastTargetId & OBJID_MONSTER) {
			id = gLastTargetId;
			id &= OBJID_INDEX;
			if (gMonster[id].active && gMonster[id].definition && gMonster[id].definition->model == MONMDL_SKELETON)
				keep = 1;
		}
		if (keep) {
			gTargetId = gLastTargetId;
			if (gLastTargetTimer > g_frameMS) {
				gLastTargetTimer -= g_frameMS;
				return;
			}
		}
		gLastTargetId = 0;
		gLastTargetTimer = 0;
	} else {
		gLastTargetTimer = 100;
		id = gTargetId;
		gLastTargetId = id;
	}
}

void D6ProcessSystem(int owner)
{
	if (gMonstersRamping)
		gGenEncTime = gGenEncNextRoll;
	else if (!gMultiPlayer || gController) {
		RollForRandomEncounter(FindATarget(owner), 0);
		CheckFauna(owner);
	}
	if (!gMultiPlayer || gController) {
		HandlePropPhysics();
		HandleItemPhysics();
		CheckSpellAccum();
	}
	PartyFollow();
	MonsterUpdate();
	NpcUpdate();
	CheckEvents();
	CheckTextQueue();
	CheckTextQuTxt();
	CheckDialogQueue();
	CheckSFXQueue();
	if (!gMultiPlayer || gController)
		ATQCheck();
	CheckATQAnimObjects();
	Missile_Update();
	if (!gMultiPlayer || gController) {
		PurgeGenEncSlots(4);
		PurgeWorldItemList(4);
	}
}

void D6ProcessSpoke(int owner)
{
	int i;
	Size size;
	Point pos;

	g_WorldWinSize = WORLDWIN_NORMAL;
	if (g_CardFlag) {
		gTargetId = 0;
		Card_FindSelectedModel(gMousepos.x, gMousepos.y);
		Card_InitScene();
		for (i = 0; i < bspListN; i++)
			if (bspListBSP[i])
				Card_Reset_DynamicLights(bspListBSP[i]);
	}
	D6ProcessSystem(owner);
	PCToCam(gCamMan, gCamera);
	if (!(gQuietFlag & 2))
		Audio__Update(gCamera->position, gCamera->basis);
	gBspLevelNum = InBSPOnly(gCamera->position);
	Terrain_Update(gTerrain, gCamera);
	SkyUpdate(gBspLevelNum);
	if (g_PixColor_ACTIVE) {
		g_tlightadj = 0;
		Pix_ChangePixTables(gFadeColor, gSkyColorPerc, gLightFadeOff, gLightFullOff, gUnderwater != g_Underwater_LAST);
		Pix_HandlePixChanges();
		g_Underwater_LAST = gUnderwater;
	}
	D6GetHorizon(gCamera);
	D6ReadyCanvas(gCamera);
	ClearPPDrawList();
	gCanvas->clip.left = gWorldView_x;
	gCanvas->clip.top = gWorldView_y;
	gCanvas->clip.right = gWorldView_x + gWorldView_w;
	gCanvas->clip.bottom = gWorldView_y + gWorldView_h;
	Card_SetClipRect(&gCanvas->clip);
	for (i = 0; i < gCreaturesN; i++) {
		if (gMonster[i].active)
			SetMonsterGraphObject(i);
	}
	D6DrawHorizonSKY(gCamera);
	HandleSky(gCanvas, gCamera);
	D6DrawHorizonTREES(gCamera);
	TargetHiLite();
	if (g_CardFlag && gBspLevelNum == -1)
		Card_CanvasToBackBuffer_Area(gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h);
	if (!g_CardFlag)
		gTargetId = 0;
	EFX_Camera = gCamera;
	HandleSpellEFX(gCamera);
	HandleParticleEffects(gCamera);
	StormSpell_Handle();
	jp_ProcessEmitters();
	Terrain_Draw(gTerrain, gCamera);
	for (i = 0; i < bspListN; i++) {
		if (bspListBSP[i]) {
			ptl_reset(bspListBSP[i]);
			if (!g_CardFlag && bspListBSP[i]->light_flag)
				Reset_DynamicLights(bspListBSP[i]);
		}
	}
	terlight_cleanup();
	ptl_clearobjlights();
	EFX_Camera = gCamera;
	DrawParticleEffects(gCamera);
	DrawSpellEFX(gCamera);
	StormSpell_Draw(gCamera);
	jp_DrawEmitters(gCamera);
	FlushPPDrawList(0);
	CheckTarget();
	if (gFadeView && g_PixColor_ACTIVE) {
		pos.x = gWorldView_x;
		pos.y = gWorldView_y;
		size.width = gWorldView_w;
		size.height = gWorldView_h;
		Pix_MixRGB(gCanvas, gCamera->depth, pos, size);
	}
	FlushPPDrawList(1);
	FXC_PurgeToMaxSize();
	HandleWeather(gCanvas, gCamera);
	if (!g_CardFlag && gWorldViewSize)
		Canvas_DoubleSize(gCanvas, gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h);
	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
	Card_SetClipRect(&gCanvas->clip);
	D6HandleDrawList();
	D6ProcessAutomap(owner, 1);
	CheckNpcMsgQueue();
	PlayAmbients();
}

void D6PCStatusProcessSpoke(Camera *camera, int owner)
{
	int i;
	Size size;
	Point pos;

	g_WorldWinSize = WORLDWIN_SMALL;
	if (g_CardFlag) {
		gTargetId = 0;
		Card_FindSelectedModel(gMousepos.x, gMousepos.y);
		Card_InitScene();
		for (i = 0; i < bspListN; i++)
			if (bspListBSP[i])
				Card_Reset_DynamicLights(bspListBSP[i]);
	}
	D6ProcessSystem(owner);
	PCToCam(gCamMan, camera);
	if (!(gQuietFlag & 2))
		Audio__Update(camera->position, camera->basis);
	gBspLevelNum = InBSPOnly(camera->position);
	Terrain_Update(gTerrain, camera);
	SkyUpdate(gBspLevelNum);
	if (g_PixColor_ACTIVE) {
		g_tlightadj = 0;
		Pix_ChangePixTables(gFadeColor, gSkyColorPerc, gLightFadeOff, gLightFullOff, gUnderwater != g_Underwater_LAST);
		Pix_HandlePixChanges();
		g_Underwater_LAST = gUnderwater;
	}
	D6GetHorizon(camera);
	D6ReadyCanvas(camera);
	ClearPPDrawList();
	gCanvas->clip.left = gWorldView_x;
	gCanvas->clip.top = gWorldView_y;
	gCanvas->clip.right = gWorldView_x + gWorldView_w;
	gCanvas->clip.bottom = gWorldView_y + gWorldView_h;
	Card_SetClipRect(&gCanvas->clip);
	for (i = 0; i < gCreaturesN; i++) {
		if (gMonster[i].active)
			SetMonsterGraphObject(i);
	}
	D6DrawHorizonSKY(camera);
	HandleSky(gCanvas, camera);
	D6DrawHorizonTREES(camera);
	TargetHiLite();
	if (g_CardFlag && gBspLevelNum == -1)
		Card_CanvasToBackBuffer_Area(gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h);
	if (!g_CardFlag)
		gTargetId = 0;
	EFX_Camera = camera;
	HandleSpellEFX(camera);
	HandleParticleEffects(camera);
	StormSpell_Handle();
	jp_ProcessEmitters();
	Terrain_Draw(gTerrain, camera);
	for (i = 0; i < bspListN; i++) {
		if (bspListBSP[i]) {
			ptl_reset(bspListBSP[i]);
			if (!g_CardFlag && bspListBSP[i]->light_flag)
				Reset_DynamicLights(bspListBSP[i]);
		}
	}
	terlight_cleanup();
	ptl_clearobjlights();
	EFX_Camera = camera;
	DrawParticleEffects(camera);
	DrawSpellEFX(camera);
	StormSpell_Draw(camera);
	jp_DrawEmitters(camera);
	FlushPPDrawList(0);
	CheckTarget();
	if (gFadeView && g_PixColor_ACTIVE) {
		pos.x = gWorldView_x;
		pos.y = gWorldView_y;
		size.width = gWorldView_w;
		size.height = gWorldView_h;
		Pix_MixRGB(gCanvas, gCamera->depth, pos, size);
	}
	FlushPPDrawList(1);
	FXC_PurgeToMaxSize();
	HandleWeather(gCanvas, camera);
	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
	Card_SetClipRect(&gCanvas->clip);
	D6HandleDrawList();
	D6ProcessAutomap(owner, 1);
	PlayAmbients();
}

void D6UpdateWorldView(void)
{
	Point at;
	Size size;

	if (gRefreshScreen) {
		if (gRefreshScreen > 0) {
			Screen_Update();
			gRefreshScreen = 0;
		} else if (gRefreshScreen < 0) {
			gRefreshScreen = 1;
			gNewInfoReady = 1;
		}
	} else {
		at.x = gWorldView_x;
		at.y = gWorldView_y;
		if (gWorldViewSize) {
			size.width = 2 * gWorldView_w;
			size.height = 2 * gWorldView_h;
		} else {
			size.width = gWorldView_w;
			size.height = gWorldView_h;
		}
		if (!g_CardFlag)
			Screen_UpdateArea(at, size);
	}
	if (g_CardFlag)
		Card_CompleteScene(SCENE_WORLDVIEW);
}

void D6StatusUpdateWorldView(void)
{
	Point at;
	Size size;

	if (gRefreshScreen) {
		if (gRefreshScreen > 0) {
			Screen_Update();
			gRefreshScreen = 0;
		} else if (gRefreshScreen < 0) {
			gRefreshScreen = 1;
			gNewInfoReady = 1;
		}
	} else {
		at.x = gWorldView_x;
		at.y = gWorldView_y;
		if (gWorldViewSize) {
			size.width = 2 * gWorldView_w;
			size.height = 2 * gWorldView_h;
		} else {
			size.width = gWorldView_w;
			size.height = gWorldView_h;
		}
		Screen_UpdateArea(at, size);
	}
	if (g_CardFlag)
		Card_CompleteScene(SCENE_SMALLVIEW);
}

void ProcessLoopCycle(int tick, int refresh)
{
	GetMonsterRamping();
	D6ProcessSpoke(tick);
	nMouseFields = 0;
	PCUpdateCheck(tick, 0);
	nMouseFields = 0;
	if (refresh)
		D6UpdateWorldView();
}

void ProcessPCStatusLoopCycle(int tick, int refresh)
{
	if (gWVFlag)
		ShowWorldView(0);
	nMouseFields = 0;
	if (gPCStatusFlag == 0)
		LPCStatusUpdate(tick, 0);
	else if (gPCStatusFlag == 1)
		PCUpdateCheck(tick, 0);
	nMouseFields = 0;
	if (refresh)
		D6UpdateWorldView();
}

void D6HandleDrawList(void)
{
	int i;
	Size size;

	if (!gDrawListFlag) {
		gDrawListIDX = 0;
		return;
	}

	for (i = 0; i < gDrawListIDX; i++) {
		if (gDrawList[i].transparent) {
			if (g_CardFlag) {
				size.width = gDrawList[i].image->size.width;
				size.height = gDrawList[i].image->size.height;
				D6_Canvas_FillArea(gCanvas, gDrawList[i].at.x, gDrawList[i].at.y, size.width, size.height, COLOR_KEY);
			}
			D6_Bitmap_XDraw16(gDrawList[i].image, gCanvas, gDrawList[i].at);
			if (g_CardFlag)
				Card_OverlayArea(gDrawList[i].at, size);
		} else {
			D6_Bitmap_Draw16(gDrawList[i].image, gCanvas, gDrawList[i].at);
			if (g_CardFlag)
				Card_OverlayArea(gDrawList[i].at, size);
		}
	}
}

void AddDrawList(Bmp16 *image, Point at, int transparent)
{
	gDrawList[gDrawListIDX].image = image;
	gDrawList[gDrawListIDX].at = at;
	gDrawList[gDrawListIDX].transparent = transparent;
	if (++gDrawListIDX >= MAX_DRAWLIST)
		gDrawListIDX--;
}

int PCHasSpecOp(int owner, int mode)
{
	switch (mode) {
	case SPECOP_DRAGONFIRE:
		return HasTrait(owner, TRAIT_DRAGONFIRE) != 0;
	case SPECOP_EVILEYE:
		return HasTrait(owner, TRAIT_EVILEYE) != 0;
	case SPECOP_VAMPIREBREATH:
		return HasTrait(owner, TRAIT_VAMPIREBREATH) != 0;
	case SPECOP_VAMPIREBITE:
		return HasTrait(owner, TRAIT_VAMPIRISM) != 0;
	case SPECOP_SHADOWCLOAK:
		return HasTrait(owner, TRAIT_CLOAKOFNIGHT) != 0;
	}
	return 0;
}

void SetDefaultSpecOpMode(int owner)
{
	gPCSpecOpMode[owner] = SPECOP_DRAGONFIRE;
	if (PCHasSpecOp(owner, SPECOP_VAMPIREBITE))
		gPCSpecOpMode[owner] = SPECOP_VAMPIREBITE;
	else if (PCHasSpecOp(owner, SPECOP_DRAGONFIRE))
		gPCSpecOpMode[owner] = SPECOP_DRAGONFIRE;
	else if (PCHasSpecOp(owner, SPECOP_EVILEYE))
		gPCSpecOpMode[owner] = SPECOP_EVILEYE;
	else if (PCHasSpecOp(owner, SPECOP_VAMPIREBREATH))
		gPCSpecOpMode[owner] = SPECOP_VAMPIREBREATH;
	else if (PCHasSpecOp(owner, SPECOP_SHADOWCLOAK))
		gPCSpecOpMode[owner] = SPECOP_SHADOWCLOAK;
}

void GetSpecOpOption(int owner)
{
	int mode, target;

	if (!PCHasSpecOp(owner, gPCSpecOpMode[owner])) {
		SetDefaultSpecOpMode(owner);
		if (!PCHasSpecOp(owner, gPCSpecOpMode[owner]))
			return;
	}
	if (SB_Tag.field)
		SB_FreeTag();
	if (gPCReadyMode[owner] == ACTION_SPECOP) {
		mode = gPCSpecOpMode[owner];
		do {
			switch (mode) {
			case SPECOP_DRAGONFIRE:
				mode = SPECOP_EVILEYE;
				break;
			case SPECOP_EVILEYE:
				mode = SPECOP_VAMPIREBREATH;
				break;
			case SPECOP_VAMPIREBREATH:
				mode = SPECOP_VAMPIREBITE;
				break;
			case SPECOP_VAMPIREBITE:
				mode = SPECOP_SHADOWCLOAK;
				break;
			case SPECOP_SHADOWCLOAK:
				mode = SPECOP_DRAGONFIRE;
				break;
			}
			if (PCHasSpecOp(owner, mode))
				gPCSpecOpMode[owner] = mode;
		} while (mode != gPCSpecOpMode[owner]);
	}
	switch (gPCSpecOpMode[owner]) {
	case SPECOP_DRAGONFIRE:
		target = TARGET_OTHER;
		break;
	case SPECOP_EVILEYE:
		target = TARGET_OTHER;
		break;
	case SPECOP_VAMPIREBREATH:
		target = TARGET_OTHER;
		break;
	case SPECOP_VAMPIREBITE:
		target = TARGET_OTHER;
		break;
	case SPECOP_SHADOWCLOAK:
		target = TARGET_ANY;
		break;
	}
	SetPCReadyMode(owner, ACTION_SPECOP, gPCSpecOpMode[owner], target);
	gPartyU[owner] = 1;
	SetActionCursor(owner);
}

void MakeShopItemList(PC *player, int owner, int mode)
{
	long i;
	int item;

	gShopItemCount = 0;
	for (i = 0; i < INVENTORY_NUMOF; i++)
		gShopItemList[i] = -1;
	if (gMonster[owner].npc) {
		if (mode == SHOPMODE_BUY) {
			for (i = 0; i < MAX_NPCITEM; i++) {
				item = gMonster[owner].npc->inventory[i];
				if (item > 0 && Item[item].type != ITEMTYPE_GOLD && !(Item[item].flags & ITEM_NOSELL))
					gShopItemList[gShopItemCount++] = i;
			}
		} else if (mode == SHOPMODE_SELL) {
			for (i = 0; i < PACK_NUMOF; i++) {
				item = player->inventory[i].id;
				if (item && Item[item].type != ITEMTYPE_GOLD && !(Item[item].flags & ITEM_NOSELL) &&
				    !(player->inventory[i].flags & INV_ENCHANTED))
					gShopItemList[gShopItemCount++] = i;
			}
		}
	}
}

void MakeUseItemList(PC *player, int mode)
{
	long i;
	int id;

	gUseItemCount = 0;
	for (i = 0; i < INVENTORY_NUMOF; i++)
		gUseItemList[i] = -1;

	if (!mode) {
		for (i = SLOT_BELT; i <= SLOT_BELT + 2; i++) {
			id = player->inventory[i].id;
			if (id)
				gUseItemList[gUseItemCount++] = i;
		}

		for (i = 0; i < PACK_NUMOF; i++) {
			id = player->inventory[i].id;
			if (id && (Item[id].type == ITEMTYPE_KEY || !Item[id].type) &&
			    Item[id].usable > 0 && ItemIsRestricted(player, id) < 1)
				gUseItemList[gUseItemCount++] = i;
		}

		for (i = 0; i < PACK_NUMOF; i++) {
			id = player->inventory[i].id;
			if (id && Item[id].type != ITEMTYPE_KEY && Item[id].type &&
			    Item[id].usable > 0 && ItemIsRestricted(player, id) < 1)
				gUseItemList[gUseItemCount++] = i;
		}

		for (i = 0; i < PACK_NUMOF; i++) {
			id = player->inventory[i].id;
			if (id && player->inventory[i].enchant.spell > 0 &&
			    !Item[id].usable && ItemIsRestricted(player, id) < 1)
				gUseItemList[gUseItemCount++] = i;
		}

		for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
			if (i == SLOT_BELT || i == SLOT_BELT + 1 || i == SLOT_BELT + 2)
				continue;
			id = player->inventory[i].id;
			if (id && (player->inventory[i].enchant.spell > 0 ||
			    Item[id].usable > 0) && ItemIsRestricted(player, id) < 1)
				gUseItemList[gUseItemCount++] = i;
		}
	} else if (mode == 1) {
		for (i = 0; i < PACK_NUMOF; i++) {
			id = player->inventory[i].id;
			if (id)
				gUseItemList[gUseItemCount++] = i;
		}
	}
}

void CondenseSpellMemory(int owner)
{
	int i, j;

	for (i = 0; i < MAX_SPELLMEMORY - 1; i++) {
		if (gPCSpellMemory[owner][i] == -1) {
			for (j = i; j < MAX_SPELLMEMORY - 1; j++) {
				gPCSpellMemory[owner][j] = gPCSpellMemory[owner][j + 1];
				gPCSpellMemory[owner][j + 1] = -1;
			}
		}
	}
}

void AdvanceSpellMemory(int owner, int direction)
{
	int original, spell, retry;
	long i;

	original = gPCSpellMemory[owner][0];
	if (direction > 0) {
		do {
			CondenseSpellMemory(owner);
			spell = gPCSpellMemory[owner][0];
			gPCSpellMemory[owner][0] = -1;
			for (i = 0; i < MAX_SPELLMEMORY - 1; i++) {
				gPCSpellMemory[owner][i] = gPCSpellMemory[owner][i + 1];
				gPCSpellMemory[owner][i + 1] = -1;
			}
			gPCSpellMemory[owner][MAX_SPELLMEMORY - 1] = spell;
			CondenseSpellMemory(owner);
			spell = gPCSpellMemory[owner][0];
			retry = 0;
			if (spell == -1 || pc[owner].mana[gSpellData[spell].school] <= 0)
				retry = 1;
		} while (retry && spell != original);
	} else if (direction < 0) {
		do {
			CondenseSpellMemory(owner);
			direction = MAX_SPELLMEMORY - 1;
			while (direction > 0 && gPCSpellMemory[owner][direction] == -1)
				--direction;
			spell = gPCSpellMemory[owner][direction];
			gPCSpellMemory[owner][direction] = -1;
			for (i = MAX_SPELLMEMORY - 1; i > 0; i--) {
				gPCSpellMemory[owner][i] = gPCSpellMemory[owner][i - 1];
				gPCSpellMemory[owner][i - 1] = -1;
			}
			gPCSpellMemory[owner][0] = spell;
			CondenseSpellMemory(owner);
			spell = gPCSpellMemory[owner][0];
			retry = 0;
			if (spell == -1 || pc[owner].mana[gSpellData[spell].school] <= 0)
				retry = 1;
		} while (retry && spell != original);
	}

	gPartyU[owner] = 1;
	gLexiClear = gPartyU[owner];
	gMonster[owner].selectedSpell = gPCSpellMemory[owner][0];
	gPCReadyData[owner] = gMonster[owner].selectedSpell;
	gPCKeepSpell[owner] = gPCReadyData[owner];
	gPCReadyTarg[owner] = gSpellData[gPCSpellMemory[owner][0]].target;
}

void AddSpellMemory(int owner, int spell)
{
	long i;

	for (i = 0; i < MAX_SPELLMEMORY; i++) {
		if (gPCSpellMemory[owner][i] == spell)
			gPCSpellMemory[owner][i] = -1;
	}
	CondenseSpellMemory(owner);
	for (i = MAX_SPELLMEMORY - 1; i > 0; i--) {
		gPCSpellMemory[owner][i] = gPCSpellMemory[owner][i - 1];
		gPCSpellMemory[owner][i - 1] = -1;
	}
	gPCSpellMemory[owner][0] = spell;
	CondenseSpellMemory(owner);
}

void GetSpellOption(int owner)
{
	UseMousePointer(mousePtr[MPTR_POINT]);
	gSpecialPointer = SPECPTR_POINT;

	if ((gPCReadyMode[owner] != ACTION_SPELL || gUseItemListFlag) && gPCKeepSpell[owner] != -1) {
		gMonster[owner].selectedSpell = gPCKeepSpell[owner];
		SetPCReadyMode(owner, ACTION_SPELL, gMonster[owner].selectedSpell,
		    gSpellData[gMonster[owner].selectedSpell].target);
		gPartyU[owner] = 1;
	} else {
		if (SB_Tag.field)
			SB_FreeTag();
		gMonster[owner].selectedSpell = -1;
		PCStatusSwitchBox(&pc[owner], owner, owner, PCPAGE_SPELLBOOK);
		if (gMonster[owner].selectedSpell != -1) {
			AddSpellMemory(owner, gMonster[owner].selectedSpell);
			gPCKeepSpell[owner] = gMonster[owner].selectedSpell;
			SetPCReadyMode(owner, ACTION_SPELL, gMonster[owner].selectedSpell,
			    gSpellData[gMonster[owner].selectedSpell].target);
			gPartyU[owner] = 1;
		}
	}

	if (gPCReadyMode[owner] == ACTION_SPELL && gMonster[owner].selectedSpell == -1) {
		if (gPCKeepSpell[owner] != -1) {
			gMonster[owner].selectedSpell = gPCKeepSpell[owner];
			SetPCReadyMode(owner, ACTION_SPELL, gMonster[owner].selectedSpell,
			    gSpellData[gMonster[owner].selectedSpell].target);
		} else {
			gMonster[owner].selectedSpell = gPCReadyData[owner];
			gPCKeepSpell[owner] = gMonster[owner].selectedSpell;
			SetPCReadyMode(owner, ACTION_SPELL, gMonster[owner].selectedSpell,
			    gSpellData[gMonster[owner].selectedSpell].target);
		}
		gPartyU[owner] = 1;
	}

	SetActionCursor(owner);
}

void ScrollUseOption(int owner, int delta)
{
	int mode = pc[owner].orderOps.option[OPTION_USE];
	int i, spell, target, index;

	MakeUseItemList(&pc[owner], mode != 0);
	if (gMonster[owner].selectedItem != -1) {
		for (i = 0; i < gUseItemCount && gMonster[owner].selectedItem != gUseItemList[i]; i++);
		gUseItemIDX = i;
		if (gUseItemIDX >= gUseItemCount)
			gUseItemIDX = 0;
	}

	gMonster[owner].selectedItem = -1;
	if (gUseItemCount > 0) {
		gUseItemIDX = (gUseItemIDX + delta + gUseItemCount) % gUseItemCount;
		gMonster[owner].selectedItem = gUseItemList[gUseItemIDX];
		if (!mode) {
			index = gMonster[owner].selectedItem;
			spell = -1;
			if (pc[owner].inventory[index].enchant.spell > 0)
				spell = ItemSpell(pc[owner].inventory[index].enchant.spell);
			if (spell >= SPELL_SPECIAL)
				target = TARGET_OTHER;
			else if (spell != -1)
				target = gSpellData[spell].target;
			else
				target = TARGET_ANY;
			SetPCReadyMode(owner, ACTION_USE, gMonster[owner].selectedItem, target);
		} else {
			SetPCReadyMode(owner, ACTION_GIVE, gMonster[owner].selectedItem, TARGET_OTHER);
		}
	} else {
		gUseItemIDX = 0;
		SetPCReadyMode(owner, !mode ? ACTION_USE : ACTION_GIVE, gMonster[owner].selectedItem, TARGET_ANY);
	}
	gPartyU[owner] = 1;
}

void GetUseOption(int owner)
{
	int mode, index, spell, target;

	UseMousePointer(mousePtr[MPTR_POINT]);
	gSpecialPointer = SPECPTR_POINT;

	mode = pc[owner].orderOps.option[OPTION_USE];
	gUseItemIDX = 0;
	MakeUseItemList(&pc[owner], mode != 0);
	gMonster[owner].selectedItem = -1;

	if (gPCReadyMode[owner] != ACTION_USE && gPCReadyMode[owner] != ACTION_GIVE) {
		if (gUseItemCount > 0) {
			gMonster[owner].selectedItem = gUseItemList[gUseItemIDX];
			if (!mode) {
				index = gMonster[owner].selectedItem;

				spell = -1;
				if (pc[owner].inventory[index].enchant.spell > 0)
					spell = ItemSpell(pc[owner].inventory[index].enchant.spell);
				if (spell >= SPELL_SPECIAL) {
					if (spell == SPELL_GOLDLAMP)
						target = TARGET_SELF;
					else if (spell == SPELL_MANAPOTION || spell == SPELL_MANAMOREPOTION || spell == SPELL_MANAMAXPOTION)
						target = TARGET_ANY;
					else
						target = TARGET_OTHER;
				} else if (spell != -1) {
					target = gSpellData[spell].target;
				} else {
					target = TARGET_ANY;
				}
				SetPCReadyMode(owner, ACTION_USE, gMonster[owner].selectedItem, target);
			} else {
				SetPCReadyMode(owner, ACTION_GIVE, gMonster[owner].selectedItem, TARGET_OTHER);
			}
			gPartyU[owner] = 1;
		} else {
			SetPCReadyMode(owner, !mode ? ACTION_USE : ACTION_GIVE, -1, TARGET_ANY);
			gPartyU[owner] = 1;
		}
	} else {
		if (SB_Tag.field)
			SB_FreeTag();
		PCStatusSwitchBox(&pc[owner], owner, owner, PCPAGE_INVENTORY);
	}

	SetActionCursor(owner);
}

void ScrollShopOption(int owner, int delta)
{
	int i, old = -1;
	int mode;

	if (gShopItemIDX > 0)
		old = gShopItemList[gShopItemIDX];
	mode = pc[owner].orderOps.option[OPTION_SHOP];
	MakeShopItemList(&pc[owner], gPCReadyData[owner], mode != 0);
	if (old != -1) {
		for (i = 0; i < gShopItemCount && old != gShopItemList[i]; i++);
		gShopItemIDX = i;
		if (gShopItemIDX >= gShopItemCount)
			gShopItemIDX = 0;
	}
	if (gShopItemCount > 0)
		gShopItemIDX = (gShopItemIDX + delta + gShopItemCount) % gShopItemCount;
	else
		gShopItemIDX = 0;
	gLexiClear = 1;
	gPartyU[owner] = 1;
}

void InitShopOption(int owner)
{
	int mode = pc[owner].orderOps.option[OPTION_SHOP];

	gShopItemIDX = 0;
	MakeShopItemList(&pc[owner], gPCReadyData[owner], mode != 0);
	gLexiClear = 1;
	gPartyU[owner] = 1;
}

void SplitTheParty(int owner)
{
	int count[BANNER_NUMOF], i, member, banner;

	memset(count, 0, sizeof(count));
	for (i = 0; i < gPartyN; i++)
		count[pc[gPartyI[i]].orderOps.banner]++;
	if (count[pc[owner].orderOps.banner] < 2)
		return;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (member == owner || pc[member].orderOps.banner != pc[owner].orderOps.banner)
			continue;
		banner = 0;
		while (banner < BANNER_NUMOF && count[banner] > 0)
			banner++;
		if (banner >= BANNER_NUMOF) {
			D6Debug("SPLITPARTY: Unable To Find Unused Banner!", 1);
			return;
		}
		if (!PCSplitLanding(owner, member, SPLITLAND_ALL,
		    gMonster[owner].object->model->radius +
		    gMonster[member].object->model->radius + 64.0, 0.0f)) {
			pc[member].orderOps.banner = banner;
			AssignBannerFollowLeader(banner);
			count[banner]++;
		}
	}
	gNewInfoReady = 1;
}

void GroupTheParty(int owner)
{
	int leader, i, member, companion, banner, j;
	vec4_t delta;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (member == owner || pc[member].orderOps.banner == pc[owner].orderOps.banner)
			continue;
		leader = gBannerLeader[pc[member].orderOps.banner];
		if (gMonster[leader].mount != -1 || (gMonster[leader].motion & MOTION_FLY))
			continue;
		DeltaVec(delta, gMonster[owner].object->collBase, gMonster[leader].object->collBase);
		if (delta[3] > 3072.0f)
			continue;
		if (CameraHit(gTerrain, gMonster[owner].object->collBase, gMonster[leader].object->collBase, 0, 0, 1) & (COLLIDE_HIT | COLLIDE_WALL))
			continue;
		banner = pc[leader].orderOps.banner;
		for (j = 0; j < gPartyN; j++) {
			companion = gPartyI[j];
			if (pc[companion].orderOps.banner == banner && !gMonster[companion].affliction[AFFLICT_POSSESSED] && !gMonster[companion].affliction[AFFLICT_INSANE]) {
				RemOList(gMonster[companion].object, gMonster[companion].position);
				VectorCopy(gMonster[owner].position, gMonster[companion].position);
				AddOList(gMonster[companion].object, gMonster[companion].position);
				GraphObj_CalcCollBase(gMonster[companion].object, gMonster[companion].position);
				pc[companion].orderOps.banner = pc[owner].orderOps.banner;
			}
		}
		AssignBannerFollowLeader(banner);
		AssignPartyFollow(owner);
	}
	gNewInfoReady = 1;
}

void PartyToLocal(int owner, int dest)
{
	ReSpell(owner);
	ResetAffli(owner);
	gLocalS[dest] = 1;
	gLocalI[dest] = dest;
	memcpy(&lpc[dest], &pc[owner], sizeof(PC));
	ReadLPCPortrait(dest);
	PCMCopySnapshot(owner, dest);
}

void ReturnParty(int reason)
{
	int member, i;

	for (i = 0; i < gPartyN; i++) {
		if (pc[gPartyI[i]].owner == gLocalPlayer && (reason == GS_LEAVESPOKE || reason == GS_TOWN)) {
			pc[gPartyI[i]].townNumber = gTownNumber;
			RecordPC(&pc[gPartyI[i]], ROSTER_PARTY);
		}
	}
	gLocalN = 0;
	for (i = 0; i < MAX_PC; i++) {
		gLocalI[i] = 0;
		gLocalS[i] = 0;
	}
	if (gMultiPlayer) {
		for (i = 0; i < gPartyN;) {
			if (pc[gPartyI[i]].owner == gLocalPlayer) {
				if (reason == GS_LEAVESPOKE || reason == GS_TOWN) {
					PartyToLocal(gPartyI[i], gLocalN);
					gLocalN++;
				}
				gLocalAckno = ACKNO_WAIT;
				NetMsg_DELPC(gPartyI[i]);
				WaitForNetAckno();
			} else
				i++;
		}
	} else {
		for (member = 0; member < gPartyN; member++) {
			if (reason == GS_LEAVESPOKE || reason == GS_TOWN) {
				PartyToLocal(gPartyI[member], gLocalN);
				gLocalN++;
			}
		}
		gPartyN = 0;
		for (i = 0; i < MAX_PC; i++) {
			gPartyI[i] = 0;
			gPartyS[i] = 0;
		}
	}
	gPCStatusFlag = 0;
	if (gGameState != GS_GRAVEYARD)
		gGameState = GS_TOWN;
}

void ReturnToTown(int reason)
{
	long i;
	Window *message;
	char file[80];

	if (gGameUnloaded) {
		gPCStatusFlag = 0;
		if (gGameState != GS_GRAVEYARD)
			gGameState = GS_TOWN;
		return;
	}
	g_CardDupBackBuffer = 1;
	Card_SetTimerThread(CARDTIMER_START);
	UseMousePointer(mousePtr[MPTR_HOURGLASS]);
	if (gMultiPlayer) {
		if (gController) {
			for (i = 0; i < MAX_PLAYERS; i++)
				if (gPlayerIds[i] && gPlayerIds[i] != gLocalPlayer && gPlayerLoc[i])
					break;
			if (i < MAX_PLAYERS) {
				message = MessageWindow(spokestr[21]);
				do {
					if (g_CardFlag)
						Card_InitScene();
					CheckW95Msg();
					gClockTicks = MMClockTicks();
					GetMonsterRamping();
					D6ProcessSpoke(gPCaop);
					DrawTextLip();
					for (i = 0; i < MAX_PLAYERS; i++) {
						if (gPlayerIds[i] && gPlayerIds[i] != gLocalPlayer && gPlayerLoc[i])
							break;
					}
					if (g_CardFlag)
						Card_CompleteScene(SCENE_NOVIEW);
				} while (i < MAX_PLAYERS);
				FreeMsgReqWindow(message);
			}
			NewPLoc(PLOC_TOWN);
			for (i = 0; i < gPartyN; i++) {
				if (gMonster[gPartyI[i]].active)
					PCMonsterRemove(gPartyI[i]);
			}
		} else {
			NewPLoc(PLOC_XIT);
			gLocalAckno = ACKNO_WAIT;
			NetMsg_PEXIT();
			WaitForNetAckno();
		}
	} else {
		for (i = 0; i < gPartyN; i++)
			if (gMonster[gPartyI[i]].active)
				PCMonsterRemove(gPartyI[i]);
	}
	NewPLoc(PLOC_TOWN);
	ClosePCJournals();
	if (!gMultiPlayer || gController) {
		sprintf(file, "D6SEG%02d.GAM", gSpokeNumber);
		SegWrite_Segment(file);
		SaveWorldGameData();
	}
	ReturnParty(reason);
	UnloadSpokeSegment();
	UnloadModels();
	SetDialogWindow(DIALOGSIZE_SMALL);
	DoneDialogWindow();
	DoneTextMessages();
	gPCStatusFlag = gSpecialPointer = SPECPTR_NONE;
	if (gGameState != GS_GRAVEYARD)
		gGameState = GS_TOWN;
	gGameUnloaded = 1;
}

void CheckCombatCamera(void)
{
}

void PCFlyMode(int owner, int quiet)
{
	int i, member;

	if (!quiet && gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE)
		return;
	if (gMonster[owner].motion & MOTION_FLY) {
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (pc[member].orderOps.banner == pc[owner].orderOps.banner) {
				gMonster[member].unk_026C = 0;
				gMonster[member].motion &= ~(MOTION_WASFLYING | MOTION_FLY);
			}
		}
		sprintf(zStr, spokestr[104], MyName(owner));
	} else {
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (member != owner && pc[member].orderOps.banner == pc[owner].orderOps.banner &&
			    !(gMonster[member].motion & MOTION_FLY) && !HasTrait(member, TRAIT_FAERYWINGS) &&
			    (gMonster[member].status || gMonster[member].affliction[AFFLICT_PARALYZED] || gMonster[member].affliction[AFFLICT_ASLEEP])) {
				sprintf(zStr, spokestr[105], MyName(owner), MyName(member));
				goto report;
			}
		}
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (pc[member].orderOps.banner == pc[owner].orderOps.banner) {
				gMonster[member].motion |= MOTION_WASFLYING | MOTION_FLY;
				gMonster[member].unk_026C = 0;
			}
		}
		sprintf(zStr, spokestr[103], MyName(owner));
	}
	gMonster[owner].mode = MODE_READY;
	gMonster[owner].nextMode = MODE_READY;
	gMonster[owner].action = MOVE_WALK;
	gMonster[owner].timer = 0;
	IntrMonsterAnimSet(owner, Anim_Ready(owner, ASET_READY), -1, -1, -1);
report:
	if (!quiet)
		QueueCombatMsg(zStr, 1000, COLOR_WHITE);
}

int ProcessChestSpell(int owner, int target)
{
	int id, data;

	if (!IsTrapActive(owner, target))
		return 0;
	if (gPCReadyMode[owner] == ACTION_SPELL) {
		data = gPCReadyData[owner];
		if (gSpellData[data].goodBad != MAGIC_CHEST)
			return 0;
		if (pc[owner].mana[gSpellData[data].school] >= gSpellData[data].manaCost)
			NetMsg_CHESTSPELL(owner, target, data);
		else
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		return 1;
	}
	if (gPCReadyMode[owner] == ACTION_USE) {
		data = gPCReadyData[owner];
		id = pc[owner].inventory[data].id;
		if (!id)
			return 0;
		if (Item[id].usable == USABLE_LOCKPICK)
			NetMsg_CHESTUSE(owner, target, data);
		else
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		return 1;
	}
	return 0;
}

void ProcessAction(int owner, int target)
{
	int id, active, item, spell, object, kind, npc;

	id = target & OBJID_INDEX;
	if (gActionLock[owner])
		return;
	if (gMonster[owner].mode != MODE_READY && gMonster[owner].mode != MODE_MOVE && gMonster[owner].mode != MODE_DISARM) {
		if (!(target & OBJID_MONSTER))
			return;
		if (gPCReadyMode[owner] != ACTION_FIGHT && gPCReadyMode[owner] != ACTION_SPELL && gPCReadyMode[owner] != ACTION_USE &&
		    gPCReadyMode[owner] != ACTION_STEAL && gPCReadyMode[owner] != ACTION_SPECOP && gPCReadyMode[owner] != ACTION_WIZARDEYE)
			return;
	}
	if (gMonster[owner].status)
		return;
	scam_SetBehavior(SCAM_COMBAT);
	if (target & OBJID_SHIPWHEEL) {
		target &= OBJID_INDEX;
		if (gMonster[target].definition->flags & MONREC_WARSHIP) {
			if (gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_MOVE)
				PCOrdersMOUNT(owner, target + OBJID_MONSTER);
		}
	} else if (target & OBJID_MONSTER) {
		if (!gMonster[id].active) {
			ClearTarget();
			return;
		}
		active = 1;
		if (gPCReadyMode[owner] == ACTION_DISARM)
			active = 0;
		else if (gPCReadyMode[owner] == ACTION_LATCH) {
			if (gMonster[id].status == STATUS_OK || gMonster[id].status == STATUS_INANIMATE)
				active = 0;
		} else if (id == owner) {
			if (gPCReadyTarg[owner] == TARGET_OTHER)
				active = 0;
		} else {
			kind = -1;
			spell = -1;
			switch (gPCReadyMode[owner]) {
			case ACTION_FIGHT:
				kind = MAGIC_BAD;
				break;
			case ACTION_SPELL:
				spell = gMonster[owner].selectedSpell;
				kind = GoodBadMagic(gMonster[owner].selectedSpell);
				break;
			case ACTION_USE:
				item = gMonster[owner].selectedItem;
				object = pc[owner].inventory[item].id;
				if (object) {
					if (pc[owner].inventory[item].enchant.spell > 0) {
						spell = ItemSpell(pc[owner].inventory[item].enchant.spell);
						kind = GoodBadMagic(spell);
					}
				}
				break;
			case ACTION_LATCH:
				kind = -1;
				break;
			case ACTION_GIVE:
				kind = MAGIC_GOOD;
				break;
			case ACTION_TALK:
				kind = MAGIC_GOOD;
				break;
			case ACTION_TRADE:
				kind = MAGIC_LEECH;
				break;
			case ACTION_STEAL:
				kind = MAGIC_BAD;
				break;
			case ACTION_SPECOP:
				switch (gPCSpecOpMode[owner]) {
				case SPECOP_DRAGONFIRE:
					kind = MAGIC_BAD;
					break;
				case SPECOP_EVILEYE:
					kind = MAGIC_BAD;
					break;
				case SPECOP_VAMPIREBREATH:
					kind = MAGIC_BAD;
					break;
				case SPECOP_VAMPIREBITE:
					kind = MAGIC_BAD;
					break;
				case SPECOP_SHADOWCLOAK:
					kind = MAGIC_GOOD;
					break;
				}
				break;
			case ACTION_WIZARDEYE:
				kind = MAGIC_BAD;
				break;
			}
			if (id < MAX_PC) {
				if (gSafeMode > SAFEMODE_DEATHMATCH && kind == MAGIC_BAD && (gSafeMode > SAFEMODE_PCGUARD || !gSafeModeOverride))
					active = 0;
			} else {
				if (gMonster[id].definition->flags & MONREC_WARSHIP)
					return;
				if (gMonster[id].definition->flags & MONREC_SHIPWRECK)
					return;
				if ((gMonster[id].definition->flags & MONREC_MOUNT) ||
				    (gMonster[id].definition->flags & MONREC_RAFT)) {
					if (gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_MOVE) {
						if (gMonster[id].status != STATUS_INANIMATE && pc[owner].form)
							PCTalkX(owner, PCTALK_CANTRIDE, MyName(id));
						else
							PCOrdersMOUNT(owner, target);
					}
					return;
				}
				if (gSafeMode > SAFEMODE_DEATHMATCH) {
					if (gMonster[id].npc) {
						npc = gMonster[id].npcId;
						if (!(gNpcMBits[npc] & NPCMBIT_NOSAFEMODE) &&
						    gMonster[id].npc->enemy == -1) {
							if (kind == MAGIC_BAD) {
								if (!gSafeModeOverride)
									active = 0;
								else
									gNpcMBits[npc] |= NPCMBIT_NOSAFEMODE;
							}
						} else if (kind == MAGIC_BAD)
							gNpcMBits[npc] |= NPCMBIT_NOSAFEMODE;
					}
					if (kind != MAGIC_BAD && kind != MAGIC_GOOD && kind != MAGIC_LEECH && !gSafeModeOverride)
						active = 0;
				}
			}
			if (gPCReadyTarg[owner] == TARGET_SELF)
				active = 0;
		}
		if (gMonster[id].status >= STATUS_DEAD && gPCReadyMode[owner] != ACTION_LATCH && gPCReadyMode[owner] != ACTION_STEAL &&
		    (spell == -1 || gSpellData[spell].goodBad != MAGIC_RAISE))
			active = 0;
		if (kind == MAGIC_CHEST)
			active = 0;
		if (active) {
			if (PCReply[owner].active && id != PCReply[owner].actor)
				AbortReply(owner);
			Monster_SetTarget(owner, id, 0);
			switch (gPCReadyMode[owner]) {
			case ACTION_FIGHT:
				NetMsg_FIGHT(owner, gMonster[owner].target);
				break;
			case ACTION_SPELL:
				NetMsg_SPELL(owner, gMonster[owner].target, gPCReadyData[owner]);
				break;
			case ACTION_USE:
				NetMsg_USEITEM(owner, gMonster[owner].target, gPCReadyData[owner]);
				break;
			case ACTION_GIVE:
				PCOrdersGIVE(owner, target, gPCReadyData[owner]);
				break;
			case ACTION_STEAL:
				NetMsg_STEAL(owner, gMonster[owner].target);
				break;
			case ACTION_TALK:
				SendTalk(owner, gMonster[owner].target);
				break;
			case ACTION_LATCH:
				PCOrdersLATCHBODY(owner, target);
				break;
			case ACTION_SPECOP:
				switch (gPCSpecOpMode[owner]) {
				case SPECOP_DRAGONFIRE:
					NetMsg_SPECOP(owner, gMonster[owner].target, SPECOP_DRAGONFIRE);
					break;
				case SPECOP_EVILEYE:
					NetMsg_SPECOP(owner, gMonster[owner].target, SPECOP_EVILEYE);
					break;
				case SPECOP_VAMPIREBREATH:
					NetMsg_SPECOP(owner, gMonster[owner].target, SPECOP_VAMPIREBREATH);
					break;
				case SPECOP_VAMPIREBITE:
					NetMsg_VBITE(owner, gMonster[owner].target);
					break;
				case SPECOP_SHADOWCLOAK:
					NetMsg_HIDE(owner);
					break;
				}
				break;
			case ACTION_TRADE:
				if (gPCReadyData[owner] == gMonster[owner].target && gShopItemCount > 0 && gShopItemList[gShopItemIDX] != -1)
					NetMsg_NPCBUYSELL(owner, gPCReadyData[owner], pc[owner].orderOps.option[OPTION_SHOP], gShopItemList[gShopItemIDX]);
				else
					Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				break;
			case ACTION_DISARM:
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
				break;
			case ACTION_WIZARDEYE:
				gMonster[owner].selectedItem = -1;
				gPCReadyData[owner] = -1;
				SetPCReadyMode(owner, ACTION_FIGHT, 0, TARGET_OTHER);
				SetBallGlow(owner);
				SetActionCursor(owner);
				gPartyU[owner] = 1;
				gLexiClear = 1;
				NetMsg_FIGHT(owner, gMonster[owner].target);
				break;
			}
		} else
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
	} else if (target & OBJID_ITEM) {
		if (gPCReadyMode[owner] != ACTION_DISARM && !(target & OBJID_MISSILE))
			PCOrdersGET(owner, target);
	} else if (target & OBJID_PROP) {
		if (gPCReadyMode[owner] != ACTION_DISARM) {
			if (Prop[gTerrObjData[id]]->flags & PROPF_SWITCH) {
				if (!ProcessChestSpell(owner, target))
					PCOrdersHITSW(owner, target);
			} else if (Prop[gTerrObjData[id]]->flags & PROPF_FOUNTAIN)
				PCOrdersFOUNTAIN(owner, target);
			else if (gPCReadyMode[owner] == ACTION_LATCH)
				PCOrdersLATCHPROP(owner, target);
			else if (Prop[gTerrObjData[id]]->flags & PROPF_CHEST) {
				if (!ProcessChestSpell(owner, target)) {
					if (InTouchRange(owner, target, 1280, TOUCH_OBJECT))
						NetMsg_INSPECT(owner, target);
					else
						PCOrdersTCHEST(owner, target);
				}
			} else if (Prop[gTerrObjData[id]]->flags & PROPF_SMASH)
				PCOrdersSMASH(owner, target);
		}
	} else if (target & TARGET_BSPENTITY) {
		if (gPCReadyMode[owner] != ACTION_DISARM)
			NetMsg_HITSW(owner, target);
	}
}

void SetActionCursor(int owner)
{
	gSpecialPointer = SPECPTR_NONE;
	switch (gPCReadyMode[owner]) {
	case ACTION_SPELL:
		UseMousePointer(mousePtr[MPTR_SORCERY]);
		break;
	case ACTION_GIVE:
		UseMousePointer(mousePtr[MPTR_GIVE]);
		break;
	case ACTION_LATCH:
		UseMousePointer(mousePtr[MPTR_DRAG]);
		break;
	case ACTION_SPECOP:
		switch (gPCSpecOpMode[owner]) {
		case SPECOP_DRAGONFIRE:
			UseMousePointer(mousePtr[MPTR_BREATH]);
			break;
		case SPECOP_EVILEYE:
			UseMousePointer(mousePtr[MPTR_GAZE]);
			break;
		case SPECOP_VAMPIREBREATH:
			UseMousePointer(mousePtr[MPTR_CURSE]);
			break;
		case SPECOP_VAMPIREBITE:
			UseMousePointer(mousePtr[MPTR_VAMPIRE]);
			break;
		case SPECOP_SHADOWCLOAK:
			UseMousePointer(mousePtr[MPTR_HIDE]);
			break;
		}
		break;
	case ACTION_USE:
		UseMousePointer(mousePtr[MPTR_USE]);
		break;
	case ACTION_STEAL:
	case ACTION_DISARM:
		UseMousePointer(mousePtr[MPTR_THIEF]);
		break;
	case ACTION_TALK:
		UseMousePointer(mousePtr[MPTR_TALK]);
		break;
	case ACTION_TRADE:
		UseMousePointer(mousePtr[MPTR_POINT]);
		gSpecialPointer = SPECPTR_POINT;
		break;
	case ACTION_WIZARDEYE:
		UseMousePointer(mousePtr[MPTR_POINT]);
		gSpecialPointer = SPECPTR_POINT;
		break;
	case ACTION_FIGHT:
	default:
		UseMousePointer(mousePtr[MPTR_FIGHT]);
		break;
	}
}

void ProcessRosterAction(int owner, int target)
{
	vec4_t delta;
	float distance = 0;
	int bad, kind, item;

	if (pc[owner].orderOps.banner != pc[target].orderOps.banner) {
		DeltaVec(delta, gMonster[owner].position, gMonster[target].position);
		distance = delta[3];
		if (CameraHit(gTerrain, gMonster[owner].object->collBase, gMonster[target].object->collBase, 0, 0, 0) & (COLLIDE_HIT | COLLIDE_WALL)) {
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			return;
		}
	}
	bad = 1;
	switch (gPCReadyMode[owner]) {
	case ACTION_SPELL:
		if (distance < 6 * TILE_SIZE) {
			kind = GoodBadMagic(gMonster[owner].selectedSpell);
			if (kind == MAGIC_HEAL || kind == MAGIC_CURE || kind == MAGIC_BLESS || kind == MAGIC_RAISE ||
			    kind == MAGIC_UTILITY || kind == MAGIC_GOOD) {
				ProcessAction(owner, OBJID_MONSTER + target);
				bad = 0;
			}
		}
		break;
	case ACTION_USE:
		item = gMonster[owner].selectedItem;
		if (distance < 6 * TILE_SIZE && pc[owner].inventory[item].enchant.spell > 0) {
			kind = GoodBadMagic(ItemSpell(pc[owner].inventory[item].enchant.spell));
			if (kind == MAGIC_HEAL || kind == MAGIC_CURE || kind == MAGIC_BLESS || kind == MAGIC_RAISE ||
			    kind == MAGIC_UTILITY || kind == MAGIC_GOOD) {
				ProcessAction(owner, OBJID_MONSTER + target);
				bad = 0;
			}
		}
		break;
	case ACTION_GIVE:
		if (distance < 2 * TILE_SIZE) {
			ProcessAction(owner, OBJID_MONSTER + target);
			bad = 0;
		}
		break;
	case ACTION_SPECOP:
		if (gPCSpecOpMode[owner] == SPECOP_SHADOWCLOAK && owner == target) {
			ProcessAction(owner, OBJID_MONSTER + target);
			bad = 0;
		}
		break;
	}
	if (bad)
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
}

void DragPC(int owner, int original)
{
	int offset, down, slot, i;

	gDragFlag = 1;
	if (gMouseNoDraw)
		gMouseNoDraw = 0;
	offset = original * 80 - gMousepos.y;
	gDragY = gMousepos.y + offset;
	gDragBox = original;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	while (down) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		GetMonsterRamping();
		D6ProcessSpoke(owner);
		ClearTarget();
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT))
			gDragY = gMousepos.y + offset;
		if (gDragY < 0)
			gDragY = 0;
		else if (gDragY >= 400)
			gDragY = 400;
		gDragBox = (gDragY + 40.0) * 0.0125;
		if (gDragBox < 0)
			gDragBox = 0;
		else if (gDragBox >= MAX_PC)
			gDragBox = MAX_PC - 1;
		gNewInfoReady = 1;
		slot = PCUpdateCheck(owner, 0);
		if (PCReply[owner].active || gPCReadyMode[owner] == ACTION_TALK) {
			if (PCReply[owner].active)
				slot = ReplyReq(slot, owner);
			else
				slot = LexiReq(slot, owner);
		}
		if (gMoveArrowFlag)
			slot = MoveArrows(owner, slot);
		DrawTextLip();
		SetModeButtons(owner, slot);
		D6UpdateWorldView();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
		if (CheckTerminateGameLoop())
			down = 0;
	}
	if (gDragBox >= gPartyN)
		gDragBox = gPartyN - 1;
	if (original < gDragBox) {
		for (i = original; i < gDragBox; i++)
			gPartyI[i] = gPartyI[i + 1];
		gPartyI[gDragBox] = owner;
	} else if (original > gDragBox) {
		for (i = original; i > gDragBox; i--)
			gPartyI[i] = gPartyI[i - 1];
		gPartyI[gDragBox] = owner;
	}
	gDragFlag = 0;
	gNewInfoReady = 1;
	ClearTarget();
	nMouseFields = 0;
	ClearMouseButtons();
}

void SendTalk(int owner, int npc)
{
	LexiconRec *request = &PCLexicon[owner];
	int i, alternate, key, topic = -1;
	float otherRange, listenerRange;
	vec4_t separation;

	if (request->key == -1 && !gLexiInKey[0])
		return;
	if (npc == -1 && !gMultiPlayer) {
		listenerRange = 16384;
		alternate = -1;
		otherRange = 6144;
		for (i = 0; i < numActiveNpc; i++) {
			if (gMonster[ActiveNpc[i]].status && gMonster[ActiveNpc[i]].status != STATUS_INANIMATE)
				continue;
			DeltaVec(separation, gMonster[owner].position, gMonster[ActiveNpc[i]].position);
			if (gMonster[ActiveNpc[i]].npc->link[owner]) {
				if (separation[3] < listenerRange) {
					listenerRange = separation[3];
					npc = ActiveNpc[i];
				}
			} else if (separation[3] < otherRange) {
				otherRange = separation[3];
				alternate = ActiveNpc[i];
			}
		}
		if (npc == -1)
			npc = alternate;
	}
	if (gLexiInKey[0])
		key = FindInputKey(npc, gLexiInKey);
	else
		key = request->key;
	if (npc != -1 && gMonster[npc].npcId) {
		if (gMonster[npc].status < STATUS_DEAD)
			NetMsg_NPCTLK(npc, owner, topic, key, gLexiInKey);
		else
			PCLocalMsg(owner, topic, key, gLexiInKey);
	} else {
		if (npc < MAX_PC && gMultiPlayer)
			PCChatMsg(owner, npc, key, gLexiInKey);
		PCLocalMsg(owner, topic, key, gLexiInKey);
	}
	PCLexicon[owner].key = -1;
	gLexiInKey[0] = 0;
	gLexiRefresh = 2;
}

int SetDialogSkull(int owner, int slot)
{
	Point pos;

	gSkullButtI = slot;
	gSkullButtN = 0;
	pos.x = gDialogSkullX[gDialogYSizeIndex];
	pos.y = gDialogSkullY[gDialogYSizeIndex] - PCLexicon[owner].scroll;

	buttVal[slot] = 0;
	buttX[slot] = pos.x;
	buttY[slot] = pos.y;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + gLexiSkull->size.width,
	    buttY[slot] + gLexiSkull->size.height);

	slot++;
	gSkullButtN = slot - gSkullButtI;
	return slot;
}

void ScrollDialog(int owner)
{
	int top, position, previous, down, offset, slot, limit;

	SetDialogWindow(DIALOGSIZE_LARGE);
	position = PCLexicon[owner].scroll;
	top = gDialogSkullY[gDialogYSizeIndex];
	offset = gMousepos.y - top - position;
	previous = -1;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	limit = GetMaxDialogScroll();
	if (limit > maxDialogScroll[gDialogYSizeIndex])
		limit = maxDialogScroll[gDialogYSizeIndex];

	while (down) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		GetMonsterRamping();
		D6ProcessSpoke(owner);
		ClearTarget();
		nMouseFields = 0;

		if (GetMouseButton(MOUSEBUTT_LEFT))
			position = top - (gMousepos.y - offset);
		if (position < 0)
			position = 0;
		else if (position > maxDialogScroll[gDialogYSizeIndex])
			position = maxDialogScroll[gDialogYSizeIndex];
		PCLexicon[owner].scroll = position;
		if (position != previous) {
			previous = position;
			SetDialogScroll(limit * position / maxDialogScroll[gDialogYSizeIndex]);
		}

		slot = PCUpdateCheck(owner, 0);
		if (gMoveArrowFlag)
			slot = MoveArrows(owner, slot);
		DrawTextLip();
		slot = SetModeButtons(owner, slot);
		slot = SetDialogSkull(owner, slot);
		D6UpdateWorldView();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
		if (CheckTerminateGameLoop())
			down = 0;
	}

	PCLexicon[owner].scroll = 0;
	SetDialogWindow(DIALOGSIZE_SMALL);
	ClearTarget();
	nMouseFields = 0;
	ClearMouseButtons();
}

void ScrollTrapReqDialog(int owner, int type, int difficulty, int percent, int action)
{
	int slot, index, scroll, position, offset;
	int down, previous, top, limit;

	position = PCLexicon[owner].scroll;
	index = gDialogYSizeIndex;
	top = gDialogSkullY[index];
	offset = gMousepos.y - top - position;
	previous = -1;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	limit = GetMaxDialogScroll();
	if (limit > maxDialogScroll[gDialogYSizeIndex])
		limit = maxDialogScroll[gDialogYSizeIndex];

	while (down) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		GetMonsterRamping();
		D6ProcessSpoke(owner);
		ClearTarget();
		nMouseFields = 0;

		if (GetMouseButton(MOUSEBUTT_LEFT))
			position = top - (gMousepos.y - offset);
		if (position < 0)
			position = 0;
		else if (position > maxDialogScroll[gDialogYSizeIndex])
			position = maxDialogScroll[gDialogYSizeIndex];
		PCLexicon[owner].scroll = position;
		if (position != previous) {
			scroll = limit * position / maxDialogScroll[gDialogYSizeIndex];
			SetDialogScroll(scroll);
			previous = position;
		}

		slot = PCUpdateCheck(owner, 0);
		if (gMoveArrowFlag)
			slot = MoveArrows(owner, slot);
		DrawTextLip();
		slot = SetModeButtons(owner, slot);
		slot = SetDialogSkull(owner, slot);
		DisarmTrapReq(slot, owner, type, difficulty, action == 2 ? 0 : percent, 1);
		D6UpdateWorldView();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
		if (CheckTerminateGameLoop())
			down = 0;
	}

	PCLexicon[owner].scroll = 0;
	SetDialogWindow(DIALOGSIZE_TRAP);
	ClearTarget();
	nMouseFields = 0;
	ClearMouseButtons();
}

void MarkLexiWord(int owner, int key)
{
	int j, member, searching, i;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].orderOps.banner == pc[owner].orderOps.banner || pc[member].owner == pc[owner].owner) {
			searching = 1;
			for (j = 0; j < pc[member].lexiconN && searching; j++) {
				if (abs(pc[member].lexicon[j]) == abs(key)) {
					pc[member].lexicon[j] = abs(key);
					searching = 0;
				}
			}
		}
	}
	searching = 1;
	for (i = 0; i < gLexiconListIDX && searching; i++) {
		if (abs(gLexiconList[i]) == key) {
			gLexiconList[i] = abs(gLexiconList[i]);
			searching = 0;
		}
	}
}

void ProcessLexicon(int key, int row)
{
	int owner = gPCaop;
	LexiconRec *request = &PCLexicon[owner];

	if (key) {
		if (PCReply[gPCaop].active) {
			gLexiHiLite = abs(key);
			HiLiteReplyButt(PCReply[gPCaop].actor, abs(key) - 1, gPCaop, 12, 338);
			if (key > 0) {
				request->key = buttVal[abs(key) - 1];
				gLexiInKey[0] = 0;
				NPCOpReply(PCReply[gPCaop].actor, gPCaop, PCReply[gPCaop].reply,
				    request->key, PCReply[gPCaop].response);
				PCLexicon[gPCaop].key = -1;
				gLexiRefresh = 2;
				gLexiInKey[0] = 0;
			}
		} else {
			gLexiHiLite = abs(key);
			HiLiteLexiButt(abs(key) - 1, gPCaop, row, 12, 338);
			if (key > 0) {
				request->key = buttVal[abs(key) - 1];
				gLexiInKey[0] = 0;
				MarkLexiWord(gPCaop, abs(request->key));
			}
		}
	}
}

int MoveArrows(int owner, int slot)
{
	Point at;
	Size size;
	long i;

	gMoveArrowButtI = slot;
	gMoveArrowButtN = 0;
	if (gDialogYSizeIndex == DIALOGSIZE_LARGE)
		return slot;
	gMoveArrowY = PCCamRotation[owner][0] * 0.0625f + 18.0f;
	if (gMoveArrowY < 0)
		gMoveArrowY = 0;
	else if (gMoveArrowY > MOVESLIDER_RANGE)
		gMoveArrowY = MOVESLIDER_RANGE;
	size.width = MOVEARROW_SIZE;
	size.height = MOVEARROW_SIZE;

	for (i = 0; i < NUM_MOVEARROWS; i++) {
		at.x = MOVEARROW_X + (i % 3) * 19;
		at.y = MOVEARROW_Y + (i / 3) * 19;
		buttX[slot] = at.x;
		buttY[slot] = at.y;
		buttVal[slot] = i;
		SetMField(buttX[slot], buttY[slot], buttX[slot] + MOVEARROW_SIZE, buttY[slot] + MOVEARROW_SIZE);
		slot++;
		if (gMoveArrowStatus[i]) {
			at.x++;
			at.y++;
		}
		D6_Bitmap_Draw16(gMoveArrow[i], gCanvas, at);
		if (g_CardFlag)
			Card_OverlayArea(at, size);
	}
	at.x = 528;
	at.y = MOVEARROW_Y;
	D6_Bitmap_Draw16(gMoveArrow[MOVEARROWPIC_TRACK], gCanvas, at);
	if (g_CardFlag) {
		size.width = gMoveArrow[MOVEARROWPIC_TRACK]->size.width;
		size.height = gMoveArrow[MOVEARROWPIC_TRACK]->size.height;
		Card_OverlayArea(at, size);
	}
	at.x = 524;
	at.y = gMoveArrowY + 321;
	if (g_CardFlag) {
		size.width = gMoveArrow[MOVEARROWPIC_SLIDER]->size.width;
		size.height = gMoveArrow[MOVEARROWPIC_SLIDER]->size.height;
		D6_Canvas_FillArea(gCanvas, at.x, at.y, size.width, size.height, COLOR_KEY);
	}
	D6_Bitmap_XDraw16(gMoveArrow[MOVEARROWPIC_SLIDER], gCanvas, at);
	if (g_CardFlag)
		Card_OverlayArea(at, size);
	buttX[slot] = at.x;
	buttY[slot] = at.y;
	buttVal[slot] = MOVEARROWPIC_SLIDER;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + 14, buttY[slot] + 14);
	slot++;
	gMoveArrowButtN = slot - gMoveArrowButtI;
	return slot;
}

void ScrollCamUD(int owner)
{
	int down, angle, offset, slot;

	if (owner < 0 || owner >= MAX_PC)
		return;
	if (gMouseFreeze) {
		gMouseFreeze = 0;
		gMouseFreezeMode = 0;
		SetActionCursor(owner);
	}
	offset = gMousepos.y - MOVEARROW_Y - gMoveArrowY;
	down = GetMouseButton(MOUSEBUTT_LEFT);
	while (down) {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		GetMonsterRamping();
		D6ProcessSpoke(owner);
		ClearTarget();
		nMouseFields = 0;
		if (GetMouseButton(MOUSEBUTT_LEFT))
			gMoveArrowY = gMousepos.y - MOVEARROW_Y - offset;
		if (gMoveArrowY < 0)
			gMoveArrowY = 0;
		else if (gMoveArrowY > MOVESLIDER_RANGE)
			gMoveArrowY = MOVESLIDER_RANGE;
		angle = (gMoveArrowY - MOVESLIDER_RANGE / 2) * 16;
		if (angle > MAX_CAMPITCH)
			angle = MAX_CAMPITCH;
		else if (angle < -MAX_CAMPITCH)
			angle = -MAX_CAMPITCH;
		PCCamRotation[owner][0] = angle;
		slot = PCUpdateCheck(owner, 0);
		DrawCompass(gMonster[owner].rotation[1]);
		if (PCReply[owner].active || gPCReadyMode[owner] == ACTION_TALK) {
			slot = PCReply[owner].active ? ReplyReq(slot, owner) : LexiReq(slot, owner);
		}
		slot = MoveArrows(owner, slot);
		DrawTextLip();
		SetModeButtons(owner, slot);
		D6UpdateWorldView();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
		down = GetMouseButton(MOUSEBUTT_LEFT);
		if (CheckTerminateGameLoop())
			down = 0;
	}
	ClearTarget();
	nMouseFields = 0;
	ClearMouseButtons();
}

void PassPCTurn(void)
{
	int i, member, old, found;
	u32 best;

	gPCPassFlag = 0;
	if (gMultiPlayer)
		return;
	if (gMonster[gPCaop].mode == MODE_READY ||
	    gMonster[gPCaop].mode == MODE_MOVE) {
		old = gPCaop;
		NextPCAOPNextOrder();
		if (old != gPCaop)
			return;
	}
	if (!gMonstersRamping)
		return;
	best = 0xfffffff0UL;
	found = 0;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active && !gMonster[member].status &&
		    gMonster[member].mode == MODE_WAIT &&
		    gMonster[member].timer < best) {
			found = 1;
			best = gMonster[member].timer;
		}
	}
	if (found)
		gAutoJumpClock = best;
}

int MaskTarget16(Bmp16 *image)
{
	int y, x;
	u16 *line;
	u16 color;

	x = WORLDVIEW_X + WORLDVIEW_WIDTH - image->size.width;
	y = WORLDVIEW_Y + WORLDVIEW_HEIGHT - image->size.height;
	if (x <= gMousepos.x && y <= gMousepos.y) {
		x = gMousepos.x - x;
		y = gMousepos.y - y;
		if (x < image->size.width && y < image->size.height) {
			line = (u16 *)image->surface + y * image->size.width;
			color = line[x];
			if (color)
				return 1;
		}
	}
	return 0;
}

void SetBallGlow(int owner)
{
	gBallGlow[HOTKEY_FIGHT] = 0;
	gBallGlow[HOTKEY_SPELL] = 0;
	gBallGlow[HOTKEY_USE] = 0;
	gBallGlow[HOTKEY_THIEF] = 0;
	gBallGlow[HOTKEY_TALK] = 0;
	gBallGlow[HOTKEY_DRAG] = 0;
	gBallGlow[HOTKEY_SPECOP] = 0;
	gBallGlow[HOTKEY_ORDERS] = 0;
	switch (gPCReadyMode[owner]) {
	case ACTION_FIGHT:
		gBallGlow[HOTKEY_FIGHT] = 1;
		break;
	case ACTION_SPELL:
		gBallGlow[HOTKEY_SPELL] = 1;
		break;
	case ACTION_USE:
	case ACTION_GIVE:
		gBallGlow[HOTKEY_USE] = 1;
		break;
	case ACTION_STEAL:
		gBallGlow[HOTKEY_THIEF] = 1;
		break;
	case ACTION_TALK:
		gBallGlow[HOTKEY_TALK] = 1;
		break;
	case ACTION_LATCH:
		gBallGlow[HOTKEY_DRAG] = 1;
		break;
	case ACTION_SPECOP:
		gBallGlow[HOTKEY_SPECOP] = 1;
		break;
	case ACTION_WIZARDEYE:
		gBallGlow[HOTKEY_ORDERS] = 1;
		break;
	}
}

void ProcessModeOp(int owner, int mode)
{
	switch (mode) {
	case HOTKEY_FIGHT:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_FIGHT] = -1;
		if (gPCReadyMode[owner] == ACTION_FIGHT && !gUseItemListFlag) {
			UseMousePointer(mousePtr[MPTR_POINT]);
			gSpecialPointer = SPECPTR_POINT;
			if (SB_Tag.field)
				SB_FreeTag();
			PCStatusSwitchBox(&pc[owner], owner, owner, PCPAGE_INVENTORY);
		} else {
			SetPCReadyMode(owner, ACTION_FIGHT, 0, TARGET_OTHER);
			gPartyU[owner] = 1;
		}
		SetBallGlow(owner);
		SetActionCursor(owner);
		break;
	case HOTKEY_SPELL:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_SPELL] = 1;
		GetSpellOption(owner);
		gBallPress[HOTKEY_SPELL] = 0;
		if (gPCReadyMode[owner] == ACTION_SPELL) {
			gBallPress[HOTKEY_SPELL] = -1;
			gPartyU[owner] = 1;
			SetBallGlow(owner);
			SetActionCursor(owner);
		}
		break;
	case HOTKEY_USE:
	case HOTKEY_GIVE:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_USE] = 1;
		GetUseOption(owner);
		gBallPress[HOTKEY_USE] = 0;
		if (gPCReadyMode[owner] == ACTION_USE || gPCReadyMode[owner] == ACTION_GIVE) {
			gBallPress[HOTKEY_USE] = -1;
			gPartyU[owner] = 1;
			SetBallGlow(owner);
			SetActionCursor(owner);
		}
		break;
	case HOTKEY_ORDERS:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_ORDERS] = -1;
		if (gPCReadyMode[owner] == ACTION_WIZARDEYE && !gUseItemListFlag) {
			if (g_pJHPMap) {
				UseMousePointer(mousePtr[MPTR_POINT]);
				gSpecialPointer = SPECPTR_POINT;
				if (SB_Tag.field)
					SB_FreeTag();
				PCStatusSwitchBox(&pc[owner], owner, owner, PCPAGE_AUTOMAP);
			}
		} else {
			SetPCReadyMode(owner, ACTION_WIZARDEYE, 0, TARGET_OTHER);
			gPartyU[owner] = 1;
		}
		SetBallGlow(owner);
		SetActionCursor(owner);
		break;
	case HOTKEY_THIEF:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_THIEF] = -1;
		SetPCReadyMode(owner, ACTION_STEAL, 0, TARGET_OTHER);
		gPartyU[owner] = 1;
		SetBallGlow(owner);
		SetActionCursor(owner);
		break;
	case HOTKEY_TALK:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_TALK] = -1;
		SetPCReadyMode(owner, ACTION_TALK, 0, TARGET_OTHER);
		gPartyU[owner] = 1;
		SetBallGlow(owner);
		SetActionCursor(owner);
		ClearPCLexiReq(owner, 1);
		break;
	case HOTKEY_DRAG:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_DRAG] = -1;
		SetPCReadyMode(owner, ACTION_LATCH, 0, TARGET_ANY);
		gPartyU[owner] = 1;
		SetBallGlow(owner);
		SetActionCursor(owner);
		break;
	case HOTKEY_SPECOP:
		Monster_SetTarget(owner, -1, 0);
		gBallPress[HOTKEY_SPECOP] = 1;
		GetSpecOpOption(owner);
		gBallPress[HOTKEY_SPECOP] = 0;
		if (gPCReadyMode[owner] == ACTION_SPECOP) {
			gPartyU[owner] = 1;
			gBallPress[HOTKEY_SPECOP] = -1;
			SetBallGlow(owner);
			SetActionCursor(owner);
		}
		break;
	}
	gLexiClear = 1;
	gWizardEye = 0;
}

void SetPCAOPNextOrder(int owner)
{
	int i;

	for (i = 0; i < gPartyN && owner != gPCNextOrder[i]; i++);
	if (i == gPartyN) {
		D6Debug("DEEP6: NextOrder newaop not in NextOrder list!", 1);
		i = gPartyN - 1;
	}
	for (; i < gPartyN - 1; i++)
		gPCNextOrder[i] = gPCNextOrder[i + 1];
	gPCNextOrder[gPartyN - 1] = owner;
}

void InitPCAOPNextOrder(int owner)
{
	int i, start, dest;

	for (start = 0; start < gPartyN && gPartyI[start] != owner; start++);
	dest = 0;
	for (i = start; i < gPartyN; i++)
		gPCNextOrder[dest++] = gPartyI[i];
	for (i = 0; i < start; i++)
		gPCNextOrder[dest++] = gPartyI[i];
	SetPCAOPNextOrder(owner);
}

void SetPCAOP(int owner)
{
	int index;

	Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
	if (PCReply[gPCaop].active)
		AbortReply(gPCaop);
	if (gMonster[gPCaop].mode == MODE_MOVE) {
		gMonster[gPCaop].mode = MODE_READY;
		gMonster[gPCaop].nextMode = MODE_READY;
		gMonster[gPCaop].action = 0;
		EndWalk(gPCaop);
	}
	if (pc[gPCaop].orderOps.banner == pc[owner].orderOps.banner) {
		if (gMonster[gPCaop].mount != -1 && gMonster[owner].mount == -1)
			SwapRider(gPCaop, owner);
		else if ((gMonster[owner].motion & MOTION_UNDERWATER) && gMonster[owner].height < gMonster[gPCaop].height)
			gMonster[owner].position[1] = gMonster[gPCaop].position[1] + gMonster[gPCaop].height - gMonster[owner].height;
		if (gMonster[gPCaop].motion & MOTION_JUMP)
			gMonster[owner].motion |= MOTION_JUMP;
		else
			gMonster[owner].motion &= ~MOTION_JUMP;
		gMonster[owner].impulse[0] = gMonster[gPCaop].impulse[0];
		gMonster[owner].impulse[1] = gMonster[gPCaop].impulse[1];
		gMonster[owner].impulse[2] = gMonster[gPCaop].impulse[2];
		gMonster[owner].impulseSpeed = gMonster[gPCaop].impulseSpeed;
		gMonster[gPCaop].motion &= ~MOTION_JUMP;
	}
	gPCaop = owner;
	gPCidx = owner;
	AssignPartyFollow(owner);
	SetCamMan(gPCaop);
	if (gPCCombatID[gPCaop]) {
		index = gPCCombatID[gPCaop] & OBJID_INDEX;
		if (gPCCombatID[gPCaop] & OBJID_MONSTER) {
			if (!gMonster[index].active || !gMonster[index].object)
				gPCCombatID[gPCaop] = 0;
		} else if ((gPCCombatID[gPCaop] & (OBJID_PROP | OBJID_ITEM)) && !gTerrObj[index])
			gPCCombatID[gPCaop] = 0;
	}
	ResetRemoteCamera(gCamera);
	SetPCAOPNextOrder(gPCaop);
	ClearActionQ(-1);
	gResetSkyFlag = 1;
	SetBallGlow(gPCaop);
	SetActionCursor(gPCaop);
	gRefreshModeButtons = 1;
	gRefreshStoneButtons = 1;
	gNewInfoReady = 1;
	gLexiClear = 1;
}

void NextPCAOPNextOrder(void)
{
	int i, owner;

	for (i = 0; i < gPartyN; i++) {
		owner = gPCNextOrder[i];
		if (gMonster[owner].active && !gMonster[owner].status &&
		    pc[owner].owner == gLocalPlayer && !gMonster[owner].affliction[AFFLICT_POSSESSED] &&
		    !gMonster[owner].affliction[AFFLICT_INSANE]) {
			if ((gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_MOVE) && owner != gPCaop) {
				SetPCAOP(owner);
				i = gPartyN;
			}
		}
	}
}

int MaybeSelectNewPC(int current, int next)
{
	if (pc[next].owner == gLocalPlayer &&
	    !gMonster[next].affliction[AFFLICT_POSSESSED] && !gMonster[next].affliction[AFFLICT_INSANE])
		return 1;
	return 0;
}

int SelectNewPC(int old, int owner)
{
	if (pc[owner].owner == gLocalPlayer) {
		if (gMonster[owner].affliction[AFFLICT_POSSESSED]) {
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			sprintf(zStr, combatstr[150], MyName(owner));
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
		} else if (gMonster[owner].affliction[AFFLICT_INSANE]) {
			Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
			sprintf(zStr, combatstr[154], MyName(owner));
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
		} else
			return 1;
	} else
		Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
	return 0;
}

void SetSPLITLEADER(int owner)
{
	int old = gBannerLeader[pc[owner].orderOps.banner];

	if (gMonster[old].mode == MODE_MOVE) {
		gMonster[old].mode = MODE_READY;
		gMonster[old].nextMode = MODE_READY;
		gMonster[old].action = 0;
		EndWalk(old);
	}
	if (gMonster[old].mount != -1 &&
	    gMonster[owner].mount == -1)
		SwapRider(old, owner);
	AssignPartyFollow(owner);
	SetPCAOPNextOrder(owner);
	gNewInfoReady = 1;
}

void NextSPLITLEADERNextOrder(int banner)
{
	int i, member, old = gBannerLeader[banner];

	for (i = 0; i < gPartyN; i++) {
		member = gPCNextOrder[i];
		if (gMonster[member].active && !gMonster[member].status && pc[member].owner == gLocalPlayer &&
		    pc[member].orderOps.banner == pc[old].orderOps.banner && (gMonster[member].mode == MODE_READY ||
		    gMonster[member].mode == MODE_MOVE) && member != old) {
			SetSPLITLEADER(member);
			i = gPartyN;
		}
	}
}

int PCPrevButton(int owner)
{
	int i, member;

	for (i = 0; i < gPartyN && owner != gPartyI[i]; i++);

	for (i = (i - 1 + gPartyN) % gPartyN;
	     owner != gPartyI[i];
	     i = (i - 1 + gPartyN) % gPartyN) {
		member = gPartyI[i];
		if (gMonster[member].active && !gMonster[member].status &&
		    pc[member].owner == gLocalPlayer &&
		    !gMonster[member].affliction[AFFLICT_POSSESSED] && !gMonster[member].affliction[AFFLICT_INSANE] &&
		    (gMonster[member].mode == MODE_READY || gMonster[member].mode == MODE_MOVE))
			return member;
	}
	return owner;
}

int PCNextButton(int owner)
{
	int i, member;

	for (i = 0; i < gPartyN && owner != gPartyI[i]; i++);

	for (i = (i + 1) % gPartyN;
	     owner != gPartyI[i];
	     i = (i + 1) % gPartyN) {
		member = gPartyI[i];
		if (gMonster[member].active && !gMonster[member].status &&
		    pc[member].owner == gLocalPlayer &&
		    !gMonster[member].affliction[AFFLICT_POSSESSED] && !gMonster[member].affliction[AFFLICT_INSANE] &&
		    (gMonster[member].mode == MODE_READY || gMonster[member].mode == MODE_MOVE))
			return member;
	}
	return owner;
}

int PlotScrollName(char *name, int y, int font)
{
	char line[256], rest[256];
	int split, end;
	int width;

	strcpy(line, name);
	rest[0] = 0;
	while (line[0]) {
		split = Font_StrMax(font, line, 76);
		if (split < strlen(line)) {
			while (split > 0 && line[split - 1] != ' ')
				split--;
			end = split;
			while (end > 0 && line[end - 1] == ' ')
				end--;
			if (split > 0) {
				strcpy(rest, line + split);
				line[end] = 0;
			} else
				rest[0] = 0;
		}
		if (line[0]) {
			width = Font_StrWidth(font, line) / 2;

			Text_FGSTR(font, line, 50 - width, y, COLOR_WHITE);
			y += 10;
		}
		strcpy(line, rest);
		rest[0] = 0;
	}
	return y;
}

int PlotDoubleName(const char *name, int y, int font)
{
	char word[32];
	int width, length;
	const int lineHeight = 10;

	for (length = 0; *name; name++) {
		if (*name == ' ') {
			word[length] = '\0';
			width = Font_StrWidth(font, word);
			Text_FGSTR(font, word, 50 - width / 2, y, COLOR_RED);
			y += lineHeight;
			length = 0;
		} else
			word[length++] = *name;
	}
	word[length] = '\0';
	if (*word) {
		width = Font_StrWidth(font, word);
		Text_FGSTR(font, word, 50 - width / 2, y, COLOR_RED);
		y += lineHeight;
	}
	return y;
}

void DrawShadedItemIcon(int icon, int y)
{
	Point at;

	at.x = 50 - gItemIcon[icon]->size.width / 2 - 1;
	at.y = y - 1;
	gIconShade = CreateShadeIcon16(gItemIcon[icon], gIconShade);
	Draw_ShadeIcon16(gIconShade, gCanvas, at);
	at.x++;
	at.y++;
	D6_Bitmap_XDraw16(gItemIcon[icon], gCanvas, at);
}

void DrawShadedDragIcon(int icon, int y)
{
	Point at;

	at.x = 50 - gDragIcon[icon]->size.width / 2 - 1;
	at.y = y - 1;
	gIconShade = CreateShadeIcon16(gDragIcon[icon], gIconShade);
	Draw_ShadeIcon16(gIconShade, gCanvas, at);
	at.x++;
	at.y++;
	D6_Bitmap_XDraw16(gDragIcon[icon], gCanvas, at);
}

void DrawReadyData(int owner)
{
	int y, skill, spell, price, id, slot, item, i, selling, width, alternate, font;
	char count[80], options[SPECOPBALL_NUMOF], weapon[80];
	Point pos;
	int merchant;

	y = 340;
	switch (gPCReadyMode[owner]) {
	case ACTION_FIGHT:
		strcpy(zStr, spokestr[23]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		zStr[0] = 0;
		weapon[0] = 0;
		slot = pc[owner].equipment[EQUIP_PRIMARY];
		if (pc[owner].equipment[EQUIP_PRIMARY] != SLOT_PUNCH && slot != -1) {
			item = pc[owner].inventory[slot].id;
			if (item && Item[item].subtype == WEAPONTYPE_RANGE && pc[owner].quiver != -1) {
				ItemName(owner, item, slot, weapon);
				slot = pc[owner].quiver;
				item = pc[owner].inventory[slot].id;
			}
			if (item) {
				ItemName(owner, item, slot, zStr);
				y = 366;
				DrawShadedItemIcon(Item[item].icon, y);
				if (Item[item].flags & ITEM_STACK) {
					sprintf(count, "%d", pc[owner].inventory[slot].quantity);
					width = Font_StrWidth(2, count) / 2;
					y += 17;
					Text_FGSGSTR(2, count, 50 - width, y, COLOR_PALEYELLOW, COLOR_BLACK);
				}
				PlotScrollName(zStr, 352, 10);
			}
		}
		break;
	case ACTION_SPELL:
		pos.x = 24;
		pos.y = 359;
		D6_Bitmap_Draw16(gMainSpellOverlay, gCanvas, pos);
		strcpy(zStr, spokestr[24]);
		width = Font_StrWidth(8, zStr);
		Text_FGSTR(8, zStr, 50 - width / 2, y, COLOR_RED);
		y += 12;
		if (gPCReadyData[owner] != -1) {
			PlotScrollName(gSpellData[gPCReadyData[owner]].name, y, gSpellData[gPCReadyData[owner]].goodBad ? 11 : 10);
			spell = gPCReadyData[owner];
			sprintf(zStr, "%d", pc[owner].mana[gSpellData[spell].school] / gSpellData[spell].manaCost);
			width = Font_StrWidth(1, zStr) / 2;
			Text_FGSTR(1, zStr, 50 - width, 394, COLOR_PALEYELLOW);
		}
		break;
	case ACTION_USE:
	case ACTION_GIVE:
		if (gPCReadyMode[owner] == ACTION_USE)
			strcpy(zStr, spokestr[25]);
		else
			strcpy(zStr, spokestr[26]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		if (gPCReadyData[owner] != -1) {
			slot = gPCReadyData[owner];
			item = pc[owner].inventory[slot].id;
			if (item) {
				ItemName(owner, item, slot, zStr);
				font = 11;
				if (pc[owner].inventory[slot].enchant.spell) {
					spell = ItemSpell(pc[owner].inventory[slot].enchant.spell);
					font = gSpellData[spell].goodBad ? 11 : 10;
				}
				y = 366;
				DrawShadedItemIcon(Item[item].icon, y);
				if (Item[item].flags & ITEM_STACK) {
					sprintf(count, "%d", pc[owner].inventory[slot].quantity);
					width = Font_StrWidth(2, count) / 2;
					y += 17;
					Text_FGSGSTR(2, count, 50 - width, y, COLOR_PALEYELLOW, COLOR_BLACK);
				}
				PlotScrollName(zStr, 352, font);
			} else {
				gMonster[owner].selectedItem = -1;
				gPCReadyData[owner] = -1;
			}
		}
		alternate = pc[owner].orderOps.option[OPTION_USE];
		y = 409;
		strcpy(zStr, spokestr[122]);
		Text_FGSTR(alternate ? 8 : 11, zStr, 19, y, COLOR_WHITE);
		strcpy(zStr, spokestr[123]);
		Text_FGSTR(alternate ? 11 : 8, zStr, 56, y, COLOR_WHITE);
		break;
	case ACTION_LATCH:
		strcpy(zStr, spokestr[27]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		if (gPCLatchProp[owner]) {
			id = gPCLatchProp[owner] & OBJID_INDEX;
			zStr[0] = 0;
			if (gPCLatchProp[owner] & OBJID_PROP) {
				strcpy(zStr, Prop[gTerrObjData[id]]->name);
				y = 366;
				DrawShadedDragIcon(Prop[gTerrObjData[id]]->icon, y);
			} else if (gPCLatchProp[owner] & OBJID_MONSTER) {
				strcpy(zStr, MyName(id));
				DrawShadedItemIcon(104, 366);
			}
			if (zStr[0])
				PlotScrollName(zStr, 352, 11);
		}
		break;
	case ACTION_SPECOP:
		for (i = 0; i < SPECOPBALL_NUMOF; i++)
			options[i] = PCHasSpecOp(owner, i);
		options[gPCSpecOpMode[owner]] = 0;
		strcpy(zStr, spokestr[97 + gPCSpecOpMode[owner]]);
		y = PlotDoubleName(zStr, y, 8);
		for (i = 0, y += 4; i < SPECOPBALL_NUMOF; i++) {
			if (options[i]) {
				strcpy(zStr, spokestr[151 + i]);
				width = Font_StrWidth(8, zStr) / 2;
				Text_FGSTR(8, zStr, 50 - width, y, COLOR_WHITE);
				y += 10;
			}
		}
		break;
	case ACTION_TALK:
		break;
	case ACTION_STEAL:
		strcpy(zStr, spokestr[28]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		if (gPCStealTime[owner] > 0) {
			item = 0;
			slot = gPCStealSlot[owner];
			if (slot == 0)
				item = pc[owner].inventory[slot].id;
			else if (slot > 0) {
				item = gPCStealData[owner];
				if (pc[owner].inventory[slot].id != item)
					slot = -1;
			}
			if (item) {
				if (slot == -1)
					strcpy(zStr, Item[item].alternateName);
				else
					ItemName(owner, item, slot, zStr);
				y = 366;
				DrawShadedItemIcon(Item[item].icon, y);
				count[0] = 0;
				if (slot == 0)
					sprintf(count, "%d", gPCStealData[owner]);
				else if (Item[item].flags & ITEM_STACK)
					sprintf(count, "%d", pc[owner].inventory[slot].quantity);
				if (count[0]) {
					width = Font_StrWidth(2, count) / 2;
					y += 17;
					Text_FGSGSTR(2, count, 50 - width, y, COLOR_PALEYELLOW, COLOR_BLACK);
				}
				PlotScrollName(zStr, 352, 10);
			}
		}
		break;
	case ACTION_WIZARDEYE:
		strcpy(zStr, spokestr[121]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		gWizardEye = 1;
		D6ProcessAutomap(owner, 0);
		break;
	case ACTION_TRADE:
		strcpy(zStr, spokestr[126]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		if (gShopItemCount > 0) {
			merchant = gPCReadyData[owner];
			selling = pc[owner].orderOps.option[OPTION_SHOP];
			if (selling) {
				font = 11;
				slot = gShopItemList[gShopItemIDX];
				item = pc[owner].inventory[slot].id;
				if (item) {
					ItemName(owner, item, slot, zStr);
					price = GetNPCSellItemPrice(gMonster[merchant].npc, owner, slot);
				}
			} else {
				font = 10;
				item = gMonster[merchant].npc->inventory[slot = gShopItemList[gShopItemIDX]];
				if (item > 0) {
					strcpy(zStr, Item[item].alternateName);
					price = gMonster[merchant].npc->itemValues[slot];
					if (OKHasTrait(owner, TRAIT_MERCHANT)) {
						price = (95 - pc[owner].ability[ABILITY_WILL]) * price / 100;
						if (price < 1 && gMonster[merchant].npc->itemValues[slot] > 0)
							price = 1;
					}
				}
			}
			if (item) {
				y = 366;
				DrawShadedItemIcon(Item[item].icon, y);
				sprintf(count, "$%d", price);
				width = Font_StrWidth(2, count) / 2;
				y += 17;
				Text_FGSGSTR(2, count, 50 - width, y, COLOR_PALEYELLOW, COLOR_BLACK);
				PlotScrollName(zStr, 352, font);
			}
		}
		alternate = pc[owner].orderOps.option[OPTION_SHOP];
		y = 409;
		strcpy(zStr, spokestr[127]);
		Text_FGSTR(alternate ? 8 : 11, zStr, 19, y, COLOR_WHITE);
		strcpy(zStr, spokestr[128]);
		Text_FGSTR(alternate ? 11 : 8, zStr, 56, y, COLOR_WHITE);
		break;
	case ACTION_DISARM:
		strcpy(zStr, spokestr[108]);
		width = Font_StrWidth(8, zStr) / 2;
		Text_FGSTR(8, zStr, 50 - width, y, COLOR_RED);
		if (gPCInspectID[owner]) {
			id = gPCInspectID[owner] & OBJID_INDEX;
			zStr[0] = 0;
			if (gPCInspectID[owner] & OBJID_PROP) {
				strcpy(zStr, Prop[gTerrObjData[id]]->name);
				if (gPCInspectTrap[owner])
					DrawShadedDragIcon(Prop[gTerrObjData[id]]->icon, 366);
			}
			if (zStr[0])
				PlotScrollName(zStr, 352, 11);
		}
		y = 409;
		skill = DisarmSkill(owner, gPCInspectBits[owner]);
		if (skill <= 0)
			sprintf(zStr, "* %s *", spokestr[113]);
		else {
			i = 112 - skill / 25;
			if (i < 109)
				i = 109;
			else if (i > 112)
				i = 112;
			sprintf(zStr, "* %s *", spokestr[i]);
		}
		width = Font_StrWidth(10, zStr) / 2;
		Text_FGSTR(10, zStr, 50 - width, y, COLOR_BLACK);
		break;
	}
}

void UpdateReadyData(int owner)
{
	DrawPCScroll();
	DrawReadyData(owner);
}

void MovementLoop(void)
{
	int row, suppressArrows, inputMode, slot, cursor, field, button, i, flags, member, banner;
	u8 visited[BANNER_NUMOF];

	gTagFlag = 0;
	if (SB_Tag.field)
		SB_EraseTag(0);
	gLexiHiLite = 0;
	GetMonsterRamping();
	D6ProcessMoveIO(gPCaop);
	D6ProcessSpoke(gPCaop);
	if (gPCReadyMode[gPCaop] == ACTION_STEAL) {
		if (gPCStealTime[gPCaop] > g_frameMS)
			gPCStealTime[gPCaop] -= g_frameMS;
		else {
			gPCStealTime[gPCaop] = 0;
			gLexiClear = 1;
		}
	} else
		gPCStealTime[gPCaop] = 0;
	if (gLexiClear) {
		gLexiClear = 0;
		gLexiRefresh = 1;
		gLexiHiLite = 0;
		DrawPCScroll();
		DrawReadyData(gPCaop);
		ClearInfoBarLine(1);
	}
	UpdateOps();
	AddOp(OP_LEAVE, 0, spokestr[0]);
	AddOp(OP_OPTIONS, 1, spokestr[1]);
	if (!gMultiPlayer)
		AddOp(OP_SAVEGAME, 2, spokestr[2]);
	else
		AddOp(OP_NONE, 2, NULL);
	nMouseFields = 0;
	slot = PCUpdateCheck(gPCaop, 0);
	inputMode = 0;
	cursor = 0;
	DrawCompass(gMonster[gPCaop].rotation[1]);
	if (gMousepos.x < WORLDVIEW_X || gMousepos.y < WORLDVIEW_Y ||
		    gMousepos.x >= WORLDVIEW_X + WORLDVIEW_WIDTH || gMousepos.y >= WORLDVIEW_Y + WORLDVIEW_HEIGHT) {
		cursor = 1;
		ClearTarget();
	}
	if (gDialogYSizeIndex == DIALOGSIZE_LARGE && gMousepos.y >= 289) {
		cursor = 1;
		ClearTarget();
	}
	suppressArrows = 0;
	gLexiButtN = 0;
	gLexiButtI = 0;
	if (PCReply[gPCaop].active || gPCReadyMode[gPCaop] == ACTION_TALK) {
		if (PCReply[gPCaop].active)
			slot = ReplyReq(slot, gPCaop);
		else
			slot = LexiReq(slot, gPCaop);
	}
	if (gMoveArrowFlag && !suppressArrows)
		slot = MoveArrows(gPCaop, slot);
	else {
		gMoveArrowButtI = 0;
		gMoveArrowButtN = 0;
	}
	DrawTextLip();
	slot = SetModeButtons(gPCaop, slot);
	if (gPCReadyMode[gPCaop] == ACTION_USE || gPCReadyMode[gPCaop] == ACTION_GIVE || gPCReadyMode[gPCaop] == ACTION_TRADE)
		slot = SetRepeatButtons(slot);
	SetDialogSkull(gPCaop, slot);
	field = ProcessMouseIO(inputMode);
	ProcessKeyboardIO(inputMode);
	if (gResetRotationFlag) {
		PCCamRotation[gPCaop][0] = 0;
		PCCamRotation[gPCaop][2] = 0;
		gResetRotationFlag = 0;
	}
	MenuBar();
	if (SetRosterPointer(field, cursor))
		gTagFlag = 1;
	else
		DrawTargetName(gPCaop, cursor);
	if (!field) {
		if (gTargetId && (gProcButtons & PROCBUTT_LEFT)) {
			gProcButtons &= ~PROCBUTT_LEFT;
			ProcessAction(gPCaop, gTargetId);
		}
	} else if (BUTT_FIELD(field, gMoveArrowButtI, gMoveArrowButtN)) {
		ClearTarget();
		if (field > 0) {
			button = buttVal[abs(field) - 1];
			if (button == MOVEARROWPIC_SLIDER) {
				if (SB_Tag.field)
					SB_FreeTag();
				ScrollCamUD(gPCaop);
			}
		}
	} else if (BUTT_FIELD(field, gModeButtI, gModeButtN)) {
		gTagFlag = 1;
		if (abs(field) != SB_Tag.field) {
			button = abs(field) - 1;
			if (buttVal[button] == HOTKEY_SPECOP)
				strcpy(gTagStr, specOpStr[gPCSpecOpMode[gPCaop]]);
			else
				strcpy(gTagStr, modeOpStr[buttVal[button]]);
			ButtonTag(button, gBallIcon[buttVal[button]][BALL_UP]->size.width / 2, 5, gTagStr);
		}
		if (field > 0) {
			flags = 1;
			if (buttVal[abs(field) - 1] == HOTKEY_SPELL)
				flags = CheckSorceryOK(gPCaop);
			if (gMonster[gPCaop].status)
				flags = 0;
			if (flags) {
				Audio__WavePlay(sfxHandle[SFX_RQBUTTON], 0);
				button = buttVal[abs(field) - 1];
				if (g_CardFlag)
					D6UpdateWorldView();
				ProcessModeOp(gPCaop, button);
			} else
				Audio__WavePlay(sfxHandle[SFX_RQERROR], 0);
		}
	} else if (BUTT_FIELD(field, gPCNextButtI, gPCNextButtN)) {
		if (field > 0) {
			Audio__WavePlay(sfxHandle[SFX_PCNEXT], 0);
			button = buttVal[abs(field) - 1];
			gPCNextPress[button] = 200;
			member = button ? PCNextButton(gPCaop) : PCPrevButton(gPCaop);
			if (member != gPCaop)
				SetPCAOP(member);
		}
	} else if (BUTT_FIELD(field, gScrollButtI, gScrollButtN)) {
		if (field > 0) {
			Audio__WavePlay(sfxHandle[SFX_RQPAGE], 0);
			button = buttVal[abs(field) - 1];
			gScrollPress[button] = 200;
			if (PCReply[gPCaop].active || gPCReadyMode[gPCaop] == ACTION_TALK)
				AdvancePCLexicon(gPCaop, button ? 1 : -1);
			else if (field > 0)
				switch (gPCReadyMode[gPCaop]) {
				case ACTION_FIGHT:
					NetMsg_REQSWAPWEAP(gPCaop);
					break;
				case ACTION_SPELL:
					AdvanceSpellMemory(gPCaop, button ? 1 : -1);
					break;
				case ACTION_USE:
				case ACTION_GIVE:
					ScrollUseOption(gPCaop, button ? 1 : -1);
					break;
				case ACTION_TRADE:
					ScrollShopOption(gPCaop, button ? 1 : -1);
					break;
				}
		}
	} else if (BUTT_FIELD(field, gRepeatButtI, gRepeatButtN)) {
		if (field > 0) {
			Audio__WavePlay(sfxHandle[SFX_RQPAGE], 0);
			button = buttVal[abs(field) - 1];
			switch (gPCReadyMode[gPCaop]) {
			case ACTION_USE:
			case ACTION_GIVE:
				pc[gPCaop].orderOps.option[OPTION_USE] = button;
				gMonster[gPCaop].selectedItem = -1;
				gUseItemIDX = 0;
				ScrollUseOption(gPCaop, 0);
				break;
			case ACTION_TRADE:
				pc[gPCaop].orderOps.option[OPTION_SHOP] = button;
				gShopItemIDX = 0;
				ScrollShopOption(gPCaop, 0);
				break;
			case ACTION_FIGHT:
			case ACTION_DISARM:
				break;
			}
			gLexiClear = 1;
		}
	} else if (BUTT_FIELD(field, gOpButtI, gOpButtN)) {
		gTagFlag = 1;
		if (abs(field) != SB_Tag.field) {
			button = abs(field) - 1;
			strcpy(gTagStr, gOpStr[button - gOpButtI]);
			ButtonTag(button, gOpBall[button - gOpButtI][BALL_UP]->size.width / 2, 5, gTagStr);
		}
		if (field > 0) {
			field = abs(field) - 1;
			button = buttVal[field];
			PressOp(field - gOpButtI);
			if (g_CardFlag)
				D6UpdateWorldView();
			ExecSystemOption(gPCaop, button);
		}
	} else if (BUTT_FIELD(field, gDragButtI, gDragButtN)) {
		if (!gMultiPlayer && field > 0) {
			if (SB_Tag.field)
				SB_FreeTag();
			row = buttVal[abs(field) - 1];
			DragPC(gPartyI[row], row);
		}
	} else if (BUTT_FIELD(field, gPartyButtI, gPartyButtN)) {
		flags = 0;
		if (field > 0) {
			if (gSafeModeOverride) {
				row = buttVal[abs(field) - 1];
				ProcessRosterAction(gPCaop, gPartyI[row]);
			} else {
				row = buttVal[abs(field) - 1];
				if (gPCaop == gPartyI[row]) {
					ClearActionQ(gPartyI[row]);
					Audio__WavePlay(sfxHandle[SFX_PCCHANGE], 0);
				} else
					flags = SelectNewPC(gPCaop, gPartyI[row]);
			}
		} else if (gProcButtons & PROCBUTT_RIGHT) {
			gProcButtons &= ~PROCBUTT_RIGHT;
			row = buttVal[abs(field) - 1];
			flags = SelectNewPC(gPCaop, gPartyI[row]);
			if (flags)
				flags |= 2;
		}
		if (flags) {
			ClearActionQ(gPartyI[row]);
			if (gPartyI[row] != gPCaop)
				SetPCAOP(gPartyI[row]);
			if (flags & 2) {
				if (g_CardFlag)
					D6UpdateWorldView();
				PCStatusSwitchBox(&pc[gPCaop], gPCaop, gPCaop, PCPAGE_INVENTORY);
			}
		}
	} else if (BUTT_FIELD(field, gLexiButtI, gLexiButtN)) {
		if (PCReply[gPCaop].active || gPCReadyMode[gPCaop] == ACTION_TALK)
			ProcessLexicon(field, abs(field) - 1 - gLexiButtI);
	} else if (BUTT_FIELD(field, gSkullButtI, gSkullButtN))
		ScrollDialog(gPCaop);
	if (gPCPassFlag)
		PassPCTurn();
	if (!gMultiPlayer) {
		if ((gMonstersRamping && gMonster[gPCaop].mode == MODE_WAIT) || gMonster[gPCaop].status)
			NextPCAOPNextOrder();
		memset(visited, 0, sizeof(visited));
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			banner = pc[member].orderOps.banner;
			if (!visited[banner]) {
				visited[banner] = 1;
				if (banner != pc[gPCaop].orderOps.banner &&
				    ((gMonstersRamping && gMonster[gBannerLeader[banner]].mode == MODE_WAIT) || gMonster[gBannerLeader[banner]].status))
					NextSPLITLEADERNextOrder(banner);
			}
		}
	}
	if (gLexiHiLite != gLastHiLite) {
		gLastHiLite = gLexiHiLite;
		if (!gLexiRefresh)
			gLexiRefresh = 1;
	}
	if (hotkeyMODE != HOTKEY_NONE) {
		if (SB_Tag.field)
			SB_FreeTag();
		CheckHOTMODE();
	}
	if (SB_Tag.field) {
		if (!gTagFlag)
			SB_FreeTag();
		else
			SB_DrawTag(1);
	}
	UpdateRefList();
	LexiRefresh();
	D6UpdateWorldView();
}

void NewSpokeSegment(void)
{
	char name[80];
	vec3_t offset;
	int i, bsp;
	long j;
	Window *message;
	GraphObj *object;

	if (gMultiPlayer && gController) {
		NetMsg_SEGLOAD(SEGHOLD_HOLD, 0);
		do {
			if (g_CardFlag)
				Card_InitScene();
			CheckW95Msg();
			for (i = 0; i < MAX_PC; i++) {
				if (!gPlayerIds[i] || gPlayerIds[i] == gLocalPlayer)
					continue;
				if (gPlayerLoc[i] && SegHoldStatus[i] != SEGHOLD_HOLD)
					break;
			}
			if (g_CardFlag)
				Card_CompleteScene(SCENE_NOVIEW);
		} while (i < MAX_PC);
	}
	SetCombatCamera(gPCaop, 0, 0);
	for (i = 0; i < MAX_PC; i++) {
		gPCLatchProp[i] = 0;
		gPCCombatID[i] = 0;
		if (!gMonster[i].active)
			continue;
		if ((!gMultiPlayer || gController) && gMonster[i].mount != -1)
			DismountRider(i, gMonster[i].mount, 1, 1);
		object = gMonster[i].object;
		if (object->helmData) {
			free(object->helmData);
			object->helmData = 0;
		}
		for (j = 0; j < object->model->nAttachments; j++) {
			if (object->attachments[j])
				GraphObj_Free(object->attachments[j]);
			object->attachments[j] = 0;
		}
		RemOList(object, gMonster[i].position);
		if (object->leaf != -1 && object->area != -1)
			bsp_remove_object(bspListBSP[object->area], object);
		if (object->tileX != -1 && object->tileY != -1)
			Tile_RemoveObject(gTerrain, object);
		bsp = InBSPArea(gMonster[i].position);
		if (bsp != -1) {
			Vec3_SubVec3(gMonster[i].position, bspListBSP[bsp]->origin);
			if (gSpokeNumber == SPOKE_LICH) {
				offset[0] = 0;
				offset[2] = 0;
				offset[1] = 256;
				Vec3_SubVec3(gMonster[i].position, offset);
			}
		}
	}
	g_CardForceOverlay = 1;
	message = MessageWindow(spokestr[31]);
	g_CardForceOverlay = 0;
	g_CardDupBackBuffer = 1;
	Card_SetTimerThread(CARDTIMER_START);
	FlushPCJournals();
	if (!gMultiPlayer || gController) {
		sprintf(name, "D6SEG%02d.GAM", gSpokeNumber);
		SegWrite_Segment(name);
		SaveWorldGameData();
	}
	UnloadSpokeSegment();
	gSpokeNumber = gSegLoadSeg;
	LoadSpokeSegment();
	if (!gMultiPlayer || gController) {
		for (i = 0; i < MAX_PC; i++) {
			if (!gMonster[i].active)
				continue;
			if (gSegLoadBsp != -1) {
				if (bspListBSP[gSegLoadBsp])
					Vec3_AddVec3(gMonster[i].position, bspListBSP[gSegLoadBsp]->origin);
				if (gSpokeNumber == SPOKE_LICH) {
					offset[0] = 0;
					offset[2] = 0;
					offset[1] = 256;
					Vec3_AddVec3(gMonster[i].position, offset);
				}
			}
			AddOList(gMonster[i].object, gMonster[i].position);
			GraphObj_CalcCollBase(gMonster[i].object, gMonster[i].position);
			SetPCCostume(i, 128 + i);
		}
		if (gSegLoadSwitch != -1)
			SetLinkSwitch(-1, gSegLoadSwitch, gSegLoadStatus);
	}
	PCEntry_QuestInit();
	gSegLoadBsp = 0;
	gSegLoadSwitch = -1;
	gSegLoadStatus = 0;
	ClearTarget();
	gObjectHiLite = 0;
	HiLiteFlag = 0;
	ClearKeyStates();
	ClearMouseButtons();
	ResetRemoteCamera(gCamera);
	if (gMultiPlayer) {
		if (gController) {
			NetMsg_SEGLOAD(SEGHOLD_LOAD, gSpokeNumber);
			do {
				if (g_CardFlag)
					Card_InitScene();
				CheckW95Msg();
				for (j = 0; j < MAX_PLAYERS; j++) {
					if (gPlayerIds[j] && gPlayerIds[j] != gLocalPlayer && gPlayerLoc[j] && SegHoldStatus[j] != SEGHOLD_DONE)
						break;
				}
				if (g_CardFlag)
					Card_CompleteScene(SCENE_NOVIEW);
			} while (j < MAX_PLAYERS);
			NetMsg_SEGLOAD(SEGHOLD_NONE, 0);
		} else {
			NetMsg_SEGLOAD(SEGHOLD_DONE, 0);
			i = PlayerIndex(gLocalPlayer);
			if (i != -1) {
				while (SegHoldStatus[i] != SEGHOLD_NONE) {
					if (g_CardFlag)
						Card_InitScene();
					CheckW95Msg();
					if (g_CardFlag)
						Card_CompleteScene(SCENE_NOVIEW);
				}
			}
		}
	}
	FreeMsgReqWindow(message);
	ClearMouseButtons();
	g_Underwater_LAST = 255;
	Card_SetTimerThread(CARDTIMER_STOP);
}

void CheckPartyWipe(void)
{
	int i, member;

	if (gGameState == GS_GRAVEYARD)
		return;
	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (pc[member].owner == gLocalPlayer &&
		    pc[member].status < STATUS_STONE)
			return;
	}
	if (gGraveTime > g_frameMS)
		gGraveTime -= g_frameMS;
	else {
		g_CardForceOverlay = 1;
		D6WarnSpoke(spokestr[114], gPCaop, MSGREQ_SPOKE);
		g_CardForceOverlay = 0;
		gGameState = GS_GRAVEYARD;
	}
}

void Deep6Spoke(const char *filename, int restore)
{
	char file[80];
	int i;
	Window *message;
	int local, first;

	Card_SetTimerThread(CARDTIMER_START);
	gEventMovieFlag = 0;
	gGraveTime = 5000;
	if (SB_Tag.field)
		SB_FreeTag();
	gSkyType = SKYTYPE_NONE;
	gResetSkyFlag = 1;
	gDrawListFlag = 0;
	gDrawListIDX = 0;
	gGameUnloaded = 0;
	gRetainMonsterRamping = 0;
	LoadWorldGameData();
	for (i = 0; i < MAX_PC; i++) {
		gPlayerReview[i] = 0;
		gPCLatchProp[i] = 0;
	}
	ClearPCOrders(-2);
	if (restore) {
		if (gMultiPlayer) {
			gGameState = GS_TOWN;
			goto finish;
		}
		UseMousePointer(mousePtr[MPTR_HOURGLASS]);
		message = MessageWindow(spokestr[32]);
		first = 1;
		if (RestoreCurrentGame(filename)) {
			gGameState = GS_TOWN;
			goto finish;
		}
	} else {
		first = 1;
		UseMousePointer(mousePtr[MPTR_HOURGLASS]);
		for (i = 0; i < gPartyN; i++)
			if (pc[gPartyI[i]].owner == gLocalPlayer)
				RecordPC(&pc[gPartyI[i]], ROSTER_OUT);
		strcpy(file, "D6ARCHIV.DAT");
		SaveArchive(file);
		if (gMultiPlayer) {
			gPCidx = -1;
			for (i = 0; i < gPartyN && gPCidx == -1; i++) {
				if (pc[gPartyI[i]].owner == gLocalPlayer && !pc[gPartyI[i]].status)
					gPCidx = gPartyI[i];
			}
		} else
			gPCidx = gPartyI[0];
		if (gPCidx == -1) {
			ReturnParty(GS_LEAVESPOKE);
			goto finish;
		}
		if (gMultiPlayer && !gController && gPlayerLoc[controllerIDidx] != PLOC_SPOKE) {
			message = MessageWindow(spokestr[33]);
			while (gPlayerLoc[controllerIDidx] != PLOC_SPOKE) {
				if (g_CardFlag)
					Card_InitScene();
				CheckW95Msg();
				if (g_CardFlag)
					Card_CompleteScene(SCENE_NOVIEW);
			}
			if (message)
				FreeMsgReqWindow(message);
			ClearMouseButtons();
		}
		if (gMultiPlayer) {
			for (i = 0; i < gPartyN; i++) {
				if (pc[gPartyI[i]].owner == gLocalPlayer)
					NetMsg_PCINV(gPartyI[i], -1);
			}
		}
		message = MessageWindow(spokestr[34]);
		InitSpoke();
		if (!gMultiPlayer || gController) {
			for (i = 0; i < gPartyN; i++) {
				if (pc[gPartyI[i]].owner == gLocalPlayer)
					PCMonsterEntry(gPartyI[i]);
			}
			PCEntry_QuestInit();
			AssignPartyCamera(gLocalPlayer);
			for (i = 0; i < BANNER_NUMOF; i++)
				AssignBannerFollowLeader(i);
		} else {
			gLocalAckno = ACKNO_WAIT;
			NetMsg_PENTRY();
			WaitForNetAckno();
			if (!gLocalAckno) {
				ReturnToTown(GS_LEAVESPOKE);
				FreeMsgReqWindow(message);
				ClearMouseButtons();
				Card_SetTimerThread(CARDTIMER_STOP);
				return;
			}
		}
	}
	if (message)
		FreeMsgReqWindow(message);
	ClearMouseButtons();
	NewPLoc(PLOC_SPOKE);
	gPCaop = gPCidx;
	gCamMan = gPCaop;
	SetCamMan(gPCaop);
	PCToCam(gCamMan, gCamera);
	AssignPartyFollow(gPCidx);
	InitPCAOPNextOrder(gPCaop);
	PartyFollow();
	GetPartyMarchOrder();
	SetBallGlow(gPCaop);
	ResetRemoteCamera(gCamera);
	LoadPCJournals();
	gLexiClear = 1;
	gUseItemListFlag = 0;
	gSpecialPointer = SPECPTR_NONE;
	gUPDTime = 0;
	gNetUPDMonTime = 0;
	InitTimeThrottleClock(0);
	gMoveAccum = 0;
	nMouseFields = 0;
	ClearMouseButtons();
	Card_SetTimerThread(CARDTIMER_STOP);
	DonePCSnapShot();
	for (i = 0; i < gPartyN; i++)
		if (gMonster[gPartyI[i]].active)
			gMonster[gPartyI[i]].object->visible = 0;
	while (gGameState == GS_SPOKE) {
		CheckW95Msg();
		gClockTicks = MMClockTicks();
		if (gPCReadyMode[gPCaop] == ACTION_DISARM)
			DisarmTrapLoop(gPCaop);
		else if (gPCReadyMode[gPCaop] == ACTION_TALK)
			InputKeyStr(gPCaop, 80);
		else
			MovementLoop();
		if (first) {
			UseMousePointer(mousePtr[MPTR_FIGHT]);
			first = 0;
			gSpecialPointer = SPECPTR_NONE;
			InitTimeThrottleClock(0);
		}
		CheckPartyWipe();
		if (gGameState == GS_LEAVESPOKE || gGameState == GS_QUITSPOKE || gGameState == GS_GRAVEYARD || gGameState == GS_TOWN || gGameState == GS_EXIT) {
			ReturnToTown(gGameState);
			if (gEventMovieFlag) {
				EventMovie(gEventMovieFlag, 1);
				gEventMovieFlag = 0;
				gNewInfoReady = 1;
			}
		} else {
			if (gMultiPlayer && !gController) {
				local = PlayerIndex(gLocalPlayer);
				if (local != -1)
					while (SegHoldStatus[local] == SEGHOLD_HOLD) {
						if (g_CardFlag)
							Card_InitScene();
						CheckW95Msg();
						if (g_CardFlag)
							Card_CompleteScene(SCENE_NOVIEW);
					}
			}
			if (gSegLoadSeg != gSpokeNumber) {
				NewSpokeSegment();
				gUPDTime = 0;
				gNetUPDMonTime = 0;
				InitTimeThrottleClock(0);
			}
		}
	}
	if (SB_Tag.field)
		SB_FreeTag();
finish:
	Card_SetTimerThread(CARDTIMER_STOP);
}

void Card_InitLightFade(void)
{
	gLightFadeOff = gViewDist << TILE_SHIFT;
	gLightFullOff = 8192.0f;
	gYonDist = 16384.0f;
	SetWorldFadeOff(gLightFadeOff, gLightFullOff);
	Card_SetFogColor(0xffffff);
}
