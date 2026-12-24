#include <stddef.h>
#include "events.h"
#include "graphobj.h"
#include "model.h"
#include "spoke.h"
#include "pctalk.h"
#include "bmp16.h"
#include "collide.h"
#include "collisio.h"
#include "d6glob.h"
#include "deep6.h"
#include "globals.h"
#include "scenload.h"
#include "terrain.h"
#include "trange.h"
#include "pcorders.h"

Bmp16 *gOrderBack, *gOrderCheck;
Order gPCOrders[MAX_PC];
extern int InBSPArea(const vec3_t);

Bmp16 *LoadOrderBack(void)
{
	gOrderBack = Bmp16_MaskLoadFromBMP("NEWORDER.BMP", BMP_COLORKEY);
	gOrderCheck = Bmp16_LoadFromBMP("ORDERCHK.BMP");
	return gOrderCheck;
}

void FreeOrderBack(void)
{
	Bitmap_Free(gOrderCheck);
	Bitmap_Free(gOrderBack);
}

void ClearPCOrders(int n)
{
	int i, member;

	if (n >= 0) {
		gPCOrders[n].action = ORDER_NONE;
		gPCOrders[n].acknowledged = 0;
		NetMsg_PCORDERS(n);
	} else if (n == -1) {
		for (i = 0; i < gPartyN; i++) {
			member = gPartyI[i];
			if (pc[member].owner == gLocalPlayer) {
				gPCOrders[member].action = ORDER_NONE;
				gPCOrders[member].acknowledged = 0;
				NetMsg_PCORDERS(member);
			}
		}
	} else {
		for (i = 0; i < MAX_PC; i++) {
			gPCOrders[i].action = ORDER_NONE;
			gPCOrders[i].acknowledged = 0;
			NetMsg_PCORDERS(i);
		}
	}
}

void AbortPCOrders(int n)
{
	if (gPCOrders[n].action)
		PCTalk(n, PCTALK_READY);
	ClearPCOrders(n);
}

void OnMyWay(int n)
{
	if (!gPCOrders[n].acknowledged) {
		gPCOrders[n].acknowledged = 1;
		PCTalk(n, PCTALK_ONMYWAY);
	}
}

void SetPCOrdersDest(int n, int mode)
{
	vec3_t local, at;
	vec4_t delta;
	GraphObj *graph;
	Attachment *attachment;
	Order *order;
	int id, area, adjust;

	if (gPCOrders[n].target & OBJID_MONSTER) {
		id = gPCOrders[n].target & 0xffff;
		if (!gMonster[id].active || (gMonster[id].flags & MONF_VANISHED)) {
			ClearPCOrders(n);
			return;
		}
		graph = gMonster[id].object;
		VectorCopy(graph->collBase, gPCOrders[n].dest);
		if (gMonster[id].definition && ((gMonster[id].definition->flags & MONREC_WARSHIP) || (gMonster[id].definition->flags & MONREC_SHIPWRECK) || (gMonster[id].definition->flags & MONREC_RAFT))) {
			VectorCopy(gMonster[id].position, gPCOrders[n].dest);
			gPCOrders[n].dest[1] += gMonster[n].object->model->height;
			attachment = &gMonster[id].object->model->attachments[ATTACH_SADDLE];
			if (attachment->nFrames > 0) {
				GraphObj_CalcAttachBase(gMonster[id].object, ATTACH_SADDLE, gPCOrders[n].dest);
				gPCOrders[n].dest[1] += gMonster[n].object->model->height;
			}
		}
	} else {
		if (!(gPCOrders[n].target & (OBJID_ITEM | OBJID_PROP)) || !gTerrObj[id = gPCOrders[n].target & 0xffff]) {
			ClearPCOrders(n);
			return;
		}
		VectorCopy(gTerrObj[id]->position, gPCOrders[n].dest);
		VectorCopy(gTerrObj[id]->position, at);
		area = InBSPArea(at);
		adjust = 1;
		if (area != -1) {
			World2BspTrans(bspListBSP[area], at, local);
			if (!ValidBSPPoint(bspListBSP[area], local, 0, 0))
				adjust = 0;
		}
		if (adjust) {
			D6_AdjustBase(gTerrain, at, gMonster[n].object->model->height);
			if (gPCOrders[n].dest[1] < at[1])
				gPCOrders[n].dest[1] = at[1];
		}
		if (area != -1) {
			order = &gPCOrders[n];
			graph = gMonster[n].object;
			CameraHit(gTerrain, graph->collBase, order->dest, 0, 0, 1);
		}
	}
	VectorCopy(gPCOrders[n].dest, local);
	local[1] = gMonster[n].object->collBase[1];
	DeltaVec(delta, gMonster[n].object->collBase, local);
	gMonster[n].distance = delta[3];
	VectorCopy(gPCOrders[n].dest, gMonster[n].goal);
}

