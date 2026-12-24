#include <stdio.h>
#include <stdlib.h>
#include "bspfile.h"
#include "cardlite.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "deep6.h"
#include "msgreq.h"
#include "winmain.h"
#include "llist.h"

LightObj *lListHead[LLIST_SIZE][LLIST_SIZE];

void InitLList(void)
{
	int x, z;

	for (x = 0; x < LLIST_SIZE; x++)
		for (z = 0; z < LLIST_SIZE; z++)
			lListHead[x][z] = NULL;
}

void AddLList(LightObj *light, const vec3_t position)
{
	int x = position[0] / 8192.0f;
	int z = position[2] / 8192.0f;

	if (x < 0 || x >= LLIST_SIZE || z < 0 || z >= LLIST_SIZE) {
		sprintf(zStr, "DEEP6: ADDLLIST BOUND ERROR X:%d Z:%d", x, z);
		D6Err(zStr);
	}
	if (!light)
		D6Err("DEEP6: ADDLLIST NULL GOBJ!");
	if (light->next || light->prev) {
		sprintf(zStr, "DEEP6: ADDLLIST OBJID:%d NOT REMOVED!", light->id);
		D6Debug(zStr, 1);
	}
	light->prev = NULL;
	light->next = lListHead[x][z];
	if (light->next)
		light->next->prev = light;
	lListHead[x][z] = light;
}

void RemLList(LightObj *light, const vec3_t position)
{
	int x = position[0] / 8192.0f;
	int z = position[2] / 8192.0f;

	if (x < 0 || x >= LLIST_SIZE || z < 0 || z >= LLIST_SIZE) {
		sprintf(zStr, "DEEP6: REMLLIST BOUND ERROR X:%d Z:%d", x, z);
		D6Err(zStr);
	}
	if (lListHead[x][z] == light)
		lListHead[x][z] = light->next;
	if (light->prev)
		light->prev->next = light->next;
	if (light->next)
		light->next->prev = light->prev;
	light->prev = NULL;
	light->next = NULL;
}

void LListXZ(const vec3_t position, int *x, int *z)
{
	*x = position[0] / 8192.0f;
	*z = position[2] / 8192.0f;
	if (*x < 0 || *x >= LLIST_SIZE || *z < 0 || *z >= LLIST_SIZE)
		D6Err("DEEP6: LLISTXZ() BOUND ERROR!");
}

LightObj *LListHeadXZ(int x, int z)
{
	if (x < 0 || x >= LLIST_SIZE || z < 0 || z >= LLIST_SIZE)
		D6Err("DEEP6: LLISTHEADXZ() BOUND ERROR!");
	return lListHead[x][z];
}

LightObj *FindLListHead(const vec3_t position)
{
	int x = position[0] / 8192.0f;
	int z = position[2] / 8192.0f;

	if (x < 0 || x >= LLIST_SIZE || z < 0 || z >= LLIST_SIZE)
		D6Err("DEEP6: FINDLLISTHEAD() BOUND ERROR!");
	return lListHead[x][z];
}

LightObj *FindLListNext(LightObj *light)
{
	return light->next;
}

LightObj *LightObj_Create(int id, const vec3_t position, ColoredLight *owner, BSPFile *world)
{
	LightObj *light;

	if (owner->object)
		return NULL;
	light = D6calloc(1, sizeof(*light));
	light->id = id;
	VectorCopy(position, light->position);
	light->prev = NULL;
	light->owner = owner;
	light->world = world;
	light->next = NULL;
	AddLList(light, light->position);
	return light;
}

void LightObj_Free(LightObj *light)
{
	if (light) {
		RemLList(light, light->position);
		free(light);
	}
}

void LightsInRadius(const vec3_t position, float unused)
{
	int x, z, cellX, cellZ;
	float delta[4];
	LightObj *p;
	ColoredLight *owner;

	g_numRGBconsidered = 0;
	RGBList_Clear();
	LListXZ(position, &cellX, &cellZ);
	for (z = cellZ - 1; z <= cellZ + 1; z++) {
		if (z < 0 || z >= LLIST_SIZE)
			continue;
		for (x = cellX - 1; x <= cellX + 1; x++) {
			if (x < 0 || x >= LLIST_SIZE)
				continue;
			p = LListHeadXZ(x, z);
			while (p) {
				owner = p->owner;
				DeltaVec(delta, position, p->position);
				if (delta[3] < owner->radius) {
					g_numRGBconsidered++;
					RGBList_Add(p, delta[3], owner->radius);
				}
				p = FindLListNext(p);
			}
		}
	}
}

void LListFreeAll(void)
{
}
