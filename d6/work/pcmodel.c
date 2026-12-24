#include <stddef.h>
#include <string.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <io.h>
#include "camera.h"
#include "graphobj.h"
#include "aset.h"
#include "mdldata.h"
#include "asets.h"
#include "cardctrl.h"
#include "cardutil.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "frate.h"
#include "globals.h"
#include "menu.h"
#include "ppdrawl.h"
#include "scenload.h"
#include "screen.h"
#include "winmain.h"
#include "wlight.h"
#include "trig.h"
#include "rgb16.h"
#include "pcmodel.h"

#define MAX_PCATTACH (17)

typedef struct {
	vec3_t position, rotation;
	float fov;
} CamInit;

int PCMbackoff[2];
Camera PCCamera;
Snapshot gPCSnapPic[MAX_PC], gPCSnapshot[MAX_PC];
Model *gPCModel;
i16 gPCMAttachIDX[MAX_PCATTACH], gPCModelASET, gPCModelNSET;
extern Model *gModelPtr[];
static int freeModelFlag = 0;
u16 PCMMaskVal = 0xffff;
int gModelWinX = 0, gModelWinY = 0, gModelWinW = 100, gModelWinH = 141;
int gPCMLight = -31, gPCMClan = 0, gPCMSex = 0, gPCMPolyMorph = 0;
int CamWinData[2][4] = {{0,0,100,141},{291,7,138,113}};
CamInit CamInitData[3] = {
	{{430,798,-4392},{-10,0,0},0.3f},
	{{478,356,-4520},{-18,0,0},0.3f},
	{{430,798,-4392},{-10,0,0},0.3f}
};

int gModelWinBack = 0, gPCMModelInUse = 0, gPCModelATime = 0;
Model *gPCMAttach[MAX_PCATTACH];
vec3_t PCMrotation;
PC *PCPtr;
GraphObj *gPCModelGOBJ;
int gPCMAttachN;
vec3_t PCMbase;
GraphObj *gPCMAttachGOBJ[MAX_PCATTACH];
extern int Random(int);
extern void memset16(void *, u16, int);

extern void GraphObj_ApplyFrameTransforms(GraphObj *, vec3_t, u8);

int PCMMyPCModel(PC *pc);

void PCMInitSnapCamera(int mode)
{
	vec3_t position, rotation;
	Size size;
	Point origin;

	VectorCopy(CamInitData[2].position, CamInitData[0].position);
	switch (gPCMPolyMorph) {
	case FORM_NORMAL: break;
	case FORM_TOAD: break;
	case FORM_OGRE:
		if (gPCMSex == GENDER_MALE) {
			CamInitData[0].position[1] = 1024; CamInitData[0].position[2] = -6800;
		} else {
			CamInitData[0].position[1] = 938; CamInitData[0].position[2] = -6120;
		}
	}
	VectorCopy(CamInitData[mode].position, position);
	size.width = gModelWinW * 2; size.height = gModelWinH * 2;
	origin.x = 0; origin.y = 0;
	Camera_Init(&PCCamera, gCanvas, position, size, origin);
	VectorCopy(CamInitData[mode].rotation, rotation);
	Camera_Rotate(&PCCamera, rotation);
	PCCamera.depth = gCamera->depth;
	Camera_ChangeFOV(&PCCamera, CamInitData[mode].fov);
}

void PCMInitCamera(int mode)
{
	vec3_t position, rotation;
	Size size;
	Point origin;

	VectorCopy(CamInitData[2].position, CamInitData[0].position);
	VectorCopy(CamInitData[mode].position, position);
	if (mode == 1) {
		switch (gPCMClan) {
		case CLAN_HUMAN: position[1] = 356; position[2] = -4520; break;
		case CLAN_ELF: position[1] = 356; position[2] = -4520; break;
		case CLAN_DWARF: position[1] = 320; position[2] = -3536; break;
		case CLAN_GNOME: position[1] = 320; position[2] = -3104; break;
		case CLAN_PIXIE: position[1] = 308; position[2] = -2112; break;
		case CLAN_OMPHAAZ: position[1] = 356; position[2] = -4520; break;
		case CLAN_WHISKAH: position[1] = 356; position[2] = -4520; break;
		case CLAN_GOURK: position[1] = 320; position[2] = -3536; break;
		case CLAN_RATLING: position[1] = 320; position[2] = -3024; break;
		case CLAN_LIZZORD: position[1] = 356; position[2] = -4520; break;
		}
	} else {
		switch (gPCMPolyMorph) {
		case FORM_NORMAL: break;
		case FORM_TOAD: break;
		case FORM_OGRE:
			if (gPCMSex == GENDER_MALE) { position[1] = 1024; position[2] = -6800; }
			else { position[1] = 938; position[2] = -6120; }
		}
	}
	VectorCopy(position, CamInitData[mode].position);
	origin.x = gModelWinX; origin.y = gModelWinY;
	size.width = gModelWinW; size.height = gModelWinH;
	Camera_Init(&PCCamera, gCanvas, position, size, origin);
	VectorCopy(CamInitData[mode].rotation, rotation);
	Camera_Rotate(&PCCamera, rotation);
	PCCamera.depth = gCamera->depth;
	Camera_ChangeFOV(&PCCamera, CamInitData[mode].fov);
}

void PCMLoadAttach(int id, int slot)
{
	int extension, animated;
	char path[256];
	GraphObj *obj;

	if (id >= ITEMMDL_NUMOF) {
		D6Err("Deep6: PCMLoadAttach oindex>ITEMMDL_NUMOF");
		return;
	}
	sprintf(path, "item/%s", ItemMDLData[id].name);
	gPCMAttach[gPCMAttachN] = Model_Read(path, MODELREAD_NORMAL, 0, gDataSetFlag, gAttachSetFlag, 1.0f);
	for (extension = ItemMDLData[id].extension; extension; extension = MDLExtend[extension].next) {
		switch (MDLExtend[extension].type) {
		case MDLEXT_ANIMTEX:
			sprintf(path, "EFXGFX/%s", MDLExtend[extension].name);
			Model_AddAnimTex(gPCMAttach[gPCMAttachN], 0, MDLExtend[extension].slot, path);
			break;
		}
	}
	animated = 0;
	for (extension = ItemMDLData[id].extension; extension; extension = MDLExtend[extension].next)
		switch (MDLExtend[extension].type) {
		case MDLEXT_ANIMTEX: animated = 1; break;
		}
	gPCMAttachIDX[gPCMAttachN] = slot;
	obj = GraphObj_Create(gPCMAttach[gPCMAttachN]);
	if (animated)
		GraphObj_RandomAnimTextures(obj);
	obj->objID = 0;
	obj->ambient = gPCMLight;
	obj->type = OBJTYPE_ITEM;
	gPCMAttachGOBJ[gPCMAttachN] = obj;
	GraphObj_AttachObject(gPCModelGOBJ, slot, obj);
	if (++gPCMAttachN >= MAX_PCATTACH) {
		D6Err("DEEP6: ERROR: MAX PCATTACH OBJECTS EXCEEDED!");
		gPCMAttachN--;
	}
}

