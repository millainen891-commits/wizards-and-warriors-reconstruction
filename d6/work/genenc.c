#include <string.h>
#include "graphobj.h"
#include "model.h"
#include "terrain.h"
#include "spoke.h"
#include "olist.h"
#include "pctalk.h"
#include "bsp.h"
#include "collide.h"
#include "collisio.h"
#include "d6glob.h"
#include "deep6.h"
#include "drawhull.h"
#include "events.h"
#include "frate.h"
#include "globals.h"
#include "pathai.h"
#include "pccreate.h"
#include "pcskill.h"
#include "rotobj.h"
#include "scenload.h"
#include "treasure.h"
#include "trig.h"
#include "wclock.h"
#include "genenc.h"

#define MAX_GENSLOT (25)
#define MAX_TRACKMON (16)
#define MAX_ENCTABLE (28)
#define MAX_ENCROW (6)
#define MAX_ENCWATER (4)
#define MAX_ENCTIER (3)
#define MAX_RADIALDIR (8)
#define MAX_CONJUREDIR (9)

#define GENSLOT_COLUMNS (5)
#define GENSLOT_SIZE (1152)
#define GENSLOT_CENTER (2304.0f)

#define SPAWN_RADIUS (544.0f)
#define SPAWN_HEIGHT (512.0)
#define CONJURE_DISTANCE (4096.0)
#define GENENC_DISTANCE (18432.0)
#define GENENC_MINDISTANCE (17408.0)

#define FAUNA_RANGE (32768.0f)
#define CONJURE_RANGE (18432.0f)
#define GENENC_RANGE (28672.0f)

i16 gFaunaSlot[MAX_FAUNA], gConjureSlot[MAX_CONJURE], gGenEncSlot[MAX_GENENC];
extern int gMarchOrder[], Random(int);
extern int InBSPArea(const vec3_t);
int gConjureTime[MAX_CONJURE];

typedef struct {
	int spoke;
	int area;
	int table;
	int bounded;
	vec3_t lower;
	vec3_t upper;
} EncounterTableArea;

int gConjureTurn[MAX_CONJURE];
int slotIdx;
char gTrackMonName[MAX_TRACKMON][23];

int gGenEncFade[MAX_GENENC];
int slotPos[MAX_GENSLOT];

