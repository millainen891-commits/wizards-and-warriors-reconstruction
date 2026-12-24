#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <stddef.h>
#include <io.h>
#include <fcntl.h>
#include "mdldata.h"
#include "soundfx.h"
#include "terrain.h"
#include "events.h"
#include "graphobj.h"
#include "spells.h"
#include "aset.h"
#include "rotobj.h"
#include "spoke.h"
#include "olist.h"
#include "palette.h"
#include "collide.h"
#include "asets.h"
#include "atqlist.h"
#include "audioc.h"
#include "body.h"
#include "bsp.h"
#include "bspobj.h"
#include "cardctrl.h"
#include "combat.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "d6string.h"
#include "deep6.h"
#include "drawhull.h"
#include "enchants.h"
#include "frate.h"
#include "genenc.h"
#include "globals.h"
#include "menu.h"
#include "monant.h"
#include "mpconn.h"
#include "mpoly.h"
#include "msgreq.h"
#include "mshadow.h"
#include "pathai.h"
#include "pccreate.h"
#include "pcmodel.h"
#include "pcorders.h"
#include "pcskill.h"
#include "pctalk.h"
#include "pushy.h"
#include "scenload.h"
#include "smartcam.h"
#include "soundefx.h"
#include "thirdeye.h"
#include "townsmit.h"
#include "trange.h"
#include "treasure.h"
#include "trig.h"
#include "vector.h"
#include "wclock.h"
#include "wcoll.h"
#include "winmain.h"
#include "effect.h"
#include "monster.h"

extern int BSPTargetOK(int, int);
FILE *timeFile;
extern int Random(int);

PCAction PCActionQ[MAX_PC];

#define MAX_TIMESTACK (32)
#define MAX_HOLDTRIGGERS (32)

#define SIGHT_ANGLE (288)
#define SIGHT_DISTANCE (10240)
#define REAR_DISTANCE (4096)
#define RUN_DISTANCE (6000)
#define WALK_DISTANCE (2000)
#define ARRIVE_DISTANCE (32)
#define LATCH_GAP (32.0)
#define LATCH_STRETCH (1024.0)
#define PCCAM_MAXPITCH (290.0f)
#define FLY_HEIGHT (1536.0)
#define FALL_HEIGHT (512)
#define FALL_DAMAGEHEIGHT (2048)
#define MONSOUND_DISTANCE (6000)
#define MONSOUND_DELAY (10000)
#define RIGG_DELAY (3500)
#define PANT_DELAY (5000)
#define READY_WAIT (3000)
#define GAMEREG_PERIOD (720)

int timeStack[MAX_TIMESTACK];
int gMonRecN;

int g_SwimRot_ENABLE = 0;
const char *modeStr[18] = {
	"MODE_GUARD  (-1)",
	"MODE_READY   (0)",
	"MODE_MOVE    (1)",
	"MODE_FIGHT   (2)",
	"MODE_SPELL   (3)",
	"MODE_USE     (4)",
	"MODE_BLOCK   (5)",
	"MODE_WOUND   (6)",
	"MODE_DEATH   (7)",
	"MODE_DIDDLEA (8)",
	"MODE_DIDDLEB (9)",
	"MODE_STEAL  (10)",
	"MODE_TALK   (11)",
	"MODE_WAIT   (12)",
	"MODE_HOLD   (13)",
	"MODE_ENTRY  (14)",
	"MODE_GIVE   (15)",
	"MODE_DISARM (16)"
};

int gLastMoveTime;

Model *gModelPtr[MAX_MONMODEL + MAX_PC];
MonRec *gMonRec[MAX_MONRECS];
int gMonRecI[MAX_MONRECS];
float gHoldTriggerRad[MAX_HOLDTRIGGERS];
int gHoldTriggerMon[MAX_HOLDTRIGGERS];
int gPlotPathAI = 0, gPlotPathCX = 0, gPlotPathCY = 0;
float gPlotPathBaseX = 0.0f, gPlotPathBaseZ = 0.0f, gPlotPathScale = 0.0f;
float PCSwimRot[MAX_PC] = {0};
u32 gPCReadyWait[MAX_PC] = {0};
u32 gPCReadyLook[MAX_PC] = {0};
int crushSfx[10] = {
	SFX_STAB, SFX_HITB, SFX_HITD, SFX_ARMOUR_HIT_SOFT_1, SFX_ARMOUR_HIT_SOFT_2, SFX_ARMOUR_HIT_SOFT_3,
	SFX_FLESH_LEATHER_HIT_HARD_1, SFX_FLESH_LEATHER_HIT_HARD_2, SFX_FLESH_LEATHER_HIT_HARD_3,
	SFX_FLESH_LEATHER_HIT_SOFT_1
};

int gHoldTriggerNDX = 0;
int gTraceMON = -1;
int gStopMonsters = 0;
int gCrushTimer = 0, gCrushFlag = 0;
int gFletchArrowTimer = MINUTE, gFletchArrowFlag = 0;
u32 gRampUpSubtract = 0;
u8 ovlyorder[MAX_OVERLAY] = {ARMORTYPE_LEG, ARMORTYPE_FOOT, ARMORTYPE_HEAD, ARMORTYPE_BODY, ARMORTYPE_HAND};
int timeFileFlag = 0, timeStackIDX = 0;
GraphObj *objListHead = 0;
int stackListIdx = 0;

GraphObj *stackList[MAX_STACKLIST];
int gScreamFlag = 0;
int gMoveSFX = -1, gNewMoveSFX = -1, gMoveSFXDup = -1;
int gCartSFX = -1, gCartSFXDup = -1, gNewCartSFX = -1;
int gCartMON = -1;
int gPantTimer = 0, gRiggTimer = 0;
int AffliDurList[] = {AFFLICT_AFRAID, AFFLICT_SILENCED, AFFLICT_BLIND, AFFLICT_ILL, AFFLICT_CHARMED, -1};
extern int InBSPArea(const vec3_t);

extern PCMount gPCMount[];

#define ALLIED(a) (((a)->flags & MONF_PEACEFUL) || ((a)->flags & MONF_IGNORE) || (a)->affliction[AFFLICT_POSSESSED] || \
	(a)->affliction[AFFLICT_INSANE] || (a)->affliction[AFFLICT_CHARMED])
extern vec3_t gPCAOPDeltaMove[];

extern void FreeMonsterAttachments(int owner);
extern int FaceMyTarget(int owner, int target);

FILE *OpenTimeFile(void)
{
	timeFile = fopen("TIMEFILE.OUT", "wt");
	timeFileFlag = 1;
	return timeFile;
}

int CloseTimeFile(void)
{
	int result = fclose(timeFile);

	timeFileFlag = 0;
	return result;
}

void DebugStackON(const char *name)
{
	if (timeStackIDX >= MAX_TIMESTACK) {
		D6Debug("Error: MAX_TIMESTACK Exceeded!", 1);
		timeStackIDX--;
	}
	timeStack[timeStackIDX] = MMClockTicks();
	fprintf(timeFile, "%s START:%d\n", name, timeStack[timeStackIDX]);
	timeStackIDX++;
}

int gMarchOrder[MAX_PC];

void DebugStackNEW(const char *name)
{
	timeStackIDX = 0;
	DebugStackON(name);
}

void DebugStackOFF(const char *name)
{
	int tick = MMClockTicks();

	if (--timeStackIDX < 0) {
		D6Debug("Error: MAX_TIMESTACK < 0", 1);
		timeStackIDX = 0;
	}
	fprintf(timeFile, "%s TIME:%d\n", name, tick - timeStack[timeStackIDX]);
}

void InitHoldTriggers(void)
{
	gHoldTriggerNDX = 0;
}

void AddHoldTrigger(int monster, float radius)
{
	gHoldTriggerMon[gHoldTriggerNDX] = monster;
	gHoldTriggerRad[gHoldTriggerNDX] = radius;
	if (++gHoldTriggerNDX >= MAX_HOLDTRIGGERS)
		gHoldTriggerNDX--;
}

void DelHoldTrigger(int monster)
{
	int i = 0, j;

	while (i < gHoldTriggerNDX) {
		if (gHoldTriggerMon[i] == monster) {
			gHoldTriggerNDX--;
			for (j = i; j < gHoldTriggerNDX; j++) {
				gHoldTriggerRad[j] = gHoldTriggerRad[j + 1];
				gHoldTriggerMon[j] = gHoldTriggerMon[j + 1];
			}
		} else {
			i++;
		}
	}
}

void CheckHoldTrigger(int owner)
{
	vec3_t position, held;
	vec4_t delta;
	int i, j, monster;

	VectorCopy(gMonster[owner].position, position);
	for (i = 0; i < gHoldTriggerNDX; i++) {
		monster = gHoldTriggerMon[i];
		VectorCopy(gMonster[monster].position, held);
		held[1] = position[1];
		DeltaVec(delta, position, held);
		if (delta[3] <= gHoldTriggerRad[i]) {
			if (gMonster[monster].active && !gMonster[monster].status) {
				if (gMonster[monster].mode == MODE_HOLD) {
					gMonster[monster].mode = gMonster[monster].nextMode;
					Monster_SetTarget(monster, FindATarget(owner), 1);
				}
				gMonster[monster].object->visible = 1;
			}
			gHoldTriggerNDX--;
			for (j = i; j < gHoldTriggerNDX; j++) {
				gHoldTriggerRad[j] = gHoldTriggerRad[j + 1];
				gHoldTriggerMon[j] = gHoldTriggerMon[j + 1];
			}
		} else
			i++;
	}
}

int FightRampAdjust(int owner, int base)
{
	int step = base / 3, ramp;

	if (gMonster[owner].attackFlags & ATTACKF_GIANTSTRIKE) {
		gMonster[owner].attackFlags &= ~ATTACKF_GIANTSTRIKE;
		base *= 2;
	}
	for (ramp = gMonster[owner].speedMod; ramp > 0; ramp--) {
		base -= step;
		step /= 2;
	}
	while (ramp < 0) {
		base += step;
		ramp++;
	}
	return base;
}

int MonsterRampTime(int owner)
{
	int base = gMonster[owner].phaseTime;

	if (owner < MAX_PC)
		base += Random(base / 4);
	else
		base += Random(base / 2);
	if (gMonster[owner].phaseAdjustment) {
		base += gMonster[owner].phaseAdjustment;
		gMonster[owner].phaseAdjustment = 0;
	}
	if (base < 500)
		base = 500;
	return base;
}

void ModifyPhaseClock(float previous)
{
	int i;
	float oldScale = previous / 10000;
	float newScale = PHASE_SCALE;

	if (oldScale == 0)
		return;
	for (i = 0; i < gCreaturesN; i++) {
		if (gMonster[i].active && gMonster[i].timer) {
			gMonster[i].timer = gMonster[i].timer / oldScale;
			gMonster[i].timer = gMonster[i].timer * newScale;
		}
	}
}

void Monster_SetTarget(int owner, int target, int type)
{
	vec4_t delta;

	if (target == -1) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	} else {
		if (!gMonster[target].active || (gMonster[target].flags & MONF_VANISHED)) {
			gMonster[owner].target = -1;
			gMonster[owner].inCombat = 0;
			return;
		}
		gMonster[owner].target = target;
		gMonster[owner].inCombat = type;
		DeltaVec(delta, gMonster[owner].object->collBase,
		    gMonster[target].object->collBase);
		gMonster[owner].distance = delta[3];
	}
}

void Monster_UpdateMatrix(Monster *actor)
{
	Mat3_Identity(actor->matrix);
	Mat3_RotateY(actor->matrix, actor->rotation[1]);
	Mat3_RotateZ(actor->matrix, actor->rotation[2]);
	Mat3_RotateX(actor->matrix, actor->rotation[0]);
}

void Monster_SetFade(int owner, int dir, int level, int goal, int delay)
{
	gMonster[owner].fadeLevel = level;
	gMonster[owner].fadeDir = dir;
	gMonster[owner].fadeTimer = gMonster[owner].fadeDelay = delay;
	gMonster[owner].fadeGoal = goal;
	GraphObj_SetTL(gMonster[owner].object, gMonster[owner].fadeLevel);
	if (gMultiPlayer && gController)
		NetMsg_MONFADE(owner);
}

void Monster_DoFade(int owner)
{
	int count, target;

	gMonster[owner].fadeTimer -= g_frameMS;
	if (gMonster[owner].fadeTimer > 0)
		return;
	count = 0;
	while (gMonster[owner].fadeTimer <= 0) {
		gMonster[owner].fadeTimer += gMonster[owner].fadeDelay;
		count++;
	}
	while (count > 0 && gMonster[owner].fadeDir) {
		count--;
		if (gMonster[owner].fadeDir > 0) {
			gMonster[owner].fadeLevel++;
			if (gMonster[owner].fadeLevel > gMonster[owner].fadeGoal) {
				gMonster[owner].fadeLevel = gMonster[owner].fadeGoal;
				gMonster[owner].fadeDir = 0;
				gMonster[owner].fadeTimer = 0;
				if (gMonster[owner].flags & MONF_HIDING) {
					gMonster[owner].flags &= ~MONF_HIDING;
					gMonster[owner].flags |= MONF_HIDDEN;
					gMonster[owner].object->flags |= OBJF_SHADOW;
				}
			}
			GraphObj_SetTL(gMonster[owner].object, gMonster[owner].fadeLevel);
		} else if (gMonster[owner].fadeDir < 0) {
			target = gMonster[owner].fadeGoal;
			if (gMonster[owner].definition &&
			    (gMonster[owner].definition->flags & MONREC_TRANSLUCENT) && target < FADE_TRANSLUCENT)
				target = FADE_TRANSLUCENT;
			gMonster[owner].fadeLevel--;
			if (gMonster[owner].fadeLevel < target) {
				gMonster[owner].fadeLevel = target;
				gMonster[owner].fadeDir = 0;
				gMonster[owner].fadeTimer = 0;
			}
			GraphObj_SetTL(gMonster[owner].object, gMonster[owner].fadeLevel);
		}
	}
}

void GatherAmmoInRadius(int owner, const vec3_t center, float radius)
{
	int cz, cx, x, z, item;
	GraphObj *object;
	vec4_t delta;

	if (gMonstersRamping)
		return;
	OListXZ(center, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				if (!(object->objID & OBJID_ITEM) || (object->objID & OBJID_MISSILE))
					continue;
				DeltaVec(delta, center, object->collBase);
				if (delta[3] > radius)
					continue;
				item = gTerrObjData[object->objID & OBJID_INDEX];
				if (!item)
					continue;
				if (Item[item].type == ITEMTYPE_GOLD)
					NetMsg_REQITEM(owner, object->objID, 0);
				else if ((Item[item].flags & ITEM_STACK) &&
				          (Item[item].type == ITEMTYPE_POTION || Item[item].type == ITEMTYPE_POWDER)) {
					if (PCHaveItem(&pc[owner], item) != -1)
						NetMsg_REQITEM(owner, object->objID, 0);
				} else if ((Item[item].type == ITEMTYPE_WEAPON && Item[item].subtype == WEAPONTYPE_THROWING) ||
				    Item[item].type == ITEMTYPE_AMMO) {
					if (PCHaveItem(&pc[owner], item) != -1)
						NetMsg_REQITEM(owner, object->objID, 0);
				}
			}
		}
	}
}

void MakeStackList_r(GraphObj *base)
{
	vec3_t low, high;
	GraphObj *last, *object;

	stackList[stackListIdx++] = base;
	low[0] = base->collBase[0] - base->model->radius;
	high[0] = base->collBase[0] + base->model->radius;
	low[1] = base->collBase[1] + base->model->height - STACK_MARGIN;
	high[1] = base->collBase[1] + base->model->height + STACK_MARGIN;
	low[2] = base->collBase[2] - base->model->radius;
	high[2] = base->collBase[2] + base->model->radius;
	last = 0;
	object = objListHead;
	while (object) {
		if (object->position[0] >= low[0] && object->position[0] < high[0] &&
		    object->position[1] >= low[1] && object->position[1] < high[1] &&
		    object->position[2] >= low[2] && object->position[2] < high[2]) {
			if (last)
				last->link = object->link;
			else
				objListHead = object->link;
			if (stackListIdx < MAX_STACKLIST) {
				MakeStackList_r(object);
				last = 0;
				object = objListHead;
				continue;
			}
		} else
			last = object;
		object = object->link;
	}
}

void MakeObjList(GraphObj *source)
{
	int cz, cx, x, z, propIndex;
	GraphObj *object;

	objListHead = 0;
	OListXZ(source->collBase, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (object = OListHeadXZ(x, z); object; object = FindOListNext(object)) {
				if (object == source || !(object->objID & OBJID_PROP))
					continue;
				propIndex = gTerrObjData[object->objID & OBJID_INDEX];
				if (Prop[propIndex]->weight > 0.0f && object->model->radius >= 1.0f) {
					object->link = objListHead;
					objListHead = object;
				}
			}
		}
	}
}

void DragLatchedBody(int owner, int latch)
{
	vec4_t delta;
	vec3_t destination, old;
	float reach;
	int target;

	if (!(latch & OBJID_MONSTER))
		return;
	target = latch & OBJID_INDEX;
	if (!gMonster[target].active || gMonster[target].status < STATUS_STONE) {
		NetMsg_PCLATCH(owner);
		return;
	}
	gMonster[target].flags |= MONF_LATCHED;
	reach = gMonster[owner].object->model->radius + gMonster[target].object->model->radius + LATCH_GAP;
	VectorScale(gMonster[owner].object->basis[2], reach, destination);
	VectorAdd(gMonster[owner].position, destination, destination);
	DeltaVec(delta, destination, gMonster[target].position);
	if (delta[3] <= 0)
		return;
	if (delta[3] > reach + LATCH_STRETCH) {
		NetMsg_PCLATCH(owner);
		return;
	}
	VectorSubtract(destination, gMonster[target].position, destination);
	if (gMonster[target].position[1] < gMonster[owner].position[1]) {
		destination[1] += g_frameMS * 32.0 / gUPDFreq;
		gMonster[target].object->velocity = 0;
	}
	VectorCopy(gMonster[target].position, old);
	VectorAdd(destination, old, destination);
	DragMBody(gMonster[target].object, destination);
}

void DragLatchedProp(int owner, int latch)
{
	int i;
	GraphObj *object;
	MoveRequest request;
	vec3_t delta, old;
	vec4_t distance;
	float rise, reach;

	if (latch & OBJID_MONSTER) {
		DragLatchedBody(owner, latch);
		return;
	}
	if (!(latch & OBJID_PROP))
		return;
	i = latch & OBJID_INDEX;
	if (!gTerrObj[i]) {
		NetMsg_PCLATCH(owner);
		return;
	}
	gTerrObj[i]->flags |= OBJF_LATCHED;
	gTerrObj[i]->flags &= ~OBJF_STATIC;
	reach = gMonster[owner].object->model->radius + gTerrObj[i]->model->radius + LATCH_GAP;
	VectorScale(gMonster[owner].object->basis[2], reach, delta);
	VectorAdd(gMonster[owner].position, delta, delta);
	DeltaVec(distance, delta, gTerrObj[i]->position);
	if (distance[3] <= 0)
		return;
	if (distance[3] > reach + LATCH_STRETCH) {
		NetMsg_PCLATCH(owner);
		return;
	}
	MakeObjList(gTerrObj[i]);
	stackListIdx = 0;
	MakeStackList_r(gTerrObj[i]);
	VectorSubtract(delta, gTerrObj[i]->position, delta);
	rise = delta[1];
	if (stackListIdx > 1 && rise > 0) {
		for (i = stackListIdx - 1; i > 0; i--) {
			object = stackList[i];
			request.object = object;
			VectorCopy(object->position, request.old);
			object->position[1] += rise;
			request.stepHeight = 0;
			request.flags = MOVEF_SLIDE;
			world_move(&request);
			push_addpushlist(object);
			if (gMultiPlayer && gController)
				NetMsg_PUSHPACK(g_pushlist);
			CheckPushyExtObjects(g_pushlist);
		}
	}
	for (i = 0; i < stackListIdx && VectorMagnitude(delta) > 0.3125; i++) {
		object = stackList[i];
		VectorCopy(object->position, old);
		Vec3_AddVec3(delta, old);
		DragProp(object, delta, stackListIdx == 1);
		old[1] = object->position[1];
		VectorSubtract(object->position, old, delta);
	}
	if (stackListIdx > 1) {
		for (i = 0; i < stackListIdx; i++) {
			object = stackList[i];
			object->flags |= OBJF_SKIPPHYSICS;
			request.object = object;
			VectorCopy(object->position, request.old);
			if (i > 0 && rise > 0)
				object->position[1] -= rise;
			request.stepHeight = 0;
			request.flags = MOVEF_PHYSICS;
			world_move(&request);
			push_addpushlist(object);
			if (gMultiPlayer && gController)
				NetMsg_PUSHPACK(g_pushlist);
			CheckPushyExtObjects(g_pushlist);
			object->flags |= OBJF_LATCHED;
		}
	}
	for (i = 1; i < stackListIdx; i++)
		stackList[i]->flags &= ~OBJF_LATCHED;
}

void SetMonsterMount(int owner, int index)
{
	vec3_t position;
	int i, target, seat;
	Monster *rider, *mount;
	Attachment *saddle;

	if (index == -1)
		return;
	SetMonsterGraphObject(owner);
	mount = &gMonster[owner];
	for (i = 0; i < gPCMount[index].capacity; i++) {
		target = gPCMount[index].seats[i];
		if (target == -1)
			continue;
		seat = i;
		rider = &gMonster[target];
		if (mount->definition && ((mount->definition->flags & MONREC_WARSHIP) || (mount->definition->flags & MONREC_RAFT))) {
			VectorCopy(mount->position, position);
			position[1] += 2096.0;
			saddle = &mount->object->model->attachments[ATTACH_SADDLE];
			if (saddle->nFrames > 0) {
				GraphObj_CalcAttachBase(gMonster[owner].object, ATTACH_SADDLE, position);
				position[1] += 64.0;
			}
		} else {
			saddle = &mount->object->model->attachments[ATTACH_SADDLE];
			if (saddle->nFrames > 0) {
				if (seat) {
					D6Debug("DEEP6: MOUNT SADDLE ATTACH HAS MULTI-RIDERS!", 1);
					continue;
				}
				GraphObj_CalcAttachBase(gMonster[owner].object, ATTACH_SADDLE, position);
			} else
				GraphObj_CalcAttachBase(gMonster[owner].object, seat, position);
		}
		RemOList(rider->object, rider->position);
		VectorCopy(position, rider->position);
		if (mount->status == STATUS_INANIMATE) {
			if (gPCMount[index].steering && abs(VecAngleDif(mount->rotation[1], rider->rotation[1])) > 32)
				MonsterRotate(target, mount->rotation[1]);
		} else {
			VectorCopy(mount->rotation, rider->rotation);
		}
		VectorCopy(mount->matrix[0], rider->matrix[0]);
		VectorCopy(mount->matrix[1], rider->matrix[1]);
		VectorCopy(mount->matrix[2], rider->matrix[2]);
		AddOList(rider->object, rider->position);
		GraphObj_CalcCollBase(rider->object, rider->position);
	}
}

void GetPhysicsFlags(Monster *actor, int *flags, int *changed)
{
	vec3_t sample;
	int area, contents;

	*flags = 0;
	*changed = 0;
	if (actor->motion & MOTION_FLY)
		actor->motion |= MOTION_WASFLYING;
	else
		actor->motion &= ~MOTION_WASFLYING;
	area = InBSPArea(actor->position);
	if (area != -1) {
		actor->object->physFlags &= ~PHYSF_FLOATING;
		VectorCopy(actor->position, sample);
		contents = bsp_getleafcontents(bspListBSP[area], sample);
		if (contents == CONTENTS_WATER) {
			*flags |= MOTION_WATER;
			actor->waterLevel = Collide_BspWaterY(actor->position);
			sample[1] += actor->height * 0.75;
			if (bsp_getleafcontents(bspListBSP[area], sample) == CONTENTS_WATER)
				*flags |= MOTION_UNDERWATER;
		} else if (contents == CONTENTS_LAVA) {
			*flags |= MOTION_WATER;
			actor->waterLevel = Collide_BspWaterY(actor->position);
			actor->object->physFlags |= PHYSF_FLOATING;
			sample[1] = actor->object->collBase[1];
			if (bsp_getleafcontents(bspListBSP[area], sample) == CONTENTS_LAVA)
				*flags |= MOTION_UNDERWATER;
		} else if (contents == CONTENTS_EMPTY) {
			sample[1] -= 32.0f;
			if (bsp_getleafcontents(bspListBSP[area], sample) == CONTENTS_LAVA) {
				*flags |= MOTION_WATER;
				actor->object->physFlags |= PHYSF_FLOATING;
				actor->waterLevel = Collide_BspWaterY(sample);
			}
		}
	} else {
		VectorCopy(actor->position, sample);
		if (Terrain_IsUnderwater(gTerrain, sample, &actor->waterLevel))
			*flags |= MOTION_WATER;
		sample[1] += actor->height * 0.75;
		if (Terrain_IsUnderwater(gTerrain, sample, &actor->waterLevel))
			*flags |= MOTION_UNDERWATER;
	}
	if ((*flags & MOTION_UNDERWATER) != (actor->motion & MOTION_UNDERWATER))
		*changed = 1;
	actor->motion &= ~(MOTION_UNDERWATER | MOTION_WATER);
	actor->motion |= *flags;
}

int IsWaterBelow(const vec3_t position, float *height)
{
	vec3_t at;
	int leaf, bsp = InBSPArea(position);

	if (bsp != -1) {
		VectorCopy(position, at);
		leaf = bsp_getleafcontents(bspListBSP[bsp], at);
		if (leaf == CONTENTS_WATER) {
			*height = Collide_BspWaterY(position);
			return 1;
		}
		if (leaf == CONTENTS_LAVA) {
			*height = Collide_BspWaterY(position);
			return 2;
		}
	} else {
		VectorCopy(position, at);
		if (Terrain_IsUnderwater(gTerrain, at, height))
			return 1;
	}
	return 0;
}

void UpdatePCCamRot(int owner, const vec3_t delta)
{
	PCCamRotation[owner][0] += delta[0];
	PCCamRotation[owner][2] += delta[2];
	if (delta[0] > 0) {
		if (PCCamRotation[owner][0] > PCCAM_MAXPITCH)
			PCCamRotation[owner][0] = PCCAM_MAXPITCH;
	} else if (PCCamRotation[owner][0] < -PCCAM_MAXPITCH) {
		PCCamRotation[owner][0] = -PCCAM_MAXPITCH;
	}
}

void FallDamage(int owner, int magnitude, int area)
{
	int i, member, base, fifth, damage;
	char message[256];

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (!gMonster[member].active || gMonster[member].status ||
		    (gMonster[member].motion & (MOTION_NOGRAVITY | MOTION_LADDER)) ||
		    pc[member].orderOps.banner != pc[owner].orderOps.banner) continue;
		base = magnitude / 1024.0;
		base *= 2;
		if (gSpokeNumber == SPOKE_OUTDOOR0 && (area == 4 || area == 5)) {
			base /= 2;
			if (base > 6)
				base = 6;
		}
		if (HasTrait(member, TRAIT_DEADFALL)) {
			base /= 2;
			if (base < 2)
				continue;
		}
		base -= SkillLevel(&pc[member], SKILL_ATHLETICS);
		fifth = base / 5;
		base -= fifth;
		if (base < 2)
			base = 2;
		if (fifth < 0)
			fifth = 0;
		damage = DamageDice(1, base, fifth);
		if (damage > 0 && DamageMonster(member, damage, -1, message, -1, -1)) {
			sprintf(zStr, combatstr[9], MyName(member), damage);
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
			if (message)
				CombatMessage(0, message, 1000, COLOR_WHITE);
		}
	}
}

#define MONSTER_SOUNDS(owner) (gMonster[owner].definition->sounds)

