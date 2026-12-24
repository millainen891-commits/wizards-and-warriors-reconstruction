#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include "graphobj.h"
#include "model.h"
#include "objext.h"
#include "spoke.h"
#include "bsp.h"
#include "bspobj.h"
#include "collide.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "deep6.h"
#include "globals.h"
#include "mpoly.h"
#include "olist.h"
#include "scenload.h"
#include "terrain.h"
#include "trig.h"
#include "winmain.h"
#include "treasure.h"

#define MAX_WORLDITEM (512)
#define MAX_TRLIST (128)
#define MAX_TRITEM (10)

int gWorldItemIdx = 0;
int WorldItemList[MAX_WORLDITEM];

typedef struct TreasureItem {
	i16 first;
	i16 last;
} TreasureItem;

typedef struct TreasureList {
	char name[20];
	TreasureItem items[MAX_TRITEM];
} TreasureList;

TreasureList *gTreasureList[MAX_TRLIST];
TreasureList *trlistbuff;
int gTreasureListN = 0;

extern int Random(int);

void DoneTreasureLists(void)
{
	free(trlistbuff);
}

void LoadTreasureLists(const char *name)
{
	int i;
	FILE *file = fopen(name, "rb");

	if (!file) {
		sprintf(zStr, "DEEP6: Open Error On %s", name);
		D6Err(zStr);
	}
	fseek(file, 0, SEEK_SET);
	fread(&gTreasureListN, sizeof(gTreasureListN), 1, file);
	if (gTreasureListN >= MAX_TRLIST) {
		sprintf(zStr, "DEEP6: MAX TRLISTS EXCEEDED");
		D6Err(zStr);
	}
	trlistbuff = D6malloc((gTreasureListN + 1) * sizeof(TreasureList));
	for (i = 0; i <= gTreasureListN; i++) {
		gTreasureList[i] = &trlistbuff[i];
		if (i > 0) {
			fseek(file, i * sizeof(TreasureList), SEEK_SET);
			fread(gTreasureList[i], sizeof(TreasureList), 1, file);
		}
	}
	fclose(file);
}

int GetTreasureListItem(int *choices, i16 chance1, i16 chance2)
{
	int eligible[MAX_TRITEM], id, first, roll, count;
	long i;

	if (!choices[1])
		choices[1] = choices[0];
	if (!choices[2])
		choices[2] = choices[1];
	if (!choices[0])
		return 0;
	roll = Random(100);
	if (roll < chance1)
		id = choices[0];
	else if (roll < chance1 + chance2)
		id = choices[1];
	else
		id = choices[2];
	count = 0;
	for (i = 0; i < MAX_TRITEM; i++) {
		if (gTreasureList[id]->items[i].first > 0)
			eligible[count++] = i;
	}
	if (!count)
		return 0;
	count = Random(count);
	first = gTreasureList[id]->items[eligible[count]].first;
	count = gTreasureList[id]->items[eligible[count]].last - first;
	if (count > 0)
		first += Random(count + 1);
	return first;
}

void InitWorldItemList(void)
{
	long i;

	for (i = 0; i < MAX_WORLDITEM; i++)
		WorldItemList[i] = -1;
	gWorldItemIdx = 0;
}

void AddWorldItemList(int object)
{
	long i;

	if (Item[gTerrObjData[object]].flags & ITEM_QUEST)
		return;
	if (gTerrObjData[object] == ITEMID_SPIDEREGG && gSpokeNumber == SPOKE_TEMPLE)
		return;
	for (i = 0; i < MAX_WORLDITEM; i++) {
		if (WorldItemList[i] == -1) {
			WorldItemList[i] = object;
			return;
		}
	}
}

void DelWorldItemList(int object)
{
	int i;

	for (i = 0; i < MAX_WORLDITEM; i++) {
		if (WorldItemList[i] == object)
			WorldItemList[i] = -1;
	}
}

extern int InBSPArea(const vec3_t);

