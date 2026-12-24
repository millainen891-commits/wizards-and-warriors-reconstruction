#include <math.h>
#include "bspfile.h"
#include "camera.h"
#include "cardctrl.h"
#include "newcam.h"
#include "vector.h"
#include "frustum.h"

#define NEAR_DIST (8)

float gYonDist = 24576.0f;
int g_FrustSkipFar = 0;

void InitFrustum(Camera *camera, float fov)
{
	camera->fov = fov;
	camera->x_scale = camera->width / camera->fov;
	camera->y_scale = camera->height / camera->fov;
	camera->scale = max(camera->x_scale, camera->y_scale);
	camera->inv_scale = 1.0 / camera->scale;
	camera->center_x = camera->width * 0.5 - 0.5;
	camera->center_y = camera->height * 0.5 - 0.5;
	camera->center[0] = camera->x + (camera->width * 0.5 - 0.5);
	if (!g_CardFlag)
		camera->center[1] = camera->y + (camera->height * 0.5 + 0.5);
	else
		camera->center[1] = camera->y + (camera->height * 0.5 - 0.5);
}

void SetUpFrustum(Camera *camera)
{
	double angle, s, c;

	angle = atan(2.0 / camera->fov * camera->scale / camera->x_scale);
	s = sin(angle);
	c = cos(angle);

	camera->planes[FRUSTUM_LEFT].local[0] = s;
	camera->planes[FRUSTUM_LEFT].local[1] = 0;
	camera->planes[FRUSTUM_LEFT].local[2] = c;
	camera->planes[FRUSTUM_LEFT].slope = s / c;

	camera->planes[FRUSTUM_RIGHT].local[0] = -s;
	camera->planes[FRUSTUM_RIGHT].local[1] = 0;
	camera->planes[FRUSTUM_RIGHT].local[2] = c;
	camera->planes[FRUSTUM_RIGHT].slope = s / c;

	angle = atan(2.0 / camera->fov * camera->scale / camera->y_scale);
	s = sin(angle);
	c = cos(angle);

	camera->planes[FRUSTUM_TOP].local[0] = 0;
	camera->planes[FRUSTUM_TOP].local[1] = -s;
	camera->planes[FRUSTUM_TOP].local[2] = c;
	camera->planes[FRUSTUM_TOP].slope = s / c;

	camera->planes[FRUSTUM_BOTTOM].local[0] = 0;
	camera->planes[FRUSTUM_BOTTOM].local[1] = s;
	camera->planes[FRUSTUM_BOTTOM].local[2] = c;
	camera->planes[FRUSTUM_BOTTOM].slope = s / c;

	camera->planes[FRUSTUM_NEAR].local[0] = 0;
	camera->planes[FRUSTUM_NEAR].local[1] = 0;
	camera->planes[FRUSTUM_NEAR].local[2] = 1;
	camera->planes[FRUSTUM_NEAR].localDist = NEAR_DIST;

	camera->planes[FRUSTUM_FAR].local[0] = 0;
	camera->planes[FRUSTUM_FAR].local[1] = 0;
	camera->planes[FRUSTUM_FAR].local[2] = -1;
	camera->planes[FRUSTUM_FAR].localDist = -gYonDist;
}

void CreateWorldFrustum(const BSPFile *bsp, Camera *camera)
{
	vec3_t point, base;
	int i;

	World2BspTrans(bsp, camera->position, base);
	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		Vec3_MulMat3Copy(camera->planes[i].local, camera->basis, camera->planes[i].normal);
		if (i == FRUSTUM_NEAR) {
			if (g_FrustChange)
				VectorScale(camera->planes[i].normal, g_FrustChangeVal / BSP_SCALE + 0.4, point);
			else
				VectorScale(camera->planes[i].normal, 0.4, point);
			VectorAdd(point, base, point);
			camera->planes[i].dist = DotProduct(point, camera->planes[i].normal);
		} else if (i == FRUSTUM_FAR) {
			VectorScale(camera->planes[i].normal, -(gYonDist / BSP_SCALE), point);
			VectorAdd(point, base, point);
			camera->planes[i].dist = DotProduct(point, camera->planes[i].normal);
		} else
			camera->planes[i].dist = DotProduct(base, camera->planes[i].normal);
	}
}

void CreateWorldFrustum_terrain(Camera *camera)
{
	int i;
	vec3_t point;

	g_FrustSkipFar = 0;
	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		Vec3_MulMat3Copy(camera->planes[i].local, camera->basis, camera->planes[i].normal);
		if (i == FRUSTUM_NEAR) {
			if (g_FrustChange)
				VectorScale(camera->planes[i].normal, g_FrustChangeVal + 6.4, point);
			else
				VectorScale(camera->planes[i].normal, 6.4, point);
			VectorAdd(point, camera->position, point);
			camera->planes[i].dist = DotProduct(point, camera->planes[i].normal) + 0.001;
		} else if (i == FRUSTUM_FAR) {
			if (fabs(camera->planes[i].normal[1]) > 0.95) {
				g_FrustSkipFar = 1;
				VectorScale(camera->planes[i].normal, -(gYonDist * 8.0f), point);
				VectorAdd(point, camera->position, point);
				camera->planes[i].dist = DotProduct(point, camera->planes[i].normal) - 0.001;
			} else {
				camera->planes[i].normal[1] = 0;
				VectorNormalize(camera->planes[i].normal);
				VectorScale(camera->planes[i].normal, -gYonDist, point);
				VectorAdd(point, camera->position, point);
				camera->planes[i].dist = DotProduct(point, camera->planes[i].normal) - 0.001;
			}
		} else
			camera->planes[i].dist = DotProduct(camera->position, camera->planes[i].normal) + 0.001;
	}
}
