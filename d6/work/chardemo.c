#include <windows.h>
#include <mmsystem.h>
#include <stddef.h>
#include <stdio.h>
#include <math.h>
#include <io.h>
#include <stdlib.h>
#include <string.h>
#include "mdldata.h"
#include "aset.h"
#include "camera.h"
#include "graphobj.h"
#include "gamestat.h"
#include "trans.h"
#include "window.h"
#include <assert.h>
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6win95.h"
#include "deep6.h"
#include "globals.h"
#include "menu.h"
#include "msgreq.h"
#include "scenload.h"
#include "screen.h"
#include "vector.h"
#include "trig.h"
#include "rgb16.h"
#include "winmain.h"

#define MAX_CHRMODEL (256)
#define MAX_CHRANIMSEQ (16)
#define MAX_CHRARG (32)
#define CHRATTACH_NUMOF (4)


char *attchpntname[] = {
	"ARROW_A", "ARROW_B", "ARROW_C", "ARROW_D",
	"ARROW_E", "ARROW_F", "ARROW_G", "BACKPACK",
	"HELMET", "AMULET", "POUCH-L", "POUCH-R",
	"SHIELD", "SWORD-L", "SWORD-R", "WING-L",
	"WING-R", "GAZE", "BREATH", "STINGER",
	"LHELM", "RBREATH", "LBREATH", "BUTT",
	"SADDLE", "MOUNT", "UNDEF", "UNDEF",
};


char *asetname[] = {
	"NOSET(-1)", "READY-0", "READYALT-1", "READYLOOK-2",
	"READYVARA-3", "READYVARB-4", "WALKINIT-5", "WALKLOOP-6",
	"WALKEND-7", "LEFTSTEP-8", "RIGHTSTEP-9", "RUNINIT-10",
	"RUNLOOP-11", "RUNEND-12", "UNDEF-13", "UNDEF-14",
	"LEFTTURN-15", "RIGHTTURN-16", "BACKSTEP-17", "UNDEF-18",
	"CROUCH-19", "WOUNDSM-20", "WOUNDLG-21", "CROUCHWOUND-22",
	"UNDEF-23", "UNDEF-24", "DEATH-25", "DEADDOWN-26",
	"DEADRISE-27", "SLEEP-28", "SLEEPDOWN-29", "FLYINIT-30",
	"FLYLOOP-31", "FLYEND-32", "FLYREADY-33", "SNEAKINIT-34",
	"SNEAKLOOP-35", "SNEAKEND-36", "UNDEF-37", "UNDEF-38",
	"UNDEF-39", "CLIMBINIT-40", "CLIMBLOOP-41", "CLIMBEND-42",
	"CLIMBDOWNINIT-43", "CLIMBDOWNLOOP-44", "CLIMBDOWNEND-45", "UNDEF-46",
	"COMBATREADY-47", "COMBATREADYALT-48", "SWLFTSWING-49", "SWORDSWING-50",
	"SWORDCHOP-51", "SWORDJAB-52", "SWLFTJAB-53", "SWORDBLOCK-54",
	"SWLFTCHOP-55", "POLESTAB-56", "POLECHOP-57", "POLEBLOCK-58",
	"POLEJAB-59", "POLETHROW-60", "2HCHOP-61", "2HBLOCK-62",
	"BACKHAND-63", "UNDEF-64", "UNDEF-65", "UNDEF-66",
	"UNDEF-67", "DRAWSWORD-68", "HOLTSWORD-69", "LONGBOW-70",
	"UNDEF-71", "UNDEF-72", "UNDEF-73", "UNDEF-74",
	"CROSSBOW-75", "UNDEF-76", "UNDEF-77", "UNDEF-78",
	"UNDEF-79", "THROW-80", "SHURIKEN-81", "UNDEF-82",
	"UNDEF-83", "UNDEF-84", "BLOCKINIT-85", "BLOCKLOOP-86",
	"BLOCKEND-87", "UNDEF-88", "UNDEF-89", "PUNCH-90",
	"PUNCHDOUBLE-91", "PUNCHJAB-92", "KICK-93", "KICKFLY-94",
	"UNDEF-OLDPUNCHDOUBLE-95", "PUNCHLEFT-96", "UNDEF-97", "UNDEF-98",
	"UNDEF-99", "SPELLA-100", "SPELLB-101", "SPELLC-102",
	"SPELLD-103", "POWDER-104", "USELEFT-105", "SCROLL-106",
	"UNDEF-107", "UNDEF-108", "SPELLLEFT-109", "USEITEM-110",
	"UNDEF-111", "UNDEF-112", "UNDEF-113", "UNDEF-114",
	"GAZEINIT-115", "GAZELOOP-116", "GAZEEND-117", "UNDEF-118",
	"HEALME-119", "BITEINIT-120", "BITELOOP-121", "BITEEND-122",
	"UNDEF-123", "UNDEF-124", "CLAW-125", "CLAWLEFT-126",
	"STING-127", "UNDEF-128", "HEADBUTT-129", "MODE1TO2-130",
	"MODE2TO1-131", "UNDEF-132", "UNDEF-133", "UNDEF-134",
	"M2READY-135", "M2BLOCK-136", "UNDEF-137", "UNDEF-138",
	"UNDEF-139", "M2WOUNDSM-140", "M2WOUNDLG-141", "M2DEATH-142",
	"M2DEADDOWN-143", "UNDEF-144", "M2BITE-145", "M2ATTACK-146",
	"M2SPELL-147", "UNDEF-148", "UNDEF-149", "BREATHINIT-150",
	"BREATHLOOP-151", "BREATHEND-152", "BREATH2-153", "UNDEF-154",
	"UNDEF-155", "UNDEF-156", "UNDEF-157", "UNDEF-158",
	"JUMPLAND-159", "JUMP-160", "JUMPWALK-161", "JUMPRUN-162",
	"UNDEF-163", "UNDEF-164", "FLYDIVE-165", "FLYUP-166",
	"UNDEF-167", "FALL-168", "UNDEF-169", "STEAL-170",
	"PICKINIT-171", "PICKLOOP-172", "PICKEND-173", "UNDEF-174",
	"M2BREATH-175", "UNDEF-176", "UNDEF-177", "UNDEF-178",
	"UNDEF-179", "M2THROW-180", "HORSEREADY-181", "HORSESWING-182",
	"HORSETHROW-183", "HORSELBOW-184", "HORSEXBOW-185", "HORSEWOUND-186",
	"HORSEDEATH-187", "HORSEJUMP-188", "UNDEF-189", "HORSESPELL-190",
	"HORSEUSE-191", "HORSEMISC-192", "HORSEWALK-193", "HORSERUN-194",
	"SWIMREADY-195", "SWIMWALK-196", "SWIMRUN-197", "UNDEF-198",
	"UNDEF-199", "VICTORY-200", "UNDEF-201", "UNDEF-202",
	"UNDEF-203", "UNDEF-204", "SCOUT-205", "UNDEF-206",
	"UNDEF-207", "UNDEF-208", "UNDEF-209", "SPECIAL1-210",
	"SPECIAL2-211", "UNDEF-212", "UNDEF-213", "UNDEF-214",
	"UNDEF-215", "UNDEF-216", "UNDEF-217", "UNDEF-218",
	"UNDEF-219", "H2BREATHINIT-220", "H2BREATHLOOP-221", "H2BREATHEND-222",
	"UNDEF-223", "UNDEF-224", "H3BREATHINIT-225", "H3BREATHLOOP-226",
	"H3BREATHEND-227", "UNDEF-228", "UNDEF-229", "TALKA-230",
	"TALKB-231", "TALKC-232", "STIRPOTINIT-233", "STIRPOTLOOP-234",
	"STIRPOTEND-235", "UNDEF-236", "UNDEF-237", "UNDEF-238",
	"LEVERUP-239", "LEVERDOWN-240", "PUSHBUTTON-241", "DRINK-242",
	"UNDEF-243", "UNDEF-244", "UNDEF-245", "UNDEF-246",
	"UNDEF-247", "UNDEF-248", "UNDEF-249", "ENTRY-250",
	"EXIT-251", "CLONE-252", "UNDEF-253", "UNDEF-254",
	"UNDEF-255", "ERROR-256",
};