float MoveInTheWorld(int owner, vec3_t rotation, vec3_t translation)
{
	vec3_t probe;
	int mounted, sequence, ready;
	MoveRequest request;
	int flags, liquid, drop;
	float horizontal;
	int mimic;
	Monster *actor;
	vec3_t old;
	int result;
	GraphObj *wheel;
	float step, deltaY;
	double dy;
	int area, mode, turn, water;
	Monster *rider;
	float distance;
	int running;
	double limit;
	int angle;
	vec3_t delta;
	int index;
	vec3_t zero;
	float surface;
	int changed;

	gMonster[owner].motion &= ~MOTION_PROPEL;
	if (gMonster[owner].mount != -1 && gMonster[gMonster[owner].mount].status == STATUS_INANIMATE) {
		UpdatePCCamRot(owner, rotation);
		rotation[0] = 0;
		rotation[2] = 0;
		Vec3_AddVec3(gMonster[owner].rotation, rotation);
		Monster_UpdateMatrix(&gMonster[owner]);
		return 0;
	}
	if (gPCOrders[owner].action) {
		if (translation[0] != 0 || translation[1] != 0 || translation[2] != 0 || rotation[0] != 0 ||
		    rotation[1] != 0 || rotation[2] != 0)
			ClearPCOrders(owner);
		return 0;
	}
	rider = &gMonster[owner];
	index = owner;
	actor = rider;
	mounted = 0;
	mimic = 0;
	rider->path.destNav = 0;
	rider->path.lastNav = 0;
	rider->path.destTnav = 0;
	rider->path.lastTnav = 0;
	rider->path.linkNav = 0;
	rider->path.waitNav = 0;
	if (rider->mount != -1) {
		index = rider->mount;
		actor = &gMonster[index];
		if (actor->definition) {
			if ((actor->definition->flags & MONREC_MOUNT) && actor->status != STATUS_INANIMATE)
				mounted = 1;
			if (actor->definition->flags & MONREC_WARSHIP)
				mimic = 1;
		}
		gMonster[index].motion &= ~MOTION_PROPEL;
		actor->path.destNav = 0;
		actor->path.lastNav = 0;
		actor->path.destTnav = 0;
		actor->path.lastTnav = 0;
		actor->path.linkNav = 0;
		actor->path.waitNav = 0;
	}
	if (owner < MAX_PC) {
		UpdatePCCamRot(owner, rotation);
		if (actor->object->rot) {
			actor->rotation[0] = 0;
			actor->rotation[2] = 0;
		} else {
			actor->rotation[0] = PCCamRotation[owner][0];
			actor->rotation[2] = PCCamRotation[owner][2];
		}
	} else if (actor->object->rot) {
		actor->rotation[0] = 0;
		actor->rotation[2] = 0;
	} else {
		actor->rotation[0] += rotation[0];
		actor->rotation[2] += rotation[2];
	}
	rotation[0] = 0;
	rotation[2] = 0;
	if (translation[0] != 0 || translation[1] != 0 || translation[2] != 0 || rotation[1] != 0)
		rider->faceTarget = -1;
	if (rider->faceTarget != -1 &&
	    (actor->mode == MODE_MOVE || FaceMyTarget(index, rider->faceTarget) >= 0))
		rider->faceTarget = -1;
	if (actor->object->rot) {
		WarshipRotate(index, actor->rotation[1] + rotation[1]);
		if ((actor->definition->flags & MONREC_WARSHIP) && (wheel = actor->object->attachments[ATTACH_HELMET])) {
			wheel->rotation[0] = 0;
			wheel->rotation[1] = 0;
			wheel->rotation[2] = actor->rotation[1];
			GraphObj_UpdateMatrix(wheel);
		}
	} else {
		Vec3_AddVec3(actor->rotation, rotation);
		Monster_UpdateMatrix(actor);
	}
	VectorCopy(actor->position, old);
	GetPhysicsFlags(actor, &flags, &changed);
	if (changed)
		gPartyU[owner] = 1;
	running = 0;
	if (player_run) {
		running = 1;
		if ((gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) &&
		    (actor->object->physFlags & PHYSF_JUMPING))
			running = 0;
		if (flags)
			running = 0;
		if (running)
			VectorScale(translation, 2.0, translation);
	}
	if (OKHasTrait(owner, TRAIT_MERCURYSHEEL))
		VectorScale(translation, 1.2, translation);
	Vec3_MulMat3(translation, actor->matrix);
	Vec3_AddVec3(actor->position, translation);
	if (translation[1] < 0) {
		dy = fabs(translation[1]);
		if (fabs(translation[0]) < dy && fabs(translation[2]) < dy)
			actor->motion |= MOTION_DESCEND;
	}
	mode = MOVEMODE(gMonster[index]);
	if (mode != MOVEMODE_WALK && fabs(translation[1]) + fabs(translation[0]) + fabs(translation[2]) >= 1)
		actor->motion |= MOTION_PROPEL;
	actor->rotation[0] = 0;
	actor->rotation[2] = 0;
	if (mode == MOVEMODE_FLY) {
		VectorCopy(actor->position, probe);
		D6_AdjustBase(gTerrain, probe, FLY_HEIGHT);
		if (actor->position[1] > probe[1] + FLY_HEIGHT) {
			if (old[1] <= probe[1] + FLY_HEIGHT + 512.0) {
				actor->position[1] = probe[1] + FLY_HEIGHT;
				actor->position[1] -= 1.0;
			} else {
				actor->position[1] -= g_sysframetime * 1024.0;
				limit = probe[1] + FLY_HEIGHT;
				if (actor->position[1] < limit)
					actor->position[1] = limit;
			}
		}
	}
	VectorSubtract(actor->position, old, actor->velocity);
	request.object = actor->object;
	VectorCopy(old, request.old);
	request.stepHeight = MOVE_STEPHEIGHT;
	request.flags = MOVEF_SLIDE | MOVEF_PHYSICS;
	world_move(&request);
	result = request.status;
	if (gMultiPlayer && gController)
		NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
	vc_dobob = !(result & COLLIDE_WALL);
	if (index != owner)
		SetMonsterMount(index, gMonster[index].mountSlot);
	else
		GatherAmmoInRadius(index, actor->position, 768);
	Vec3_SubVec3Copy(actor->position, old, delta);
	deltaY = delta[1];
	if (owner < MAX_PC)
		VectorCopy(delta, gPCAOPDeltaMove[owner]);
	if (mode == MOVEMODE_FLY)
		delta[1] = 0;
	else if (delta[1] < 0)
		delta[1] = 0;
	distance = VectorMagnitude(delta);
	delta[1] = 0;
	horizontal = VectorMagnitude(delta);
	area = InBSPArea(actor->position);
	VectorCopy(actor->position, probe);
	D6_AdjustBase(gTerrain, probe, 0);
	surface = 0;
	liquid = IsWaterBelow(probe, &surface);
	if (liquid && surface + 1512.0 >= gMonster[owner].position[1]) {
		if (liquid == 2)
			gNewMoveSFX = SFX_LAVAPOOL;
		else if ((int)(gMonster[owner].position[1] + gMonster[owner].height - actor->waterLevel) < 0) {
			if (gSpokeNumber == SPOKE_SUNKEN) {
				gNewMoveSFX = -1;
				if (!gRiggTimer)
					gRiggTimer = RIGG_DELAY + Random(RIGG_DELAY);
				else if (gRiggTimer > g_frameMS)
					gRiggTimer -= g_frameMS;
				else {
					gRiggTimer = RIGG_DELAY + Random(RIGG_DELAY);
					NetMsg_SFX_Ex(SFX_SWIM_UNDERWATER_LOOP, SFXKIND_MONSTER, owner, 0);
				}
			} else
				gNewMoveSFX = SFX_SWIM_UNDERWATER_LOOP;
		} else {
			if (gNewMoveSFX == SFX_SWIM_UNDERWATER_LOOP)
				NetMsg_SFX_Ex(pc[owner].gender == GENDER_FEMALE ? SFX_FEMALE_TIREDBREATHING1 : SFX_MALE_TIREDBREATHING2,
				    SFXKIND_MONSTER, owner, 0);
			if (mimic) {
				gNewMoveSFX = SFX_SHIP_AMBIENT_6;
				if (!gRiggTimer)
					gRiggTimer = RIGG_DELAY + Random(RIGG_DELAY);
				else if (gRiggTimer > g_frameMS)
					gRiggTimer -= g_frameMS;
				else {
					gRiggTimer = RIGG_DELAY + Random(RIGG_DELAY);
					NetMsg_SFX_Ex(SFX_WOOD_RIGGING_1, SFXKIND_MONSTER, owner, 0);
				}
			} else
				gNewMoveSFX = area != -1 ? SFX_SWIM : SFX_SWIMMING_LOOP;
		}
	} else if (mounted && distance >= 16) {
		if (running)
			gNewMoveSFX = SFX_HORSE_RUN_LOOP;
		else
			gNewMoveSFX = SFX_HORSE_WALK_LOOP;
	} else if (running && horizontal >= 16) {
		gNewMoveSFX = SFX_RUN_B1S1B2S2 + (area == -1);
		if (!gPantTimer)
			gPantTimer = PANT_DELAY + Random(PANT_DELAY);
		else if (gPantTimer > g_frameMS)
			gPantTimer -= g_frameMS;
		else {
			gPantTimer = PANT_DELAY + Random(PANT_DELAY);
			NetMsg_SFX_Ex(pc[owner].gender == GENDER_FEMALE ? SFX_FEMALE_TIREDBREATHING1 : SFX_MALE_TIREDBREATHING2,
			    SFXKIND_MONSTER, owner, 0);
		}
	} else {
		gNewMoveSFX = -1;
		gRiggTimer = 0;
		if (gPantTimer) {
			gPantTimer = 0;
			if (Random(2))
				NetMsg_SFX_Ex(pc[owner].gender == GENDER_FEMALE ? SFX_FEMALE_TIREDBREATHING1 : SFX_MALE_TIREDBREATHING2,
				    SFXKIND_MONSTER, owner, 0);
		}
	}
	if (gMoveSFX != gNewMoveSFX) {
		if (gMoveSFXDup >= 0) {
			Audio__WaveStopDup(sfxHandle[gMoveSFX], gMoveSFXDup);
			gMoveSFXDup = -1;
		}
		gMoveSFX = gNewMoveSFX;
		if (gMoveSFX != -1) {
			zero[0] = 0;
			zero[1] = 0;
			zero[2] = 0;
			gMoveSFXDup = Audio__WavePlay_Ex(sfxHandle[gMoveSFX], 1, SFXKIND_MONSTER, owner, zero);
		}
	}
	if (mode != MOVEMODE_WALK || (actor->motion & MOTION_WATER)) {
		if ((actor->motion & MOTION_WATER) && (actor->flags & MONF_FALLING))
			NetMsg_SFX_Ex(SFX_SPLASH, SFXKIND_POINT, -1, actor->position);
		actor->fallStart = 0;
		gScreamFlag = 0;
		actor->flags &= ~MONF_FALLING;
	}
	if (actor->flags & MONF_FALLING) {
		if (actor->motion & (MOTION_NOGRAVITY | MOTION_LADDER))
			actor->fallStart = actor->position[1];
		drop = actor->fallStart - (int)actor->position[1];
		if (drop < 0)
			drop = 0;
		if (drop >= 1024 && gScreamFlag) {
			NetMsg_SFX_Ex(SFX_GROUP_DEATH, SFXKIND_MONSTER, owner, 0);
			gScreamFlag = 0;
		}
		if (actor->object->physFlags & PHYSF_ONGROUND) {
			actor->flags &= ~MONF_FALLING;
			gScreamFlag = 0;
			if (drop >= FALL_HEIGHT) {
				NetMsg_SFX_Ex(SFX_FALL_2 + (area == -1), SFXKIND_POINT, -1, actor->position);
				if (drop >= FALL_DAMAGEHEIGHT)
					FallDamage(owner, drop, area);
			}
			actor->fallStart = 0;
		}
	} else {
		gScreamFlag = 0;
		if (mode == MOVEMODE_WALK && deltaY <= 0 && actor->object->velocity > 0 &&
		    !(actor->object->physFlags & PHYSF_ONGROUND)) {
			drop = actor->position[1] - probe[1];
			if (drop < 0)
				drop = 0;
			if (drop > FALL_HEIGHT) {
				if (liquid) {
					water = actor->position[1] - surface;
					if (water < 0)
						water = 0;
					if (water < FALL_HEIGHT)
						actor->fallStart = 0;
					else {
						actor->fallStart = actor->position[1];
						actor->flags |= MONF_FALLING;
						if (water > FALL_DAMAGEHEIGHT)
							gScreamFlag = 1;
					}
				} else {
					actor->fallStart = actor->position[1];
					actor->flags |= MONF_FALLING;
					if (drop >= FALL_DAMAGEHEIGHT)
						gScreamFlag = 1;
				}
			} else
				actor->fallStart = 0;
		}
	}
	if (distance >= 8) {
		scam_SetBehavior(SCAM_NAVIGATE);
		if (actor->mode == MODE_READY) {
			actor->mode = MODE_MOVE;
			actor->nextMode = MODE_MOVE;
			actor->action = MOVE_WALK;
			actor->timer = 0;
			StartWalk(index);
		}
		if (actor->mode == MODE_MOVE && (Anim_ISReady(actor->sequence) || changed)) {
			actor->nextMode = MODE_MOVE;
			actor->action = MOVE_WALK;
			StartWalk(index);
		}
		if (actor->action == MOVE_WALK) {
			if (running) {
				actor->action = MOVE_RUN;
				StartRun(index);
			}
		} else if (actor->action == MOVE_RUN && !running) {
			actor->action = MOVE_WALK;
			StartWalk(index);
		}
		if (index == owner) {
			if (flags & MOTION_UNDERWATER) {
				if (gMonster[index].position[1] + gMonster[index].height <
				    gMonster[index].waterLevel) {
					angle = PCCamRotation[owner][0];
					turn = VecAngleDif(PCSwimRot[owner], angle + 192.0);
					step = g_frameMS * 16.0 / gUPDFreq;
					if (turn > 0) {
						if (step > turn)
							step = turn;
						PCSwimRot[owner] -= step;
					} else if (turn < 0) {
						step = -step;
						if (step < turn)
							step = turn;
						PCSwimRot[owner] -= step;
					}
				} else {
					PCSwimRot[owner] -= g_frameMS * 32.0 / gUPDFreq;
					if (PCSwimRot[owner] < 0)
						PCSwimRot[owner] = 0;
				}
				if (PCSwimRot[owner] < 0)
					PCSwimRot[owner] = 0;
				else if (PCSwimRot[owner] > ANGLE_180 - 1)
					PCSwimRot[owner] = ANGLE_180 - 1;
			} else if (PCSwimRot[owner] != 0) {
				PCSwimRot[owner] -= g_frameMS * 128.0 / gUPDFreq;
				if (PCSwimRot[owner] < 0)
					PCSwimRot[owner] = 0;
			}
		}
	} else {
		if (actor->mode == MODE_MOVE) {
			actor->mode = MODE_READY;
			actor->nextMode = MODE_READY;
			actor->action = MOVE_WALK;
			actor->timer = 0;
			IntrMonsterAnimSet(index, Anim_Ready(index, ASET_READY), -1, -1, -1);
		}
		if (actor->mode == MODE_READY) {
			ready = Anim_Ready(index, ASET_READY);
			sequence = actor->sequence;
			if (sequence != ready || changed)
				IntrMonsterAnimSet(index, Anim_Ready(index, ASET_READY), -1, -1, -1);
		}
		if (index == owner) {
			if (PCSwimRot[owner] != 0) {
				if (flags & MOTION_UNDERWATER) {
					PCSwimRot[owner] -= g_frameMS * 32.0 / gUPDFreq;
					if (PCSwimRot[owner] < 0)
						PCSwimRot[owner] = 0;
				} else {
					PCSwimRot[owner] -= g_frameMS * 128.0 / gUPDFreq;
					if (PCSwimRot[owner] < 0)
						PCSwimRot[owner] = 0;
				}
			}
		}
	}
	return distance;
}

int IAmFacingTarget(int owner, int target)
{
	int direction = gMonster[owner].rotation[1];
	int angle = VecAngle(gMonster[owner].position[0], gMonster[owner].position[2],
	    gMonster[target].position[0], gMonster[target].position[2]);

	return abs(VecAngleDif(direction, angle)) < SIGHT_ANGLE;
}

void SetMonsterShadow(int owner)
{
	int shadow;

	if (gMonster[owner].definition)
		shadow = gMonster[owner].definition->shadow;
	else
		shadow = 0;
	gMonster[owner].object->shadow = shadow;
	if (shadow != SHADOW_NONE)
		Set_ShadowTexture(shadow);
}

void LoadMonsterToPC(int owner)
{
	Monster *actor = &gMonster[owner];

	pc[owner].maxHP = actor->maxHP;
	pc[owner].currentHP = actor->currentHP;
	pc[owner].fatigue = actor->fatigue;
	pc[owner].attack = actor->attack;
	pc[owner].parry = actor->parry;
	pc[owner].armor = actor->armor;
	pc[owner].shield = actor->shield;
	pc[owner].status = actor->status;
	memcpy(pc[owner].affliction, actor->affliction, sizeof(pc[owner].affliction));
}

void LoadPCToMonster(int owner)
{
	Monster *actor = &gMonster[owner];

	actor->maxHP = pc[owner].maxHP;
	actor->currentHP = pc[owner].currentHP;
	actor->fatigue = pc[owner].fatigue;
	actor->attack = pc[owner].attack;
	actor->parry = pc[owner].parry;
	actor->armor = pc[owner].armor;
	actor->shield = pc[owner].shield;
	actor->status = pc[owner].status;
	memcpy(actor->affliction, pc[owner].affliction, sizeof(pc[owner].affliction));
	memcpy(actor->ability, pc[owner].ability, sizeof(actor->ability));
	memcpy(actor->resist, pc[owner].adjustedResist, sizeof(actor->resist));
	actor->phaseTime = pc[owner].rampUp;
}

void InitPCToMonster(int owner)
{
	Monster *m = &gMonster[owner];

	m->monsterId = 0;
	m->flags = 0;
	m->velocity[0] = 0;
	m->velocity[1] = 0;
	m->velocity[2] = 0;
	m->offset[0] = 0;
	m->offset[1] = 0;
	m->offset[2] = 0;
	m->unk_0294 = 0;
	m->height = 1536;
	m->floor = 0;
	m->sinkTimer = 0;
	m->removeTimer = 0;
	m->fadeDir = 0;
	m->fadeLevel = 0;
	m->fadeTimer = 0;
	m->fadeDelay = 0;
	m->mount = -1;
	m->mountSlot = -1;
	m->speed = pc[owner].speed;

	m->count = 0;
	memset(m->effect, 0, sizeof(m->effect));
	memset(m->strength, 0, sizeof(m->strength));
	memset(m->duration, 0, sizeof(m->duration));
	m->woundCount = 0;
	m->hitMod = 0;
	m->dodgeMod = 0;
	m->armorMod = 0;
	m->damageMod = 0;
	m->attractMod = 0;
	m->speedMod = 0;
	m->enchantFlags = 0;

	memcpy(m->ability, pc[owner].ability, sizeof(pc[owner].ability));
	memcpy(m->resist, pc[owner].adjustedResist, sizeof(pc[owner].adjustedResist));
	m->maxHP = pc[owner].maxHP;
	m->currentHP = pc[owner].currentHP;
	m->fatigue = pc[owner].fatigue;
	m->attack = pc[owner].attack;
	m->parry = pc[owner].parry;
	m->armor = pc[owner].armor;
	m->shield = pc[owner].shield;
	m->phaseTime = pc[owner].rampUp;
	m->phaseAdjustment = 0;
	m->status = pc[owner].status;
	m->experience = 0;
	m->maxAir = GetMaxAirSupply(owner, pc[owner].ability[ABILITY_FORTITUDE]);
	RefreshAirSupply(owner);

	m->form = FORM_NORMAL;
	memcpy(m->affliction, pc[owner].affliction, sizeof(m->affliction));
	m->npcId = 0;
	m->npc = 0;

	m->position[0] = 0;
	m->position[1] = 0;
	m->position[2] = 0;
	m->rotation[0] = 0;
	m->rotation[1] = 0;
	m->rotation[2] = 0;
	Monster_UpdateMatrix(m);
	AddOList(m->object, m->position);
	GraphObj_CalcCollBase(m->object, m->position);
	if (m->status < STATUS_DEAD) {
		m->mode = MODE_READY;
		m->nextMode = MODE_READY;
		m->action = 0;
		m->animation = ASET_READY;
		m->timer = 0;
	} else {
		m->mode = MODE_DEATH;
		m->nextMode = MODE_DEATH;
		m->action = 0;
		m->animation = ASET_DEADDOWN;
		m->timer = 0;
		m->sequence = ASET_DEADDOWN;
		m->object->frame = m->object->model->sequences[m->sequence].first;
		m->queue[0] = -1;
	}

	m->target = -1;
	m->inCombat = 0;
	m->regrowItem = 0;
	m->blockedBy = -1;
	m->blockCount = 0;
	m->path.timer = 0;
	m->path.waitTime = 0;
	m->path.destNav = 0;
	m->path.lastNav = 0;
	m->path.destTnav = 0;
	m->path.lastTnav = 0;
	m->path.linkNav = 0;
	m->path.waitNav = 0;
	m->movement = m->speed * 16 * 2;
	m->goal[0] = m->position[0];
	m->goal[2] = m->position[2];
	m->goal[1] = m->position[1] + m->object->model->height;
	SetPCCostume(owner, owner + MAX_MONMODEL);
	m->motion = 0;
}

int GetMonWeaponType(int owner, int item)
{
	long i;
	int slot;

	if (gMonster[owner].definition) {
		for (i = 0; i < MAX_MONGEAR; i++) {
			slot = -1;
			switch (gMonster[owner].definition->gear[i].type) {
			case GEAR_WEAPON: slot = EQUIP_PRIMARY; break;
			case GEAR_SECOND: slot = EQUIP_SECONDARY; break;
			case GEAR_RANGED: slot = EQUIP_ALTERNATE; break;
			}
			if (slot != -1 && item == gMonster[owner].definition->gear[i].item)
				return slot;
		}
	}
	return 0;
}

void ResetMonsterWeapon(int owner)
{
	int i, item, slot;

	if (owner < MAX_PC)
		return;
	gMonster[owner].equipment[EQUIP_PRIMARY] = 1;
	gMonster[owner].equipment[EQUIP_SECONDARY] = -1;
	gMonster[owner].equipment[EQUIP_ALTERNATE] = -1;
	if (gMonster[owner].definition) {
		for (i = 0; i < MAX_MONGEAR; i++) {
			slot = -1;
			switch (gMonster[owner].definition->gear[i].type) {
			case GEAR_WEAPON: slot = EQUIP_PRIMARY; break;
			case GEAR_SECOND: slot = EQUIP_SECONDARY; break;
			case GEAR_RANGED: slot = EQUIP_ALTERNATE; break;
			}
			if (slot != -1) {
				item = gMonster[owner].definition->gear[i].item;
				if (item && !(Item[item].flags & ITEM_ATTACH))
					gMonster[owner].equipment[slot] = item;
			}
		}
	}
}

void MakeMonAttachList(const MonRec *definition, i16 *items)
{
	i16 byType[GEAR_NUMOF];
	int slot, count;
	long i;

	for (i = 0; i < GEAR_NUMOF; i++)
		byType[i] = -1;
	count = 0;
	for (i = 0; i < MAX_MONGEAR; i++) {
		if (definition->gear[i].type && Random(100) < definition->gear[i].chance) {
			slot = byType[definition->gear[i].type];
			if (slot == -1)
				slot = count++;
			items[slot] = definition->gear[i].item;
			byType[definition->gear[i].type] = slot;
		}
	}
}

void SetMonEquipment(int owner, const i16 *items)
{
	Monster *actor = &gMonster[owner];
	int helmet = 0, hair = HAIR_SHORT, item, type;
	MonRec *def = gMonster[owner].definition;
	long i;

	FreeMonsterAttachments(owner);
	actor->equipment[EQUIP_PRIMARY] = 1;
	actor->equipment[EQUIP_SECONDARY] = -1;
	actor->equipment[EQUIP_ALTERNATE] = -1;
	actor->equipment[EQUIP_ALTERNATE2] = -1;
	actor->quiver = -1;
	actor->shield = 0;
	if (def && (def->flags & MONREC_WARSHIP)) {
		LoadShipWheelAttachObject(ITEMMDL_WARSHIPWHEEL, actor->object, ATTACH_HELMET, owner);
	} else {
		for (i = 0; i < ATTACH_NUMOF; i++) {
			item = items[i];
			if (item) {
				if (Item[item].type == ITEMTYPE_ARMOR) {
					if (Item[item].subtype == ARMORTYPE_HELM && (Item[item].flags & ITEM_ATTACH)) {
						LoadAttachItemObject(Item[item].model, owner, ATTACH_HELMET, item);
						actor->object->helmData = GetHelmData(actor->definition->model, Item[item].helmType);
						helmet = 1;
						if (actor->object->helmData) {
							hair = actor->object->helmData->hair;
							actor->object->helmData->hair = ATTACH_HELMET;
						}
					}
				} else if (Item[item].type == ITEMTYPE_WEAPON) {
					type = GetMonWeaponType(owner, item);
					if (Item[item].flags & ITEM_2NDHAND) {
						actor->equipment[type] = item;
						if (Item[item].flags & ITEM_ATTACH)
							LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_L, item);
					} else {
						actor->equipment[type] = item;
						if (type == EQUIP_PRIMARY && (Item[item].flags & ITEM_ATTACH))
							LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_R, item);
					}
				} else if (Item[item].type == ITEMTYPE_AMMO) {
					actor->quiver = item;
				} else if (Item[item].type == ITEMTYPE_SHIELD) {
					actor->shield += Item[item].armor;
					if (Item[item].flags & ITEM_ATTACH)
						LoadAttachItemObject(Item[item].model, owner, ATTACH_SHIELD, item);
				} else if (Item[item].type == ITEMTYPE_KEY || !Item[item].type) {
					if (!gMonster[owner].object->attachments[ATTACH_SWORD_L])
						LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_L, item);
				} else if (Item[item].type == ITEMTYPE_LIGHT) {
					if (!gMonster[owner].object->attachments[ATTACH_SWORD_L])
						LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_L, item);
				}
			}
		}
		if (def->flags & MONREC_EYES)
			TwiddleEyes(actor->object, EYES_OPEN);
		if ((def->flags & MONREC_HAIR) || (def->flags & MONREC_SHORTHAIR)) {
			if (def->clan == CLAN_GOURK || def->clan == CLAN_WHISKAH || def->clan == CLAN_RATLING) {
				if (helmet) {
					TwiddleHair(actor->object, HAIR_NONE);
					TwiddleHair(actor->object, hair);
				} else {
					TwiddleHair(actor->object, HAIR_LONG);
					if (def->clan == CLAN_GOURK)
						GraphObj_HidePolys(actor->object, HAIR_LONG2, 1);
				}
			} else if (def->overlays[ARMORTYPE_HEAD]) {
				TwiddleHair(actor->object, HAIR_COVERED);
			} else if (helmet) {
				TwiddleHair(actor->object, (def->flags & MONREC_SHORTHAIR) ? HAIR_COVERED : hair);
			} else {
				TwiddleHair(actor->object, (def->flags & MONREC_SHORTHAIR) ? HAIR_SHORT : HAIR_LONG);
			}
		}
	}
}

void MakeMonInventory(Monster *actor, MonRec *definition)
{
	int i, count = 0;
	TreasureRec *table;

	memset(actor->inventory, 0, sizeof(actor->inventory));
	table = definition->treasure;
	if (table) {
		for (i = 0; i < MAX_TREASURE && count < MAX_MONITEM; i++) {
			if (table[i].type && Random(100) < table[i].chance) {
				switch (table[i].type) {
				case TREASURE_GOLD:
					actor->inventory[count++] = DiceRoll(table[i].result.dice);
					break;
				case TREASURE_ITEM:
					actor->inventory[count++] = DiceRoll(table[i].result.dice);
					break;
				case TREASURE_LIST:
					actor->inventory[count++] = GetTreasureListItem(table[i].result.choices,
					    table[i].chance1, table[i].chance2);
					break;
				case TREASURE_EXP:
					break;
				case 5:
					break;
				}
			}
		}
	}
	if (count < MAX_MONITEM) {
		table = definition->stealTreasure;
		if (table) {
			for (i = 0; i < MAX_TREASURE && count < MAX_MONITEM; i++) {
				if (table[i].type && Random(100) < table[i].chance) {
					switch (table[i].type) {
					case TREASURE_GOLD:
						actor->inventory[count++] = -DiceRoll(table[i].result.dice);
						break;
					case TREASURE_ITEM:
						actor->inventory[count++] = -DiceRoll(table[i].result.dice);
						break;
					case TREASURE_LIST:
						actor->inventory[count++] = -GetTreasureListItem(table[i].result.choices,
						    table[i].chance1, table[i].chance2);
						break;
					case TREASURE_EXP:
						break;
					case 5:
						break;
					}
				}
			}
		}
	}
}