void PCOrdersMOVE(int member, unsigned target, vec3_t destination)
{
	vec3_t at;
	vec4_t delta;

	gPCOrders[member].action = ORDER_MOVE;
	gPCOrders[member].target = target;
	gPCOrders[member].acknowledged = 0;
	if (target & OBJID_MONSTER) {
		SetPCOrdersDest(member, 0);
	} else {
		VectorCopy(destination, at);
		VectorCopy(destination, gPCOrders[member].dest);
		at[1] = gMonster[member].object->collBase[1];
		DeltaVec(delta, gMonster[member].object->collBase, at);
		VectorCopy(gPCOrders[member].dest, gMonster[member].goal);
		gMonster[member].distance = (int)delta[3];
	}
	gMonster[member].flags |= MONF_APPROACH;
	NetMsg_PCORDERS(member);
}

void PCOrdersGET(int n, unsigned target)
{
	if ((target & OBJID_ITEM) && !(target & OBJID_MISSILE) && gTerrObj[target & OBJID_INDEX]) {
		gPCOrders[n].action = ORDER_GET;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		SetPCOrdersDest(n, 0);
		NetMsg_PCORDERS(n);
	}
}

void PCOrdersHITSW(int n, unsigned target)
{
	if ((target & OBJID_PROP) && gTerrObj[target & OBJID_INDEX] &&
	    (Prop[gTerrObjData[target & OBJID_INDEX]]->flags & PROPF_SWITCH)) {
		gPCOrders[n].action = ORDER_HITSW;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		SetPCOrdersDest(n, 1);
		NetMsg_PCORDERS(n);
	}
}

void PCOrdersSMASH(int n, unsigned target)
{
	if ((target & OBJID_PROP) && gTerrObj[target & OBJID_INDEX] &&
	    (Prop[gTerrObjData[target & OBJID_INDEX]]->flags & PROPF_SMASH)) {
		gPCOrders[n].action = ORDER_SMASH;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		SetPCOrdersDest(n, 1);
		NetMsg_PCORDERS(n);
	}
}

void PCOrdersFOUNTAIN(int n, unsigned target)
{
	if ((target & OBJID_PROP) && gTerrObj[target & OBJID_INDEX] &&
	    (Prop[gTerrObjData[target & OBJID_INDEX]]->flags & PROPF_FOUNTAIN)) {
		gPCOrders[n].action = ORDER_FOUNTAIN;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		SetPCOrdersDest(n, 1);
		NetMsg_PCORDERS(n);
	}
}

void PCOrdersTCHEST(int n, unsigned target)
{
	if ((target & OBJID_PROP) && gTerrObj[target & OBJID_INDEX] &&
	    (Prop[gTerrObjData[target & OBJID_INDEX]]->flags & PROPF_CHEST)) {
		gPCOrders[n].action = ORDER_TCHEST;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		SetPCOrdersDest(n, 0);
		NetMsg_PCORDERS(n);
	}
}

void PCOrdersMOUNT(int n, int target)
{
	int index;

	if (!(target & OBJID_MONSTER))
		return;
	index = target & OBJID_INDEX;
	if (!gMonster[index].active || index < MAX_PC)
		return;
	if (!(gMonster[index].definition->flags & MONREC_MOUNT) &&
	    !(gMonster[index].definition->flags & MONREC_WARSHIP) &&
	    !(gMonster[index].definition->flags & MONREC_RAFT))
		return;
	gPCOrders[n].action = ORDER_MOUNT;
	gPCOrders[n].target = target;
	gPCOrders[n].acknowledged = 0;
	SetPCOrdersDest(n, 0);
	NetMsg_PCORDERS(n);
}

