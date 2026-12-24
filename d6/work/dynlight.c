#include <math.h>
#include <stdlib.h>
#include "bspfile.h"
#include "cardctrl.h"
#include "cardlite.h"
#include "globals.h"
#include "swcache.h"
#include "palette.h"
#include "rgb16.h"
#include "dynlight.h"

static BSPFile *s_worldmodel;

static void MarkDynLightSurfs_r(DynLight *light, i16 num, int bit)
{
	dnode_t *node;
	dplane_t *splitplane;
	float dist;
	LightMap *surf;
	int i;

	if (num < 0)
		return;

	node = &s_worldmodel->dnodes[num];
	splitplane = &s_worldmodel->dplanes[node->planenum];
	dist = DotProduct(light->position, splitplane->normal) - splitplane->dist;
	if (dist > light->radius) {
		MarkDynLightSurfs_r(light, node->children[0], bit);
		return;
	}
	if (dist < -light->radius) {
		MarkDynLightSurfs_r(light, node->children[1], bit);
		return;
	}
	surf = s_worldmodel->surface_lights + node->firstface;
	for (i = 0; i < node->numfaces; i++, surf++)
		surf->lights |= bit;

	MarkDynLightSurfs_r(light, node->children[0], bit);
	MarkDynLightSurfs_r(light, node->children[1], bit);
}

void MarkDynLights(BSPFile *bsp)
{
	int i;
	DynLight *l;

	s_worldmodel = bsp;
	l = bsp->dynlights;
	for (i = 0; i < s_worldmodel->num_dynlights; i++, l++) {
		if (l->radius > 0)
			MarkDynLightSurfs_r(l, 0, 1 << i);
	}
}

static void BackupSurfaceLightMap(LightMap *surf)
{
	LightMapBackup *backup;
	int i, size;
	u8 *dest, *samples;

	backup = &s_worldmodel->backups[s_worldmodel->num_backups++];
	backup->lightmap = surf;
	for (i = 0; i < CACHELEVELS; i++) {
		if (surf->cache[i]) {
			swc_FreeSpecificItem(surf->cache[i], i);
			surf->cache[i] = 0;
		}
	}
	size = surf->width * surf->height;
	dest = backup->samples.bytes;
	samples = surf->samples;
	for (i = 0; i < size; i++)
		*dest++ = *samples++;
}

static void Card_BackupSurfaceLightMap(LightMap *surf)
{
	LightMapBackup *backup;
	int size, width, i, height;
	u16 *samples, *dest;

	backup = &s_worldmodel->backups[s_worldmodel->num_backups++];
	backup->lightmap = surf;
	Card_LMapCache_Remove(surf);
	width = surf->width;
	height = surf->height;
	size = height * width;
	dest = backup->samples.words;
	samples = surf->samples;
	for (i = 0; i < size; i++)
		*dest++ = *samples++;
}

static void RestoreSurfaceLightMaps(void)
{
	LightMapBackup *backup;
	int i, j, size;
	u8 *src, *samples;

	backup = s_worldmodel->backups;
	for (i = 0; i < s_worldmodel->num_backups; i++, backup++) {
		for (j = 0; j < CACHELEVELS; j++) {
			if (backup->lightmap->cache[j]) {
				swc_FreeSpecificItem(backup->lightmap->cache[j], j);
				backup->lightmap->cache[j] = 0;
			}
		}
		backup->lightmap->lights = 0;
		size = backup->lightmap->width * backup->lightmap->height;
		src = backup->samples.bytes;
		samples = backup->lightmap->samples;
		for (j = 0; j < size; j++)
			*samples++ = *src++;
	}
	s_worldmodel->num_backups = 0;
}

static void Card_RestoreSurfaceLightMaps(void)
{
	LightMapBackup *backup;
	int j, i, size;
	u16 *src, *samples;

	backup = s_worldmodel->backups;
	for (i = 0; i < s_worldmodel->num_backups; i++, backup++) {
		Card_LMapCache_Remove(backup->lightmap);
		backup->lightmap->lights = 0;
		size = backup->lightmap->width * backup->lightmap->height;
		src = backup->samples.words;
		samples = backup->lightmap->samples;
		for (j = 0; j < size; j++)
			*samples++ = *src++;
	}
	s_worldmodel->num_backups = 0;
}