void InitMONSToMonster(int owner, const vec3_t position, const vec3_t rotation, int id)
{
	Monster *m = &gMonster[owner];
	const MonRec *initial = gMonster[owner].definition;
	int value, model;

	m->monsterId = id;
	m->flags = 0;
	m->velocity[0] = 0;
	m->velocity[1] = 0;
	m->velocity[2] = 0;
	m->spellCycle = 0;
	m->offset[0] = 0;
	m->offset[1] = 0;
	m->offset[2] = 0;
	m->unk_0294 = 0;
	m->height = CalcModelHeight(m->object->model, 0);
	model = m->definition->model;
	if (model == MONMDL_NAGA) {
		m->height = 1400;
		m->object->model->height = 700;
	}
	if (model == MONMDL_OGRE || model == MONMDL_OGREFEM || model == MONMDL_OGREQUEEN) {
		m->height = 1400;
		m->object->model->height = 700;
	}
	if (model == MONMDL_DRAGONSLIDE)
		m->height = 256;
	m->floor = 0;
	m->sinkTimer = 0;
	m->removeTimer = 0;
	m->fadeDir = 0;
	m->fadeLevel = 0;
	m->fadeTimer = 0;
	m->fadeDelay = 0;
	m->mount = -1;
	m->mountSlot = -1;
	m->speed = initial->speed;

	m->count = 0;
	memset(m->effect, 0, sizeof(m->effect));
	memset(m->strength, 0, sizeof(m->strength));
	memset(m->duration, 0, sizeof(m->duration));
	m->woundCount = 0;
	m->hitMod = 0;
	m->dodgeMod = 0;
	m->armorMod = 0;
	m->damageMod = 0;
	m->attractMod = 0;
	m->speedMod = 0;
	m->enchantFlags = 0;

	memcpy(m->ability, initial->ability, sizeof(initial->ability));
	memcpy(m->resist, initial->resist, sizeof(initial->resist));
	value = DiceRoll(initial->hp);
	if (value >= MAX_MONHP)
		m->maxHP = MAX_MONHP - 500 + Random(500);
	else
		m->maxHP = value;
	if (!(initial->flags & MONREC_FAUNA) && !initial->npc) {
		if (gMonsterDifficulty == DIFFICULTY_EASY) {
			if (m->maxHP > 3) {
				value = 3 * m->maxHP / 4;
				if (value > 0)
					m->maxHP = value;
			}
		} else if (gMonsterDifficulty == DIFFICULTY_HARD) {
			value = 3 * m->maxHP / 2;
			if (value < MAX_MONHP)
				m->maxHP = value;
			else {
				value = MAX_MONHP - 500 + Random(500);
				if (m->maxHP < value)
					m->maxHP = value;
			}
		}
	}
	m->currentHP = m->maxHP;
	m->fatigue = 0;
	m->attack = initial->attack;
	m->parry = initial->parry;
	m->armor = initial->armor;
	m->shield = 0;
	m->phaseTime = initial->phaseTime;
	m->phaseAdjustment = 0;
	m->experience = initial->experience;
	if (!(initial->flags & MONREC_FAUNA) && !initial->npc) {
		if (gMonsterDifficulty == DIFFICULTY_EASY) {
			m->attack -= 2;
			m->parry -= 2;
			m->armor -= 2;
			m->phaseTime = 4 * m->phaseTime / 3;
			value = 4 * m->experience / 5;
			if (value > 6)
				m->experience = value;
		} else if (gMonsterDifficulty == DIFFICULTY_HARD) {
			m->attack += 2;
			m->parry += 2;
			m->armor += 2;
			m->phaseTime = 3 * m->phaseTime / 4;
			m->experience = 5 * m->experience / 4;
			m->speed = 4 * m->speed / 3;
		}
	}
	m->maxAir = GetMaxAirSupply(owner, 2 * initial->ability[ABILITY_FORTITUDE]);
	RefreshAirSupply(owner);

	m->form = FORM_NORMAL;
	m->status = STATUS_OK;
	if (m->definition->flags & MONREC_FAUNA)
		m->flags |= MONF_PEACEFUL | MONF_FAUNA;
	if (m->definition->type == MONTYPE_STONE) {
		m->status = STATUS_INANIMATE;
		m->flags |= MONF_PEACEFUL | MONF_INVULNERABLE;
	}
	if (m->definition->type == MONTYPE_ROCK)
		m->flags |= MONF_INVULNERABLE;
	if (m->definition->type == MONTYPE_ENCHANT) {
		m->status = STATUS_INANIMATE;
		m->flags |= MONF_INVULNERABLE;
	}
	if ((m->definition->flags & MONREC_MOUNT) || (m->definition->flags & MONREC_WARSHIP) ||
	    (m->definition->flags & MONREC_RAFT) || (m->definition->flags & MONREC_SHIPWRECK) || m->definition->type == MONTYPE_DIETY)
		m->flags |= MONF_PEACEFUL | MONF_INVULNERABLE;
	if (m->status == STATUS_INANIMATE && (m->definition->flags & MONREC_MOUNT))
		m->flags |= MONF_INANIMATE;
	if (m->definition->flags & MONREC_FLIER)
		m->flags |= MONF_FLIER;
	if (m->definition->flags & MONREC_HIGHFLIER)
		m->flags |= MONF_HIGHFLIER;
	memset(m->affliction, 0, sizeof(m->affliction));
	m->npcId = initial->npc;
	m->npc = 0;
	memcpy(m->mana, initial->mana, sizeof(m->mana));

	VectorCopy(position, m->position);
	VectorCopy(rotation, m->rotation);
	Monster_UpdateMatrix(m);
	m->mode = MODE_READY;
	m->nextMode = MODE_READY;
	m->action = 0;
	m->animation = ASET_READY;
	m->timer = 0;

	m->target = -1;
	m->inCombat = 0;
	m->regrowItem = 0;
	m->blockedBy = -1;
	m->blockCount = 0;
	m->path.timer = 0;
	m->path.waitTime = 0;
	m->path.destNav = 0;
	m->path.lastNav = 0;
	m->path.destTnav = 0;
	m->path.lastTnav = 0;
	m->path.linkNav = 0;
	m->path.waitNav = 0;
	m->movement = m->speed * 16 * 2;
	m->goal[0] = m->position[0];
	m->goal[2] = m->position[2];
	m->goal[1] = m->position[1] + m->object->model->height;
	m->motion = 0;
	if (m->definition->flags & MONREC_FLY)
		m->motion |= MOTION_FLY;
}

void SetMonsterGraphObject(int owner)
{
	GraphObj *object;
	vec3_t offset;
	float pitch;
	int yaw, halfHeight, mask;

	if (gMonster[owner].flags & MONF_VANISHED)
		return;
	object = gMonster[owner].object;
	VectorCopy(gMonster[owner].position, object->position);
	VectorCopy(gMonster[owner].rotation, object->rotation);
	if (object->rot) {
		object->rotation[0] = 0;
		object->rotation[2] = 0;
	}

	if (owner < MAX_PC && g_SwimRot_ENABLE) {
		if (PCSwimRot[owner]) {
			yaw = (int)object->rotation[1] & ANGLE_MASK;
			halfHeight = gMonster[owner].height / 2;
			object->rotation[0] += PCSwimRot[owner];
			pitch = halfHeight * PCSwimRot[owner] / 256.0;
			object->position[1] += 1.5 * pitch;
			if (pitch > halfHeight)
				pitch = halfHeight - (pitch - halfHeight);
			object->position[0] -= pitch * gSin[yaw];
			object->position[2] -= pitch * gCos[yaw];
		}
	} else if (gMonster[owner].flags & MONF_ENTRY) {
		Vec3_AddVec3(object->position, gMonster[owner].offset);
	}

	GraphObj_UpdateMatrix(object);
	if (!object->rot) {
		mask = 0;
		if (gMonster[owner].mode == MODE_MOVE ||
		    gMonster[owner].sequence == Anim_Walk(owner, ASET_WALKLOOP))
			mask = 4;
		GraphObj_ApplyFrameTransforms(object, offset, mask);
		object->position[0] += offset[0];
		object->position[2] += offset[2];
		object->position[1] += offset[1];
	}
	Terrain_MoveObject(gTerrain, gMonster[owner].object, gMonster[owner].position);
}

void TwiddleHair(GraphObj *object, int style)
{
	int i, end = HIDEGROUP_EYES;

	if (object->model->parts->nGroups < end)
		end = object->model->parts->nGroups;
	for (i = HIDEGROUP_HAIR; i < end; i++)
		GraphObj_HidePolys(object, i, 0);
	if (style >= HIDEGROUP_HAIR && style < end)
		GraphObj_HidePolys(object, style, 1);
}

void TwiddleEyes(GraphObj *object, int style)
{
	int i, end = 9;

	if (object->model->parts->nGroups < end)
		end = object->model->parts->nGroups;
	for (i = HIDEGROUP_EYES; i < end; i++)
		GraphObj_HidePolys(object, i, 0);
	if (style >= HIDEGROUP_EYES && style < end)
		GraphObj_HidePolys(object, style, 1);
}

void FreeMonsterAttachments(int owner)
{
	int i, count;
	GraphObj *child;

	if (gMonster[owner].object->helmData) {
		free(gMonster[owner].object->helmData);
		gMonster[owner].object->helmData = 0;
	}
	count = gMonster[owner].object->model->nAttachments;
	for (i = 0; i < count; i++) {
		child = gMonster[owner].object->attachments[i];
		if (child) {
			GraphObj_UnAttachObject(gMonster[owner].object, i);
			GraphObj_Free(child);
			gMonster[owner].object->attachments[i] = 0;
		}
	}
}

void SetPCCostume(int owner, int cache)
{
	u8 overlays[MAX_OVERLAY];
	long i;
	int item, hair, helmet;

	memset(overlays, 0, sizeof(overlays));
	Model_ResetTextures(gModelPtr[cache], gModelPtr[cache]->parts);
	FreeMonsterAttachments(owner);
	helmet = 0;
	hair = HAIR_SHORT;
	if (pc[owner].npcFlags[NPC_CETUDE3] & (1 << NPCFLAG_CETPOSSESSED)) {
		LoadAttachItemObject(Item[ITEMID_CETSPOSSESSION].model, owner, ATTACH_HELMET, ITEMID_CETSPOSSESSION);
		gMonster[owner].object->helmData = GetHelmData(MyPCModel(owner), Item[ITEMID_CETSPOSSESSION].helmType);
		helmet = 1;
		if (gMonster[owner].object->helmData) {
			hair = gMonster[owner].object->helmData->hair;
			gMonster[owner].object->helmData->hair = ATTACH_HELMET;
		}
	}

	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		item = pc[owner].inventory[i].id;
		if (item && (pc[owner].inventory[i].flags & INV_EQUIPPED)) {
			if (Item[item].type == ITEMTYPE_ARMOR) {
				if (Item[item].subtype == ARMORTYPE_HELM) {
					if (!helmet && (Item[item].flags & ITEM_ATTACH)) {
						LoadAttachItemObject(Item[item].model, owner, ATTACH_HELMET, item);
						gMonster[owner].object->helmData =
						    GetHelmData(MyPCModel(owner), Item[item].helmType);
						helmet = 1;
						if (gMonster[owner].object->helmData) {
							hair = gMonster[owner].object->helmData->hair;
							gMonster[owner].object->helmData->hair = ATTACH_HELMET;
						}
					}
				} else
					overlays[Item[item].subtype] = Item[item].overlay;
			} else if (Item[item].type == ITEMTYPE_WEAPON) {
				if (Item[item].flags & ITEM_ATTACH) {
					if (Item[item].flags & ITEM_2NDHAND)
						LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_L, item);
					else if (i == pc[owner].equipment[EQUIP_PRIMARY])
						LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_R, item);
				}
			} else if (Item[item].type == ITEMTYPE_SHIELD) {
				if (Item[item].flags & ITEM_ATTACH)
					LoadAttachItemObject(Item[item].model, owner, ATTACH_SHIELD, item);
			} else if (Item[item].type == ITEMTYPE_LIGHT && (Item[item].flags & ITEM_ATTACH))
				LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_L, item);
		}
	}

	if (pc[owner].form)
		Model_DoneOverlays(gModelPtr[cache]);
	else {
		TwiddleEyes(gMonster[owner].object, EYES_OPEN);
		if (pc[owner].clan == CLAN_HUMAN || pc[owner].clan == CLAN_ELF || pc[owner].clan == CLAN_DWARF ||
		    pc[owner].clan == CLAN_GNOME || pc[owner].clan == CLAN_PIXIE) {
			if (overlays[ARMORTYPE_HEAD])
				TwiddleHair(gMonster[owner].object, HAIR_COVERED);
			else if (helmet)
				TwiddleHair(gMonster[owner].object, pc[owner].shortHair ? HAIR_COVERED : hair);
			else if (pc[owner].clan == CLAN_ELF && pc[owner].gender == GENDER_FEMALE)
				TwiddleHair(gMonster[owner].object, pc[owner].shortHair ? HAIR_SHORT : HAIR_LONG2);
			else
				TwiddleHair(gMonster[owner].object, pc[owner].shortHair ? HAIR_SHORT : HAIR_LONG);
		} else if (pc[owner].clan == CLAN_GOURK || pc[owner].clan == CLAN_WHISKAH || pc[owner].clan == CLAN_RATLING) {
			if (helmet) {
				TwiddleHair(gMonster[owner].object, HAIR_NONE);
				TwiddleHair(gMonster[owner].object, hair);
			} else {
				TwiddleHair(gMonster[owner].object, HAIR_LONG);
				if (pc[owner].clan == CLAN_GOURK)
					GraphObj_HidePolys(gMonster[owner].object, HAIR_LONG2, 1);
			}
		}

		if (pc[owner].clan == CLAN_HUMAN) {
			if (pc[owner].face == 7 || pc[owner].face == 8) {
				Model_AddOverlay(gModelPtr[cache], gModelPtr[cache]->parts, OVERLAY_FACE);
				if (pc[owner].gender == GENDER_FEMALE || pc[owner].face == 8)
					Model_AddOverlay(gModelPtr[cache], gModelPtr[cache]->parts, OVERLAY_FACE + pc[owner].face);
			} else if (pc[owner].face > 0)
				Model_AddOverlay(gModelPtr[cache], gModelPtr[cache]->parts, OVERLAY_FACE + pc[owner].face);
		} else if (pc[owner].face > 0)
			Model_AddOverlay(gModelPtr[cache], gModelPtr[cache]->parts, OVERLAY_FACE + pc[owner].face);

		if (!overlays[ARMORTYPE_FOOT] && (pc[owner].clan == CLAN_HUMAN || pc[owner].clan == CLAN_ELF || pc[owner].clan == CLAN_DWARF ||
				     pc[owner].clan == CLAN_GNOME || pc[owner].clan == CLAN_PIXIE || pc[owner].clan == CLAN_GOURK))
			overlays[ARMORTYPE_FOOT] = OVERLAY_NOBOOTS;
		if (!overlays[ARMORTYPE_BODY] && (pc[owner].gender == GENDER_FEMALE || pc[owner].clan == CLAN_GOURK) &&
		    (pc[owner].clan == CLAN_HUMAN || pc[owner].clan == CLAN_ELF || pc[owner].clan == CLAN_DWARF ||
		    pc[owner].clan == CLAN_GNOME || pc[owner].clan == CLAN_PIXIE || pc[owner].clan == CLAN_GOURK))
			overlays[ARMORTYPE_BODY] = OVERLAY_BRA;
		if (!overlays[ARMORTYPE_BODY] && pc[owner].clan == CLAN_OMPHAAZ)
			overlays[ARMORTYPE_BODY] = OVERLAY_ROBE;

		for (i = 0; i < MAX_OVERLAY; i++) {
			if (overlays[ovlyorder[i]])
				Model_AddOverlay(gModelPtr[cache], gModelPtr[cache]->parts, overlays[ovlyorder[i]]);
		}
		Model_DoneOverlays(gModelPtr[cache]);
	}
}

void SetStateBit(Model *model, int bit)
{
	model->stateBits[bit / 8] |= 1 << (bit % 8);
}

void SplitAnimSeq(Model *model, int dest, int src, int start, int length)
{
	if (start != -1)
		model->sequences[dest].first = model->sequences[src].first + start;
	if (length == -1)
		model->sequences[dest].last = model->sequences[src].last;
	else
		model->sequences[dest].last = model->sequences[dest].first + length - 1;
	model->sequences[dest].event = 0;
	SetStateBit(model, dest);
}

void CopyAnimSeq(Model *model, int dest, int src)
{
	model->sequences[dest].first = model->sequences[src].first;
	model->sequences[dest].last = model->sequences[src].last;
	model->sequences[dest].event = model->sequences[src].event;
	SetStateBit(model, dest);
}

void MakeAnimSeq(Model *model, int dest, int src, int length)
{
	model->sequences[dest].first = model->sequences[src].first;
	model->sequences[dest].last = model->sequences[dest].first + length - 1;
	model->sequences[dest].event = 0;
	SetStateBit(model, dest);
}

int MyPCModel(int owner)
{
	switch (pc[owner].form) {
	case FORM_NORMAL: return pc[owner].model;
	case FORM_OGRE: return MONMDL_OGRE + (pc[owner].gender != GENDER_MALE);
	case FORM_TOAD: return MONMDL_TOADMAN;
	case FORM_VEMORA: return MONMDL_SERPANTVEMORA;
	default: return pc[owner].model;
	}
}

int MyPCPortrait(const PC *player)
{
	if (player->npcFlags[NPC_CETUDE3] & (1 << NPCFLAG_CETPOSSESSED))
		return PORTRAIT_CETUDE;
	switch (player->form) {
	case FORM_OGRE:
		return PORTRAIT_OGRE + (player->gender != GENDER_MALE);
	case FORM_NORMAL:
	case FORM_TOAD:
		break;
	case FORM_VEMORA:
		break;
	}
	return player->portrait;
}

int MyMONModel(int owner)
{
	switch (gMonster[owner].form) {
	case FORM_NORMAL: return gMonster[owner].definition->model;
	case FORM_VEMORA: return MONMDL_SERPANTVEMORA;
	default: return gMonster[owner].definition->model;
	}
}

void LoadModelRotObj(int owner)
{
	char path[80];
	MonRec *def = gMonster[owner].definition;

	if (!def)
		return;
	if (def->flags & MONREC_WARSHIP) {
		if (!g_RotObjBSP[ROTBSP_WARSHIP]) {
			sprintf(path, "models/monster/WARSHIP.BSP");
			g_RotObjBSP[ROTBSP_WARSHIP] = Load_RotObjectBSP(path);
		}
		if (!g_RotObjBSP[ROTBSP_WARSHIP])
			D6Err("DEEP6: Unable To Load monster/WARSHIP.BSP");
	}
	if (def->flags & MONREC_RAFT) {
		if (!g_RotObjBSP[ROTBSP_RAFT]) {
			sprintf(path, "models/monster/RAFT.BSP");
			g_RotObjBSP[ROTBSP_RAFT] = Load_RotObjectBSP(path);
		}
		if (!g_RotObjBSP[ROTBSP_RAFT])
			D6Err("DEEP6: Unable To Load monster/RAFT.BSP");
	}
	if (def->flags & MONREC_SHIPWRECK) {
		if (!g_RotObjBSP[ROTBSP_SHIPWRECK]) {
			sprintf(path, "models/monster/WARSHIP.BSP");
			g_RotObjBSP[ROTBSP_SHIPWRECK] = Load_RotObjectBSP(path);
		}
		if (!g_RotObjBSP[ROTBSP_SHIPWRECK])
			D6Err("DEEP6: Unable To Load monster/WARSHIP.BSP");
	}
}