void PCOrdersLATCHPROP(int n, unsigned target)
{
	int index;

	if (!(target & OBJID_PROP))
		return;
	index = target & OBJID_INDEX;
	if (!gTerrObj[index])
		return;
	if (Prop[gTerrObjData[index]]->weight == 0 ||
	    gTerrObj[index]->model->radius < 1.0) {
		PCTalkX(n, PCTALK_CANTGET, Prop[gTerrObjData[index]]->name);
		return;
	}
	gPCOrders[n].action = ORDER_LATCHPROP;
	gPCOrders[n].target = target;
	gPCOrders[n].acknowledged = 0;
	SetPCOrdersDest(n, 0);
	NetMsg_PCORDERS(n);
}

void PCOrdersLATCHBODY(int n, unsigned target)
{
	if ((target & OBJID_MONSTER) && gMonster[target & OBJID_INDEX].active &&
	    gMonster[target & OBJID_INDEX].status >= STATUS_STONE) {
		gPCOrders[n].action = ORDER_LATCHBODY;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		SetPCOrdersDest(n, 0);
		NetMsg_PCORDERS(n);
	}
}

void PCOrdersGIVE(int n, unsigned target, int slot)
{
	int index;

	if (!(target & OBJID_MONSTER))
		return;
	index = target & OBJID_INDEX;
	if (gMonster[index].active && pc[n].inventory[slot].id && index != n) {
		gPCOrders[n].action = ORDER_GIVE;
		gPCOrders[n].target = target;
		gPCOrders[n].acknowledged = 0;
		gPCOrders[n].slot = slot;
		SetPCOrdersDest(n, 0);
		NetMsg_PCORDERS(n);
	}
}

