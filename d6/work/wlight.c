#include "bspfile.h"
#include "pixcolor.h"
#include "wlight.h"

float g_bspfadeoff = 1.0f / 512.0f, g_bspoffset = 0;
float g_terrainfadeoff = 1.0f / 16384.0f, g_terrainoffset = 0;

float terrain_lightfade(float light, float dist)
{
	float fade, d;

	if (g_PixColor_ACTIVE) {
		fade = light;
	} else {
		d = dist - g_terrainoffset;
		if (d < 0)
			d = 0;
		fade = (1.0 - g_terrainfadeoff * d) * light;
	}
	return fade;
}

void bsp_lightfade(float *light, float zi)
{
	float d;

	if (!g_PixColor_ACTIVE) {
		d = 1.0 / zi - g_bspoffset;
		if (d < 0)
			d = 0;
		*light *= 1.0 - g_bspfadeoff * d;
	}
}

float GetFogPercent(float zi)
{
	float d;

	d = 1.0 / zi - g_bspoffset;
	if (d < 0.0)
		d = 0;
	d = 1.0 - g_bspfadeoff * d;
	if (d < 0.0)
		d = 0;
	if (d > 1.0)
		d = 1;
	return d;
}

float jhp_bsp_lightfade(float light, float dist)
{
	float fade, d;

	d = dist - g_bspoffset;
	if (g_PixColor_ACTIVE) {
		fade = light;
	} else {
		if (d < 0)
			d = 0;
		light = (1.0 - g_bspfadeoff * d) * light;
		if (light > 30.5)
			light = 30.5;
		if (light < 0.5)
			light = 0.5;
		fade = light;
	}
	return fade;
}

void SetWorldFadeOff(float fardist, float neardist)
{
	g_bspoffset = neardist / BSP_SCALE;
	g_bspfadeoff = 1.0 / (fardist / BSP_SCALE - g_bspoffset);
	g_terrainoffset = neardist;
	g_terrainfadeoff = 1.0 / (fardist - neardist);
}
