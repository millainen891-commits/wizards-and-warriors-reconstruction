#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <io.h>
#include <stdlib.h>
#include "graphobj.h"
#include "netmsg.h"
#include "spoke.h"
#include "aset.h"
#include "asets.h"
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "deep6.h"
#include "entity.h"
#include "fountain.h"
#include "genenc.h"
#include "globals.h"
#include "jentry.h"
#include "jhpmap.h"
#include "levelmap.h"
#include "msgreq.h"
#include "olist.h"
#include "pccreate.h"
#include "pcmodel.h"
#include "pctalk.h"
#include "rotobj.h"
#include "scenload.h"
#include "screen.h"
#include "terrain.h"
#include "townyard.h"
#include "traps.h"
#include "treasure.h"
#include "wclock.h"
#include "winmain.h"
#include "worldobj.h"
#include "segwrite.h"

SegHeaderRec SegHeader;
extern int npcMsgRSPNUM[129];

SavegameHeaderRec SavegameHeader;
extern void PropEFX_ActivateEmitter(short, int);

ArchiveHeaderRec ArchiveHeader;
char *townshopDataFileName[SHOPFILE_NUMOF] = {
	"D6SMIT00.DAT", "D6SMIT01.DAT", "D6SMIT02.DAT",
	"D6MAGE00.DAT", "D6MAGE01.DAT", "D6MAGE02.DAT",
	"D6PAWN00.DAT", "D6PAWN01.DAT", "D6PAWN02.DAT",
	"D6DOJO00.DAT", "D6DOJO01.DAT", "D6DOJO02.DAT",
	"D6YARD00.DAT", "D6YARD01.DAT", "D6YARD02.DAT",
	"D6TMPL00.DAT", "D6TMPL01.DAT", "D6TMPL02.DAT",
	"D6HALL00.DAT", "D6HALL01.DAT", "D6HALL02.DAT",
	"D6TVRN00.DAT", "D6TVRN01.DAT", "D6TVRN02.DAT"
};

extern QEvent qEvent[128];
extern i16 qNext[128];

extern int gHoldTriggerMon[32];
extern float gHoldTriggerRad[32];
extern PCMount gPCMount[];

void SegWrite_SwObjData(FILE *file)
{
	int i, j, index;
	i16 any, state, limit;
	u8 hidden[4];

	SegHeader.switchOffset = ftell(file);
	SegHeader.switchCount = 0;
	for (i = 1; i <= gNumSwitches; i++) {
		index = gOBJTag[GetObjNum(tSwitch[i]->object)] & OBJID_INDEX;
		if (!gTerrObj[index])
			continue;
		any = 0;
		memset(hidden, 0, sizeof(hidden));
		limit = gTerrObj[index]->model->parts->nGroups;
		if (limit > 4)
			limit = 4;
		for (j = 1; j < limit; j++) {
			hidden[j] = gTerrObj[index]->visibility[j];
			if (hidden[j])
				any = 1;
		}
		state = gTerrObj[index]->frame;
		if (any || state) {
			SegHeader.switchCount++;
			fwrite(&tSwitch[i]->object, sizeof(tSwitch[i]->object), 1, file);
			fwrite(&any, sizeof(any), 1, file);
			fwrite(&state, sizeof(state), 1, file);
			fwrite(hidden, sizeof(hidden), 1, file);
		}
	}
}

void SegRead_SwObjData(FILE *file)
{
	int i, j, index;
	u32 id;
	u8 hidden[4];
	i16 state, any;

	fseek(file, SegHeader.switchOffset, 0);
	for (i = 0; i < SegHeader.switchCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&any, sizeof(any), 1, file);
		fread(&state, sizeof(state), 1, file);
		fread(hidden, sizeof(hidden), 1, file);
		index = gOBJTag[GetObjNum(id)] & OBJID_INDEX;
		if (gTerrObj[index]) {
			if (any)
				for (j = 1; j < 4; j++)
					if (hidden[j])
						GraphObj_HidePolys(
						    gTerrObj[index], j, 1);
			gTerrObj[index]->frame = state;
		}
	}
}

void SegWrite_TrObjData(FILE *file)
{
	int i, index, changed;
	i16 state;

	SegHeader.trapOffset = ftell(file);
	SegHeader.trapCount = 0;
	for (i = 0; i < gTrapsN; i++) {
		index = gOBJTag[GetObjNum(gTrap[i]->object)] & OBJID_INDEX;
		if (!gTerrObj[index])
			continue;
		state = gTerrObj[index]->frame;
		changed = 0;
		if (!gTerrObj[index]->visibility[1])
			changed = 1;
		if (state || changed) {
			SegHeader.trapCount++;
			fwrite(&gTrap[i]->object, sizeof(gTrap[i]->object), 1, file);
			fwrite(&state, sizeof(state), 1, file);
			fwrite(&changed, sizeof(changed), 1, file);
		}
	}
}

void SegRead_TrObjData(FILE *file)
{
	u32 tag, id;
	i16 state;
	int i, index, changed;

	fseek(file, SegHeader.trapOffset, 0);
	for (i = 0; i < SegHeader.trapCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&state, sizeof(state), 1, file);
		fread(&changed, sizeof(changed), 1, file);
		tag = gOBJTag[GetObjNum(id)];
		index = tag & 0xffff;
		if (gTerrObj[index]) {
			gTerrObj[index]->frame = state;
			if (changed)
				GraphObj_HidePolys(gTerrObj[index], 1, 0);
		}
	}
}

void SegWrite_EntData(FILE *file, int bsp, int entity, float position, int nav, int state)
{
	SegHeader.entityCount++;
	fwrite(&bsp, sizeof(bsp), 1, file);
	fwrite(&entity, sizeof(entity), 1, file);
	fwrite(&position, sizeof(position), 1, file);
	fwrite(&nav, sizeof(nav), 1, file);
	fwrite(&state, sizeof(state), 1, file);
}

void SegRead_BSPEntityData(FILE *file)
{
	int i, bsp, entity;
	float position;
	int nav, state;
	float current;

	fseek(file, SegHeader.entityOffset, SEEK_SET);
	for (i = 0; i < SegHeader.entityCount; i++) {
		fread(&bsp, sizeof(bsp), 1, file);
		fread(&entity, sizeof(entity), 1, file);
		fread(&position, sizeof(position), 1, file);
		fread(&nav, sizeof(nav), 1, file);
		fread(&state, sizeof(state), 1, file);
		if (bspListBSP[bsp]) {
			MoveEntity(bspListBSP[bsp], entity, position, 1, 3, &current);
			if (nav > 0) {
				switch (state) {
				case 0: bspListBSP[bsp]->navpnts[nav].flags &= ~NAV_BLOCKED; break;
				case 1: bspListBSP[bsp]->navpnts[nav].flags |= NAV_BLOCKED; break;
				}
			}
		}
	}
}

void SegWrite_ObjectData(FILE *file)
{
	int i, data, state, extended;
	u8 kind, flag;

	SegHeader.objectOffset = ftell(file);
	SegHeader.objectCount = 0;
	fwrite(&gTerrObjN, sizeof(gTerrObjN), 1, file);
	fwrite(&gFirstTerrObject, sizeof(gFirstTerrObject), 1, file);
	fwrite(&gBspObjNext, sizeof(gBspObjNext), 1, file);
	fwrite(gBspObjFirst, sizeof(gBspObjFirst), 1, file);
	fwrite(gOBJTag, sizeof(gOBJTag), 1, file);
	for (i = gFirstTerrObject; i < gTerrObjN; i++) {
		if (!gTerrObj[i])
			continue;
		SegHeader.objectCount++;
		fwrite(&i, sizeof(i), 1, file);
		data = gTerrObjData[i];
		fwrite(&data, sizeof(data), 1, file);
		if (gTerrObj[i]->objID & OBJID_ITEM)
			kind = 'I';
		else if (gTerrObj[i]->objID & OBJID_PROP)
			kind = 'P';
		fwrite(&kind, sizeof(kind), 1, file);
		fwrite(gTerrObj[i]->position, sizeof(gTerrObj[i]->position), 1, file);
		fwrite(gTerrObj[i]->rotation, sizeof(gTerrObj[i]->rotation), 1, file);
		state = gTerrObj[i]->frame;
		fwrite(&state, sizeof(state), 1, file);
		flag = gTerrObj[i]->visible;
		fwrite(&flag, sizeof(flag), 1, file);
		extended = gTerrObjExt[i] != 0;
		fwrite(&extended, sizeof(extended), 1, file);
		if (extended)
			fwrite(gTerrObjExt[i], sizeof(ObjExt), 1, file);
	}
}

void SegRead_ObjectData(FILE *file)
{
	int i, count, data, state, extended, first;
	float position[3], orientation[3];
	u8 flag, kind;
	ObjExt ext;

	fseek(file, SegHeader.objectOffset, SEEK_SET);
	fread(&gTerrObjN, sizeof(gTerrObjN), 1, file);
	fread(&first, sizeof(first), 1, file);
	fread(&gBspObjNext, sizeof(gBspObjNext), 1, file);
	fread(gBspObjFirst, sizeof(gBspObjFirst), 1, file);
	fread(gOBJTag, sizeof(gOBJTag), 1, file);
	if (first != gFirstTerrObject)
		D6Debug("DEEP6: FIRSTOBJECT != GFIRSTTERROBJECT", 1);
	for (count = 0; count < SegHeader.objectCount; count++) {
		fread(&i, sizeof(i), 1, file);
		fread(&data, sizeof(data), 1, file);
		fread(&kind, sizeof(kind), 1, file);
		fread(position, sizeof(position), 1, file);
		fread(orientation, sizeof(orientation), 1, file);
		fread(&state, sizeof(state), 1, file);
		fread(&flag, sizeof(flag), 1, file);
		fread(&extended, sizeof(extended), 1, file);
		switch (kind) {
		case 'I':
			LoadItemObject(i, data, position, orientation, 0);
			gTerrObj[i]->visible = flag;
			break;
		case 'P':
			if (LoadPropObject(i, data, position, orientation, 0)) {
				sprintf(zStr, "DEEP6: LoadPropObject() ERR NDX=%d BASE=%5.2f %5.2f %5.2f",
				    i, position[0], position[1], position[2]);
				D6Err(zStr);
			}
			gTerrObj[i]->frame = state;
			gTerrObj[i]->visible = flag;
			if (gTerrObjData[i] == PROP_MYSTICFIRE && !flag && gTerrObj[i]->emitter != -1)
				PropEFX_ActivateEmitter(gTerrObj[i]->emitter, 0);
			break;
		}
		if (extended) {
			fread(&ext, sizeof(ext), 1, file);
			gTerrObjExt[i] = ObjExt_Create(i, ext.type);
			memcpy(gTerrObjExt[i], &ext, sizeof(ext));
		}
	}
}