void Add_DynamicLight(BSPFile *bsp, vec3_t pos, float radius, float intensity, vec3_t rgb)
{
	DynLight *l;

	s_worldmodel = bsp;
	if (bsp->num_dynlights < MAX_DLIGHTS) {
		l = &bsp->dynlights[bsp->num_dynlights];
		World2BspTrans(bsp, pos, l->position);
		l->radius = radius;
		l->intensity = intensity;
		VectorCopy(rgb, l->rgb);
		if (g_CardFlag)
			DynRGB_Add(bsp, l, s_worldmodel->num_dynlights);
		s_worldmodel->num_dynlights++;
	}
}

void Reset_DynamicLights(BSPFile *bsp)
{
	s_worldmodel = bsp;
	bsp->num_dynlights = 0;
	RestoreSurfaceLightMaps();
}

void Card_Reset_DynamicLights(BSPFile *bsp)
{
	int i;

	s_worldmodel = bsp;
	for (i = 0; i < s_worldmodel->num_dynlights; i++)
		DynRGB_Remove(s_worldmodel, i);
	s_worldmodel->num_dynlights = 0;
	Card_RestoreSurfaceLightMaps();
}

void Init_DynamicLights(BSPFile *bsp)
{
	bsp->num_dynlights = 0;
	bsp->num_backups = 0;
}

void AddDynamicLightsToSurf(BSPFile *bsp, int facenum)
{
	u8 *samples;
	LightMap *surf;
	vec3_t local, impact, taxis, saxis;
	float dist, minlight, rad, intensity;
	texinfo_t *tex;
	int sd, s, light, i, lnum, t, texel, smax, td, tmax;
	dplane_t *plane;
	dface_t *face;

	s_worldmodel = bsp;
	surf = &bsp->surface_lights[facenum];
	face = &bsp->dfaces[facenum];
	plane = &bsp->dplanes[face->planenum];
	tex = &bsp->texinfo[face->texinfo];
	if (bsp->num_backups >= MAX_LMAP_BACKUPS)
		return;

	smax = surf->width;
	tmax = surf->height;
	for (lnum = 0; lnum < s_worldmodel->num_dynlights; lnum++) {
		if (!surf->lights & (1 << lnum))
			continue;

		rad = s_worldmodel->dynlights[lnum].radius;
		intensity = s_worldmodel->dynlights[lnum].intensity;
		dist = DotProduct(s_worldmodel->dynlights[lnum].position, plane->normal) - plane->dist;
		rad -= fabs(dist);
		if (rad < 0)
			continue;
		minlight = rad;

		for (i = 0; i < 3; i++)
			impact[i] = s_worldmodel->dynlights[lnum].position[i] - plane->normal[i] * dist;
		VectorSubtract(impact, tex->point, impact);

		VectorCopy(tex->vecs[0], saxis);
		VectorNormalize(saxis);
		VectorCopy(tex->vecs[1], taxis);
		VectorNormalize(taxis);
		local[0] = DotProduct(impact, saxis);
		local[1] = DotProduct(impact, taxis);

		local[0] -= surf->texmins[0];
		local[1] -= surf->texmins[1];

		samples = surf->samples;
		for (t = 0; t < tmax; t++) {
			td = local[1] - t * 32;
			if (td < 0)
				td = -td;
			for (s = 0; s < smax; s++) {
				sd = local[0] - s * 32;
				if (sd < 0)
					sd = -sd;
				if (sd > td)
					dist = sd + (td >> 1);
				else
					dist = td + (sd >> 1);
				if (dist >= minlight)
					continue;
				if (!(surf->lights & DLIGHT_BACKUP)) {
					BackupSurfaceLightMap(surf);
					surf->lights |= DLIGHT_BACKUP;
				}
				light = (rad - dist) * 2.0 * intensity;
				light >>= 3;
				light += samples[t * smax + s];
				if (light > MAX_SHADE)
					light = MAX_SHADE;
				if (light < 0)
					light = 0;
				texel = light;
				samples[t * smax + s] = texel;
			}
		}
	}
}

