#include <math.h>
#include <string.h>
#include <stddef.h>
#include <stdlib.h>
#include "model.h"
#include "anim.h"
#include "d6alloc.h"
#include "deep6.h"
#include "events.h"
#include "monant.h"
#include "objext.h"
#include "pmodel.h"
#include "propefx.h"
#include "rotobj.h"
#include "sprite.h"
#include "vector.h"
#include "winmain.h"
#include "graphobj.h"

extern int Random(int);

void GraphObj_CalcAttachObj(GraphObj *, int, GraphObj *);
void GraphObj_FreeAnimTextures(GraphObj *);
GraphObj *gObjectHiLite = NULL;

GraphObj *GraphObj_Create(Model *model)
{
	GraphObj *obj = D6calloc(1, sizeof(*obj));
	int i, count;

	obj->kind = GRAPHOBJ_MODEL;
	obj->frame = 0;
	obj->tileX = -1;
	obj->tileY = -1;
	obj->leaf = -1;
	obj->area = -1;
	obj->next = NULL;
	obj->visible = 1;
	obj->flags = OBJF_SELECT;
	obj->model = model;
	obj->position[0] = obj->position[1] = obj->position[2] = 0;
	Mat3_Identity(obj->basis);
	obj->rotation[0] = obj->rotation[1] = obj->rotation[2] = 0;
	obj->type = OBJTYPE_PROP;
	obj->objID = 0;
	obj->oPrev = NULL;
	obj->oNext = NULL;
	obj->velocity = 0;
	obj->physFlags = 0;
	obj->link = NULL;
	obj->pushNext = NULL;
	obj->parent = NULL;
	obj->attachments = NULL;
	if (model->nAttachments > 0)
		obj->attachments = D6calloc(model->nAttachments, sizeof(*obj->attachments));
	obj->curTransform = -1;
	obj->visibility = NULL;
	if (model->parts->nGroups > 0) {
		obj->visibility = D6malloc(model->parts->nGroups);
		obj->visibility[0] = 1;
		for (i = 1; i < model->parts->nGroups; i++)
			obj->visibility[i] = 0;
	}
	obj->helmData = NULL;
	obj->ambient = MAX_SHADE;
	obj->brightness = 0;
	obj->shadow = SHADOW_NONE;
	obj->rot = NULL;
	obj->ext = NULL;
	obj->emitter = -1;
	obj->nAnimTextures = 0;
	obj->animFrames = NULL;
	count = Model_NumberOfModelAnimTextures(obj->model);
	if (count > 0) {
		obj->nAnimTextures = count;
		obj->animFrames = D6calloc(count, sizeof(*obj->animFrames));
	}
	return obj;
}

void GraphObj_Rotate(GraphObj *obj, vec3_t d)
{
	VectorAdd(obj->rotation, d, obj->rotation);
	GraphObj_UpdateMatrix(obj);
}

void GraphObj_UpdateMatrix(GraphObj *obj)
{
	Mat3_Identity(obj->basis);
	Mat3_RotateY(obj->basis, (int)obj->rotation[1]);
	Mat3_RotateZ(obj->basis, (int)obj->rotation[2]);
	Mat3_RotateX(obj->basis, (int)obj->rotation[0]);
}

void GraphObj_Translate(GraphObj *obj, vec3_t delta)
{
	Vec3_MulMat3(delta, obj->basis);
	Vec3_AddVec3(obj->position, delta);
}

void GraphObj_Free(GraphObj *obj)
{
	if (gObjectHiLite == obj)
		gObjectHiLite = 0;
	RemoveMonAnt(obj);
	RemovePropAnimAnt(obj);
	RemovePropSFX(obj);
	if (obj->emitter != -1)
		PropEFX_DestroyEmitter(&obj->emitter);
	GraphObj_FreeAnimTextures(obj);
	if (obj->ext) {
		ObjExt_Free(obj->ext);
		obj->ext = 0;
	}
	if (obj->rot) {
		FreeRotObject(obj);
		obj->rot = 0;
	}
	if (obj->helmData)
		free(obj->helmData);
	if (obj->attachments)
		free(obj->attachments);
	if (obj->visibility)
		free(obj->visibility);
	free(obj);
}

u8 GraphObj_Visible(GraphObj *obj)
{
	return 1;
}

void GraphObj_AttachObject(GraphObj *obj, u8 slot, GraphObj *child)
{
	if (slot < obj->model->nAttachments)
		obj->attachments[slot] = child;
}

