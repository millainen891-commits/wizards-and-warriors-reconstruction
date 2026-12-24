#include <string.h>
#include <stddef.h>
#include "camera.h"
#include "graphobj.h"
#include <assert.h>
#include "cardctrl.h"
#include "d6glob.h"
#include "globals.h"
#include "newcam.h"
#include "rayterr.h"
#include "tfast.h"
#include "tpoly2.h"
#include "poly.h"
#include "trig.h"
#include "vector.h"
#include "warp.h"
#include "wlight.h"
#include "tnew.h"









static void AddTreeSprite(Camera *, GraphObj *);
static void Card_StoreTreeSprite(Camera *, GraphObj *);









static float s_lMax = MAX_SHADE;
WaterTable gWaterTables[] = {
	{ 0, 0, 0, 0 },
	{ 0, 24, 4.7f, 3.3f },
	{ 0, 24, 4.7f, 3.3f },
	{ 7936, 8, 4.7f, 3.3f },
	{ 7936, 8, 4.7f, 3.3f },
	{ 5120, 16, 4.7f, 3.3f },
	{ 5120, 16, 4.7f, 3.3f }
};









static vec3_t s_wall_N = { 0, 0, 1 };
static vec3_t s_wall_S = { 0, 0, -1 };
static vec3_t s_wall_E = { 1, 0, 0 };
static vec3_t s_wall_W = { -1, 0, 0 };
static vec3_t s_wall_NE = { 0.70710678f, 0, 0.70710678f };
static vec3_t s_wall_SW = { -0.70710678f, 0, -0.70710678f };
static vec3_t s_wall_NW = { -0.70710678f, 0, 0.70710678f };
static vec3_t s_wall_SE = { 0.70710678f, 0, -0.70710678f };
int gWavePhase = 0;































static int ClipToTerrain(const TerrainList *input, const dplane_t *plane, TerrainList *output)
{
	const TerrainVertex *in = input->verts;
	TerrainVertex *out = output->verts;
	float d0, d1, scale;
	int i, j, k, inside, next;











	d0 = DotProduct(in->pos, plane->normal);
	inside = d0 >= plane->dist;



	for (i = 0; i < input->count; in++, i++) {
		j = (i + 1) % input->count;



		if (inside)
			*out++ = *in;
		d1 = DotProduct(input->verts[j].pos, plane->normal);
		next = d1 >= plane->dist;



		if (inside != next) {
			scale = (plane->dist - d0) / (d1 - d0);



			for (k = 0; k < 6; k++)
				out->pos[k] = in->pos[k] + scale * (input->verts[j].pos[k] - in->pos[k]);



			if (g_CardFlag)
				for (k = 0; k < 3; k++)
					out->color[k] = in->color[k] + (input->verts[j].color[k] - in->color[k]) * scale;
			out->cache = 0;
			out++;
		}





		d0 = d1;
		inside = next;
	}





	output->count = out - output->verts;
	return output->count >= 3;
}































static int ClipToPlane(const TerrainList *input, const FrustumPlane *plane, TerrainList *output)
{
	const TerrainVertex *in = input->verts;
	TerrainVertex *out = output->verts;
	float d0, d1, scale;
	int i, j, k, inside, next;











	d0 = DotProduct(in->pos, plane->normal);
	inside = d0 >= plane->dist;



	for (i = 0; i < input->count; in++, i++) {
		j = (i + 1) % input->count;



		if (inside)
			*out++ = *in;
		d1 = DotProduct(input->verts[j].pos, plane->normal);
		next = d1 >= plane->dist;



		if (inside != next) {
			scale = (plane->dist - d0) / (d1 - d0);



			for (k = 0; k < 6; k++)
				out->pos[k] = in->pos[k] + scale * (input->verts[j].pos[k] - in->pos[k]);



			if (g_CardFlag)
				for (k = 0; k < 3; k++)
					out->color[k] = in->color[k] + (input->verts[j].color[k] - in->color[k]) * scale;
			out->cache = 0;
			out++;
		}





		d0 = d1;
		inside = next;
	}





	output->count = out - output->verts;
	return output->count >= 3;
}































static int ClipToFrustum(const FrustumPlane *planes, const TerrainList *input, TerrainList *output)
{
	int status = 1;
	int bank = 0;
	int ok, i;
	const TerrainList *in = input;
	TerrainList temp[2];











	for (i = 0; i < FRUSTUM_BOTTOM; i++) {
		ok = ClipToPlane(in, planes + i, &temp[bank]);



		if (i != FRUSTUM_FAR) {
			if (!ok)
				return 0;
		} else {
			if (!ok)
				return -1;



			if (in->verts[0].pos[0] != temp[bank].verts[0].pos[0] ||
			    in->verts[0].pos[1] != temp[bank].verts[0].pos[1] ||
			    in->verts[0].pos[2] != temp[bank].verts[0].pos[2])
				status = -2;
		}





		in = &temp[bank];
		bank ^= 1;
	}





	if (!ClipToPlane(in, planes + FRUSTUM_BOTTOM, output))
		return 0;
	return status;
}































static int ClipToWaterPlane(const TerrainList *input, TerrainList *output, const dplane_t *plane)
{
	const TerrainVertex *in = input->verts;
	TerrainVertex *out = output->verts;
	float d0, d1, scale;
	int i, j, k, inside, next;











	d0 = DotProduct(in->pos, plane->normal);
	inside = d0 >= plane->dist;



	for (i = 0; i < input->count; in++, i++) {
		j = (i + 1) % input->count;



		if (inside)
			*out++ = *in;
		d1 = DotProduct(input->verts[j].pos, plane->normal);
		next = d1 >= plane->dist;



		if (inside != next) {
			scale = (plane->dist - d0) / (d1 - d0);



			for (k = 0; k < 6; k++)
				out->pos[k] = in->pos[k] + scale * (input->verts[j].pos[k] - in->pos[k]);



			if (g_CardFlag)
				for (k = 0; k < 3; k++)
					out->color[k] = in->color[k] + (input->verts[j].color[k] - in->color[k]) * scale;
			out->cache = 0;
			out++;
		}





		d0 = d1;
		inside = next;
	}





	output->count = out - output->verts;
	return output->count >= 3;
}