void PCMUnloadAttach(void)
{
	int i;

	for (i = 0; i < gPCMAttachN; i++) {
		GraphObj_UnAttachObject(gPCModelGOBJ, gPCMAttachIDX[i]);
		Model_Free(gPCMAttach[i]);
		GraphObj_Free(gPCMAttachGOBJ[i]);
	}
	if (gPCModelGOBJ->helmData)
		free(gPCModelGOBJ->helmData);
	gPCModelGOBJ->helmData = NULL;
	gPCMAttachN = 0;
}

void PCMSetModel(void)
{
	GraphObj *object = gPCModelGOBJ;

	PCMbase[0] = 512;
	PCMbase[1] = 256;
	PCMbase[2] = 1792;
	PCMrotation[0] = 0;
	PCMrotation[1] = ANGLE_180;
	PCMrotation[2] = 0;
	gPCModelASET = ASET_COMBATREADY;
	gPCModelNSET = -1;
	object->frame = object->model->sequences[gPCModelASET].first;
	object->visible = 1;
	object->ambient = gPCMLight;
}

void PCMSetCostume(void)
{
	u8 overlays[MAX_OVERLAY];
	long i;
	int id, hair, has_helm, model;

	if (!gPCModel)
		return;
	model = PCMMyPCModel(PCPtr);
	PCMUnloadAttach();
	memset(overlays, 0, sizeof overlays);
	Model_ResetTextures(gPCModel, gPCModel->parts);
	hair = 2;
	has_helm = 0;
	if (gPCModelGOBJ->helmData) {
		free(gPCModelGOBJ->helmData);
		gPCModelGOBJ->helmData = NULL;
	}

	if (PCPtr->npcFlags[NPC_CETUDE3] & (1 << NPCFLAG_CETPOSSESSED)) {
		PCMLoadAttach(Item[ITEMID_CETSPOSSESSION].model, ATTACH_HELMET);
		gPCModelGOBJ->helmData = GetHelmData(model, Item[ITEMID_CETSPOSSESSION].helmType);
		has_helm = 1;
		if (gPCModelGOBJ->helmData) {
			hair = gPCModelGOBJ->helmData->hair;
			gPCModelGOBJ->helmData->hair = ATTACH_HELMET;
		}
	}

	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		id = PCPtr->inventory[i].id;
		if (!id || !(PCPtr->inventory[i].flags & INV_EQUIPPED))
			continue;
		if (Item[id].type == ITEMTYPE_ARMOR) {
			if (Item[id].subtype == ARMORTYPE_HELM) {
				if (!has_helm && (Item[id].flags & ITEM_ATTACH)) {
					PCMLoadAttach(Item[id].model, ATTACH_HELMET);
					gPCModelGOBJ->helmData = GetHelmData(model, Item[id].helmType);
					has_helm = 1;
					if (gPCModelGOBJ->helmData) {
						hair = gPCModelGOBJ->helmData->hair;
						gPCModelGOBJ->helmData->hair = ATTACH_HELMET;
					}
				}
			} else
				overlays[Item[id].subtype] = Item[id].overlay;
		} else if (Item[id].type == ITEMTYPE_WEAPON) {
			if (Item[id].flags & ITEM_ATTACH) {
				if (Item[id].flags & ITEM_2NDHAND)
					PCMLoadAttach(Item[id].model, ATTACH_SWORD_L);
				else if (i == PCPtr->equipment[EQUIP_PRIMARY])
					PCMLoadAttach(Item[id].model, ATTACH_SWORD_R);
			}
		} else if (Item[id].type == ITEMTYPE_SHIELD) {
			if (Item[id].flags & ITEM_ATTACH)
				PCMLoadAttach(Item[id].model, ATTACH_SHIELD);
		} else if (Item[id].type == ITEMTYPE_LIGHT) {
			if (Item[id].flags & ITEM_ATTACH)
				PCMLoadAttach(Item[id].model, ATTACH_SWORD_L);
		}
	}

	if (!PCPtr->form) {
		TwiddleEyes(gPCModelGOBJ, EYES_OPEN);
		if (PCPtr->clan == CLAN_HUMAN || PCPtr->clan == CLAN_ELF || PCPtr->clan == CLAN_DWARF ||
		    PCPtr->clan == CLAN_GNOME || PCPtr->clan == CLAN_PIXIE) {
			if (overlays[ARMORTYPE_HEAD])
				TwiddleHair(gPCModelGOBJ, HAIR_COVERED);
			else if (has_helm)
				TwiddleHair(gPCModelGOBJ, PCPtr->shortHair ? HAIR_COVERED : hair);
			else if (PCPtr->clan == CLAN_ELF && PCPtr->gender == GENDER_FEMALE)
				TwiddleHair(gPCModelGOBJ, PCPtr->shortHair ? HAIR_SHORT : HAIR_LONG2);
			else
				TwiddleHair(gPCModelGOBJ, PCPtr->shortHair ? HAIR_SHORT : HAIR_LONG);
		} else if (PCPtr->clan == CLAN_GOURK || PCPtr->clan == CLAN_WHISKAH || PCPtr->clan == CLAN_RATLING) {
			if (has_helm) {
				TwiddleHair(gPCModelGOBJ, HAIR_NONE);
				TwiddleHair(gPCModelGOBJ, hair);
			} else {
				TwiddleHair(gPCModelGOBJ, HAIR_LONG);
				if (PCPtr->clan == CLAN_GOURK)
					GraphObj_HidePolys(gPCModelGOBJ, HAIR_LONG2, 1);
			}
		}

		if (PCPtr->clan == CLAN_HUMAN) {
			if (PCPtr->face == 7 || PCPtr->face == 8) {
				Model_AddOverlay(gPCModel, gPCModel->parts, OVERLAY_FACE);
				if (PCPtr->gender == GENDER_FEMALE || PCPtr->face == 8)
					Model_AddOverlay(gPCModel, gPCModel->parts, OVERLAY_FACE + PCPtr->face);
			} else if (PCPtr->face > 0)
				Model_AddOverlay(gPCModel, gPCModel->parts, OVERLAY_FACE + PCPtr->face);
		} else if (PCPtr->face > 0)
			Model_AddOverlay(gPCModel, gPCModel->parts, OVERLAY_FACE + PCPtr->face);

		if (!overlays[ARMORTYPE_FOOT] &&
		    (PCPtr->clan == CLAN_HUMAN || PCPtr->clan == CLAN_ELF || PCPtr->clan == CLAN_DWARF ||
		     PCPtr->clan == CLAN_GNOME || PCPtr->clan == CLAN_PIXIE || PCPtr->clan == CLAN_GOURK))
			overlays[ARMORTYPE_FOOT] = OVERLAY_NOBOOTS;
		if (!overlays[ARMORTYPE_BODY] && (PCPtr->gender == GENDER_FEMALE || PCPtr->clan == CLAN_GOURK) &&
		    (PCPtr->clan == CLAN_HUMAN || PCPtr->clan == CLAN_ELF || PCPtr->clan == CLAN_DWARF ||
		     PCPtr->clan == CLAN_GNOME || PCPtr->clan == CLAN_PIXIE || PCPtr->clan == CLAN_GOURK))
			overlays[ARMORTYPE_BODY] = OVERLAY_BRA;
		if (!overlays[ARMORTYPE_BODY] && PCPtr->clan == CLAN_OMPHAAZ)
			overlays[ARMORTYPE_BODY] = OVERLAY_ROBE;

		for (i = 0; i < MAX_OVERLAY; i++) {
			if (overlays[ovlyorder[i]]) {
				u8 layer = overlays[ovlyorder[i]];
				Model_AddOverlay(gPCModel, gPCModel->parts, layer);
			}
		}
	}
	Model_DoneOverlays(gPCModel);
}