int asetidx = 0;
Model *gTestModel = NULL;
GraphObj *gTestObj = NULL;
int gWorkingAttach = 0;
Model *gAttachModel[CHRATTACH_NUMOF] = {0};
GraphObj *gAttachObj[CHRATTACH_NUMOF] = {0};
int gAttachNum[CHRATTACH_NUMOF] = {ATTACH_SWORD_R, ATTACH_SWORD_L, ATTACH_HELMET, ATTACH_SHIELD};
int gCHRAnimSet = -1;
int gCHRwaitkey = 0;
int gCurModel = 0;
int gNumModels = 0;
int aSeqStep = 0;
int aSeqSetIDX = 0;
int gAttachValueFlag = 0;
int gNAnimIDX = -1;
int gModelNumber = -1;
unsigned cd_MDLVTEX_Mem = 0, cd_MDLVTEX_Pct = 50;
static unsigned long cd_frametime = 0, cd_frametime0 = 0;
static int cd_framerate = 0, cd_g_frameMS = 0;
static float cd_g_sysframetime = 0;
char *helmname[] = {
	"helm-barb.mdl", "helm-great.mdl", "helm-leather.mdl", "helm-long.mdl",
	"helm-norman.mdl", "helm-sallet.mdl", "helm-samurai.mdl", "hat-coolie.mdl",
	"hat-mage.mdl", "hat-priest.mdl", "hat-robin.mdl", "helm-shell.mdl",
	"helm-skull.mdl",
};

char *modelnumname[] = {
	"0 - HM.MDL", "1 - HF.MDL", "2 - EM.MDL", "3 - EF.MDL",
	"4 - DM.MDL", "5 - DF.MDL", "6 - GM.MDL", "7 - GF.MDL",
	"8 - PM.MDL", "9 - PF.MDL", "10 - KM.MDL", "11 - KF.MDL",
	"12 - OM.MDL", "13 - WM.MDL", "14 - RM.MDL", "15 - LM.MDL",
	"43 - EQUEEN.MDL",
};

static float s_animvalue = 0;
static int s_freezeflag = 0;
HelmData AMData;

i16 asetlist[ASET_NUMOF];
char gModelNames[MAX_CHRMODEL][64], gModelFileName[256];
FILE *prt_file;
vec3_t AttachScale, AttachRotVec, AttachTranVec;
u16 gBackColor;

extern unsigned long cd_frametime0;
extern void GetCharHelm(void);

extern void GraphObj_ApplyFrameTransforms(GraphObj *, vec3_t, u8);




static unsigned long cd_InitTimeThrottleClock(unsigned long offset);
static unsigned long cd_GetFrameTime(void);
void ModelResetDef(void);
void ClearAttach(int slot);




int mdl_CalcVMemUsage(Model *model)
{
	int lod, i, total = 0;
	Part *detail = model->parts;
	CardTexture *texture;


	for (lod = 0; lod < model->nParts; lod++, detail++) {
		for (i = 0; i < detail->nTextures; i++) {
			texture = detail->cardTextures[i];
			if (texture)
				total += texture->width * texture->height * 2;
		}
	}
	return total;
}




int InputLen(int length, int font)
{
	return (length + 1) * gFont[font]->width;
}




void InputStr(char *text, int x, int y, int maximum, int fg, int fill, int border)
{
	int blink, deadline, done, length, now;
	Point at;
	Size area;
	u8 key;


	blink = 0;
	deadline = 0;
	at.x = x - 4;
	at.y = y - 6;
	area.width = gFont[0]->width * (maximum + 1) + 8;
	area.height = gFont[0]->height + 8;
	ClearKeyStates();
	MyKBClear(1);
	done = 0;
	do {
		if (g_CardFlag)
			Card_InitScene();
		CheckW95Msg();
		length = strlen(text);
		now = MMClockTicks();
		if (now > deadline) {
			blink ^= 1;
			deadline = now + 200;
		}
		if (MyKBHit()) {
			key = MyKBGet();
			switch (key) {
			case VK_RETURN:
				done = 1;
				break;
			case VK_BACK:
				if (length > 0)
					text[length - 1] = 0;
				break;
			case VK_CLEAR:
				text[0] = 0;
				break;
			case VK_ESCAPE:
				done = 1;
				break;
			default:
				if (key && length < maximum) {
					text[length + 1] = 0;
					text[length] = key;
				}
				break;
			}
		}
		D6_Canvas_OutLArea(gCanvas, at.x, at.y, area.width, area.height, border);
		D6_Canvas_FillArea(gCanvas, x - 3, y - 5, area.width - 2, area.height - 2, fill);
		Text_DSTR(0, text, x, y, fg, fill, 191, 1);
		Text_CHXY(0, blink ? 127 : ' ', x + Font_StrWidth(0, text), y);
		if (g_CardFlag)
			scr_NoClip = 1;
		Screen_UpdateArea(at, area);
		if (g_CardFlag) {
			Card_CompleteScene(SCENE_NOVIEW);
			scr_NoClip = 0;
		}
	} while (!done);
	MyKBClear(0);
	ClearKeyStates();
}