unsigned char WaterDrawNewPoly(Camera *camera, const TerrainList *input,
	Bitmap *texture, TerMip *mipSource, const dplane_t *water, unsigned char kind)
{
	float nearDepth = 1.0f;
	float farDepth = 0.0f;
	unsigned char visible = 1;
	int level, status, i;
	TerrainList temp[2];











	temp[0].count = 0;



	if (!ClipToWaterPlane(input, &temp[0], water))
		return 1;
	temp[1].count = 0;
	status = ClipToFrustum(camera->planes, &temp[0], &temp[1]);



	if (!status)
		return 1;



	if (status == -1)
		return 0;



	if (status == -2)
		visible = 0;



	for (i = 0; i < temp[1].count; i++) {
		Camera_TransformVert(camera, temp[1].verts[i].pos, temp[1].verts[i].pos);
		Camera_ProjectVert3_jp(camera, temp[1].verts[i].pos, temp[1].verts[i].pos);



		if (temp[1].verts[i].pos[2] > farDepth)
			farDepth = temp[1].verts[i].pos[2];



		if (temp[1].verts[i].pos[2] < nearDepth)
			nearDepth = temp[1].verts[i].pos[2];
	}





	level = GetMipLevel(farDepth * camera->scale * 16.0f);
	Terrain_AddPoly(texture, mipSource, &temp[1], kind, nearDepth, 0, level, 0);
	return visible;
}































unsigned char DrawNewPoly(Camera *camera, TerrainList *input,
	void *texture, void *mipSource, int kind)
{
	float nearDepth = 1.0f;
	float farDepth = 0.0f;
	int i, level, status;
	unsigned char visible = 1;
	TerrainList *poly, clipped;











	for (i = 0; i < input->count; i++)
		if (!input->verts[i].cache || input->verts[i].cache->mask)
			break;



	if (i != input->count) {
		clipped.count = 0;
		status = ClipToFrustum(camera->planes, input, &clipped);



		if (!status)
			return 1;



		if (status == -1)
			return 0;



		if (status == -2)
			visible = 0;
		poly = &clipped;
	} else {
		g_clipsave++;
		poly = input;
	}





	for (i = 0; i < poly->count; i++) {
		if (poly->verts[i].cache) {
			if (poly->verts[i].cache->projected && !poly->verts[i].cache->mask) {
				VectorCopy(poly->verts[i].cache->pos, poly->verts[i].pos);
				g_mathsave++;
			}
		} else {
			Camera_TransformVert(camera, poly->verts[i].pos, poly->verts[i].pos);
			Camera_ProjectVert3_jp(camera, poly->verts[i].pos, poly->verts[i].pos);
		}





		if (poly->verts[i].pos[2] > farDepth)
			farDepth = poly->verts[i].pos[2];



		if (poly->verts[i].pos[2] < nearDepth)
			nearDepth = poly->verts[i].pos[2];
	}





	level = GetMipLevel(farDepth * camera->scale * 16.0f);
	Terrain_AddPoly(texture, mipSource, poly, kind, nearDepth, 0, level, 0);
	return visible;
}































void DrawWaterPoly(Terrain *terrain, Camera *camera, TerrainList *corners, float *heights,
	unsigned char split, const dplane_t *second, const dplane_t *first)
{
	static Bitmap waterTexture;
	TerrainList clipped, face;
	int i, component;











	waterTexture.size.width = WARPTEX_SIZE;
	waterTexture.size.height = WARPTEX_SIZE;
	waterTexture.surface = g_watersurf;
	waterTexture.palette = g_waterwad->palettes[0];



	if (!split) {
		if (!gUnderwater) {
			memcpy(&face.verts[0], &corners->verts[0], sizeof(TerrainVertex));
			memcpy(&face.verts[1], &corners->verts[1], sizeof(TerrainVertex));
			memcpy(&face.verts[2], &corners->verts[2], sizeof(TerrainVertex));
			memcpy(&face.verts[3], &corners->verts[3], sizeof(TerrainVertex));
			face.count = 4;


			for (i = 0; i < face.count; i++) {
				face.verts[i].cache = 0;
				face.verts[i].pos[1] = heights[i];
				face.verts[i].light = s_lMax;


				if (g_CardFlag)
					for (component = 0; component < 3; component++)
						face.verts[i].color[component] = s_lMax;
			}





			face.verts[0].v = face.verts[0].u = 0.5f;
			face.verts[1].v = 0.5f;
			face.verts[3].u = 0.5f;
			face.verts[2].u = face.verts[1].u = waterTexture.size.width - 0.5;
			face.verts[3].v = face.verts[2].v = waterTexture.size.height - 0.5;
		} else {
			memcpy(&face.verts[0], &corners->verts[3], sizeof(TerrainVertex));
			memcpy(&face.verts[1], &corners->verts[2], sizeof(TerrainVertex));
			memcpy(&face.verts[2], &corners->verts[1], sizeof(TerrainVertex));
			memcpy(&face.verts[3], &corners->verts[0], sizeof(TerrainVertex));
			face.count = 4;


			for (i = 0; i < face.count; i++) {
				face.verts[i].cache = 0;
				face.verts[i].pos[1] = heights[3 - i];
				face.verts[i].light = s_lMax;


				if (g_CardFlag)
					for (component = 0; component < 3; component++)
						face.verts[i].color[component] = s_lMax;
			}





			face.verts[3].v = face.verts[3].u = 0.5f;
			face.verts[2].v = 0.5f;
			face.verts[0].u = 0.5f;
			face.verts[1].u = face.verts[2].u = waterTexture.size.width - 0.5;
			face.verts[0].v = face.verts[1].v = waterTexture.size.height - 0.5;
		}





		DrawNewPoly(camera, &face, &waterTexture, 0, TERPOLY_WATER);
		return;
	}





	if (!gUnderwater) {
		memcpy(&face.verts[0], &corners->verts[0], sizeof(TerrainVertex));
		face.verts[0].u = 0.5f;
		face.verts[0].v = 0.5f;
		face.verts[0].pos[1] = heights[0];
		face.verts[0].light = s_lMax;
		face.verts[0].cache = 0;
		memcpy(&face.verts[1], &corners->verts[2], sizeof(TerrainVertex));
		face.verts[1].u = waterTexture.size.width - 0.5;
		face.verts[1].v = waterTexture.size.height - 0.5;
		face.verts[1].pos[1] = heights[2];
		face.verts[1].light = s_lMax;
		face.verts[1].cache = 0;
		memcpy(&face.verts[2], &corners->verts[3], sizeof(TerrainVertex));
		face.verts[2].u = 0.5f;
		face.verts[2].v = waterTexture.size.height - 0.5;
		face.verts[2].pos[1] = heights[3];
		face.verts[2].light = s_lMax;
		face.verts[2].cache = 0;
	} else {
		memcpy(&face.verts[0], &corners->verts[3], sizeof(TerrainVertex));
		face.verts[0].u = 0.5f;
		face.verts[0].v = waterTexture.size.height - 0.5;
		face.verts[0].pos[1] = heights[3];
		face.verts[0].light = s_lMax;
		face.verts[0].cache = 0;
		memcpy(&face.verts[1], &corners->verts[2], sizeof(TerrainVertex));
		face.verts[1].u = waterTexture.size.width - 0.5;
		face.verts[1].v = waterTexture.size.height - 0.5;
		face.verts[1].pos[1] = heights[2];
		face.verts[1].light = s_lMax;
		face.verts[1].cache = 0;
		memcpy(&face.verts[2], &corners->verts[0], sizeof(TerrainVertex));
		face.verts[2].u = 0.5f;
		face.verts[2].v = 0.5f;
		face.verts[2].pos[1] = heights[0];
		face.verts[2].light = s_lMax;
		face.verts[2].cache = 0;
	}





	face.count = 3;


	if (g_CardFlag)
		for (i = 0; i < face.count; i++)
			for (component = 0; component < 3; component++)
				face.verts[i].color[component] = s_lMax;
	clipped.count = 0;


	if (ClipToTerrain(&face, first, &clipped))
		DrawNewPoly(camera, &clipped, &waterTexture, 0, TERPOLY_WATER);


	if (!gUnderwater) {
		memcpy(&face.verts[0], &corners->verts[0], sizeof(TerrainVertex));
		face.verts[0].u = 0.5f;
		face.verts[0].v = 0.5f;
		face.verts[0].pos[1] = heights[0];
		face.verts[0].light = s_lMax;
		face.verts[0].cache = 0;
		memcpy(&face.verts[1], &corners->verts[1], sizeof(TerrainVertex));
		face.verts[1].u = waterTexture.size.width - 0.5;
		face.verts[1].v = 0.5f;
		face.verts[1].pos[1] = heights[1];
		face.verts[1].light = s_lMax;
		face.verts[1].cache = 0;
		memcpy(&face.verts[2], &corners->verts[2], sizeof(TerrainVertex));
		face.verts[2].u = waterTexture.size.width - 0.5;
		face.verts[2].v = waterTexture.size.height - 0.5;
		face.verts[2].pos[1] = heights[2];
		face.verts[2].light = s_lMax;
		face.verts[2].cache = 0;
	} else {
		memcpy(&face.verts[0], &corners->verts[2], sizeof(TerrainVertex));
		face.verts[0].u = waterTexture.size.width - 0.5;
		face.verts[0].v = waterTexture.size.height - 0.5;
		face.verts[0].pos[1] = heights[2];
		face.verts[0].light = s_lMax;
		face.verts[0].cache = 0;
		memcpy(&face.verts[1], &corners->verts[1], sizeof(TerrainVertex));
		face.verts[1].u = waterTexture.size.width - 0.5;
		face.verts[1].v = 0.5f;
		face.verts[1].pos[1] = heights[1];
		face.verts[1].light = s_lMax;
		face.verts[1].cache = 0;
		memcpy(&face.verts[2], &corners->verts[0], sizeof(TerrainVertex));
		face.verts[2].u = 0.5f;
		face.verts[2].v = 0.5f;
		face.verts[2].pos[1] = heights[0];
		face.verts[2].light = s_lMax;
		face.verts[2].cache = 0;
	}





	face.count = 3;


	if (g_CardFlag)
		for (i = 0; i < face.count; i++)
			for (component = 0; component < 3; component++)
				face.verts[i].color[component] = s_lMax;
	clipped.count = 0;


	if (ClipToTerrain(&face, second, &clipped))
		DrawNewPoly(camera, &clipped, &waterTexture, 0, TERPOLY_WATER);
}