int PCMMyPCModel(PC *pc)
{
	switch (pc->form) {
	case FORM_NORMAL: return pc->model;
	case FORM_OGRE:
		return MONMDL_OGRE + (pc->gender != GENDER_MALE);
	case FORM_TOAD:
		return MONMDL_TOADMAN;
	default:
		return pc->model;
	}
}

void PCMLoadModel(Model *model)
{
	int id, readMode;
	char path[80];

	gPCMAttachN = 0;
	id = PCMMyPCModel(PCPtr);
	if (model) {
		gPCModel = model;
		freeModelFlag = 0;
	} else {
		readMode = MODELREAD_PC;
		freeModelFlag = 1;
		SetModelReadDefaults(readMode);

		if (id < PCMDL_NUMOF) {
			if (PCInRobes(PCPtr)) {
				zStr[0] = MonMDLData[id].name[0];
				zStr[1] = MonMDLData[id].name[1];
				zStr[2] = 0;
				strcat(zStr, "ROBE.MDL");
				sprintf(path, "pc/%s", zStr);
			} else
				sprintf(path, "pc/%s", MonMDLData[id].name);
		} else
			sprintf(path, "monster/%s", MonMDLData[id].name);
		gPCModel = Model_Read(path, readMode, 1, gDataSetFlag, gAttachSetFlag, 1.0f);
	}

	gPCModelGOBJ = GraphObj_Create(gPCModel);
	PCMSetModel();
	PCMSetCostume();
	gPCModelATime = 0;
}

void PCMUnloadModel(void)
{
	PCMUnloadAttach();
	if (freeModelFlag && gPCModel)
		Model_Free(gPCModel);
	if (gPCModelGOBJ)
		GraphObj_Free(gPCModelGOBJ);
	gPCModel = 0;
	gPCModelGOBJ = 0;
}

int PCInRobes(PC *pc)
{
	int item, kind;

	if (pc->model == MONMDL_OM)
		return 0;
	item = pc->inventory[SLOT_BODY].id;
	if (!item)
		return 0;
	kind = Item[item].overlay;
	return kind >= OVERLAY_WIZARDROBE && kind <= OVERLAY_KIMONO;
}

void PCMChangeModel(int slot)
{
	int id, modelIndex;
	char path[80];
	int readMode;

	id = PCMMyPCModel(PCPtr);
	readMode = MODELREAD_PC;
	SetModelReadDefaults(readMode);

	if (id < PCMDL_NUMOF) {
		if (PCInRobes(PCPtr)) {
			zStr[0] = MonMDLData[id].name[0];
			zStr[1] = MonMDLData[id].name[1];
			zStr[2] = 0;
			strcat(zStr, "ROBE.MDL");
			sprintf(path, "pc/%s", zStr);
		} else
			sprintf(path, "pc/%s", MonMDLData[id].name);
	} else
		sprintf(path, "monster/%s", MonMDLData[id].name);

	if (freeModelFlag) {
		if (gPCModel)
			Model_Free(gPCModel);
		gPCModel = Model_Read(path, readMode, 1, gDataSetFlag, gAttachSetFlag, 1.0f);
		gPCModelGOBJ->model = gPCModel;
	} else {
		modelIndex = slot + MAX_MONMODEL;
		if (gModelPtr[modelIndex])
			Model_Free(gModelPtr[modelIndex]);
		gModelPtr[modelIndex] = Model_Read(path, readMode, 1, gDataSetFlag, gAttachSetFlag, 1.0f);
		gMonster[slot].object->model = gModelPtr[modelIndex];
		gPCModel = gModelPtr[modelIndex];
		gPCModelGOBJ->model = gPCModel;
	}
	PCMSetCostume();
}

void PCMAnimate(void)
{
	GraphObj *obj = gPCModelGOBJ;

	obj->frame++;
	if (obj->frame > obj->model->sequences[gPCModelASET].last) {
		if (gPCModelNSET != -1) {
			gPCModelASET = gPCModelNSET;
			if (gPCModelNSET == ASET_COMBATREADY)
				gPCModelNSET = -1;
			else
				gPCModelNSET = ASET_COMBATREADY;
		}
		obj->frame = obj->model->sequences[gPCModelASET].first;
	}
}