void LoadMonsterModel(int owner, int modelId, int slot)
{
	Monster *actor;
	MonRec *definition;
	char path[80];
	int mode = owner < MAX_PC ? 2 : 0;
	int alternate;
	long i;

	SetModelReadDefaults(mode);
	actor = &gMonster[owner];
	definition = actor->definition;
	alternate = 0;
	if (definition) {
		gDataSetFlag[definition->diddleAnim[0]] = 1;
		gAttachSetFlag[ATTACH_GAZE] = 1;
		gDataSetFlag[definition->diddleAnim[1]] = 1;
		gAttachSetFlag[ATTACH_BREATH] = 1;
		if (definition->model == MONMDL_SUCCUBUS) {
			gDataSetFlag[ASET_FLYINIT] = 1;
			gDataSetFlag[ASET_FLYEND] = 1;
			gDataSetFlag[ASET_SPECIAL1] = 1;
			gDataSetFlag[ASET_EXIT] = 0;
		}
		if (definition->model == MONMDL_BAT) {
			gDataSetFlag[ASET_FLYINIT] = 1;
		}
		if (definition->model == MONMDL_CENTAUR) {
			gDataSetFlag[ASET_VICTORY] = 1;
		}
		if (definition->model == MONMDL_OGREQUEEN) {
			gDataSetFlag[ASET_SLEEP] = 1;
		}
		if (definition->model == MONMDL_LICH) {
			gDataSetFlag[ASET_M2READY] = 1;
		}
		if (definition->model == MONMDL_GWYLION || definition->model == MONMDL_HARESPIA) {
			gDataSetFlag[ASET_SLEEP] = 1;
			gDataSetFlag[ASET_SLEEPDOWN] = 1;
		}
		if (definition->model == MONMDL_MIMIC) {
			gDataSetFlag[ASET_M2BITE] = 1;
		}
		if (definition->model == MONMDL_HYDRA) {
			gDataSetFlag[ASET_H2BREATHINIT] = 1;
			gDataSetFlag[ASET_H3BREATHINIT] = 1;
			gAttachSetFlag[ATTACH_RBREATH] = 1;
			gAttachSetFlag[ATTACH_LBREATH] = 1;
		}
		if (definition->model == MONMDL_SPHYNX) {
			gDataSetFlag[ASET_M2BREATH] = 1;
		}
		if (definition->model == MONMDL_IMP || definition->model == MONMDL_PITDEVIL) {
			alternate = 1;
			gDataSetFlag[ASET_MODE1TO2] = 1;
			gDataSetFlag[ASET_MODE2TO1] = 1;
			gDataSetFlag[ASET_M2READY] = 1;
			gDataSetFlag[ASET_M2BLOCK] = 1;
			gDataSetFlag[ASET_M2WOUNDSM] = 1;
			gDataSetFlag[ASET_M2DEATH] = 1;
			gDataSetFlag[ASET_M2DEADDOWN] = 1;
			gDataSetFlag[ASET_M2BITE] = 1;
			gDataSetFlag[ASET_M2ATTACK] = 1;
			gDataSetFlag[ASET_M2SPELL] = 1;
			gDataSetFlag[ASET_M2BREATH] = 1;
			gDataSetFlag[ASET_M2THROW] = 1;
			gDataSetFlag[ASET_SPELLLEFT] = 1;
		}
		if (definition->model == MONMDL_DRAGON || definition->model == MONMDL_DRAGONRED) {
			alternate = 1;
			gDataSetFlag[ASET_MODE1TO2] = 1;
			gDataSetFlag[ASET_MODE2TO1] = 1;
			gDataSetFlag[ASET_M2READY] = 1;
			gDataSetFlag[ASET_M2BLOCK] = 1;
			gDataSetFlag[ASET_M2WOUNDSM] = 1;
			gDataSetFlag[ASET_M2DEATH] = 1;
			gDataSetFlag[ASET_M2DEADDOWN] = 1;
			gDataSetFlag[ASET_M2BITE] = 1;
			gDataSetFlag[ASET_M2ATTACK] = 1;
			gDataSetFlag[ASET_M2SPELL] = 1;
			gDataSetFlag[ASET_M2BREATH] = 1;
			gDataSetFlag[ASET_M2THROW] = 1;
		}
		if (definition->model == MONMDL_KERAH) {
			alternate = 1;
			gDataSetFlag[ASET_MODE1TO2] = 1;
			gDataSetFlag[ASET_MODE2TO1] = 1;
			gDataSetFlag[ASET_M2READY] = 1;
			gDataSetFlag[ASET_M2BLOCK] = 1;
			gDataSetFlag[ASET_M2WOUNDSM] = 1;
			gDataSetFlag[ASET_M2DEATH] = 1;
			gDataSetFlag[ASET_M2DEADDOWN] = 1;
			gDataSetFlag[ASET_M2ATTACK] = 1;
			gDataSetFlag[ASET_M2SPELL] = 1;
			gDataSetFlag[0x95] = 1;
			gDataSetFlag[ASET_BACKHAND] = 1;
			gDataSetFlag[0xd6] = 1;
		}
		if (definition->model == MONMDL_ROC) {
			alternate = 1;
			gDataSetFlag[ASET_MODE1TO2] = 1;
			gDataSetFlag[ASET_MODE2TO1] = 1;
			gDataSetFlag[ASET_M2READY] = 1;
			gDataSetFlag[ASET_M2BLOCK] = 1;
			gDataSetFlag[ASET_M2WOUNDSM] = 1;
			gDataSetFlag[ASET_M2DEATH] = 1;
			gDataSetFlag[ASET_M2DEADDOWN] = 1;
			gDataSetFlag[ASET_M2ATTACK] = 1;
		}
		if (definition->flags & MONREC_MOUNT)
			gAttachSetFlag[ATTACH_SADDLE] = 1;
		if (definition->flags & MONREC_WARSHIP) {
			gAttachSetFlag[ATTACH_HELMET] = 1;
			gAttachSetFlag[ATTACH_SADDLE] = 1;
		}
		if (definition->flags & MONREC_RAFT)
			gAttachSetFlag[ATTACH_SADDLE] = 1;
		if (definition->model == MONMDL_CARTMINE) {
			gAttachSetFlag[ATTACH_ARROW_C] = 1;
			gAttachSetFlag[ATTACH_ARROW_G] = 0;
		}
		if (definition->flags & MONREC_FAUNA) {
			memset(gDataSetFlag, 0, sizeof(gDataSetFlag));
			gDataSetFlag[ASET_READY] = 1;
			gDataSetFlag[ASET_WALKLOOP] = 1;
			gDataSetFlag[ASET_DEATH] = 1;
			gDataSetFlag[ASET_DEADDOWN] = 1;
		}
	}
	if (modelId < PCMDL_NUMOF) {
		if (PCInRobes(&pc[owner])) {
			zStr[0] = MonMDLData[modelId].name[0];
			zStr[1] = MonMDLData[modelId].name[1];
			zStr[2] = 0;
			strcat(zStr, "ROBE.MDL");
			sprintf(path, "pc/%s", zStr);
		} else {
			sprintf(path, "pc/%s", MonMDLData[modelId].name);
		}
	} else {
		sprintf(path, "monster/%s", MonMDLData[modelId].name);
	}
	gModelPtr[slot] = Model_Read(path, mode, 1, gDataSetFlag,
	    gAttachSetFlag, MonMDLData[modelId].scale);
	LoadMonMDLExtend(modelId, slot);
	if (modelId < PCMDL_NUMOF) {
		CopyAnimSeq(gModelPtr[slot], ASET_THROW, ASET_SPELLD);
		CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_FLYLOOP);
		if (HAS_SEQUENCE(gModelPtr[slot], ASET_PICKINIT)) {
			SplitAnimSeq(gModelPtr[slot], ASET_PICKLOOP, ASET_PICKINIT, 5, 15);
			SplitAnimSeq(gModelPtr[slot], ASET_PICKEND, ASET_PICKINIT, 20, -1);
			SplitAnimSeq(gModelPtr[slot], ASET_PICKINIT, ASET_PICKINIT, -1, 5);
		}
		if (HAS_SEQUENCE(gModelPtr[slot], ASET_JUMPLAND))
			MakeAnimSeq(gModelPtr[slot], ASET_FALL, ASET_JUMPLAND, 1);
	}
	if (modelId == MONMDL_OGRE) {
		CopyAnimSeq(gModelPtr[slot], ASET_LONGBOW, ASET_BLOCKINIT);
		gModelPtr[slot]->sequences[ASET_LONGBOW].event = 180;
	}
	if (modelId == MONMDL_OGREFEM) {
		CopyAnimSeq(gModelPtr[slot], ASET_LONGBOW, ASET_BLOCKINIT);
		gModelPtr[slot]->sequences[ASET_LONGBOW].event = 281;
	}
	if (definition) {
		if ((definition->flags & MONREC_WARSHIP) || (definition->flags & MONREC_RAFT) || (definition->flags & MONREC_SHIPWRECK))
			Part_PerspectiveFlag(gModelPtr[slot], -1, 1);
		if (definition->model == MONMDL_ARDEBRIN) {
			gModelPtr[slot]->sequences[ASET_TALKB].last--;
		}
		if (definition->model == MONMDL_RAFT) {
			gModelPtr[slot]->sequences[ASET_READY].last = 0;
		}
		if (definition->model == MONMDL_GOLEM) {
			gModelPtr[slot]->sequences[ASET_SWLFTSWING].event = 195;
			gModelPtr[slot]->sequences[ASET_SWORDSWING].event = 220;
			gModelPtr[slot]->sequences[ASET_PUNCH].event = 220;
			gModelPtr[slot]->sequences[ASET_PUNCHDOUBLE].event = 171;
			gModelPtr[slot]->sequences[ASET_SPELLA].event = 241;
			gModelPtr[slot]->sequences[ASET_USEITEM].event = 241;
			gModelPtr[slot]->sequences[ASET_BREATHINIT].event = 267;
		}
		if (definition->model == MONMDL_KERAH) {
			CopyAnimSeq(gModelPtr[slot], ASET_M2SPELL, 149);
			CopyAnimSeq(gModelPtr[slot], ASET_SWORDCHOP, ASET_BACKHAND);
			gModelPtr[slot]->sequences[ASET_SPELLA].event = 234;
		}
		if (definition->model == MONMDL_CENTAUR) {
			CopyAnimSeq(gModelPtr[slot], ASET_KICK, ASET_VICTORY);
		}
		if (definition->model == MONMDL_LICH) {
			if (definition->npc == NPC_GEZERREDRA2)
				CopyAnimSeq(gModelPtr[slot], ASET_READY, ASET_M2READY);
		}
		if (definition->model == MONMDL_SHARK || definition->model == MONMDL_FISH) {
			CopyAnimSeq(gModelPtr[slot], ASET_BLOCKINIT, ASET_WOUNDSM);
		}
		if (definition->model == MONMDL_MOTH) {
			CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_READY);
			CopyAnimSeq(gModelPtr[slot], ASET_WALKLOOP, ASET_FLYLOOP);
			CopyAnimSeq(gModelPtr[slot], ASET_RUNLOOP, ASET_FLYLOOP);
			CopyAnimSeq(gModelPtr[slot], ASET_SWORDSWING, ASET_SPELLA);
			CopyAnimSeq(gModelPtr[slot], ASET_THROW, ASET_SPELLA);
			CopyAnimSeq(gModelPtr[slot], ASET_USEITEM, ASET_SPELLA);
		}
		if (definition->model == MONMDL_DRAGONFLY) {
			CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_READY);
			CopyAnimSeq(gModelPtr[slot], ASET_BLOCKINIT, ASET_WOUNDSM);
		}
		if (definition->model == MONMDL_SUCCUBUS) {
			CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_FLYLOOP);
			CopyAnimSeq(gModelPtr[slot], ASET_BREATHINIT, ASET_SPECIAL1);
			CopyAnimSeq(gModelPtr[slot], ASET_CLAW, ASET_SPELLC);
			CopyAnimSeq(gModelPtr[slot], ASET_EXIT, ASET_ENTRY);
		}
		if (definition->model == MONMDL_BAT) {
			CopyAnimSeq(gModelPtr[slot], ASET_ENTRY, ASET_FLYINIT);
			CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_READY);
		}
		if (definition->model == MONMDL_GWYLION || definition->model == MONMDL_HARESPIA) {
			CopyAnimSeq(gModelPtr[slot], ASET_DEATH, ASET_SLEEP);
			CopyAnimSeq(gModelPtr[slot], ASET_DEADDOWN, ASET_SLEEPDOWN);
		}
		if (definition->model == MONMDL_SPHYNX) {
			CopyAnimSeq(gModelPtr[slot], ASET_BREATHINIT, ASET_M2BREATH);
		}
		if (definition->model == MONMDL_IMP || definition->model == MONMDL_PITDEVIL) {
			CopyAnimSeq(gModelPtr[slot], ASET_SPELLD, ASET_SPELLLEFT);
			CopyAnimSeq(gModelPtr[slot], ASET_THROW, ASET_SPELLLEFT);
			CopyAnimSeq(gModelPtr[slot], ASET_SWORDSWING, ASET_SPELLLEFT);
			CopyAnimSeq(gModelPtr[slot], ASET_FLYLOOP, ASET_M2READY);
			CopyAnimSeq(gModelPtr[slot], ASET_M2BLOCK, ASET_M2READY);
			CopyAnimSeq(gModelPtr[slot], ASET_M2THROW, ASET_M2SPELL);
		}
		if (definition->model == MONMDL_ROC) {
			CopyAnimSeq(gModelPtr[slot], ASET_M2BREATH, ASET_M2BLOCK);
			CopyAnimSeq(gModelPtr[slot], ASET_M2BITE, ASET_M2BLOCK);
			CopyAnimSeq(gModelPtr[slot], ASET_M2SPELL, ASET_M2BLOCK);
			CopyAnimSeq(gModelPtr[slot], ASET_FLYLOOP, ASET_M2READY);
			CopyAnimSeq(gModelPtr[slot], ASET_M2THROW, ASET_M2ATTACK);
		}
		if (definition->model == MONMDL_MIMIC) {
			CopyAnimSeq(gModelPtr[slot], ASET_BLOCKINIT, ASET_WOUNDSM);
			SplitAnimSeq(gModelPtr[slot], ASET_ENTRY, ASET_M2BITE, 0, 24);
		}
		if (definition->flags & MONREC_FAUNA) {
			if (!gModelPtr[slot]->sequences[ASET_READY].first && !gModelPtr[slot]->sequences[ASET_READY].last)
				CopyAnimSeq(gModelPtr[slot], ASET_READY, ASET_WALKLOOP);
			CopyAnimSeq(gModelPtr[slot], ASET_WOUNDSM, ASET_READY);
			CopyAnimSeq(gModelPtr[slot], ASET_BLOCKINIT, ASET_READY);
			if (!gModelPtr[slot]->sequences[ASET_DEATH].first)
				CopyAnimSeq(gModelPtr[slot], ASET_DEATH, ASET_READY);
			if (!gModelPtr[slot]->sequences[ASET_DEADDOWN].first) {
				CopyAnimSeq(gModelPtr[slot], ASET_DEADDOWN, ASET_READY);
				gModelPtr[slot]->sequences[ASET_DEADDOWN].first = 1;
				gModelPtr[slot]->sequences[ASET_DEADDOWN].last = 1;
			}
			CopyAnimSeq(gModelPtr[slot], ASET_WALKLOOP, ASET_READY);
			CopyAnimSeq(gModelPtr[slot], ASET_RUNLOOP, ASET_READY);
			CopyAnimSeq(gModelPtr[slot], ASET_SWORDSWING, ASET_READY);
		}
	}
	if (HAS_SEQUENCE(gModelPtr[slot], ASET_FLYLOOP)) {
		if (alternate)
			CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_M2READY);
	} else if (alternate && HAS_SEQUENCE(gModelPtr[slot], ASET_M2READY)) {
		CopyAnimSeq(gModelPtr[slot], ASET_FLYREADY, ASET_M2READY);
		CopyAnimSeq(gModelPtr[slot], ASET_FLYLOOP, ASET_M2READY);
	}
	if (HAS_SEQUENCE(gModelPtr[slot], ASET_HORSEREADY)) {
		CopyAnimSeq(gModelPtr[slot], ASET_HORSEWALK, ASET_HORSEREADY);
		CopyAnimSeq(gModelPtr[slot], ASET_HORSERUN, ASET_HORSEREADY);
	}
	if (HAS_SEQUENCE(gModelPtr[slot], ASET_SWIMREADY)) {
		CopyAnimSeq(gModelPtr[slot], ASET_SWIMWALK, ASET_SWIMREADY);
		CopyAnimSeq(gModelPtr[slot], ASET_SWIMRUN, ASET_SWIMREADY);
	}
	if (definition) {
		if (definition->radius) {
			if (definition->radius < 0)
				gModelPtr[slot]->radius = 0;
			else
				gModelPtr[slot]->radius = definition->radius;
		}
		for (i = 0; i < MAX_OVERLAY; i++) {
			if (definition->overlays[ovlyorder[i]]) {
				Model_AddOverlay(gModelPtr[slot], gModelPtr[slot]->parts,
				    definition->overlays[ovlyorder[i]]);
			}
		}
		if (actor->form == FORM_POSSESSED) {
			Model_AddOverlay(gModelPtr[slot], gModelPtr[slot]->parts, 1);
		}
		Model_DoneOverlays(gModelPtr[slot]);
	}
	if (modelId == MONMDL_SERPANT)
		gModelPtr[slot]->radius = 1024;
	if (modelId == MONMDL_SLIMYLARGE)
		gModelPtr[slot]->radius = 2048;
}

void LoadMonsterGFX(int owner, int model)
{
	Monster *actor = &gMonster[owner];
	GraphObj *object;
	long i;
	int cache, frame;

	actor->active = 1;
	if (owner < MAX_PC)
		cache = owner + MAX_MONMODEL;
	else
		cache = model;
	if (!gModelPtr[cache])
		LoadMonsterModel(owner, model, cache);
	LoadModelRotObj(owner);
	object = actor->object = GraphObj_Create(gModelPtr[cache]);
	object->visible = 1;
	if (actor->definition) {
		if (actor->definition->flags & MONREC_TRANSLUCENT)
			actor->object->model->parts->flags |= PARTF_POSTDRAW;
		if (actor->definition->flags & MONREC_WARSHIP)
			NewRotObject(object, g_RotObjBSP[ROTBSP_WARSHIP], ROTOBJ_WARSHIP);
		if (actor->definition->flags & MONREC_RAFT)
			NewRotObject(object, g_RotObjBSP[ROTBSP_RAFT], ROTOBJ_WARSHIP);
		if (actor->definition->flags & MONREC_SHIPWRECK)
			NewRotObject(object, g_RotObjBSP[ROTBSP_SHIPWRECK], ROTOBJ_NORMAL);
	}
	SetMonsterShadow(owner);
	object->type = OBJTYPE_MONSTER;
	object->objID = OBJID_MONSTER + owner;
	actor->sequence = ASET_READY;
	for (i = 0; i < MAX_ANIMQUEUE; i++)
		actor->queue[i] = -1;
	frame = object->model->sequences[actor->sequence].first;
	object->frame = frame;
	SetMonMDLExtend(owner, model, cache);
}

void UnloadMonsterGFX(Monster *actor)
{
	if (actor->object)
		GraphObj_Free(actor->object);
	actor->object = 0;
}

void ReplaceMonsterModelGFX(int owner, int model)
{
	GraphObj *object;
	Monster *actor = &gMonster[owner];
	int index;

	if (owner < MAX_PC)
		index = owner + MAX_MONMODEL;
	else
		index = model;
	if (!gModelPtr[index])
		LoadMonsterModel(owner, model, index);
	LoadModelRotObj(owner);

	object = GraphObj_Create(gModelPtr[index]);
	object->flags = actor->object->flags;
	object->visible = actor->object->visible;
	object->velocity = actor->object->velocity;
	object->physFlags = actor->object->physFlags;
	UnloadMonsterGFX(actor);
	actor->object = object;
	SetMonsterShadow(owner);

	object->type = OBJTYPE_MONSTER;
	object->objID = OBJID_MONSTER + owner;
	if (!ASetLoaded(object, actor->sequence))
		actor->sequence = ASET_READY;
	object->frame = object->model->sequences[actor->sequence].first;
}

void RemoveMonsterModel(int owner)
{
	GraphObj *object;

	if (!gMultiPlayer || gController) {
		if (gMonster[owner].mount != -1)
			DismountRider(owner, gMonster[owner].mount, 0, 1);
	}
	object = gMonster[owner].object;
	if (object) {
		FreeMonsterAttachments(owner);
		RemOList(object, gMonster[owner].position);
		if (object->leaf != -1 && object->area != -1)
			bsp_remove_object(bspListBSP[object->area], object);
		if (object->tileX != -1 && object->tileY != -1)
			Tile_RemoveObject(gTerrain, object);
	}
	if (owner < MAX_PC) {
		owner += MAX_MONMODEL;
		if (gModelPtr[owner])
			Model_Free(gModelPtr[owner]);
		gModelPtr[owner] = 0;
	}
}

void PolymorphMonsterModel(int owner, int model)
{
	Monster *actor;
	int oldHeight = gMonster[owner].object->model->height;

	if (owner < MAX_PC)
		model = MyPCModel(owner);
	RemoveMonsterModel(owner);
	ReplaceMonsterModelGFX(owner, model);
	actor = &gMonster[owner];
	actor->height = CalcModelHeight(actor->object->model, 0);
	if (model == MONMDL_OGRE || model == MONMDL_OGREFEM || model == MONMDL_OGREQUEEN)
		actor->height = 1580;
	AddOList(actor->object, actor->position);
	GraphObj_CalcCollBase(actor->object, actor->position);
	actor->goal[1] = actor->goal[1] + actor->object->model->height - oldHeight;
	if (owner < MAX_PC) {
		SetPCCostume(owner, owner + MAX_MONMODEL);
		ReadPCPortrait(owner);
		PCMSnapPic(&pc[owner], owner, -28, 1);
		Card_UpdateCycle(2);
	}
	SetMonsterGraphObject(owner);
}

void PolymorphCet(int owner)
{
	if (owner < MAX_PC) {
		SetPCCostume(owner, owner + MAX_MONMODEL);
		ReadPCPortrait(owner);
		PCMSnapPic(&pc[owner], owner, -28, 1);
		Card_UpdateCycle(2);
	}
	SetMonsterGraphObject(owner);
}

void WarshipRotate(int owner, float requested)
{
	float angle, delta = VecAngleDif(requested, gMonster[owner].rotation[1]);
	int retry = 0;

	do {
		g_pushlist = 0;
		if (Rotate_RotObj(gMonster[owner].object->rot, delta, 1, &angle)) {
			gMonster[owner].rotation[1] = angle;
			Monster_UpdateMatrix(&gMonster[owner]);
			gMonster[owner].object->rotation[1] = angle;
			if (gMultiPlayer && gController)
				NetMsg_PUSHPACK(g_pushlist);
			CheckPushyExtObjects(g_pushlist);
			if (!retry)
				return;
		}
		retry = 1;
		delta /= 2;
	} while (fabs(delta) >= 1);
}

int MonsterRotate(int owner, int target)
{
	int current = gMonster[owner].rotation[1];
	int cap, delta, step, result;

	if (owner == gPCaop)
		cap = g_frameMS * 16.0 / gUPDFreq;
	else
		cap = g_frameMS * 48.0 / gUPDFreq;
	delta = VecAngleDif(current, target);
	step = abs(delta / 2);
	if (step > cap)
		step = cap;
	else if (step < 8)
		step = 8;
	if (delta > 0) {
		if (step > delta)
			step = delta;
		current -= step;
	} else if (delta < 0) {
		if (step > -delta)
			step = -delta;
		current += step;
	}
	delta = VecAngleDif(current, target);
	if (abs(delta) < step) {
		current = target;
		result = 1;
	} else if (abs(delta) < ANGLE_45)
		result = 0;
	else
		result = -1;
	if (gMonster[owner].object->rot)
		WarshipRotate(owner, current & ANGLE_MASK);
	else {
		gMonster[owner].rotation[1] = current & ANGLE_MASK;
		Monster_UpdateMatrix(&gMonster[owner]);
	}
	return result;
}

int CheckNPCSight(int owner, int target)
{
	if (gMonster[owner].npcId == NPC_HARESPIA || gMonster[owner].npcId == NPC_SHINWIKI ||
	    gMonster[owner].npcId == NPC_EKBU || gMonster[owner].npcId == NPC_STATUEOFKERAH) {
		if (!BSPTargetOK(owner, target))
			return 0;
	}
	return 1;
}

void NpcRadiusMove(int owner)
{
	vec4_t delta;
	int i, player;
	NPC *npc;

	if (gMultiPlayer && !gController)
		return;
	player = PlayerIndex(pc[owner].owner);
	if (player == -1) {
		D6Debug("DEEP6: NPCRADIUSMOVE PlayerIndex == -1", 1);
		return;
	}
	if (owner != gPlayerPCAop[player])
		return;
	for (i = 0; i < numActiveNpc; i++) {
		if (gMonster[ActiveNpc[i]].mode == MODE_HOLD ||
		    (gMonster[ActiveNpc[i]].status != STATUS_OK && gMonster[ActiveNpc[i]].status != STATUS_INANIMATE))
			continue;
		npc = gMonster[ActiveNpc[i]].npc;
		if (npc && npc->enemy == -1 && !npc->link[owner] && npc->leaving[owner] <= 0 && npc->timer[owner] <= 0) {
			DeltaVec(delta, gMonster[ActiveNpc[i]].object->collBase, gMonster[owner].object->collBase);
			if (delta[3] < npc->encRange && CheckNPCSight(ActiveNpc[i], owner))
				NPCGreet(ActiveNpc[i], owner);
		}
	}
}

void CheckNpcBye(void)
{
	int i, j, member;
	vec4_t delta;
	NPC *npc;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		for (j = 0; j < numActiveNpc; j++) {
			npc = gMonster[ActiveNpc[j]].npc;
			if (npc && npc->enemy == -1 && npc->link[member] && npc->leaving[member] <= 0) {
				DeltaVec(delta, gMonster[ActiveNpc[j]].object->collBase,
				    gMonster[member].object->collBase);
				if (delta[3] > npc->byeRange) {
					if (PCReply[member].active && PCReply[member].actor == ActiveNpc[j])
						AbortReply(member);
					NetMsg_NPCBYE(ActiveNpc[j], member);
				}
			}
		}
	}
}

int SetTargetRadiusDest(int owner, int target, int source)
{
	if (!(gMonster[target].flags & MONF_APPROACH))
		return -1;
	VectorCopy(gMonster[source].object->collBase, gMonster[owner].targetPosition);
	if (gMonster[owner].motion & MOTION_FLY)
		gMonster[owner].targetPosition[1] += gMonster[source].object->model->height - 128.0;
	return 0;
}

int BSPTargetOK(int owner, int target)
{
	vec3_t begin, end;
	int start, area, finish;

	start = InBSPArea(gMonster[owner].object->collBase);
	finish = InBSPArea(gMonster[target].object->collBase);
	if (start != -1) {
		if (finish != -1 && finish != start)
			return 0;
		VectorCopy(gMonster[owner].object->collBase, begin);
		VectorCopy(gMonster[target].object->collBase, end);
		area = start;
	} else {
		if (finish == -1)
			return 1;
		VectorCopy(gMonster[target].object->collBase, begin);
		VectorCopy(gMonster[owner].object->collBase, end);
		area = finish;
	}
	if (area < gTerrain->nBsps && start != finish)
		ClipBSPBound(bspListBSP[area], begin, end);
	if (!dh_cansee(bspListBSP[area], begin, end))
		return 0;
	return 1;
}

int GetMonsterPathExclBits(int owner)
{
	int flags = 0, mode = MOVEMODE(gMonster[owner]);
	MonRec *def;

	if (mode != MOVEMODE_WALK) {
		flags |= PATHEXCL_GROUND;
		if (mode == MOVEMODE_FLY) {
			if (gMonster[owner].target == -1 || (gMonster[owner].flags & MONF_IGNORE))
				flags |= PATHEXCL_HEIGHT;
			if (gMonster[owner].flags & MONF_HIGHFLIER)
				flags |= PATHEXCL_HEIGHT;
		}
	}
	if (owner >= MAX_PC && gMonster[owner].definition) {
		def = gMonster[owner].definition;
		if (def->flags & MONREC_SWIM) {
			if (!(def->flags & MONREC_AMPHIBIAN))
				flags |= PATHEXCL_LAND;
		} else if (!(def->flags & MONREC_AMPHIBIAN))
			flags |= PATHEXCL_WATER;
	}
	return flags;
}

void MonsterAIPathToTarget(int owner, int reference, int target)
{
	vec4_t delta;
	vec3_t position;

	if ((gMonster[owner].flags & MONF_DESTNAV) && gMonster[owner].npc && gMonster[owner].npc->enemy == -1)
		target = -1;
	if (gMonster[owner].flags & MONF_IGNORE)
		target = -1;
	if (target != -1) {
		if (SetTargetRadiusDest(owner, reference, target) == -1) {
			VectorCopy(gMonster[owner].object->collBase, gMonster[owner].nextGoal);
			return;
		}
		VectorCopy(gMonster[owner].targetPosition, gMonster[owner].path.dest);
		gMonster[owner].path.destRadius = gMonster[target].object->model->radius;
	} else {
		VectorCopy(gMonster[owner].goal, gMonster[owner].path.dest);
		gMonster[owner].path.destRadius = 0;
	}
	if (!PathAI(gMonster[owner].object, &gMonster[owner].path, GetMonsterPathExclBits(owner))) {
		gMonster[owner].path.timer = 500;
		VectorCopy(gMonster[owner].path.next, position);
		position[1] = gMonster[owner].object->collBase[1];
		DeltaVec(delta, gMonster[owner].object->collBase, position);
		if (delta[3] > 16384.0) {
			gMonster[owner].target = -1;
			gMonster[owner].inCombat = 0;
			VectorCopy(gMonster[owner].object->collBase, gMonster[owner].goal);
			gMonster[owner].path.destNav = 0;
			gMonster[owner].path.lastNav = 0;
			gMonster[owner].path.destTnav = 0;
			gMonster[owner].path.lastTnav = 0;
			gMonster[owner].path.linkNav = 0;
			gMonster[owner].path.waitNav = 0;
			NetMsg_DSTACK(owner);
		}
	}
	if (owner == gPCaop && gPCOrders[owner].action) {
		DeltaVec(delta, gMonster[owner].path.next, gMonster[owner].path.dest);
		if (delta[3] > 256.0) {
			VectorCopy(gMonster[owner].path.dest, gMonster[owner].path.next);
		}
	}
	VectorCopy(gMonster[owner].path.next, gMonster[owner].nextGoal);
}

void PartyFollow(void)
{
	int i, owner, leader, follow;
	vec4_t delta;

	if (gMultiPlayer)
		return;
	leader = gPCaop;
	for (i = 0; i < gPartyN; i++) {
		owner = gPartyI[i];
		if (!gMonster[owner].active || gPCOrders[owner].action)
			continue;
		follow = 0;
		if (owner != leader && gBannerLeader[pc[owner].orderOps.banner] == owner &&
		    (pc[owner].orderOps.follow || gMonster[owner].affliction[AFFLICT_POSSESSED] ||
		    gMonster[owner].affliction[AFFLICT_INSANE])) {
			DeltaVec(delta, gMonster[owner].object->collBase, gMonster[leader].object->collBase);
			if (delta[3] > 3072)
				follow = 1;
		}
		if (follow) {
			gMonster[owner].distance = delta[3];
			VectorCopy(gMonster[leader].object->collBase, gMonster[owner].goal);
		} else {
			if (gMonster[owner].target == -1)
				gMonster[owner].distance = 0;
			VectorCopy(gMonster[owner].object->collBase, gMonster[owner].goal);
			gMonster[owner].path.destNav = 0;
			gMonster[owner].path.destTnav = 0;
		}
	}
}

void PCAIFindTarget(int owner, int radius)
{
	int bias, modifier, yaw;
	vec3_t origin;
	int angle, limit, frontDistance, rear, rearDistance, bonus, front;
	int distance, charm, target;
	vec4_t delta;

	if (gMonster[owner].status || (gMonster[owner].flags & MONF_VANISHED))
		return;
	if ((gMonster[owner].flags & MONF_PEACEFUL) || (gMonster[owner].flags & MONF_IGNORE) ||
	    gMonster[owner].affliction[AFFLICT_CHARMED]) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
		return;
	}
	if (gMonster[owner].target < MAX_PC) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	}
	yaw = gMonster[owner].rotation[1];
	front = -1;
	frontDistance = radius;
	limit = radius;
	rear = -1;
	rearDistance = REAR_DISTANCE;
	VectorCopy(gMonster[owner].position, origin);
	for (target = MonstersInRadius(origin, radius); target != -1; target = gMonster[target].radiusNext) {
		if (!gMonster[target].active || (gMonster[target].flags & MONF_VANISHED) ||
		    (gMonster[target].flags & MONF_FAUNA) || target < MAX_PC || gMonster[target].status || target == owner)
			continue;
		if (gMonster[target].npc && gMonster[target].npc->enemy == -1)
			continue;
		if (MonsterInvulnerable(target, RESIST_MAVIN) || (gMonster[target].flags & MONF_INVISIBLE))
			continue;
		charm = gMonster[target].affliction[AFFLICT_POSSESSED];
		if (charm > 0 && charm <= MAX_PC)
			charm = 1;
		else if (charm > MAX_PC)
			charm = 2;
		else
			charm = 0;
		if (charm == 1)
			continue;
		DeltaVec(delta, gMonster[target].object->collBase, gMonster[owner].object->collBase);
		distance = delta[3];
		modifier = gMonster[target].attractMod;
		bonus = gMonster[target].ability[ABILITY_PRESENCE] / 3 - 3;
		if (bonus > 0)
			modifier += Random(bonus);
		if (gMonster[target].flags & MONF_HIDDEN) {
			modifier -= 3;
			if (front != -1)
				continue;
			if (Random(gMonster[owner].ability[ABILITY_INTELLECT]) < gMonster[target].ability[ABILITY_AGILITY])
				continue;
		}
		bias = 1024.0 * modifier;
		if (limit + bias < delta[3])
			continue;
		angle = VecAngle(gMonster[owner].position[0], gMonster[owner].position[2],
		    gMonster[target].position[0], gMonster[target].position[2]);
		angle = VecAngleDif(yaw, angle);
		if (target == gMonster[owner].target)
			angle = 0;
		if (abs(angle) < SIGHT_ANGLE) {
			if (gMonster[owner].target != -1) {
				if (target != gMonster[owner].target &&
				    distance >= gMonster[owner].distance - 256 + bias)
					continue;
				if (!BSPTargetOK(owner, target))
					continue;
				if (modifier > 0 && Random(modifier) > 0)
					gMonster[target].radiusNext = -1;
				if (front != -1 && modifier < 0)
					continue;
				front = target;
				limit = delta[3];
				frontDistance = distance;
			} else if (BSPTargetOK(owner, target)) {
				if (modifier > 0)
					gMonster[target].radiusNext = -1;
				front = target;
				limit = delta[3];
				frontDistance = distance;
			}
		} else if (distance < rearDistance + bias && BSPTargetOK(owner, target) && modifier >= 0) {
			rear = target;
			rearDistance = distance;
		}
	}
	if (gMonster[owner].inCombat) {
		if (front == -1) {
			front = gMonster[owner].target;
			if (front != -1) {
				if (!gMonster[front].active || gMonster[front].status || (gMonster[front].flags & MONF_VANISHED)) {
					front = -1;
					gMonster[owner].target = -1;
					gMonster[owner].inCombat = 0;
				} else {
					DeltaVec(delta, gMonster[front].object->collBase, gMonster[owner].object->collBase);
					frontDistance = delta[3];
					if (!BSPTargetOK(owner, front))
						gMonster[owner].flags |= MONF_APPROACH;
				}
			}
		}
	} else {
		gMonster[owner].target = -1;
	}
	if (front == -1) {
		front = rear;
		frontDistance = rearDistance;
	}
	if (front != -1) {
		gMonster[owner].target = front;
		gMonster[owner].distance = frontDistance;
	}
}