void CalcWaterPlane(dplane_t *plane, const TerrainList *corners, const float *height, int second)
{
	int base, first, last;
	vec3_t u, v, point;











	if (!second) {
		base = 0;
		first = 1;
		last = 2;
	} else {
		base = 2;
		first = 3;
		last = 0;
	}





	u[0] = corners->verts[first].pos[0] - corners->verts[base].pos[0];
	u[1] = height[first] - height[base];
	u[2] = corners->verts[first].pos[2] - corners->verts[base].pos[2];
	v[0] = corners->verts[last].pos[0] - corners->verts[base].pos[0];
	v[1] = height[last] - height[base];
	v[2] = corners->verts[last].pos[2] - corners->verts[base].pos[2];
	Vec3_CrossProduct(u, v, plane->normal);
	Vec3_Normalize(plane->normal);
	point[0] = corners->verts[base].pos[0];
	point[1] = height[base];
	point[2] = corners->verts[base].pos[2];
	plane->dist = Vec3_DotProduct(point, plane->normal);
}































void RenderTile(Terrain *terrain, Camera *camera, int x, int z, const vec3_t origin, unsigned char skip)
{
	vec3_t secondRay;
	Point cell;
	int b, diagonalNW, wallStyle, parity, above, a;
	vec3_t thirdRay;
	Bitmap *bitmap;
	int northWater, eastWest;
	vec3_t firstRay;
	float facing, heights[4];
	int northSouth, j, tileIndex, flipped;
	TPoint *cache;
	float planeDistance;
	TerrainList raised;
	int submerged, eastWater;
	WaterTable *params;
	int i, below, waving[4];
	GraphObj *object;
	vec3_t view;
	dplane_t water1;
	TerMip *texture;
	TerrainList face;
	int light;
	Tile *east, *tile, *northeast;
	dplane_t water0, *secondPlane, inverse0, inverse1, *firstPlane;
	unsigned char wet, mask, special;
	int diagonalNE;
	Tile *north;
	unsigned short textureIndex;
	int firstStatus, secondStatus, diagonal, trace;
	TerrainList ground;











	firstStatus = -1;
	secondStatus = -1;


	if (g_CardFlag)
		special = TERPOLY_SOLID;
	else
		special = TERPOLY_BEHINDWATER;
	tile = Terrain_XYToTile(terrain, x, z);


	if (!skip) {
		if (g_CardFlag)
			s_lMax = 255.0f;
		else
			s_lMax = MAX_SHADE;


		if (!(camera->position[1] > tile->height + 2560.0 &&
		    camera->position[1] > Terrain_LowestTileCornerZ(terrain, x, z, tile) + 4096.0)) {
			if (!(tile->wallStyle & TILE_INSIGHT)) {
				trace = 1;
				diagonal = 1;
				firstRay[0] = x * TILE_SIZE;
				firstRay[2] = z * TILE_SIZE;


				if (firstRay[0] > camera->position[0]) {
					if (firstRay[2] > camera->position[2]) {
						secondRay[0] = firstRay[0] + 1023.95;
						secondRay[2] = firstRay[2];
						thirdRay[0] = firstRay[0];
						thirdRay[2] = firstRay[2];
						firstRay[2] += 1023.95;
					} else if (camera->position[2] > firstRay[2] + 1024.0) {
						secondRay[0] = firstRay[0] + 1023.95;
						secondRay[2] = firstRay[2] + 1023.95;
						thirdRay[0] = firstRay[0];
						thirdRay[2] = secondRay[2];
					} else {
						secondRay[0] = firstRay[0];
						secondRay[2] = firstRay[2] + 1023.95;
						diagonal = 0;
					}
				} else if (camera->position[0] > firstRay[0] + 1024.0) {
					if (firstRay[2] > camera->position[2]) {
						secondRay[0] = firstRay[0] + 1023.95;
						secondRay[2] = firstRay[2] + 1023.95;
						thirdRay[0] = secondRay[0];
						thirdRay[2] = firstRay[2];
					} else if (camera->position[2] > firstRay[2] + 1024.0) {
						secondRay[0] = firstRay[0];
						secondRay[2] = firstRay[2] + 1023.95;
						thirdRay[0] = firstRay[0] + 1023.95;
						thirdRay[2] = secondRay[2];
						firstRay[0] = thirdRay[0];
					} else {
						secondRay[0] = firstRay[0] + 1023.95;
						secondRay[2] = firstRay[2] + 1023.95;
						firstRay[0] = secondRay[0];
						diagonal = 0;
					}
				} else {
					diagonal = 0;


					if (firstRay[2] > camera->position[2]) {
						secondRay[0] = firstRay[0] + 1023.95;
						secondRay[2] = firstRay[2];
					} else if (camera->position[2] > firstRay[2] + 1024.0) {
						secondRay[0] = firstRay[0] + 1023.95;
						secondRay[2] = firstRay[2] + 1023.95;
						firstRay[2] = secondRay[2];
					} else {
						trace = 0;
					}
				}





				if (trace && RayTerr_RayCast(firstRay[0], firstRay[2]) == -1 &&
				    RayTerr_RayCast(secondRay[0], secondRay[2]) == -1) {
					if (diagonal) {
						if (RayTerr_RayCast(thirdRay[0], thirdRay[2]) == -1) {
							tile->wallStyle &= ~TILE_INSIGHT;
							return;
						}
					} else {
						tile->wallStyle &= ~TILE_INSIGHT;
						return;
					}
				}
			}
		}
	}





	tile->wallStyle &= ~TILE_INSIGHT;
	parity = (x + z) & 1;
	tileIndex = z * terrain->width + x;
	wet = WATERSIDE_ABOVE;
	flipped = 0;
	firstPlane = Terrain_XYToPlane(terrain, x, z);
	secondPlane = firstPlane + 1;
	cell.x = x - g_plist_base.x;
	cell.y = z - g_plist_base.y;
	i = cell.y * TPOINT_SPAN;
	i += cell.x;
	cache = &g_tpoints[i];


	if (!skip) {
		textureIndex = tile->texture;
		texture = terrain->mips[textureIndex];


		if (!texture->levels[0])
			return;
		wallStyle = tile->wallStyle & WALLSTYLE_MASK;


		if ((tile->flags & TILE_NW) || (tile->flags & TILE_SE))
			flipped = 1;
		east = tile + 1;
		north = tile + terrain->width;
		northeast = north + 1;
		ground.count = 4;
		ground.verts[3].pos[0] = origin[0];
		ground.verts[3].pos[2] = origin[2];
		ground.verts[3].pos[1] = tile->height;


		if (cell.x >= 0 && cell.x < TPOINT_SPAN && cell.y >= 0 && cell.y < TPOINT_SPAN)
			ground.verts[3].cache = cache;
		else
			ground.verts[3].cache = 0;
		ground.verts[2].pos[0] = origin[0] + 1024.0f;
		ground.verts[2].pos[2] = origin[2];


		if (x + 1 == terrain->width)
			ground.verts[2].pos[1] = 0;
		else
			ground.verts[2].pos[1] = east->height;
		cell.x++;


		if (cell.x >= 0 && cell.x < TPOINT_SPAN && cell.y >= 0 && cell.y < TPOINT_SPAN)
			ground.verts[2].cache = cache + 1;
		else
			ground.verts[2].cache = 0;
		ground.verts[1].pos[0] = origin[0] + 1024.0f;
		ground.verts[1].pos[2] = origin[2] + 1024.0f;


		if (x + 1 == terrain->width || z + 1 == terrain->height)
			ground.verts[1].pos[1] = 0;
		else
			ground.verts[1].pos[1] = northeast->height;
		cell.y++;


		if (cell.x >= 0 && cell.x < TPOINT_SPAN && cell.y >= 0 && cell.y < TPOINT_SPAN)
			ground.verts[1].cache = cache + TPOINT_SPAN + 1;
		else
			ground.verts[1].cache = 0;
		ground.verts[0].pos[0] = origin[0];
		ground.verts[0].pos[2] = origin[2] + 1024.0f;


		if (z + 1 == terrain->height)
			ground.verts[0].pos[1] = 0;
		else
			ground.verts[0].pos[1] = north->height;
		cell.x--;


		if (cell.x >= 0 && cell.x < TPOINT_SPAN && cell.y >= 0 && cell.y < TPOINT_SPAN)
			ground.verts[0].cache = cache + TPOINT_SPAN;
		else
			ground.verts[0].cache = 0;


		if (!g_CardFlag) {
			ground.verts[0].light = tile->light[TLIGHT_NW][0] + g_tlightadj;
			ground.verts[1].light = tile->light[TLIGHT_NE][0] + g_tlightadj;
			ground.verts[2].light = tile->light[TLIGHT_SE][0] + g_tlightadj;
			ground.verts[3].light = tile->light[TLIGHT_SW][0] + g_tlightadj;
		} else {
			ground.verts[0].light = tile->light[TLIGHT_NW][0] + g_tlightadj * 8;
			ground.verts[1].light = tile->light[TLIGHT_NE][0] + g_tlightadj * 8;
			ground.verts[2].light = tile->light[TLIGHT_SE][0] + g_tlightadj * 8;
			ground.verts[3].light = tile->light[TLIGHT_SW][0] + g_tlightadj * 8;


			for (j = 0; j < 3; j++) {
				ground.verts[0].color[j] = tile->light[TLIGHT_NW][j] + g_tlightadj * 8;
				ground.verts[1].color[j] = tile->light[TLIGHT_NE][j] + g_tlightadj * 8;
				ground.verts[2].color[j] = tile->light[TLIGHT_SE][j] + g_tlightadj * 8;
				ground.verts[3].color[j] = tile->light[TLIGHT_SW][j] + g_tlightadj * 8;
			}
		}





		for (i = 0; i < ground.count; i++) {
			if (ground.verts[i].cache && !ground.verts[i].cache->projected)
				tfast_use_point(camera, ground.verts[i].pos, ground.verts[i].cache);
		}





		light = (int)(ground.verts[0].light + ground.verts[1].light +
		    ground.verts[2].light + ground.verts[3].light) >> 2;


		if (tile->flags) {
			memcpy(&raised, &ground, sizeof(TerrainList));


			for (i = 0; i < raised.count; i++)
				raised.verts[i].cache = 0;
			raised.verts[3].pos[1] += tile->wallHeight;


			if (x + 1 != terrain->width)
				raised.verts[2].pos[1] += east->wallHeight;


			if (x + 1 != terrain->width && z + 1 != terrain->height)
				raised.verts[1].pos[1] += northeast->wallHeight;


			if (z + 1 != terrain->height)
				raised.verts[0].pos[1] += north->wallHeight;
			raised.verts[3].light = raised.verts[2].light =
			    raised.verts[1].light = raised.verts[0].light = light;
		}





		switch (terrain->textureRotations[textureIndex]) {
		case 3:
			ground.verts[1].u = 0.5f;
			ground.verts[1].v = 0.5f;
			ground.verts[2].u = texture->width - 0.5;
			ground.verts[2].v = 0.5f;
			ground.verts[3].u = texture->width - 0.5;
			ground.verts[3].v = texture->height - 0.5;
			ground.verts[0].u = 0.5f;
			ground.verts[0].v = texture->height - 0.5;
			break;
		case 2:
			ground.verts[2].u = 0.5f;
			ground.verts[2].v = 0.5f;
			ground.verts[3].u = texture->width - 0.5;
			ground.verts[3].v = 0.5f;
			ground.verts[0].u = texture->width - 0.5;
			ground.verts[0].v = texture->height - 0.5;
			ground.verts[1].u = 0.5f;
			ground.verts[1].v = texture->height - 0.5;
			break;
		case 1:
			ground.verts[3].u = 0.5f;
			ground.verts[3].v = 0.5f;
			ground.verts[0].u = texture->width - 0.5;
			ground.verts[0].v = 0.5f;
			ground.verts[1].u = texture->width - 0.5;
			ground.verts[1].v = texture->height - 0.5;
			ground.verts[2].u = 0.5f;
			ground.verts[2].v = texture->height - 0.5;
			break;
		case 0:
			ground.verts[0].u = 0.5f;
			ground.verts[0].v = 0.5f;
			ground.verts[1].u = texture->width - 0.5;
			ground.verts[1].v = 0.5f;
			ground.verts[2].u = texture->width - 0.5;
			ground.verts[2].v = texture->height - 0.5;
			ground.verts[3].u = 0.5f;
			ground.verts[3].v = texture->height - 0.5;
			break;
		}





		submerged = gUnderwater;


		if (g_terrain_transwater)
			submerged = 0;


		if (tile->water) {
			waving[3] = tile->water & 1;
			northWater = Terrain_XYToTile(terrain, x, z + 1)->water;
			eastWater = Terrain_XYToTile(terrain, x + 1, z)->water;
			waving[0] = northWater & 1;
			waving[1] = Terrain_XYToTile(terrain, x + 1, z + 1)->water & 1;
			waving[2] = eastWater & 1;


			if (!Terrain_XYToTile(terrain, x - 1, z)->water)
				waving[3] = waving[0] = 0;


			if (!Terrain_XYToTile(terrain, x, z - 1)->water)
				waving[3] = waving[2] = 0;


			if (!Terrain_XYToTile(terrain, x - 1, z - 1)->water)
				waving[3] = 0;


			if (!Terrain_XYToTile(terrain, x + 1, z - 1)->water)
				waving[2] = 0;


			if (!Terrain_XYToTile(terrain, x - 1, z + 1)->water)
				waving[0] = 0;


			if (!northWater)
				waving[1] = waving[0] = 0;


			if (!eastWater)
				waving[2] = waving[1] = 0;
			params = tile->water < MAX_WATER_TABLES ? &gWaterTables[tile->water] : &gWaterTables[1];


			for (i = 0; i < 4; i++) {
				if (waving[i]) {
					a = ground.verts[i].pos[0];
					b = ground.verts[i].pos[2];
					heights[i] = params->base + (gSin[(int)((a + gWavePhase) * params->speedX) & ANGLE_MASK] +
					    gCos[(int)((b + gWavePhase) * params->speedZ) & ANGLE_MASK]) * params->amplitude;
				} else {
					a = (int)ground.verts[i].pos[0] + gWavePhase;
					heights[i] = params->base;
				}
			}





			above = below = 0;


			for (i = 0; i < 4; i++) {
				if (ground.verts[i].pos[1] < heights[i])
					below++;
				else
					above++;
			}





			if (above == 4)
				wet = WATERSIDE_ABOVE;
			else if (below == 4)
				wet = WATERSIDE_BELOW;
			else
				wet = WATERSIDE_BOTH;


			if (g_terrain_transwater) {
				if (wet == WATERSIDE_BOTH) {
					CalcWaterPlane(&water0, &ground, heights, 0);
					CalcWaterPlane(&water1, &ground, heights, 1);
					memcpy(&inverse0, &water0, sizeof(dplane_t));
					memcpy(&inverse1, &water1, sizeof(dplane_t));
					inverse0.normal[0] = -inverse0.normal[0];
					inverse0.normal[1] = -inverse0.normal[1];
					inverse0.normal[2] = -inverse0.normal[2];
					inverse0.dist = -inverse0.dist;
					inverse1.normal[0] = -inverse1.normal[0];
					inverse1.normal[1] = -inverse1.normal[1];
					inverse1.normal[2] = -inverse1.normal[2];
					inverse1.dist = -inverse1.dist;
				}
			} else {
				if (wet == WATERSIDE_BOTH) {
					CalcWaterPlane(&water0, &ground, heights, 0);
					CalcWaterPlane(&water1, &ground, heights, 1);


					if (gUnderwater) {
						water0.normal[0] = -water0.normal[0];
						water0.normal[1] = -water0.normal[1];
						water0.normal[2] = -water0.normal[2];
						water0.dist = -water0.dist;
						water1.normal[0] = -water1.normal[0];
						water1.normal[1] = -water1.normal[1];
						water1.normal[2] = -water1.normal[2];
						water1.dist = -water1.dist;
					}
				}
			}
		}





		facing = DotProduct(camera->position, secondPlane->normal);
		facing -= secondPlane->dist;


		if (facing >= -1.0f) {
			if (!flipped) {
				if (tile->flags & TILE_NE)
					goto drawfirst;
			} else {
				if (tile->flags & TILE_NW)
					goto drawfirst;
			}





			face.count = 3;


			if (!flipped) {
				memcpy(&face.verts[0], &ground.verts[0], sizeof(TerrainVertex));
				memcpy(&face.verts[1], &ground.verts[1], sizeof(TerrainVertex));
				memcpy(&face.verts[2], &ground.verts[2], sizeof(TerrainVertex));
			} else {
				memcpy(&face.verts[0], &ground.verts[3], sizeof(TerrainVertex));
				memcpy(&face.verts[1], &ground.verts[0], sizeof(TerrainVertex));
				memcpy(&face.verts[2], &ground.verts[1], sizeof(TerrainVertex));
			}





			mask = CLIPF_ALL;


			for (j = 0; j < 3; j++) {
				if (!face.verts[j].cache)
					break;
				mask &= face.verts[j].cache->mask;
			}





			if (mask && j == 3) {
				g_clipsave++;


				if (mask & CLIPF_FAR)
					firstStatus = 0;
			} else if (g_terrain_transwater) {
				switch (wet) {
				case WATERSIDE_ABOVE:
					if (!gUnderwater)
						firstStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					else
						firstStatus = DrawNewPoly(camera, &face, 0, texture, special);
					break;
				case WATERSIDE_BELOW:
					if (gUnderwater)
						firstStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					else
						firstStatus = DrawNewPoly(camera, &face, 0, texture, special);
					break;
				case WATERSIDE_BOTH:
					if (!gUnderwater) {
						firstStatus = WaterDrawNewPoly(camera, &face, 0, texture, &inverse0, special);
						firstStatus |= WaterDrawNewPoly(camera, &face, 0, texture, &water0, TERPOLY_SOLID);
					} else {
						firstStatus = WaterDrawNewPoly(camera, &face, 0, texture, &water0, special);
						firstStatus |= WaterDrawNewPoly(camera, &face, 0, texture, &inverse0, TERPOLY_SOLID);
					}





					break;
				}
			} else {
				switch (wet) {
				case WATERSIDE_ABOVE:
					if (!submerged)
						firstStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					break;
				case WATERSIDE_BELOW:
					if (submerged)
						firstStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					break;
				case WATERSIDE_BOTH:
					firstStatus = WaterDrawNewPoly(camera, &face, 0, texture, &water0, TERPOLY_SOLID);
					break;
				}
			}
		}





drawfirst:
		facing = DotProduct(camera->position, firstPlane->normal);
		facing -= firstPlane->dist;


		if (facing >= -1.0f) {
			if (!flipped) {
				if (tile->flags & TILE_SW)
					goto drawwater;
			} else {
				if (tile->flags & TILE_SE)
					goto drawwater;
			}





			face.count = 3;


			if (!flipped) {
				memcpy(&face.verts[0], &ground.verts[2], sizeof(TerrainVertex));
				memcpy(&face.verts[1], &ground.verts[3], sizeof(TerrainVertex));
				memcpy(&face.verts[2], &ground.verts[0], sizeof(TerrainVertex));
			} else {
				memcpy(&face.verts[0], &ground.verts[1], sizeof(TerrainVertex));
				memcpy(&face.verts[1], &ground.verts[2], sizeof(TerrainVertex));
				memcpy(&face.verts[2], &ground.verts[3], sizeof(TerrainVertex));
			}





			mask = CLIPF_ALL;


			for (j = 0; j < 3; j++) {
				if (!face.verts[j].cache)
					break;
				mask &= face.verts[j].cache->mask;
			}





			if (mask && j == 3) {
				g_clipsave++;


				if (mask & CLIPF_FAR)
					secondStatus = 0;
			} else if (g_terrain_transwater) {
				switch (wet) {
				case WATERSIDE_ABOVE:
					if (!gUnderwater)
						secondStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					else
						secondStatus = DrawNewPoly(camera, &face, 0, texture, special);
					break;
				case WATERSIDE_BELOW:
					if (gUnderwater)
						secondStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					else
						secondStatus = DrawNewPoly(camera, &face, 0, texture, special);
					break;
				case WATERSIDE_BOTH:
					if (!gUnderwater) {
						secondStatus = WaterDrawNewPoly(camera, &face, 0, texture, &inverse1, special);
						secondStatus |= WaterDrawNewPoly(camera, &face, 0, texture, &water1, TERPOLY_SOLID);
					} else {
						secondStatus = WaterDrawNewPoly(camera, &face, 0, texture, &water1, special);
						secondStatus |= WaterDrawNewPoly(camera, &face, 0, texture, &inverse1, TERPOLY_SOLID);
					}





					break;
				}
			} else {
				switch (wet) {
				case WATERSIDE_ABOVE:
					if (!submerged)
						secondStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					break;
				case WATERSIDE_BELOW:
					if (submerged)
						secondStatus = DrawNewPoly(camera, &face, 0, texture, TERPOLY_SOLID);
					break;
				case WATERSIDE_BOTH:
					secondStatus = WaterDrawNewPoly(camera, &face, 0, texture, &water1, TERPOLY_SOLID);
					break;
				}
			}
		}





drawwater:
		if (wet == WATERSIDE_BOTH)
			DrawWaterPoly(terrain, camera, &ground, heights, 1, secondPlane, firstPlane);
		else if (wet != WATERSIDE_ABOVE)
			DrawWaterPoly(terrain, camera, &ground, heights, 0, secondPlane, firstPlane);


		if (!firstStatus || !secondStatus)
			return;
		bitmap = terrain->images[wallStyle == WALLSTYLE_CASTLE ? WALL_CASCAN : WALL_FORCAN];


		if (tile->flags) {
			raised.verts[0].u = 0.5f;
			raised.verts[0].v = 0.5f;
			raised.verts[1].u = bitmap->size.width - 0.5;
			raised.verts[1].v = 0.5f;
			raised.verts[2].u = bitmap->size.width - 0.5;
			raised.verts[2].v = bitmap->size.height - 0.5;
			raised.verts[3].u = 0.5f;
			raised.verts[3].v = bitmap->size.height - 0.5;


			if ((tile->flags & TILE_NE || tile->flags & TILE_NW) && !submerged) {
				facing = DotProduct(camera->position, secondPlane->normal);
				planeDistance = DotProduct(secondPlane->normal, raised.verts[0].pos);
				facing -= planeDistance;


				if (facing >= -1.0f) {
					face.count = 3;


					if (!flipped) {
						memcpy(&face.verts[0], &raised.verts[0], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[1], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &raised.verts[2], sizeof(TerrainVertex));
					} else {
						memcpy(&face.verts[0], &raised.verts[3], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[0], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &raised.verts[1], sizeof(TerrainVertex));
					}





					DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_SOLID);
				}
			}





			if ((tile->flags & TILE_SE || tile->flags & TILE_SW) && !submerged) {
				facing = DotProduct(camera->position, firstPlane->normal);
				planeDistance = DotProduct(firstPlane->normal, raised.verts[2].pos);
				facing -= planeDistance;


				if (facing >= -1.0f) {
					face.count = 3;


					if (!flipped) {
						memcpy(&face.verts[0], &raised.verts[2], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[3], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &raised.verts[0], sizeof(TerrainVertex));
					} else {
						memcpy(&face.verts[0], &raised.verts[1], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[2], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &raised.verts[3], sizeof(TerrainVertex));
					}





					DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_SOLID);
				}
			}





			if (wallStyle == WALLSTYLE_CASTLE) {
				northSouth = WALL_CASWAL;
				eastWest = WALL_CASWAL;
				diagonalNE = WALL_CASWAL;
				diagonalNW = WALL_CASWAL;
			} else {
				northSouth = parity;
				eastWest = parity ^ 1;
				diagonalNE = northSouth + 2;
				diagonalNW = eastWest + 2;
			}





			if ((tile->flags & TILE_WALL_N) && !submerged) {
				facing = DotProduct(camera->position, s_wall_N);
				facing -= raised.verts[1].pos[2];


				if (facing >= -1.0f) {
					bitmap = terrain->images[northSouth];
					face.count = 4;
					memcpy(&face.verts[0], &raised.verts[1], sizeof(TerrainVertex));
					memcpy(&face.verts[1], &raised.verts[0], sizeof(TerrainVertex));
					memcpy(&face.verts[2], &ground.verts[0], sizeof(TerrainVertex));
					memcpy(&face.verts[3], &ground.verts[1], sizeof(TerrainVertex));
					face.verts[0].u = 0.5f;
					face.verts[0].v = 0.5f;
					face.verts[1].u = bitmap->size.width - 0.5;
					face.verts[1].v = 0.5f;
					face.verts[2].u = bitmap->size.width - 0.5;
					face.verts[2].v = bitmap->size.height - 0.5;
					face.verts[3].u = 0.5f;
					face.verts[3].v = bitmap->size.height - 0.5;
					DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
				}
			}





			if ((tile->flags & TILE_WALL_W) && !submerged) {
				facing = DotProduct(camera->position, s_wall_W);
				facing += raised.verts[0].pos[0];


				if (facing >= -1.0f) {
					bitmap = terrain->images[eastWest];
					face.count = 4;
					memcpy(&face.verts[0], &raised.verts[0], sizeof(TerrainVertex));
					memcpy(&face.verts[1], &raised.verts[3], sizeof(TerrainVertex));
					memcpy(&face.verts[2], &ground.verts[3], sizeof(TerrainVertex));
					memcpy(&face.verts[3], &ground.verts[0], sizeof(TerrainVertex));
					face.verts[0].u = 0.5f;
					face.verts[0].v = 0.5f;
					face.verts[1].u = bitmap->size.width - 0.5;
					face.verts[1].v = 0.5f;
					face.verts[2].u = bitmap->size.width - 0.5;
					face.verts[2].v = bitmap->size.height - 0.5;
					face.verts[3].u = 0.5f;
					face.verts[3].v = bitmap->size.height - 0.5;
					DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
				}
			}





			if ((tile->flags & TILE_WALL_S) && !submerged) {
				facing = DotProduct(camera->position, s_wall_S);
				facing += raised.verts[3].pos[2];


				if (facing >= -1.0f) {
					bitmap = terrain->images[northSouth];
					face.count = 4;
					memcpy(&face.verts[0], &raised.verts[3], sizeof(TerrainVertex));
					memcpy(&face.verts[1], &raised.verts[2], sizeof(TerrainVertex));
					memcpy(&face.verts[2], &ground.verts[2], sizeof(TerrainVertex));
					memcpy(&face.verts[3], &ground.verts[3], sizeof(TerrainVertex));
					face.verts[0].u = 0.5f;
					face.verts[0].v = 0.5f;
					face.verts[1].u = bitmap->size.width - 0.5;
					face.verts[1].v = 0.5f;
					face.verts[2].u = bitmap->size.width - 0.5;
					face.verts[2].v = bitmap->size.height - 0.5;
					face.verts[3].u = 0.5f;
					face.verts[3].v = bitmap->size.height - 0.5;
					DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
				}
			}





			if ((tile->flags & TILE_WALL_E) && !submerged) {
				facing = DotProduct(camera->position, s_wall_E);
				facing -= raised.verts[2].pos[0];


				if (facing >= -1.0f) {
					bitmap = terrain->images[eastWest];
					face.count = 4;
					memcpy(&face.verts[0], &raised.verts[2], sizeof(TerrainVertex));
					memcpy(&face.verts[1], &raised.verts[1], sizeof(TerrainVertex));
					memcpy(&face.verts[2], &ground.verts[1], sizeof(TerrainVertex));
					memcpy(&face.verts[3], &ground.verts[2], sizeof(TerrainVertex));
					face.verts[0].u = 0.5f;
					face.verts[0].v = 0.5f;
					face.verts[1].u = bitmap->size.width - 0.5;
					face.verts[1].v = 0.5f;
					face.verts[2].u = bitmap->size.width - 0.5;
					face.verts[2].v = bitmap->size.height - 0.5;
					face.verts[3].u = 0.5f;
					face.verts[3].v = bitmap->size.height - 0.5;
					DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
				}
			}





			if ((tile->flags & TILE_BLOCK) != TILE_BLOCK && (tile->flags & TILE_BLOCK)) {
				if ((tile->flags & TILE_NE) && !submerged) {
					facing = DotProduct(camera->position, s_wall_NE);
					planeDistance = DotProduct(s_wall_NE, raised.verts[0].pos);
					facing -= planeDistance;


					if (facing < -1.0f) {
						bitmap = terrain->images[diagonalNE];
						face.count = 4;
						memcpy(&face.verts[0], &raised.verts[0], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[2], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &ground.verts[2], sizeof(TerrainVertex));
						memcpy(&face.verts[3], &ground.verts[0], sizeof(TerrainVertex));
						face.verts[0].u = 0.5f;
						face.verts[0].v = 0.5f;
						face.verts[1].u = bitmap->size.width - 0.5;
						face.verts[1].v = 0.5f;
						face.verts[2].u = bitmap->size.width - 0.5;
						face.verts[2].v = bitmap->size.height - 0.5;
						face.verts[3].u = 0.5f;
						face.verts[3].v = bitmap->size.height - 0.5;
						DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
					}
				}





				if ((tile->flags & TILE_SW) && !submerged) {
					facing = DotProduct(camera->position, s_wall_SW);
					planeDistance = DotProduct(s_wall_SW, raised.verts[2].pos);
					facing -= planeDistance;


					if (facing < -1.0f) {
						bitmap = terrain->images[diagonalNE];
						face.count = 4;
						memcpy(&face.verts[0], &raised.verts[2], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[0], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &ground.verts[0], sizeof(TerrainVertex));
						memcpy(&face.verts[3], &ground.verts[2], sizeof(TerrainVertex));
						face.verts[0].u = 0.5f;
						face.verts[0].v = 0.5f;
						face.verts[1].u = bitmap->size.width - 0.5;
						face.verts[1].v = 0.5f;
						face.verts[2].u = bitmap->size.width - 0.5;
						face.verts[2].v = bitmap->size.height - 0.5;
						face.verts[3].u = 0.5f;
						face.verts[3].v = bitmap->size.height - 0.5;
						DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
					}
				}





				if ((tile->flags & TILE_NW) && !submerged) {
					facing = DotProduct(camera->position, s_wall_NW);
					planeDistance = DotProduct(s_wall_NW, raised.verts[3].pos);
					facing -= planeDistance;


					if (facing < -1.0f) {
						bitmap = terrain->images[diagonalNW];
						face.count = 4;
						memcpy(&face.verts[0], &raised.verts[3], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[1], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &ground.verts[1], sizeof(TerrainVertex));
						memcpy(&face.verts[3], &ground.verts[3], sizeof(TerrainVertex));
						face.verts[0].u = 0.5f;
						face.verts[0].v = 0.5f;
						face.verts[1].u = bitmap->size.width - 0.5;
						face.verts[1].v = 0.5f;
						face.verts[2].u = bitmap->size.width - 0.5;
						face.verts[2].v = bitmap->size.height - 0.5;
						face.verts[3].u = 0.5f;
						face.verts[3].v = bitmap->size.height - 0.5;
						DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
					}
				}





				if ((tile->flags & TILE_SE) && !submerged) {
					facing = DotProduct(camera->position, s_wall_SE);
					planeDistance = DotProduct(s_wall_SE, raised.verts[1].pos);
					facing -= planeDistance;


					if (facing < -1.0f) {
						bitmap = terrain->images[diagonalNW];
						face.count = 4;
						memcpy(&face.verts[0], &raised.verts[1], sizeof(TerrainVertex));
						memcpy(&face.verts[1], &raised.verts[3], sizeof(TerrainVertex));
						memcpy(&face.verts[2], &ground.verts[3], sizeof(TerrainVertex));
						memcpy(&face.verts[3], &ground.verts[1], sizeof(TerrainVertex));
						face.verts[0].u = 0.5f;
						face.verts[0].v = 0.5f;
						face.verts[1].u = bitmap->size.width - 0.5;
						face.verts[1].v = 0.5f;
						face.verts[2].u = bitmap->size.width - 0.5;
						face.verts[2].v = bitmap->size.height - 0.5;
						face.verts[3].u = 0.5f;
						face.verts[3].v = bitmap->size.height - 0.5;
						DrawNewPoly(camera, &face, bitmap, 0, TERPOLY_WALL);
					}
				}
			}
		}
	}





	if (g_CardFlag) {
		light >>= 3;


		if (light > MAX_SHADE)
			light = MAX_SHADE;
	}





	for (object = terrain->objects[tileIndex]; object; object = object->next) {
		if (object->type >= OBJTYPE_TREE && object->type <= OBJTYPE_TREE) {
			view[0] = object->position[0];
			view[1] = object->position[1] + 1024.0 + 512.0;
			view[2] = object->position[2];
			Camera_TransformVert(camera, view, view);
			object->ambient = (int)terrain_lightfade(light, view[2]);


			if (object->ambient < 1)
				object->ambient = 1;


			if (object->ambient > MAX_SHADE)
				object->ambient = MAX_SHADE;
			object->ambient = -object->ambient;
			gPostObjs[gNumPostObjs++] = object;


			if (!g_CardFlag)
				AddTreeSprite(camera, object);
			else
				Card_StoreTreeSprite(camera, object);


			if (gNumPostObjs >= MAX_POST_OBJS)
				assert(gNumPostObjs < MAX_POST_OBJS);
		} else if (gNumPostObjs < MAX_POST_OBJS)
			gPostObjs[gNumPostObjs++] = object;
	}
}