int GraphObj_ValidAttach(GraphObj *obj, u8 slot)
{
	if (slot < obj->model->nAttachments &&
	    obj->model->attachments[slot].nFrames > 0)
		return 1;
	return 0;
}

void GraphObj_UnAttachObject(GraphObj *obj, u8 slot)
{
	if (slot < obj->model->nAttachments) {
		GraphObj_CalcAttachObj(obj, slot, obj->attachments[slot]);
		obj->attachments[slot] = 0;
	}
}

void GraphObj_HidePolys(GraphObj *obj, u8 index, u8 flag)
{
	if (index < obj->model->parts->nGroups)
		obj->visibility[index] = flag;
}

static float ResolveArcSinCos(float sine_angle, float cosine_angle)
{
	float direct = fabs(cosine_angle - sine_angle);
	float inverse = fabs(cosine_angle + sine_angle);
	float supplement = fabs(cosine_angle - (-sine_angle + 3.141592653589793));
	float angle;

	if (direct < supplement) {
		if (direct < inverse)
			angle = cosine_angle;
		else
			angle = -cosine_angle;
	} else {
		if (supplement < inverse)
			angle = cosine_angle;
		else
			angle = -cosine_angle;
	}
	return angle;
}

static void MatrixToRotations(mat3_t matrix, vec3_t out)
{
	float value, sine, cosine, cosZ, zSine;

	zSine = asin(matrix[0][1]);
	cosZ = cos(zSine);
	value = matrix[1][1] / cosZ;
	if (value > 1.0)
		value = 1.0;
	if (value < -1.0)
		value = -1.0;
	cosine = acos(value);
	value = -matrix[2][1] / cosZ;
	if (value > 1.0)
		value = 1.0;
	if (value < -1.0)
		value = -1.0;
	sine = asin(value);
	out[0] = ResolveArcSinCos(sine, cosine);
	value = matrix[0][0] / cosZ;
	if (value > 1.0)
		value = 1.0;
	if (value < -1.0)
		value = -1.0;
	cosine = acos(value);
	value = -matrix[0][2] / cosZ;
	if (value > 1.0)
		value = 1.0;
	if (value < -1.0)
		value = -1.0;
	sine = asin(value);
	out[1] = ResolveArcSinCos(sine, cosine);
	value = matrix[1][1] / cos(out[0]);
	if (value > 1.0)
		value = 1.0;
	if (value < -1.0)
		value = -1.0;
	out[2] = ResolveArcSinCos(zSine, acos(value));
}

void GraphObj_ApplyFrameTransforms(GraphObj *obj, vec3_t out, u8 mask)
{
	int index = obj->frame;
	vec3_t t;
	mat3_t rot;

	VectorCopy(obj->model->parts->frames[index].translation, t);
	if (mask & 1)
		t[0] = 0;
	if (mask & 2)
		t[1] = 0;
	if (mask & 4)
		t[2] = 0;
	Vec3_MulMat3Copy(t, obj->basis, out);
	Mat3_Identity(rot);
	Mat3_RotateY(rot, (int)obj->model->parts->frames[index].rotation[1]);
	Mat3_RotateZ(rot, (int)obj->model->parts->frames[index].rotation[2]);
	Mat3_RotateX(rot, (int)obj->model->parts->frames[index].rotation[0]);
	Mat3_MulMat3(obj->basis, rot);
}

void GraphObj_CalcAttachObj(GraphObj *obj, int index, GraphObj *child)
{
	Attachment *slot;
	int frame;
	vec3_t delta;

	frame = obj->frame;
	slot = &obj->model->attachments[index];
	Vec3_MulMat3Copy(slot->translations[obj->model->tranRotIdx[frame]],
	    obj->basis, delta);
	Vec3_AddVec3Copy(obj->position, delta, child->position);
	Mat3_MulMat3Copy(obj->basis, slot->rotations[obj->model->tranRotIdx[frame]],
	    child->basis);
	MatrixToRotations(child->basis, child->rotation);
}

void GraphObj_CalcAttachBase(GraphObj *obj, int index, vec3_t out)
{
	Attachment *slot;
	vec3_t delta;
	int frame = obj->frame;

	slot = &obj->model->attachments[index];
	Vec3_MulMat3Copy(slot->translations[obj->model->tranRotIdx[frame]],
	    obj->basis, delta);
	Vec3_AddVec3Copy(obj->position, delta, out);
}