Window *MakeWindow(int x, int y, int width, int height, int fill, int border)
{
	Window *window = malloc(sizeof(*window));


	assert(window!=NULL);
	window->pos.x = x;
	window->pos.y = y;
	window->savearea.size.width = width;
	window->savearea.size.height = height;







	window->savearea.surface = malloc(width * 2 * height);
	assert(window->savearea.surface!=NULL);
	D6_Canvas_SaveArea(gCanvas, x, y, width, height, window->savearea.surface);
	D6_Canvas_OutLArea(gCanvas, x, y, width, height, border);
	D6_Canvas_FillArea(gCanvas, x + 1, y + 1, width - 2, height - 2, fill);
	return window;
}

void FreeWindow(Window *window)
{
	Point at;

	at.x = window->pos.x;
	at.y = window->pos.y;
	D6_Bitmap_Draw16(&window->savearea, gCanvas, at);
	Screen_UpdateArea(at, window->savearea.size);
	free(window->savearea.surface);
	free(window);
}

void Window_Update(Window *window)
{
	Point at;

	at.x = window->pos.x;
	at.y = window->pos.y;
	if (g_CardFlag)
		scr_NoClip = 1;
	Screen_UpdateArea(at, window->savearea.size);
	if (g_CardFlag)
		scr_NoClip = 0;
}

static unsigned long cd_InitTimeThrottleClock(unsigned long offset)
{
	return cd_frametime0 = timeGetTime() - offset;
}

static unsigned long cd_GetFrameTime(void)
{
	if (!cd_frametime0)
		cd_InitTimeThrottleClock(0);
	cd_frametime = timeGetTime();
	cd_framerate = cd_frametime - cd_frametime0;
	cd_g_frameMS = cd_framerate;
	cd_g_sysframetime = cd_framerate * 0.001;
	return cd_frametime0 = cd_frametime;
}

static int g_blue;

int aSeqSet[MAX_CHRANIMSEQ];
static int g_red, g_green;

void PrintAnimSets(void)
{
	int i;

	for (i = 0; i < ASET_NUMOF; i++)
		if (HAS_SEQUENCE(gTestModel, i))
			fprintf(prt_file, "     %3d - %20s\n", i, asetname[i + 1]);
}