int genSlot[MAX_GENSLOT + 1] = {12,13,18,17,16,11,6,7,8,9,14,19,24,23,22,21,20,15,10,5,0,1,2,3,4,0};
int gGenEncOff = 0;
int gGenEncTime = 0;
int gGenEncInterval = 10000;
int gGenEncDistance = 6144;
int gGenEncNextRoll = 4 * MINUTE;
int RadialDir[MAX_RADIALDIR] = {0,128,-128,-256,256,384,-384,512};
int ConjureDir[MAX_CONJUREDIR] = {64,-64,-128,128,0,192,-192,-256,256};
i16 EncWater[SPOKE_NUMOF][MAX_ENCWATER][MAX_ENCTIER] = {
	{{172, 172, 172}, {172, 172, 172}, {172, 172, 172}, {172, 172, 172}},
	{{181, 181, 181}, {181, 181, 181}, {181, 181, 181}, {181, 181, 181}},
	{{172, 172, 172}, {172, 172, 172}, {172, 172, 172}, {172, 172, 172}},
	{{223, 223, 223}, {223, 223, 223}, {223, 223, 223}, {223, 223, 223}},
	{{223, 223, 223}, {223, 223, 223}, {223, 223, 223}, {223, 223, 223}},
	{{234, 234, 234}, {234, 234, 234}, {234, 234, 234}, {234, 234, 234}},
	{{146, 146, 146}, {146, 146, 146}, {146, 146, 146}, {146, 146, 146}},
	{{234, 234, 234}, {234, 234, 234}, {229, 229, 229}, {229, 229, 229}},
	{{146, 146, 146}, {146, 146, 146}, {146, 146, 146}, {146, 146, 146}},
	{{267, 267, 267}, {168, 168, 168}, {233, 233, 233}, {351, 351, 351}},
	{{146, 146, 146}, {146, 146, 146}, {305, 305, 305}, {305, 305, 305}},
	{{267, 267, 267}, {245, 245, 245}, {146, 233, 217}, {146, 146, 146}},
	{{146, 146, 146}, {146, 146, 146}, {233, 233, 233}, {233, 233, 233}},
	{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
	{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
	{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
};

int gFaunaTable[][9] = {
	{255, 247, 248, 254, 249, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{255, 247, 248, 254, 249, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{255, 247, 248, 254, 249, 250, 251, 252, 253},
	{250, 250, 256, 256, 256, 250, 251, 252, 253},
	{0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0},
	{0, 0, 0, 0, 0, 0, 0, 0, 0},
};

EncounterTableArea EncTabArea[] = {
	{0, -1, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{0, -1, 1, 1, {0, -32, 0}, {118, 32, 159}},
	{0, -1, 2, 1, {118, -32, 0}, {288, 32, 159}},
	{0, -1, 3, 1, {118, -32, 159}, {288, 32, 288}},
	{0, -1, 4, 1, {0, -32, 159}, {118, 32, 288}},
	{1, -1, 5, 0, {0, 0, 0}, {0, 0, 0}},
	{1, 1, 5, 0, {0, 0, 0}, {0, 0, 0}},
	{1, 2, 6, 0, {0, 0, 0}, {0, 0, 0}},
	{2, -1, 7, 0, {0, 0, 0}, {0, 0, 0}},
	{2, 1, 8, 0, {0, 0, 0}, {0, 0, 0}},
	{2, 2, 7, 0, {0, 0, 0}, {0, 0, 0}},
	{3, -1, 9, 0, {0, 0, 0}, {0, 0, 0}},
	{3, -1, 10, 1, {95, -32, 0}, {206, 32, 81}},
	{3, -1, 11, 1, {180, -32, 121}, {288, 32, 288}},
	{3, -1, 12, 1, {0, -32, 181}, {180, 32, 288}},
	{4, -1, 13, 0, {0, 0, 0}, {0, 0, 0}},
	{4, 1, 13, 0, {0, 0, 0}, {0, 0, 0}},
	{5, -1, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{5, 1, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{5, 2, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{5, 3, 14, 0, {0, 0, 0}, {0, 0, 0}},
	{5, 4, 15, 0, {0, 0, 0}, {0, 0, 0}},
	{6, -1, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{6, 1, 16, 0, {0, 0, 0}, {0, 0, 0}},
	{6, 2, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{6, 3, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{7, -1, 17, 0, {0, 0, 0}, {0, 0, 0}},
	{7, 1, 17, 0, {0, 0, 0}, {0, 0, 0}},
	{7, 2, 0, 0, {0, 0, 0}, {0, 0, 0}},
	{7, 3, 17, 0, {0, 0, 0}, {0, 0, 0}},
	{8, -1, 18, 0, {0, 0, 0}, {0, 0, 0}},
	{8, 1, 18, 0, {0, 0, 0}, {0, 0, 0}},
	{8, 2, 18, 0, {0, 0, 0}, {0, 0, 0}},
	{9, -1, 19, 0, {0, 0, 0}, {0, 0, 0}},
	{9, 1, 19, 0, {0, 0, 0}, {0, 0, 0}},
	{9, 2, 20, 0, {0, 0, 0}, {0, 0, 0}},
	{10, -1, 21, 0, {0, 0, 0}, {0, 0, 0}},
	{10, 1, 21, 0, {0, 0, 0}, {0, 0, 0}},
	{11, -1, 23, 0, {0, 0, 0}, {0, 0, 0}},
	{11, -1, 22, 1, {0, -32, 0}, {160, 32, 156}},
	{11, -1, 23, 1, {160, -32, 0}, {352, 32, 156}},
	{11, -1, 24, 1, {160, -32, 156}, {352, 32, 352}},
	{11, -1, 25, 1, {0, -32, 156}, {160, 32, 352}},
	{12, -1, 26, 0, {0, 0, 0}, {0, 0, 0}},
	{12, 1, 26, 0, {0, 0, 0}, {0, 0, 0}},
	{12, 2, 27, 0, {0, 0, 0}, {0, 0, 0}},
	{-1, -1, 0, 0, {0, 0, 0}, {0, 0, 0}},
};

i16 EncTable[MAX_ENCTABLE][MAX_ENCROW][MAX_ENCTIER] = {
	{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}},
	{{2, 260, 263}, {6, 6, 258}, {19, 19, 19}, {175, 175, 175}, {20, 21, 22}, {174, 174, 265}},
	{{1, 1, 1}, {175, 175, 175}, {2, 2, 260}, {2, 2, 261}, {6, 6, 6}, {6, 174, 174}},
	{{20, 20, 20}, {21, 21, 21}, {22, 22, 22}, {20, 154, 154}, {175, 175, 175}, {6, 6, 258}},
	{{173, 173, 173}, {175, 175, 175}, {6, 258, 258}, {259, 259, 259}, {259, 259, 271}, {188, 188, 188}},
	{{179, 179, 183}, {179, 179, 179}, {169, 169, 169}, {169, 169, 7}, {174, 174, 7}, {8, 8, 8}},
	{{182, 182, 182}, {182, 182, 182}, {179, 179, 183}, {169, 169, 169}, {8, 8, 8}, {8, 7, 7}},
	{{16, 16, 190}, {16, 16, 190}, {16, 16, 186}, {185, 185, 186}, {188, 188, 189}, {188, 188, 189}},
	{{18, 18, 18}, {18, 18, 18}, {272, 272, 272}, {272, 272, 272}, {188, 189, 189}, {188, 189, 189}},
	{{273, 273, 274}, {225, 226, 226}, {264, 177, 261}, {170, 170, 170}, {265, 165, 165}, {278, 278, 153}},
	{{276, 276, 276}, {281, 281, 295}, {273, 273, 274}, {170, 170, 170}, {225, 225, 226}, {265, 153, 279}},
	{{280, 280, 224}, {280, 279, 279}, {170, 170, 170}, {170, 266, 266}, {273, 274, 261}, {264, 177, 262}},
	{{278, 278, 278}, {170, 170, 170}, {225, 225, 226}, {273, 273, 274}, {265, 265, 265}, {265, 227, 227}},
	{{74, 57, 295}, {69, 200, 293}, {296, 290, 165}, {226, 203, 225}, {163, 68, 294}, {66, 153, 76}},
	{{37, 37, 37}, {206, 278, 278}, {300, 214, 214}, {40, 273, 273}, {297, 301, 301}, {41, 299, 205}},
	{{207, 38, 38}, {207, 38, 38}, {300, 204, 204}, {278, 278, 278}, {299, 301, 301}, {297, 297, 297}},
	{{302, 303, 284}, {302, 303, 284}, {302, 303, 284}, {302, 303, 284}, {302, 303, 284}, {302, 303, 284}},
	{{79, 299, 306}, {308, 307, 78}, {214, 300, 310}, {215, 301, 301}, {278, 278, 310}, {211, 309, 216}},
	{{89, 81, 295}, {368, 328, 332}, {90, 330, 91}, {232, 230, 326}, {156, 327, 86}, {76, 294, 331}},
	{{267, 234, 234}, {267, 234, 234}, {267, 234, 234}, {267, 234, 234}, {168, 168, 168}, {168, 168, 168}},
	{{267, 234, 234}, {267, 234, 234}, {233, 233, 233}, {168, 168, 168}, {98, 98, 98}, {92, 92, 92}},
	{{100, 336, 336}, {334, 334, 334}, {335, 257, 337}, {99, 99, 99}, {101, 143, 325}, {103, 103, 103}},
	{{266, 266, 316}, {280, 283, 313}, {314, 319, 319}, {221, 221, 242}, {323, 315, 315}, {148, 321, 321}},
	{{266, 266, 316}, {283, 283, 283}, {143, 143, 318}, {148, 148, 148}, {323, 323, 323}, {272, 272, 272}},
	{{266, 316, 143}, {243, 162, 317}, {283, 314, 315}, {221, 221, 221}, {148, 272, 277}, {323, 227, 313}},
	{{242, 242, 242}, {242, 242, 242}, {143, 325, 325}, {315, 315, 315}, {321, 285, 285}, {283, 244, 244}},
	{{100, 241, 336}, {335, 335, 335}, {339, 237, 237}, {341, 238, 238}, {343, 120, 240}, {345, 120, 350}},
	{{241, 336, 338}, {349, 348, 340}, {237, 237, 342}, {238, 346, 344}, {240, 161, 347}, {120, 350, 164}},
};

int gGenEncIdx = 0;
int gConjureIdx = 0;
int gFaunaIdx = 0;
int gFaunaTime = 10000;
int gTrackMonster = 0;
int FindGenEncLocation(int actor, vec3_t position, int *heading);

#define CHECK_PARTY_RANGE(actor, range, outside) do { \
	int partyIndex; \
	float delta[4]; \
	(outside) = 1; \
	for (partyIndex = 0; partyIndex < gPartyN && (outside); ++partyIndex) { \
		int member = gPartyI[partyIndex]; \
		DeltaVec(delta, gMonster[member].position, gMonster[actor].position); \
		if (delta[3] < (range)) \
			(outside) = 0; \
	} \
} while (0)

#define CHECK_TERRAIN_BOUNDS(p, ok) do { \
	if ((p)[0] >= (gTerrain->width << TILE_SHIFT)) \
		(ok) = 0; \
	if ((p)[2] >= (gTerrain->height << TILE_SHIFT)) \
		(ok) = 0; \
	if ((p)[0] < 0.0f) \
		(ok) = 0; \
	if ((p)[2] < 0.0f) \
		(ok) = 0; \
} while (0)

int FindEncTable(const vec3_t position, int area)
{
	int i, axis, fallback = 0;
	vec3_t lower, upper;

	for (i = 0; EncTabArea[i].spoke != -1; i++) {
		if (EncTabArea[i].spoke != gSpokeNumber)
			continue;
		if (!EncTabArea[i].bounded) {
			if (area == EncTabArea[i].area || EncTabArea[i].area == -1)
				fallback = EncTabArea[i].table;
			continue;
		}
		if (area != EncTabArea[i].area)
			continue;
		VectorCopy(EncTabArea[i].lower, lower);
		VectorCopy(EncTabArea[i].upper, upper);
		for (axis = 0; axis < 3; axis++) {
			lower[axis] *= 1024.0;
			upper[axis] *= 1024.0;
		}
		if (area >= 0) {
			if (area >= MAX_TERRAIN_BSPS || area >= bspListN || !bspListBSP[area])
				continue;
			for (axis = 0; axis < 3; axis++) {
				lower[axis] += bspListBSP[area]->origin[axis];
				upper[axis] += bspListBSP[area]->origin[axis];
			}
		}
		if (position[0] >= lower[0] && position[1] >= lower[1] &&
		    position[2] >= lower[2] && position[0] < upper[0] &&
		    position[1] < upper[1] && position[2] < upper[2])
			return EncTabArea[i].table;
	}
	return fallback;
}

int FindFaunaSlot(void)
{
	int i;

	for (i = 0; i < MAX_FAUNA; i++) {
		if (gFaunaSlot[i] == -1)
			return i;
		if (!gMonster[gFaunaSlot[i]].active)
			return i;
	}
	return -1;
}

void PurgeFaunaSlots(int count)
{
	long i;
	int actor, outside;

	gFaunaIdx = (gFaunaIdx + count) % MAX_FAUNA;
	for (i = 0; i < MAX_FAUNA; i++) {
		actor = gFaunaSlot[i];
		if (actor != -1 && gMonster[actor].active) {
			if (gMonster[actor].flags & MONF_VANISHED)
				MonsterClear(actor);
			else if (!(gMonster[actor].flags & MONF_VANISHING) && i >= gFaunaIdx && i < gFaunaIdx + count) {
				CHECK_PARTY_RANGE(actor, FAUNA_RANGE, outside);
				if (outside)
					MonsterClear(actor);
			}
		}
	}
}

void CheckFauna(int target)
{
	int water, area, heading, kind, column, cell, count, limit, slot, actor;
	int ok, maximum, flags, night;
	BSPFile *bsp;
	vec3_t pos, center, anchor, orientation;

	if (gMultiPlayer && !gController)
		return;
	PurgeFaunaSlots(1);
	if (gFaunaTime > g_frameMS) {
		gFaunaTime -= g_frameMS;
		return;
	}
	gFaunaTime = 10000;
	if (FindFaunaSlot() == -1)
		return;
	maximum = MAX_GENSLOT;
	flags = 0;
	bsp = 0;
	area = InBSPArea(gMonster[target].object->collBase);
	if (area != -1) {
		int centerX;
		if (gSpokeNumber == SPOKE_PYRAMID && area == 2)
			return;
		bsp = bspListBSP[area];
		if (!FindNavOOSight(gMonster[target].object->collBase, center, bsp))
			return;
		heading = VecAngle(gMonster[target].position[0], gMonster[target].position[2],
		    (centerX = center[0]), center[2]);
	} else if (!FindGenEncLocation(target, center, &heading))
		return;
	water = WaterStatus(center);
	if (!water && area != -1 &&
	    (gSpokeNumber == SPOKE_OUTDOOR0 || gSpokeNumber == SPOKE_OUTDOOR1 || gSpokeNumber == SPOKE_OUTDOOR2))
		return;
	night = gWorldClock < 615 || gWorldClock > 1900;
	VectorCopy(center, anchor);
	if (water)
		column = 6 + Random(3);
	else if (night)
		column = 4 + Random(2);
	else
		column = Random(4);
	kind = gFaunaTable[gSpokeNumber][column];
	if (kind <= 0 || (kind == MON_RAT && (Random(2) || gSpokeNumber == SPOKE_TEMPLE || gSpokeNumber == SPOKE_PYRAMID)))
		return;
	memset(slotPos, 0, sizeof(slotPos));
	orientation[0] = 0;
	orientation[2] = 0;
	orientation[1] = (heading + ANGLE_180) & ANGLE_MASK;
	slotIdx = 0;
	cell = genSlot[slotIdx];
	while (kind > 0) {
		count = 0;
		do {
			float height;
			pos[0] = center[0] + GENSLOT_SIZE * (cell % GENSLOT_COLUMNS) - GENSLOT_CENTER;
			pos[2] = center[2] + GENSLOT_SIZE * (cell / GENSLOT_COLUMNS) - GENSLOT_CENTER;
			height = center[1];
			height += SPAWN_HEIGHT;
			pos[1] = height;
			D6_AdjustBase(gTerrain, pos, 0);
			ok = ObjectSpaceOK(pos, SPAWN_RADIUS, bsp);
			if (ok && WaterStatus(pos) != water)
				ok = 0;
			if (!ok)
				cell = genSlot[++slotIdx];
		} while (!ok && slotIdx < maximum);
		if (!ok)
			return;
		slot = FindFaunaSlot();
		if (slot == -1)
			return;
		if (gFaunaSlot[slot] == -1) {
			actor = CreateMonsterObject(kind, pos, orientation, target, flags);
			gFaunaSlot[slot] = actor;
		} else {
			actor = RECreateMonsterObject(gFaunaSlot[slot], kind, pos, orientation, target, flags);
		}
		slotPos[cell] = actor;
		NetMsg_NEWMONS(actor, target);
		count++;
		limit = DiceRoll(gMonster[actor].definition->group);
		cell = genSlot[++slotIdx];
		while (count < limit && slotIdx < maximum) {
			if (!slotPos[cell]) {
				pos[0] = center[0] + GENSLOT_SIZE * (cell % GENSLOT_COLUMNS) - GENSLOT_CENTER;
				pos[2] = center[2] + GENSLOT_SIZE * (cell / GENSLOT_COLUMNS) - GENSLOT_CENTER;
				pos[1] = center[1];
				pos[1] += SPAWN_HEIGHT;
				D6_AdjustBase(gTerrain, pos, 0);
				ok = 1;
				if (bsp && !dh_cansee(bsp, anchor, pos))
					ok = 0;
				if (ok)
					ok = ObjectSpaceOK(pos, SPAWN_RADIUS, bsp);
				if (ok && WaterStatus(pos) != water)
					ok = 0;
				if (ok) {
					slot = FindFaunaSlot();
					if (slot == -1)
						return;
					target = FindATarget(target);
					if (gFaunaSlot[slot] == -1) {
						actor = CreateMonsterObject(kind, pos, orientation, target, flags);
						gFaunaSlot[slot] = actor;
					} else {
						actor = RECreateMonsterObject(gFaunaSlot[slot], kind, pos, orientation, target, flags);
					}
					slotPos[cell] = actor;
					NetMsg_NEWMONS(actor, target);
					count++;
				}
			}
			cell = genSlot[++slotIdx];
		}
		if (Random(2))
			kind = 0;
	}
}

int FindGenEncSlot(void)
{
	int i;

	for (i = 0; i < MAX_GENENC; i++) {
		if (gGenEncSlot[i] == -1)
			return i;
		if (!gMonster[gGenEncSlot[i]].active)
			return i;
	}
	return -1;
}

int CountConjureMonsters(u32 owner)
{
	int actor, i, n = 0;

	for (i = 0; i < MAX_CONJURE; i++) {
		actor = gConjureSlot[i];
		if (actor != -1 && gMonster[actor].active &&
		    gMonster[actor].affliction[AFFLICT_POSSESSED] == owner + 1)
			n++;
	}
	return n;
}

int FindConjureSlot(void)
{
	int i;

	for (i = 0; i < MAX_CONJURE; i++) {
		if (gConjureSlot[i] == -1)
			return i;
		if (!gMonster[gConjureSlot[i]].active)
			return i;
	}
	return -1;
}

void PurgeConjureSlots(void)
{
	long i;
	int actor;
	int outside;

	for (i = 0; i < MAX_CONJURE; i++) {
		actor = gConjureSlot[i];
		if (actor != -1 && gMonster[actor].active) {
			if (gMonster[actor].flags & MONF_VANISHED) {
				MonsterClear(actor);
			} else if (!(gMonster[actor].flags & MONF_VANISHING)) {
				if (gMonster[actor].status) {
					DropMonReqItems(actor);
					MonsterVanish(actor);
					gMonster[actor].flags |= MONF_VANISHING;
				} else if (gConjureTime[i] == -1) {
					CHECK_PARTY_RANGE(actor, CONJURE_RANGE, outside);
					if (outside &&
					    (gMonster[actor].target == -1 || !Random(16)))
						gConjureTime[i] = 0;
				} else if (gConjureTime[i] > g_frameMS) {
					gConjureTime[i] -= g_frameMS;
					if (gConjureTurn[i] > g_frameMS)
						gConjureTurn[i] -= g_frameMS;
					else {
						gConjureTurn[i] = 10000;
						if (gMonster[actor].target == -1 && Random(10) == 7)
							gMonster[actor].affliction[AFFLICT_POSSESSED] = 0;
					}
				} else {
					DropMonReqItems(actor);
					MonsterVanish(actor);
					gMonster[actor].flags |= MONF_VANISHING;
				}
			}
		}
	}
}

void PurgeGenEncSlots(int count)
{
	long i;
	int actor, outside;

	gGenEncIdx = (gGenEncIdx + count) % MAX_GENENC;
	PurgeConjureSlots();
	for (i = 0; i < MAX_GENENC; i++) {
		actor = gGenEncSlot[i];
		if (actor != -1 && gMonster[actor].active) {
			if (gMonster[actor].flags & MONF_VANISHED)
				MonsterClear(actor);
			else if (!(gMonster[actor].flags & MONF_VANISHING)) {
				if (i >= gGenEncIdx && i < gGenEncIdx + count && !(gMonster[actor].definition->flags & MONREC_KEEP)) {
					CHECK_PARTY_RANGE(actor, GENENC_RANGE, outside);
					if (outside) {
						DropMonReqItems(actor);
						MonsterClear(actor);
					}
				}
			}
		}
	}
}

int ObjectSpaceOK(const vec3_t position, float radius, BSPFile *bsp)
{
	int tileZ, z, x, actor, cx, height, cz, skip, width, area;
	Tile *tile;
	vec3_t level, local;
	GraphObj *obj;
	vec4_t delta;

	if (!bsp) {
		x = (int)position[0] / TILE_SIZE;
		tileZ = (int)position[2] / TILE_SIZE;
		if (x >= 0 && x < gTerrain->width && tileZ >= 0 && tileZ < gTerrain->height) {
			tile = Terrain_XYToTile(gTerrain, x, tileZ);
			if (tile->flags || !tile->hasTexture)
				return 0;
		} else {
			return 0;
		}
	}
	area = InBSPArea(position);
	if (area != -1) {
		if (bspListBSP[area] != bsp)
			return 0;
		World2BspTrans(bsp, position, local);
		if (!ValidBSPPoint(bsp, local, 0, 0))
			return 0;
	} else {
		if (bsp)
			return 0;
		area = InBSPBounds(gTerrain, position);
		if (area != -1) {
			bsp = bspListBSP[area];
			if (!bsp)
				return 1;
			World2BspTrans(bsp, position, local);
			if (!ValidBSPPoint(bsp, local, 0, 0))
				return 0;
		}
	}
	if (!RObj_ValidArea(position))
		return 0;
	VectorCopy(position, level);
	OListXZ(position, &cx, &cz);
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (x = cx - 1; x <= cx + 1; x++) {
			if (x < 0 || x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(x, z); obj; obj = FindOListNext(obj)) {
				if (obj->objID & OBJID_ITEM)
					continue;
				skip = 0;
				if (obj->model->radius < 1.0) {
					skip = 1;
				} else if (obj->objID & OBJID_MONSTER) {
					actor = obj->objID & OBJID_INDEX;
					if (!gMonster[actor].active || gMonster[actor].status >= STATUS_DEAD)
						skip = 1;
				}
				if (skip)
					continue;
				width = radius + obj->model->radius;
				level[1] = obj->collBase[1];
				DeltaVec(delta, level, obj->collBase);
				if (width > delta[3]) {
					height = obj->model->height * 2.0f;
					if (obj->position[1] < position[1] + 2048.0 && obj->position[1] + height + 32.0 > position[1])
						return 0;
				}
			}
		}
	}
	return 1;
}

int FindATarget(int fallback)
{
	int choices[MAX_PC], count = 0, i, selected, actor;

	for (i = 0; i < gPartyN; i++) {
		actor = gPartyI[i];
		if (gMonster[actor].active && !pc[actor].status)
			choices[count++] = actor;
	}
	if (count == 0)
		return fallback;
	do {
		selected = Random(count);
	} while (Random(gMarchOrder[choices[selected]]) > 1);
	return choices[selected];
}

int FindConjureLocation(int actor, vec3_t position, int *heading)
{
	vec3_t test, anchor;
	int i, area, direction, ok, base;
	BSPFile *bsp;

	if (actor < 0) {
		VectorCopy(position, anchor);
		base = *heading;
	} else {
		VectorCopy(gMonster[actor].position, anchor);
		base = gMonster[actor].rotation[1];
	}
	area = InBSPArea(anchor);
	bsp = area != -1 ? bspListBSP[area] : 0;
	for (i = 0; i < MAX_CONJUREDIR; i++) {
		direction = (base + ConjureDir[i]) & ANGLE_MASK;
		position[0] = anchor[0] + CONJURE_DISTANCE * gSin[direction];
		position[2] = anchor[2] + CONJURE_DISTANCE * gCos[direction];
		position[1] = anchor[1];
		ok = 1;
		if (!bsp)
			CHECK_TERRAIN_BOUNDS(position, ok);
		if (!ok)
			continue;
		D6_AdjustBase(gTerrain, position, 0.0f);
		VectorCopy(position, test);
		if (ObjectSpaceOK(test, SPAWN_RADIUS, bsp)) {
			switch (direction) {
			case 0:
				*heading = base;
				break;
			case 1:
			case 4:
				*heading = (base - ANGLE_45) & ANGLE_MASK;
				break;
			case 2:
			case 3:
				*heading = (base + ANGLE_45) & ANGLE_MASK;
				break;
			default:
				*heading = base;
				break;
			}
			return 1;
		}
	}
	return 0;
}

int FindGenEncLocation(int actor, vec3_t position, int *heading)
{
	long i;
	int j;
	int member, ok, base = gMonster[actor].rotation[1];
	vec3_t test;
	vec4_t delta;

	for (i = 0; i < MAX_RADIALDIR; i++) {
		*heading = (base + RadialDir[i]) & ANGLE_MASK;
		position[0] = gMonster[actor].position[0] + GENENC_DISTANCE * gSin[*heading];
		position[2] = gMonster[actor].position[2] + GENENC_DISTANCE * gCos[*heading];
		position[1] = 0;
		ok = 1;
		CHECK_TERRAIN_BOUNDS(position, ok);
		if (ok) {
			D6_AdjustBase(gTerrain, position, 0);
			VectorCopy(position, test);
			ok = ObjectSpaceOK(test, SPAWN_RADIUS, 0);
		}
		for (j = 0; j < gPartyN && ok; j++) {
			member = gPartyI[j];
			VectorCopy(gMonster[member].position, test);
			test[1] = position[1];
			DeltaVec(delta, position, test);
			if (delta[3] < GENENC_MINDISTANCE)
				ok = 0;
		}
		if (ok)
			return 1;
	}
	return 0;
}

int BaseOOSight(BSPFile *bsp, const vec3_t position)
{
	int i;
	vec3_t eye;
	vec4_t delta;

	if (!ObjectSpaceOK(position, SPAWN_RADIUS, bsp))
		return 0;
	for (i = 0; i < MAX_PC; i++) {
		if (gMonster[i].active && gMonster[i].status < STATUS_DEAD) {
			VectorCopy(gMonster[i].object->collBase, eye);
			DeltaVec(delta, position, eye);
			if (delta[3] < GENENC_MINDISTANCE) {
				ClipBSPBound(bsp, position, eye);
				if (dh_cansee(bsp, position, eye))
					return 0;
			}
		}
	}
	return 1;
}

int WaterStatus(const vec3_t position)
{
	vec3_t test;
	float surface;
	int area;

	VectorCopy(position, test);
	area = InBSPArea(test);
	if (area == -1) {
		if (Terrain_IsUnderwater(gTerrain, test, &surface))
			return 1;
	} else if (bspListBSP[area] && bsp_getleafcontents(bspListBSP[area], test) == CONTENTS_WATER)
		return 1;
	return 0;
}

int FindBanishDest(int actor, vec3_t dest)
{
	int heading, ok, water, area;
	BSPFile *bsp;
	float radius;

	heading = 0;
	bsp = 0;
	area = InBSPArea(gMonster[actor].object->collBase);
	if (area != -1) {
		bsp = bspListBSP[area];
		ok = FindNavOOSight(gMonster[actor].object->collBase, dest, bsp);
	} else
		ok = FindGenEncLocation(actor, dest, &heading);
	if (!ok)
		return 0;
	water = WaterStatus(gMonster[actor].position);
	dest[1] += SPAWN_HEIGHT;
	D6_AdjustBase(gTerrain, dest, 0);
	radius = gMonster[actor].object->model->radius + 32.0;
	ok = ObjectSpaceOK(dest, radius, bsp);
	if (ok && WaterStatus(dest) != water)
		ok = 0;
	return ok;
}

void TrackTheMonsters(void)
{
	char name[80];
	int i, j, player, chance;

	for (i = 0; i < gTrackMonster; i++) {
		for (j = 0; j < gPartyN; j++) {
			player = gPartyI[j];
			if (HasTrait(player, TRAIT_BLOODSCENT) && Random(100) < 25) {
				strcpy(name, gTrackMonName[i]);
				NetMsg_PCTALK(player, PCTALK_NEARBY, name);
				break;
			}
			chance = SkillLevel(&pc[player], SKILL_SCOUT) * 10;
			if (chance > 90)
				chance = 90;
			if (Random(100) < chance) {
				strcpy(name, gTrackMonName[i]);
				NetMsg_PCTALK(player, PCTALK_BEENHERE, name);
				break;
			}
		}
	}
}

void GenerateEncounter(int target, vec3_t center, int explicitPosition, int monRec,
	int flags, int maximum)
{
	int row, columnOffset, groups, water, limit, onlyOne, slot, table;
	int tableOffset, roll, threshold, column, area, cell, count, actor;
	int spokeOffset, spoke, rowOffset, heading, ok, tier;
	MonRec *leader;
	vec3_t orientation, pos, anchor;
	BSPFile *bsp;

	onlyOne = 0;
	gTrackMonster = 0;
	if ((gMultiPlayer && !gController) || FindGenEncSlot() == -1)
		return;
	if (maximum <= 0 || maximum > MAX_GENSLOT)
		maximum = MAX_GENSLOT;
	flags &= ~MONINIT_NOTRIGGER;
	bsp = 0;
	if (explicitPosition) {
		area = InBSPArea(center);
		if (area != -1)
			bsp = bspListBSP[area];
		heading = gMonster[target].rotation[1];
	} else {
		if (gSpokeNumber == SPOKE_PRISON) {
			onlyOne = 1;
			if (!WState[SPOKE_PRISON][1] || Random(2))
				return;
		}
		flags &= ~MONINIT_ANYSPOKE;
		area = InBSPArea(gMonster[target].object->collBase);
		if (area != -1) {
			bsp = bspListBSP[area];
			if (!FindNavOOSight(gMonster[target].object->collBase, center, bsp))
				return;
			heading = VecAngle(gMonster[target].position[0], gMonster[target].position[2],
			    center[0], center[2]);
		} else if (!FindGenEncLocation(target, center, &heading))
			return;
	}
	water = WaterStatus(center);
	VectorCopy(center, anchor);
	roll = Random(100);
	tier = roll < 60 ? 0 : 1 + (roll >= 90);
	if (monRec == -1) {
		if (water) {
			column = Random(MAX_ENCTIER);
			row = Random(MAX_ENCWATER);
			spoke = gSpokeNumber;
			spokeOffset = spoke * sizeof(EncWater[0]);
			rowOffset = row * sizeof(EncWater[0][0]);
			columnOffset = column * sizeof(i16);
			monRec = *(const i16 *)((const char *)EncWater + columnOffset
			    + (spokeOffset + rowOffset));
		} else {
			table = FindEncTable(center, area);
			if (table <= 0 || table >= MAX_ENCTABLE)
				return;
			row = Random(MAX_ENCROW);
			tableOffset = table * sizeof(EncTable[0]);
			rowOffset = row * sizeof(EncTable[0][0]);
			columnOffset = tier * sizeof(i16);
			monRec = *(const i16 *)((const char *)EncTable + columnOffset
			    + (tableOffset + rowOffset));
		}
		if (monRec <= 0)
			return;
	}
	if (explicitPosition)
		tier = 1 + (Random(100) >= 70);
	memset(slotPos, 0, sizeof(slotPos));
	orientation[0] = 0;
	orientation[2] = 0;
	orientation[1] = (heading + ANGLE_180) & ANGLE_MASK;
	slotIdx = 0;
	cell = genSlot[slotIdx];
	groups = 0;
	while (monRec > 0) {
		groups++;
		count = 0;
		do {
			pos[0] = center[0] + GENSLOT_SIZE * (cell % GENSLOT_COLUMNS) - GENSLOT_CENTER;
			pos[2] = center[2] + GENSLOT_SIZE * (cell / GENSLOT_COLUMNS) - GENSLOT_CENTER;
			pos[1] = center[1];
			pos[1] += SPAWN_HEIGHT;
			D6_AdjustBase(gTerrain, pos, 0);
			ok = ObjectSpaceOK(pos, SPAWN_RADIUS, bsp);
			if (ok && WaterStatus(pos) != water)
				ok = 0;
			if (!ok)
				cell = genSlot[++slotIdx];
		} while (!ok && slotIdx < maximum);
		if (!ok)
			return;
		slot = FindGenEncSlot();
		if (slot == -1)
			return;
		if (gGenEncSlot[slot] == -1) {
			actor = CreateMonsterObject(monRec, pos, orientation, target, flags | MONINIT_RISE);
			gGenEncSlot[slot] = actor;
		} else {
			actor = RECreateMonsterObject(gGenEncSlot[slot], monRec, pos, orientation, target, flags | MONINIT_RISE);
		}
		slotPos[cell] = actor;
		NetMsg_NEWMONS(actor, target);
		leader = gMonster[actor].definition;
		strcpy(gTrackMonName[gTrackMonster], leader->name);
		count++;
		gTrackMonster++;
		if (onlyOne)
			return;
		limit = DiceRoll(leader->group);
		if (limit > 1)
			limit += Random(tier);
		cell = genSlot[++slotIdx];
		while (count < limit && slotIdx < maximum) {
			if (!slotPos[cell]) {
				pos[0] = center[0] + GENSLOT_SIZE * (cell % GENSLOT_COLUMNS) - GENSLOT_CENTER;
				pos[2] = center[2] + GENSLOT_SIZE * (cell / GENSLOT_COLUMNS) - GENSLOT_CENTER;
				pos[1] = center[1];
				pos[1] += SPAWN_HEIGHT;
				D6_AdjustBase(gTerrain, pos, 0);
				ok = 1;
				if (bsp && !dh_cansee(bsp, anchor, pos))
					ok = 0;
				if (ok)
					ok = ObjectSpaceOK(pos, SPAWN_RADIUS, bsp);
				if (ok && WaterStatus(pos) != water)
					ok = 0;
				if (ok) {
					slot = FindGenEncSlot();
					if (slot == -1)
						return;
					target = FindATarget(target);
					if (gGenEncSlot[slot] == -1) {
						actor = CreateMonsterObject(monRec, pos, orientation, target, flags | MONINIT_RISE);
						gGenEncSlot[slot] = actor;
					} else {
						actor = RECreateMonsterObject(gGenEncSlot[slot], monRec, pos, orientation, target, flags | MONINIT_RISE);
					}
					slotPos[cell] = actor;
					NetMsg_NEWMONS(actor, target);
					count++;
				}
			}
			cell = genSlot[++slotIdx];
		}
		monRec = 0;
		if (slotIdx < maximum && groups < tier + 1) {
			if (leader->nextChance)
				threshold += leader->nextChance + 10 * (tier + 1 - groups);
			else
				threshold = 0;
			if (Random(100) < threshold) {
				target = FindATarget(target);
				monRec = leader->nextMonRec;
				if (leader->alternateMonRec && Random(2))
					monRec = leader->alternateMonRec;
			}
		}
	}
}

void SpawnMonster(int target, vec3_t position, vec3_t orientation, int monRec,
	float radius, int flags)
{
	int slot, actor, area;
	BSPFile *bsp;

	if (gMultiPlayer && !gController)
		return;
	flags &= ~MONINIT_NOTRIGGER;
	slot = FindGenEncSlot();
	if (slot == -1)
		return;
	area = InBSPArea(position);
	bsp = 0;
	if (area != -1)
		bsp = bspListBSP[area];
	if (!ObjectSpaceOK(position, radius, bsp))
		return;
	if (gGenEncSlot[slot] == -1) {
		actor = CreateMonsterObject(monRec, position, orientation, target, flags | MONINIT_RISE);
		gGenEncSlot[slot] = actor;
	} else {
		actor = RECreateMonsterObject(gGenEncSlot[slot], monRec, position,
		    orientation, target, flags | MONINIT_RISE);
	}
	NetMsg_NEWMONS(actor, target);
}

int ChestMonster(int target, vec3_t position, vec3_t orientation, int monRec)
{
	int slot, actor, untracked;

	if (gMultiPlayer && !gController)
		return 0;
	untracked = 0;
	slot = FindGenEncSlot();
	if (slot == -1)
		untracked = 1;
	if (untracked) {
		actor = CreateMonsterObject(monRec, position, orientation,
		    target, MONINIT_RISE);
	} else if (gGenEncSlot[slot] == -1) {
		actor = CreateMonsterObject(monRec, position, orientation,
		    target, MONINIT_RISE);
		gGenEncSlot[slot] = actor;
	} else {
		actor = RECreateMonsterObject(gGenEncSlot[slot], monRec,
		    position, orientation, target, MONINIT_RISE);
	}
	NetMsg_NEWMONS(actor, target);
	return actor;
}

void SetSpawnFreq(void)
{
	gGenEncInterval = 10000;
	gGenEncDistance = 6144;
	gGenEncNextRoll = 4 * MINUTE;
	if (gMonsterSpawnFreq == SPAWNFREQ_SELDOM) {
		gGenEncInterval = 20000;
		gGenEncDistance = 12288;
		gGenEncNextRoll = 6 * MINUTE;
	} else if (gMonsterSpawnFreq == SPAWNFREQ_OFTEN) {
		gGenEncInterval = 6000;
		gGenEncDistance = 4096;
		gGenEncNextRoll = 3 * MINUTE;
	}
}

void RollForRandomEncounter(int actor, int force)
{
	vec3_t position;

	if ((gMultiPlayer && !gController) || gGenEncOff ||
	    !gMonster[actor].active || (!gMultiPlayer && gMonster[actor].status))
		return;
	if (!force) {
		if (gNpcStopTime)
			return;
		if (gGenEncTime > g_frameMS) {
			gGenEncTime -= g_frameMS;
			return;
		}
	}
	SetSpawnFreq();
	gGenEncTime = gGenEncInterval;
	if (Random(24) == 7) {
		GenerateEncounter(actor, position, 0, -1, MONINIT_RISE, MAX_GENSLOT);
		gGenEncTime = gGenEncNextRoll;
		TrackTheMonsters();
	}
}

void SetSummonFlags(int actor, int owner, int slot, int mode)
{
	if (owner < 0)
		gMonster[actor].affliction[AFFLICT_POSSESSED] = 0;
	else if (mode == SUMMON_NPC)
		gMonster[actor].affliction[AFFLICT_POSSESSED] = 0;
	else
		gMonster[actor].affliction[AFFLICT_POSSESSED] = owner + 1;
	gMonster[actor].flags |= MONF_SUMMONED;
	gMonster[actor].experience = 0;
	gMonster[actor].target = -1;
	gMonster[actor].inCombat = 0;
	if (mode == SUMMON_NPC && owner >= 0 && owner < MAX_PC && gMonster[owner].active && !gMonster[owner].status) {
		gMonster[actor].target = owner;
		gMonster[actor].inCombat = 1;
		NPCGreet(actor, owner);
	}
	if (gMonster[actor].mode == MODE_HOLD) {
		gMonster[actor].mode = gMonster[actor].nextMode;
		DelHoldTrigger(actor);
	}
	if (mode == SUMMON_TIMED) {
		gConjureTime[slot] = 2 * MINUTE;
		gConjureTurn[slot] = MINUTE;
	} else if (mode == SUMMON_PERMANENT || mode == SUMMON_NPC) {
		gConjureTime[slot] = -1;
		gConjureTurn[slot] = MINUTE;
	} else {
		gConjureTime[slot] = 2 * MINUTE;
		gConjureTurn[slot] = MINUTE;
	}
}

int SummonMonsters(int source, int monRec, int maximum, vec3_t center, int yaw, int mode)
{
	BSPFile *bsp;
	vec3_t pos;
	vec3_t anchor;
	vec3_t orientation;
	int area, cell, ok, limit, slot, water, count, leader, actor, heading;

	if (gMultiPlayer && !gController)
		return 0;
	if (FindConjureSlot() == -1)
		return 0;
	if (source < 0) {
		VectorCopy(center, anchor);
		heading = yaw;
	} else {
		VectorCopy(gMonster[source].object->collBase, anchor);
		heading = gMonster[source].rotation[1];
	}
	if (!FindConjureLocation(source, center, &heading))
		return 0;
	water = WaterStatus(center);
	if (water)
		return 0;
	area = InBSPArea(anchor);
	if (area != -1)
		bsp = bspListBSP[area];
	else
		bsp = 0;
	VectorCopy(center, anchor);
	memset(slotPos, 0, sizeof(slotPos));
	orientation[0] = 0;
	orientation[2] = 0;
	orientation[1] = heading;
	slotIdx = 0;
	cell = genSlot[slotIdx];
	do {
		pos[0] = center[0] + GENSLOT_SIZE * (cell % GENSLOT_COLUMNS) - GENSLOT_CENTER;
		pos[2] = center[2] + GENSLOT_SIZE * (cell / GENSLOT_COLUMNS) - GENSLOT_CENTER;
		pos[1] = center[1];
		pos[1] += SPAWN_HEIGHT;
		D6_AdjustBase(gTerrain, pos, 0);
		ok = ObjectSpaceOK(pos, SPAWN_RADIUS, bsp);
		if (ok && WaterStatus(pos) != water)
			ok = 0;
		if (!ok)
			cell = genSlot[++slotIdx];
	} while (!ok && slotIdx < MAX_GENSLOT);
	if (!ok)
		return 0;
	slot = FindConjureSlot();
	count = 0;
	if (slot == -1)
		return count;
	if (gConjureSlot[slot] == -1) {
		leader = CreateMonsterObject(monRec, pos, orientation, -1, MONINIT_RISE);
		gConjureSlot[slot] = leader;
	} else {
		leader = RECreateMonsterObject(gConjureSlot[slot], monRec, pos, orientation, -1, MONINIT_RISE);
	}
	slotPos[cell] = leader;
	SetSummonFlags(leader, source, slot, mode);
	NetMsg_NEWMONS(leader, source);
	count++;
	limit = DiceRoll(gMonster[leader].definition->group);
	if (limit > maximum)
		limit = maximum;
	cell = genSlot[++slotIdx];
	while (count < limit && slotIdx < MAX_GENSLOT) {
		if (!slotPos[cell]) {
			pos[0] = center[0] + GENSLOT_SIZE * (cell % GENSLOT_COLUMNS) - GENSLOT_CENTER;
			pos[2] = center[2] + GENSLOT_SIZE * (cell / GENSLOT_COLUMNS) - GENSLOT_CENTER;
			pos[1] = center[1];
			pos[1] += SPAWN_HEIGHT;
			D6_AdjustBase(gTerrain, pos, 0);
			ok = 1;
			if (bsp && !dh_cansee(bsp, anchor, pos))
				ok = 0;
			if (ok)
				ok = ObjectSpaceOK(pos, SPAWN_RADIUS, bsp);
			if (ok && WaterStatus(pos) != water)
				ok = 0;
			if (ok) {
				slot = FindConjureSlot();
				if (slot == -1)
					return count;
				if (gConjureSlot[slot] == -1) {
					actor = CreateMonsterObject(monRec, pos, orientation, -1, MONINIT_RISE);
					gConjureSlot[slot] = actor;
				} else {
					actor = RECreateMonsterObject(gConjureSlot[slot], monRec, pos, orientation, -1, MONINIT_RISE);
				}
				slotPos[cell] = actor;
				SetSummonFlags(actor, source, slot, mode);
				NetMsg_NEWMONS(actor, source);
				count++;
			}
		}
		cell = genSlot[++slotIdx];
	}
	return count;
}

void InitGenEnc(void)
{
	long i;

	gGenEncOff = 0;
	SetSpawnFreq();
	gGenEncIdx = 0;
	gConjureIdx = 0;
	gFaunaIdx = 0;
	gFaunaTime = 10000;
	for (i = 0; i < MAX_GENENC; i++) {
		gGenEncSlot[i] = -1;
		gGenEncFade[i] = 0;
	}
	for (i = 0; i < MAX_CONJURE; i++)
		gConjureSlot[i] = -1;
	for (i = 0; i < MAX_FAUNA; i++)
		gFaunaSlot[i] = -1;
}
