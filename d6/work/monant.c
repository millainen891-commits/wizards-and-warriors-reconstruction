#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include "mdldata.h"
#include "d6glob.h"
#include "frate.h"
#include "graphobj.h"
#include "monant.h"

#define MAX_MONANT (128)

typedef struct {
	int monster;
	GraphObj *object;
} MonAnt;

int gMonAntN = 0;
int monAntTimer = 0;
MonAnt MonAntData[MAX_MONANT];
extern Model *gModelPtr[MAX_MONMODEL + MAX_PC];
extern Alpha *g_particleAlpha[];

void LoadMonMDLExtend(int type, int slot)
{
	int link, child;
	char path[128];

	for (link = MonMDLData[type].extension; link; link = MDLExtend[link].next) {
		switch (MDLExtend[link].type) {
		case MDLEXT_ANIMTEX:
			sprintf(path, "EFXGFX/%s", MDLExtend[link].name);
			Model_AddAnimTex(gModelPtr[slot], 0, MDLExtend[link].slot, path);
			break;
		case MDLEXT_ALPHA:
			child = MDLExtend[link].slot;
			do {
				Model_AlphaAttach(gModelPtr[slot],
					g_particleAlpha[MDLExAlpha[child].alpha], MDLExAlpha[child].size,
					MDLExAlpha[child].position);
				child = MDLExAlpha[child].next;
			} while (child);
			break;
		}
	}
}

void SetMonMDLExtend(int monster, int type, int slot)
{
	int link;
	int animated = 0;
	GraphObj *object;

	for (link = MonMDLData[type].extension; link; link = MDLExtend[link].next) {
		switch (MDLExtend[link].type) {
		case MDLEXT_ANIMTEX:
			animated = 1;
			break;
		}
	}
	if (animated) {
		object = gMonster[monster].object;
		GraphObj_RandomAnimTextures(object);
		MonAntData[gMonAntN].monster = monster;
		MonAntData[gMonAntN].object = object;
		if (++gMonAntN >= MAX_MONANT)
			gMonAntN--;
	}
}

void UpdateMonAnt(void)
{
	int i;

	if (monAntTimer > g_frameMS) {
		monAntTimer -= g_frameMS;
	} else {
		monAntTimer = 62;
		for (i = 0; i < gMonAntN; i++)
			GraphObj_UpdateAnimTextures(MonAntData[i].object);
	}
}

void RemoveMonAnt(GraphObj *object)
{
	int i, j;

	for (i = 0; i < gMonAntN;) {
		if (MonAntData[i].object == object) {
			gMonAntN--;
			for (j = i; j < gMonAntN; j++)
				memcpy(&MonAntData[j], &MonAntData[j + 1], sizeof(MonAnt));
		} else
			i++;
	}
}

void SetMonAnt(int monster, GraphObj *object)
{
	GraphObj_RandomAnimTextures(object);
	MonAntData[gMonAntN].monster = monster;
	MonAntData[gMonAntN].object = object;
	if (++gMonAntN >= MAX_MONANT)
		gMonAntN--;
}

void InitMonAnt(void)
{
	gMonAntN = 0;
}