void PrintModelData(void)
{
	int i;
	char filename[128];

	prt_file = fopen("mdlinfo.prn", "w");
	if (prt_file) {
		fprintf(prt_file, "Deep6 Master Model Info \n\n");
		fprintf(prt_file, "###) Name................\n\n");
		for (i = PCMDL_NUMOF; i < MONMDL_NUMOF; i++) {
			sprintf(filename, "monster/%s", MonMDLData[i].name);
			strcpy(gModelFileName, filename);
			fprintf(prt_file, "%3d) %s\n", i, MonMDLData[i].name);
			gTestModel = Model_Read(filename, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
			PrintAnimSets();
			fprintf(prt_file, "\n");
			Model_Free(gTestModel);
		}
		fclose(prt_file);
	}
}

void InitCharDemoCamera(Camera *camera)
{
	camera->angle[0] = 0;
	camera->angle[1] = 0;
	camera->angle[2] = 0;
	Camera_UpdateMatrix(camera);
	camera->position[0] = 0;
	camera->position[1] = 512;
	camera->position[2] = 0;
	Camera_ChangeFOV(camera, 1.4f);
}

void ParseCharDemoCommandLine(const char *command)
{
	char line[256], *tokens[MAX_CHRARG], color[80];
	int n, i, start, last;

	strcpy(line, command);
	n = 0;
	last = 0;
	start = 0;
	while (line[start]) {
		i = start;
		while (line[i] != ' ' && line[i]) {
			if (line[i] >= 'a' && line[i] <= 'z')
				line[i] -= 'a' - 'A';
			i++;
		}
		if (!line[i])
			last = 1;
		if (i > start) {
			tokens[n++] = line + start;
			line[i] = 0;
			if (n >= MAX_CHRARG) {
				D6Err("DEEP6: Too Many Command Line Args!");
				return;
			}
		}
		start = i;
		if (!last)
			++start;
	}
	gNumModels = g_blue = g_green = g_red = 0;
	for (i = 0; i < n; i++) {
		if (!strncmp(tokens[i], "COLOR", 5)) {
			if (strlen(tokens[i]) < 11)
				gBackColor = 0;
			else if (gRGBBitsType == RGB_555) {
				strcpy(color, tokens[i] + 5);
				color[2] = 0;
				g_red = (atoi(color) & 31) << 3;
				gBackColor = (atoi(color) & 31) << 10;
				strcpy(color, tokens[i] + 7);
				color[2] = 0;
				g_green = (atoi(color) & 31) << 3;
				gBackColor += (atol(color) & 31) << 5;
				strcpy(color, tokens[i] + 9);
				color[2] = 0;
				g_blue = (atoi(color) & 31) << 3;
				gBackColor += atol(color) & 31;
			} else {
				strcpy(color, tokens[i] + 5);
				color[2] = 0;
				g_red = (atoi(color) & 31) << 3;
				gBackColor = (atoi(color) & 31) << 11;
				strcpy(color, tokens[i] + 7);
				color[2] = 0;
				g_green = (atoi(color) & 31) << 3;
				gBackColor += (atol(color) & 31) << 6;
				strcpy(color, tokens[i] + 9);
				color[2] = 0;
				g_blue = (atoi(color) & 31) << 3;
				gBackColor += atol(color) & 31;
			}
		} else if (*tokens[i] != '-') {
			strcpy(gModelNames[gNumModels++], tokens[i]);
		}
	}
}

void InitModelList(void)
{
	FILE *fp = fopen("models/model.lst", "rt");
	int i;

	if (fp) {
		fscanf(fp, "%d", &gNumModels);
		for (i = 0; i < gNumModels; i++)
			fscanf(fp, "%s", gModelNames[i]);
		fclose(fp);
	}
}

void LoadModel(void)
{
	char path[128];
	vec3_t turn;
	int flag;

	ClearAttach(-1);
	if (gTestModel)
		Model_Free(gTestModel);
	if (gTestObj)
		GraphObj_Free(gTestObj);
	strcpy(zStr, gModelNames[gCurModel]);
	flag = 0;
	if (zStr[0] == '$') {
		switch (zStr[1]) {
		case 'M': sprintf(path, "monster/%s", zStr + 2); break;
		case 'T': flag = 1;
		case 'P': sprintf(path, "prop/%s", zStr + 2); break;
		case 'E': sprintf(path, "efx/%s", zStr + 2); break;
		case 'C': sprintf(path, "pc/%s", zStr + 2); break;
		case 'O': sprintf(path, "opc/%s", zStr + 2); break;
		case 'I': sprintf(path, "item/%s", zStr + 2); break;
		case 'X': sprintf(path, "prop/%s", zStr + 2); flag = 1; break;
		case 'S': sprintf(path, "shopkeep/%s", zStr + 2); break;
		}
	} else
		strcpy(path, zStr);
	strcpy(gModelFileName, path);
	gTestModel = Model_Read(path, flag, 0, gDataSetFlag, gAttachSetFlag, cd_MDLVTEX_Pct * 0.01f);
	gModelNumber = -1;
	gCHRAnimSet = 0;
	gTestObj = GraphObj_Create(gTestModel);
	gTestObj->position[2] = 4096;
	if (gTestObj->model->parts->nGroups > 1) {
		gTestObj->visibility[HIDEGROUP_HAIR] = 1;
		GraphObj_HidePolys(gTestObj, HIDEGROUP_HAIR, gTestObj->visibility[HIDEGROUP_HAIR]);
	}
	if (gTestObj->model->parts->nGroups > 4) {
		gTestObj->visibility[HIDEGROUP_EYES] = 1;
		GraphObj_HidePolys(gTestObj, HIDEGROUP_EYES, gTestObj->visibility[HIDEGROUP_EYES]);
	}
	Model_DoneOverlays(gTestModel);
	turn[0] = turn[2] = 0;
	turn[1] = ANGLE_180;
	GraphObj_Rotate(gTestObj, turn);
}

void InitCharDemoStuff(void)
{
	ParseCharDemoCommandLine(gCommandLine);
	if (!gNumModels)
		InitModelList();
	LoadModel();
	ModelResetDef();
}

void DoneCharDemoStuff(void)
{
	ClearAttach(-1);
	Model_Free(gTestModel);
	GraphObj_Free(gTestObj);
}

char *InputAnimSeqSet(char *text)
{
	Window *window;
	int center, inputY;
	char title[256];

	window = MakeWindow(170, 278, 300, 100, 226, 191);
	strcpy(title, "Enter AnimSequence Set");
	center = 320;
	inputY = 338;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 298, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	FreeWindow(window);
	return text;
}

void AnimSeqSet(void)
{
	char text[256], label[256];
	long i;
	int value;

	asetidx = 0;
	for (i = 0; i < ASET_NUMOF; i++) {
		if (HAS_SEQUENCE(gTestObj->model, i)) {
			asetlist[asetidx] = i;
			sprintf(label, "%3d %20s", asetidx, asetname[i + 1]);
			Text_DSTR(0, label, asetidx / 28 * 180, asetidx % 28 * 12, 15, 37, 191, 1);
			asetidx++;
		}
	}
	Screen_Update();
	*text = 0;
	for (i = 0; i < aSeqSetIDX; i++) {
		sprintf(label, "%d,", aSeqSet[i]);
		strcat(text, label);
	}
	i = strlen(text);
	if (i > 0)
		text[i - 1] = 0;
	InputAnimSeqSet(text);
	aSeqStep = aSeqSetIDX = 0;
	for (i = 0; text[i];) {
		value = 0;
		while (text[i] && text[i] != ',') {
			if (text[i] >= '0' && text[i] <= '9')
				value = value * 10 + (text[i] - '0');
			else if (text[i] != ' ')
				return;
			i++;
		}
		if (value < 0 || value > ASET_NUMOF - 1)
			value = 0;
		aSeqSet[aSeqSetIDX++] = value;
		if (aSeqSetIDX == MAX_CHRANIMSEQ)
			return;
		if (text[i] == ',')
			++i;
	}
}

char *InputCharAttach(char *text)
{
	Window *window;
	int center, inputY;
	char title[256];

	window = MakeWindow(170, 278, 300, 100, 226, 191);
	strcpy(title, "Enter Attachment Filename");
	center = 320;
	inputY = 338;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 298, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);
	text[0] = 0;
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	FreeWindow(window);
	return text;
}

void ClearAttachOffsets(void)
{
	AttachScale[0] = 1;
	AttachScale[1] = 1;
	AttachScale[2] = 1;
	AttachTranVec[0] = 0;
	AttachTranVec[1] = 0;
	AttachTranVec[2] = 0;
	AttachRotVec[0] = 0;
	AttachRotVec[1] = 0;
	AttachRotVec[2] = 0;
}

void ClearAttach(int slot)
{
	int i, begin, end;

	gAttachValueFlag = 0;
	if (slot == -1) {
		begin = 0;
		end = CHRATTACH_NUMOF;
	} else {
		begin = slot;
		end = slot + 1;
		if (gAttachNum[slot] == ATTACH_HELMET)
			ClearAttachOffsets();
	}
	for (i = begin; i < end; i++) {
		if (gAttachObj[i])
			GraphObj_UnAttachObject(gTestObj, (u8)gAttachNum[i]);
		if (gAttachObj[i])
			GraphObj_Free(gAttachObj[i]);
		if (gAttachModel[i])
			Model_Free(gAttachModel[i]);
		gAttachObj[i] = NULL;
		gAttachModel[i] = NULL;
	}
}

