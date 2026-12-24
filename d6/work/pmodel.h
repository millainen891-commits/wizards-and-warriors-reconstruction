#ifndef WW_PMODEL_H
#define WW_PMODEL_H

#include "d6types.h"
#include "mathlib.h"

struct PModel {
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
	Model *model;
	Anim *anim;
	float halfScale;
	int animFrame;
	int drawMode;
};

PModel *PModel_Create(Model *model, Anim *anim, float scale);
void PModel_Free(PModel *p);
void PModel_Draw(PModel *p, Camera *camera);

#endif