int PCMAnimCheck(int allow_idle)
{
	int steps, moved;

	if (!gPCModel)
		return 0;
	if (allow_idle && gPCModelASET == ASET_COMBATREADY && Random(50) == 21) {
		if ((PCPtr->role == ROLE_WIZARD || PCPtr->role == ROLE_PRIEST || PCPtr->role == ROLE_WARLOCK) && PCPtr->equipment[EQUIP_PRIMARY] != SLOT_PUNCH)
			gPCModelNSET = ASET_USEITEM;
		else if ((PCPtr->role == ROLE_NINJA || PCPtr->role == ROLE_MONK || PCPtr->role == ROLE_ZENMASTER) && PCPtr->equipment[EQUIP_PRIMARY] == SLOT_PUNCH)
			gPCModelNSET = ASET_PUNCHDOUBLE;
		else
			gPCModelNSET = ASET_SWORDSWING;
	}
	gPCModelATime += g_frameMS;
	steps = gPCModelATime / 62;
	gPCModelATime -= steps * 62;
	moved = steps > 0;
	while (steps > 0) {
		steps--;
		PCMAnimate();
	}
	return moved;
}

void PCMAntiAliasScale(u16 *dest, int x, int y)
{
	int col, row;
	int width, height;
	const u16 *pixels;
	u16 *target, *out;
	const u16 *in;
	int leftMasked, hereMasked, rightMasked;
	int leftRed, hereRed, rightRed;
	int leftGreen, hereGreen, rightGreen;
	int leftBlue, hereBlue, rightBlue;

	width = gModelWinW;
	height = gModelWinH;
	pixels = ((u16 *)gCanvas->surface) + (x + y * gCanvas->size.width);
	target = dest;

	for (row = 0; row < height; row++) {
		out = target + row * width;
		in = pixels + row * gCanvas->size.width * 2;

		hereMasked = 0;
		rightMasked = 0;
		if (in[0] == PCMMaskVal) {
			hereRed = 0; hereGreen = 0; hereBlue = 0;
			hereMasked = 1;
		} else {
			hereRed = (in[0] >> 11) & 31;
			hereGreen = (in[0] >> 5) & 63;
			hereBlue = in[0] & 31;
		}
		if (in[1] == PCMMaskVal) {
			rightRed = 0; rightGreen = 0; rightBlue = 0;
			rightMasked = 1;
		} else {
			rightRed = (in[1] >> 11) & 31;
			rightGreen = (in[1] >> 5) & 63;
			rightBlue = in[1] & 31;
		}
		if (hereMasked && rightMasked) {
			*out++ = PCMMaskVal;
		} else {
			*out++ = (((hereRed + hereRed + hereRed + rightRed) >> 2) << 11)
			         + (((hereGreen + hereGreen + hereGreen + rightGreen) >> 2) << 5)
			         + ((hereBlue + hereBlue + hereBlue + rightBlue) >> 2);
		}
		in += 2;

		for (col = 1; col < width; col++) {
			leftMasked = 0;
			hereMasked = 0;
			rightMasked = 0;
			if (in[-1] == PCMMaskVal) {
				leftRed = 0; leftGreen = 0; leftBlue = 0;
				leftMasked = 1;
			} else {
				leftRed = (in[-1] >> 11) & 31;
				leftGreen = (in[-1] >> 5) & 63;
				leftBlue = in[-1] & 31;
			}
			if (in[0] == PCMMaskVal) {
				hereRed = 0; hereGreen = 0; hereBlue = 0;
				hereMasked = 1;
			} else {
				hereRed = (in[0] >> 11) & 31;
				hereGreen = (in[0] >> 5) & 63;
				hereBlue = in[0] & 31;
			}
			if (in[1] == PCMMaskVal) {
				rightRed = 0; rightGreen = 0; rightBlue = 0;
				rightMasked = 1;
			} else {
				rightRed = (in[1] >> 11) & 31;
				rightGreen = (in[1] >> 5) & 63;
				rightBlue = in[1] & 31;
			}
			if (leftMasked && hereMasked && rightMasked) {
				*out++ = PCMMaskVal;
			} else {
				*out++ = (((leftRed + hereRed + hereRed + rightRed) >> 2) << 11)
				         + (((leftGreen + hereGreen + hereGreen + rightGreen) >> 2) << 5)
				         + ((leftBlue + hereBlue + hereBlue + rightBlue) >> 2);
			}
			in += 2;
		}
	}
}

void PCMAntiAliasScale555(u16 *dest, int x, int y)
{
	const u16 *in, *pixels;
	int col, row, hereMasked, leftGreen, leftMasked, height, rightMasked;
	int leftRed, hereRed, rightRed, width, hereGreen, rightGreen;
	int leftBlue, hereBlue, rightBlue;
	u16 *target, *out;

	width = gModelWinW;
	height = gModelWinH;
	pixels = ((u16 *)gCanvas->surface) + (x + y * gCanvas->size.width);
	target = dest;

	for (row = 0; row < height; row++) {
		out = target + row * width;
		in = pixels + row * gCanvas->size.width * 2;

		hereMasked = 0;
		rightMasked = 0;
		if (in[0] == PCMMaskVal) {
			hereRed = 0; hereGreen = 0; hereBlue = 0;
			hereMasked = 1;
		} else {
			hereRed = (in[0] >> 10) & 31;
			hereGreen = (in[0] >> 5) & 31;
			hereBlue = in[0] & 31;
		}
		if (in[1] == PCMMaskVal) {
			rightRed = 0; rightGreen = 0; rightBlue = 0;
			rightMasked = 1;
		} else {
			rightRed = (in[1] >> 10) & 31;
			rightGreen = (in[1] >> 5) & 31;
			rightBlue = in[1] & 31;
		}
		if (hereMasked && rightMasked) {
			*out++ = PCMMaskVal;
		} else {
			*out++ = (((hereRed + hereRed + hereRed + rightRed) >> 2) << 10)
			         + (((hereGreen + hereGreen + hereGreen + rightGreen) >> 2) << 5)
			         + ((hereBlue + hereBlue + hereBlue + rightBlue) >> 2);
		}
		in += 2;

		for (col = 1; col < width; col++) {
			leftMasked = 0;
			hereMasked = 0;
			rightMasked = 0;
			if (in[-1] == PCMMaskVal) {
				leftRed = 0; leftGreen = 0; leftBlue = 0;
				leftMasked = 1;
			} else {
				leftRed = (in[-1] >> 10) & 31;
				leftGreen = (in[-1] >> 5) & 31;
				leftBlue = in[-1] & 31;
			}
			if (in[0] == PCMMaskVal) {
				hereRed = 0; hereGreen = 0; hereBlue = 0;
				hereMasked = 1;
			} else {
				hereRed = (in[0] >> 10) & 31;
				hereGreen = (in[0] >> 5) & 31;
				hereBlue = in[0] & 31;
			}
			if (in[1] == PCMMaskVal) {
				rightRed = 0; rightGreen = 0; rightBlue = 0;
				rightMasked = 1;
			} else {
				rightRed = (in[1] >> 10) & 31;
				rightGreen = (in[1] >> 5) & 31;
				rightBlue = in[1] & 31;
			}
			if (leftMasked && hereMasked && rightMasked) {
				*out++ = PCMMaskVal;
			} else {
				*out++ = (((leftRed + hereRed + hereRed + rightRed) >> 2) << 10)
				         + (((leftGreen + hereGreen + hereGreen + rightGreen) >> 2) << 5)
				         + ((leftBlue + hereBlue + hereBlue + rightBlue) >> 2);
			}
			in += 2;
		}
	}
}