void CharAttach(int slot)
{
	char input[80], filename[128];

	ClearAttach(slot);
	input[0] = 0;
	InputCharAttach(input);
	if (!input[0])
		return;
	if (input[0] == '$') {
		if (input[1] == 'I')
			sprintf(filename, "item/%s", input + 2);
		else
			sprintf(filename, "%s", input + 2);
	} else
		sprintf(filename, "%s", input);
	sprintf(zStr, "models/%s", filename);
	if (!access(zStr, 0)) {
		gAttachModel[slot] = Model_Read(filename, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
		gAttachObj[slot] = GraphObj_Create(gAttachModel[slot]);
		GraphObj_AttachObject(gTestObj, (u8)gAttachNum[slot], gAttachObj[slot]);
	} else {
		sprintf(zStr, "Can't Find %s", zStr);
		D6Debug(zStr, 1);
	}
}

int InputAttachNum(void)
{
	Window *window;
	int center, inputY, slot;
	char title[256], text[256];

	window = MakeWindow(170, 278, 300, 100, 226, 191);
	strcpy(title, "Enter Attach Number");
	center = 320;
	inputY = 338;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 298, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);

	slot = 0;
	text[0] = 0;
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	if (text[0]) {
		slot = atol(text);
		if (slot < 0)
			slot = 0;
		else if (slot > ATTACH_NUMOF - 1)
			slot = ATTACH_NUMOF - 1;
	}
	FreeWindow(window);
	return slot;
}

void GetAttachNum(void)
{
	char label[256];
	long i;
	int slot;

	for (i = 0; i < ATTACH_NUMOF; i++) {
		slot = -1;
		if (i == ATTACH_SWORD_R)
			slot = 0;
		if (i == ATTACH_SWORD_L)
			slot = 1;
		if (i == ATTACH_HELMET)
			slot = 2;
		if (i == ATTACH_SHIELD)
			slot = 3;
		if (slot != -1) {
			sprintf(label, "%3d %20s", slot, attchpntname[i]);
			Text_DSTR(0, label, (slot / 28) * 180, (slot % 28) * 12, 15, 37, 191, 1);
		}
	}
	Screen_Update();
	gWorkingAttach = InputAttachNum();
	if (gWorkingAttach < 0 || gWorkingAttach > CHRATTACH_NUMOF - 1)
		gWorkingAttach = 0;
}

void HandleAttach(void)
{
	if (GetAsyncKeyState('Q') & 1)
		GetAttachNum();
	if (GetAsyncKeyState('W') & 1)
		CharAttach(gWorkingAttach);
	if (GetAsyncKeyState('H') & 1)
		GetCharHelm();
}

int InputModelNumber(void)
{
	Window *window;
	char title[256], text[256];
	int number, center, inputY;

	window = MakeWindow(170, 278, 300, 100, 226, 191);
	strcpy(title, "Enter Model Number");
	center = 320;
	inputY = 338;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 298, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);

	number = 0;
	text[0] = 0;
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	if (text[0]) {
		number = atol(text);
		if (number < 0)
			number = 0;
	}
	FreeWindow(window);
	return number;
}

void GetModelNumber(void)
{
	char label[256];
	int i;

	for (i = 0; i < PCMDL_NUMOF; i++) {
		sprintf(label, "%20s", modelnumname[i]);
		Text_DSTR(0, label, (i / 28) * 180, (i % 28) * 12, 15, 37, 191, 1);
	}
	Screen_Update();
	gModelNumber = InputModelNumber();
}

int InputCharHelm(void)
{
	Window *window;
	int center, inputY;
	int helm = 0;
	char title[256], text[256];

	window = MakeWindow(170, 278, 300, 100, 226, 191);
	strcpy(title, "Enter HELM#");
	center = 320;
	inputY = 338;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 298, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);
	text[0] = 0;
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	FreeWindow(window);
	if (text[0]) {
		helm = atol(text);
		if (helm < 0)
			helm = -1;
		else if (helm >= HELMTYPE_NUMOF)
			helm = HELMTYPE_NUMOF - 1;
	}
	return helm;
}

void GetCharHelm(void)
{
	char name[80], label[256];
	int i, helm;

	ClearAttach(2);
	if (gModelNumber == -1)
		GetModelNumber();
	for (i = 0; i < HELMTYPE_NUMOF; i++) {
		sprintf(label, "%2d)  %20s", i, helmname[i]);
		Text_DSTR(0, label, (i / 28) * 180, (i % 28) * 12, 15, 37, 191, 1);
	}
	Screen_Update();
	helm = InputCharHelm();
	if (helm == -1)
		return;
	strcpy(name, helmname[helm]);
	sprintf(zStr, "models/%s", name);
	if (access(zStr, 0)) {
		sprintf(name, "item/%s", helmname[helm]);
		sprintf(zStr, "models/%s", name);
		if (access(zStr, 0)) {
			sprintf(zStr, "Error: Can't Load %s", zStr);
			D6Debug(zStr, 1);
			return;
		}
	}
	gAttachModel[2] = Model_Read(name, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 0.5f);
	gAttachObj[2] = GraphObj_Create(gAttachModel[2]);
	gWorkingAttach = 8;
	GraphObj_AttachObject(gTestObj, (u8)gAttachNum[2], gAttachObj[2]);
	gTestObj->helmData = GetHelmData(gModelNumber, helm);
	gTestObj->helmData->hair = ATTACH_HELMET;
	VectorCopy(gTestObj->helmData->translation, AttachTranVec);
	VectorCopy(gTestObj->helmData->rotation, AttachRotVec);
	VectorCopy(gTestObj->helmData->scale, AttachScale);
}

int InputPCCostume(void)
{
	Window *window;
	int center, inputY;
	char title[256];
	char text[256];
	int part;

	window = MakeWindow(170, 278, 300, 100, 226, 191);
	strcpy(title, "Enter Costume Part");
	center = 320;
	inputY = 338;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 298, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);

	part = 0;
	text[0] = 0;
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	if (text[0]) {
		part = atol(text);
		if (part < 0)
			part = 0;
		else if (part > 64)
			part = 64;
	}
	FreeWindow(window);
	return part;
}