void PurgeWorldItemList(int budget)
{
	vec4_t delta;
	int object, i, remove;

	while (budget--) {
		gWorldItemIdx = (gWorldItemIdx + 1) % MAX_WORLDITEM;
		object = WorldItemList[gWorldItemIdx];
		if (object != -1 && gTerrObj[object]) {
			remove = 1;
			if (Item[gTerrObjData[object]].flags & ITEM_QUEST) {
				DelWorldItemList(object);
				remove = 0;
			}
			if (gTerrObjData[object] == ITEMID_SERPENTEYE) {
				DelWorldItemList(object);
				remove = 0;
			}
			for (i = 0; i < MAX_PC && remove; i++) {
				if (gMonster[i].active && (i == gPCaop || !gMonster[i].status)) {
					DeltaVec(delta, gMonster[i].position, gTerrObj[object]->position);
					if (delta[3] < 18432.0f)
						remove = 0;
				}
			}
			if (remove)
				NetMsg_DELTERROBJ(object);
		}
	}
}

int BoxItemInTheWorld(int item, const vec3_t origin, const vec3_t angles, int spread)
{
	int angle, radius, object;
	vec3_t position, rotation;

	if (gMultiPlayer && !gController)
		return -1;
	if (Item[item].model <= 0)
		return -1;
	angle = Random(ANGLE_360) & ANGLE_MASK;
	radius = Random(spread);
	position[0] = origin[0] + radius * gSin[angle];
	position[2] = origin[2] + radius * gCos[angle];
	position[1] = origin[1];
	if (!position[1])
		position[1] = 1;
	rotation[0] = Random(256) - 128;
	if (Random(2))
		rotation[1] = angles[1] + 256.0 + Random(128) - 64.0;
	else
		rotation[1] = angles[1] + 768.0 + Random(128) - 64.0;
	rotation[2] = Random(128) - 64;
	object = CreateItemObject(item, position, rotation, 0);
	RemOList(gTerrObj[object], gTerrObj[object]->position);
	GraphObj_SetCenterRot(gTerrObj[object], rotation, position);
	Terrain_MoveObject(gTerrain, gTerrObj[object], gTerrObj[object]->position);
	AddOList(gTerrObj[object], gTerrObj[object]->position);
	GraphObj_CalcCollBase(gTerrObj[object], gTerrObj[object]->position);
	NetMsg_NEWITEM(object);
	return object;
}

int PutItemInTheWorld(int item, vec3_t origin, float height, int spread, int mode, ItemSlot *payload)
{
	int angle, radius, bsp, lava, object;
	vec3_t base, position, rotation;

	if (gMultiPlayer && !gController)
		return 0;
	if (Item[item].model <= 0)
		return 0;
	angle = Random(ANGLE_360) & ANGLE_MASK;
	radius = Random(spread / 2) + spread / 2;
	lava = 0;
	position[0] = origin[0] + radius * gSin[angle];
	position[2] = origin[2] + radius * gCos[angle];
	position[1] = origin[1] + height;
	bsp = InBSPArea(origin);
	if (bsp != -1) {
		collide_seg2world(gTerrain, origin, position, 0, 1, 256.0f);
		lava = bsp_floatlava(bspListBSP[bsp], position);
	} else {
		VectorCopy(position, base);
		D6_AdjustBase(gTerrain, base, 128.0f);
		if (position[1] < base[1])
			position[1] = base[1];
	}
	rotation[0] = 0;
	rotation[1] = Random(ANGLE_360);
	rotation[2] = 0;
	object = CreateItemObject(item, position, rotation, mode);
	if (item == ITEMID_MAVINSWORD)
		gTerrObj[object]->flags &= ~OBJF_NOPHYSICS;
	if (lava)
		gTerrObj[object]->physFlags |= PHYSF_FLOATING;
	if (payload) {
		gTerrObjExt[object] = ObjExt_Create(object, OEXT_ITEM);
		memcpy(&gTerrObjExt[object]->item, payload, sizeof(*payload));
	}
	NetMsg_NEWITEM(object);
	return object;
}