void SegWrite_NPCData(FILE *file)
{
	NPC *npc;
	int i, size, j;

	SegHeader.npcOffset = ftell(file);
	SegHeader.npcCount = 0;
	fwrite(&numActiveNpc, sizeof(numActiveNpc), 1, file);
	fwrite(ActiveNpc, sizeof(ActiveNpc), 1, file);
	for (i = 0; i < numActiveNpc; i++) {
		SegHeader.npcCount++;
		fwrite(&i, sizeof(i), 1, file);
		npc = gMonster[ActiveNpc[i]].npc;
		fwrite(&npc->actor, sizeof(npc->actor), 1, file);
		fwrite(&npc->npcId, sizeof(npc->npcId), 1, file);
		fwrite(&npc->gold, sizeof(npc->gold), 1, file);
		fwrite(npc->inventory, sizeof(npc->inventory), 1, file);
		fwrite(npc->itemValues, sizeof(npc->itemValues), 1, file);
		fwrite(npc->wanted, sizeof(npc->wanted), 1, file);
		fwrite(&npc->npcState, sizeof(npc->npcState), 1, file);
		fwrite(&npc->enemy, sizeof(npc->enemy), 1, file);
		fwrite(&npc->tradeFlag, sizeof(npc->tradeFlag), 1, file);
		fwrite(npc->flag, sizeof(npc->flag), 1, file);
		fwrite(npc->link, sizeof(npc->link), 1, file);
		fwrite(&npc->aloneTime, sizeof(npc->aloneTime), 1, file);
		fwrite(npc->leaving, sizeof(npc->leaving), 1, file);
		fwrite(npc->timer, sizeof(npc->timer), 1, file);
		fwrite(&npc->encRange, sizeof(npc->encRange), 1, file);
		fwrite(&npc->byeRange, sizeof(npc->byeRange), 1, file);
		fwrite(&npc->seconds, sizeof(npc->seconds), 1, file);
		fwrite(npc->onact, sizeof(npc->onact), 1, file);
		fwrite(&npc->unk_0120, sizeof(npc->unk_0120), 1, file);
		fwrite(npc->unk_0124, sizeof(npc->unk_0124), 1, file);
		fwrite(&npc->npcActQN, sizeof(npc->npcActQN), 1, file);
		for (j = 0; j < npc->npcActQN; j++) {
			fwrite(&npc->npcActQ[j].pc, sizeof(npc->npcActQ[j].pc), 1, file);
			fwrite(&npc->npcActQ[j].type, sizeof(npc->npcActQ[j].type), 1, file);
			fwrite(&npc->npcActQ[j].codex, sizeof(npc->npcActQ[j].codex), 1, file);
			fwrite(&npc->npcActQ[j].value, sizeof(npc->npcActQ[j].value), 1, file);
			fwrite(&npc->npcActQ[j].key, sizeof(npc->npcActQ[j].key), 1, file);
			if (npc->npcActQ[j].str) {
				if (npc->npcActQ[j].type != ACT_TALK)
					D6Debug("Warning! NON-ACT_TALK npcActQ.str pointer!", 1);
				size = strlen(npc->npcActQ[j].str) + 1;
				fwrite(&size, sizeof(size), 1, file);
				fwrite(npc->npcActQ[j].str, size, 1, file);
			} else {
				size = 0;
				fwrite(&size, sizeof(size), 1, file);
			}
		}
		fwrite(&npc->npcLocQN, sizeof(npc->npcLocQN), 1, file);
		fwrite(npc->npcLocQ, sizeof(npc->npcLocQ), 1, file);
	}
}

void SegRead_NPCData(FILE *file)
{
	NPC *npc;
	int i, j;
	int slot, size, actor, id;

	fseek(file, SegHeader.npcOffset, SEEK_SET);
	fread(&numActiveNpc, sizeof(numActiveNpc), 1, file);
	fread(ActiveNpc, sizeof(ActiveNpc), 1, file);
	for (i = 0; i < SegHeader.npcCount; i++) {
		fread(&slot, sizeof(slot), 1, file);
		fread(&actor, sizeof(actor), 1, file);
		fread(&id, sizeof(id), 1, file);
		if (gMonster[actor].npcId != id)
			D6Debug("DEEP6: SEGREAD:NPC MONSTER != NPC!", 1);
		NpcInitNPC(actor, slot);
		npc = gMonster[actor].npc;
		fread(&npc->gold, sizeof(npc->gold), 1, file);
		fread(npc->inventory, sizeof(npc->inventory), 1, file);
		fread(npc->itemValues, sizeof(npc->itemValues), 1, file);
		fread(npc->wanted, sizeof(npc->wanted), 1, file);
		fread(&npc->npcState, sizeof(npc->npcState), 1, file);
		fread(&npc->enemy, sizeof(npc->enemy), 1, file);
		fread(&npc->tradeFlag, sizeof(npc->tradeFlag), 1, file);
		fread(npc->flag, sizeof(npc->flag), 1, file);
		fread(npc->link, sizeof(npc->link), 1, file);
		fread(&npc->aloneTime, sizeof(npc->aloneTime), 1, file);
		fread(npc->leaving, sizeof(npc->leaving), 1, file);
		fread(npc->timer, sizeof(npc->timer), 1, file);
		fread(&npc->encRange, sizeof(npc->encRange), 1, file);
		fread(&npc->byeRange, sizeof(npc->byeRange), 1, file);
		fread(&npc->seconds, sizeof(npc->seconds), 1, file);
		fread(npc->onact, sizeof(npc->onact), 1, file);
		fread(&npc->unk_0120, sizeof(npc->unk_0120), 1, file);
		fread(npc->unk_0124, sizeof(npc->unk_0124), 1, file);
		fread(&npc->npcActQN, sizeof(npc->npcActQN), 1, file);
		for (j = 0; j < npc->npcActQN; j++) {
			fread(&npc->npcActQ[j].pc, sizeof(npc->npcActQ[j].pc), 1, file);
			fread(&npc->npcActQ[j].type, sizeof(npc->npcActQ[j].type), 1, file);
			fread(&npc->npcActQ[j].codex, sizeof(npc->npcActQ[j].codex), 1, file);
			fread(&npc->npcActQ[j].value, sizeof(npc->npcActQ[j].value), 1, file);
			fread(&npc->npcActQ[j].key, sizeof(npc->npcActQ[j].key), 1, file);
			npc->npcActQ[j].str = 0;
			fread(&size, sizeof(size), 1, file);
			if (size > 0) {
				npc->npcActQ[j].str = D6malloc(size);
				fread(npc->npcActQ[j].str, size, 1, file);
			}
		}
		fread(&npc->npcLocQN, sizeof(npc->npcLocQN), 1, file);
		fread(npc->npcLocQ, sizeof(npc->npcLocQ), 1, file);
	}
}

void SegWrite_NPCMSGQueue(FILE *file)
{
	int n, i;

	SegHeader.messageOffset = ftell(file);
	fwrite(&gMsgMDRID, sizeof(gMsgMDRID), 1, file);
	fwrite(gMsgID, sizeof(gMsgID), 1, file);
	fwrite(gMsgIDNPC, sizeof(gMsgIDNPC), 1, file);
	fwrite(&npcMsgIDX, sizeof(npcMsgIDX), 1, file);
	for (i = 0; i < npcMsgIDX; i++) {
		n = strlen(npcMsg[i]) + 2;
		fwrite(&n, sizeof(n), 1, file);
		fwrite(npcMsg[i], n, 1, file);
		fwrite(npcMsgNPCIDX, sizeof(npcMsgNPCIDX), 1, file);
		fwrite(npcMsgNPCMDR, sizeof(npcMsgNPCMDR), 1, file);
		fwrite(npcMsgPCNUM, sizeof(npcMsgPCNUM), 1, file);
		fwrite(npcMsgNPCQA, sizeof(npcMsgNPCQA), 1, file);
		fwrite(npcMsgMSGNUM, sizeof(npcMsgMSGNUM), 1, file);
		fwrite(npcMsgRSPNUM, sizeof(npcMsgRSPNUM), 1, file);
		fwrite(npcMsgMSGID, sizeof(npcMsgMSGID), 1, file);
	}
}

void SegRead_NPCMSGQueue(FILE *file)
{
	int n, i;

	fseek(file, SegHeader.messageOffset, SEEK_SET);
	fread(&gMsgMDRID, sizeof(gMsgMDRID), 1, file);
	fread(gMsgID, sizeof(gMsgID), 1, file);
	fread(gMsgIDNPC, sizeof(gMsgIDNPC), 1, file);
	fread(&npcMsgIDX, sizeof(npcMsgIDX), 1, file);
	for (i = 0; i < npcMsgIDX; i++) {
		fread(&n, sizeof(n), 1, file);
		npcMsg[i] = D6malloc(n);
		fread(npcMsg[i], n, 1, file);
		fread(npcMsgNPCIDX, sizeof(npcMsgNPCIDX), 1, file);
		fread(npcMsgNPCMDR, sizeof(npcMsgNPCMDR), 1, file);
		fread(npcMsgPCNUM, sizeof(npcMsgPCNUM), 1, file);
		fread(npcMsgNPCQA, sizeof(npcMsgNPCQA), 1, file);
		fread(npcMsgMSGNUM, sizeof(npcMsgMSGNUM), 1, file);
		fread(npcMsgRSPNUM, sizeof(npcMsgRSPNUM), 1, file);
		fread(npcMsgMSGID, sizeof(npcMsgMSGID), 1, file);
	}
}

