#include <math.h>
#include "cardctrl.h"
#include "frustum.h"
#include "texture.h"
#include "vector.h"
#include "camera.h"

void Camera_InitZBuf(Camera *camera, Canvas *canvas, const vec3_t pos,
	Size size, Point origin)
{
	float width, height, left, top;

	camera->canvas = canvas;
	VectorCopy(pos, camera->position);
	camera->angle[0] = camera->angle[1] = camera->angle[2] = 0.0f;
	camera->waterHeight = 0.0f;
	Mat3_Identity(camera->basis);
	Mat3_Identity(camera->transpose);
	camera->depth = Canvas_Create16(canvas->size);
	if (g_CardFlag) {
		width = floor(size.width * g_CardResScale + 0.5f);
		height = floor(size.height * g_CardResScale + 0.5f);
		left = floor(origin.x * g_CardResScale + 0.5f);
		top = floor(origin.y * g_CardResScale + 0.5f);
		camera->width = width;
		camera->height = height;
		camera->x = left;
		camera->y = top;
	} else {
		camera->width = size.width;
		camera->height = size.height;
		camera->x = origin.x;
		camera->y = origin.y;
	}
	InitFrustum(camera, 2.0f);
	SetUpFrustum(camera);
	CalcMipDists(camera);
}

void Camera_Init(Camera *camera, Canvas *canvas, const vec3_t pos, Size size, Point origin)
{
	float width, height, left, top;

	camera->canvas = canvas;
	VectorCopy(pos, camera->position);
	camera->angle[0] = camera->angle[1] = camera->angle[2] = 0.0f;
	camera->waterHeight = 0.0f;
	Mat3_Identity(camera->basis);
	Mat3_Identity(camera->transpose);
	camera->depth = 0;
	if (g_CardFlag) {
		width = floor(size.width * g_CardResScale + 0.5f);
		height = floor(size.height * g_CardResScale + 0.5f);
		left = floor(origin.x * g_CardResScale + 0.5f);
		top = floor(origin.y * g_CardResScale + 0.5f);
		camera->width = width;
		camera->height = height;
		camera->x = left;
		camera->y = top;
	} else {
		camera->width = size.width;
		camera->height = size.height;
		camera->x = origin.x;
		camera->y = origin.y;
	}
	InitFrustum(camera, 2.0f);
	SetUpFrustum(camera);
	CalcMipDists(camera);
}

void Camera_UpdateFrustum(Camera *camera)
{
	const Rect *clip = &camera->canvas->clip;
	float width, height, left, top;

	camera->width = clip->right - clip->left;
	camera->height = clip->bottom - clip->top;
	camera->x = clip->left;
	camera->y = clip->top;
	if (g_CardFlag) {
		width = floor(camera->width * g_CardResScale + 0.5f);
		height = floor(camera->height * g_CardResScale + 0.5f);
		left = floor(camera->x * g_CardResScale + 0.5f);
		top = floor(camera->y * g_CardResScale + 0.5f);
		camera->width = width;
		camera->height = height;
		camera->x = left;
		camera->y = top;
	}
	InitFrustum(camera, 2.0f);
	SetUpFrustum(camera);
	CalcMipDists(camera);
}

void Camera_Rotate(Camera *camera, const vec3_t delta)
{
	VectorAdd(delta, camera->angle, camera->angle);
	Camera_UpdateMatrix(camera);
}

void Camera_UpdateMatrix(Camera *camera)
{
	Mat3_Identity(camera->basis);
	Mat3_RotateY(camera->basis, (int)camera->angle[1]);
	Mat3_RotateZ(camera->basis, (int)camera->angle[2]);
	Mat3_RotateX(camera->basis, (int)camera->angle[0]);
	Mat3_TransposeCopy(camera->basis, camera->transpose);
}

void Camera_RotateX(Camera *camera, int angle)
{
	camera->angle[0] += angle;
	Camera_UpdateMatrix(camera);
}

void Camera_RotateY(Camera *camera, int angle)
{
	camera->angle[1] += angle;
	Camera_UpdateMatrix(camera);
}

void Camera_RotateZ(Camera *camera, int angle)
{
	camera->angle[2] += angle;
	Camera_UpdateMatrix(camera);
}

void Camera_Translate(Camera *camera, vec3_t delta)
{
	Vec3_MulMat3(delta, camera->basis);
	Vec3_AddVec3(camera->position, delta);
}

void Camera_PointAt(Camera *camera, const vec3_t target, unsigned unused)
{
	vec3_t d;
	float scale;
	vec2_t horizontal;

	Vec3_SubVec3Copy(target, camera->position, d);
	Vec3_Normalize(d);
	scale = 1.0 / sqrt(d[2]*d[2] + d[0]*d[0]);
	horizontal[1] = d[2] * scale;
	horizontal[0] = d[0] * scale;
	VectorCopy(d, camera->basis[2]);
	camera->basis[0][0] = horizontal[1];
	camera->basis[0][1] = 0.0f;
	camera->basis[0][2] = -horizontal[0];
	Vec3_CrossProduct(camera->basis[2], camera->basis[0],
	    camera->basis[1]);
	Mat3_TransposeCopy(camera->basis, camera->transpose);
}

void Camera_ProjectVert(Camera *camera, const vec3_t v, vec2_t out)
{
	float iz;

	iz = 1.0f / v[2];
	out[0] = v[0] * iz * camera->scale + camera->center[0];
	out[1] = camera->center[1] - v[1] * iz * camera->scale;
}

void Camera_ProjectVert3(Camera *camera, const vec3_t v, vec3_t out)
{
	out[2] = 1.0f / v[2];
	out[0] = v[0] * out[2] * camera->scale + camera->center[0];
	out[1] = camera->center[1] - v[1] * out[2] * camera->scale;
}

void Camera_ProjectVert3_jp(Camera *camera, const vec3_t v, vec3_t out)
{
	int i;

	out[2] = 1.0f / v[2];
	out[0] = v[0] * out[2] * camera->scale + camera->center[0];
	out[1] = camera->center[1] - v[1] * out[2] * camera->scale;
	for (i = 0; i < 2; i++) {
		if (fabs(out[i] - (int)out[i]) < 0.01)
			out[i] -= 0.1f;
	}
}

void Camera_ProjectVertD3D(Camera *camera, const vec3_t v, vec3_t out)
{
	float iz;
	float z = v[2];

	iz = 1 / z;
	out[0] = v[0] * iz * camera->scale + camera->center[0];
	out[1] = camera->center[1] - v[1] * iz * camera->scale;
	out[2] = v[2];
}

void Camera_TransformVert(Camera *camera, const vec3_t v, vec3_t out)
{
	vec3_t local;

	VectorCopy(v, local);
	Vec3_SubVec3(local, camera->position);
	Vec3_MulMat3Copy(local, camera->transpose, out);
}

void Camera_UnTransformVert(Camera *camera, const vec3_t v, vec3_t out)
{
	vec3_t local;

	VectorCopy(v, local);
	Vec3_MulMat3Copy(local, camera->basis, out);
	Vec3_AddVec3(out, camera->position);
}

void Camera_ChangeFOV(Camera *camera, float fov)
{
	InitFrustum(camera, fov);
	SetUpFrustum(camera);
}