void PCM_CardDrawMaskedData(const u16 *source, int width, int height)
{
	Point at;
	u16 *out, *dest, pixel;
	const u16 *in;
	int x, y, pitch;

	at.x = 0;
	at.y = PCMODEL_Y;
	dest = ((u16 *)gCanvas->surface) + at.y * gCanvas->size.width + at.x;
	pitch = gCanvas->size.width;

	for (y = 0; y < height; y++) {
		out = dest + y * pitch;
		in = source + y * width;
		for (x = 0; x < width; x++) {
			pixel = *in;
			if (pixel != PCMMaskVal)
				*out = pixel;
			in++;
			out++;
		}
	}
}

void PCMMakeMaskSnap(Snapshot *snap)
{
	Size size;
	Point at;
	vec3_t delta;
	u16 *pixels;
	int timer = 0;

	if (!gPCModel)
		return;
	if (!g_CardFlag) {
		pixels = (u16 *)snap->image.surface;
		PCMInitSnapCamera(0);
		at.x = 0;
		at.y = 0;
		size.width = gModelWinW * 2;
		size.height = gModelWinH * 2;
		D6_Canvas_FillArea16(gCanvas, at.x, at.y, size.width, size.height, PCMMaskVal);
		D6_Canvas_ClearZBuffer(PCCamera.depth, at.x, at.y, size.width, size.height);
	} else {
		pixels = 0;
		timer = Card_GetTimerState();
		if (timer)
			Card_SetTimerThread(CARDTIMER_STOP);
		at.x = gModelWinX;
		at.y = gModelWinY;
		size.width = gModelWinW;
		size.height = gModelWinH;
		Card_ExpendUpdateRects();
		Card_ClearBuffers(CARDCLEAR_ALL, at.x, at.y, size.width, size.height, 255, 255, 255, 0);
	}

	gCanvas->clip.left = at.x;
	gCanvas->clip.top = at.y;
	gCanvas->clip.right = at.x + size.width;
	gCanvas->clip.bottom = at.y + size.height;

	memcpy(gPCModelGOBJ->position, PCMbase, sizeof delta);
	memcpy(gPCModelGOBJ->rotation, PCMrotation, sizeof delta);
	GraphObj_UpdateMatrix(gPCModelGOBJ);
	GraphObj_ApplyFrameTransforms(gPCModelGOBJ, delta, 0);
	gPCModelGOBJ->position[0] += delta[0];
	gPCModelGOBJ->position[1] += delta[1];
	gPCModelGOBJ->position[2] += delta[2];

	if (g_CardFlag)
		SetWorldFadeOff(32000.0f, 16384.0f);
	ClearPPDrawList();
	Model_Draw(gPCModel, &PCCamera, gPCModelGOBJ);
	FlushPPDrawList(0);
	FlushPPDrawList(1);
	if (g_CardFlag)
		SetWorldFadeOff(gLightFadeOff, gLightFullOff);
	if (g_CardFlag)
		Card_CompleteScene_SnapCopy(SCENE_NOVIEW, at.x, at.y, size.width, size.height, snap);

	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
	if (!g_CardFlag) {
		if (gRGBBitsType == RGB_555)
			PCMAntiAliasScale555(pixels, 0, 0);
		else
			PCMAntiAliasScale(pixels, 0, 0);
		PCMInitCamera(0);
		at.x = 0;
		at.y = 0;
		D6_Bitmap_Draw16(gMainLeft, gCanvas, at);
	} else {
		at.x = gModelWinX;
		at.y = gModelWinY;
		size.width = gModelWinW;
		size.height = gModelWinH;
		Screen_UpdateArea(at, size);
		Card_CanvasToBackBuffer_Area(gModelWinX, gModelWinY, gModelWinW, gModelWinH);
	}
	if (timer)
		Card_SetTimerThread(CARDTIMER_START);
}

void PCMDrawMaskSnap(Bmp16 *image, Point at)
{
	u16 *out, pixel, *dest;
	const u16 *source, *in;
	int x, width, y, height, pitch;

	dest = ((u16 *)gCanvas->surface) + at.y * gCanvas->size.width + at.x;
	source = (u16 *)image->surface;
	width = image->size.width;
	height = image->size.height;
	pitch = gCanvas->size.width;

	for (y = 0; y < height; y++) {
		out = dest + y * pitch;
		in = source + y * width;
		for (x = 0; x < width; x++) {
			pixel = *in;
			if (pixel != PCMMaskVal)
				*out = pixel;
			in++;
			out++;
		}
	}
}

