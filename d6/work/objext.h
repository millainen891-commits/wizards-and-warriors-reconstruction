#ifndef WW_OBJEXT_H
#define WW_OBJEXT_H

#include "d6types.h"
#include "item.h"
#include "mathlib.h"

#define OEXT_BOX (0)
#define OEXT_ITEM (2)
#define OEXT_MONSTER (3)

#define MAX_OEXTITEM (10)

struct ObjExt {
	int index;
	int type;
	union {
		ItemSlot item;
		struct {
			int items[MAX_OEXTITEM];
			vec3_t offsets[MAX_OEXTITEM];
		} contents;
		struct {
			int index;
			vec3_t offset;
		} monster;
	};
};

ObjExt *ObjExt_Create(int index, int kind);
void ObjExt_Free(ObjExt *object);
int FindObjExtItem(int id);
void UpdateChestMonster(int index);
void UpdateExtObjects(int index);
void CheckPushyExtObjects(GraphObj *node);

#endif