void SegWrite_MonsterData(FILE *file)
{
	int i, j, flag, state, rotated;
	i16 attachments[ATTACH_NUMOF];
	u8 hasExt[ATTACH_NUMOF];
	NetMan netMan;
	ObjExt *extension[ATTACH_NUMOF];
	GraphObj *object, *child;

	SegHeader.monsterOffset = ftell(file);
	SegHeader.monsterCount = 0;
	fwrite(&gHoldTriggerNDX, sizeof(gHoldTriggerNDX), 1, file);
	fwrite(gHoldTriggerMon, sizeof(gHoldTriggerMon), 1, file);
	fwrite(gHoldTriggerRad, sizeof(gHoldTriggerRad), 1, file);
	fwrite(&gCreaturesN, sizeof(gCreaturesN), 1, file);
	for (i = MAX_PC; i < gCreaturesN; i++) {
		if (!gMonster[i].active)
			continue;
		memset(attachments, 0, sizeof(attachments));
		memset(hasExt, 0, sizeof(hasExt));
		object = gMonster[i].object;
		for (j = 0; j < object->model->nAttachments; j++) {
			child = object->attachments[j];
			if (!child)
				continue;
			attachments[j] = child->objID & OBJID_INDEX;
			hasExt[j] = 0;
			extension[j] = 0;
			if (child->ext) {
				hasExt[j] = 1;
				extension[j] = child->ext;
			}
		}
		state = object->shadow;
		SegHeader.monsterCount++;
		fwrite(&i, sizeof(i), 1, file);
		fwrite(&gMonster[i].monsterId, sizeof(gMonster[i].monsterId), 1, file);
		fwrite(&gMonster[i].form, sizeof(gMonster[i].form), 1, file);
		fwrite(gMonster[i].position, sizeof(gMonster[i].position), 1, file);
		fwrite(gMonster[i].rotation, sizeof(gMonster[i].rotation), 1, file);
		fwrite(attachments, sizeof(attachments), 1, file);
		fwrite(hasExt, sizeof(hasExt), 1, file);
		for (j = 0; j < ATTACH_NUMOF; j++)
			if (hasExt[j])
				fwrite(extension[j], sizeof(ObjExt), 1, file);
		fwrite(&state, sizeof(state), 1, file);
		fwrite(gMonster[i].equipment, sizeof(gMonster[i].equipment), 1, file);
		fwrite(&gMonster[i].quiver, sizeof(gMonster[i].quiver), 1, file);
		fwrite(&gMonster[i].flags, sizeof(gMonster[i].flags), 1, file);
		flag = gMonster[i].object->visible;
		fwrite(&flag, sizeof(flag), 1, file);
		fwrite(gMonster[i].inventory, sizeof(gMonster[i].inventory), 1, file);
		fwrite(gMonster[i].goal, sizeof(gMonster[i].goal), 1, file);
		LoadManToNetMan(&netMan, i);
		fwrite(&netMan, sizeof(netMan), 1, file);
		fwrite(gMonster[i].velocity, sizeof(gMonster[i].velocity), 1, file);
		fwrite(&gMonster[i].height, sizeof(gMonster[i].height), 1, file);
		fwrite(&gMonster[i].distance, sizeof(gMonster[i].distance), 1, file);
		fwrite(&gMonster[i].faceTarget, sizeof(gMonster[i].faceTarget), 1, file);
		fwrite(&gMonster[i].inCombat, sizeof(gMonster[i].inCombat), 1, file);
		fwrite(&gMonster[i].target, sizeof(gMonster[i].target), 1, file);
		fwrite(&gMonster[i].selectedSpell, sizeof(gMonster[i].selectedSpell), 1, file);
		fwrite(&gMonster[i].selectedItem, sizeof(gMonster[i].selectedItem), 1, file);
		fwrite(&gMonster[i].regrowItem, sizeof(gMonster[i].regrowItem), 1, file);
		fwrite(&gMonster[i].participants, sizeof(gMonster[i].participants), 1, file);
		fwrite(&gMonster[i].mount, sizeof(gMonster[i].mount), 1, file);
		fwrite(&gMonster[i].mountSlot, sizeof(gMonster[i].mountSlot), 1, file);
		if (gMonster[i].mountSlot != -1)
			fwrite(&gPCMount[gMonster[i].mountSlot], sizeof(PCMount), 1, file);
		fwrite(&gMonster[i].motion, sizeof(gMonster[i].motion), 1, file);
		fwrite(&gMonster[i].object->physFlags, sizeof(gMonster[i].object->physFlags), 1, file);
		fwrite(&gMonster[i].object->velocity, sizeof(gMonster[i].object->velocity), 1, file);
		fwrite(gMonster[i].impulse, sizeof(gMonster[i].impulse), 1, file);
		fwrite(&gMonster[i].impulseSpeed, sizeof(gMonster[i].impulseSpeed), 1, file);
		fwrite(gMonster[i].offset, sizeof(gMonster[i].offset), 1, file);
		fwrite(&gMonster[i].unk_0294, sizeof(gMonster[i].unk_0294), 1, file);
		rotated = gMonster[i].object->rot != 0;
		fwrite(&rotated, sizeof(rotated), 1, file);
		if (rotated)
			RObj_Write(gMonster[i].object->rot, file);
	}
}

void SegRead_SetMonAttachments(int index, const i16 *items)
{
	Monster *mon = &gMonster[index];
	MonRec *def = gMonster[index].definition;
	long item, slot, hair, helmet;
	GraphObj *child;

	helmet = 0;
	hair = 2;
	mon->equipment[EQUIP_PRIMARY] = 1;
	mon->equipment[EQUIP_SECONDARY] = -1;
	mon->equipment[EQUIP_ALTERNATE] = -1;
	mon->equipment[EQUIP_ALTERNATE2] = -1;
	mon->quiver = -1;
	mon->shield = 0;
	if (def && (def->flags & MONREC_WARSHIP)) {
		LoadShipWheelAttachObject(140, mon->object, ATTACH_HELMET, index);
		return;
	}
	for (slot = 0; slot < ATTACH_NUMOF; slot++) {
		item = items[slot];
		if (!item)
			continue;
		LoadAttachItemObject(Item[item].model, index, slot, item);
		if (slot >= ATTACH_ARROW_A && slot <= ATTACH_ARROW_G) {
			child = gMonster[index].object->attachments[slot];
			if (child)
				GraphObj_SetOrigin(child, 0);
		}
		if (Item[item].type == ITEMTYPE_ARMOR) {
			if (Item[item].subtype == ARMORTYPE_HELM && (Item[item].flags & ITEM_ATTACH) && slot == ATTACH_HELMET) {
				mon->object->helmData = GetHelmData(mon->definition->model, Item[item].helmType);
				helmet = 1;
				if (mon->object->helmData) {
					hair = mon->object->helmData->hair;
					mon->object->helmData->hair = ATTACH_HELMET;
				}
			}
		} else if (Item[item].type == ITEMTYPE_SHIELD && slot == ATTACH_SHIELD) {
			mon->shield += Item[item].armor;
		}
	}
	if (def->flags & MONREC_EYES)
		TwiddleEyes(mon->object, EYES_OPEN);
	if (!(def->flags & MONREC_HAIR) && !(def->flags & MONREC_SHORTHAIR))
		return;
	if (def->clan == CLAN_GOURK || def->clan == CLAN_WHISKAH || def->clan == CLAN_RATLING) {
		if (helmet) {
			TwiddleHair(mon->object, HAIR_NONE);
			TwiddleHair(mon->object, hair);
		} else {
			TwiddleHair(mon->object, HAIR_LONG);
			if (def->clan == CLAN_GOURK)
				GraphObj_HidePolys(mon->object, HAIR_LONG2, 1);
		}
	} else if (def->overlays[2])
		TwiddleHair(mon->object, HAIR_COVERED);
	else if (helmet)
		TwiddleHair(mon->object, (def->flags & MONREC_SHORTHAIR) ? HAIR_COVERED : hair);
	else
		TwiddleHair(mon->object, (def->flags & MONREC_SHORTHAIR) ? HAIR_SHORT : HAIR_LONG);
}

void SegRead_MonsterData(FILE *file)
{
	long j;
	int record, i, flag, state, rotated;
	i16 attachments[ATTACH_NUMOF];
	u8 hasExt[ATTACH_NUMOF];
	NetMan netMan;
	ObjExt ext;
	GraphObj *child;

	fseek(file, SegHeader.monsterOffset, SEEK_SET);
	fread(&gHoldTriggerNDX, sizeof(gHoldTriggerNDX), 1, file);
	fread(gHoldTriggerMon, sizeof(gHoldTriggerMon), 1, file);
	fread(gHoldTriggerRad, sizeof(gHoldTriggerRad), 1, file);
	fread(&gCreaturesN, sizeof(gCreaturesN), 1, file);
	for (j = MAX_PC; j < gCreaturesN; j++) {
		memset(&gMonster[j], 0, sizeof(gMonster[j]));
		gMonster[j].active = 0;
		gMonster[j].object = 0;
	}
	for (record = 0; record < SegHeader.monsterCount; record++) {
		fread(&i, sizeof(i), 1, file);
		fread(&gMonster[i].monsterId, sizeof(gMonster[i].monsterId), 1, file);
		gMonster[i].definition = MonRec_Load(gMonster[i].monsterId);
		fread(&gMonster[i].form, sizeof(gMonster[i].form), 1, file);
		LoadMonsterGFX(i, MyMONModel(i));
		fread(gMonster[i].position, sizeof(gMonster[i].position), 1, file);
		fread(gMonster[i].rotation, sizeof(gMonster[i].rotation), 1, file);
		InitMONSToMonster(i, gMonster[i].position, gMonster[i].rotation, gMonster[i].monsterId);
		fread(attachments, sizeof(attachments), 1, file);
		SegRead_SetMonAttachments(i, attachments);
		fread(hasExt, sizeof(hasExt), 1, file);
		for (j = 0; j < ATTACH_NUMOF; j++) {
			if (!hasExt[j])
				continue;
			fread(&ext, sizeof(ext), 1, file);
			if (!gMonster[i].object->attachments[j]) {
				LoadAttachItemObject(Item[attachments[j]].model, i, j, attachments[j]);
				child = gMonster[i].object->attachments[j];
				if (child && j >= ATTACH_ARROW_A && j <= ATTACH_ARROW_G)
					GraphObj_SetOrigin(child, 0);
			}
			child = gMonster[i].object->attachments[j];
			if (child) {
				child->ext = ObjExt_Create(0, ext.type);
				memcpy(child->ext, &ext, sizeof(ext));
			}
		}
		fread(&state, sizeof(state), 1, file);
		fread(gMonster[i].equipment, sizeof(gMonster[i].equipment), 1, file);
		fread(&gMonster[i].quiver, sizeof(gMonster[i].quiver), 1, file);
		fread(&gMonster[i].flags, sizeof(gMonster[i].flags), 1, file);
		fread(&flag, sizeof(flag), 1, file);
		fread(gMonster[i].inventory, sizeof(gMonster[i].inventory), 1, file);
		fread(gMonster[i].goal, sizeof(gMonster[i].goal), 1, file);
		fread(&netMan, sizeof(netMan), 1, file);
		LoadNetManToMan(i, &netMan);
		fread(gMonster[i].velocity, sizeof(gMonster[i].velocity), 1, file);
		fread(&gMonster[i].height, sizeof(gMonster[i].height), 1, file);
		fread(&gMonster[i].distance, sizeof(gMonster[i].distance), 1, file);
		fread(&gMonster[i].faceTarget, sizeof(gMonster[i].faceTarget), 1, file);
		fread(&gMonster[i].inCombat, sizeof(gMonster[i].inCombat), 1, file);
		fread(&gMonster[i].target, sizeof(gMonster[i].target), 1, file);
		fread(&gMonster[i].selectedSpell, sizeof(gMonster[i].selectedSpell), 1, file);
		fread(&gMonster[i].selectedItem, sizeof(gMonster[i].selectedItem), 1, file);
		fread(&gMonster[i].regrowItem, sizeof(gMonster[i].regrowItem), 1, file);
		fread(&gMonster[i].participants, sizeof(gMonster[i].participants), 1, file);
		fread(&gMonster[i].mount, sizeof(gMonster[i].mount), 1, file);
		fread(&gMonster[i].mountSlot, sizeof(gMonster[i].mountSlot), 1, file);
		if (gMonster[i].mountSlot != -1)
			fread(&gPCMount[gMonster[i].mountSlot], sizeof(PCMount), 1, file);
		fread(&gMonster[i].motion, sizeof(gMonster[i].motion), 1, file);
		fread(&gMonster[i].object->physFlags, sizeof(gMonster[i].object->physFlags), 1, file);
		fread(&gMonster[i].object->velocity, sizeof(gMonster[i].object->velocity), 1, file);
		fread(gMonster[i].impulse, sizeof(gMonster[i].impulse), 1, file);
		fread(&gMonster[i].impulseSpeed, sizeof(gMonster[i].impulseSpeed), 1, file);
		fread(gMonster[i].offset, sizeof(gMonster[i].offset), 1, file);
		fread(&gMonster[i].unk_0294, sizeof(gMonster[i].unk_0294), 1, file);
		gMonster[i].object->visible = flag;
		if (!(gMonster[i].flags & MONF_VANISHED)) {
			AddOList(gMonster[i].object, gMonster[i].position);
			GraphObj_CalcCollBase(gMonster[i].object, gMonster[i].position);
		}
		GraphObj_SetTL(gMonster[i].object, gMonster[i].fadeLevel);
		if (state == SHADOW_NONE)
			gMonster[i].object->shadow = SHADOW_NONE;
		fread(&rotated, sizeof(rotated), 1, file);
		if (rotated) {
			if (!gMonster[i].object->rot) {
				sprintf(zStr, "W&W: SegRead Error ROTOBJ M:%d NOT VALID", i);
				D6Err(zStr);
			}
			RObj_Read(gMonster[i].object->rot, file);
		}
	}
}