static void AddTreeSprite(Camera *camera, GraphObj *object)
{
	PolyVert corners[2];
	Part *part;
	PartPoly *face;
	vec3_t pos, direction, local, offset, center;
	int width, height, light;
	TerrainList sprite;

	if (g_CardFlag)
		return;
	if (object->model->parts->tallestSprite == -1)
		return;
	part = object->model->parts;
	face = &part->polys[0][part->tallestSprite];
	local[0] = local[1] = local[2] = 0;
	VectorCopy(part->spritePosition, offset);
	Vec3_AddVec3(local, offset);
	Vec3_MulMat3Copy(local, object->basis, center);
	Vec3_AddVec3(center, object->position);
	VectorSubtract(camera->position, center, direction);
	VectorNormalize(direction);
	direction[1] *= 0.5;
	VectorScale(direction, 1024, direction);
	VectorAdd(direction, center, center);
	Camera_TransformVert(camera, center, pos);
	if (pos[2] < 512.0f)
		return;
	if (gPCCamFlag && g_NewCameraFlag && pos[2] < 2048.0f)
		return;
	width = part->corners[0][face->firstCorner].u;
	height = part->corners[0][face->firstCorner].v;
	corners[0].v[0] = pos[0] - ((width >> 1) << g_modtexmip);
	corners[0].v[1] = pos[1] + ((height >> 1) << g_modtexmip);
	corners[0].v[2] = pos[2];
	corners[1].v[0] = pos[0] + ((width >> 1) << g_modtexmip);
	corners[1].v[1] = pos[1] - ((height >> 1) << g_modtexmip);
	corners[1].v[2] = pos[2];
	sprite.count = 2;
	Camera_ProjectVert3(camera, corners[0].v, sprite.verts[0].pos);
	Camera_ProjectVert3(camera, corners[1].v, sprite.verts[1].pos);
	light = object->ambient;
	sprite.verts[1].pos[0] -= sprite.verts[0].pos[0];
	sprite.verts[1].pos[1] -= sprite.verts[0].pos[1];
	sprite.verts[0].light = -light;
	Terrain_AddPoly(part->textures[face->texture], 0, &sprite, TERPOLY_TREE, sprite.verts[0].pos[2], 1, 0, 0);
}

static void Card_StoreTreeSprite(Camera *camera, GraphObj *object)
{
	Part *part;
	PartPoly *face;
	vec3_t offset, center, pos, local, direction;

	if (!g_CardFlag)
		return;
	if (object->model->parts->tallestSprite == -1)
		return;
	part = object->model->parts;
	face = &part->polys[0][part->tallestSprite];
	local[0] = local[1] = local[2] = 0;
	VectorCopy(part->spritePosition, offset);
	Vec3_AddVec3(local, offset);
	Vec3_MulMat3Copy(local, object->basis, center);
	Vec3_AddVec3(center, object->position);
	VectorSubtract(camera->position, center, direction);
	VectorNormalize(direction);
	direction[1] *= 0.5;
	VectorScale(direction, 1024, direction);
	VectorAdd(direction, center, center);
	Camera_TransformVert(camera, center, pos);
	if (pos[2] < 512.0f)
		return;
	if (gPCCamFlag && g_NewCameraFlag && pos[2] < 2048.0f)
		return;
	TPoly_AddSpriteItem(SPRITEITEM_TREE, object, part, face, pos, 0, 0, 0, 0, 0, 0);
}