void Card_AddDynamicLightsToSurf(BSPFile *bsp, int facenum, const vec3_t vecs[2])
{
	vec3_t impact, local;
	dface_t *face;
	u16 *samples;
	LightMap *surf;
	float intensity, dist, minlight, rad;
	int s, tmax, texel, i, smax, td, sd, rgb[3], t, lnum;
	dplane_t *plane;

	surf = &s_worldmodel->surface_lights[facenum];
	face = &s_worldmodel->dfaces[facenum];
	plane = &s_worldmodel->dplanes[face->planenum];
	if (s_worldmodel->num_backups >= MAX_LMAP_BACKUPS)
		return;

	smax = surf->width;
	tmax = surf->height;
	for (lnum = 0; lnum < s_worldmodel->num_dynlights; lnum++) {
		if (!surf->lights & (1 << lnum))
			continue;

		rad = s_worldmodel->dynlights[lnum].radius;
		intensity = s_worldmodel->dynlights[lnum].intensity;
		dist = DotProduct(s_worldmodel->dynlights[lnum].position, plane->normal) - plane->dist;
		rad -= fabs(dist);
		if (rad < 0)
			continue;
		minlight = rad;

		for (i = 0; i < 3; i++)
			impact[i] = s_worldmodel->dynlights[lnum].position[i] - plane->normal[i] * dist;
		local[0] = DotProduct(impact, vecs[0]);
		local[1] = DotProduct(impact, vecs[1]);

		local[0] -= surf->texmins[0];
		local[1] -= surf->texmins[1];

		samples = surf->samples;
		if (gRGBBitsType == RGB_565) {
			for (t = 0; t < tmax; t++) {
				td = local[1] - t * 32;
				if (td < 0)
					td = -td;
				for (s = 0; s < smax; s++) {
					sd = local[0] - s * 32;
					if (sd < 0)
						sd = -sd;
					if (sd > td)
						dist = sd + (td >> 1);
					else
						dist = td + (sd >> 1);
					if (dist >= minlight)
						continue;
					if (!(surf->lights & DLIGHT_BACKUP)) {
						Card_BackupSurfaceLightMap(surf);
						surf->lights |= DLIGHT_BACKUP;
					}
					for (i = 0; i < 3; i++)
						rgb[i] = s_worldmodel->dynlights[lnum].rgb[i] / 128.0 * ((rad - dist) * intensity);
					texel = samples[t * smax + s];
					rgb[0] += ((texel & RED565_MASK) >> 11) << 3;
					if (rgb[0] > 255)
						rgb[0] = 255;
					rgb[1] += ((texel & GREEN565_MASK) >> 5) << 2;
					if (rgb[1] > 255)
						rgb[1] = 255;
					rgb[2] += (texel & BLUE565_MASK) << 3;
					if (rgb[2] > 255)
						rgb[2] = 255;
					texel = (rgb[0] >> 3) << 11;
					texel |= (rgb[1] >> 2) << 5;
					texel |= rgb[2] >> 3;
					samples[t * smax + s] = texel;
				}
			}
		} else {
			for (t = 0; t < tmax; t++) {
				td = local[1] - t * 32;
				if (td < 0)
					td = -td;
				for (s = 0; s < smax; s++) {
					sd = local[0] - s * 32;
					if (sd < 0)
						sd = -sd;
					if (sd > td)
						dist = sd + (td >> 1);
					else
						dist = td + (sd >> 1);
					if (dist >= minlight)
						continue;
					if (!(surf->lights & DLIGHT_BACKUP)) {
						Card_BackupSurfaceLightMap(surf);
						surf->lights |= DLIGHT_BACKUP;
					}
					for (i = 0; i < 3; i++)
						rgb[i] = s_worldmodel->dynlights[lnum].rgb[i] / 128.0 * ((rad - dist) * intensity);
					texel = samples[t * smax + s];
					rgb[0] += ((texel & RED555_MASK) >> 10) << 3;
					if (rgb[0] > 255)
						rgb[0] = 255;
					rgb[1] += ((texel & GREEN555_MASK) >> 5) << 3;
					if (rgb[1] > 255)
						rgb[1] = 255;
					rgb[2] += (texel & BLUE555_MASK) << 3;
					if (rgb[2] > 255)
						rgb[2] = 255;
					texel = (rgb[0] >> 3) << 10;
					texel |= (rgb[1] >> 3) << 5;
					texel |= rgb[2] >> 3;
					samples[t * smax + s] = texel;
				}
			}
		}
	}
}