void ModelResetDef(void)
{
	Model_ResetTextures(gTestModel, gTestModel->parts);
	if (!strcmp(gModelNames[gCurModel], "HF.MDL")) {
		Model_AddOverlay(gTestModel, gTestModel->parts, OVERLAY_BRA);
		Model_AddOverlay(gTestModel, gTestModel->parts, OVERLAY_NOBOOTS);
	} else if (!strcmp(gModelNames[gCurModel], "HM.MDL"))
		Model_AddOverlay(gTestModel, gTestModel->parts, OVERLAY_NOBOOTS);
}

void HandleCostume(void)
{
	int costume;

	if (GetAsyncKeyState(VK_F10) & 1) {
		ModelResetDef();
		MyKBClear(1);
	}
	if (GetAsyncKeyState('Z') & 1) {
		costume = InputPCCostume();
		if (costume > 0)
			Model_AddOverlay(gTestModel, gTestModel->parts, (u8)costume);
	}
}

void HandleMovement(void)
{
	float angle_step, move_step;
	vec3_t move, turn;

	if (GetAsyncKeyState('R'))
		Model_DoneOverlays(gTestModel);
	if (GetAsyncKeyState(VK_F8) & 1)
		gAttachValueFlag ^= 1;
	if (gAttachValueFlag) {
		move_step = 4;
		angle_step = 4;
	} else {
		move_step = 64;
		angle_step = 16;
	}
	turn[0] = turn[1] = turn[2] = 0;
	if (GetAsyncKeyState(VK_NUMPAD4))
		turn[1] -= angle_step;
	if (GetAsyncKeyState(VK_NUMPAD6))
		turn[1] += angle_step;
	if (GetAsyncKeyState(VK_NUMPAD3))
		turn[0] -= angle_step;
	if (GetAsyncKeyState(VK_NUMPAD9))
		turn[0] += angle_step;
	if (GetAsyncKeyState(VK_NUMPAD7))
		turn[2] -= angle_step;
	if (GetAsyncKeyState(VK_NUMPAD1))
		turn[2] += angle_step;
	move[0] = move[1] = move[2] = 0;
	if (GetAsyncKeyState(VK_NUMPAD8))
		move[2] += move_step;
	if (GetAsyncKeyState(VK_NUMPAD2))
		move[2] -= move_step;
	if (GetAsyncKeyState(VK_SHIFT)) {
		if (GetAsyncKeyState(VK_UP))
			AttachScale[0] += 0.01;
		if (GetAsyncKeyState(VK_DOWN))
			AttachScale[0] -= 0.01;
		if (GetAsyncKeyState(VK_LEFT))
			AttachScale[1] -= 0.01;
		if (GetAsyncKeyState(VK_RIGHT))
			AttachScale[1] += 0.01;
		if (GetAsyncKeyState(VK_PRIOR))
			AttachScale[2] += 0.01;
		if (GetAsyncKeyState(VK_NEXT))
			AttachScale[2] -= 0.01;
	} else {
		if (GetAsyncKeyState(VK_UP))
			move[1] += move_step;
		if (GetAsyncKeyState(VK_DOWN))
			move[1] -= move_step;
		if (GetAsyncKeyState(VK_LEFT))
			move[0] -= move_step;
		if (GetAsyncKeyState(VK_RIGHT))
			move[0] += move_step;
	}
	if (gAttachValueFlag) {
		VectorAdd(AttachRotVec, turn, AttachRotVec);
		VectorAdd(AttachTranVec, move, AttachTranVec);
	} else {
		GraphObj_Rotate(gTestObj, turn);
		Camera_Translate(gCamera, move);
	}
}

void SetAnimSet(int set)
{
	gCHRAnimSet = set;
	if (set != -1)
		gTestObj->frame = gTestObj->model->sequences[set].first;
	else
		gTestObj->frame = gTestObj->frame % gTestObj->model->parts->nFrames;
}

int InputAnimSet(int maximum)
{
	Window *window;
	int center, inputY, set;
	char title[256], text[256];

	window = MakeWindow(170, 360, 300, 100, 226, 191);
	sprintf(title, "Enter AnimSet (-1 to %d)", maximum);
	center = 320;
	inputY = 420;
	Text_DSTR(0, title, center - Font_StrWidth(0, title) / 2, 380, 58, 191, 191, 0);
	Window_Update(window);
	delay(200);
	CheckW95Msg();
	MyKBClear(1);

	set = 0;
	text[0] = 0;
	InputStr(text, center - InputLen(20, 0) / 2 + 4, inputY, 20, 15, 228, 191);
	if (text[0]) {
		set = atol(text);
		if (set < -1)
			set = -1;
		else if (set > maximum)
			set = maximum;
	}
	FreeWindow(window);
	return set;
}

void GetAnimSet(void)
{
	char label[256];
	long i;

	asetidx = 0;
	for (i = 0; i < ASET_NUMOF; i++) {
		if (HAS_SEQUENCE(gTestObj->model, i)) {
			asetlist[asetidx] = i;
			sprintf(label, "%3d %20s", asetidx, asetname[i + 1]);
			Text_DSTR(0, label, (asetidx / 28) * 180, (asetidx % 28) * 12,
			    15, 37, 191, 1);
			asetidx++;
		}
	}
	Screen_Update();
	gNAnimIDX = InputAnimSet(asetidx - 1);
	if (gNAnimIDX < 0)
		gNAnimIDX = -1;
	else if (gNAnimIDX > asetidx - 1)
		gNAnimIDX = asetidx - 1;
	if (gNAnimIDX == -1)
		SetAnimSet(-1);
	else
		SetAnimSet(asetlist[gNAnimIDX]);
}