void PCMDrawMaskSnapGhost555(Bmp16 *image, Point at, int color, int mode)
{
	int parity;
	const u16 *source;
	u16 *dest;
	u16 sample;
	const u16 *in;
	u16 *out;
	int x;
	int width, height;
	int pitch;
	int red, green, blue;
	int y;
	int tintGreen, tintBlue, tintRed;

	dest = ((u16 *)gCanvas->surface) + at.y * gCanvas->size.width + at.x;
	source = (u16 *)image->surface;
	width = image->size.width;
	height = image->size.height;
	pitch = gCanvas->size.width;

	tintRed = ((u16)color >> 10) & 31;
	tintGreen = ((u16)color >> 5) & 31;
	tintBlue = (u16)color & 31;

	if (mode == GHOST_BLENDDITHER) {
		for (y = 0; y < height; y++) {
			out = dest + y * pitch;
			in = source + y * width;
			parity = y & 1;
			for (x = 0; x < width; x++) {
				sample = *in;
				if (sample != PCMMaskVal) {
					if (!parity) {
						red = (sample >> 10) & 31;
						green = (sample >> 5) & 31;
						blue = sample & 31;
						*out = (((red + tintRed) >> 1) << 10)
						    + (((green + tintGreen) >> 1) << 5)
						    + ((blue + tintBlue) >> 1);
					} else {
						*out = sample;
					}
				}
				parity ^= 1;
				in++;
				out++;
			}
		}
	} else if (mode == GHOST_COLORDITHER) {
		for (y = 0; y < height; y++) {
			out = dest + y * pitch;
			in = source + y * width;
			parity = y & 1;
			for (x = 0; x < width; x++) {
				sample = *in;
				if (sample != PCMMaskVal) {
					if (parity) {
						red = (sample >> 10) & 31;
						green = (sample >> 5) & 31;
						blue = sample & 31;
						*out = (((red + tintRed) >> 1) << 10)
						    + (((green + tintGreen) >> 1) << 5)
						    + ((blue + tintBlue) >> 1);
					} else {
						*out = color;
					}
				}
				parity ^= 1;
				in++;
				out++;
			}
		}
	} else {
		for (y = 0; y < height; y++) {
			out = dest + y * pitch;
			in = source + y * width;
			for (x = 0; x < width; x++) {
				sample = *in;
				if (sample != PCMMaskVal) {
					red = (sample >> 10) & 31;
					green = (sample >> 5) & 31;
					blue = sample & 31;
					*out = (((red + tintRed) >> 1) << 10)
					    + (((green + tintGreen) >> 1) << 5)
					    + ((blue + tintBlue) >> 1);
				}
				in++;
				out++;
			}
		}
	}
}

void PCMDrawMaskSnapGhost(Bmp16 *image, Point at, int color, int mode)
{
	int x;
	const u16 *source;
	u16 *dest;
	const u16 *in;
	u16 sample;
	int parity;
	u16 *out;
	int width, height, pitch;
	int red, green, blue;
	int y;
	int tintBlue, tintRed, tintGreen;

	tintRed = ((u16)color >> 11) & 31;
	tintGreen = ((u16)color >> 5) & 63;
	tintBlue = (u16)color & 31;

	if (gRGBBitsType == RGB_555) {
		color = (tintRed << 10) + ((tintGreen >> 1) << 5) + tintBlue;
		PCMDrawMaskSnapGhost555(image, at, color, mode);
		return;
	}

	dest = ((u16 *)gCanvas->surface) + at.y * gCanvas->size.width + at.x;
	source = (u16 *)image->surface;
	width = image->size.width;
	height = image->size.height;
	pitch = gCanvas->size.width;

	if (mode == GHOST_BLENDDITHER) {
		for (y = 0; y < height; y++) {
			out = dest + y * pitch;
			in = source + y * width;
			parity = y & 1;
			for (x = 0; x < width; x++) {
				sample = *in;
				if (sample != PCMMaskVal) {
					if (!parity) {
						red = (sample >> 11) & 31;
						green = (sample >> 5) & 63;
						blue = sample & 31;
						*out = (((red + tintRed) >> 1) << 11)
						    + (((green + tintGreen) >> 1) << 5)
						    + ((blue + tintBlue) >> 1);
					} else {
						*out = sample;
					}
				}
				parity ^= 1;
				in++;
				out++;
			}
		}
	} else if (mode == GHOST_COLORDITHER) {
		for (y = 0; y < height; y++) {
			out = dest + y * pitch;
			in = source + y * width;
			parity = y & 1;
			for (x = 0; x < width; x++) {
				sample = *in;
				if (sample != PCMMaskVal) {
					if (parity) {
						red = (sample >> 11) & 31;
						green = (sample >> 5) & 63;
						blue = sample & 31;
						*out = (((red + tintRed) >> 1) << 11)
						    + (((green + tintGreen) >> 1) << 5)
						    + ((blue + tintBlue) >> 1);
					} else {
						*out = color;
					}
				}
				parity ^= 1;
				in++;
				out++;
			}
		}
	} else {
		for (y = 0; y < height; y++) {
			out = dest + y * pitch;
			in = source + y * width;
			for (x = 0; x < width; x++) {
				sample = *in;
				if (sample != PCMMaskVal) {
					red = (sample >> 11) & 31;
					green = (sample >> 5) & 63;
					blue = sample & 31;
					*out = (((red + tintRed) >> 1) << 11)
					    + (((green + tintGreen) >> 1) << 5)
					    + ((blue + tintBlue) >> 1);
				}
				in++;
				out++;
			}
		}
	}
}

void PCMShowModel(int update, int mode)
{
	Size size;
	Point at;
	vec3_t delta;

	if (!gPCModel)
		return;
	at.x = gModelWinX;
	at.y = gModelWinY;
	size.width = gModelWinW;
	size.height = gModelWinH;
	if (gModelWinBack) {
		if (!g_CardFlag)
			D6_Canvas_FillArea(gCanvas, at.x, at.y, size.width, size.height, 0xbf);
		else
			Card_ClearBuffers(CARDCLEAR_TARGET, at.x, at.y, size.width, size.height, 0, 0, 0, 0);
	} else {
		gPCMModelInUse = 0;
		if (g_CardFlag)
			PCBox(PCPtr, -1, 1, 0, 1);
		else
			PCBox(PCPtr, -1, 0, 0, 1);
		gPCMModelInUse = 1;
		if (g_CardFlag)
			Card_CanvasToBackBuffer_Area(0, 0, 100, 202);
	}
	if (!g_CardFlag)
		D6_Canvas_ClearZBuffer(PCCamera.depth, at.x, at.y, size.width, size.height);
	else
		Card_ClearBuffers(CARDCLEAR_ZBUFFER, at.x, at.y, size.width, size.height, 255, 255, 255, 0);

	gCanvas->clip.left = at.x;
	gCanvas->clip.top = at.y;
	gCanvas->clip.right = at.x + size.width;
	gCanvas->clip.bottom = at.y + size.height;

	memcpy(gPCModelGOBJ->position, PCMbase, sizeof delta);
	memcpy(gPCModelGOBJ->rotation, PCMrotation, sizeof delta);
	GraphObj_UpdateMatrix(gPCModelGOBJ);
	GraphObj_ApplyFrameTransforms(gPCModelGOBJ, delta, 0);
	VectorAdd(gPCModelGOBJ->position, delta, gPCModelGOBJ->position);
	if (g_CardFlag)
		Card_InitScene();

	if (g_CardFlag)
		SetWorldFadeOff(32000.0f, 16384.0f);
	ClearPPDrawList();
	Model_Draw(gPCModel, &PCCamera, gPCModelGOBJ);
	FlushPPDrawList(0);
	FlushPPDrawList(1);
	if (g_CardFlag)
		SetWorldFadeOff(gLightFadeOff, gLightFullOff);
	if (g_CardFlag)
		g_bPCModelDrawing = 1;

	gCanvas->clip.left = 0;
	gCanvas->clip.top = 0;
	gCanvas->clip.right = SCREEN_WIDTH;
	gCanvas->clip.bottom = SCREEN_HEIGHT;
	DrawPCBoxOverlay(PCPtr, -1, 1);
	if (update)
		Screen_UpdateArea(at, size);
}

