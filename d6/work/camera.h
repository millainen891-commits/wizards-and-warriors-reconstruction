#ifndef WW_CAMERA_H
#define WW_CAMERA_H

#include "d6types.h"
#include "mathlib.h"
#include "canvas.h"

#define FRUSTUM_NEAR (0)
#define FRUSTUM_FAR (1)
#define FRUSTUM_LEFT (2)
#define FRUSTUM_RIGHT (3)
#define FRUSTUM_TOP (4)
#define FRUSTUM_BOTTOM (5)
#define FRUSTUM_NUMOF (6)

#define SCAM_NAVIGATE (0)
#define SCAM_COMBAT (1)

#define CLIPF_NEAR (0x01)
#define CLIPF_FAR (0x02)
#define CLIPF_LEFT (0x04)
#define CLIPF_RIGHT (0x08)
#define CLIPF_TOP (0x10)
#define CLIPF_BOTTOM (0x20)
#define CLIPF_ALL (0x3f)

struct FrustumPlane {
	vec3_t local;
	float localDist;
	vec3_t normal;
	float dist;
	float slope;
};

struct Camera {
	vec3_t position;
	mat3_t basis;
	mat3_t transpose;
	vec3_t angle;
	Canvas *canvas;
	Canvas *depth;
	FrustumPlane planes[FRUSTUM_NUMOF];
	float fov;
	float scale;
	float y_scale;
	float x_scale;
	vec2_t center;
	float center_x;
	float center_y;
	float inv_scale;
	int width;
	int height;
	int x;
	int y;
	float waterHeight;
};

void Camera_InitZBuf(Camera *camera, Canvas *canvas, const vec3_t pos, Size size, Point origin);
void Camera_Init(Camera *camera, Canvas *canvas, const vec3_t pos, Size size, Point origin);
void Camera_UpdateFrustum(Camera *camera);
void Camera_Rotate(Camera *camera, const vec3_t delta);
void Camera_UpdateMatrix(Camera *camera);
void Camera_Translate(Camera *camera, vec3_t delta);
void Camera_ProjectVert(Camera *camera, const vec3_t v, vec2_t out);
void Camera_ProjectVert3(Camera *camera, const vec3_t v, vec3_t out);
void Camera_ProjectVert3_jp(Camera *camera, const vec3_t v, vec3_t out);
void Camera_ProjectVertD3D(Camera *camera, const vec3_t v, vec3_t out);
void Camera_TransformVert(Camera *camera, const vec3_t v, vec3_t out);
void Camera_UnTransformVert(Camera *camera, const vec3_t v, vec3_t out);
void Camera_ChangeFOV(Camera *camera, float fov);

#endif
