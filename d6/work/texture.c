#include "bspfile.h"
#include "camera.h"
#include "globals.h"
#include "vector.h"
#include "texture.h"

float mdists[3] = {0.8f, 0.275f, 0.1375f};
float vp_mipscale = 2.5f, sc_mipscale = 2.5f;

void RotateNormal(const Camera *camera, const vec3_t normal, vec3_t out)
{
	mat3_t transpose;

	Mat3_TransposeCopy(camera->basis, transpose);
	Vec3_MulMat3Copy(normal, transpose, out);
}

extern void asm_transform_vec(const float *, float *);
extern void asm_rotate_vec(const float *, float *, float [3][3]);

void Tex_CalcGradients(const texinfo_t *tex, mat3_t out, Camera *camera, unsigned mip)
{
	vec3_t p, u, v;

	asm_transform_vec(tex->point, p);
	asm_rotate_vec(tex->vecs[0], u, camera->transpose);
	asm_rotate_vec(tex->vecs[1], v, camera->transpose);

	switch (mip) {
	case 0:
		break;
	case 1:
		VectorScale(u, 2.0f, u);
		VectorScale(v, 2.0f, v);
		break;
	case 2:
		VectorScale(u, 4.0f, u);
		VectorScale(v, 4.0f, v);
		break;
	case 3:
		VectorScale(u, 8.0f, u);
		VectorScale(v, 8.0f, v);
		break;
	}

	p[0] *= camera->scale;
	u[0] *= camera->scale;
	v[0] *= camera->scale;
	p[1] *= -camera->scale;
	u[1] *= -camera->scale;
	v[1] *= -camera->scale;

	CrossProduct(p, v, out[0]);
	CrossProduct(u, p, out[1]);
	CrossProduct(v, u, out[2]);
}

void Tex_CalcModelGradients(BSPFile *bsp, const texinfo_t *tex, mat3_t out, Camera *camera, const dmodel_t *model, unsigned mip)
{
	BSPEntity *e;
	vec3_t u, p, v, point;
	mat3_t rotation;

	e = &bsp->entities[model->entity];
	if (e->type == ENTTYPE_ROTATE) {
		Identity(rotation);
		switch (e->axis) {
		case AXIS_X:
			Mat3_RotateX(rotation, e->angle);
			break;
		case AXIS_Y:
			Mat3_RotateY(rotation, e->angle);
			break;
		case AXIS_Z:
			Mat3_RotateZ(rotation, e->angle);
			break;
		}

		asm_rotate_vec(tex->vecs[0], u, rotation);
		asm_rotate_vec(tex->vecs[1], v, rotation);
		VectorSubtract(tex->point, e->pivot, point);
		asm_rotate_vec(point, point, rotation);
		VectorAdd(point, e->pivot, point);
	} else {
		VectorAdd(tex->point, model->origin, point);
		VectorCopy(tex->vecs[0], u);
		VectorCopy(tex->vecs[1], v);
	}

	asm_transform_vec(point, p);
	asm_rotate_vec(u, u, camera->transpose);
	asm_rotate_vec(v, v, camera->transpose);

	switch (mip) {
	case 0:
		break;
	case 1:
		VectorScale(u, 2.0f, u);
		VectorScale(v, 2.0f, v);
		break;
	case 2:
		VectorScale(u, 4.0f, u);
		VectorScale(v, 4.0f, v);
		break;
	case 3:
		VectorScale(u, 8.0f, u);
		VectorScale(v, 8.0f, v);
		break;
	}

	p[0] *= camera->scale;
	u[0] *= camera->scale;
	v[0] *= camera->scale;
	p[1] *= -camera->scale;
	u[1] *= -camera->scale;
	v[1] *= -camera->scale;

	CrossProduct(p, v, out[0]);
	CrossProduct(u, p, out[1]);
	CrossProduct(v, u, out[2]);
}

void Tex_ScaleVecs(BSPFile *bsp, float scale)
{
	int i;
	texinfo_t *tex;

	for (i = 0; i < bsp->numtexinfo; i++) {
		tex = &bsp->texinfo[i];
		tex->vecs[0][0] *= scale;
		tex->vecs[0][1] *= scale;
		tex->vecs[0][2] *= scale;
		tex->vecs[1][0] *= scale;
		tex->vecs[1][1] *= scale;
		tex->vecs[1][2] *= scale;
	}
}

int GetMipLevel(float scale)
{
	int lmiplevel;

	if (scale >= mdists[0])
		lmiplevel = 0;
	else if (scale >= mdists[1])
		lmiplevel = 1;
	else if (scale >= mdists[2])
		lmiplevel = 2;
	else
		lmiplevel = MIPLEVELS - 1;

	if (gNoHighDetail) {
		if (gNoHighDetail == 2) {
			if (++lmiplevel > MIPLEVELS - 1)
				lmiplevel = MIPLEVELS - 1;
		} else if (gNoHighDetail == 1 && lmiplevel == 0)
			lmiplevel = 1;
	}

	return lmiplevel;
}

void CalcMipDists(Camera *camera)
{
	mdists[0] = vp_mipscale * 0.8;
	mdists[1] = vp_mipscale * 0.275;
	mdists[2] = vp_mipscale * 0.1375;
}

void CalcSCMipDists(Camera *camera)
{
	mdists[0] = sc_mipscale * 0.8;
	mdists[1] = sc_mipscale * 0.275;
	mdists[2] = sc_mipscale * 0.1375;
}