int DropItemInTheWorld(int type, vec3_t at, int spread, ItemSlot *item)
{
	int id = PutItemInTheWorld(type, at, 256.0f, spread, LOADITEM_PHYSICS, item);

	if (id)
		AddWorldItemList(id);
	return id;
}

void DeleteTerrObject(int object)
{
	GraphObj *graph = gTerrObj[object];

	if (!graph)
		return;
	RemOList(graph, graph->position);
	if (graph->leaf != -1 && graph->area != -1)
		bsp_remove_object(bspListBSP[graph->area], graph);
	if (graph->tileX != -1 && graph->tileY != -1)
		Tile_RemoveObject(gTerrain, graph);
	GraphObj_Free(gTerrObj[object]);
	gTerrObj[object] = 0;
	gTerrObjData[object] = 0;
	if (gTerrObjExt[object]) {
		free(gTerrObjExt[object]);
		gTerrObjExt[object] = 0;
	}
	if (gTargetId == (object | OBJID_ITEM))
		ClearTarget();
	if (gTargetId == (object | OBJID_PROP))
		ClearTarget();
	if (gTargetId == (object | OBJID_ATTACH))
		ClearTarget();
	if (gTargetId == (object | OBJID_SHIPWHEEL))
		ClearTarget();
	DelWorldItemList(object);
}

void NPCGoldToBag(int owner)
{
	vec3_t position;
	int item, gold = gMonster[owner].npc->gold;

	while (gold > 0) {
		if (gold <= 15) {
			item = ITEMID_GOLD;
			gold -= 15;
		} else if (gold <= 25) {
			item = ITEMID_GOLD + 1;
			gold -= 25;
		} else if (gold <= 50) {
			item = ITEMID_GOLD + 2;
			gold -= 50;
		} else if (gold <= 100) {
			item = ITEMID_GOLD + 3;
			gold -= 100;
		} else if (gold <= 250) {
			item = ITEMID_GOLD + 4;
			gold -= 250;
		} else if (gold <= 500) {
			item = ITEMID_GOLD + 5;
			gold -= 500;
		} else if (gold <= 1000) {
			item = ITEMID_GOLD + 6;
			gold -= 1000;
		} else if (gold <= 2500) {
			item = ITEMID_GOLD + 7;
			gold -= 2500;
		} else if (gold <= 5000) {
			item = ITEMID_GOLD + 8;
			gold -= 5000;
		} else {
			item = ITEMID_GOLD + 9;
			gold -= 10000;
		}
		if (gold < 0)
			gold = 0;
		gMonster[owner].npc->gold = gold;
		if (item) {
			VectorCopy(gMonster[owner].position, position);
			position[1] += gMonster[owner].object->model->height;
			DropItemInTheWorld(item, position, 512, 0);
		}
	}
}

void DropArrowAttachments(int owner)
{
	int i;
	GraphObj *parent;

	parent = gMonster[owner].object;
	for (i = 0; i < parent->model->nAttachments; i++) {
		GraphObj *part;
		vec3_t base;
		int obj, bsp;
		if (i >= ATTACH_ARROW_A && i <= ATTACH_ARROW_G) {
			if (parent->attachments[i]) {
				part = parent->attachments[i];
				GraphObj_UnAttachObject(parent, (u8)i);
				obj = AttachToItemObject(part);
				part->rotation[0] = 0;
				part->rotation[2] = 0;
				part->rotation[1] = Random(ANGLE_360);
				GraphObj_UpdateMatrix(part);
				bsp = InBSPArea(gMonster[owner].position);
				if (bsp != -1)
					collide_seg2world(gTerrain, gMonster[owner].position, part->position, 0, 1, 256.0f);
				VectorCopy(part->position, base);
				D6_AdjustBase(gTerrain, base, bsp != -1 ? 1.0 : 128.0);
				if (part->position[1] < base[1])
					part->position[1] = base[1];
				if (bsp != -1 && bsp_floatlava(bspListBSP[bsp], part->position))
					part->physFlags |= 0x10;
				part->flags &= ~OBJF_NOPHYSICS;
				Terrain_MoveObject(gTerrain, part, part->position);
				AddOList(part, part->position);
				GraphObj_CalcCollBase(part, part->position);
				AddWorldItemList(obj);
				NetMsg_DETACHITEM(owner, i, obj);
			}
		}
	}
}