void GraphObj_CalcAttachPos(GraphObj *obj, int index, vec3_t pos, vec3_t angles, mat3_t out)
{
	Attachment *slot;
	int frame;
	vec3_t v;

	frame = obj->frame;
	slot = &obj->model->attachments[index];
	Vec3_MulMat3Copy(slot->translations[obj->model->tranRotIdx[frame]], obj->basis, v);
	Vec3_AddVec3Copy(obj->position, v, pos);
	Mat3_MulMat3Copy(obj->basis, slot->rotations[obj->model->tranRotIdx[frame]], out);
	MatrixToRotations(out, angles);
}

void GraphObj_SetOrigin(GraphObj *obj, int origin)
{
	vec3_t point, pos;
	mat3_t inverse, old;
	vec4_t d;
	Model *model;

	if (origin < -1 || origin >= obj->model->nAttachments)
		D6Err("DEEP6: SETORIGIN TO NON-EXISTANT ATTACHMENT POINT");
	obj->curTransform = origin;
	model = obj->model;
	if (model->attachments[origin].nFrames > 0) {
		VectorCopy(obj->position, pos);
		memcpy(old, obj->basis, sizeof(old));
		Mat3_TransposeCopy(model->attachments[obj->curTransform].rotations, inverse);
		Mat3_MulMat3(obj->basis, inverse);
		Vec3_MulMat3Copy(model->attachments[obj->curTransform].translations, obj->basis, point);
		Vec3_SubVec3(obj->position, point);
		DeltaVec(d, obj->position, pos);
		Vec3_AddVec3(pos, d);
		VectorCopy(pos, obj->position);
		memcpy(obj->basis, old, sizeof(old));
	}
}

void GraphObj_CalcCollBase(GraphObj *obj, vec3_t point)
{
	VectorCopy(point, obj->collBase);
	obj->collBase[1] += obj->model->height;
}

void GraphObj_SetCenterRot(GraphObj *obj, vec3_t rotation, vec3_t center)
{
	vec3_t offset;

	VectorCopy(rotation, obj->rotation);
	GraphObj_UpdateMatrix(obj);
	Vec3_MulMat3Copy(obj->model->boundCenter, obj->basis, offset);
	Vec3_SubVec3Copy(center, offset, obj->position);
}

void GraphObj_Draw(GraphObj *obj, Camera *camera)
{
	if (obj->kind == GRAPHOBJ_MODEL)
		Model_Draw(obj->model, camera, obj);
	else if (obj->kind == GRAPHOBJ_SPRITE)
		Sprite_Draw((Sprite *)obj, camera);
	else if (obj->kind == GRAPHOBJ_PMODEL)
		PModel_Draw((PModel *)obj, camera);
}

void GraphObj_SetTL(GraphObj *obj, int level)
{
	if (level < 0)
		level = 0;
	else if (level > TL_INVISIBLE)
		level = TL_INVISIBLE;
	obj->flags = (obj->flags & OBJF_FLAGS) | (level << OBJF_TLSHIFT);
}

int GraphObj_GetTL(GraphObj *obj)
{
	return (obj->flags & ~OBJF_FLAGS) >> OBJF_TLSHIFT;
}

void GraphObj_FreeAnimTextures(GraphObj *obj)
{
	if (obj->animFrames) {
		free(obj->animFrames);
		obj->animFrames = 0;
	}
	obj->nAnimTextures = 0;
}

void GraphObj_InitAnimTextures(GraphObj *obj)
{
	int n;

	obj->nAnimTextures = 0;
	obj->animFrames = 0;
	n = Model_NumberOfModelAnimTextures(obj->model);
	if (n > 0) {
		obj->nAnimTextures = n;
		obj->animFrames = D6calloc(n, sizeof(*obj->animFrames));
	}
}

void GraphObj_RandomAnimTextures(GraphObj *obj)
{
	Part *part;
	TextureAnim *tex;
	int index = 0;
	i16 *frame;

	for (part = obj->model->parts; part; part = part->next) {
		for (tex = part->animations; tex; tex = tex->next) {
			frame = &obj->animFrames[index];
			*frame = Random(tex->anim->nFrames);
			index++;
		}
	}
}

void GraphObj_UpdateAnimTextures(GraphObj *obj)
{
	Part *part;
	TextureAnim *tex;
	int index;
	i16 *frame;

	if (obj && obj->nAnimTextures) {
		index = 0;
		for (part = obj->model->parts; part; part = part->next) {
			for (tex = part->animations; tex; tex = tex->next) {
				frame = &obj->animFrames[index];
				(*frame)++;
				if (*frame >= tex->anim->nFrames)
					*frame = 0;
				index++;
			}
		}
	}
}
