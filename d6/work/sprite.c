#include <stdlib.h>
#include "camera.h"
#include "graphobj.h"
#include "anim.h"
#include "d6alloc.h"
#include "model.h"
#include "mpoly.h"
#include "vector.h"
#include "sprite.h"

extern void asm_TriChunkMasked(void), (*chunkPtr)(void);

Sprite *Sprite_Create(Anim *anim, u32 type, float scale)
{
	Sprite *sprite = D6calloc(1, sizeof *sprite);

	sprite->kind = GRAPHOBJ_SPRITE;
	sprite->type = type;
	sprite->anim = anim;
	sprite->scale = scale;
	scale *= 0.5;
	sprite->left = -(anim->bmps->size.width * scale);
	sprite->bottom = -(anim->bmps->size.height * scale);
	sprite->right = anim->bmps->size.width * scale;
	sprite->top = anim->bmps->size.height * scale;
	return sprite;
}

void Sprite_Free(Sprite *sprite)
{
	free(sprite);
}

void Sprite_Animate(Sprite *sprite)
{
	if (++sprite->frame >= sprite->anim->nFrames)
		sprite->frame = 0;
}

static void renderSprite(Sprite *sprite, Camera *camera, mat3_t basis)
{
	int i;
	PolyVert v[4];
	vec3_t left, top, right, delta, bottom;
	Bitmap *frame = &sprite->anim->bmps[sprite->frame];

	Vec3_SubVec3Copy(sprite->position, camera->position, delta);
	if (Vec3_DotProduct(delta, basis[2]) <= 0.0)
		return;
	Vec3_MulScalarCopy(basis[0], sprite->left, left);
	Vec3_MulScalarCopy(basis[0], sprite->right, right);
	Vec3_MulScalarCopy(basis[1], sprite->top, top);
	Vec3_MulScalarCopy(basis[1], sprite->bottom, bottom);
	v[0].v[0] = sprite->position[0] + top[0] + left[0];
	v[0].v[1] = sprite->position[1] + top[1] + left[1];
	v[0].v[2] = sprite->position[2] + top[2] + left[2];
	v[1].v[0] = sprite->position[0] + top[0] + right[0];
	v[1].v[1] = sprite->position[1] + top[1] + right[1];
	v[1].v[2] = sprite->position[2] + top[2] + right[2];
	v[2].v[0] = sprite->position[0] + bottom[0] + right[0];
	v[2].v[1] = sprite->position[1] + bottom[1] + right[1];
	v[2].v[2] = sprite->position[2] + bottom[2] + right[2];
	v[3].v[0] = sprite->position[0] + bottom[0] + left[0];
	v[3].v[1] = sprite->position[1] + bottom[1] + left[1];
	v[3].v[2] = sprite->position[2] + bottom[2] + left[2];
	v[0].v[4] = v[0].v[3] = 0;
	v[1].v[3] = frame->size.width - 1;
	v[1].v[4] = 0;
	v[2].v[3] = frame->size.width - 1;
	v[2].v[4] = frame->size.height - 1;
	v[3].v[3] = 0;
	v[3].v[4] = frame->size.height - 1;
	for (i = 0; i < 4; i++)
		Camera_TransformVert(camera, v[i].v, v[i].v);
	gCurGraphObj = NULL;
	chunkPtr = asm_TriChunkMasked;
	clipDrawPoly(v, 4, frame, camera, 0, 31, CLIPF_FAR, 0, 0);
}

void Sprite_Draw(Sprite *sprite, Camera *camera)
{
	mat3_t basis;

	switch (sprite->type) {
	case SPR_VP_PARALLEL:
		Mat3_Copy(basis, camera->basis);
		break;
	case SPR_ORIENTED:
		Mat3_Identity(basis);
		Mat3_RotateY(basis, (int)sprite->rotation[1]);
		Mat3_RotateZ(basis, (int)sprite->rotation[2]);
		Mat3_RotateX(basis, (int)sprite->rotation[0]);
		break;
	case SPR_VP_PARALLEL_UPRIGHT:
		if (camera->basis[2][2] > 0.999848 || camera->basis[2][2] < -0.999848)
			return;
		basis[1][0] = 0;
		basis[1][1] = 1;
		basis[1][2] = 0;
		basis[0][0] = camera->basis[0][0];
		basis[0][1] = 0;
		basis[0][2] = camera->basis[0][2];
		Vec3_Normalize(basis[0]);
		Vec3_CrossProduct(basis[0], basis[1], basis[2]);
		break;
	default:
		return;
	}
	renderSprite(sprite, camera, basis);
}
