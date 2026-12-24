#include <stdlib.h>
#include <stddef.h>
#include "anim.h"
#include "camera.h"
#include "cardctrl.h"
#include "d6alloc.h"
#include "globals.h"
#include "mpoly.h"
#include "vector.h"
#include "graphobj.h"
#include "poly.h"
#include "pmodel.h"

extern void asm_TriChunkMasked(void);
extern void asm_TriChunkTL75M(void), asm_TriChunkTL75M_555(void);
extern void asm_TriChunkTL50M(void), asm_TriChunkTL50M_555(void);
extern void asm_TriChunkTL25M(void), asm_TriChunkTL25M_555(void);
extern void asm_TriChunkAlpha(void), asm_TriChunkAlpha_555(void);
extern void asm_TriChunkTranslucent(void), asm_TriChunkTranslucent_555(void);
extern vec3_t gTransformed[MAX_MODEL_VERTS];

PModel *PModel_Create(Model *model, Anim *anim, float scale)
{
	PModel *p = D6calloc(1, sizeof *p);

	p->anim = anim;
	p->model = model;
	p->halfScale = scale * 0.5f;
	return p;
}

void PModel_Free(PModel *p)
{
	free(p);
}

void PModel_Draw(PModel *p, Camera *camera)
{
	int i, j, n;
	PartPath *run;
	CardTexture *texture;
	Part *part;
	mat3_t basis;
	vec3_t center, point, offset;
	Bitmap *bitmap;
	PartFrame *frame;
	PolyVert quad[4];

	part = p->model->parts;
	bitmap = p->anim->bmps;
	quad[0].v[3] = 0;
	quad[0].v[4] = 0;
	quad[1].v[3] = bitmap->size.width - 1;
	quad[1].v[4] = 0;
	quad[2].v[3] = bitmap->size.width - 1;
	quad[2].v[4] = bitmap->size.height - 1;
	quad[3].v[3] = 0;
	quad[3].v[4] = bitmap->size.height - 1;
	Mat3_MulMat3Copy(camera->transpose, p->basis, basis);
	Vec3_SubVec3Copy(p->position, camera->position, offset);
	Vec3_MulMat3(offset, camera->transpose);
	frame = &part->frames[p->frame];
	n = 0;
	for (i = 0; i < part->nPaths; i++) {
		run = &frame->paths[i];
		point[0] = run->x;
		point[1] = run->y;
		point[2] = run->z;
		for (j = 0; j < part->nPathPoints[i]; j++) {
			if (point[0] < 0.1 && point[0] > -0.1 &&
			    point[1] < 0.1 && point[1] > -0.1 &&
			    point[2] < 0.1 && point[2] > -0.1) {
				gTransformed[n][0] = 0;
				gTransformed[n][1] = 0;
				gTransformed[n][2] = 0;
			} else {
				Vec3_MulMat3Copy(point, basis, gTransformed[n]);
				Vec3_AddVec3(gTransformed[n], offset);
			}
			if (j < part->nPathPoints[i] - 1) {
				VectorAdd(point, run->delta[j], point);
				n++;
			}
		}
		n++;
	}
	for (i = 0; i < part->nPoints; i++) {
		VectorCopy(gTransformed[i], center);
		if (center[2] < 32.0)
			continue;
		quad[0].v[0] = center[0] - p->halfScale;
		quad[0].v[1] = center[1] + p->halfScale;
		quad[0].v[2] = center[2];
		quad[1].v[0] = center[0] + p->halfScale;
		quad[1].v[1] = center[1] + p->halfScale;
		quad[1].v[2] = center[2];
		quad[2].v[0] = center[0] + p->halfScale;
		quad[2].v[1] = center[1] - p->halfScale;
		quad[2].v[2] = center[2];
		quad[3].v[0] = center[0] - p->halfScale;
		quad[3].v[1] = center[1] - p->halfScale;
		quad[3].v[2] = center[2];
		gCurGraphObj = 0;
		if (!g_CardFlag) {
			switch (p->drawMode) {
			case DRAWMODE_MASKED:
				chunkPtr = asm_TriChunkMasked;
				break;
			case DRAWMODE_TL75:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTL75M;
				else
					chunkPtr = asm_TriChunkTL75M_555;
				break;
			case DRAWMODE_TL50:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTL50M;
				else
					chunkPtr = asm_TriChunkTL50M_555;
				break;
			case DRAWMODE_TL25:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTL25M;
				else
					chunkPtr = asm_TriChunkTL25M_555;
				break;
			case DRAWMODE_ALPHA:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkAlpha;
				else
					chunkPtr = asm_TriChunkAlpha_555;
				break;
			case DRAWMODE_TRANSLUCENT:
				if (!gTLSwitch)
					chunkPtr = asm_TriChunkTranslucent;
				else
					chunkPtr = asm_TriChunkTranslucent_555;
				break;
			}
			clipDrawPoly(quad, 4, &p->anim->bmps[(p->animFrame + i) % p->anim->nFrames],
			    camera, 0, 31, CLIPF_NEAR | CLIPF_FAR, 0, 0);
		} else {
			texture = &p->anim->textures[(p->animFrame + i) % p->anim->nFrames];
			if (texture == NULL)
				return;
			switch (p->drawMode) {
			case DRAWMODE_MASKED: s_TransFlag = 0; break;
			case DRAWMODE_TL75: s_TransFlag = TL_75; break;
			case DRAWMODE_TL50: s_TransFlag = TL_50; break;
			case DRAWMODE_TL25: s_TransFlag = TL_25; break;
			case DRAWMODE_ALPHA: s_TransFlag = TL_ALPHA; break;
			case DRAWMODE_TRANSLUCENT: s_TransFlag = 0; break;
			}
			clipDrawPoly(quad, 4, &p->anim->bmps[(p->animFrame + i) % p->anim->nFrames],
			    camera, POLYF_MASKED | POLYF_DOUBLESIDED, 31, CLIPF_NEAR | CLIPF_FAR, texture, 0);
			s_TransFlag = 0;
		}
	}
}