void PCMInit(PC *pc, int mode, int x, int y, int back, int light)
{
	gPCModel = 0;
	gPCModelGOBJ = 0;
	gModelWinX = x + CamWinData[mode][0];
	gModelWinY = y + CamWinData[mode][1];
	gModelWinW = CamWinData[mode][2];
	gModelWinH = CamWinData[mode][3];
	PCPtr = pc;
	gPCMLight = light;
	gModelWinBack = back;
	PCMbackoff[0] = x;
	PCMbackoff[1] = y;
	gPCMClan = pc->clan;
	gPCMPolyMorph = pc->form;
	gPCMSex = pc->gender;
	PCMInitCamera(mode);
}

int PCMGetModel(int slot)
{
	int model = 128 + slot;

	if (gModelPtr[model]) {
		PCMLoadModel(gModelPtr[model]);
		return model;
	}
	PCMLoadModel(0);
	return model;
}

static int Card_AllocSnap(Snapshot *snap, int width, int height)
{
	DDSURFACEDESC2 ddsd;

	if (!g_CardFlag)
		return 0;
	if (!snap->surface) {
		snap->image.size.width = width;
		snap->image.size.height = height;
		switch (g_CardResolution) {
		case CARDRES_640: snap->mode = SNAPMODE_640; break;
		case CARDRES_800: snap->mode = SNAPMODE_800; break;
		case CARDRES_1024: snap->mode = SNAPMODE_1024; break;
		}
		width = floor(width * g_CardResScale + 0.5f);
		height = floor(height * g_CardResScale + 0.5f);
		snap->physicalWidth = width + (4 - (width & 3));
		snap->physicalHeight = height;
		memset(&ddsd, 0, sizeof ddsd);
		ddsd.dwSize = sizeof ddsd;
		ddsd.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_CKSRCBLT;
		ddsd.dwWidth = snap->physicalWidth;
		ddsd.dwHeight = snap->physicalHeight;
		ddsd.ddckCKSrcBlt.dwColorSpaceLowValue = PCMMaskVal;
		ddsd.ddckCKSrcBlt.dwColorSpaceHighValue = PCMMaskVal;
		ddsd.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
		if (g_DDapi.lpDD4->lpVtbl->CreateSurface(g_DDapi.lpDD4, &ddsd, &snap->surface, 0)) {
			snap->surface = 0;
			return 0;
		}
		memset(&ddsd, 0, sizeof ddsd);
		ddsd.dwSize = sizeof ddsd;
		snap->surface->lpVtbl->Lock(snap->surface, 0, &ddsd, DDLOCK_WAIT, 0);
		memset16(ddsd.lpSurface, PCMMaskVal, snap->physicalWidth * snap->physicalHeight);
		snap->surface->lpVtbl->Unlock(snap->surface, 0);
	}
	return 1;
}

void EraseSnap(PC *pc)
{
	char name[80];

	sprintf(name, "PCSNAP.%03d", pc->rosterSlot);
	if (access(name, 0) == 0)
		unlink(name);
}

void FileWriteSnap(PC *pc, int slot, Snapshot *snap)
{
	DDSURFACEDESC2 ddsd;
	char name[80];
	FILE *fp;

	sprintf(name, "PCSNAP.%03d", pc->rosterSlot);
	fp = fopen(name, "wb");
	if (!fp) {
		sprintf(zStr, "DEEP6: Unable to create %s", name);
		D6Err(zStr);
	}
	fwrite(&snap->mode, 4, 1, fp);
	fwrite(&snap->physicalWidth, 4, 1, fp);
	fwrite(&snap->physicalHeight, 4, 1, fp);
	fwrite(&snap->image.size, 8, 1, fp);
	if (!g_CardFlag)
		fwrite(snap->image.surface, snap->image.size.width * snap->image.size.height * 2, 1, fp);
	else {
		memset(&ddsd, 0, sizeof ddsd);
		ddsd.dwSize = sizeof ddsd;
		snap->surface->lpVtbl->Lock(snap->surface, 0, &ddsd, DDLOCK_WAIT, 0);
		fwrite(ddsd.lpSurface, snap->physicalWidth * snap->physicalHeight * 2, 1, fp);
		snap->surface->lpVtbl->Unlock(snap->surface, 0);
	}
	fclose(fp);
}

static int PCM_CurMode(void)
{
	if (!g_CardFlag)
		return SNAPMODE_NONE;
	switch (g_CardResolution) {
	case CARDRES_640: return SNAPMODE_640;
	case CARDRES_800: return SNAPMODE_800;
	case CARDRES_1024: return SNAPMODE_1024;
	}
}

int FileReadSnap(PC *pc, int slot, Snapshot *snap)
{
	DDSURFACEDESC2 ddsd;
	char name[80];
	int area;
	FILE *fp;

	sprintf(name, "PCSNAP.%03d", pc->rosterSlot);
	if (access(name, 0))
		return -1;
	fp = fopen(name, "rb");
	if (!fp) {
		sprintf(zStr, "DEEP6: Unable to open %s", name);
		D6Err(zStr);
	}
	fread(&snap->mode, 4, 1, fp);
	if (PCM_CurMode() != snap->mode) {
		fclose(fp);
		EraseSnap(pc);
		return -1;
	}
	fread(&snap->physicalWidth, 4, 1, fp);
	fread(&snap->physicalHeight, 4, 1, fp);
	fread(&snap->image.size, 8, 1, fp);
	if (!g_CardFlag) {
		if (!snap->image.surface)
			snap->image.surface = D6malloc(2 * snap->image.size.width * snap->image.size.height);
		area = snap->image.size.width * snap->image.size.height;
		fread(snap->image.surface, area * sizeof(u16), 1, fp);
	} else {
		if (!snap->surface)
			Card_AllocSnap(snap, snap->image.size.width, snap->image.size.height);
		memset(&ddsd, 0, sizeof ddsd);
		ddsd.dwSize = sizeof ddsd;
		snap->surface->lpVtbl->Lock(snap->surface, 0, &ddsd, DDLOCK_WAIT, 0);
		area = snap->physicalWidth * snap->physicalHeight;
		fread(ddsd.lpSurface, area * sizeof(u16), 1, fp);
		snap->surface->lpVtbl->Unlock(snap->surface, 0);
	}
	fclose(fp);
	return 0;
}