void AllySpellAIFindTarget(int owner, int radius, int spell, int goodBad)
{
	vec4_t delta;
	vec3_t origin;
	int front, rear, target, frontDistance, rearDistance, yaw, distance, angle;
	float score, frontScore, rearScore;

	if (gMonster[owner].status || (gMonster[owner].flags & MONF_VANISHED))
		return;
	yaw = gMonster[owner].rotation[1];
	front = -1;
	frontDistance = radius;
	frontScore = 0;
	rear = -1;
	rearDistance = REAR_DISTANCE;
	rearScore = 0;
	VectorCopy(gMonster[owner].position, origin);
	for (target = MonstersInRadius(origin, radius); target != -1; target = gMonster[target].radiusNext) {
		if (!gMonster[target].active || (gMonster[target].flags & MONF_VANISHED) ||
		    (gMonster[target].flags & MONF_FAUNA) || MonsterInvulnerable(target, RESIST_MAVIN) ||
		    (gMonster[target].flags & MONF_HIDDEN) || (gMonster[target].flags & MONF_INVISIBLE))
			continue;
		if (owner < MAX_PC) {
			if (target >= MAX_PC)
				continue;
		} else if (target < MAX_PC)
			continue;
		if (gMonster[target].npc && (owner < MAX_PC || gMonster[target].npc->enemy == -1))
			continue;
		if (goodBad == MAGIC_RAISE) {
			if (gMonster[target].status < STATUS_DEAD)
				continue;
		} else {
			if (spell == SPELL_STONETOFLESH && gMonster[target].status != STATUS_STONE)
				continue;
			if (gMonster[target].status)
				continue;
		}
		score = 0;
		switch (goodBad) {
		case MAGIC_HEAL:
			if (gMonster[target].currentHP > 0 && gMonster[target].currentHP < gMonster[target].maxHP) {
				score = (float)gMonster[target].maxHP / gMonster[target].currentHP;
				score += 100 / gMonster[target].currentHP;
			}
			break;
		case MAGIC_CURE:
			switch (spell) {
			case SPELL_CUREPOISON:
				score = gMonster[target].affliction[AFFLICT_POISONED];
				break;
			case SPELL_AWAKEN:
				score = gMonster[target].affliction[AFFLICT_ASLEEP];
				break;
			case SPELL_UNBIND:
				score = gMonster[target].affliction[AFFLICT_PARALYZED];
				break;
			case SPELL_CURE:
				score = gMonster[target].affliction[AFFLICT_POISONED] + gMonster[target].affliction[AFFLICT_BLIND] +
				    gMonster[target].affliction[AFFLICT_DISEASED] + gMonster[target].affliction[AFFLICT_ILL];
				break;
			case SPELL_EXORCISM:
				score = gMonster[target].affliction[AFFLICT_CURSED];
				break;
			case SPELL_BREATHOFAIR:
				if ((gMonster[target].motion & MOTION_UNDERWATER) && gMonster[target].currentAir > 0 &&
				    gMonster[target].currentAir < gMonster[target].maxAir) {
					score = (float)gMonster[target].maxAir / gMonster[target].currentAir;
					score += 100 / gMonster[target].currentAir;
				}
				break;
			case SPELL_STONETOFLESH:
				score = 100;
				break;
			}
			break;
		case MAGIC_BLESS:
			score = 100 - gMonster[target].hitMod - gMonster[target].dodgeMod -
			    gMonster[target].armorMod - gMonster[target].damageMod -
			    gMonster[target].speedMod;
			break;
		case MAGIC_RAISE:
			score = 100;
			break;
		}
		if (score > 0 && score > frontScore) {
			DeltaVec(delta, gMonster[target].object->collBase, gMonster[owner].object->collBase);
			distance = delta[3];
			angle = VecAngle(gMonster[owner].position[0], gMonster[owner].position[2],
			    gMonster[target].position[0], gMonster[target].position[2]);
			angle = VecAngleDif(yaw, angle);
			if (target == gMonster[owner].target || target == owner)
				angle = 0;
			if (abs(angle) < SIGHT_ANGLE) {
				if (BSPTargetOK(owner, target)) {
					front = target;
					frontDistance = distance;
					frontScore = score;
				}
			} else if (score > rearScore && BSPTargetOK(owner, target)) {
				rear = target;
				rearDistance = distance;
				rearScore = score;
			}
		}
	}
	gMonster[owner].target = -1;
	gMonster[owner].inCombat = 0;
	if (front == -1) {
		front = rear;
		frontDistance = rearDistance;
	}
	if (front != -1) {
		gMonster[owner].target = front;
		gMonster[owner].distance = frontDistance;
	}
}

int PCMarchOrder(int owner)
{
	int i, member, order = 0;
	int banner = pc[owner].orderOps.banner;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (member == owner)
			return order;
		if (gMonster[member].active && !gMonster[member].status &&
		    pc[member].orderOps.banner == banner)
			order++;
	}
	return order;
}

void GetPartyMarchOrder(void)
{
	int i, owner;

	memset(gMarchOrder, 0, sizeof(gMarchOrder));
	for (i = 0; i < gPartyN; i++) {
		owner = gPartyI[i];
		gMarchOrder[owner] = PCMarchOrder(owner);
	}
}

void MonsterAIFindTarget(int owner)
{
	vec3_t origin;
	int rearDistance, angle, charm, yaw, distance, frontDistance, rear;
	int clear, front, bias, modifier, target, mode, bonus, limit;
	vec4_t delta;

	if (gMonster[owner].status || (gMonster[owner].flags & MONF_VANISHED) ||
	    (gMonster[owner].flags & MONF_IGNORE) || gMonster[owner].affliction[AFFLICT_CHARMED])
		return;
	if (gMonster[owner].flags & MONF_PEACEFUL) {
		clear = 1;
		if (gMonster[owner].definition && gMonster[owner].definition->type == MONTYPE_DIETY)
			clear = 0;
		if (clear) {
			gMonster[owner].target = -1;
			gMonster[owner].inCombat = 0;
			return;
		}
	}
	if (gMonster[owner].target == owner) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	}
	front = gMonster[owner].target;
	if (front != -1 && !gMonster[front].active) {
		gMonster[owner].target = -1;
		gMonster[owner].inCombat = 0;
	}
	front = gMonster[owner].target;
	if (front != -1) {
		if (gMonster[front].flags & MONF_INVISIBLE) {
			if (Random(100) > gMonster[owner].resist[RESIST_LIGHT] + 5) {
				gMonster[owner].target = -1;
				gMonster[owner].inCombat = 0;
			}
		} else if (gMonster[front].flags & MONF_HIDDEN) {
			if (Random(100) > gMonster[owner].resist[RESIST_LIGHT] + 50) {
				gMonster[owner].target = -1;
				gMonster[owner].inCombat = 0;
			}
		}
	}
	mode = 1;
	if (gMonster[owner].npcId && gMonster[owner].npc->enemy == -1) {
		if (gMonster[owner].npc->aloneTime > 0)
			return;
		mode = 2;
	}
	yaw = gMonster[owner].rotation[1];
	front = -1;
	frontDistance = SIGHT_DISTANCE;
	limit = SIGHT_DISTANCE;
	rear = -1;
	rearDistance = REAR_DISTANCE;
	VectorCopy(gMonster[owner].position, origin);
	for (target = MonstersInRadius(origin, SIGHT_DISTANCE); target != -1; target = gMonster[target].radiusNext) {
		if (!gMonster[target].active || gMonster[target].status || (gMonster[target].flags & MONF_VANISHED) ||
		    (gMonster[target].flags & MONF_FAUNA) || target == owner || MonsterInvulnerable(target, RESIST_MAVIN))
			continue;
		if ((gMonster[target].flags & MONF_INVISIBLE) && Random(100) > gMonster[owner].resist[RESIST_LIGHT] + 5)
			continue;
		if (target >= MAX_PC) {
			if (mode == 2)
				continue;
			charm = gMonster[target].affliction[AFFLICT_POSSESSED];
			if (charm > 0 && charm <= MAX_PC)
				charm = 1;
			else if (charm > MAX_PC)
				charm = 2;
			else
				charm = 0;
			if (charm != 1)
				continue;
		}
		modifier = target < MAX_PC ? gMarchOrder[target] : 0;
		bonus = gMonster[target].ability[ABILITY_PRESENCE] / 3 - 3;
		if (target < MAX_PC && (pc[target].role == ROLE_MONK || pc[target].role == ROLE_NINJA ||
		    pc[target].role == ROLE_ZENMASTER)) {
			bonus = -bonus;
			if (bonus < 0)
				modifier += abs(bonus);
		}
		if (bonus > 0)
			modifier -= Random(bonus + 1);
		if (target < MAX_PC)
			modifier -= SkillLevel(&pc[target], SKILL_LEADERSHIP) / 3;
		if (modifier > 0 && Random(modifier) > 0 && front != -1)
			continue;
		DeltaVec(delta, gMonster[target].object->collBase, gMonster[owner].object->collBase);
		distance = delta[3];
		if (mode == 2 && target == gMonster[owner].target)
			delta[3] = 0;
		modifier = gMonster[target].attractMod;
		if (HasTrait(target, TRAIT_GRAVEBIND) && gMonster[owner].definition &&
		    (gMonster[owner].definition->type == MONTYPE_UNDEAD || gMonster[owner].definition->type == MONTYPE_SHADOW))
			modifier -= 3;
		if (HasTrait(target, TRAIT_NATURESKEEPER) && gMonster[owner].definition &&
		    gMonster[owner].definition->type == MONTYPE_BEAST)
			modifier -= 3;
		if (OKHasTrait(target, TRAIT_SNEAK))
			modifier -= 2;
		if (gMonster[target].flags & MONF_HIDDEN) {
			modifier -= 3;
			if (front != -1)
				continue;
			if (Random(gMonster[owner].ability[ABILITY_INTELLECT]) < gMonster[target].ability[ABILITY_AGILITY])
				continue;
		}
		bias = 1024.0 * modifier;
		if (limit + bias < delta[3])
			continue;
		angle = VecAngle(gMonster[owner].position[0], gMonster[owner].position[2],
		    gMonster[target].position[0], gMonster[target].position[2]);
		angle = VecAngleDif(yaw, angle);
		if (target == gMonster[owner].target)
			angle = 0;
		if (abs(angle) < SIGHT_ANGLE) {
			if (gMonster[owner].target != -1) {
				if (target != gMonster[owner].target &&
				    distance >= gMonster[owner].distance - 256 + bias)
					continue;
				if (!BSPTargetOK(owner, target))
					continue;
				if (modifier > 0 && Random(modifier) > 0)
					gMonster[target].radiusNext = -1;
				if (front != -1 && modifier < 0)
					continue;
				front = target;
				limit = delta[3];
				frontDistance = distance;
			} else if (BSPTargetOK(owner, target)) {
				if (modifier > 0)
					gMonster[target].radiusNext = -1;
				front = target;
				limit = delta[3];
				frontDistance = distance;
			}
		} else if (distance < rearDistance + bias && BSPTargetOK(owner, target) && modifier >= 0) {
			rear = target;
			rearDistance = distance;
		}
	}
	if (gMonster[owner].inCombat) {
		if (front == -1) {
			front = gMonster[owner].target;
			if (front != -1) {
				if (!gMonster[front].active || gMonster[front].status || (gMonster[front].flags & MONF_VANISHED)) {
					front = -1;
					gMonster[owner].target = -1;
					gMonster[owner].inCombat = 0;
				} else {
					DeltaVec(delta, gMonster[front].object->collBase, gMonster[owner].object->collBase);
					frontDistance = delta[3];
					if (!BSPTargetOK(owner, front))
						gMonster[owner].flags |= MONF_APPROACH;
				}
			}
		}
	} else {
		gMonster[owner].target = -1;
	}
	if (front == -1) {
		front = rear;
		frontDistance = rearDistance;
	}
	if (front != -1) {
		gMonster[owner].target = front;
		gMonster[owner].distance = frontDistance;
	}
}

void MonsterAICheckLOC(int owner)
{
	vec4_t delta;
	vec3_t goal;
	int mode, height, area, exclude, found;

	if (gMultiPlayer && !gController)
		return;
	if (gMonster[owner].target != -1 && !(gMonster[owner].flags & MONF_IGNORE))
		return;
	if (gMonster[owner].flags & MONF_DESTNAV)
		return;
	if ((gMonster[owner].definition->flags & MONREC_MOUNT) ||
	    (gMonster[owner].definition->flags & MONREC_WARSHIP) ||
	    (gMonster[owner].definition->flags & MONREC_SHIPWRECK) ||
	    (gMonster[owner].definition->flags & MONREC_RAFT))
		return;
	VectorCopy(gMonster[owner].goal, goal);
	mode = MOVEMODE(gMonster[owner]);
	if (mode == MOVEMODE_WALK)
		goal[1] = gMonster[owner].object->collBase[1];
	else if (mode == MOVEMODE_FLY) {
		height = 0;
		if (gMonster[owner].definition)
			height = gMonster[owner].definition->flyHeight;
		if (height <= 0)
			height = FLY_HEIGHT;
		height += gMonster[owner].object->model->height;
		D6_AdjustBase(gTerrain, goal, height);
		if (goal[1] < gMonster[owner].goal[1])
			goal[1] = gMonster[owner].goal[1];
		if (goal[1] > gMonster[owner].object->collBase[1])
			goal[1] = gMonster[owner].object->collBase[1];
	}
	DeltaVec(delta, gMonster[owner].object->collBase, goal);
	if (delta[3] >= 1024)
		return;
	exclude = GetMonsterPathExclBits(owner);
	found = 0;
	area = InBSPArea(gMonster[owner].object->collBase);
	if (area != -1)
		found = FindRNDNavDest(gMonster[owner].object->collBase, goal, bspListBSP[area], exclude);
	if (!found && gTerrain->width > 0 && gTerrain->height > 0)
		found = FindRNDTerrNavDest(gMonster[owner].object->collBase, goal, exclude);
	if (found)
		VectorCopy(goal, gMonster[owner].goal);
	gMonster[owner].path.timer = 0;
	gMonster[owner].path.destNav = 0;
	gMonster[owner].path.lastNav = 0;
	gMonster[owner].path.destTnav = 0;
	gMonster[owner].path.lastTnav = 0;
	gMonster[owner].path.linkNav = 0;
	gMonster[owner].path.waitNav = 0;
	NetMsg_DSTACK(owner);
}

void IntrMonsterAnimSet(int owner, int first, int second, int third, int fourth)
{
	GraphObj *object = gMonster[owner].object;
	int count = 0;

	if (ASetLoaded(object, first)) {
		gMonster[owner].sequence = first;
		object->frame = object->model->sequences[gMonster[owner].sequence].first;
	}
	if (second != -1 && ASetLoaded(object, second))
		gMonster[owner].queue[count++] = second;
	if (third != -1 && ASetLoaded(object, third))
		gMonster[owner].queue[count++] = third;
	if (fourth != -1 && ASetLoaded(object, fourth))
		gMonster[owner].queue[count++] = fourth;
	for (; count < MAX_ANIMQUEUE; count++)
		gMonster[owner].queue[count] = -1;
}

void NextMonsterAnimSet(int owner, int first, int second, int third, int fourth)
{
	GraphObj *object = gMonster[owner].object;
	int count = 0;

	if (first != -1 && ASetLoaded(object, first))
		gMonster[owner].queue[count++] = first;
	if (second != -1 && ASetLoaded(object, second))
		gMonster[owner].queue[count++] = second;
	if (third != -1 && ASetLoaded(object, third))
		gMonster[owner].queue[count++] = third;
	if (fourth != -1 && ASetLoaded(object, fourth))
		gMonster[owner].queue[count++] = fourth;
	for (; count < MAX_ANIMQUEUE; count++)
		gMonster[owner].queue[count] = -1;
}

void StartWalk(int actor)
{
	IntrMonsterAnimSet(actor, Anim_Walk(actor, ASET_WALKLOOP), -1, -1, -1);
}

void StartRun(int actor)
{
	IntrMonsterAnimSet(actor, Anim_Run(actor, ASET_RUNLOOP), -1, -1, -1);
}

void StartFly(int actor)
{
	gMonster[actor].motion |= MOTION_FLY;
	IntrMonsterAnimSet(actor, Anim_TakeOff(actor, ASET_WALKLOOP), Anim_Run(actor, ASET_RUNLOOP), -1, -1);
}

void EndFly(int actor)
{
	gMonster[actor].motion &= ~MOTION_FLY;
	IntrMonsterAnimSet(actor, Anim_Landing(actor, ASET_READY), Anim_Ready(actor, ASET_READY), -1, -1);
}

void EndWalk(int actor)
{
	IntrMonsterAnimSet(actor, Anim_Ready(actor, ASET_READY), -1, -1, -1);
}

int RegrowAttachItem(int owner, int item)
{
	int added = 0;

	if (gMultiPlayer && !gController)
		return 0;
	gMonster[owner].regrowItem = 0;
	if (Item[item].type == ITEMTYPE_WEAPON && (Item[item].flags & ITEM_ATTACH)) {
		if (Item[item].flags & ITEM_2NDHAND) {
			if (!gMonster[owner].object->attachments[ATTACH_SWORD_L]) {
				added = 1;
				LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_L, item);
				NetMsg_NEWATTACH(owner, item, ATTACH_SWORD_L);
			}
		} else if (!gMonster[owner].object->attachments[ATTACH_SWORD_R]) {
			added = 1;
			LoadAttachItemObject(Item[item].model, owner, ATTACH_SWORD_R, item);
			NetMsg_NEWATTACH(owner, item, ATTACH_SWORD_R);
		}
	}
	return added;
}

void MonsterVanishRemove(int owner)
{
	GraphObj *object;

	if (owner < MAX_PC)
		return;
	ClearATQMonster(owner, 1);
	FreeMonsterAttachments(owner);
	gMonster[owner].flags &= ~MONF_FADEOUT;
	gMonster[owner].mode = MODE_HOLD;
	gMonster[owner].nextMode = MODE_HOLD;
	gMonster[owner].sequence = ASET_READY;
	gMonster[owner].animation = ASET_READY;
	object = gMonster[owner].object;
	object->visible = 0;
	RemOList(object, gMonster[owner].position);
	if (object->leaf != -1 && object->area != -1)
		bsp_remove_object(bspListBSP[object->area], object);
	if (object->tileX != -1 && object->tileY != -1)
		Tile_RemoveObject(gTerrain, object);
	gMonster[owner].position[0] = 0;
	gMonster[owner].position[1] = 0;
	gMonster[owner].position[2] = 0;
	gMonster[owner].flags |= MONF_VANISHED;
	gMonster[owner].flags &= ~MONF_VANISHING;
	if (gTargetId == (OBJID_MONSTER | owner))
		ClearTarget();
	if (gMultiPlayer && gController)
		NetMsg_MONVANISHREMOVE(owner);
}

void MonsterVanish(int owner)
{
	int current, minimum;

	if (gMonster[owner].flags & MONF_VANISHED)
		return;
	if (!(gMonster[owner].flags & MONF_FADEOUT)) {
		gMonster[owner].flags |= MONF_FADEOUT;
		current = GraphObj_GetTL(gMonster[owner].object);
		minimum = FADE_NONE;
		if (gMonster[owner].definition && (gMonster[owner].definition->flags & MONREC_TRANSLUCENT))
			minimum = FADE_TRANSLUCENT;
		if (current < minimum)
			current = minimum;
		Monster_SetFade(owner, 1, current, FADE_INVISIBLE, 500);
	}
	if (!gMonster[owner].fadeDir && (!gMultiPlayer || gController) && owner >= MAX_PC)
		MonsterVanishRemove(owner);
}

void SinkTheDead(int owner)
{
	int ready;

	if (owner < MAX_PC || !gMonster[owner].definition || gMonster[owner].mode != MODE_DEATH)
		return;
	ready = 0;
	if (gMonster[owner].object->tileX != -1) {
		if (gMonster[owner].position[1] > gMonster[owner].floor) {
			if (gMonster[owner].sinkTimer > g_frameMS)
				gMonster[owner].sinkTimer -= g_frameMS;
			else {
				gMonster[owner].sinkTimer = 100;
				gMonster[owner].position[1] -= 1.0;
			}
		} else {
			gMonster[owner].sinkTimer = 0;
			ready = 1;
		}
	}
	if (gMonster[owner].removeTimer > g_frameMS)
		gMonster[owner].removeTimer -= g_frameMS;
	else {
		gMonster[owner].removeTimer = 0;
		ready = 1;
	}
	if (gMonster[owner].definition->model == MONMDL_GHOST || gMonster[owner].definition->model == MONMDL_WRAITH) {
		if (gMonster[owner].sequence == Anim_DeadDown(owner, ASET_DEADDOWN) ||
		    gMonster[owner].queue[0] == Anim_DeadDown(owner, ASET_DEADDOWN))
			ready = 1;
	}
	if (ready && !(gMonster[owner].flags & MONF_VANISHING) && !(gMonster[owner].flags & MONF_VANISHED)) {
		MonsterVanish(owner);
		gMonster[owner].flags |= MONF_VANISHING;
	}
}

int CheckModeAnim(int owner)
{
	int duration, percent, time;
	int sequence;

	if (gMonster[owner].regrowItem)
		RegrowAttachItem(owner, gMonster[owner].regrowItem);

	percent = 0;
	switch (gMonster[owner].mode) {
	case MODE_BLOCK: case MODE_WOUND:
		gMonster[owner].mode = gMonster[owner].nextMode;
		gMonster[owner].sequence = sequence = gMonster[owner].animation;
		if (gMonster[owner].mode == MODE_MOVE) {
			gMonster[owner].mode = MODE_READY;
			gMonster[owner].action = gMonster[owner].nextMode = MODE_READY;
			gMonster[owner].sequence = gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
		}
		return 0;

	case MODE_SPELL:
		if (gMonster[owner].mode == MODE_SPELL) {
			if (OKHasTrait(owner, TRAIT_QUICKSPEAK))
				percent = 20;
			if (owner < MAX_PC)
				percent += SkillLevel(&pc[owner], SKILL_INCANTATION);
		}

	case MODE_FIGHT:
		if (gMonster[owner].mode == MODE_FIGHT) {
			if (gMonster[owner].attackFlags & ATTACKF_2NDWEAPON) {
				gMonster[owner].nextMode = gMonster[owner].mode = MODE_READY;
				gMonster[owner].action = 0;
				gMonster[owner].sequence = gMonster[owner].animation = Anim_Ready(owner, ASET_COMBATREADY);
				gMonster[owner].timer = 0;
				return 1;
			}
			if (OKHasTrait(owner, TRAIT_TIGERSTRIKE))
				percent = 20;
			if (owner < MAX_PC)
				percent += SkillLevel(&pc[owner], SKILL_PROWESS);
		}

	case MODE_USE: case MODE_STEAL: case MODE_GIVE:
		time = MonsterRampTime(owner);
		if (gMonster[owner].mode == MODE_FIGHT)
			time = FightRampAdjust(owner, time);
		gMonster[owner].mode = MODE_WAIT;
		gMonster[owner].woundCount = 0;
		if (percent > 0) {
			duration = time * percent / 100;
			time -= duration;
		}
		if (time < 500)
			time = 500;
		time = time * PHASE_SCALE;
		duration = time;
		if (gMonster[owner].timer < duration)
			gMonster[owner].timer = duration;
		gMonster[owner].nextMode = MODE_WAIT;
		gMonster[owner].action = 0;
		sequence = Anim_Ready(owner, ASET_COMBATREADY);
		gMonster[owner].animation = sequence;
		break;

	case MODE_DEATH:
		if (gMonster[owner].sequence == Anim_DeadDown(owner, ASET_DEADDOWN))
			gMonster[owner].object->shadow = SHADOW_NONE;
		if ((gMonster[owner].flags & MONF_FELL) && gMonster[owner].queue[0] == Anim_DeadDown(owner, ASET_DEADDOWN)) {
			D6_AdjustBase(gTerrain, gMonster[owner].position, 0);
			gMonster[owner].flags &= ~MONF_FELL;
		}
		break;

	case MODE_ENTRY:
		if (gMonster[owner].flags & MONF_GUARD) {
			gMonster[owner].mode = MODE_GUARD;
			gMonster[owner].nextMode = MODE_GUARD;
		} else {
			gMonster[owner].mode = MODE_READY;
			gMonster[owner].nextMode = MODE_READY;
		}
		gMonster[owner].action = 0;
		gMonster[owner].sequence = gMonster[owner].animation = Anim_Ready(owner, ASET_READY);
		break;

	case MODE_DISARM:
		gMonster[owner].sequence = gMonster[owner].animation = Anim_Ready(owner, ASET_PICKLOOP);
		return 0;
	}
	return 1;
}

void MonsterAnimate(int owner, int ticks)
{
	GraphObj *object;
	unsigned j;
	int i, step, turn, mimic;

	if (gMonster[owner].status < STATUS_DEAD && gMonster[owner].mode == MODE_WAIT &&
	    (gMonster[owner].status == STATUS_STONE || gMonster[owner].affliction[AFFLICT_ASLEEP] ||
	    gMonster[owner].affliction[AFFLICT_PARALYZED]))
		return;

	object = gMonster[owner].object;
	mimic = 0;
	if (gMonster[owner].definition && gMonster[owner].definition->model == MONMDL_MIMIC)
		mimic = 1;
	if (!object->rot && !mimic &&
	    ((gMonster[owner].motion & MOTION_CRASH) || gMonster[owner].sequence == Anim_Death(owner, ASET_DEATH))) {
		turn = gMonster[owner].spellCycle / 2;
		if (turn > 32)
			turn = 32;
		else if (turn < -32)
			turn = -32;
		turn *= ticks;
		if (abs(turn) > 4) {
			gMonster[owner].rotation[1] += turn;
			if (!(gMonster[owner].motion & MOTION_CRASH) && !(gMonster[owner].motion & MOTION_CRASHED))
				gMonster[owner].spellCycle -= turn;
		}
	}

	step = 1;
	if (gMonster[owner].flags & MONF_SKIPANIM) {
		step = 3;
		i = object->frame - object->model->sequences[gMonster[owner].sequence].first;
		if (i < 8)
			step = 100;
		else {
			i = object->model->sequences[gMonster[owner].sequence].last - object->frame;
			if (i < 1)
				i = 1;
			if (i < step)
				step = i;
		}
	}

	for (i = 0; i < ticks; i++) {
		object->frame += step;
		if (object->frame > object->model->sequences[gMonster[owner].sequence].last) {
			gMonster[owner].flags &= ~MONF_SKIPANIM;
			step = 1;
			if (CheckModeAnim(owner) && gMonster[owner].queue[0] != -1) {
				gMonster[owner].sequence = gMonster[owner].queue[0];
				for (j = 0; j < MAX_ANIMQUEUE - 1; j++)
					gMonster[owner].queue[j] = gMonster[owner].queue[j + 1];
				gMonster[owner].queue[MAX_ANIMQUEUE - 1] = -1;
			}
			object->frame = object->model->sequences[gMonster[owner].sequence].first;
		}
	}
}

void Monster2MonsterCollideAI(int owner, int other)
{
	Monster *a = &gMonster[owner], *b;
	int allied, otherAllied, different;

	if (a->blockedBy == other) {
		if (a->blockCount < 16) {
			a->blockCount++;
			return;
		}
	} else {
		a->blockCount = 0;
		a->blockedBy = other;
		return;
	}

	allied = 0;
	if (ALLIED(a))
		allied = 1;
	if (other < MAX_PC) {
		if (!a->npcId && !allied) {
			if (a->target != other)
				a->path.timer = 0;
			Monster_SetTarget(owner, other, 1);
		}
		return;
	}

	b = &gMonster[other];
	otherAllied = 0;
	if (ALLIED(b))
		otherAllied = 1;
	if (allied != otherAllied || a->target == b->target)
		goto idle;
	if (a->target == -1) {
		Monster_SetTarget(owner, b->target, 1);
		a->path.timer = 0;
	} else if (b->target == -1) {
		Monster_SetTarget(other, a->target, 1);
		b->path.timer = 0;
	} else if (b->distance < a->distance) {
		Monster_SetTarget(owner, b->target, 1);
		a->path.timer = 0;
	}
	return;

idle:
	if (a->target != -1 || b->target != -1 || (a->flags & MONF_DESTNAV))
		return;
	different = a->goal[0] != b->goal[0] || a->goal[2] != b->goal[2];
	if (different && owner < other) {
		VectorCopy(b->goal, a->goal);
		a->goal[1] = a->goal[1] + a->object->model->height - b->object->model->height;
		a->path.destNav = b->path.destNav;
		a->path.lastNav = b->path.lastNav;
		a->path.destTnav = b->path.destTnav;
		a->path.lastTnav = b->path.lastTnav;
		NetMsg_DSTACK(owner);
	} else if (!!a->path.destNav && a->path.destNav == b->path.destNav) {
		a->path.destNav = 0;
		a->path.lastNav = 0;
		NetMsg_DSTACK(owner);
	} else if (!!a->path.destTnav && a->path.destTnav == b->path.destTnav) {
		a->path.destTnav = 0;
		a->path.lastTnav = 0;
		NetMsg_DSTACK(owner);
	}
}