void SegWrite_EventData(FILE *file)
{
	int i, event, trigger, next;

	SegHeader.triggerOffset = ftell(file);
	SegHeader.triggerCount = 0;
	fwrite(&gTriggerN, sizeof(gTriggerN), 1, file);
	for (i = 1; i <= gTriggerN; i++) {
		SegHeader.triggerCount++;
		fwrite(&i, sizeof(i), 1, file);
		fwrite(&Trigger[i]->stateIndex, sizeof(Trigger[i]->stateIndex), 1, file);
		fwrite(&Trigger[i]->enabled, sizeof(Trigger[i]->enabled), 1, file);
		fwrite(&Trigger[i]->lastState, sizeof(Trigger[i]->lastState), 1, file);
		fwrite(&Trigger[i]->once, sizeof(Trigger[i]->once), 1, file);
		fwrite(Trigger[i]->operands, sizeof(Trigger[i]->operands), 1, file);
	}
	SegHeader.boundOffset = ftell(file);
	SegHeader.boundCount = 0;
	fwrite(&gBoundAreaN, sizeof(gBoundAreaN), 1, file);
	for (i = 1; i <= gBoundAreaN; i++) {
		SegHeader.boundCount++;
		fwrite(&i, sizeof(i), 1, file);
		fwrite(&BoundArea[i]->stateIndex, sizeof(BoundArea[i]->stateIndex), 1, file);
		fwrite(&BoundArea[i]->enabled, sizeof(BoundArea[i]->enabled), 1, file);
		fwrite(&BoundArea[i]->occupants, sizeof(BoundArea[i]->occupants), 1, file);
		fwrite(&BoundArea[i]->once, sizeof(BoundArea[i]->once), 1, file);
	}
	SegHeader.specialOffset = ftell(file);
	SegHeader.specialCount = 0;
	fwrite(&gSpecialsN, sizeof(gSpecialsN), 1, file);
	for (i = 1; i <= gSpecialsN; i++) {
		SegHeader.specialCount++;
		fwrite(&i, sizeof(i), 1, file);
		fwrite(&Special[i]->stateIndex, sizeof(Special[i]->stateIndex), 1, file);
		fwrite(&Special[i]->enabled, sizeof(Special[i]->enabled), 1, file);
		fwrite(&Special[i]->lastState, sizeof(Special[i]->lastState), 1, file);
		fwrite(&Special[i]->once, sizeof(Special[i]->once), 1, file);
	}
	SegHeader.switchStateOffset = ftell(file);
	SegHeader.switchStateCount = 0;
	fwrite(&gNumSwitches, sizeof(gNumSwitches), 1, file);
	for (i = 1; i <= gNumSwitches; i++) {
		SegHeader.switchStateCount++;
		fwrite(&i, sizeof(i), 1, file);
		fwrite(&tSwitch[i]->stateIndex, sizeof(tSwitch[i]->stateIndex), 1, file);
		fwrite(&tSwitch[i]->enabled, sizeof(tSwitch[i]->enabled), 1, file);
		fwrite(&tSwitch[i]->state, sizeof(tSwitch[i]->state), 1, file);
		fwrite(&tSwitch[i]->once, sizeof(tSwitch[i]->once), 1, file);
		fwrite(&tSwitch[i]->unlocked, sizeof(tSwitch[i]->unlocked), 1, file);
	}
	SegHeader.trapStateOffset = ftell(file);
	SegHeader.trapStateCount = 0;
	fwrite(&gTrapsN, sizeof(gTrapsN), 1, file);
	for (i = 0; i < gTrapsN; i++) {
		SegHeader.trapStateCount++;
		fwrite(&i, sizeof(i), 1, file);
		fwrite(&gTrap[i]->kinds, sizeof(gTrap[i]->kinds), 1, file);
		fwrite(&gTrap[i]->kind, sizeof(gTrap[i]->kind), 1, file);
		fwrite(&gTrap[i]->active, sizeof(gTrap[i]->active), 1, file);
		fwrite(&gTrap[i]->inspected, sizeof(gTrap[i]->inspected), 1, file);
		fwrite(&gTrap[i]->attempts, sizeof(gTrap[i]->attempts), 1, file);
		fwrite(gTrap[i]->result, sizeof(gTrap[i]->result), 1, file);
	}
	SegHeader.eventOffset = ftell(file);
	SegHeader.eventCount = 1;
	fwrite(&gSpokeNumber, sizeof(gSpokeNumber), 1, file);
	fwrite(WOccupied[gSpokeNumber], sizeof(WOccupied[gSpokeNumber]), 1, file);
	fwrite(&gWorldItemIdx, sizeof(gWorldItemIdx), 1, file);
	fwrite(WorldItemList, sizeof(WorldItemList), 1, file);
	fwrite(&gGenEncIdx, sizeof(gGenEncIdx), 1, file);
	fwrite(gGenEncSlot, sizeof(gGenEncSlot), 1, file);
	fwrite(&gFaunaIdx, sizeof(gFaunaIdx), 1, file);
	fwrite(gFaunaSlot, sizeof(gFaunaSlot), 1, file);
	fwrite(&gConjureIdx, sizeof(gConjureIdx), 1, file);
	fwrite(gConjureSlot, sizeof(gConjureSlot), 1, file);
	fwrite(gConjureTime, sizeof(gConjureTime), 1, file);
	fwrite(gConjureTurn, sizeof(gConjureTurn), 1, file);
	fwrite(&qEventHead, sizeof(qEventHead), 1, file);
	fwrite(&qEventTail, sizeof(qEventTail), 1, file);
	fwrite(qPrev, sizeof(qPrev), 1, file);
	fwrite(qNext, sizeof(qNext), 1, file);
	for (event = qEventHead; event != -1; event = next) {
		next = qNext[event];
		trigger = -1;
		for (i = 1; i < gTriggerN + 1 && trigger == -1; i++)
			if (qEvent[event].edata == Trigger[i]->operands)
				trigger = i;
		if (trigger == -1)
			D6Debug("DEEP6: QEVENT.EDATA Invalid TRIGGER.DATA Pointer", 1);
		fwrite(&event, sizeof(event), 1, file);
		fwrite(&qEvent[event], sizeof(qEvent[event]), 1, file);
		fwrite(&trigger, sizeof(trigger), 1, file);
	}
}

