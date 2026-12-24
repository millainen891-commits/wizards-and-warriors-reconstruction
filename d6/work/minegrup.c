#include "graphobj.h"
#include "scenload.h"
#include "winmain.h"
#include "worldobj.h"
#include "minegrup.h"

#define MINEGRUP_NUMOF (16)
#define MAX_MINEITEM (6)

typedef struct MineItem {
	i16 item;
	i16 quantity;
} MineItem;

GraphObj *gMineGrupHead[MINEGRUP_NUMOF];
i16 gMineGrupCount[MINEGRUP_NUMOF];

MineItem mineGrup[MINEGRUP_NUMOF][MAX_MINEITEM] = {
	{ { 0, 0 } },
	{ { 162, 1 } },
	{ { 163, 1 }, { 164, 1 } },
	{ { 0, 0 } },
	{ { 160, 2 } },
	{ { 163, 1 } },
	{ { 162, 1 }, { 164, 1 } },
	{ { 161, 3 }, { 163, 1 }, { 164, 2 } },
	{ { 162, 4 }, { 163, 2 }, { 164, 1 } },
	{ { 162, 1 }, { 163, 2 } },
	{ { 158, 1 } },
	{ { 158, 1 }, { 161, 1 } }
};

extern int Random(int);

void InitMineGrups(void)
{
	int i;

	for (i = 0; i < MINEGRUP_NUMOF; i++) {
		gMineGrupHead[i] = 0;
		gMineGrupCount[i] = 0;
	}
}

void AddPropToMineGrup(GraphObj *prop, int group)
{
	if (group >= 1 && group < MINEGRUP_NUMOF) {
		prop->pushNext = gMineGrupHead[group];
		gMineGrupHead[group] = prop;
		gMineGrupCount[group]++;
	}
}

void DelPropFromMineGrup(GraphObj *prop, int group)
{
	GraphObj *current = gMineGrupHead[group];

	if (current == prop) {
		gMineGrupHead[group] = prop->pushNext;
		return;
	}
	while (current) {
		if (current->pushNext == prop) {
			current->pushNext = prop->pushNext;
			return;
		}
		current = current->pushNext;
	}
}

void MakeMineGrup(int group)
{
	long i;
	int count, j, item, remaining, index;
	GraphObj *marker;
	vec3_t position, angle;

	if (!gMineGrupHead[group])
		return;
	remaining = gMineGrupCount[group];
	if (remaining <= 0)
		return;
	for (i = 0; i < MAX_MINEITEM; i++) {
		item = mineGrup[group][i].item;
		count = mineGrup[group][i].quantity;
		if (!item || !count)
			return;
		for (j = 0; j < count; j++) {
			if (!gMineGrupHead[group])
				return;
			index = Random(remaining);
			marker = gMineGrupHead[group];
			while (index > 0) {
				if (marker->pushNext)
					marker = marker->pushNext;
				index--;
			}
			VectorCopy(marker->position, position);
			angle[0] = 0.0f;
			angle[1] = 0.0f;
			angle[2] = 0.0f;
			LoadItemObject(gTerrObjN, item, position, angle, 0);
			if (++gTerrObjN >= MAX_WORLDOBJECTS)
				D6Err("DEEP6: MineGrupObjects - MAX WORLDOBJECTS EXCEEDED!");
			DelPropFromMineGrup(marker, group);
			remaining--;
		}
	}
}

void CreateMineGrups(void)
{
	int i;

	for (i = 0; i < MINEGRUP_NUMOF; i++)
		if (gMineGrupHead[i])
			MakeMineGrup(i);
}
