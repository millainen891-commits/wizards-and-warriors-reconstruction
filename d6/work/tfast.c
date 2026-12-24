#include "camera.h"
#include "d6glob.h"
#include "tfast.h"

TPoint g_tpoints[TPOINT_SPAN * TPOINT_SPAN];
Point g_plist_base;

void tfast_resetpoints(void)
{
	int i;

	for (i = 0; i < TPOINT_SPAN * TPOINT_SPAN; i++) {
		g_tpoints[i].projected = 0;
		g_tpoints[i].mask = CLIPF_ALL;
	}
}

void tfast_use_point(Camera *camera, const vec3_t p, TPoint *dest)
{
	int i, inside;
	const FrustumPlane *plane;

	dest->projected = 1;
	dest->mask = CLIPF_ALL;
	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		plane = &camera->planes[i];
		inside = DotProduct(p, plane->normal) >= plane->dist;
		if (inside) {
			switch (i) {
			case FRUSTUM_NEAR: dest->mask ^= CLIPF_NEAR; break;
			case FRUSTUM_FAR: dest->mask ^= CLIPF_FAR; break;
			case FRUSTUM_LEFT: dest->mask ^= CLIPF_LEFT; break;
			case FRUSTUM_RIGHT: dest->mask ^= CLIPF_RIGHT; break;
			case FRUSTUM_TOP: dest->mask ^= CLIPF_TOP; break;
			case FRUSTUM_BOTTOM: dest->mask ^= CLIPF_BOTTOM; break;
			}
		}
	}
	if (!dest->mask) {
		Camera_TransformVert(camera, p, dest->pos);
		Camera_ProjectVert3_jp(camera, dest->pos, dest->pos);
	}
}