void SegRead_EventData(FILE *file)
{
	int i, id, count, event, trigger, next;

	fseek(file, SegHeader.triggerOffset, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	if (count != gTriggerN)
		D6Debug("DEEP6: SEGREAD GTRIGGERN != NUMRECS", 1);
	if (count != SegHeader.triggerCount)
		D6Debug("DEEP6: SEGREAD TRIGRECS != NUMRECS", 1);
	for (i = 0; i < SegHeader.triggerCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&Trigger[id]->stateIndex, sizeof(Trigger[id]->stateIndex), 1, file);
		fread(&Trigger[id]->enabled, sizeof(Trigger[id]->enabled), 1, file);
		fread(&Trigger[id]->lastState, sizeof(Trigger[id]->lastState), 1, file);
		fread(&Trigger[id]->once, sizeof(Trigger[id]->once), 1, file);
		fread(Trigger[id]->operands, sizeof(Trigger[id]->operands), 1, file);
	}
	if (gSpokeNumber == SPOKE_SHRINE) {
		Trigger[97]->enabled = 1;
		Trigger[97]->once = 0;
	}
	fseek(file, SegHeader.boundOffset, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	if (count != gBoundAreaN)
		D6Debug("DEEP6: SEGREAD GBOUNDAREAN != NUMRECS", 1);
	if (count != SegHeader.boundCount)
		D6Debug("DEEP6: SEGREAD BOUNDRECS != NUMRECS", 1);
	for (i = 0; i < SegHeader.boundCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&BoundArea[id]->stateIndex, sizeof(BoundArea[id]->stateIndex), 1, file);
		fread(&BoundArea[id]->enabled, sizeof(BoundArea[id]->enabled), 1, file);
		fread(&BoundArea[id]->occupants, sizeof(BoundArea[id]->occupants), 1, file);
		fread(&BoundArea[id]->once, sizeof(BoundArea[id]->once), 1, file);
	}
	if (gSpokeNumber == SPOKE_PYRAMID && (WState[12][73] == 1 || WState[12][80] == 1)) {
		Trigger[89]->enabled = 0;
		BoundArea[52]->enabled = 0;
	}
	fseek(file, SegHeader.specialOffset, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	if (count != gSpecialsN)
		D6Debug("DEEP6: SEGREAD GSPECIALSN != NUMRECS", 1);
	if (count != SegHeader.specialCount)
		D6Debug("DEEP6: SEGREAD SPECRECS != NUMRECS", 1);
	for (i = 0; i < SegHeader.specialCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&Special[id]->stateIndex, sizeof(Special[id]->stateIndex), 1, file);
		fread(&Special[id]->enabled, sizeof(Special[id]->enabled), 1, file);
		fread(&Special[id]->lastState, sizeof(Special[id]->lastState), 1, file);
		fread(&Special[id]->once, sizeof(Special[id]->once), 1, file);
	}
	fseek(file, SegHeader.switchStateOffset, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	if (count != gNumSwitches)
		D6Debug("DEEP6: SEGREAD GNUMSWITCHES != NUMRECS", 1);
	if (count != SegHeader.switchStateCount)
		D6Debug("DEEP6: SEGREAD SWITCHRECS != NUMRECS", 1);
	for (i = 0; i < SegHeader.switchStateCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&tSwitch[id]->stateIndex, sizeof(tSwitch[id]->stateIndex), 1, file);
		fread(&tSwitch[id]->enabled, sizeof(tSwitch[id]->enabled), 1, file);
		fread(&tSwitch[id]->state, sizeof(tSwitch[id]->state), 1, file);
		fread(&tSwitch[id]->once, sizeof(tSwitch[id]->once), 1, file);
		fread(&tSwitch[id]->unlocked, sizeof(tSwitch[id]->unlocked), 1, file);
	}
	fseek(file, SegHeader.trapStateOffset, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	if (count != gTrapsN)
		D6Debug("DEEP6: SEGREAD GTRAPSN != NUMRECS", 1);
	if (count != SegHeader.trapStateCount)
		D6Debug("DEEP6: SEGREAD TRAPRECS != NUMRECS", 1);
	for (i = 0; i < SegHeader.trapStateCount; i++) {
		fread(&id, sizeof(id), 1, file);
		fread(&gTrap[id]->kinds, sizeof(gTrap[id]->kinds), 1, file);
		fread(&gTrap[id]->kind, sizeof(gTrap[id]->kind), 1, file);
		fread(&gTrap[id]->active, sizeof(gTrap[id]->active), 1, file);
		fread(&gTrap[id]->inspected, sizeof(gTrap[id]->inspected), 1, file);
		fread(&gTrap[id]->attempts, sizeof(gTrap[id]->attempts), 1, file);
		fread(gTrap[id]->result, sizeof(gTrap[id]->result), 1, file);
	}
	fseek(file, SegHeader.eventOffset, SEEK_SET);
	fread(&count, sizeof(count), 1, file);
	if (count != gSpokeNumber)
		D6Debug("DEEP6: SEGREAD GSPOKENUMBER != NUMRECS", 1);
	fread(WOccupied[gSpokeNumber], sizeof(WOccupied[gSpokeNumber]), 1, file);
	fread(&gWorldItemIdx, sizeof(gWorldItemIdx), 1, file);
	fread(WorldItemList, sizeof(WorldItemList), 1, file);
	fread(&gGenEncIdx, sizeof(gGenEncIdx), 1, file);
	fread(gGenEncSlot, sizeof(gGenEncSlot), 1, file);
	fread(&gFaunaIdx, sizeof(gFaunaIdx), 1, file);
	fread(gFaunaSlot, sizeof(gFaunaSlot), 1, file);
	fread(&gConjureIdx, sizeof(gConjureIdx), 1, file);
	fread(gConjureSlot, sizeof(gConjureSlot), 1, file);
	fread(gConjureTime, sizeof(gConjureTime), 1, file);
	fread(gConjureTurn, sizeof(gConjureTurn), 1, file);
	fread(&qEventHead, sizeof(qEventHead), 1, file);
	fread(&qEventTail, sizeof(qEventTail), 1, file);
	fread(qPrev, sizeof(qPrev), 1, file);
	fread(qNext, sizeof(qNext), 1, file);
	for (i = qEventHead; i != -1; i = next) {
		next = qNext[i];
		fread(&event, sizeof(event), 1, file);
		if (event != i) {
			sprintf(zStr, "DEEP6: qEVENT newN:%d != n:%d", event, i);
			D6Debug(zStr, 1);
			i = event;
		}
		fread(&qEvent[i], sizeof(qEvent[i]), 1, file);
		fread(&trigger, sizeof(trigger), 1, file);
		if (trigger == -1)
			D6Err("DEEP6: QEVENT EDATA.EVENTNUM == -1");
		qEvent[i].edata = Trigger[trigger]->operands;
	}
}

void SegWrite_SegHead(FILE *file)
{
	fseek(file, 0, SEEK_SET);
	fwrite(&SegHeader, sizeof(SegHeader), 1, file);
}

void SegRead_SegHead(FILE *file)
{
	fseek(file, 0, SEEK_SET);
	fread(&SegHeader, sizeof(SegHeader), 1, file);
}

void Init_SegHead(void)
{
	memset(&SegHeader, 0, sizeof(SegHeader));
}

void SegWrite_Segment(const char *name)
{
	FILE *file = fopen(name, "wb");

	if (!file) {
		D6Debug("DEEP6: Create Error On %s", 1);
		return;
	}
	Init_SegHead();
	SegWrite_SegHead(file);
	SegWrite_ObjectData(file);
	SegWrite_MonsterData(file);
	SegWrite_NPCData(file);
	SegWrite_NPCMSGQueue(file);
	SegWrite_BSPEntityData(file);
	SegWrite_SwObjData(file);
	SegWrite_TrObjData(file);
	SegWrite_EventData(file);
	SegWrite_SegHead(file);
	fclose(file);
}

int SegRead_Segment(const char *name)
{
	int i;
	FILE *file = fopen(name, "rb");

	if (!file)
		return -1;
	SegRead_SegHead(file);
	SegRead_ObjectData(file);
	SegRead_MonsterData(file);
	SegRead_NPCData(file);
	SegRead_NPCMSGQueue(file);
	SegRead_BSPEntityData(file);
	SegRead_SwObjData(file);
	SegRead_TrObjData(file);
	SegRead_EventData(file);
	fclose(file);
	if (!gRetainMonsterRamping) {
		for (i = 0; i < gCreaturesN; i++) {
			if (gMonster[i].active && (gMonster[i].mode == MODE_WAIT || gMonster[i].nextMode == MODE_WAIT)) {
				gMonster[i].action = gMonster[i].nextMode = gMonster[i].mode = MODE_READY;
				gMonster[i].animation = Anim_Ready(i, ASET_COMBATREADY);
				gMonster[i].sequence = gMonster[i].animation;
				gMonster[i].timer = 0;
				IntrMonsterAnimSet(i, gMonster[i].animation, -1, -1, -1);
			}
		}
	}
	return 0;
}

void SegWrite_WriteWorldViewPicture(Canvas *canvas, int x, int y,
	int width, unsigned height, FILE *file)
{
	u8 *row;

	if (g_CardFlag)
		Card_BackBufferToCanvas_Area(x, y, x + width, y + height);
	row = canvas->surface + y * canvas->pitch + x * sizeof(u16);
	width *= sizeof(u16);
	while (height--) {
		fwrite(row, width, 1, file);
		row += canvas->pitch;
	}
}

void SegWrite_ReadWorldViewPicture(void *dst, u32 width, u32 height,
	FILE *file)
{
	fread(dst, 2 * width * height, 1, file);
}

int SegWrite_ReadSaveGameIHDI(char *name, SaveSlot *slot)
{
	FILE *file;
	int count, i;

	if (access(name, 0) != 0)
		return 0;
	file = fopen(name, "rb");
	if (!file) {
		sprintf(zStr, spokestr[69], name);
		D6Warn(zStr);
		return 0;
	}
	fread(&SavegameHeader, sizeof(SavegameHeader), 1, file);
	if (SavegameHeader.version != SAVEGAME_VERSION) {
		D6Warn(spokestr[70]);
		fclose(file);
		return 0;
	}
	fseek(file, SavegameHeader.previewOffset, SEEK_SET);
	fread(slot->description, sizeof(slot->description), 1, file);
	fread(slot->date, sizeof(slot->date), 1, file);
	fread(&count, sizeof(count), 1, file);
	for (i = 0; i < MAX_PC; i++) {
		slot->party[i].occupied = 0;
		if (i < count) {
			slot->party[i].occupied = 1;
			fread(slot->party[i].name, sizeof(slot->party[i].name), 1, file);
			fread(slot->party[i].role, sizeof(slot->party[i].role), 1, file);
		}
	}
	fread(slot->picture, sizeof(slot->picture), 1, file);
	fclose(file);
	return 1;
}

void WriteFountainTimers(FILE *file)
{
	int count = 0, i;

	while (gFountain[count].object != -1)
		count++;
	fwrite(&count, sizeof(count), 1, file);
	for (i = 0; gFountain[i].object != -1; i++)
		fwrite(gFountain[i].wait, sizeof(gFountain[i].wait), 1,
		    file);
}

void ReadFountainTimers(FILE *file)
{
	int expected = 0, count, i;

	for (i = 0; gFountain[i].object != -1; i++)
		expected++;
	fread(&count, sizeof(count), 1, file);
	if (count != expected)
		D6Err("DEEP6: Error - FOUNTAIN COUNT MISMATCH");
	for (i = 0; i < count; i++)
		fread(gFountain[i].wait, sizeof(gFountain[i].wait), 1,
		    file);
}

int SaveArchive(const char *filename)
{
	long n, i, remaining, j;
	void *segbuff = malloc(SEGBUFF_SIZE);
	char name[80];
	FILE *archive, *from;

	if (!segbuff) {
		D6Err("DEEP6: SEGBUFF MALLOC ERROR");
		return -1;
	}
	archive = fopen(filename, "wb");
	if (!archive) {
		sprintf(zStr, spokestr[71], filename);
		D6Warn(zStr);
		free(segbuff);
		return -1;
	}
	memset(&ArchiveHeader, 0, sizeof(ArchiveHeader));
	ArchiveHeader.version = SAVEGAME_VERSION;
	ArchiveHeader.warship = gPartyWarshipFlag;
	ArchiveHeader.uniqueBits = gGMUniqueBits;
	fwrite(&ArchiveHeader, sizeof(ArchiveHeader), 1, archive);
	ArchiveHeader.worldOffset = ftell(archive);
	ArchiveHeader.worldSize = 0;
	strcpy(name, "D6WORLD.DAT");
	if (access(name, 0))
		LoadWorldGameData();
	if (access(name, 0))
		D6Err("DEEP6: ERROR - Unable To ARCHIVE WORLD GAME DATA");
	else {
		from = fopen(name, "rb");
		if (!from) {
			sprintf(zStr, "DEEP6: Open Error On %s", name);
			D6Err(zStr);
		} else {
			fseek(from, 0, SEEK_END);
			ArchiveHeader.worldSize = remaining = ftell(from);
			fseek(from, 0, SEEK_SET);
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, from);
				fwrite(segbuff, n, 1, archive);
			}
			fclose(from);
		}
	}
	for (i = 0; i < MAX_SEGMENT; i++) {
		ArchiveHeader.segmentUsed[i] = 0;
		sprintf(name, "D6SEG%02d.GAM", i);
		if (access(name, 0) == 0) {
			from = fopen(name, "rb");
			if (!from) {
				sprintf(zStr, "DEEP6: Open Error On Segment File %s", name);
				D6Err(zStr);
			} else {
				ArchiveHeader.segmentUsed[i] = 1;
				ArchiveHeader.segmentOffset[i] = ftell(archive);
				fseek(from, 0, SEEK_END);
				ArchiveHeader.segmentSize[i] = remaining = ftell(from);
				fseek(from, 0, SEEK_SET);
				while (remaining > 0) {
					if (remaining > SEGBUFF_SIZE)
						n = SEGBUFF_SIZE;
					else
						n = remaining;
					remaining -= n;
					fread(segbuff, n, 1, from);
					fwrite(segbuff, n, 1, archive);
				}
				fclose(from);
			}
		}
	}
	for (j = 0; j < MAX_ROSTER; j++) {
		ArchiveHeader.journalUsed[j] = 0;
		sprintf(name, "JOURNAL.%03d", j);
		if (access(name, 0) == 0) {
			from = fopen(name, "rb");
			if (!from) {
				sprintf(zStr, "DEEP6: Open Error On Journal %s", name);
				D6Err(zStr);
			} else {
				ArchiveHeader.journalUsed[j] = 1;
				ArchiveHeader.journalOffset[j] = ftell(archive);
				fseek(from, 0, SEEK_END);
				ArchiveHeader.journalSize[j] = remaining = ftell(from);
				fseek(from, 0, SEEK_SET);
				while (remaining > 0) {
					if (remaining > SEGBUFF_SIZE)
						n = SEGBUFF_SIZE;
					else
						n = remaining;
					remaining -= n;
					fread(segbuff, n, 1, from);
					fwrite(segbuff, n, 1, archive);
				}
				fclose(from);
			}
		}
	}
	ArchiveHeader.mapOffset = ftell(archive);
	jhpMap_WriteAllFogMasks(archive);
	jhpMap_WriteAllMarkers(archive);
	ArchiveHeader.rosterOffset = ftell(archive);
	ArchiveHeader.rosterSize = 0;
	strcpy(name, "ROSTER.DAT");
	if (!access(name, 0)) {
		from = fopen(name, "rb");
		if (!from) {
			sprintf(zStr, "DEEP6: Open Error On ROSTER.DAT");
			D6Err(zStr);
		} else {
			fseek(from, 0, SEEK_END);
			ArchiveHeader.rosterSize = remaining = ftell(from);
			fseek(from, 0, SEEK_SET);
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, from);
				fwrite(segbuff, n, 1, archive);
			}
			fclose(from);
		}
	}
	for (i = 0; i < SHOPFILE_NUMOF; i++) {
		ArchiveHeader.shopUsed[i] = 0;
		strcpy(name, townshopDataFileName[i]);
		if (access(name, 0) == 0) {
			from = fopen(name, "rb");
			if (!from) {
				sprintf(zStr, "DEEP6: Open Error On File %s", name);
				D6Err(zStr);
			} else {
				ArchiveHeader.shopUsed[i] = 1;
				ArchiveHeader.shopOffset[i] = ftell(archive);
				fseek(from, 0, SEEK_END);
				ArchiveHeader.shopSize[i] = remaining = ftell(from);
				fseek(from, 0, SEEK_SET);
				while (remaining > 0) {
					if (remaining > SEGBUFF_SIZE)
						n = SEGBUFF_SIZE;
					else
						n = remaining;
					remaining -= n;
					fread(segbuff, n, 1, from);
					fwrite(segbuff, n, 1, archive);
				}
				fclose(from);
			}
		}
	}
	free(segbuff);
	fseek(archive, 0, SEEK_SET);
	fwrite(&ArchiveHeader, sizeof(ArchiveHeader), 1, archive);
	fclose(archive);
	return 0;
}