void PCMMakeSnapPic(PC *pc, int slot)
{
	if (!g_CardFlag) {
		if (!gPCSnapPic[slot].image.surface)
			gPCSnapPic[slot].image.surface = D6malloc(gModelWinW * 2 * gModelWinH);
		gPCSnapPic[slot].image.size.width = gModelWinW;
		gPCSnapPic[slot].image.size.height = gModelWinH;
		gPCSnapPic[slot].mode = SNAPMODE_NONE;
	} else
		Card_AllocSnap(&gPCSnapPic[slot], gModelWinW, gModelWinH);
	PCMMakeMaskSnap(&gPCSnapPic[slot]);
	FileWriteSnap(pc, slot, &gPCSnapPic[slot]);
}

void PCMMakeSnapshot(PC *pc, int slot)
{
	if (!g_CardFlag) {
		if (!gPCSnapshot[slot].image.surface)
			gPCSnapshot[slot].image.surface = D6malloc(gModelWinW * 2 * gModelWinH);
		gPCSnapshot[slot].image.size.width = gModelWinW;
		gPCSnapshot[slot].image.size.height = gModelWinH;
		gPCSnapshot[slot].mode = SNAPMODE_NONE;
	} else
		Card_AllocSnap(&gPCSnapshot[slot], gModelWinW, gModelWinH);
	PCMMakeMaskSnap(&gPCSnapshot[slot]);
	FileWriteSnap(pc, slot, &gPCSnapshot[slot]);
}

void PCMSnapshot(PC *pc, int slot, int force)
{
	if (!force && FileReadSnap(pc, slot, &gPCSnapshot[slot]) == 0)
		return;
	PCMInit(pc, 0, 0, PCMODEL_Y, 0, PCMODEL_LIGHT);
	PCMGetModel(slot);
	PCMMakeSnapshot(pc, slot);
	PCMUnloadModel();
}

void PCMSnapPic(PC *pc, int slot, int light, int force)
{
	if (!force && FileReadSnap(pc, slot, &gPCSnapPic[slot]) == 0)
		return;
	PCMInit(pc, 0, 0, PCMODEL_Y, 0, light);
	PCMGetModel(slot);
	PCMMakeSnapPic(pc, slot);
	PCMUnloadModel();
}

void FreePCSnapPic(int i)
{
	if (!g_CardFlag) {
		if (gPCSnapPic[i].image.surface)
			free(gPCSnapPic[i].image.surface);
		gPCSnapPic[i].image.surface = 0;
	} else if (gPCSnapPic[i].surface) {
		RELEASE(gPCSnapPic[i].surface);
	}
}

void FreePCSnapshot(int i)
{
	if (!g_CardFlag) {
		if (gPCSnapshot[i].image.surface)
			free(gPCSnapshot[i].image.surface);
		gPCSnapshot[i].image.surface = 0;
	} else if (gPCSnapshot[i].surface) {
		RELEASE(gPCSnapshot[i].surface);
	}
}

void InitPCSnapShot(void)
{
	int i;

	if (g_CardFlag) {
		Card_ExpendUpdateRects();
		Card_ClearBuffers(CARDCLEAR_TARGET, 0, 0, 1, 1, 255, 255, 255, 0);
		Card_CompleteScene_Copy(SCENE_NOVIEW, 0, 0, 1, 1);
		PCMMaskVal = *((u16 *)gCanvas->surface);
	} else if (gRGBBitsType == RGB_555)
		PCMMaskVal = 0x7fff;
	else
		PCMMaskVal = 0xffff;
	for (i = 0; i < MAX_PC; i++) {
		gPCSnapshot[i].image.size.width = 0;
		gPCSnapshot[i].image.size.height = 0;
		gPCSnapshot[i].image.surface = 0;
		gPCSnapshot[i].surface = 0;
		gPCSnapPic[i].image.size.width = 0;
		gPCSnapPic[i].image.size.height = 0;
		gPCSnapPic[i].image.surface = 0;
		gPCSnapPic[i].surface = 0;
	}
}

void PCMCopySnapshot(int from, int to)
{
	int width, height, bytes;

	if (!g_CardFlag) {
		width = gPCSnapPic[from].image.size.width;
		height = gPCSnapPic[from].image.size.height;
		bytes = width * 2 * height;
		gPCSnapshot[to].image.size.width = width;
		gPCSnapshot[to].image.size.height = height;
		if (gPCSnapshot[to].image.surface)
			free(gPCSnapshot[to].image.surface);
		gPCSnapshot[to].image.surface = D6malloc(bytes);
		memcpy(gPCSnapshot[to].image.surface, gPCSnapPic[from].image.surface, bytes);
	} else if (gPCSnapPic[from].surface) {
		width = gPCSnapPic[from].image.size.width;
		height = gPCSnapPic[from].image.size.height;
		if (gPCSnapshot[to].surface)
			RELEASE(gPCSnapshot[to].surface);
		Card_AllocSnap(&gPCSnapshot[to], width, height);
		gPCSnapshot[to].surface->lpVtbl->Blt(gPCSnapshot[to].surface, 0,
		    gPCSnapPic[from].surface, 0, DDBLT_WAIT, 0);
	}
}

void DonePCSnapPic(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		if (gPCSnapPic[i].image.surface)
			free(gPCSnapPic[i].image.surface);
		gPCSnapPic[i].image.surface = 0;
		if (gPCSnapPic[i].surface) {
			RELEASE(gPCSnapPic[i].surface);
		}
	}
}

void DonePCSnapShot(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		if (gPCSnapshot[i].image.surface)
			free(gPCSnapshot[i].image.surface);
		gPCSnapshot[i].image.surface = 0;
		if (gPCSnapshot[i].surface) {
			RELEASE(gPCSnapshot[i].surface);
		}
	}
}