void Monster_StopWalk(int owner, int force)
{
	Monster *actor = &gMonster[owner];

	if (actor->mode == MODE_MOVE) {
		actor->mode = MODE_READY;
		actor->nextMode = MODE_READY;
		actor->action = MOVE_WALK;
		actor->timer = 0;
		EndWalk(owner);
	} else if (actor->mode == MODE_READY) {
		if (actor->sequence == ASET_TALKA || actor->sequence == ASET_TALKB || actor->sequence == ASET_TALKC)
			return;
		if (!Anim_ISReady(actor->sequence) || force)
			EndWalk(owner);
	}
}

void BreathUnderwater(int owner, int elapsed)
{
	mat3_t matrix;
	vec3_t position;
	char message[256];
	float pitch;
	int height, bubbles, sides, base, damage, cost, half;

	gMonster[owner].motion &= ~MOTION_HOLDBREATH;
	if ((gMultiPlayer && !gController) || gMonster[owner].status)
		return;
	if (!(gMonster[owner].motion & MOTION_WATER)) {
		if (gMonster[owner].currentAir < gMonster[owner].maxAir) {
			RefreshAirSupply(owner);
			if (owner < MAX_PC) {
				gPartyU[owner] = 1;
				NetMsg_PMAN(owner);
			}
		}
		return;
	}
	height = gMonster[owner].height;
	pitch = 0;
	if (owner < MAX_PC && (gMonster[owner].flags & MONF_FOLLOWER))
		height = gMonster[gBannerLeader[pc[owner].orderOps.banner]].height;
	if (owner < MAX_PC && g_SwimRot_ENABLE && PCSwimRot[owner]) {
		half = height / 2;
		pitch = half * PCSwimRot[owner] / 256.0;
	}
	pitch += 192.0;
	if (gMonster[owner].position[1] + height - pitch >= gMonster[owner].waterLevel) {
		if (gMonster[owner].currentAir < gMonster[owner].maxAir) {
			RefreshAirSupply(owner);
			if (owner < MAX_PC) {
				gPartyU[owner] = 1;
				NetMsg_PMAN(owner);
			}
		}
		return;
	}
	gMonster[owner].motion |= MOTION_HOLDBREATH;
	if (gMonster[owner].breathDelay > g_frameMS) {
		gMonster[owner].breathDelay -= g_frameMS;
		return;
	}
	gMonster[owner].breathDelay = 4000;
	cost = 4;
	if (gMonstersRamping) {
		gMonster[owner].breathElapsed += elapsed;
		if ((int)(gMonster[owner].breathElapsed / PHASE_SCALE) < cost)
			cost = 0;
	}
	if (cost) {
		UseAirSupply(owner, cost);
		gMonster[owner].breathElapsed = 0;
	}
	bubbles = 1;
	if (gMonster[owner].flags & MONF_FOLLOWER)
		bubbles = 0;
	if (gMonster[owner].definition && (gMonster[owner].definition->flags & MONREC_SWIM)) {
		bubbles = 0;
		gMonster[owner].currentAir = gMonster[owner].maxAir;
	}
	if (gMonster[owner].currentAir <= 0) {
		gMonster[owner].currentAir = 0;
		sides = gMonster[owner].maxHP / 10;
		if (sides < 2)
			sides = 2;
		base = gMonster[owner].maxHP / 10;
		if (base < 1)
			base = 1;
		damage = DamageDice(1, sides, base);
		if (DamageMonster(owner, damage, -1, message, -1, RESIST_DROWN) && owner < MAX_PC) {
			sprintf(zStr, spokestr[57], MyName(owner));
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
			NetMsg_SFX_Ex(pc[owner].gender == GENDER_FEMALE ? SFX_FEMALE_DROWN : SFX_MALE_DROWN, SFXKIND_MONSTER, owner, 0);
			if (message)
				CombatMessage(0, message, 1000, COLOR_WHITE);
		}
		return;
	}
	if (bubbles) {
		position[0] = gMonster[owner].position[0];
		position[1] = gMonster[owner].position[1] + height - pitch;
		position[2] = gMonster[owner].position[2];
		NetMsg_EFX(EFX_BUBBLES, position, matrix, position, -1, -1, -1, 0, -1);
	}
	if (owner < MAX_PC) {
		gPartyU[owner] = 1;
		NetMsg_PMAN(owner);
	}
}

void FletchArrows(int owner)
{
	int slot, item;

	if (gMultiPlayer && !gController)
		return;
	slot = pc[owner].quiver;
	if (slot != -1) {
		item = pc[owner].inventory[slot].id;
		if (item && Item[item].type == ITEMTYPE_AMMO && pc[owner].inventory[slot].quantity < 50) {
			pc[owner].inventory[slot].quantity++;
			NetMsg_INVCHARGES(owner, slot);
		}
	}
}

void SetVampireBoon(int owner)
{
	int old;

	if ((!gMultiPlayer || gController) && HasTrait(owner, TRAIT_VAMPIRISM)) {
		old = gPCVampireBoon[owner];
		if (gWorldClock >= 600 && gWorldClock < 700)
			gPCVampireBoon[owner] = 0;
		else if (gWorldClock >= 700 && gWorldClock < 900)
			gPCVampireBoon[owner] = -2;
		else if (gWorldClock >= 900 && gWorldClock < 1700)
			gPCVampireBoon[owner] = -4;
		else if (gWorldClock >= 1700 && gWorldClock < 1800)
			gPCVampireBoon[owner] = -2;
		else if (gWorldClock >= 1800 && gWorldClock < 2000)
			gPCVampireBoon[owner] = 0;
		else
			gPCVampireBoon[owner] = 3;
		if (old != gPCVampireBoon[owner]) {
			gMonster[owner].hitMod -= old;
			gMonster[owner].dodgeMod -= old;
			gMonster[owner].damageMod -= old;
			gMonster[owner].speedMod -= old;
			gMonster[owner].hitMod += gPCVampireBoon[owner];
			gMonster[owner].dodgeMod += gPCVampireBoon[owner];
			gMonster[owner].damageMod += gPCVampireBoon[owner];
			gMonster[owner].speedMod += gPCVampireBoon[owner];
			NetMsg_PMAN(owner);
		}
	}
}

void UpdateMONAffli(int owner, int elapsed)
{
	int i, duration, changed = 0, slot;

	i = 0;
	while (AffliDurList[i] != -1) {
		slot = AffliDurList[i++];
		if (gMonster[owner].affliction[slot]) {
			duration = gMonster[owner].affliction[slot] * PHASE_SCALE;
			if (duration > elapsed) {
				duration -= elapsed;
				SetAffli(owner, slot, duration / PHASE_SCALE);
			} else {
				SetAffli(owner, slot, 0);
				changed = 1;
			}
		}
	}
	i = gMonster[owner].affliction[AFFLICT_POSSESSED];
	if (i) {
		i--;
		if (!gMonster[i].active || gMonster[i].status) {
			SetAffli(owner, AFFLICT_POSSESSED, 0);
			sprintf(zStr, combatstr[149], MyName(owner));
			CombatMessage(0, zStr, 1000, COLOR_WHITE);
			changed = 1;
		}
	}
	if (changed)
		NetMsg_AFFLI(owner);
}

int MonsterNpcStop(int owner)
{
	vec4_t delta;
	int i, found;

	if (gNpcStopTime <= 0)
		return 0;
	found = 0;
	for (i = 0; i < MAX_GENENC; i++) {
		if (gGenEncSlot[i] == owner)
			found = 1;
	}
	if (!found)
		return 0;
	for (i = 0; i < gPartyN; i++) {
		DeltaVec(delta, gMonster[owner].position,
		    gMonster[gPartyI[i]].position);
		if (delta[3] < (gViewDist + 1) * TILE_SIZE)
			return 0;
	}
	return 1;
}

void Monster_ValidateTarget(int owner)
{
	if (gMonster[owner].target >= 0 && !gMonster[gMonster[owner].target].active)
		Monster_SetTarget(owner, -1, 0);
	if (gMonster[owner].faceTarget >= 0 && !gMonster[gMonster[owner].faceTarget].active)
		gMonster[owner].faceTarget = -1;
	if (gMonster[owner].npcId == NPC_GEZERREDRA2 && gMonster[owner].active) {
		Monster_SetTarget(owner, -1, 0);
		if (gMonster[owner].npc)
			gMonster[owner].npc->enemy = -1;
	}
	if (gMonster[owner].monsterId == MON_MONKEYWITHOBJECT) {
		if (gMonster[owner].target != -1 || !(gMonster[owner].flags & MONF_IGNORE)) {
			VectorCopy(gMonster[owner].object->collBase, gMonster[owner].goal);
			gMonster[owner].path.timer = 0;
		}
		Monster_SetTarget(owner, -1, 0);
		gMonster[owner].flags |= MONF_IGNORE;
	}
}

int IMustRun(int actor)
{
	return gMonster[actor].monsterId == MON_MONKEYWITHOBJECT;
}

void MonsterUpdateMON(int owner, int ticks)
{
	double drop;
	float step;
	vec3_t stepVec;
	NPC *npc;
	char message[256];
	int status;
	float selfRadius;
	vec4_t delta;
	int height;
	float speed;
	int flag;
	int physics;
	int odds;
	int index;
	float radius;
	int result;
	vec3_t old;
	MonRec *definition;
	MoveRequest request;
	int mode = MOVEMODE_WALK;
	vec3_t dest;
	Monster *actor;
	int range;
	int id;
	MonsterSounds *sounds;
	int turned;
	Monster *mover;
	int changed;
	int value;
	int damage;
	int ramp;
	int delay;

	Monster_ValidateTarget(owner);
	gMonster[owner].motion &= ~MOTION_PROPEL;
	ramp = gRampUpSubtract;
	CheckEnchants(owner, ramp);
	if (gMonster[owner].fadeDir)
		Monster_DoFade(owner);
	if (gStopMonsters)
		return;
	if (ticks > 0)
		MonsterAnimate(owner, ticks);
	if (gMonster[owner].mode == MODE_DEATH)
		SinkTheDead(owner);
	definition = gMonster[owner].definition;
	if (definition->flags & MONREC_EYES) {
		if (gMonster[owner].definition->model == MONMDL_SPECKNIGHT)
			TwiddleEyes(gMonster[owner].object, EYES_OPEN);
		else if (gMonster[owner].status) {
			TwiddleEyes(gMonster[owner].object, EYES_CLOSED);
		} else {
			if (gMonster[owner].object->visibility[EYES_OPEN]) {
				if (ticks && !Random(16 / ticks))
					TwiddleEyes(gMonster[owner].object, EYES_CLOSED + Random(3));
			} else if (gMonster[owner].object->visibility[EYES_CLOSED]) {
				TwiddleEyes(gMonster[owner].object, EYES_OPEN);
			} else if (ticks && !Random(8 / ticks)) {
				TwiddleEyes(gMonster[owner].object, EYES_OPEN);
			}
		}
	}
	if (gMonster[owner].flags & MONF_FADEOUT) {
		MonsterVanish(owner);
		if (gMonster[owner].flags & MONF_VANISHED)
			return;
		gMonster[owner].flags |= MONF_VANISHING;
	}
	if (gMonster[owner].flags & MONF_ENTRY) {
		gMonster[owner].object->visible = 1;
		step = g_frameMS * 768.0 / 1000.0;
		if (gMonster[owner].offset[1] > step)
			gMonster[owner].offset[1] -= step;
		else if (gMonster[owner].offset[1] < -step)
			gMonster[owner].offset[1] += step;
		else {
			gMonster[owner].offset[1] = 0;
			gMonster[owner].flags &= ~MONF_ENTRY;
			SetMonsterShadow(owner);
		}
	}
	if (gMonster[owner].path.timer > g_frameMS)
		gMonster[owner].path.timer -= g_frameMS;
	else
		gMonster[owner].path.timer = 0;
	sounds = MONSTER_SOUNDS(owner);
	if (sounds->groups[MONSND_MOVE].timer > g_frameMS)
		sounds->groups[MONSND_MOVE].timer -= g_frameMS;
	else
		sounds->groups[MONSND_MOVE].timer = 0;
	if (MONSTER_SOUNDS(owner)->groups[MONSND_IDLE].timer > g_frameMS)
		MONSTER_SOUNDS(owner)->groups[MONSND_IDLE].timer -= g_frameMS;
	else
		MONSTER_SOUNDS(owner)->groups[MONSND_IDLE].timer = 0;
	if (!gMonster[owner].status || gMonster[owner].status == STATUS_INANIMATE) {
		if (ramp < gMonster[owner].timer)
			gMonster[owner].timer -= ramp;
		else
			gMonster[owner].timer = 0;
	}
	UpdateMONAffli(owner, ramp);
	if (gMonster[owner].mode == MODE_WAIT && gMonster[owner].timer < 1) {
		if (gMonster[owner].flags & MONF_GUARD) {
			gMonster[owner].mode = MODE_GUARD;
			gMonster[owner].nextMode = MODE_GUARD;
		} else {
			gMonster[owner].mode = MODE_READY;
			gMonster[owner].nextMode = MODE_READY;
		}
		gMonster[owner].timer = 0;
	}
	if (gMonster[owner].mode != MODE_WAIT) {
		SetAffli(owner, AFFLICT_ASLEEP, 0);
		SetAffli(owner, AFFLICT_PARALYZED, 0);
	}
	if (gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_MOVE || gMonster[owner].mode == MODE_WAIT)
		gMonster[owner].woundCount = 0;
	if (!(gMonster[owner].flags & MONF_INVULNERABLE)) {
		if (!gMultiPlayer || gController) {
			if (!gMonster[owner].status && gMonster[owner].affliction[AFFLICT_POISONED]) {
				int timer;

				timer = gMonster[owner].affliction[AFFLICT_POISONTIMER] * PHASE_SCALE;
				if (timer > ramp) {
					timer -= ramp;
					SetAffli(owner, AFFLICT_POISONTIMER, timer / PHASE_SCALE);
				} else {
					SetAffli(owner, AFFLICT_POISONTIMER, gMonster[owner].affliction[AFFLICT_POISONINTERVAL]);
					if (gMonster[owner].currentHP > gMonster[owner].affliction[AFFLICT_POISONED]) {
						gMonster[owner].currentHP -= gMonster[owner].affliction[AFFLICT_POISONED];
						NetMsg_PMAN(owner);
						sprintf(zStr, spokestr[58], MyName(owner), gMonster[owner].affliction[AFFLICT_POISONED]);
						CombatMessage(0, zStr, 1000, COLOR_WHITE);
					} else {
						gMonster[owner].currentHP = 1;
						DamageMonster(owner, 1000, -1, message, -1, -1);
						if (gMonster[owner].status) {
							sprintf(zStr, spokestr[59], MyName(owner));
							CombatMessage(0, zStr, 1000, COLOR_WHITE);
						}
					}
				}
			}
			if (gCrushFlag && (gMonster[owner].flags & MONF_CRUSHED)) {
				gMonster[owner].flags &= ~MONF_CRUSHED;
				damage = DamageDice(1, 5, 1);
				if (gMonster[owner].flags & MONF_FAUNA)
					damage = 1000;
				id = crushSfx[Random(10)];
				if (DamageMonster(owner, damage, -1, message, id, -1)) {
					if (gMonster[owner].flags & MONF_FAUNA)
						sprintf(zStr, spokestr[60], MyName(owner), gMonster[owner].maxHP);
					else
						sprintf(zStr, spokestr[60], MyName(owner), damage);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
					if (message)
						CombatMessage(0, message, 1000, COLOR_WHITE);
				}
			}
		}
	} else {
		gMonster[owner].currentAir = gMonster[owner].maxAir;
	}
	if (MonsterNpcStop(owner))
		return;
	BreathUnderwater(owner, ramp);
	if ((gMonster[owner].mount != -1 && gMonster[gMonster[owner].mount].status == STATUS_INANIMATE) ||
	    (gMonster[owner].mountSlot != -1 && gMonster[owner].status != STATUS_INANIMATE))
		return;
	actor = &gMonster[owner];
	index = owner;
	mover = actor;
	if (actor->mount != -1) {
		index = actor->mount;
		gMonster[index].motion &= ~MOTION_PROPEL;
		mover = &gMonster[index];
		mover->target = actor->target;
		mover->inCombat = actor->inCombat;
		mover->distance = actor->distance;
		VectorCopy(actor->goal, mover->goal);
		mover->goal[1] = mover->goal[1] + mover->object->model->height -
		    actor->object->model->height;
	}
	VectorCopy(mover->position, old);
	GetPhysicsFlags(mover, &physics, &changed);
	if (gMonster[owner].status) {
		if (actor->definition->model == MONMDL_MIMIC)
			return;
	} else {
		if ((gMonster[owner].definition->flags & MONREC_MOUNT) ||
		    (gMonster[owner].definition->flags & MONREC_WARSHIP) ||
		    (gMonster[owner].definition->flags & MONREC_SHIPWRECK) ||
		    (gMonster[owner].definition->flags & MONREC_RAFT)) {
			gMonster[owner].target = -1;
			gMonster[owner].inCombat = 0;
		}
		if (mover->mode == MODE_MOVE || mover->mode == MODE_READY) {
			if (mover->path.timer <= 0) {
				mover->path.timer = 1000;
				if ((gMonster[owner].monsterId == MON_MONKEYWITHOBJECT || gMonster[owner].npcId == NPC_TOADVILLAGER) && !Random(8))
					VectorCopy(gMonster[owner].object->collBase, gMonster[owner].goal);
				MonsterAICheckLOC(owner);
				id = gMonster[owner].affliction[AFFLICT_POSSESSED];
				flag = id > 0 && id <= MAX_PC;
				status = flag;
				if (gMonster[owner].affliction[AFFLICT_INSANE]) {
					if (Random(2))
						status = 1;
					else
						status = flag;
				}
				if (status)
					PCAIFindTarget(owner, SIGHT_DISTANCE);
				else
					MonsterAIFindTarget(owner);
				MonsterAIPathToTarget(index, owner, actor->target);
			}
		} else
			VectorCopy(mover->object->collBase, mover->nextGoal);
		sounds = MONSTER_SOUNDS(owner);
		if (sounds->groups[MONSND_IDLE].timer <= 0) {
			if ((!gMonster[owner].npcId || !gTalkBit[owner]) &&
			    ((gMonster[owner].flags & MONF_FAUNA) ||
			    (gMonster[owner].target != -1 && gMonster[owner].distance < MONSOUND_DISTANCE)) &&
			    Random(5) == 3)
				PlayMonSound(owner, MONSND_IDLE);
			MONSTER_SOUNDS(owner)->groups[MONSND_IDLE].timer = MONSOUND_DELAY + Random(MONSOUND_DELAY);
		}
		if (actor->definition->model == MONMDL_MIMIC)
			goto attack;
		VectorCopy(mover->nextGoal, dest);
		if ((mover->mode == MODE_MOVE || mover->mode == MODE_READY ||
		     mover->mode == MODE_WAIT) &&
		    (mover->flags & MONF_FLIER) && mover->definition->flightChance > 0) {
			if (mover->motion & MOTION_FLY) {
				if (gCrushFlag && Random(30) == 15) {
					if (Random(100) > mover->definition->flightChance) {
						if (mover->mode == MODE_MOVE)
							mover->action = MOVE_WALK;
						EndFly(index);
					}
				}
			} else if (gCrushFlag && Random(30) == 15) {
				if (Random(100) < mover->definition->flightChance) {
					if (mover->mode == MODE_MOVE)
						mover->action = MOVE_FLY;
					StartFly(index);
				}
			}
		}
		mode = MOVEMODE(gMonster[index]);
		if (mode == MOVEMODE_WALK)
			dest[1] = mover->object->collBase[1];
		else if (mode == MOVEMODE_FLY) {
			height = 0;
			if (mover->definition)
				height = mover->definition->flyHeight;
			if (height <= 0)
				height = FLY_HEIGHT;
			height += mover->object->model->height;
			D6_AdjustBase(gTerrain, dest, height);
			if (dest[1] < mover->nextGoal[1])
				dest[1] = mover->nextGoal[1];
			if ((actor->target == -1 || (actor->flags & MONF_IGNORE) || (mover->flags & MONF_HIGHFLIER)) &&
			    dest[1] > mover->object->collBase[1])
				dest[1] = mover->object->collBase[1];
			mover->motion |= MOTION_PROPEL;
		} else if (actor->target != -1)
			mover->motion |= MOTION_PROPEL;
		DeltaVec(delta, mover->object->collBase, dest);
		if (mover->speed != 0)
			delay = 0;
		else {
			delta[3] = 0;
			VectorCopy(mover->object->collBase, mover->nextGoal);
			delay = 5000;
		}
		if (delta[3] > 32.0) {
			if (!WaterStatus(mover->nextGoal)) {
				if ((mover->definition->flags & MONREC_SWIM) && !(mover->definition->flags & MONREC_AMPHIBIAN)) {
					delta[3] = 0;
					VectorCopy(mover->object->collBase, mover->nextGoal);
					delay = 2000;
				}
			} else if (!(mover->definition->flags & MONREC_SWIM) &&
			    !(mover->definition->flags & MONREC_AMPHIBIAN)) {
				delta[3] = 0;
				VectorCopy(mover->object->collBase, mover->nextGoal);
				delay = 2000;
			}
		}
		if (delta[3] > 32.0) {
			if (mode != MOVEMODE_WALK)
				mover->motion |= MOTION_PROPEL;
			if (mover->mode == MODE_READY && mover->speed > 0) {
				mover->mode = MODE_MOVE;
				mover->nextMode = MODE_MOVE;
				mover->action = MOVE_WALK;
				mover->timer = 0;
				StartWalk(index);
			}
			if (mover->mode != MODE_MOVE &&
			    (mover->sequence == ASET_FLYREADY || mover->sequence == ASET_FLYLOOP) &&
			    !(mover->definition->flags & MONREC_FLY) && !(mover->flags & MONF_FLIER) &&
			    mover->definition->flightChance > 0) {
				mover->action = MOVE_WALK;
				EndFly(index);
			}
			if (mover->mode == MODE_MOVE) {
				if (!(mover->flags & MONF_FAUNA) && Anim_ISReady(mover->sequence)) {
					mover->nextMode = MODE_MOVE;
					mover->action = MOVE_WALK;
					StartWalk(index);
				}
				definition = mover->definition;
				if (!(definition->flags & MONREC_FLY) && !(mover->flags & MONF_FLIER) && definition->flightChance > 0) {
					if (mover->action == MOVE_WALK && (mover->flags & MONF_APPROACH)) {
						range = 20;
						if (actor->target != -1 &&
						    actor->distance > 2 * mover->definition->flyHeight)
							range = 6;
						if (gCrushFlag && !Random(range)) {
							if (Random(100) < mover->definition->flightChance) {
								mover->action = MOVE_FLY;
								StartFly(index);
							}
						}
					} else if (mover->action == MOVE_FLY) {
						odds = 20;
						if (actor->target != -1 &&
						    actor->distance < mover->definition->flyHeight)
							odds = 0;
						if (gCrushFlag && !Random(odds)) {
							if (Random(100) >= mover->definition->flightChance) {
								mover->action = MOVE_WALK;
								EndFly(index);
							}
						}
					}
				} else if (mover->definition->flags & MONREC_RUN) {
					result = IMustRun(index);
					if (mover->action == MOVE_WALK) {
						if ((actor->target != -1 && actor->distance > RUN_DISTANCE) ||
						    (actor->target == -1 && result)) {
							mover->action = MOVE_RUN;
							StartRun(index);
						}
					} else if (mover->action == MOVE_RUN) {
						if ((actor->target == -1 && !result) ||
						    (actor->target != -1 && actor->distance < WALK_DISTANCE)) {
							mover->action = MOVE_WALK;
							StartWalk(index);
						}
					}
				}
				if (MONSTER_SOUNDS(owner)->groups[MONSND_MOVE].timer <= 0) {
					if ((gMonster[owner].flags & MONF_FAUNA) ||
					    (gMonster[owner].target != -1 && gMonster[owner].distance < MONSOUND_DISTANCE))
						PlayMonSound(owner, MONSND_MOVE);
					MONSTER_SOUNDS(owner)->groups[MONSND_MOVE].timer = MONSOUND_DELAY + Random(MONSOUND_DELAY);
				}
				value = VecAngle(mover->object->collBase[0], mover->object->collBase[2],
				    mover->nextGoal[0], mover->nextGoal[2]);
				if (fabs(delta[0]) > 1 || fabs(delta[2]) > 1)
					turned = MonsterRotate(index, value);
				else
					turned = 1;
				if (mover->flags & MONF_FAUNA)
					turned = 1;
				if (mode != MOVEMODE_WALK)
					turned = 1;
				if (turned >= 0) {
					value = delta[3];
					speed = mover->speed;
					if (mover->action == MOVE_RUN)
						speed *= 2.5;
					speed = g_frameMS * speed / gUPDFreq;
					if (value < speed || value <= ARRIVE_DISTANCE) {
						mover->path.timer = 0;
						mover->position[2] = mover->nextGoal[2];
						mover->position[0] = mover->nextGoal[0];
					} else {
						VectorSubtract(mover->nextGoal, mover->object->collBase, stepVec);
						VectorNormalize(stepVec);
						VectorScale(stepVec, speed, stepVec);
						Vec3_AddVec3(mover->position, stepVec);
						if (stepVec[1] < 0) {
							drop = fabs(stepVec[1]);
							if (fabs(stepVec[0]) < drop && fabs(stepVec[2]) < drop)
								mover->motion |= MOTION_DESCEND;
						}
					}
				}
			}
		} else {
			if (!gMultiPlayer || gController || !(mover->flags & MONF_NETMOVE)) {
				if (mover->mode == MODE_MOVE)
					mover->path.timer = delay;
				if ((mover->sequence == ASET_FLYREADY || mover->sequence == ASET_FLYLOOP) &&
				    !(mover->definition->flags & MONREC_FLY) && !(mover->flags & MONF_FLIER) &&
				    mover->definition->flightChance > 0) {
					if (mover->mode == MODE_MOVE) {
						mover->action = MOVE_WALK;
						mover->mode = MODE_READY;
						mover->nextMode = MODE_READY;
						mover->timer = 0;
					}
					EndFly(index);
				} else
					Monster_StopWalk(index, changed);
			}
		}
		if (actor->target != -1 && mover->mode != MODE_MOVE)
			FaceMyTarget(index, actor->target);
	}
	if (mode == MOVEMODE_FLY && (actor->target == -1 || (mover->flags & MONF_HIGHFLIER)) && !mover->affliction[AFFLICT_PARALYZED] &&
	    !mover->affliction[AFFLICT_ASLEEP]) {
		VectorCopy(mover->position, dest);
		range = 0;
		if (mover->definition)
			range = mover->definition->flyHeight;
		if (range <= 0)
			range = FLY_HEIGHT;
		D6_AdjustBase(gTerrain, dest, range);
		if (mover->position[1] < dest[1]) {
			mover->position[1] += g_sysframetime * 2048.0;
			if (mover->position[1] < dest[1] - range / 2)
				mover->position[1] = dest[1] - range / 2;
			else if (mover->position[1] > dest[1])
				mover->position[1] = dest[1];
		}
	}
	request.object = mover->object;
	VectorCopy(old, request.old);
	request.stepHeight = mover->motion & MOTION_FLY ? 128.0 : 768.0;
	if (gMonster[owner].flags & MONF_FELL)
		request.flags = MOVEF_SLIDE;
	else
		request.flags = MOVEF_SLIDE | MOVEF_PHYSICS;
	world_move(&request);
	if (gMonster[owner].floor != 0 && gMonster[owner].position[1] > old[1])
		gMonster[owner].position[1] = old[1];
	status = request.status;
	flag = request.contact;
	if (gMultiPlayer && gController)
		NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
	if (gMonster[owner].status && gMonster[owner].status != STATUS_INANIMATE)
		return;
	if (status & COLLIDE_WALL)
		mover->path.timer = 250;
	if (flag) {
		if (!gMultiPlayer || gController) {
			result = flag & OBJID_INDEX;
			if (flag & OBJID_MONSTER) {
				Monster2MonsterCollideAI(index, result);
				if (owner != index)
					Monster_SetTarget(owner, mover->target, mover->inCombat);
			}
		}
	} else
		mover->blockedBy = -1;
	if (owner != index)
		SetMonsterMount(index, gMonster[index].mountSlot);
	else if (gMonster[owner].mountSlot != -1)
		SetMonsterMount(owner, gMonster[owner].mountSlot);
attack:
	if (gMultiPlayer && !gController)
		return;
	if (actor->target != -1) {
		int leader;
		int target;
		float reach;

		target = actor->target;
		if (actor->npcId && actor->npc->enemy == -1 && target < MAX_PC) {
			target = pc[target].orderOps.banner;
			leader = gBannerLeader[target];
			Monster_SetTarget(owner, -1, 0);
			gMonster[owner].flags &= ~MONF_APPROACH;
			npc = actor->npc;
			if (npc->leaving[leader] || npc->aloneTime > 0 || npc->timer[leader] > 0)
				return;
			Monster_SetTarget(owner, leader, 1);
			if (actor->mode == MODE_READY || actor->mode == MODE_MOVE) {
				selfRadius = gMonster[owner].object->model->radius;
				if (selfRadius < BODY_RADIUS)
					selfRadius = BODY_RADIUS;
				radius = gMonster[leader].object->model->radius;
				if (radius < BODY_RADIUS)
					radius = BODY_RADIUS;
				reach = selfRadius + radius + 512;
				if (gMonster[owner].motion & MOTION_FLY)
					reach += 1024.0;
				if (reach < 2048)
					reach = 2048;
				if (!InOptionRange(owner, leader, reach))
					gMonster[owner].flags |= MONF_APPROACH;
			}
			DeltaVec(delta, actor->position, gMonster[leader].position);
			npc = actor->npc;
			if (delta[3] < npc->encRange && !npc->link[leader] && CheckNPCSight(owner, leader))
				NPCGreet(owner, leader);
		} else if ((actor->mode == MODE_READY || actor->mode == MODE_MOVE) && BSPTargetOK(owner, actor->target) &&
		    IAmFacingTarget(owner, actor->target))
			MonsterCombatAI(owner);
	}
}