void HandleAnimation(void)
{
	int delta, i, steps;

	if (GetAsyncKeyState('F') & 1)
		s_freezeflag = 1 - s_freezeflag;
	if (GetAsyncKeyState('T') & 1)
		if (--g_modmip < 0)
			g_modmip = 0;
	if (GetAsyncKeyState('Y') & 1)
		if (++g_modmip > 3)
			g_modmip = 3;
	if (GetAsyncKeyState('A') & 1)
		GetAnimSet();
	delta = 0;
	if (GetAsyncKeyState('I') & 1) {
		AnimSeqSet();
		if (aSeqSetIDX > 0)
			SetAnimSet(aSeqSet[aSeqStep]);
	}
	if (GetAsyncKeyState('O') & 1)
		if (aSeqStep > 0)
			SetAnimSet(aSeqSet[--aSeqStep]);
	if (GetAsyncKeyState('P') & 1)
		if (aSeqStep < aSeqSetIDX - 1)
			SetAnimSet(aSeqSet[++aSeqStep]);
	if (GetAsyncKeyState('N') & 1)
		delta = 1;
	if (GetAsyncKeyState('M') & 1)
		delta = -1;
	if (delta) {
		asetidx = 0;
		for (i = 0; i < ASET_NUMOF; i++)
			if (HAS_SEQUENCE(gTestObj->model, i))
				asetlist[asetidx++] = i;
		gNAnimIDX += delta;
		if (gNAnimIDX < 0)
			gNAnimIDX = 0;
		else if (gNAnimIDX > asetidx - 1)
			gNAnimIDX = asetidx - 1;
		SetAnimSet(asetlist[gNAnimIDX]);
	}
	if (s_freezeflag) {
		s_animvalue = 0;
		steps = 0;
	} else {
		s_animvalue += cd_g_sysframetime;
		steps = floor(s_animvalue * 20.0);
		if (steps < 0 || steps > 8)
			steps = 8;
		s_animvalue -= steps * 0.05;
		if (s_animvalue >= 0.05)
			s_animvalue = 0.04f;
		if (s_animvalue < 0)
			s_animvalue = 0;
	}
	if (gCHRwaitkey)
		steps = 1;
	if (gCHRAnimSet != -1) {
		if (gTestObj->model->sequences[gCHRAnimSet].last < gTestObj->model->sequences[gCHRAnimSet].first) {
			gTestObj->frame -= steps;
			if (gTestObj->frame < gTestObj->model->sequences[gCHRAnimSet].last)
				SetAnimSet(gCHRAnimSet);
		} else {
			gTestObj->frame += steps;
			if (gTestObj->frame > gTestObj->model->sequences[gCHRAnimSet].last)
				SetAnimSet(gCHRAnimSet);
		}
	} else {
		gTestObj->frame = (gTestObj->frame + steps) % gTestObj->model->parts->nFrames;
	}
}

void CHRTwiddleHair(int group)
{
	int i;

	for (i = HIDEGROUP_HAIR; i < HIDEGROUP_EYES && i < gTestObj->model->parts->nGroups; i++) {
		gTestObj->visibility[i] = 0;
		GraphObj_HidePolys(gTestObj, i, gTestObj->visibility[i]);
	}
	if (group < gTestObj->model->parts->nGroups) {
		gTestObj->visibility[group] = 1;
		GraphObj_HidePolys(gTestObj, group, gTestObj->visibility[group]);
	}
}

void CHRTwiddleEyes(int option)
{
	int i;

	for (i = HIDEGROUP_EYES; i < gTestObj->model->parts->nGroups; i++) {
		gTestObj->visibility[i] = 0;
		GraphObj_HidePolys(gTestObj, i, gTestObj->visibility[i]);
	}
	if (option + HIDEGROUP_EYES < gTestObj->model->parts->nGroups) {
		gTestObj->visibility[option + HIDEGROUP_EYES] = 1;
		GraphObj_HidePolys(gTestObj, option + HIDEGROUP_EYES, gTestObj->visibility[option + HIDEGROUP_EYES]);
	}
}

void HandleHair(void)
{
	if (GetAsyncKeyState('B') & 1)
		CHRTwiddleHair(1);
	if (GetAsyncKeyState('C') & 1)
		CHRTwiddleHair(2);
	if (GetAsyncKeyState('D') & 1)
		CHRTwiddleHair(3);
	if (GetAsyncKeyState('E') & 1)
		CHRTwiddleHair(4);
	if (GetAsyncKeyState('J') & 1)
		CHRTwiddleEyes(0);
	if (GetAsyncKeyState('K') & 1)
		CHRTwiddleEyes(1);
	if (GetAsyncKeyState('L') & 1)
		CHRTwiddleEyes(2);
	if (GetAsyncKeyState('U') & 1)
		CHRTwiddleEyes(3);
}

void HandleModelChange(void)
{
	static u8 previousModelKey = 0, nextModelKey = 0, increaseTexKey = 0, decreaseTexKey = 0;

	if (g_CardFlag) {
		if (GetAsyncKeyState(VK_ADD) & 1) {
			if (!increaseTexKey) {
				cd_MDLVTEX_Pct += 5;
				if (cd_MDLVTEX_Pct > 100)
					cd_MDLVTEX_Pct = 100;
				LoadModel();
				ModelResetDef();
				increaseTexKey = 1;
			}
		} else
			increaseTexKey = 0;
		if (GetAsyncKeyState(VK_SUBTRACT) & 1) {
			if (!decreaseTexKey) {
				cd_MDLVTEX_Pct -= 5;
				if (cd_MDLVTEX_Pct < 5)
					cd_MDLVTEX_Pct = 5;
				LoadModel();
				ModelResetDef();
				decreaseTexKey = 1;
			}
		} else
			decreaseTexKey = 0;
	}
	if (GetAsyncKeyState(VK_F2) & 1) {
		if (!nextModelKey) {
			if (++gCurModel >= gNumModels)
				gCurModel = 0;
			cd_MDLVTEX_Pct = 50;
			LoadModel();
			ModelResetDef();
			nextModelKey = 1;
		}
	} else
		nextModelKey = 0;
	if (GetAsyncKeyState(VK_F1) & 1) {
		if (!previousModelKey) {
			if (--gCurModel < 0)
				gCurModel = gNumModels - 1;
			cd_MDLVTEX_Pct = 50;
			LoadModel();
			ModelResetDef();
			previousModelKey = 1;
		}
	} else
		previousModelKey = 0;
}

