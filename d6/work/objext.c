#include <string.h>
#include "graphobj.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "olist.h"
#include "scenload.h"
#include "terrain.h"
#include "vector.h"
#include "objext.h"

ObjExt *ObjExt_Create(int index, int kind)
{
	ObjExt *ext = D6malloc(sizeof(*ext));

	memset(ext, 0, sizeof(*ext));
	ext->index = index;
	ext->type = kind;
	return ext;
}

void ObjExt_Free(ObjExt *object)
{
	if (object)
		free(object);
}

int FindObjExtItem(int id)
{
	int i;
	long j;
	ObjExt *ext;

	for (i = 0; i < gTerrObjN; i++) {
		if (gTerrObjExt[i]) {
			if (gTerrObjExt[i]->type == OEXT_BOX) {
				ext = gTerrObjExt[i];
				for (j = 0; j < MAX_OEXTITEM; j++) {
					if (ext->contents.items[j] == id)
						return i;
				}
			}
		}
	}
	return -1;
}

void UpdateChestMonster(int index)
{
	int id = gTerrObjExt[index]->contents.items[0];

	if (!gMonster[id].active) {
		free(gTerrObjExt[index]);
		gTerrObjExt[index] = 0;
	} else if (!(gMonster[id].flags & MONF_VANISHED)) {
		RemOList(gMonster[id].object, gMonster[id].position);
		VectorCopy(gTerrObj[index]->position, gMonster[id].position);
		Vec3_AddVec3(gMonster[id].position, gTerrObjExt[index]->monster.offset);
		VectorCopy(gTerrObj[index]->rotation, gMonster[id].rotation);
		AddOList(gMonster[id].object, gMonster[id].position);
		GraphObj_CalcCollBase(gMonster[id].object, gMonster[id].position);
		SetMonsterGraphObject(id);
	}
}

void UpdateExtObjects(int index)
{
	long i;
	int child;
	GraphObj *object;

	if (!gTerrObjExt[index])
		return;
	if (gTerrObjExt[index]->type == OEXT_MONSTER) {
		UpdateChestMonster(index);
	} else if (gTerrObjExt[index]->type == OEXT_BOX) {
		for (i = 0; i < MAX_OEXTITEM; i++) {
			child = gTerrObjExt[index]->contents.items[i];
			if (child) {
				object = gTerrObj[child];
				if (object) {
					RemOList(object, object->position);
					Vec3_SubVec3Copy(gTerrObj[index]->position,
					    gTerrObjExt[index]->contents.offsets[i], object->position);
					GraphObj_CalcCollBase(object, object->position);
					Terrain_MoveObject(gTerrain, object, object->position);
					AddOList(object, object->position);
				}
			}
		}
	}
}

void CheckPushyExtObjects(GraphObj *node)
{
	unsigned index;

	while (node) {
		if (node->objID & OBJID_PROP) {
			index = node->objID & OBJID_INDEX;
			if (gTerrObjExt[index])
				UpdateExtObjects(index);
		}
		node = node->pushNext;
	}
}