int InvalidAction(int owner)
{
	int spell, item, slot;
	int invalid = 0, target = PCActionQ[owner].target;

	if (!gMonster[target].active)
		invalid = 1;
	else if (gMonster[target].status >= STATUS_DEAD)
		invalid = 1;
	else if (gMonster[target].flags & MONF_VANISHED)
		invalid = 1;
	if (PCActionQ[owner].action == ACTION_STEAL || PCActionQ[owner].action == ACTION_FIGHT ||
	    PCActionQ[owner].action == ACTION_BITE || PCActionQ[owner].action == ACTION_HIDE ||
	    PCActionQ[owner].action == ACTION_SPECOP)
		return invalid ? -1 : 0;
	spell = -1;
	if (PCActionQ[owner].action == ACTION_SPELL)
		spell = PCActionQ[owner].value;
	else if (PCActionQ[owner].action == ACTION_USE) {
		slot = PCActionQ[owner].value;
		item = pc[owner].inventory[slot].id;
		if (item)
			spell = ItemSpell(pc[owner].inventory[slot].enchant.spell);
	}
	if (spell != -1 && spell < SPELL_SPECIAL && gSpellData[spell].goodBad == MAGIC_RAISE)
		return invalid ? 0 : -1;
	return invalid ? -1 : 0;
}

void PCHuntForTarget(int owner)
{
	int hostile;
	int side;
	int charmed;

	gMonster[owner].target = -1;
	gMonster[owner].inCombat = 0;
	side = gMonster[owner].affliction[AFFLICT_POSSESSED];
	charmed = side > MAX_PC;
	hostile = charmed;
	if (gMonster[owner].affliction[AFFLICT_INSANE]) {
		if (Random(2))
			hostile = 1;
		else
			hostile = charmed;
	}
	if (hostile)
		MonsterAIFindTarget(owner);
	else
		PCAIFindTarget(owner, 8192);
}

int FaceMyTarget(int owner, int target)
{
	int angle;

	if (target == owner)
		return 0;
	if (target == -1)
		return 0;
	if (!gMonster[target].active || !gMonster[target].object || (gMonster[target].flags & MONF_VANISHED))
		return 0;
	angle = VecAngle(gMonster[owner].object->collBase[0],
	    gMonster[owner].object->collBase[2],
	    gMonster[target].object->collBase[0],
	    gMonster[target].object->collBase[2]);
	return MonsterRotate(owner, angle);
}

int CheckNoEquip(int owner)
{
	int i, item;

	for (i = SLOT_EQUIP; i < INVENTORY_NUMOF; i++) {
		item = pc[owner].inventory[i].id;
		if (item) {
			pc[owner].gameData[GAMEDATA_TIME] = 0;
			return 0;
		}
	}
	return 1;
}

void MonsterUpdatePC(int owner, int ticks)
{
	Monster *mover;
	MoveRequest request;
	int mode = MOVEMODE_WALK;
	int ramp;
	int result;
	vec3_t old;
	int hostile;
	int period;
	char message[256];
	int timer;
	Monster *actor;
	int index;
	int changed;
	vec4_t delta;
	int sound;
	int player;
	vec3_t dest;
	int damage;
	int enemy;
	int flags;
	int controlling;
	int follower;
	int side;
	vec3_t stepVec;
	int height;
	int charmed;
	int speed;
	int value;
	int turned;

	Monster_ValidateTarget(owner);
	gMonster[owner].motion &= ~MOTION_PROPEL;
	if (pc[owner].owner == gLocalPlayer)
		PCReQuiver(owner);
	if (!gMultiPlayer || gController) {
		if (HasTrait(owner, TRAIT_VAMPIRISM))
			SetVampireBoon(owner);
		if (gFletchArrowFlag && HasTrait(owner, TRAIT_FLETCHERY))
			FletchArrows(owner);
		if (pc[owner].gameReg.flags & GAMEREG_TIME) {
			period = 0;
			if (pc[owner].gameData[GAMEDATA_TIME] > 0)
				period = -1;
			if (CheckNoEquip(owner)) {
				period = pc[owner].gameData[GAMEDATA_TIME] / GAMEREG_PERIOD;
				pc[owner].gameData[GAMEDATA_TIME] += gWorldClockSecondsElapsed;
			}
			if (gMultiPlayer && pc[owner].owner != gLocalPlayer &&
			    pc[owner].gameData[GAMEDATA_TIME] / GAMEREG_PERIOD > period)
				NetMsg_PCGAMEREG(owner);
		}
	}
	ramp = gRampUpSubtract;
	if (gPCSpellLight[owner]) {
		int light;

		light = gPCSpellLight[owner] * PHASE_SCALE;
		if (light > ramp) {
			light -= ramp;
			gPCSpellLight[owner] = light / PHASE_SCALE;
		} else
			gPCSpellLight[owner] = 0;
		if (!gPCSpellLight[owner])
			gPCSpellBrite[owner] = 0;
	}
	if (gPCSpiritEye[owner]) {
		timer = gPCSpiritEye[owner] * PHASE_SCALE;
		if (timer > ramp) {
			timer -= ramp;
			gPCSpiritEye[owner] = timer / PHASE_SCALE;
		} else
			gPCSpiritEye[owner] = 0;
	}
	CheckEnchants(owner, ramp);
	if (gMonster[owner].fadeDir)
		Monster_DoFade(owner);
	if (ticks > 0)
		MonsterAnimate(owner, ticks);
	if (gMonster[owner].status) {
		TwiddleEyes(gMonster[owner].object, EYES_CLOSED);
	} else {
		if (gMonster[owner].object->visibility[EYES_OPEN]) {
			if (ticks && !Random(16 / ticks))
				TwiddleEyes(gMonster[owner].object, EYES_CLOSED + Random(3));
		} else if (gMonster[owner].object->visibility[EYES_CLOSED]) {
			TwiddleEyes(gMonster[owner].object, EYES_OPEN);
		} else if (ticks && !Random(8 / ticks)) {
			TwiddleEyes(gMonster[owner].object, EYES_OPEN);
		}
	}
	if (gMonster[owner].flags & MONF_FADEOUT) {
		MonsterVanish(owner);
		if (gMonster[owner].flags & MONF_VANISHED)
			return;
		gMonster[owner].flags |= MONF_VANISHING;
	}
	if (gPCLatchProp[owner] &&
	    (gPCReadyMode[owner] != ACTION_LATCH || gMonster[owner].status ||
	     ((gPCLatchProp[owner] & OBJID_MONSTER) && (!gMonster[gPCLatchProp[owner] & OBJID_INDEX].active ||
	                                             gMonster[gPCLatchProp[owner] & OBJID_INDEX].status < STATUS_STONE))))
		NetMsg_PCLATCH(owner);
	if (gMonster[owner].path.timer > 0)
		gMonster[owner].path.timer -= g_frameMS;
	if (!gMonster[owner].status || gMonster[owner].status == STATUS_INANIMATE) {
		if (ramp < gMonster[owner].timer)
			gMonster[owner].timer -= ramp;
		else
			gMonster[owner].timer = 0;
	}
	UpdateMONAffli(owner, ramp);
	if (gMonster[owner].mode == MODE_WAIT && gMonster[owner].timer < 1) {
		if (gMonster[owner].flags & MONF_GUARD) {
			gMonster[owner].mode = MODE_GUARD;
			gMonster[owner].nextMode = MODE_GUARD;
		} else {
			gMonster[owner].mode = MODE_READY;
			gMonster[owner].nextMode = MODE_READY;
		}
		gMonster[owner].timer = 0;
		gMonster[owner].movement = gMonster[owner].speed * 16 * 2;
	}
	if (gMonster[owner].mode != MODE_WAIT) {
		SetAffli(owner, AFFLICT_ASLEEP, 0);
		SetAffli(owner, AFFLICT_PARALYZED, 0);
	}
	if (gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_MOVE || gMonster[owner].mode == MODE_WAIT)
		gMonster[owner].woundCount = 0;
	follower = 0;
	if (!gMultiPlayer) {
		int leader;

		leader = gBannerLeader[pc[owner].orderOps.banner];
		if (owner == leader) {
			if (gMonster[owner].flags & MONF_FOLLOWER) {
				gMonster[owner].flags &= ~MONF_FOLLOWER;
				gMonster[owner].path.timer = 0;
				gMonster[owner].faceTarget = -1;
				if (!(gMonster[owner].flags & MONF_VANISHED)) {
					if (gPCCamFlag || owner != gPCaop)
						gMonster[owner].object->visible = 1;
					if (gMonster[owner].flags & MONF_INVISIBLE) {
						Monster_SetFade(owner, -1, gMonster[owner].fadeLevel, FADE_HIDDEN, 50);
						gMonster[owner].object->flags &= ~OBJF_SHADOW;
					} else if ((gMonster[owner].flags & MONF_HIDDEN) || (gMonster[owner].flags & MONF_HIDING)) {
						gMonster[owner].flags |= MONF_HIDDEN;
						Monster_SetFade(owner, -1, gMonster[owner].fadeLevel, FADE_HIDDEN, 50);
						gMonster[owner].object->flags |= OBJF_SHADOW;
					} else {
						Monster_SetFade(owner, -1, gMonster[owner].fadeLevel, FADE_NONE, 50);
						gMonster[owner].object->flags &= ~OBJF_SHADOW;
					}
				}
			}
		} else if (pc[owner].orderOps.banner == pc[leader].orderOps.banner) {
			ClearPCOrders(owner);
			if (gPCLatchProp[owner])
				NetMsg_PCLATCH(owner);
			gPCCombatID[owner] = gPCCombatID[leader];
			CC_Copy(leader, owner);
			pc[owner].orderOps.follow = pc[leader].orderOps.follow;
			RemOList(gMonster[owner].object, gMonster[owner].position);
			VectorCopy(gMonster[leader].position, gMonster[owner].position);
			gMonster[owner].object->velocity = gMonster[leader].object->velocity;
			if (gMonster[leader].motion & MOTION_LADDER)
				gMonster[owner].motion |= MOTION_LADDER;
			else
				gMonster[owner].motion &= ~MOTION_LADDER;
			VectorCopy(gMonster[leader].rotation, gMonster[owner].rotation);
			VectorCopy(PCCamRotation[leader], PCCamRotation[owner]);
			VectorCopy(gMonster[leader].matrix[0], gMonster[owner].matrix[0]);
			VectorCopy(gMonster[leader].matrix[1], gMonster[owner].matrix[1]);
			VectorCopy(gMonster[leader].matrix[2], gMonster[owner].matrix[2]);
			AddOList(gMonster[owner].object, gMonster[owner].position);
			GraphObj_CalcCollBase(gMonster[owner].object, gMonster[owner].position);
			if (!(gMonster[owner].flags & MONF_FOLLOWER)) {
				Monster_SetFade(owner, 1, gMonster[owner].fadeLevel, FADE_INVISIBLE, 50);
				gMonster[owner].object->flags &= ~OBJF_SHADOW;
			}
			if (gMonster[owner].fadeLevel == FADE_INVISIBLE)
				gMonster[owner].object->visible = 0;
			gMonster[owner].faceTarget = -1;
			gMonster[owner].flags |= MONF_FOLLOWER;
			follower = 1;
		}
	}
	ExecutePCOrders(owner);
	GetPhysicsFlags(&gMonster[owner], &flags, &changed);
	if (changed)
		gPartyU[owner] = 1;
	if (gMultiPlayer && !gController)
		return;
	if (!(gMonster[owner].flags & MONF_INVULNERABLE)) {
		if (!gMonster[owner].status && gMonster[owner].affliction[AFFLICT_POISONED]) {
			timer = gMonster[owner].affliction[AFFLICT_POISONTIMER] * PHASE_SCALE;
			if (timer > ramp) {
				timer -= ramp;
				SetAffli(owner, AFFLICT_POISONTIMER, timer / PHASE_SCALE);
			} else {
				SetAffli(owner, AFFLICT_POISONTIMER, gMonster[owner].affliction[AFFLICT_POISONINTERVAL]);
				if (gMonster[owner].currentHP > gMonster[owner].affliction[AFFLICT_POISONED]) {
					gMonster[owner].currentHP -= gMonster[owner].affliction[AFFLICT_POISONED];
					pc[owner].currentHP = gMonster[owner].currentHP;
					gPartyU[owner] = 1;
					NetMsg_PMAN(owner);
					sprintf(zStr, spokestr[58], MyName(owner), gMonster[owner].affliction[AFFLICT_POISONED]);
					CombatMessage(0, zStr, 1000, COLOR_WHITE);
				} else {
					gMonster[owner].currentHP = 1;
					DamageMonster(owner, 1000, -1, message, -1, -1);
					if (gMonster[owner].status) {
						sprintf(zStr, spokestr[59], MyName(owner));
						CombatMessage(0, zStr, 1000, COLOR_WHITE);
					}
				}
			}
		}
		if (gCrushFlag && (gMonster[owner].flags & MONF_CRUSHED)) {
			gMonster[owner].flags &= ~MONF_CRUSHED;
			damage = DamageDice(1, 5, 1);
			sound = crushSfx[Random(10)];
			if (DamageMonster(owner, damage, -1, message, sound, -1)) {
				sprintf(zStr, spokestr[60], MyName(owner), damage);
				CombatMessage(0, zStr, 1000, COLOR_WHITE);
				if (message)
					CombatMessage(0, message, 1000, COLOR_WHITE);
			}
		}
	} else {
		gMonster[owner].currentAir = gMonster[owner].maxAir;
	}
	BreathUnderwater(owner, ramp);
	player = PlayerIndex(pc[owner].owner);
	if (player == -1) {
		D6Debug("DEEP6: UPDATEPC PlayerIndex == -1", 1);
		controlling = -1;
	} else
		controlling = gPlayerPCAop[player];
	gMonster[owner].flags &= ~MONF_APPROACH;
	if (PCActionQ[owner].action != -1) {
		int skip;

		if (PCActionQ[owner].target == owner)
			gMonster[owner].faceTarget = -1;
		else {
			gMonster[owner].faceTarget = PCActionQ[owner].target;
			if (gMonster[owner].faceTarget >= 0 && gMonster[owner].faceTarget < MAX_PC &&
			    pc[gMonster[owner].faceTarget].orderOps.banner == pc[owner].orderOps.banner)
				gMonster[owner].faceTarget = -1;
		}
		if (gMonster[owner].flags & MONF_FOLLOWER)
			gMonster[owner].faceTarget = -1;
		if (gMonster[owner].mode == MODE_READY || gMonster[owner].mode == MODE_MOVE) {
			skip = 0;
			if (follower)
				skip = 1;
			if (PCActionQ[owner].target == -1) {
				gActionLock[owner] = 0;
				PCActionQ[owner].action = -1;
				skip = 0;
			} else if (InvalidAction(owner)) {
				gActionLock[owner] = 0;
				PCActionQ[owner].action = -1;
				skip = 0;
			}
			if (!skip) {
				int issued;

				issued = 0;
				switch (PCActionQ[owner].action) {
				case ACTION_FIGHT:
					issued = 1;
					gPartyU[owner] = 1;
					OpFight(owner, PCActionQ[owner].target);
					NetMsg_FIGHTACK(owner);
					break;
				case ACTION_SPELL:
					issued = 1;
					gPartyU[owner] = 1;
					gMonster[owner].selectedSpell = PCActionQ[owner].value;
					OpSpell(owner, PCActionQ[owner].target);
					NetMsg_SPELLACK(owner);
					break;
				case ACTION_USE:
					issued = 1;
					gPartyU[owner] = 1;
					gMonster[owner].selectedItem = PCActionQ[owner].value;
					OpUse(owner, PCActionQ[owner].target);
					NetMsg_USEACK(owner, PCActionQ[owner].value);
					break;
				case ACTION_STEAL:
					issued = 1;
					gPartyU[owner] = 1;
					OpSteal(owner, PCActionQ[owner].target);
					NetMsg_STEALACK(owner);
					break;
				case ACTION_BITE:
					issued = 1;
					gPartyU[owner] = 1;
					OpBite(owner, PCActionQ[owner].target);
					NetMsg_FIGHTACK(owner);
					break;
				case ACTION_HIDE:
					issued = 1;
					gPartyU[owner] = 1;
					OpHide(owner);
					NetMsg_FIGHTACK(owner);
					break;
				case ACTION_SPECOP:
					issued = 1;
					gPartyU[owner] = 1;
					OpSpecOp(owner, PCActionQ[owner].target, PCActionQ[owner].value);
					NetMsg_FIGHTACK(owner);
					break;
				case -1:
				default:
					issued = 1;
					gPartyU[owner] = 1;
					NetMsg_FIGHTACK(owner);
					gActionLock[owner] = 0;
					PCActionQ[owner].action = -1;
					PCActionQ[owner].target = -1;
					gMonster[owner].target = -1;
					gMonster[owner].inCombat = 0;
					ClearPCOrders(owner);
				}
				if (issued) {
					ClearPCOrders(owner);
					if (!(PCActionQ[owner].option & ACTIONF_REPEAT)) {
						gActionLock[owner] = 0;
						PCActionQ[owner].action = -1;
						PCActionQ[owner].target = -1;
						gMonster[owner].target = -1;
						gMonster[owner].inCombat = 0;
					}
				}
			}
		}
	}
	if (gMonster[owner].sequence == ASET_COMBATREADY) {
		if (!gMonstersRamping) {
			if (gPCReadyWait[owner] > g_frameMS)
				gPCReadyWait[owner] -= g_frameMS;
			else {
				gPCReadyWait[owner] = READY_WAIT;
				EndWalk(owner);
			}
		} else
			gPCReadyWait[owner] = READY_WAIT;
	} else
		gPCReadyWait[owner] = READY_WAIT;
	if (gMonster[owner].target != -1) {
		enemy = gMonster[owner].target;
		if (!gMonster[enemy].active || gMonster[enemy].status >= STATUS_DEAD || (gMonster[enemy].flags & MONF_VANISHED)) {
			gMonster[owner].target = -1;
			gMonster[owner].inCombat = 0;
		}
	}
	if (follower)
		return;
	if ((owner == controlling && !gPCOrders[controlling].action) ||
	    (gMonster[owner].mount != -1 && gMonster[gMonster[owner].mount].status == STATUS_INANIMATE)) {
		if (!gMonster[owner].status) {
			if (gPCLatchProp[owner])
				DragLatchedProp(owner, gPCLatchProp[owner]);
			NpcRadiusMove(owner);
			CheckHoldTrigger(owner);
		}
		return;
	}
	FollowPCOrders(owner);
	actor = &gMonster[owner];
	index = owner;
	mover = actor;
	if (actor->mount != -1) {
		index = actor->mount;
		gMonster[index].motion &= ~MOTION_PROPEL;
		mover = &gMonster[index];
		mover->distance = actor->distance;
		if (mover->distance > 0) {
			VectorCopy(actor->goal, mover->goal);
			mover->goal[1] =
			    mover->goal[1] + mover->object->model->height - actor->object->model->height;
		} else {
			VectorCopy(mover->object->collBase, mover->goal);
			mover->path.destNav = 0;
			mover->path.destTnav = 0;
		}
		GetPhysicsFlags(mover, &flags, &changed);
		if (changed)
			gPartyU[owner] = 1;
	}
	VectorCopy(mover->position, old);
	if (!gMonster[owner].status) {
		if (mover->path.timer <= 0) {
			side = gMonster[owner].affliction[AFFLICT_POSSESSED];
			charmed = side > MAX_PC;
			hostile = charmed;
			if (gMonster[owner].affliction[AFFLICT_INSANE]) {
				if (Random(2))
					hostile = 1;
				else
					hostile = charmed;
			}
			if (hostile)
				MonsterAIFindTarget(owner);
		}
		mode = MOVEMODE(gMonster[index]);
		if (mover->mode == MODE_MOVE || mover->mode == MODE_READY) {
			if (mover->path.timer <= 0) {
				mover->path.timer = 1000;
				MonsterAIPathToTarget(index, owner, actor->target);
			}
		} else
			VectorCopy(mover->object->collBase, mover->nextGoal);
		VectorCopy(mover->nextGoal, dest);
		if (mode == MOVEMODE_WALK)
			dest[1] = mover->object->collBase[1];
		else if (mode == MOVEMODE_FLY) {
			height = 0;
			if (mover->definition)
				height = mover->definition->flyHeight;
			if (height <= 0)
				height = FLY_HEIGHT;
			height += mover->object->model->height;
			D6_AdjustBase(gTerrain, dest, height);
			if (dest[1] < mover->nextGoal[1])
				dest[1] = mover->nextGoal[1];
			if ((actor->target == -1 || (actor->flags & MONF_IGNORE) || (mover->flags & MONF_HIGHFLIER)) &&
			    dest[1] > mover->object->collBase[1])
				dest[1] = mover->object->collBase[1];
			mover->motion |= MOTION_PROPEL;
		} else if (actor->target != -1)
			mover->motion |= MOTION_PROPEL;
		DeltaVec(delta, mover->object->collBase, dest);
		if (delta[3] > 32.0) {
			if (mode != MOVEMODE_WALK)
				mover->motion |= MOTION_PROPEL;
			if (mover->mode == MODE_READY) {
				mover->mode = MODE_MOVE;
				mover->nextMode = MODE_MOVE;
				mover->timer = 0;
				mover->action = MOVE_WALK;
				StartWalk(index);
			}
			if (mover->mode == MODE_MOVE) {
				if (Anim_ISReady(mover->sequence) || changed)
					StartWalk(index);
				if (mover->action == MOVE_WALK) {
					if (actor->target != -1 && actor->distance > RUN_DISTANCE) {
						mover->action = MOVE_RUN;
						StartRun(index);
					}
				} else if (mover->action == MOVE_RUN) {
					if (actor->target == -1 || actor->distance < WALK_DISTANCE) {
						mover->action = MOVE_WALK;
						StartWalk(index);
					}
				}
				value = VecAngle(mover->object->collBase[0], mover->object->collBase[2],
				    mover->nextGoal[0], mover->nextGoal[2]);
				if (fabs(delta[0]) > 1 || fabs(delta[2]) > 1)
					turned = MonsterRotate(index, value);
				else
					turned = 1;
				if (mode != MOVEMODE_WALK)
					turned = 1;
				if (turned >= 0) {
					value = delta[3];
					speed = 128;
					if (mover->action == MOVE_RUN)
						speed = 256;
					speed = (float)(speed * g_frameMS) / gUPDFreq;
					if (value < speed || value <= ARRIVE_DISTANCE) {
						mover->path.timer = 0;
						mover->position[2] = mover->nextGoal[2];
						mover->position[0] = mover->nextGoal[0];
					} else {
						VectorSubtract(mover->nextGoal, mover->object->collBase, stepVec);
						VectorNormalize(stepVec);
						VectorScale(stepVec, speed, stepVec);
						Vec3_AddVec3(mover->position, stepVec);
						if (stepVec[1] < 0) {
							speed = fabs(stepVec[1]);
							if (fabs(stepVec[0]) < speed && fabs(stepVec[2]) < speed)
								mover->motion |= MOTION_DESCEND;
						}
					}
					if (gMonstersRamping) {
						if (speed > value)
							speed = value;
						if (speed > actor->movement) {
							int movement;

							movement = gMonster[owner].movement;
							MaxMoveJumpClock(owner, owner == controlling);
							gMonster[owner].movement += movement;
						}
					}
				}
			}
		} else {
			if (!gMultiPlayer || gController || !(mover->flags & MONF_NETMOVE)) {
				if (mover->mode == MODE_MOVE)
					mover->path.timer = 0;
				Monster_StopWalk(index, changed);
			}
			if (actor->mode == MODE_READY && !actor->sequence) {
				if (gPCReadyLook[owner] > g_frameMS)
					gPCReadyLook[owner] -= g_frameMS;
				else {
					gPCReadyLook[owner] = (Random(8) + 5) * 1000;
					IntrMonsterAnimSet(owner, Anim_Ready(owner, ASET_READYLOOK), Anim_Ready(owner, ASET_READY), -1, -1);
				}
			}
		}
		if (gMonster[owner].faceTarget != -1) {
			if (mover->mode == MODE_MOVE)
				gMonster[owner].faceTarget = -1;
			else if (FaceMyTarget(index, gMonster[owner].faceTarget) >= 0)
				gMonster[owner].faceTarget = -1;
		}
	}
	if (mode == MOVEMODE_FLY) {
		VectorCopy(mover->position, dest);
		height = FLY_HEIGHT;
		D6_AdjustBase(gTerrain, dest, height);
		if ((actor->target == -1 || (mover->flags & MONF_HIGHFLIER)) && !mover->affliction[AFFLICT_PARALYZED] &&
		    !mover->affliction[AFFLICT_ASLEEP] && mover->position[1] < dest[1]) {
			mover->position[1] += g_sysframetime * 2048.0;
			if (mover->position[1] < dest[1] - height / 2)
				mover->position[1] = dest[1] - height / 2;
			else if (mover->position[1] > dest[1])
				mover->position[1] = dest[1];
		}
		if (mover->position[1] > dest[1] + FLY_HEIGHT) {
			if (dest[1] + FLY_HEIGHT + 512.0 >= old[1]) {
				mover->position[1] = dest[1] + FLY_HEIGHT - 1.0;
			} else {
				mover->position[1] -= g_sysframetime * 1024.0;
				if (mover->position[1] < dest[1] + FLY_HEIGHT)
					mover->position[1] = dest[1] + FLY_HEIGHT;
			}
		}
	}
	request.object = mover->object;
	VectorCopy(old, request.old);
	request.stepHeight = MOVE_STEPHEIGHT;
	if (gMonster[owner].flags & MONF_FELL)
		request.flags = MOVEF_SLIDE;
	else
		request.flags = MOVEF_SLIDE | MOVEF_PHYSICS;
	world_move(&request);
	result = request.status;
	if (gMultiPlayer && gController)
		NetMsg_PUSHPACK(g_pushlist);
	CheckPushyExtObjects(g_pushlist);
	if (gMonster[owner].status)
		return;
	if (gMonstersRamping) {
		old[1] = mover->position[1];
		DeltaVec(delta, old, mover->position);
		gMonster[owner].movement -= delta[3];
		if (gMonster[owner].movement < 0)
			gMonster[owner].movement = 0;
	}
	if (result & COLLIDE_WALL)
		mover->path.timer = 0;
	if (owner != index)
		SetMonsterMount(index, gMonster[index].mountSlot);
	else if (gMonster[owner].mountSlot != -1)
		SetMonsterMount(owner, gMonster[owner].mountSlot);
	if (gPCLatchProp[owner])
		DragLatchedProp(owner, gPCLatchProp[owner]);
	if (!gMultiPlayer || gController) {
		NpcRadiusMove(owner);
		CheckHoldTrigger(owner);
	}
}

