#include "camera.h"
#include "d6glob.h"
#include "newclip.h"

CardWaterPoly s_bspwpolys[512];
WaterPoly s_waterpolys[128];
int s_numwpolys = 0, g_skipfar = 0;

static u8 ClipToPlane(const BSPPoly *in, const FrustumPlane *plane, BSPPoly *out)
{
	int i, j, nextvert, curin, nextin;
	float curdot, nextdot, scale;
	const PolyPoint *pinvert;
	PolyPoint *poutvert;

	pinvert = in->verts;
	poutvert = out->verts;
	curdot = DotProduct(pinvert->xyz, plane->normal);
	curin = curdot >= plane->dist;
	for (i = 0; i < in->numverts; i++) {
		nextvert = (i + 1) % in->numverts;
		if (curin)
			*poutvert++ = *pinvert;
		nextdot = DotProduct(in->verts[nextvert].xyz, plane->normal);
		nextin = nextdot >= plane->dist;
		if (curin != nextin) {
			scale = (plane->dist - curdot) / (nextdot - curdot);
			for (j = 0; j < 4; j++)
				poutvert->xyz[j] = pinvert->xyz[j] + (in->verts[nextvert].xyz[j] - pinvert->xyz[j]) * scale;
			poutvert->marker = 1;
			poutvert++;
		}
		curdot = nextdot;
		curin = nextin;
		pinvert++;
	}
	out->numverts = poutvert - out->verts;
	if (out->numverts < 3)
		return 0;
	return 1;
}

u8 ClipBSPPolyToFrustum(const FrustumPlane *planes, const BSPPoly *in, BSPPoly *out)
{
	int i, curpoly;
	BSPPoly tpoly[2];
	const BSPPoly *poly;

	curpoly = 0;
	poly = in;
	for (i = 0; i < FRUSTUM_NUMOF - 1; i++) {
		if (g_skipfar && i == FRUSTUM_FAR)
			continue;
		if (!ClipToPlane(poly, &planes[i], &tpoly[curpoly]))
			return 0;
		poly = &tpoly[curpoly];
		curpoly ^= 1;
	}
	return ClipToPlane(poly, &planes[FRUSTUM_NUMOF - 1], out);
}
