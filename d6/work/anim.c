#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "camera.h"
#include "graphobj.h"
#include "asets.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "frate.h"
#include "menu.h"
#include "msgreq.h"
#include "ppdrawl.h"
#include "screen.h"
#include "wlight.h"
#include "trig.h"
#include "aset.h"
#include "anim.h"

typedef struct {
	vec3_t position;
	vec3_t rotation;
	float fov;
	int flags;
} ShopCameraInit;

int gAnimTime;
int gAnimSeq;
int gAnimFastFlag;
int gLastSeq = SKSEQ_READY;
int gSKBarClip = 0;
int SKAnimSeq[SKSEQ_NUMOF] = {
	ASET_READY, ASET_READYVARA, ASET_SPECIAL1, ASET_SPECIAL2, ASET_TALKA, ASET_TALKB, ASET_TALKC
};

int SKrotY[KEEPER_NUMOF] = {
	512, 512, 512, 512, 484,
	484, 512, 512, 512, 512,
	512, 512, 512, 524, 524,
	524, 524, 584, 484, 484,
	484, 500, 500, 500, 512,
};

ShopCameraInit SKCamInitData[KEEPER_NUMOF] = {
	{ { 462.0f, 1303.0f, -4088.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -22 },
	{ { 334.0f, 867.0f, -6688.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -20 },
	{ { 334.0f, 867.0f, -6688.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -20 },
	{ { 334.0f, 867.0f, -6688.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -20 },
	{ { 1055.0f, 1670.0f, -5800.0f }, { -2.0f, 0.0f, 0.0f }, 0.3f, -19 },
	{ { 1055.0f, 1670.0f, -5800.0f }, { -2.0f, 0.0f, 0.0f }, 0.3f, -19 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -20 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -20 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -20 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -16 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -16 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -16 },
	{ { 430.0f, 1090.0f, -4988.0f }, { -10.0f, 0.0f, 0.0f }, 0.3f, -16 },
	{ { 85.0f, 1422.0f, -5544.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -14 },
	{ { 85.0f, 1422.0f, -5544.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -14 },
	{ { 85.0f, 1422.0f, -5544.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -14 },
	{ { -218.0f, 1230.0f, -7647.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -12 },
	{ { -218.0f, 1230.0f, -7647.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -13 },
	{ { 810.0f, 1499.0f, -3922.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -14 },
	{ { 810.0f, 1499.0f, -3922.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -14 },
	{ { 810.0f, 1499.0f, -3922.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -14 },
	{ { 402.0f, 1178.0f, -4768.0f }, { -10.0f, 0.0f, 0.0f }, 0.3f, -12 },
	{ { 402.0f, 1178.0f, -4768.0f }, { -10.0f, 0.0f, 0.0f }, 0.3f, -12 },
	{ { 402.0f, 1178.0f, -4768.0f }, { -10.0f, 0.0f, 0.0f }, 0.3f, -12 },
	{ { 395.0f, 1330.0f, -4568.0f }, { -8.0f, 0.0f, 0.0f }, 0.3f, -28 },
};

char *ShopKeepMDL[KEEPER_NUMOF] = {
	"arena02.mdl", "bar01.mdl", "bar02.mdl",
	"bar03.mdl", "dojo02.mdl", "dojo03.mdl",
	"inn01.mdl", "inn02.mdl", "inn03.mdl",
	"mage01.mdl", "mage02.mdl", "mage03.mdl",
	"ship03.mdl", "temple01.mdl", "temple02.mdl",
	"temple03.mdl", "thief02.mdl", "thief03.mdl",
	"townhall01.mdl", "townhall02.mdl", "townhall03.mdl",
	"weapon01.mdl", "weapon02.mdl", "weapon03.mdl",
	"gareth.mdl",
};

Model *gShopKeepModel = 0;
GraphObj *gShopKeepGOBJ = 0;

int gKeeperNum;
extern int Random(int);

int gNextSeq[4];
extern void GraphObj_ApplyFrameTransforms(GraphObj *, vec3_t, u8);

Camera SKCamera;

void SKInitCamera(int keeper)
{
	vec3_t position, rotation;
	Size size;
	Point origin;

	origin.x = WORLDVIEW_X;
	origin.y = WORLDVIEW_Y;
	size.width = WORLDVIEW_WIDTH;
	size.height = WORLDVIEW_HEIGHT;
	VectorCopy(SKCamInitData[keeper].position, position);
	VectorCopy(SKCamInitData[keeper].rotation, rotation);
	Camera_Init(&SKCamera, gCanvas, position, size, origin);
	Camera_Rotate(&SKCamera, rotation);
	SKCamera.depth = gCamera->depth;
	Camera_ChangeFOV(&SKCamera, SKCamInitData[keeper].fov);
}

void SKSetCostume(int keeper)
{
	if (gShopKeepModel) {
		Model_ResetTextures(gShopKeepModel, gShopKeepModel->parts);
		gShopKeepGOBJ->helmData = 0;
		TwiddleEyes(gShopKeepGOBJ, EYES_OPEN);
		if (keeper == KEEPER_GARETH)
			TwiddleHair(gShopKeepGOBJ, HAIR_LONG);
		else if (keeper == KEEPER_DOJO03 || keeper == KEEPER_THIEF03)
			TwiddleHair(gShopKeepGOBJ, HAIR_LONG);
		else
			TwiddleHair(gShopKeepGOBJ, HAIR_SHORT);
		Model_DoneOverlays(gShopKeepModel);
	}
}

vec3_t gSKbase;

vec3_t gSKrotation;

void SKSetModel(void)
{
	GraphObj *object = gShopKeepGOBJ;

	gSKbase[0] = 512;
	gSKbase[1] = 256;
	gSKbase[2] = 1792;
	gSKrotation[0] = 0;
	gSKrotation[1] = ANGLE_180;
	gSKrotation[2] = 0;
	gAnimTime = 0;
	gAnimSeq = SKAnimSeq[SKSEQ_READY];
	gLastSeq = SKSEQ_READY;
	gNextSeq[0] = SKSEQ_READY;
	gNextSeq[1] = SKSEQ_READY;
	gNextSeq[2] = SKSEQ_READY;
	gNextSeq[3] = SKSEQ_READY;
	object->frame = object->model->sequences[gAnimSeq].first;
	object->visible = 1;
}

void FreeAnim(void)
{
	if (gShopKeepGOBJ)
		GraphObj_Free(gShopKeepGOBJ);
	gShopKeepGOBJ = 0;
	if (gShopKeepModel)
		Model_Free(gShopKeepModel);
	gShopKeepModel = 0;
	gKeeperNum = -1;
}

void LoadAnim(int keeper)
{
	char path[80];

	FreeAnim();
	if (keeper < 0 || keeper >= KEEPER_NUMOF) {
		sprintf(zStr, "Shopkeeper MDL# %d Not Valid", keeper);
		D6Debug(zStr, 1);
		return;
	}
	SetModelReadDefaults(0);
	sprintf(path, "shopkeep/%s", ShopKeepMDL[keeper]);
	gShopKeepModel = Model_Read(path, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 1.0f);
	gShopKeepGOBJ = GraphObj_Create(gShopKeepModel);
	SKSetModel();
	SKSetCostume(keeper);
	SKInitCamera(keeper);
	gShopKeepGOBJ->ambient = SKCamInitData[keeper].flags;
	gSKrotation[1] = SKrotY[keeper];
	gSKBarClip = keeper > KEEPER_ARENA02 && keeper < KEEPER_DOJO02;
	gKeeperNum = keeper;
}

void DrawSKAnim(void)
{
	vec3_t delta;
	Point origin;
	Size size;

	origin.x = WORLDVIEW_X;
	origin.y = WORLDVIEW_Y;
	size.width = WORLDVIEW_WIDTH;
	size.height = WORLDVIEW_HEIGHT;
	if (!g_CardFlag)
		D6_Canvas_ClearZBuffer(SKCamera.depth, origin.x, origin.y, size.width, size.height);
	else
		Card_ClearBuffers(CARDCLEAR_ZBUFFER, origin.x, origin.y, size.width, size.height, 0, 0, 0, 0.0f);
	gCanvas->clip.left = origin.x;
	gCanvas->clip.top = origin.y;
	gCanvas->clip.right = size.width + origin.x;
	gCanvas->clip.bottom = size.height + origin.y;
	if (gSKBarClip)
		gCanvas->clip.bottom = 213;
	VectorCopy(gSKbase, gShopKeepGOBJ->position);
	VectorCopy(gSKrotation, gShopKeepGOBJ->rotation);
	GraphObj_UpdateMatrix(gShopKeepGOBJ);
	GraphObj_ApplyFrameTransforms(gShopKeepGOBJ, delta, 0);
	VectorAdd(gShopKeepGOBJ->position, delta, gShopKeepGOBJ->position);
	if (g_CardFlag)
		SetWorldFadeOff(32000.0f, 16384.0f);
	ClearPPDrawList();
	Model_Draw(gShopKeepModel, &SKCamera, gShopKeepGOBJ);
	FlushPPDrawList(0);
	FlushPPDrawList(1);
	if (g_CardFlag)
		SetWorldFadeOff(gLightFadeOff, gLightFullOff);
	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
}

int AnimRandSeq(int first, int count, int *out)
{
	int options[16], i, n = 0, selected;

	memset(options, 0, sizeof(options));
	for (i = 0; i < count; i++)
		options[n++] = first + i;
	for (i = 0; i < n;) {
		do {
			selected = Random(n);
		} while (!i && options[selected] == gLastSeq);
		if (options[selected] != -1) {
			out[i++] = options[selected];
			options[selected] = -1;
		}
	}
	return n;
}

void DrawAnim(void)
{
	int timer = Card_GetTimerState();

	if (timer)
		Card_SetTimerThread(CARDTIMER_STOP);
	gMyClipL = WORLDVIEW_X;
	gMyClipR = WORLDVIEW_RIGHT;
	gMyClipT = WORLDVIEW_Y;
	gMyClipB = WORLDVIEW_BOTTOM;
	gCanvas->clip.left = WORLDVIEW_X;
	gCanvas->clip.top = WORLDVIEW_Y;
	gCanvas->clip.right = WORLDVIEW_RIGHT;
	gCanvas->clip.bottom = WORLDVIEW_BOTTOM;
	DrawSKAnim();
	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
	if (timer)
		Card_SetTimerThread(CARDTIMER_START);
}

void SetAnimSeq(int requested)
{
	if (!gShopKeepGOBJ)
		return;
	if (requested < 0 || requested > SKSEQ_TALKC)
		requested = SKSEQ_READY;
	if (gKeeperNum == KEEPER_GARETH && requested == SKSEQ_SPECIAL2)
		requested = SKSEQ_READYVARA;
	gAnimSeq = SKAnimSeq[requested];
	if (!ASetLoaded(gShopKeepGOBJ, gAnimSeq))
		gAnimSeq = SKAnimSeq[SKSEQ_READY];
	gLastSeq = requested;
	gShopKeepGOBJ->frame = gShopKeepGOBJ->model->sequences[gAnimSeq].first;
}

int AnimIsReady(void)
{
	return gAnimSeq == SKAnimSeq[SKSEQ_READY] || gAnimSeq == SKAnimSeq[SKSEQ_READYVARA] ||
	    gAnimSeq == SKAnimSeq[SKSEQ_SPECIAL1] || gAnimSeq == SKAnimSeq[SKSEQ_SPECIAL2];
}

void SetNextSeq(int a, int b, int c, int d)
{
	if (gAnimSeq == SKAnimSeq[SKSEQ_READY]) {
		SetAnimSeq(a);
		gNextSeq[0] = b;
		gNextSeq[1] = c;
		gNextSeq[2] = d;
		gNextSeq[3] = SKSEQ_READY;
	} else {
		if (a < 0 || a > SKSEQ_TALKC)
			a = SKSEQ_READY;
		if (b < 0 || b > SKSEQ_TALKC)
			b = SKSEQ_READY;
		if (c < 0 || c > SKSEQ_TALKC)
			c = SKSEQ_READY;
		if (d < 0 || d > SKSEQ_TALKC)
			d = SKSEQ_READY;
		gNextSeq[0] = a;
		gNextSeq[1] = b;
		gNextSeq[2] = c;
		gNextSeq[3] = d;
	}
}

int AnimCheck(void)
{
	GraphObj *object;
	int steps;
	double time;

	gAnimTime += g_frameMS;
	time = gAnimTime;
	steps = (int)(time * 0.018);
	if (steps < 1)
		return 0;
	gAnimTime = (int)(time - steps * (1000.0 / 18.0));
	if (gAnimFastFlag)
		steps *= 3;
	object = gShopKeepGOBJ;
	for (; steps > 0; steps--) {
		object->frame++;
		if (object->frame > object->model->sequences[gAnimSeq].last) {
			gAnimFastFlag = 0;
			if (!gNextSeq[0] && gAnimSeq == SKAnimSeq[SKSEQ_READY] && Random(2))
				gNextSeq[0] = Random(3) + SKSEQ_READYVARA;
			if (gKeeperNum == KEEPER_GARETH && gNextSeq[0] == SKSEQ_SPECIAL2)
				gNextSeq[0] = SKSEQ_READYVARA;
			SetAnimSeq(gNextSeq[0]);
			gNextSeq[0] = gNextSeq[1];
			gNextSeq[1] = gNextSeq[2];
			gNextSeq[2] = gNextSeq[3];
			gNextSeq[3] = SKSEQ_READY;
		}
	}
	return 1;
}