void AddMonTreasure(TreasureRec *source, int owner)
{
	GraphObj *parent;
	vec3_t position;
	int i;

	if (gMultiPlayer && !gController)
		return;
	parent = gMonster[owner].object;
	for (i = 0; i < parent->model->nAttachments; i++) {
		GraphObj *part;
		vec3_t base;
		int obj, bsp;
		if (parent->attachments[i]) {
			part = parent->attachments[i];
			GraphObj_UnAttachObject(parent, (u8)i);
			obj = AttachToItemObject(part);
			part->rotation[0] = 0;
			part->rotation[2] = 0;
			part->rotation[1] = Random(ANGLE_360);
			GraphObj_UpdateMatrix(part);
			bsp = InBSPArea(gMonster[owner].position);
			if (bsp != -1)
				collide_seg2world(gTerrain, gMonster[owner].position, part->position, 0, 1, 256.0f);
			VectorCopy(part->position, base);
			D6_AdjustBase(gTerrain, base, bsp != -1 ? 1.0 : 128.0);
			if (part->position[1] < base[1])
				part->position[1] = base[1];
			if (bsp != -1 && bsp_floatlava(bspListBSP[bsp], part->position))
				part->physFlags |= PHYSF_FLOATING;
			part->flags &= ~OBJF_NOPHYSICS;
			Terrain_MoveObject(gTerrain, part, part->position);
			AddOList(part, part->position);
			GraphObj_CalcCollBase(part, part->position);
			AddWorldItemList(obj);
			NetMsg_DETACHITEM(owner, i, obj);
		}
	}
	VectorCopy(gMonster[owner].position, position);
	position[1] += gMonster[owner].object->model->height;
	if (gMonster[owner].npcId) {
		NPCGoldToBag(owner);
		for (i = 0; i < MAX_NPCITEM; i++) {
			if (gMonster[owner].npc->inventory[i] > 0) {
				DropItemInTheWorld(gMonster[owner].npc->inventory[i], position, 512, 0);
				gMonster[owner].npc->inventory[i] = 0;
				gMonster[owner].npc->itemValues[i] = 0;
			}
		}
	} else {
		for (i = 0; i < MAX_MONITEM; i++) {
			if (gMonster[owner].inventory[i] > 0) {
				DropItemInTheWorld(gMonster[owner].inventory[i], position, 512, 0);
				gMonster[owner].inventory[i] = 0;
			}
		}
	}
	ResetMonsterWeapon(owner);
}

void DropMonReqItems(int owner)
{
	vec3_t position;
	int i, item;

	if (gMultiPlayer && !gController)
		return;
	VectorCopy(gMonster[owner].position, position);
	position[1] += gMonster[owner].object->model->height;
	if (gMonster[owner].npcId) {
		for (i = 0; i < MAX_NPCITEM; i++) {
			item = gMonster[owner].npc->inventory[i];
			if (item > 0 && (Item[item].flags & ITEM_QUEST)) {
				DropItemInTheWorld(item, position, 512, 0);
				gMonster[owner].npc->inventory[i] = 0;
				gMonster[owner].npc->itemValues[i] = 0;
			}
		}
	} else {
		for (i = 0; i < MAX_MONITEM; i++) {
			item = gMonster[owner].inventory[i];
			if (item > 0 && (Item[item].flags & ITEM_QUEST)) {
				DropItemInTheWorld(item, position, 512, 0);
				gMonster[owner].inventory[i] = 0;
			}
		}
	}
}