int RestoreArchive(const char *filename)
{
	long i, remaining, n;
	char name[80];
	FILE *archive, *to;
	void *segbuff = malloc(SEGBUFF_SIZE);

	if (!segbuff) {
		D6Err("DEEP6: SEGBUFF MALLOC ERROR");
		return -1;
	}
	archive = fopen(filename, "rb");
	if (!archive) {
		sprintf(zStr, spokestr[72], filename);
		D6Warn(zStr);
		free(segbuff);
		return -1;
	}
	fread(&ArchiveHeader, sizeof(ArchiveHeader), 1, archive);
	if (ArchiveHeader.version != SAVEGAME_VERSION) {
		D6Warn(spokestr[70]);
		fclose(archive);
		free(segbuff);
		return -1;
	}
	ResetAdventures(0);
	gPartyWarshipFlag = ArchiveHeader.warship;
	gGMUniqueBits = ArchiveHeader.uniqueBits;
	strcpy(name, "D6WORLD.DAT");
	to = fopen(name, "wb");
	if (!to) {
		sprintf(zStr, "DEEP6: Create Error On File %s", name);
		D6Err(zStr);
	} else {
		fseek(archive, ArchiveHeader.worldOffset, SEEK_SET);
		remaining = ArchiveHeader.worldSize;
		while (remaining > 0) {
			if (remaining > SEGBUFF_SIZE)
				n = SEGBUFF_SIZE;
			else
				n = remaining;
			remaining -= n;
			fread(segbuff, n, 1, archive);
			fwrite(segbuff, n, 1, to);
		}
		fclose(to);
	}
	for (i = 0; i < MAX_SEGMENT; i++) {
		if (!ArchiveHeader.segmentUsed[i])
			continue;
		sprintf(name, "D6SEG%02d.GAM", i);
		to = fopen(name, "wb");
		if (!to) {
			sprintf(zStr, "DEEP6: Create Error On File %s", name);
			D6Err(zStr);
		} else {
			fseek(archive, ArchiveHeader.segmentOffset[i], SEEK_SET);
			remaining = ArchiveHeader.segmentSize[i];
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, archive);
				fwrite(segbuff, n, 1, to);
			}
			fclose(to);
		}
	}
	for (i = 0; i < MAX_ROSTER; i++) {
		if (!ArchiveHeader.journalUsed[i])
			continue;
		fseek(archive, ArchiveHeader.journalOffset[i], SEEK_SET);
		sprintf(name, "JOURNAL.%03d", i);
		to = fopen(name, "wb");
		if (!to) {
			sprintf(zStr, "DEEP6: Create Error On File %s", name);
			D6Err(zStr);
		} else {
			remaining = ArchiveHeader.journalSize[i];
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, archive);
				fwrite(segbuff, n, 1, to);
			}
			fclose(to);
		}
	}
	fseek(archive, ArchiveHeader.mapOffset, SEEK_SET);
	jhpMap_ReadAllFogMasks(archive);
	jhpMap_ReadAllMarkers(archive);
	strcpy(name, "ROSTER.DAT");
	to = fopen(name, "wb");
	if (!to) {
		sprintf(zStr, "DEEP6: Create Error On File %s", name);
		D6Err(zStr);
	} else {
		fseek(archive, ArchiveHeader.rosterOffset, SEEK_SET);
		remaining = ArchiveHeader.rosterSize;
		while (remaining > 0) {
			if (remaining > SEGBUFF_SIZE)
				n = SEGBUFF_SIZE;
			else
				n = remaining;
			remaining -= n;
			fread(segbuff, n, 1, archive);
			fwrite(segbuff, n, 1, to);
		}
		fclose(to);
	}
	for (i = 0; i < SHOPFILE_NUMOF; i++) {
		if (!ArchiveHeader.shopUsed[i])
			continue;
		fseek(archive, ArchiveHeader.shopOffset[i], SEEK_SET);
		strcpy(name, townshopDataFileName[i]);
		to = fopen(name, "wb");
		if (!to) {
			sprintf(zStr, "DEEP6: Create Error On File %s", name);
			D6Err(zStr);
		} else {
			remaining = ArchiveHeader.shopSize[i];
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, archive);
				fwrite(segbuff, n, 1, to);
			}
			fclose(to);
		}
	}
	free(segbuff);
	fclose(archive);
	return 0;
}