void ShowTextures(void)
{
	int part, i, width, height, total;
	Pal16 *pal = gDefaultPal16;
	Point at;
	Part *detail;

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	at.x = 0;
	at.y = 0;
	total = 0;
	for (part = 0, detail = gTestModel->parts; part < gTestModel->nParts; part++, detail = detail->next) {
		for (i = 0; i < detail->nTextures; i++) {
			if (!detail->textures[i]->surface)
				continue;
			D6_Canvas_FillArea(gCanvas, 0, 0, 639, 479, COLOR_BLACK);
			gDefaultPal16 = detail->textures[i]->palette;
			if ((detail->flags & PARTF_TREE) && ((u8 (*)[4])detail->polys[0])[detail->tallestSprite][3] == i) {
				Trans_Draw((Trans *)detail->textures[i], gCanvas, 0, 0);
				width = ((Trans *)detail->textures[i])->width;
				height = ((Trans *)detail->textures[i])->height;
				Text_DSTR(0, "Transparency", 1, 454, 15, 37, 191, 1);
			} else {
				D6_Bitmap_Draw(detail->textures[i], gCanvas, at);
				width = detail->textures[i]->size.width;
				height = detail->textures[i]->size.height;
			}
			total += width * height;
			gDefaultPal16 = pal;
			sprintf(zStr, "Part:%d Texture:%d SIZE %dx%d (%dBytes) Total %dK", part, i,
			    width, height, width * height, total / 1024);
			Text_DSTR(0, zStr, 1, 466, 15, 37, 191, 1);
			Screen_Update();
			WaitForReturn();
		}
	}
	gDefaultPal16 = pal;
}

void CharDemo(void)
{
	char label[256];
	mat3_t matrix;
	vec3_t translation;
	vec3_t position;
	int i;

	if (g_CardFlag && Card_GetTimerState())
		Card_SetTimerThread(CARDTIMER_STOP);
	gBackColor = 0;
	InitCharDemoStuff();
	(*InitCharDemoCamera)(gCamera);
	ClearKeyStates();
	gEndDeep6 = 0;
	gGameState = GS_MAIN;
	gWorkingAttach = 0;
	gAttachValueFlag = 0;
	for (i = 0; i < CHRATTACH_NUMOF; i++) {
		gAttachObj[i] = NULL;
		gAttachModel[i] = NULL;
	}
	ClearAttachOffsets();
	aSeqSetIDX = 0;
	aSeqStep = 0;
	gCHRAnimSet = -1;
	gCHRwaitkey = 0;
	g_modelmip_on = 0;
	while (!gEndDeep6) {
		if (g_CardFlag) {
			Card_ClearBuffers(CARDCLEAR_ALL, gWorldView_x, gWorldView_y, gWorldView_w, gWorldView_h,
			    g_red, g_green, g_blue, 0.0f);
			Card_InitScene();
			Card_SetAlphaType(ALPHATYPE_BLEND);
		}
		CheckW95Msg();
		cd_GetFrameTime();
		if (GetAsyncKeyState(VK_F9) & 1) {
			if (g_modelmip_on)
				g_modelmip_on = 0;
			else
				g_modelmip_on = 2;
		}
		if (GetAsyncKeyState(VK_ESCAPE))
			gEndDeep6 = 1;
		if (GetAsyncKeyState(VK_F5) & 1)
			ShowTextures();
		D6_Canvas_FillArea16(gCanvas, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, gBackColor);
		Canvas_Clear(gCamera->depth);
		HandleMovement();
		HandleHair();
		HandleCostume();
		HandleModelChange();
		HandleAttach();
		HandleAnimation();
		if (gAttachValueFlag)
			sprintf(label, "ATTCH TRAN:%3.2f %3.2f %3.2f ROT:%3.2f %3.2f %3.2f SCALE:%2.2f %2.2f %2.2f",
			    AttachTranVec[0], AttachTranVec[1], AttachTranVec[2], AttachRotVec[0], AttachRotVec[1],
			    AttachRotVec[2], AttachScale[0], AttachScale[1], AttachScale[2]);
		else if (g_CardFlag) {
			cd_MDLVTEX_Mem = mdl_CalcVMemUsage(gTestModel);
			sprintf(label, "PCT = %03d   SIZE = %d Kb", cd_MDLVTEX_Pct, cd_MDLVTEX_Mem >> 10);
		} else
			sprintf(label, "File:%s  ANIMSET: %20s  Frame: %4d  Trig: %4d", gModelFileName,
			    asetname[gCHRAnimSet + 1], gTestObj->frame,
			    gCHRAnimSet != -1 ? gTestModel->sequences[gCHRAnimSet].event : 0);
		Text_DSTR(0, label, 1, 440, 15, 37, 191, 1);
		if (gCHRwaitkey) {
			if (GetAsyncKeyState('S'))
				gCHRwaitkey = 0;
		} else if (GetAsyncKeyState('S') & 1)
			gCHRwaitkey = 1;
		memcpy(position, gTestObj->position, sizeof(position));
		memcpy(matrix, gTestObj->basis, sizeof(matrix));
		GraphObj_ApplyFrameTransforms(gTestObj, translation, 0);
		Vec3_AddVec3(gTestObj->position, translation);
		if (gAttachValueFlag && !gTestObj->helmData)
			gTestObj->helmData = D6malloc(sizeof(*gTestObj->helmData));
		if (gTestObj->helmData) {
			VectorCopy(AttachTranVec, gTestObj->helmData->translation);
			VectorCopy(AttachRotVec, gTestObj->helmData->rotation);
			VectorCopy(AttachScale, gTestObj->helmData->scale);
			gTestObj->helmData->hair = gAttachNum[2];
		}
		if (g_CardFlag)
			gTestObj->flags |= OBJF_FULLBRIGHT;
		Model_Draw(gTestModel, gCamera, gTestObj);
		memcpy(gTestObj->position, position, sizeof(position));
		memcpy(gTestObj->basis, matrix, sizeof(matrix));
		if (gCHRwaitkey) {
			D6Debug("PRESS <RETURN> TO CONTINUE", 1);
			cd_frametime0 = timeGetTime();
		}
		if (g_CardFlag)
			scr_ForceClip = 1;
		Screen_Update();
		if (g_CardFlag) {
			Card_CompleteScene(SCENE_NOVIEW);
			scr_ForceClip = 0;
		}
	}
	DoneCharDemoStuff();
}