void AwardExp(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		if (gPCExpAcc[i]) {
			if (gMonster[i].active && !gMonster[i].status) {
				pc[i].experience += gPCExpAcc[i];
				gPartyU[i] = 1;
				NetMsg_AWARDEXP(i, gPCExpAcc[i]);
			}
			gPCExpAcc[i] = 0;
		}
	}
}

void MonsterUpdate(void)
{
	vec3_t position;
	int i, owner, ticks, sendPC, sendMON, pendingPC, pendingMON, mount;
	int slot;
	u32 minimum;

	if (gCartSFX != gNewCartSFX) {
		if (gCartSFXDup >= 0) {
			Audio__WaveStopDup(sfxHandle[gCartSFX], gCartSFXDup);
			gCartSFXDup = -1;
		}
		gCartSFX = gNewCartSFX;
		if (gCartSFX != -1 && gCartMON != -1) {
			position[0] = 0;
			position[1] = 0;
			position[2] = 0;
			gCartSFXDup = Audio__WavePlay_Ex(sfxHandle[gCartSFX], 1, SFXKIND_MONSTER, gCartMON, position);
		}
	}
	gNewCartSFX = -1;
	GetPartyMarchOrder();
	gCrushFlag = 0;
	if (gCrushTimer > g_frameMS)
		gCrushTimer -= g_frameMS;
	else {
		gCrushTimer = 500;
		gCrushFlag = 1;
	}
	gFletchArrowFlag = 0;
	if (!gMonstersRamping) {
		if (gFletchArrowTimer > g_frameMS)
			gFletchArrowTimer -= g_frameMS;
		else {
			gFletchArrowTimer = MINUTE;
			gFletchArrowFlag = 1;
		}
	} else
		gFletchArrowTimer = MINUTE;
	UpdateMonAnt();
	sendMON = 0;
	gUPDTime += g_frameMS;
	ticks = gUPDTime / gUPDFreq;
	gUPDTime -= ticks * gUPDFreq;
	sendPC = 1;
	gNetUPDMonTime += g_frameMS;
	if (gNetUPDMonTime > gNetUPDMonFreq) {
		gNetUPDMonTime %= gNetUPDMonFreq;
		sendMON = 1;
	}
	if (ticks > 4)
		ticks = 4;
	gRampUpSubtract = 0;
	if (!gMultiPlayer || gController) {
		AwardExp();
		if (!gMonstersRamping) {
			for (i = 0; i < gPartyN; i++) {
				owner = gPartyI[i];
				if (!gMonster[owner].status && !gMonster[owner].affliction[AFFLICT_PARALYZED] &&
				    !gMonster[owner].affliction[AFFLICT_ASLEEP]) {
					if (gMonster[owner].mode == MODE_WAIT) {
						gMonster[owner].mode = MODE_READY;
						gMonster[owner].nextMode = MODE_READY;
						gPCReadyWait[owner] = READY_WAIT;
					}
					gMonster[owner].timer = 0;
					SetAffli(i, AFFLICT_ASLEEP, 0);
					SetAffli(i, AFFLICT_PARALYZED, 0);
				}
				gMonster[owner].movement = gMonster[owner].speed * 16 * 2;
			}
			InitPCAOPNextOrder(gPCaop);
			gRampUpSubtract = g_frameMS * PHASE_SCALE;
		} else {
			if (gAutoJumpClock > 0) {
				minimum = gAutoJumpClock;
				gAutoJumpClock = 0;
			} else {
				minimum = 0xfffffff0;
				for (i = 0; i < gPartyN; i++) {
					owner = gPartyI[i];
					if (gMonster[owner].active && !gMonster[owner].status &&
					    pc[owner].orderOps.stoneOp != STONEOP_RETREAT && !pc[owner].affliction[AFFLICT_POSSESSED] &&
					    !pc[owner].affliction[AFFLICT_INSANE] && gMonster[owner].timer < minimum)
						minimum = gMonster[owner].timer;
				}
				for (i = MAX_PC; i < gCreaturesN; i++) {
					if (gMonster[i].active && !gMonster[i].status && gMonster[i].mode != MODE_HOLD &&
					    gMonster[i].timer > 0 && gMonster[i].timer < minimum)
						minimum = gMonster[i].timer;
				}
			}
			if (minimum > 0)
				gRampUpSubtract = minimum;
			else if (UserPhaseClock == 1000)
				gRampUpSubtract = 0;
			else
				gRampUpSubtract = g_frameMS;
		}
	}
	i = PlayerIndex(gLocalPlayer);
	pendingMON = 0;
	pendingPC = 0;
	if (i == -1)
		D6Debug("DEEP6: UpdateMonsters PlayerIndex == -1", 1);
	else
		gPlayerPCAop[i] = gPCaop;
	for (i = 0; i < MAX_PCMOUNT; i++)
		gPCMount[i].queued = 0;
	for (i = 0; i < gCreaturesN; i++)
		if (gMonster[i].active && gMonster[i].mountSlot != -1)
			MonsterUpdateMON(i, ticks);
	for (i = 0; i < gCreaturesN; i++) {
		if (!gMonster[i].active)
			continue;
		if (i < MAX_PC) {
			MonsterUpdatePC(i, ticks);
			if (gMultiPlayer) {
				if (gController) {
					if (sendPC) {
						NetMsg_ADDPCDATA(i);
						mount = gMonster[i].mount;
						if (mount != -1) {
							slot = gMonster[mount].mountSlot;
							if (slot != -1 && !gPCMount[slot].queued) {
								NetMsg_ADDPCDATA(mount);
								gPCMount[slot].queued = 1;
							}
						}
						pendingPC = 1;
					}
				} else if (i == gPCaop && !gPCOrders[i].action)
					NetMsg_PCAOP(i);
			}
		} else {
			if (pendingPC) {
				NetMsg_FLUSHPCDATA();
				pendingPC = 0;
			}
			if (gMonster[i].mode != MODE_HOLD && gMonster[i].mountSlot == -1)
				MonsterUpdateMON(i, ticks);
			if (gMultiPlayer && gController && gMonster[i].mountSlot == -1 && sendMON) {
				NetMsg_ADDMONDATA(i);
				mount = gMonster[i].mount;
				if (mount != -1) {
					slot = gMonster[mount].mountSlot;
					if (slot != -1 && !gPCMount[slot].queued) {
						NetMsg_ADDMONDATA(mount);
						gPCMount[slot].queued = 1;
					}
				}
				pendingMON = 1;
			}
		}
	}
	for (i = 0; i < gCreaturesN; i++) {
		gMonster[i].motion &= ~(MOTION_NOGRAVITY | MOTION_DESCEND);
		gMonster[i].flags &= ~MONF_NETMOVE;
	}
	for (i = 0; i < MAX_PCMOUNT; i++)
		gPCMount[i].steering = 0;
	if (!gMultiPlayer || gController)
		CheckNpcBye();
	if (gMultiPlayer) {
		if (pendingPC)
			NetMsg_FLUSHPCDATA();
		if (pendingMON)
			NetMsg_FLUSHMONDATA();
		if (gController && sendMON)
			NetMsg_FLUSHPUSHPACK();
	}
}

void InitModels(void)
{
	long i;

	gMonRecN = 0;
	for (i = 0; i < MAX_MONMODEL + MAX_PC; i++)
		gModelPtr[i] = 0;
}

void UnloadModels(void)
{
	long i;

	for (i = 0; i < MAX_MONMODEL + MAX_PC; i++) {
		if (gModelPtr[i])
			Model_Free(gModelPtr[i]);
		gModelPtr[i] = 0;
	}
	if (g_RotObjBSP[ROTBSP_WARSHIP]) {
		Free_RotObjectBSP(g_RotObjBSP[ROTBSP_WARSHIP]);
		g_RotObjBSP[ROTBSP_WARSHIP] = 0;
	}
	if (g_RotObjBSP[ROTBSP_RAFT]) {
		Free_RotObjectBSP(g_RotObjBSP[ROTBSP_RAFT]);
		g_RotObjBSP[ROTBSP_RAFT] = 0;
	}
	if (g_RotObjBSP[ROTBSP_SHIPWRECK]) {
		Free_RotObjectBSP(g_RotObjBSP[ROTBSP_SHIPWRECK]);
		g_RotObjBSP[ROTBSP_SHIPWRECK] = 0;
	}
}

MonRec *MonRec_Load(int id)
{
	MonRec *record;
	int fd, i, j, sound;

	for (i = 0; i < gMonRecN; i++)
		if (id == gMonRecI[i])
			return gMonRec[i];
	record = D6calloc(1, sizeof(*record));
	if (!record) {
		sprintf(zStr, "DEEP6: MonRec Malloc Error (Size %d Bytes)", sizeof(*record));
		D6Err(zStr);
	}
	fd = open("D6MONS.DAT", O_RDONLY | O_BINARY);
	if (fd == -1) {
		sprintf(zStr, "DEEP6: Open Error On D6MONS.DAT");
		D6Err(zStr);
	}
	lseek(fd, id * sizeof(*record), SEEK_SET);
	read(fd, record, sizeof(*record));
	close(fd);
	record->treasure = 0;
	record->stealTreasure = 0;
	record->sounds = 0;
	if (record->treasureIndex || record->stealTreasureIndex) {
		fd = open("D6TREAS.DAT", O_RDONLY | O_BINARY);
		if (fd == -1)
			D6Err("DEEP6: Error! Can't Open D6TREAS.DAT");
		if (record->treasureIndex) {
			record->treasure = D6malloc(MAX_TREASURE * sizeof(TreasureRec));
			lseek(fd, record->treasureIndex * MAX_TREASURE * sizeof(TreasureRec), SEEK_SET);
			read(fd, record->treasure, MAX_TREASURE * sizeof(TreasureRec));
		}
		if (record->stealTreasureIndex) {
			record->stealTreasure = D6malloc(MAX_TREASURE * sizeof(TreasureRec));
			lseek(fd, record->stealTreasureIndex * MAX_TREASURE * sizeof(TreasureRec), SEEK_SET);
			read(fd, record->stealTreasure, MAX_TREASURE * sizeof(TreasureRec));
		}
		close(fd);
	}
	if (record->soundIndex > 0) {
		fd = open("D6MONSND.DAT", O_RDONLY | O_BINARY);
		if (fd == -1)
			D6Err("DEEP6: Error! Can't Open D6MONSND.DAT");
		record->sounds = D6malloc(sizeof(MonsterSounds));
		lseek(fd, record->soundIndex * sizeof(MonsterSounds), SEEK_SET);
		read(fd, record->sounds, sizeof(MonsterSounds));
		close(fd);
		for (i = 0; i < MONSND_NUMOF; i++) {
			if (record->sounds->groups[i].count > 0) {
				for (j = 0; j < MAX_MONSND; j++) {
					sound = record->sounds->groups[i].sound[j];
					if (sound > 0)
						LoadNonResidentSound(sound);
				}
			}
		}
	} else {
		record->sounds = D6malloc(sizeof(MonsterSounds));
		memset(record->sounds, 0, sizeof(MonsterSounds));
	}
	gMonRec[gMonRecN] = record;
	gMonRecI[gMonRecN] = id;
	gMonRecN++;
	if (gMonRecN >= MAX_MONRECS) {
		D6Err("DEEP6: ERROR - MAX_MONRECS EXCEEDED!");
		gMonRecN--;
	}
	return record;
}

void PCPartyGroup(int owner)
{
	long group;
	int member, freeGroup, controller;

	controller = pc[owner].owner;
	pc[owner].orderOps.banner = MAX_PC;
	for (group = 0; group < gPartyN; group++) {
		member = gPartyI[group];
		if (member != owner && pc[member].owner == controller && gMonster[member].active) {
			PCFollow[owner] = member;
			pc[owner].orderOps.banner = pc[member].orderOps.banner;
			return;
		}
	}

	for (group = 0; group < MAX_PC; group++) {
		freeGroup = 1;
		for (member = 0; member < gPartyN && freeGroup; member++) {
			if (gMonster[gPartyI[member]].active && pc[gPartyI[member]].orderOps.banner == group)
				freeGroup = 0;
		}
		if (freeGroup) {
			PCFollow[owner] = owner;
			pc[owner].orderOps.banner = group;
			return;
		}
	}

	D6Debug("DEEP6: Banners All Taken Error!", 1);
	PCFollow[owner] = owner;
	pc[owner].orderOps.banner = owner;
}

int WorldItemExists(int item)
{
	int i, member, j;
	GraphObj *object;

	for (i = 0; i < gPartyN; i++) {
		member = gPartyI[i];
		if (gMonster[member].active && PCHaveItem(&pc[member], item) >= 0)
			return 1;
	}
	for (j = gFirstTerrObject; j < gTerrObjN; j++) {
		object = gTerrObj[j];
		if (object && (object->objID & OBJID_ITEM) && gTerrObjData[j] == item)
			return 1;
	}
	return 0;
}

int WorldMonsterExists(int id)
{
	int i;

	for (i = MAX_PC; i < gCreaturesN; i++) {
		if (gMonster[i].active && gMonster[i].monsterId == id &&
		    gMonster[i].status < STATUS_DEAD && !(gMonster[i].flags & MONF_VANISHED))
			return 1;
	}
	return 0;
}

void PCEntry_QuestInit(void)
{
	int i, owner;

	if (gMultiPlayer && !gController)
		return;
	for (i = 0; i < gPartyN; i++) {
		owner = gPartyI[i];
		if (!gMonster[owner].active)
			continue;
		switch (gSpokeNumber) {
		case SPOKE_OUTDOOR0:
			if (pc[owner].questFlags[QFLAG_RAPTOREGG] == QUEST_GIVEN && !WorldItemExists(ITEMID_RAPTOREGG))
				WState[gSpokeNumber][25] = 1;
			if (pc[owner].questFlags[QFLAG_JUBATHOBERS] == QUEST_GIVEN && !WorldMonsterExists(MON_JUBATHOBERS))
				WState[gSpokeNumber][50] = 1;
			if (pc[owner].questFlags[QFLAG_MONTHESCULZ] == QUEST_GIVEN && !WorldMonsterExists(MON_MONTHESCULZ))
				WState[gSpokeNumber][51] = 1;
			if (pc[owner].questFlags[QFLAG_TEVIKTEPORN] == QUEST_GIVEN && !WorldMonsterExists(MON_TEVIKTEPORN))
				WState[gSpokeNumber][52] = 1;
			break;
		case SPOKE_CRYPT:
			if (pc[owner].questFlags[QFLAG_MASTUSSWORD] == QUEST_GIVEN && !WorldItemExists(ITEMID_MASTUSSWORD))
				WState[gSpokeNumber][100] = 1;
			if (pc[owner].questFlags[QFLAG_SAINTSRING] == QUEST_GIVEN && !WorldItemExists(ITEMID_SAINTSRING))
				WState[gSpokeNumber][101] = 1;
			break;
		case SPOKE_TEMPLE:
			if (pc[owner].questFlags[QFLAG_TRICKERYSCROLL] == QUEST_GIVEN && !WorldItemExists(ITEMID_TRICKERYSCROLL))
				WState[gSpokeNumber][62] = 1;
			break;
		case SPOKE_OUTDOOR1:
			if (pc[owner].questFlags[QFLAG_SPIRITOFTHESAMURAI] == QUEST_GIVEN && !WorldMonsterExists(MON_SPIRITOFTHESAMURAI))
				WState[gSpokeNumber][40] = 1;
			if (pc[owner].questFlags[11] == QUEST_GIVEN)
				WState[gSpokeNumber][39] = 1;
			if (pc[owner].questFlags[15] == QUEST_GIVEN)
				WState[gSpokeNumber][46] = 1;
			if (pc[owner].questFlags[QFLAG_SHREWCHISHI] == QUEST_GIVEN && !WorldMonsterExists(MON_SHREWCHISHI))
				WState[gSpokeNumber][60] = 1;
			break;
		case SPOKE_SHURU:
			if (pc[owner].questFlags[QFLAG_GHOSTOFGLIEBOTT] == QUEST_GIVEN && !WorldMonsterExists(MON_GHOSTOFGLIEBOTT))
				WState[gSpokeNumber][105] = 1;
			break;
		case SPOKE_CAVES:
			if (pc[owner].questFlags[QFLAG_CRYSTALCOLANTH] == QUEST_GIVEN && !WorldMonsterExists(MON_CRYSTALCOLANTH))
				WState[gSpokeNumber][30] = 1;
			break;
		case SPOKE_LICH:
			if (pc[owner].questFlags[QFLAG_MADAMABBIG] == QUEST_GIVEN && !WorldMonsterExists(MON_MADAMABBIG))
				WState[gSpokeNumber][100] = 1;
			break;
		case SPOKE_SHRINE:
			if (pc[owner].questFlags[QFLAG_THEDARKENEDONE] == QUEST_GIVEN && !WorldMonsterExists(MON_THEDARKENEDONE))
				WState[gSpokeNumber][80] = 1;
			break;
		case SPOKE_OUTDOOR2:
			if (pc[owner].questFlags[QFLAG_GINELENG] == QUEST_GIVEN && !WorldMonsterExists(MON_GINELENG))
				WState[gSpokeNumber][51] = 1;
			if (pc[owner].questFlags[QFLAG_RAMAKAMIL] == QUEST_GIVEN && !WorldMonsterExists(MON_RAMAKAMIL))
				WState[gSpokeNumber][52] = 1;
			break;
		}
	}
}

void PCMonsterEntry(int owner)
{
	int i;

	gPlayerReview[owner] = 0;
	gPCReadyWait[owner] = READY_WAIT;
	gPCReadyLook[owner] = (Random(8) + 5) * 1000;
	gPCCombatID[owner] = 0;
	gPCDisarmLock[owner] = 0;
	gPCInspectBits[owner] = 0;
	gPCInspectTrap[owner] = 0;
	gPCVampireBoon[owner] = 0;
	SetDefaultSpecOpMode(owner);
	for (i = 0; i < MAX_SPELLMEMORY; i++)
		gPCSpellMemory[owner][i] = -1;
	memset(&gMonster[owner], 0, sizeof(gMonster[owner]));
	gMonster[owner].definition = 0;
	gMonster[owner].active = 0;
	LoadMonsterGFX(owner, MyPCModel(owner));
	InitPCToMonster(owner);
	PCPartyGroup(owner);
	PCMSnapPic(&pc[owner], owner, -28, 0);
	LoadPCTalkMessages(owner);
	gMonster[owner].active = 1;
}

void PCMonsterRemove(int owner)
{
	int model;
	GraphObj *object;

	if (owner >= MAX_PC)
		return;
	RemoveAllEnchantments(owner);
	FreePCTalk(owner);
	gPlayerReview[owner] = 0;
	if (!gMultiPlayer || gController) {
		if (gMonster[owner].mount != -1)
			DismountRider(owner, gMonster[owner].mount, 0, 1);
	}
	object = gMonster[owner].object;
	if (object) {
		FreeMonsterAttachments(owner);
		RemOList(object, gMonster[owner].position);
		if (object->leaf != -1 && object->area != -1)
			bsp_remove_object(bspListBSP[object->area], object);
		if (object->tileX != -1 && object->tileY != -1)
			Tile_RemoveObject(gTerrain, object);
		UnloadMonsterGFX(&gMonster[owner]);
	}
	model = owner + MAX_MONMODEL;
	if (gModelPtr[model])
		Model_Free(gModelPtr[model]);
	gModelPtr[model] = 0;
	gMonster[owner].active = 0;
	gMonster[owner].definition = 0;
	if (gTargetId == (OBJID_MONSTER | owner))
		ClearTarget();
}

void MonsterClear(int owner)
{
	int i, j;
	GraphObj *object;

	DelHoldTrigger(owner);
	if (gMonster[owner].npc) {
		NpcDoneNPC(owner);
		for (i = 0; i < numActiveNpc;) {
			if (ActiveNpc[i] == owner) {
				numActiveNpc--;
				for (j = i; j < numActiveNpc; j++)
					ActiveNpc[j] = ActiveNpc[j + 1];
			} else {
				i++;
			}
		}
	}
	ClearATQMonster(owner, 1);
	object = gMonster[owner].object;
	if (object) {
		FreeMonsterAttachments(owner);
		RemOList(object, gMonster[owner].position);
		if (object->leaf != -1 && object->area != -1)
			bsp_remove_object(bspListBSP[object->area], object);
		if (object->tileX != -1 && object->tileY != -1)
			Tile_RemoveObject(gTerrain, object);
		UnloadMonsterGFX(&gMonster[owner]);
	}
	gMonster[owner].active = 0;
	gMonster[owner].definition = 0;
	if (gMultiPlayer && gController)
		NetMsg_MONCLEAR(owner);
	if (gTargetId == (OBJID_MONSTER | owner))
		ClearTarget();
}

void MonsterEntry(int owner, int id, const vec3_t position, vec3_t rotation, int flags)
{
	i16 items[ATTACH_NUMOF];
	int slot;

	memset(&gMonster[owner], 0, sizeof(Monster));
	gMonster[owner].object = 0;
	gMonster[owner].active = 0;
	gMonster[owner].definition = MonRec_Load(id);
	LoadMonsterGFX(owner, gMonster[owner].definition->model);
	rotation[0] = 0;
	rotation[2] = 0;
	InitMONSToMonster(owner, position, rotation, id);
	if (!(flags & MONINIT_NOADJUST))
		D6_AdjustBase(gTerrain, gMonster[owner].position, 0);
	AddOList(gMonster[owner].object, gMonster[owner].position);
	GraphObj_CalcCollBase(gMonster[owner].object, gMonster[owner].position);
	MakeMonInventory(&gMonster[owner], gMonster[owner].definition);
	memset(items, 0, sizeof(items));
	MakeMonAttachList(gMonster[owner].definition, items);
	SetMonEquipment(owner, items);
	if (flags) {
		if ((flags & MONINIT_RISE) && ((flags & MONINIT_ANYSPOKE) || gSpokeNumber == SPOKE_OUTDOOR0 ||
		    gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2) &&
		    (gMonster[owner].definition->flags & MONREC_ENTRY)) {
			gMonster[owner].offset[1] = -(2 * gMonster[owner].object->model->height) - 512.0;
			gMonster[owner].flags |= MONF_ENTRY;
			gMonster[owner].object->visible = 0;
			gMonster[owner].object->shadow = SHADOW_NONE;
			flags |= MONINIT_HOLD;
			if (!(flags & MONINIT_NOTRIGGER) && (!gMultiPlayer || gController))
				AddHoldTrigger(owner, 4096);
		}
		if (flags & MONINIT_HOLD) {
			IntrMonsterAnimSet(owner, ASET_ENTRY, Anim_Ready(owner, ASET_READY), -1, -1);
			gMonster[owner].mode = MODE_HOLD;
			gMonster[owner].nextMode = MODE_ENTRY;
			gMonster[owner].action = 0;
			gMonster[owner].animation = gMonster[owner].sequence;
			gMonster[owner].timer = 0;
		}
		if (flags & MONINIT_FADEIN)
			Monster_SetFade(owner, -1, FADE_INVISIBLE, FADE_NONE, 500);
		if (flags & MONINIT_DEAD) {
			IntrMonsterAnimSet(owner, Anim_DeadDown(owner, ASET_DEADDOWN), -1, -1, -1);
			gMonster[owner].mode = MODE_DEATH;
			gMonster[owner].nextMode = MODE_DEATH;
			gMonster[owner].action = 0;
			gMonster[owner].animation = gMonster[owner].sequence;
			gMonster[owner].timer = 0;
			gMonster[owner].currentHP = 0;
			gMonster[owner].status = STATUS_DEAD;
		}
	}
	if (gMonster[owner].npcId) {
		slot = numActiveNpc;
		if (++numActiveNpc >= MAX_ACTIVENPC)
			D6Err("DEEP6: *ERROR* MAX_ACTIVENPC Exceeded!");
		NpcInitNPC(owner, slot);
	}
}

void InitPartyMonsters(void)
{
	int i;

	for (i = 0; i < MAX_PC; i++) {
		gPCReadyWait[i] = READY_WAIT;
		gPCReadyLook[i] = (Random(8) + 5) * 1000;
		gMonster[i].object = 0;
		gMonster[i].active = 0;
		gPCCombatID[i] = 0;
		gMonster[i].definition = 0;
		gActionLock[i] = 0;
		PCActionQ[i].action = -1;
	}
}

void InitMonsters(void)
{
	int i;

	InitMonAnt();
	gHoldTriggerNDX = 0;
	gCrushTimer = 0;
	gFletchArrowTimer = MINUTE;
	gMonRecN = 0;
	numActiveNpc = 0;
	for (i = MAX_PC; i < MAX_MONSTER; i++) {
		gMonster[i].object = 0;
		gMonster[i].active = 0;
		gMonster[i].definition = 0;
	}
	g_RotObjBSP[ROTBSP_SHIPWRECK] = g_RotObjBSP[ROTBSP_RAFT] = g_RotObjBSP[ROTBSP_WARSHIP] = 0;
}

void KillMoveSFX(void)
{
	if (gMoveSFXDup >= 0) {
		Audio__WaveStopDup(sfxHandle[gMoveSFX], gMoveSFXDup);
		gMoveSFXDup = -1;
	}
	gMoveSFX = -1;
	gNewMoveSFX = -1;
	if (gCartSFXDup >= 0) {
		Audio__WaveStopDup(sfxHandle[gCartSFX], gCartSFXDup);
		gCartSFXDup = -1;
	}
	gCartSFX = -1;
	gNewCartSFX = -1;
}

void DoneMonsters(void)
{
	long i;

	KillMoveSFX();
	for (i = 0; i < numActiveNpc; i++)
		NpcDoneNPC(ActiveNpc[i]);
	numActiveNpc = 0;
	DoneNpc();
	for (i = 0; i < gMonRecN; i++) {
		if (gMonRec[i]) {
			if (gMonRec[i]->treasure)
				free(gMonRec[i]->treasure);
			if (gMonRec[i]->stealTreasure)
				free(gMonRec[i]->stealTreasure);
			if (gMonRec[i]->sounds)
				free(gMonRec[i]->sounds);
			free(gMonRec[i]);
		}
	}
	gMonRecN = 0;
	for (i = MAX_PC; i < MAX_MONSTER; i++) {
		gMonster[i].definition = 0;
		if (gMonster[i].object) {
			FreeMonsterAttachments(i);
			RemOList(gMonster[i].object, gMonster[i].position);
			UnloadMonsterGFX(&gMonster[i]);
		}
		gMonster[i].active = 0;
	}
	Free_ShadowTextures();
	for (i = 0; i < MAX_MONMODEL; i++) {
		if (gModelPtr[i])
			Model_Free(gModelPtr[i]);
		gModelPtr[i] = 0;
	}
	if (g_RotObjBSP[ROTBSP_WARSHIP]) {
		Free_RotObjectBSP(g_RotObjBSP[ROTBSP_WARSHIP]);
		g_RotObjBSP[ROTBSP_WARSHIP] = 0;
	}
	if (g_RotObjBSP[ROTBSP_RAFT]) {
		Free_RotObjectBSP(g_RotObjBSP[ROTBSP_RAFT]);
		g_RotObjBSP[ROTBSP_RAFT] = 0;
	}
	if (g_RotObjBSP[ROTBSP_SHIPWRECK]) {
		Free_RotObjectBSP(g_RotObjBSP[ROTBSP_SHIPWRECK]);
		g_RotObjBSP[ROTBSP_SHIPWRECK] = 0;
	}
	ClearTarget();
}