int SaveCurrentGame(char *name, char *description, char *date)
{
	int i;
	NetMan netMan;
	i16 attachments[ATTACH_NUMOF];
	void *segbuff;
	char segment[80], path[80];
	FILE *from, *file;
	ObjExt *ext[ATTACH_NUMOF];
	long n, slot, remaining;

	if (gMultiPlayer)
		return -1;
	if (!(segbuff = malloc(SEGBUFF_SIZE))) {
		D6Debug("DEEP6: SEGBUFF MALLOC ERROR", 1);
		return -1;
	}
	if (!(file = fopen(name, "wb"))) {
		sprintf(zStr, spokestr[71], name);
		D6Warn(zStr);
		free(segbuff);
		return -1;
	}
	Levelmap_Free(g_pLevelmap);
	g_pLevelmap = 0;
	jhpMap_Destroy(g_pJHPMap);
	g_pJHPMap = 0;
	FlushPCJournals();
	sprintf(segment, "D6SEG%02d.GAM", gSpokeNumber);
	SegWrite_Segment(segment);
	SaveWorldGameData();
	memset(&SavegameHeader, 0, sizeof(SavegameHeader));
	SavegameHeader.version = SAVEGAME_VERSION;
	SavegameHeader.warship = gPartyWarshipFlag;
	SavegameHeader.uniqueBits = gGMUniqueBits;
	fwrite(&SavegameHeader, sizeof(SavegameHeader), 1, file);
	SavegameHeader.previewOffset = ftell(file);
	fwrite(description, 80, 1, file);
	fwrite(date, 64, 1, file);
	fwrite(&gPartyN, sizeof(gPartyN), 1, file);
	for (i = 0; i < gPartyN; i++) {
		strcpy(zStr, pc[gPartyI[i]].name);
		fwrite(zStr, 16, 1, file);
		strcpy(zStr, statusstr[pc[gPartyI[i]].status]);
		fwrite(zStr, 16, 1, file);
	}
	SegWrite_WriteWorldViewPicture(gCanvas, SMALLVIEW_X, SMALLVIEW_Y, SAVEPIC_W, SAVEPIC_H, file);
	strcpy(path, "D6ARCHIV.DAT");
	SavegameHeader.innOffset = ftell(file);
	SavegameHeader.innSize = 0;
	if (access(path, 0))
		D6Err("DEEP6: ERROR - Unable To OPEN ARCHIVE WORLD GAME DATA");
	else {
		if (!(from = fopen(path, "rb"))) {
			sprintf(zStr, "DEEP6: Open Error On %s", path);
			D6Err(zStr);
		} else {
			fseek(from, 0, SEEK_END);
			SavegameHeader.innSize = remaining = ftell(from);
			fseek(from, 0, SEEK_SET);
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, from);
				fwrite(segbuff, n, 1, file);
			}
			fclose(from);
		}
	}
	strcpy(path, "SAVEARCH.$$$");
	SaveArchive(path);
	SavegameHeader.archiveOffset = ftell(file);
	SavegameHeader.archiveSize = 0;
	if (access(path, 0))
		D6Err("DEEP6: ERROR - Unable To CREATE ARCHIVE WORLD GAME DATA");
	else {
		if (!(from = fopen(path, "rb"))) {
			sprintf(zStr, "DEEP6: Open Error On %s", path);
			D6Err(zStr);
		} else {
			fseek(from, 0, SEEK_END);
			SavegameHeader.archiveSize = remaining = ftell(from);
			fseek(from, 0, SEEK_SET);
			while (remaining > 0) {
				if (remaining > SEGBUFF_SIZE)
					n = SEGBUFF_SIZE;
				else
					n = remaining;
				remaining -= n;
				fread(segbuff, n, 1, from);
				fwrite(segbuff, n, 1, file);
			}
			fclose(from);
		}
		unlink(path);
	}
	SavegameHeader.gameOffset = ftell(file);
	fwrite(&gSpokeNumber, sizeof(gSpokeNumber), 1, file);
	fwrite(&gPartyN, sizeof(gPartyN), 1, file);
	fwrite(gPartyI, sizeof(gPartyI), 1, file);
	fwrite(gPartyS, sizeof(gPartyS), 1, file);
	fwrite(gPartyU, sizeof(gPartyU), 1, file);
	fwrite(gPartyF, sizeof(gPartyF), 1, file);
	fwrite(gBannerLeader, sizeof(gBannerLeader), 1, file);
	fwrite(gPCCombatID, sizeof(gPCCombatID), 1, file);
	fwrite(gPCNextOrder, sizeof(gPCNextOrder), 1, file);
	fwrite(gPCReadyMode, sizeof(gPCReadyMode), 1, file);
	fwrite(gPCReadyData, sizeof(gPCReadyData), 1, file);
	fwrite(gPCReadyTarg, sizeof(gPCReadyTarg), 1, file);
	fwrite(gPCLatchProp, sizeof(gPCLatchProp), 1, file);
	fwrite(gPCExpAcc, sizeof(gPCExpAcc), 1, file);
	fwrite(PCFollow, sizeof(PCFollow), 1, file);
	fwrite(&gPCidx, sizeof(gPCidx), 1, file);
	fwrite(&gPCaop, sizeof(gPCaop), 1, file);
	fwrite(&gCamMan, sizeof(gCamMan), 1, file);
	fwrite(PCCamRotation, sizeof(PCCamRotation), 1, file);
	fwrite(&gPCCamFlag, sizeof(gPCCamFlag), 1, file);
	fwrite(gBallGlow, sizeof(gBallGlow), 1, file);
	fwrite(gBallGlowON, sizeof(gBallGlowON), 1, file);
	fwrite(gPCTorchLight, sizeof(gPCTorchLight), 1, file);
	fwrite(gPCTorchBrite, sizeof(gPCTorchBrite), 1, file);
	fwrite(gPCSpellLight, sizeof(gPCSpellLight), 1, file);
	fwrite(gPCSpellBrite, sizeof(gPCSpellBrite), 1, file);
	fwrite(gPCSpiritEye, sizeof(gPCSpiritEye), 1, file);
	fwrite(gPCInspectBits, sizeof(gPCInspectBits), 1, file);
	fwrite(gPCInspectTrap, sizeof(gPCInspectTrap), 1, file);
	fwrite(&gWorldClockTime, sizeof(gWorldClockTime), 1, file);
	fwrite(&gNpcStopTime, sizeof(gNpcStopTime), 1, file);
	fwrite(gNpcStatus, sizeof(gNpcStatus), 1, file);
	fwrite(gNpcMBits, sizeof(gNpcMBits), 1, file);
	fwrite(WState, sizeof(WState), 1, file);
	fwrite(gPortalFlag, sizeof(gPortalFlag), 1, file);
	fwrite(gPortalBase, sizeof(gPortalBase), 1, file);
	fwrite(gPortalHRet, sizeof(gPortalHRet), 1, file);
	fwrite(gPortalHome, sizeof(gPortalHome), 1, file);
	WriteFountainTimers(file);
	for (slot = 0; slot < MAX_PC; slot++) {
		SavegameHeader.pcUsed[slot] = 0;
		if (gMonster[slot].active) {
			int flag, rotated;
			u8 hasExt[ATTACH_NUMOF];
			long j;
			GraphObj *child, *object;
			SavegameHeader.pcUsed[slot] = 1;
			SavegameHeader.pcOffset[slot] = ftell(file);
			fwrite(&pc[slot], sizeof(pc[slot]), 1, file);
			memset(attachments, 0, sizeof(attachments));
			memset(hasExt, 0, sizeof(hasExt));
			object = gMonster[slot].object;
			for (j = 0; j < object->model->nAttachments; j++) {
				child = object->attachments[j];
				if (child) {
					attachments[j] = child->objID & OBJID_INDEX;
					hasExt[j] = 0;
					ext[j] = 0;
					if (child->ext) {
						hasExt[j] = 1;
						ext[j] = child->ext;
					}
				}
			}
			fwrite(attachments, sizeof(attachments), 1, file);
			fwrite(hasExt, sizeof(hasExt), 1, file);
			for (i = 0; i < ATTACH_NUMOF; i++)
				if (hasExt[i])
					fwrite(ext[i], sizeof(*ext[i]), 1, file);
			fwrite(gMonster[slot].position, sizeof(gMonster[slot].position), 1, file);
			fwrite(gMonster[slot].rotation, sizeof(gMonster[slot].rotation), 1, file);
			fwrite(&gMonster[slot].flags, sizeof(gMonster[slot].flags), 1, file);
			flag = gMonster[slot].object->visible;
			fwrite(&flag, sizeof(flag), 1, file);
			fwrite(gMonster[slot].goal, sizeof(gMonster[slot].goal), 1, file);
			fwrite(gPCSpellMemory[slot], sizeof(gPCSpellMemory[slot]), 1, file);
			fwrite(&gPCVampireBoon[slot], sizeof(gPCVampireBoon[slot]), 1, file);
			fwrite(&gPCSpecOpMode[slot], sizeof(gPCSpecOpMode[slot]), 1, file);
			LoadManToNetMan(&netMan, slot);
			fwrite(&netMan, sizeof(netMan), 1, file);
			fwrite(gMonster[slot].velocity, sizeof(gMonster[slot].velocity), 1, file);
			fwrite(&gMonster[slot].height, sizeof(gMonster[slot].height), 1, file);
			fwrite(&gMonster[slot].distance, sizeof(gMonster[slot].distance), 1, file);
			fwrite(&gMonster[slot].faceTarget, sizeof(gMonster[slot].faceTarget), 1, file);
			fwrite(&gMonster[slot].inCombat, sizeof(gMonster[slot].inCombat), 1, file);
			fwrite(&gMonster[slot].target, sizeof(gMonster[slot].target), 1, file);
			fwrite(&gMonster[slot].selectedSpell, sizeof(gMonster[slot].selectedSpell), 1, file);
			fwrite(&gMonster[slot].selectedItem, sizeof(gMonster[slot].selectedItem), 1, file);
			fwrite(&gMonster[slot].regrowItem, sizeof(gMonster[slot].regrowItem), 1, file);
			fwrite(&gMonster[slot].participants, sizeof(gMonster[slot].participants), 1, file);
			fwrite(&gMonster[slot].mount, sizeof(gMonster[slot].mount), 1, file);
			fwrite(&gMonster[slot].mountSlot, sizeof(gMonster[slot].mountSlot), 1, file);
			if (gMonster[slot].mountSlot != -1)
				fwrite(&gPCMount[gMonster[slot].mountSlot], sizeof(PCMount), 1, file);
			fwrite(&gMonster[slot].motion, sizeof(gMonster[slot].motion), 1, file);
			fwrite(&gMonster[slot].object->physFlags, sizeof(gMonster[slot].object->physFlags), 1, file);
			fwrite(&gMonster[slot].object->velocity, sizeof(gMonster[slot].object->velocity), 1, file);
			fwrite(gMonster[slot].impulse, sizeof(gMonster[slot].impulse), 1, file);
			fwrite(&gMonster[slot].impulseSpeed, sizeof(gMonster[slot].impulseSpeed), 1, file);
			rotated = gMonster[slot].object->rot != 0;
			fwrite(&rotated, sizeof(rotated), 1, file);
			if (rotated)
				RObj_Write(gMonster[slot].object->rot, file);
		}
	}
	fseek(file, 0, SEEK_SET);
	fwrite(&SavegameHeader, sizeof(SavegameHeader), 1, file);
	fclose(file);
	g_pLevelmap = Levelmap_Create(0, gSpokeNumber);
	g_pJHPMap = jhpMap_Create(0, gSpokeNumber);
	return 0;
}

