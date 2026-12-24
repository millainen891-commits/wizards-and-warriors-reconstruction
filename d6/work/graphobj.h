#ifndef WW_GRAPHOBJ_H
#define WW_GRAPHOBJ_H

#include "d6types.h"
#include "mathlib.h"
#include "bitmap.h"

#define GRAPHOBJ_MODEL (0)
#define GRAPHOBJ_SPRITE (1)
#define GRAPHOBJ_PMODEL (2)

#define TL_87 (1)
#define TL_75 (2)
#define TL_62 (3)
#define TL_50 (4)
#define TL_37 (5)
#define TL_25 (6)
#define TL_12 (7)
#define TL_INVISIBLE (8)
#define TL_ALPHA (9)
#define TL_SHADOW (0x8000)

#define SHADOW_NONE (-1)

#define OBJTYPE_PROP (0)
#define OBJTYPE_TREE (1)
#define OBJTYPE_MONSTER (2)
#define OBJTYPE_ITEM (3)

#define HIDEGROUP_HAIR (1)
#define HIDEGROUP_EYES (5)

#define OBJID_INDEX (0xffff)
#define OBJID_MISSILE (0x02000000)
#define OBJID_SHIPWHEEL (0x04000000)
#define OBJID_PROP (0x08000000)
#define OBJID_ATTACH (0x10000000)
#define OBJID_MONSTER (0x20000000)
#define OBJID_ITEM (0x40000000)

#define OBJF_NOPHYSICS (0x0001)
#define OBJF_SELECT (0x0002)
#define OBJF_DEEPHULL (0x0004)
#define OBJF_LATCHED (0x0008)
#define OBJF_SKIPPHYSICS (0x0010)
#define OBJF_FIXED (0x0020)
#define OBJF_STACKED (0x0040)
#define OBJF_STATIC (0x0080)
#define OBJF_POINTLIT (0x0100)
#define OBJF_FULLBRIGHT (0x0200)
#define OBJF_ALPHA (0x0400)
#define OBJF_SHADOW (0x0800)
#define OBJF_FLAGS (0x0fff)
#define OBJF_TLSHIFT (12)

#define PHYSF_ONGROUND (0x01)
#define PHYSF_JUMPING (0x02)
#define PHYSF_JUMP (0x04)
#define PHYSF_WALL (0x08)
#define PHYSF_FLOATING (0x10)
#define PHYSF_SLOPE (0x20)
#define PHYSF_JUMPUP (0x40)
#define PHYSF_ENTITY (0x80)

#define SPR_VP_PARALLEL (0)
#define SPR_VP_PARALLEL_UPRIGHT (1)
#define SPR_ORIENTED (2)

struct Sprite {
	u8 kind;
	GraphObj *next;
	vec3_t position;
	vec3_t rotation;
	int frame;
	i16 tileX;
	i16 tileY;
	i16 leaf;
	i16 area;
	u32 type;
	float scale;
	Anim *anim;
	float left;
	float right;
	float top;
	float bottom;
};

struct GraphObj {
	u8 kind;
	GraphObj *next;
	vec3_t position;
	vec3_t rotation;
	int frame;
	i16 tileX;
	i16 tileY;
	i16 leaf;
	i16 area;
	mat3_t basis;
	vec3_t collBase;
	GraphObj **attachments;
	int curTransform;
	u8 *visibility;
	Model *model;
	int type;
	u32 objID;
	u16 flags;
	float velocity;
	u8 physFlags;
	u8 visible;
	i8 shadow;
	GraphObj *oPrev;
	GraphObj *oNext;
	GraphObj *link;
	GraphObj *pushNext;
	GraphObj *parent;
	HelmData *helmData;
	i8 ambient;
	i8 brightness;
	i16 nAnimTextures;
	i16 *animFrames;
	RotObj *rot;
	ObjExt *ext;
	i16 emitter;
};

extern GraphObj *gObjectHiLite;

GraphObj *GraphObj_Create(Model *model);
void GraphObj_Rotate(GraphObj *obj, vec3_t d);
void GraphObj_UpdateMatrix(GraphObj *obj);
void GraphObj_Free(GraphObj *obj);
void GraphObj_AttachObject(GraphObj *obj, u8 slot, GraphObj *child);
int GraphObj_ValidAttach(GraphObj *obj, u8 slot);
void GraphObj_UnAttachObject(GraphObj *obj, u8 slot);
void GraphObj_HidePolys(GraphObj *obj, u8 index, u8 flag);
void GraphObj_CalcAttachBase(GraphObj *obj, int index, vec3_t out);
void GraphObj_SetOrigin(GraphObj *obj, int origin);
void GraphObj_CalcCollBase(GraphObj *obj, vec3_t point);
void GraphObj_SetCenterRot(GraphObj *obj, vec3_t rotation, vec3_t center);
void GraphObj_SetTL(GraphObj *obj, int level);
int GraphObj_GetTL(GraphObj *obj);
void GraphObj_RandomAnimTextures(GraphObj *obj);
void GraphObj_UpdateAnimTextures(GraphObj *obj);

#endif