void ExecutePCOrders(int n)
{
	float threshold;
	int id, range, target, special, reach;
	vec3_t dest;
	vec4_t delta;

	if (pc[n].owner != gLocalPlayer || !gPCOrders[n].action)
		return;
	if (gMonster[n].status) {
		ClearPCOrders(n);
		return;
	}
	target = gPCOrders[n].target;
	id = target & OBJID_INDEX;
	switch (gPCOrders[n].action) {
	case ORDER_MOVE:
		threshold = 32;
		if (target & OBJID_MONSTER) {
			if (!gMonster[id].active || (gMonster[id].status >= STATUS_DEAD && id >= MAX_PC) || (gMonster[id].flags & MONF_VANISHED)) {
				ClearPCOrders(n);
				return;
			}
			threshold += gMonster[id].object->model->radius;
		}
		VectorCopy(gMonster[n].goal, dest);
		dest[1] = gMonster[n].object->collBase[1];
		DeltaVec(delta, gMonster[n].object->collBase, dest);
		if ((target & OBJID_MONSTER) && delta[3] > 16384.0)
			delta[3] = 0;
		if (delta[3] < threshold)
			ClearPCOrders(n);
		return;
	case ORDER_GET:
		if (!gTerrObj[id]) {
			ClearPCOrders(n);
			return;
		}
		reach = gMonster[n].object->model->radius + 512.0 + 256.0;
		special = 0;
		if (gSpokeNumber == SPOKE_CRYPT && gTerrObjData[id] == PROP_LADDER && gPCReadyMode[n] == ACTION_USE &&
		    pc[n].inventory[gPCReadyData[n]].id == ITEMID_BAUBLESTICK) {
			reach += 1024.0;
			special = 1;
		}
		if (InTouchRange(n, target, reach, TOUCH_OBJECT)) {
			NetMsg_REQITEM(n, target, special);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_HITSW:
		if (!gTerrObj[id]) {
			ClearPCOrders(n);
			return;
		}
		reach = gTerrObj[id]->model->radius;
		if (reach < 512)
			reach = 512;
		reach = reach + gMonster[n].object->model->radius + 512.0;
		if (gSpokeNumber == SPOKE_PRISON && gOBJTag[GetObjNum(100030)] == target)
			reach += 1024.0;
		if (InTouchRange(n, target, reach, TOUCH_OBJECT)) {
			NetMsg_HITSW(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_SMASH:
		if (!gTerrObj[id]) {
			ClearPCOrders(n);
			return;
		}
		reach = gTerrObj[id]->model->radius;
		if (reach < 512)
			reach = 512;
		reach = reach + gMonster[n].object->model->radius + 512.0;
		if (InTouchRange(n, target, reach, TOUCH_OBJECT)) {
			NetMsg_SMASH(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_FOUNTAIN:
		if (!gTerrObj[id]) {
			ClearPCOrders(n);
			return;
		}
		range = gTerrObj[id]->model->radius;
		if (range < 512)
			range = 512;
		range = range + gMonster[n].object->model->radius + 128.0;
		if (InTouchRange(n, target, range, TOUCH_OBJECT)) {
			NetMsg_FOUNTAIN(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_TCHEST:
		if (!gTerrObj[id]) {
			ClearPCOrders(n);
			return;
		}
		if (InTouchRange(n, target, gMonster[n].object->model->radius + gTerrObj[id]->model->radius + 256.0, TOUCH_OBJECT)) {
			NetMsg_INSPECT(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_MOUNT:
		if (!gMonster[id].active || (gMonster[id].flags & MONF_VANISHED)) {
			ClearPCOrders(n);
			return;
		}
		if (gMonster[id].definition && ((gMonster[id].definition->flags & MONREC_WARSHIP) ||
		    (gMonster[id].definition->flags & MONREC_RAFT))) {
			DeltaVec(delta, gMonster[n].object->collBase, gPCOrders[n].dest);
			range = gMonster[id].definition->flags & MONREC_WARSHIP ? 528 : 2048;
			if (range > delta[3]) {
				NetMsg_MOUNT(n, target);
				ClearPCOrders(n);
			} else {
				OnMyWay(n);
			}
			return;
		}
		range = gMonster[n].object->model->radius + gMonster[id].object->model->radius + 768.0;
		if (InTouchRange(n, target, range, TOUCH_MONSTER)) {
			NetMsg_MOUNT(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_LATCHPROP:
		if (!gTerrObj[id]) {
			ClearPCOrders(n);
			return;
		}
		if (InTouchRange(n, target, gMonster[n].object->model->radius + gTerrObj[id]->model->radius + 256.0, TOUCH_OBJECT) || gPCLatchProp[n] == target) {
			NetMsg_LATCHPROP(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_LATCHBODY:
		if (!gMonster[id].active || gMonster[id].status < STATUS_STONE) {
			ClearPCOrders(n);
			return;
		}
		if (InTouchRange(n, target, gMonster[n].object->model->radius + gMonster[id].object->model->radius + 256.0, TOUCH_MONSTER) || gPCLatchProp[n] == target) {
			NetMsg_LATCHPROP(n, target);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	case ORDER_GIVE:
		if (!gMonster[id].active || (gMonster[id].flags & MONF_VANISHED)) {
			ClearPCOrders(n);
			return;
		}
		if (gPCReadyMode[n] != ACTION_GIVE || !pc[n].inventory[gPCOrders[n].slot].id) {
			ClearPCOrders(n);
			return;
		}
		if (InTouchRange(n, target, gMonster[n].object->model->radius + gMonster[id].object->model->radius + 768.0, TOUCH_MONSTER)) {
			NetMsg_GIVEITEM(n, id, gPCOrders[n].slot);
			ClearPCOrders(n);
		} else {
			OnMyWay(n);
		}
		break;
	}
}

void FollowPCOrders(int member)
{
	int id;
	int target;

	if ((gMultiPlayer && !gController) || !gPCOrders[member].action)
		return;
	if (gMonster[member].status) {
		ClearPCOrders(member);
		return;
	}
	target = gPCOrders[member].target;
	id = target & OBJID_INDEX;
	switch (gPCOrders[member].action) {
	case ORDER_MOVE:
		if (!(target & OBJID_MONSTER))
			break;
		if (!gMonster[id].active || (gMonster[id].status >= STATUS_DEAD && id >= MAX_PC) ||
		    (gMonster[id].flags & MONF_VANISHED))
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	case ORDER_HITSW:
		if (!gTerrObj[id])
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 1);
		break;
	case ORDER_SMASH:
		if (!gTerrObj[id])
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 1);
		break;
	case ORDER_FOUNTAIN:
		if (!gTerrObj[id])
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 1);
		break;
	case ORDER_MOUNT:
		if (!gMonster[id].active || (gMonster[id].flags & MONF_VANISHED))
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	case ORDER_GET:
		if (!gTerrObj[id])
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	case ORDER_TCHEST:
		if (!gTerrObj[id])
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	case ORDER_LATCHPROP:
		if (!gTerrObj[id])
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	case ORDER_LATCHBODY:
		if (!gMonster[id].active || gMonster[id].status < STATUS_STONE)
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	case ORDER_GIVE:
		if (!gMonster[id].active || (gMonster[id].flags & MONF_VANISHED))
			ClearPCOrders(member);
		else
			SetPCOrdersDest(member, 0);
		break;
	}
}