int RestoreCurrentGame(const char *name)
{
	FILE *to;
	long n, flag, rotated, j;
	ObjExt ext;
	NetMan netMan;
	char path[80];
	void *segbuff;
	long remaining;
	GraphObj *child;
	FILE *archive, *file;
	i16 attachments[ATTACH_NUMOF];

	if (gMultiPlayer)
		return -1;
	if (!(segbuff = malloc(SEGBUFF_SIZE))) {
		D6Debug("DEEP6: SEGBUFF MALLOC ERROR", 1);
		return -1;
	}
	if (!(file = fopen(name, "rb"))) {
		sprintf(zStr, spokestr[72], name);
		D6Warn(zStr);
		free(segbuff);
		return -1;
	}
	fread(&SavegameHeader, sizeof(SavegameHeader), 1, file);
	if (SavegameHeader.version != SAVEGAME_VERSION) {
		D6Warn(spokestr[70]);
		fclose(file);
		free(segbuff);
		return -1;
	}
	PartyToInn();
	strcpy(path, "RESTARCH.$$$");
	archive = fopen(path, "wb");
	if (!archive) {
		sprintf(zStr, "DEEP6: Create Error On File %s", path);
		D6Err(zStr);
	} else {
		fseek(file, SavegameHeader.archiveOffset, SEEK_SET);
		remaining = SavegameHeader.archiveSize;
		while (remaining > 0) {
			if (remaining > SEGBUFF_SIZE)
				n = SEGBUFF_SIZE;
			else
				n = remaining;
			remaining -= n;
			fread(segbuff, n, 1, file);
			fwrite(segbuff, n, 1, archive);
		}
		fclose(archive);
	}
	RestoreArchive(path);
	if (!access(path, 0))
		unlink(path);
	strcpy(path, "D6ARCHIV.DAT");
	to = fopen(path, "wb");
	if (!to) {
		sprintf(zStr, "DEEP6: Create Error On File %s", path);
		D6Err(zStr);
	} else {
		fseek(file, SavegameHeader.innOffset, SEEK_SET);
		remaining = SavegameHeader.innSize;
		while (remaining > 0) {
			if (remaining > SEGBUFF_SIZE)
				n = SEGBUFF_SIZE;
			else
				n = remaining;
			remaining -= n;
			fread(segbuff, n, 1, file);
			fwrite(segbuff, n, 1, to);
		}
		fclose(to);
	}
	free(segbuff);
	gPartyWarshipFlag = SavegameHeader.warship;
	gGMUniqueBits = SavegameHeader.uniqueBits;
	fseek(file, SavegameHeader.gameOffset, SEEK_SET);
	fread(&gSpokeNumber, sizeof(gSpokeNumber), 1, file);
	gRetainMonsterRamping = 1;
	InitSpoke();
	gRetainMonsterRamping = 0;
	fread(&gPartyN, sizeof(gPartyN), 1, file);
	fread(gPartyI, sizeof(gPartyI), 1, file);
	fread(gPartyS, sizeof(gPartyS), 1, file);
	fread(gPartyU, sizeof(gPartyU), 1, file);
	fread(gPartyF, sizeof(gPartyF), 1, file);
	fread(gBannerLeader, sizeof(gBannerLeader), 1, file);
	fread(gPCCombatID, sizeof(gPCCombatID), 1, file);
	fread(gPCNextOrder, sizeof(gPCNextOrder), 1, file);
	fread(gPCReadyMode, sizeof(gPCReadyMode), 1, file);
	fread(gPCReadyData, sizeof(gPCReadyData), 1, file);
	fread(gPCReadyTarg, sizeof(gPCReadyTarg), 1, file);
	fread(gPCLatchProp, sizeof(gPCLatchProp), 1, file);
	fread(gPCExpAcc, sizeof(gPCExpAcc), 1, file);
	fread(PCFollow, sizeof(PCFollow), 1, file);
	fread(&gPCidx, sizeof(gPCidx), 1, file);
	fread(&gPCaop, sizeof(gPCaop), 1, file);
	fread(&gCamMan, sizeof(gCamMan), 1, file);
	fread(PCCamRotation, sizeof(PCCamRotation), 1, file);
	fread(&gPCCamFlag, sizeof(gPCCamFlag), 1, file);
	fread(gBallGlow, sizeof(gBallGlow), 1, file);
	fread(gBallGlowON, sizeof(gBallGlowON), 1, file);
	fread(gPCTorchLight, sizeof(gPCTorchLight), 1, file);
	fread(gPCTorchBrite, sizeof(gPCTorchBrite), 1, file);
	fread(gPCSpellLight, sizeof(gPCSpellLight), 1, file);
	fread(gPCSpellBrite, sizeof(gPCSpellBrite), 1, file);
	fread(gPCSpiritEye, sizeof(gPCSpiritEye), 1, file);
	fread(gPCInspectBits, sizeof(gPCInspectBits), 1, file);
	fread(gPCInspectTrap, sizeof(gPCInspectTrap), 1, file);
	fread(&gWorldClockTime, sizeof(gWorldClockTime), 1, file);
	fread(&gNpcStopTime, sizeof(gNpcStopTime), 1, file);
	fread(gNpcStatus, sizeof(gNpcStatus), 1, file);
	fread(gNpcMBits, sizeof(gNpcMBits), 1, file);
	fread(WState, sizeof(WState), 1, file);
	fread(gPortalFlag, sizeof(gPortalFlag), 1, file);
	fread(gPortalBase, sizeof(gPortalBase), 1, file);
	fread(gPortalHRet, sizeof(gPortalHRet), 1, file);
	fread(gPortalHome, sizeof(gPortalHome), 1, file);
	ReadFountainTimers(file);
	{
		long i;
		for (i = 0; i < MAX_PC; i++) {
			if (SavegameHeader.pcUsed[i]) {
				u8 hasExt[ATTACH_NUMOF];
				fseek(file, SavegameHeader.pcOffset[i], SEEK_SET);
				fread(&pc[i], sizeof(pc[i]), 1, file);
				memset(&gMonster[i], 0, sizeof(gMonster[i]));
				gMonster[i].definition = 0;
				gMonster[i].active = 0;
				LoadMonsterGFX(i, MyPCModel(i));
				InitPCToMonster(i);
				ReadPCPortrait(i);
				PCMSnapPic(&pc[i], i, -28, 1);
				LoadPCTalkMessages(i);
				gMonster[i].active = 1;
				RemOList(gMonster[i].object, gMonster[i].position);
				fread(attachments, sizeof(attachments), 1, file);
				fread(hasExt, sizeof(hasExt), 1, file);
				for (j = 0; j < ATTACH_NUMOF; j++) {
					if (!hasExt[j])
						continue;
					fread(&ext, sizeof(ext), 1, file);
					if (!gMonster[i].object->attachments[j]) {
						LoadAttachItemObject(Item[attachments[j]].model, i, j, attachments[j]);
						child = gMonster[i].object->attachments[j];
						if (child && j >= ATTACH_ARROW_A && j <= ATTACH_ARROW_G)
							GraphObj_SetOrigin(child, 0);
					}
					child = gMonster[i].object->attachments[j];
					if (child) {
						child->ext = ObjExt_Create(0, ext.type);
						memcpy(child->ext, &ext, sizeof(ext));
					}
				}
				fread(gMonster[i].position, sizeof(gMonster[i].position), 1, file);
				fread(gMonster[i].rotation, sizeof(gMonster[i].rotation), 1, file);
				Monster_UpdateMatrix(&gMonster[i]);
				fread(&gMonster[i].flags, sizeof(gMonster[i].flags), 1, file);
				fread(&flag, sizeof(flag), 1, file);
				fread(gMonster[i].goal, sizeof(gMonster[i].goal), 1, file);
				fread(gPCSpellMemory[i], sizeof(gPCSpellMemory[i]), 1, file);
				fread(&gPCVampireBoon[i], sizeof(gPCVampireBoon[i]), 1, file);
				fread(&gPCSpecOpMode[i], sizeof(gPCSpecOpMode[i]), 1, file);
				fread(&netMan, sizeof(netMan), 1, file);
				LoadNetManToMan(i, &netMan);
				fread(gMonster[i].velocity, sizeof(gMonster[i].velocity), 1, file);
				fread(&gMonster[i].height, sizeof(gMonster[i].height), 1, file);
				fread(&gMonster[i].distance, sizeof(gMonster[i].distance), 1, file);
				fread(&gMonster[i].faceTarget, sizeof(gMonster[i].faceTarget), 1, file);
				fread(&gMonster[i].inCombat, sizeof(gMonster[i].inCombat), 1, file);
				fread(&gMonster[i].target, sizeof(gMonster[i].target), 1, file);
				fread(&gMonster[i].selectedSpell, sizeof(gMonster[i].selectedSpell), 1, file);
				fread(&gMonster[i].selectedItem, sizeof(gMonster[i].selectedItem), 1, file);
				fread(&gMonster[i].regrowItem, sizeof(gMonster[i].regrowItem), 1, file);
				fread(&gMonster[i].participants, sizeof(gMonster[i].participants), 1, file);
				fread(&gMonster[i].mount, sizeof(gMonster[i].mount), 1, file);
				fread(&gMonster[i].mountSlot, sizeof(gMonster[i].mountSlot), 1, file);
				if (gMonster[i].mountSlot != -1)
					fread(&gPCMount[gMonster[i].mountSlot], sizeof(PCMount), 1, file);
				fread(&gMonster[i].motion, sizeof(gMonster[i].motion), 1, file);
				fread(&gMonster[i].object->physFlags, sizeof(gMonster[i].object->physFlags), 1, file);
				fread(&gMonster[i].object->velocity, sizeof(gMonster[i].object->velocity), 1, file);
				fread(gMonster[i].impulse, sizeof(gMonster[i].impulse), 1, file);
				fread(&gMonster[i].impulseSpeed, sizeof(gMonster[i].impulseSpeed), 1, file);
				gMonster[i].object->visible = flag;
				if (!(gMonster[i].flags & MONF_VANISHED)) {
					AddOList(gMonster[i].object, gMonster[i].position);
					GraphObj_CalcCollBase(gMonster[i].object, gMonster[i].position);
				}
				GraphObj_SetTL(gMonster[i].object, gMonster[i].fadeLevel);
				if (gPCReadyMode[i] == ACTION_SPELL)
					gMonster[i].selectedSpell = gPCReadyData[i];
				else if (gPCReadyMode[i] == ACTION_USE)
					gMonster[i].selectedItem = gPCReadyData[i];
				fread(&rotated, sizeof(rotated), 1, file);
				if (rotated) {
					if (!gMonster[i].object->rot) {
						sprintf(zStr, "W&W: LoadGame Error ROTOBJ M:%d NOT VALID", i);
						D6Err(zStr);
					}
					RObj_Read(gMonster[i].object->rot, file);
				}
			}
		}
	}
	fclose(file);
	SetWorldClock(gWorldClockTime);
	SaveWorldGameData();
	for (j = 0; j < gCreaturesN; j++)
		if (gMonster[j].active)
			SetMonsterGraphObject(j);
	return 0;
}

int SaveWorldGameData(void)
{
	char name[80];
	FILE *file;

	strcpy(name, "D6WORLD.DAT");
	file = fopen(name, "wb");
	if (!file) {
		sprintf(zStr, spokestr[73], name);
		D6Warn(zStr);
		return -1;
	}
	fseek(file, 0, 0);
	fwrite(&gWorldClockTime, sizeof(gWorldClockTime), 1, file);
	fwrite(&gNpcStopTime, sizeof(gNpcStopTime), 1, file);
	fwrite(gNpcStatus, sizeof(gNpcStatus), 1, file);
	fwrite(gNpcMBits, sizeof(gNpcMBits), 1, file);
	fwrite(WState, sizeof(WState), 1, file);
	fwrite(gPortalFlag, sizeof(gPortalFlag), 1, file);
	fwrite(gPortalBase, sizeof(gPortalBase), 1, file);
	fwrite(gPortalHRet, sizeof(gPortalHRet), 1, file);
	fwrite(gPortalHome, sizeof(gPortalHome), 1, file);
	fclose(file);
	return 0;
}

int LoadWorldGameData(void)
{
	char name[80];
	FILE *file;

	strcpy(name, "D6WORLD.DAT");
	file = fopen(name, "rb");
	if (!file) {
		SetWorldTime(0);
		memset(gNpcStatus, 0, sizeof(gNpcStatus));
		gNpcStatus[NPC_STATUE] = STATUS_INANIMATE;
		memset(gNpcMBits, 0, sizeof(gNpcMBits));
		memset(WState, 0, sizeof(WState));
		memset(gPortalFlag, 0, sizeof(gPortalFlag));
		memset(gPortalBase, 0, sizeof(gPortalBase));
		memset(gPortalHRet, 0, sizeof(gPortalHRet));
		memset(gPortalHome, 0, sizeof(gPortalHome));
		SaveWorldGameData();
		return -1;
	}
	fseek(file, 0, 0);
	fread(&gWorldClockTime, sizeof(gWorldClockTime), 1, file);
	fread(&gNpcStopTime, sizeof(gNpcStopTime), 1, file);
	fread(gNpcStatus, sizeof(gNpcStatus), 1, file);
	fread(gNpcMBits, sizeof(gNpcMBits), 1, file);
	fread(WState, sizeof(WState), 1, file);
	fread(gPortalFlag, sizeof(gPortalFlag), 1, file);
	fread(gPortalBase, sizeof(gPortalBase), 1, file);
	fread(gPortalHRet, sizeof(gPortalHRet), 1, file);
	fread(gPortalHome, sizeof(gPortalHome), 1, file);
	fclose(file);
	SetWorldClock(gWorldClockTime);
	return 0;
}
