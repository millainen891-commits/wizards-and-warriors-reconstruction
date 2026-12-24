#include <string.h>
#include <math.h>
#include "camera.h"
#include "graphobj.h"
#include "bspmodel.h"
#include "cardctrl.h"
#include "collide.h"
#include "d6glob.h"
#include "dynlight.h"
#include "frustum.h"
#include "newcam.h"
#include "newclip.h"
#include "pointlgt.h"
#include "runtime.h"
#include "terbsp.h"
#include "vector.h"
#include "wlight.h"
#include "palette.h"
#include "bsp.h"

vec3_t bsp_cambase;
BSPFile *BSPWorld;

float *g_cambase;
float g_maxscale;
float g_jhpxcenter;
float g_jhpycenter;
float g_maxscreenscaleinv;
static BSPPoly s_bspterpolys[MAX_BSPTERPOLYS];
u8 s_quitrecursion;

u16 s_oldfpucw;
static i16 s_curleaf;
u16 *oldfpucw;
float g_invz;
float (*g_viewmat)[3];

Camera *g_worldcam = NULL;
BSPFile *g_worldmodel = NULL;
static vec3_t g_tvecs[3][2] = {
	{ { 0, 0, 1 }, { 0, 1, 0 } },
	{ { 1, 0, 0 }, { 0, 0, 1 } },
	{ { 1, 0, 0 }, { 0, 1, 0 } }
};

int g_numwaterpolys = 0, g_nosideh2o = 0;

static int s_numterpolys = 0;

void MakeLightVecs(vec3_t vecs[2], const dplane_t *p)
{
	int type;

	type = p->type;
	if (type == PLANE_ANYY && fabs(p->normal[1]) < 0.95) {
		if (fabs(p->normal[0]) > fabs(p->normal[2]))
			type = PLANE_ANYX;
		else
			type = PLANE_ANYZ;
	}

	switch (type) {
	case PLANE_X:
	case PLANE_ANYX:
		VectorCopy(g_tvecs[0][0], vecs[0]);
		VectorCopy(g_tvecs[0][1], vecs[1]);
		break;
	case PLANE_Y:
	case PLANE_ANYY:
		VectorCopy(g_tvecs[1][0], vecs[0]);
		VectorCopy(g_tvecs[1][1], vecs[1]);
		break;
	case PLANE_Z:
	case PLANE_ANYZ:
		VectorCopy(g_tvecs[2][0], vecs[0]);
		VectorCopy(g_tvecs[2][1], vecs[1]);
		break;
	}
}

void bsp_project_point(const Camera *camera, const vec3_t in, vec3_t out)
{
	float invz;

	invz = 1.0f / in[2];
	out[0] = camera->center_x + in[0] * invz * camera->scale;
	out[1] = camera->center_y - in[1] * invz * camera->scale;
	out[2] = in[2];
}

void bsp_transform_point(const Camera *camera, const vec3_t in, vec3_t out)
{
	vec3_t local;

	VectorSubtract(in, bsp_cambase, local);
	Vec3_MulMat3Copy(local, camera->transpose, out);
}

static int s_numsortednodes;

void bsp_find_current_leaf(BSPFile *bsp, Camera *camera, i16 nodenum)
{
	dplane_t *planes, *plane;
	int planenum;
	i16 front, back, leaf;
	u8 side;
	float distance;

	if (s_quitrecursion)
		return;

	if (nodenum < 0) {
		leaf = -(nodenum + 1);
		s_curleaf = leaf;
		s_quitrecursion = 1;
	} else {
		planes = bsp->dplanes;
		front = bsp->dnodes[nodenum].children[0];
		back = bsp->dnodes[nodenum].children[1];
		planenum = bsp->dnodes[nodenum].planenum;
		plane = &planes[planenum];
		distance = DotProduct(bsp_cambase, plane->normal);
		distance -= plane->dist;
		side = distance > 0;
		bsp_find_current_leaf(bsp, camera, !side ? back : front);
	}
}

void bsp_add_leaf_obj(GraphObj *obj)
{
	for (; obj; obj = obj->next) {
		if (gNumPostObjs < MAX_POST_OBJS)
			gPostObjs[gNumPostObjs++] = obj;
	}
}

void bsp_check_visible_set(BSPFile *bsp)
{
	u8 mask, bit, *vis;
	dmodel_t *model;
	int facenum, j, cursor, first, total, leafnum;

	model = &bsp->dmodels[0];
	total = model->visleafs;
	if (!s_curleaf || s_curleaf >= bsp->numleafs || bsp->dleafs[s_curleaf].visofs == -1) {
		for (facenum = 0; facenum < bsp->numfaces; facenum++)
			s_faceisvisible[facenum] = 1;
		return;
	}

	cursor = bsp->dleafs[s_curleaf].visofs;
	vis = bsp->dvisdata + cursor;
	for (cursor = 0, leafnum = 0; leafnum < total; cursor++) {
		if (!vis[cursor]) {
			leafnum += 8 * vis[cursor + 1];
			cursor++;
		} else {
			for (mask = 1, bit = 0; bit < 8; bit++, mask <<= 1, leafnum++) {
				if (vis[cursor] & mask) {
					bsp_add_leaf_obj(bsp->leaf_objs[leafnum + 1]);
					for (first = bsp->dleafs[leafnum + 1].firstmarksurface, j = 0;
					     j < bsp->dleafs[leafnum + 1].nummarksurfaces; j++, first++) {
						facenum = bsp->dmarksurfaces[first];
						s_faceisvisible[facenum] = 1;
					}
				}
			}
		}
	}
}

int bbox_inside_plane(const i16 *mins, const i16 *maxs, const FrustumPlane *p)
{
	i16 corner[3];
	int i;

	for (i = 0; i < 3; i++) {
		if (*(int *)&p->normal[i] >= 0)
			corner[i] = maxs[i];
		else
			corner[i] = mins[i];
	}

	return DotProduct(corner, p->normal) >= p->dist;
}

u8 node_in_frustum(const dnode_t *node, Camera *camera)
{
	int i;

	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		if (g_skipfar && i == FRUSTUM_FAR)
			continue;
		if (!bbox_inside_plane(node->mins, node->maxs, &camera->planes[i]))
			return 0;
	}

	return 1;
}

void bsp_walk_nodes(BSPFile *bsp, Camera *camera, i16 nodenum, u8 clip)
{
	dnode_t *node;
	int planenum;
	dplane_t *plane;
	float distance;

	if (nodenum < 0)
		return;

	if (clip) {
		if (!node_in_frustum(&bsp->dnodes[nodenum], camera))
			return;
		clip = 1;
	}

	node = &bsp->dnodes[nodenum];
	planenum = node->planenum;
	plane = &bsp->dplanes[planenum];
	distance = DotProduct(bsp_cambase, plane->normal);
	distance -= plane->dist;
	if (distance > 0) {
		bsp_walk_nodes(bsp, camera, node->children[1], clip);
		g_nodeorder[nodenum] = s_numsortednodes;
		s_nodeclip[s_numsortednodes] = clip;
		s_nodesort[s_numsortednodes++] = nodenum;
		bsp_walk_nodes(bsp, camera, bsp->dnodes[nodenum].children[0], clip);
	} else {
		bsp_walk_nodes(bsp, camera, bsp->dnodes[nodenum].children[0], clip);
		g_nodeorder[nodenum] = s_numsortednodes;
		s_nodeclip[s_numsortednodes] = clip;
		s_nodesort[s_numsortednodes++] = nodenum;
		bsp_walk_nodes(bsp, camera, bsp->dnodes[nodenum].children[1], clip);
	}
}

static void bsp_set_cam_values(BSPFile *bsp, Camera *camera)
{
	World2BspTrans(bsp, camera->position, bsp_cambase);
	g_maxscale = camera->scale;
	g_maxscreenscaleinv = camera->inv_scale;
	g_jhpxcenter = camera->center_x;
	g_jhpycenter = camera->center_y;
	g_viewmat = camera->transpose;
	g_cambase = bsp_cambase;
}

void bsp_init_lists(BSPFile *bsp, Camera *camera)
{
	int i;

	bsp_set_cam_values(bsp, camera);
	ael_reset_lists(camera);

	for (i = 0; i < MAX_NODEORDER; i++)
		g_nodeorder[i] = -1;
	memset(s_faceisvisible, 0, bsp->numfaces);
	s_numsortednodes = 0;
	s_quitrecursion = 0;
}

extern int g_fullbright;
extern void asm_transform_proj_vec(float *, float *);

int g_bfacenum;

u8 bsp_sort(BSPFile *bsp, Camera *camera)
{
	float maxinvz, distance;
	dplane_t *plane;
	dnode_t *node;
	texinfo_t *tex;
	WaterPoly *water;
	int key, k, edge, i, terrain, mip, j, type;
	BSPPoly input, clipped, *poly;
	dface_t *face;
	u16 count, first;
	LightMap *light;

	if (!bsp)
		return 0;
	if (bsp->complete != 1)
		return 0;
	if (bsp->mipmap && bsp->light_flag) {
		CalcSCMipDists(camera);
		MarkDynLights(bsp);
	} else
		CalcMipDists(camera);

	g_worldmodel = bsp;
	g_worldcam = camera;
	g_numwaterpolys = 0;
	CreateWorldFrustum(bsp, camera);
	bsp_init_lists(bsp, camera);
	if (!gPCCamFlag || !g_NewCameraFlag)
		bsp_find_current_leaf(bsp, camera, bsp->dmodels[0].headnode[0]);
	bsp_check_visible_set(bsp);
	bsp_walk_nodes(bsp, camera, bsp->dmodels[0].headnode[0], 1);
	ptl_modify_lighttable(bsp);

	for (i = s_numsortednodes - 1; i >= 0; i--) {
		key = i << 16;
		node = &bsp->dnodes[s_nodesort[i]];
		first = node->firstface;
		count = node->numfaces;

		for (j = 0; j < count; j++) {
			type = LIQUID_NONE;
			terrain = 0;
			if (pavailedge > g_edgelimit || pavailsurf > g_surflimit)
				continue;
			if (!s_faceisvisible[first + j])
				continue;
			face = &bsp->dfaces[first + j];
			light = &bsp->surface_lights[first + j];
			g_bfacenum = first + j;
			plane = &bsp->dplanes[face->planenum];
			tex = &bsp->texinfo[face->texinfo];

			if (tex->miptex == MIPTEX_NONE)
				continue;
			if ((tex->miptex & MIPTEX_TERRAIN) && tex->miptex > 0) {
				if (plane->normal[1] != 1 && plane->normal[1] != -1)
					continue;
				terrain = 1;
			}
			if ((tex->miptex & MIPTEX_WATER) && !terrain && plane->normal[1] == 0 && g_nosideh2o)
				continue;
			if (bsp->transwater && !terrain && (tex->miptex & MIPTEX_WATER) &&
			    g_numwaterpolys < MAX_WATERPOLYS)
				type = LIQUID_WATER;

			if (bsp->mipmap && bsp->light_flag && !terrain && light->lights)
				AddDynamicLightsToSurf(bsp, first + j);

			distance = DotProduct(bsp_cambase, plane->normal) - plane->dist;
			if (face->side == 1) {
				if (distance > BACKFACE_EPSILON)
					continue;
			} else {
				if (distance < -BACKFACE_EPSILON)
					continue;
			}

			for (k = 0; k < face->numedges; k++) {
				edge = bsp->dsurfedges[face->firstedge + k];
				edge = edge < 0 ? bsp->dedges[-edge].v[1] : bsp->dedges[edge].v[0];
				VectorCopy(bsp->dvertexes[edge].point, input.verts[k].xyz);
				input.verts[k].marker = (bsp->cornerFlags[first + j] & (1 << k)) != 0;
				if (g_fullbright || bsp->exterior)
					input.verts[k].light = MAX_SHADE;
				else {
					input.verts[k].light = bsp->dlightdata[face->firstedge + k];
					if (input.verts[k].light > MAX_SHADE)
						input.verts[k].light = MAX_SHADE;
					if (input.verts[k].light < 0)
						input.verts[k].light = 0;
				}
			}
			input.numverts = face->numedges;

			if (s_nodeclip[i]) {
				clipped.numverts = 0;
				if (!ClipBSPPolyToFrustum(camera->planes, &input, &clipped))
					continue;
				poly = &clipped;
			} else
				poly = &input;

			maxinvz = 0;
			if (terrain)
				TerBSP_DrawBSPPolyAsTerrain(bsp, poly, camera, camera->canvas, camera->depth, 1);
			for (k = 0; k < poly->numverts; k++) {
				asm_transform_proj_vec(poly->verts[k].xyz, poly->verts[k].xyz);
				if (g_invz > maxinvz)
					maxinvz = g_invz;
				poly->verts[k].light = jhp_bsp_lightfade(poly->verts[k].light + g_tlightadj,
				    poly->verts[k].xyz[2]);
			}

			if (type && bsp->transwater) {
				water = &s_waterpolys[g_numwaterpolys++];
				memcpy(&water->polygon, poly, sizeof(BSPPoly));
				if (bsp->mipmap)
					water->mip = GetMipLevel(maxinvz * camera->scale);
				else
					water->mip = 0;
				water->key = key;
				water->face = face;
				water->plane = plane;
				water->facenum = g_bfacenum;
			} else {
				for (k = 0; k < poly->numverts; k++) {
					if (!ael_add_edge(camera, &poly->verts[k], &poly->verts[(k + 1) % poly->numverts])) {
						ptl_cleanup_lighttable(bsp);
						return 0;
					}
				}
				if (bsp->mipmap)
					mip = GetMipLevel(maxinvz * camera->scale);
				else
					mip = 0;
				if (!ael_add_surf(key, face->texinfo, plane, mip, g_bfacenum)) {
					ptl_cleanup_lighttable(bsp);
					return 0;
				}
			}
		}
	}
	AddEntities(bsp, camera);
	ptl_cleanup_lighttable(bsp);
	return 1;
}

void bsp_DrawWater(BSPFile *bsp, Camera *camera)
{
	int i, j;
	WaterPoly *water;
	BSPPoly *poly;

	if (bsp->complete != 1 || !g_numwaterpolys)
		return;

	ael_reset_lists(camera);
	for (i = 0; i < g_numwaterpolys; i++) {
		water = &s_waterpolys[i];
		poly = &water->polygon;
		for (j = 0; j < poly->numverts; j++) {
			if (!ael_add_edge(camera, &poly->verts[j], &poly->verts[(j + 1) % poly->numverts]))
				return;
		}
		if (!ael_add_surf(water->key, water->face->texinfo, water->plane, water->mip, water->facenum))
			return;
	}
}

i16 bsp_getleaf_r(const BSPFile *bsp, const vec3_t point, i16 nodenum)
{
	const dnode_t *node;
	i16 back, front;
	const dplane_t *plane;
	float distance;
	int planenum;

	if (nodenum < 0)
		return -(nodenum + 1);

	node = &bsp->dnodes[nodenum];
	front = node->children[0];
	back = node->children[1];
	planenum = node->planenum;
	plane = &bsp->dplanes[planenum];
	distance = DotProduct(point, plane->normal);
	distance -= plane->dist;
	if (distance > 0)
		return bsp_getleaf_r(bsp, point, front);
	else
		return bsp_getleaf_r(bsp, point, back);
}

int bsp_getleafcontents(const BSPFile *bsp, const vec3_t point)
{
	vec3_t local;

	World2BspTrans(bsp, point, local);
	return bsp->dleafs[bsp_getleaf_r(bsp, local, 0)].contents;
}

int bsp_floatlava(const BSPFile *bsp, vec3_t point)
{
	vec3_t local;
	int leaf;

	World2BspTrans(bsp, point, local);
	leaf = bsp_getleaf_r(bsp, local, 0);
	if (bsp->dleafs[leaf].contents != CONTENTS_LAVA)
		return 0;

	point[1] = Collide_BspWaterY(point) + 16;
	return 1;
}

void bsp_3DCard_PolyDraw(dface_t *face, int clip, int facenum)
{
	int type, terrain, i, j, edge, k;
	texinfo_t *tex;
	dplane_t *plane;
	LightMap *light;
	vec3_t lightvecs[2], delta;
	float distance, maxinvz;
	BSPPoly input, clipped, *poly;
	vec2_t offset, uv[MAX_POLY_VERTS], lightuv[MAX_POLY_VERTS];
	u8 mip;
	CardWaterPoly *water;
	Texture *texture;
	Pal16 *palette;

	type = LIQUID_NONE;
	terrain = 0;
	tex = &g_worldmodel->texinfo[face->texinfo];
	plane = &g_worldmodel->dplanes[face->planenum];
	light = &g_worldmodel->surface_lights[facenum];
	MakeLightVecs(lightvecs, plane);
	if (tex->miptex == MIPTEX_NONE || tex->miptex < 0)
		return;

	if (tex->miptex & MIPTEX_TERRAIN) {
		if ((plane->normal[1] != 1 && plane->normal[1] != -1) || s_numterpolys >= MAX_BSPTERPOLYS)
			return;
		terrain = 1;
	}
	if (!terrain) {
		if ((tex->miptex & MIPTEX_WATER) && plane->normal[1] == 0 && g_nosideh2o)
			return;
		if ((tex->miptex & MIPTEX_WATER) && s_numwpolys < MAX_CARDWATERPOLYS)
			type = LIQUID_WATER;
		else if ((tex->miptex & MIPTEX_LAVA) && s_numwpolys < MAX_CARDWATERPOLYS)
			type = LIQUID_LAVA;
		if (light->lights)
			Card_AddDynamicLightsToSurf(g_worldmodel, facenum, lightvecs);
	}

	distance = DotProduct(bsp_cambase, plane->normal) - plane->dist;
	if (face->side == 1) {
		if (distance > BACKFACE_EPSILON)
			return;
	} else {
		if (distance < -BACKFACE_EPSILON)
			return;
	}

	for (i = 0, j = face->numedges - 1; j >= 0; i++, j--) {
		edge = g_worldmodel->dsurfedges[face->firstedge + j];
		if (edge < 0)
			k = g_worldmodel->dedges[-edge].v[1];
		else
			k = g_worldmodel->dedges[edge].v[0];
		VectorCopy(g_worldmodel->dvertexes[k].point, input.verts[i].xyz);
		input.verts[i].marker = (g_worldmodel->cornerFlags[facenum] & (1 << j)) != 0;
		input.verts[i].light = 255;
	}
	input.numverts = face->numedges;

	if (clip) {
		clipped.numverts = 0;
		if (!ClipBSPPolyToFrustum(g_worldcam->planes, &input, &clipped))
			return;
		poly = &clipped;
	} else
		poly = &input;

	if (terrain) {
		memcpy(&s_bspterpolys[s_numterpolys], poly, sizeof(BSPPoly));
		s_numterpolys++;
		return;
	}
	if (!poly->verts[0].marker)
		return;

	offset[0] = tex->vecs[0][3] / 4.0f;
	offset[1] = tex->vecs[1][3] / 4.0f;
	maxinvz = 0;

	for (i = 0; i < poly->numverts; i++) {
		VectorSubtract(poly->verts[i].xyz, tex->point, delta);
		uv[i][0] = (DotProduct(delta, tex->vecs[0]) + offset[0]) / 32.0f;
		uv[i][1] = (DotProduct(delta, tex->vecs[1]) + offset[1]) / 32.0f;
		lightuv[i][0] = (DotProduct(poly->verts[i].xyz, lightvecs[0]) - light->texmins[0]) / 32.0;
		lightuv[i][1] = (DotProduct(poly->verts[i].xyz, lightvecs[1]) - light->texmins[1]) / 32.0;
		lightuv[i][0] /= 16.0;
		lightuv[i][1] /= 16.0;
		asm_transform_proj_vec(poly->verts[i].xyz, poly->verts[i].xyz);
		poly->verts[i].xyz[0] += g_worldcam->x;
		poly->verts[i].xyz[1] += g_worldcam->y;
		if (poly->verts[i].xyz[0] > 600.0f)
			j = i;
		if (g_invz > maxinvz)
			maxinvz = g_invz;
		poly->verts[i].light = 255;
	}

	if (g_worldmodel->mipmap)
		mip = GetMipLevel(maxinvz * g_worldcam->scale);
	else
		mip = 0;

	if (type) {
		water = &s_bspwpolys[s_numwpolys++];
		memcpy(&water->polygon, poly, sizeof(BSPPoly));
		memcpy(water->uv, uv, sizeof(uv));
		water->type = type;
		if (type == LIQUID_WATER && g_worldmodel->transwater)
			water->alpha = 128;
		else
			water->alpha = 255;
	} else {
		if (!(tex->miptex & MIPTEX_WATER) && !(tex->miptex & MIPTEX_LAVA)) {
			texture = g_worldmodel->wad->textures[tex->miptex & MIPTEX_INDEX];
			palette = g_worldmodel->wad->palettes[texture->palette];
			Card_DrawTri(poly, uv, lightuv, texture, palette, mip,
			    &g_worldmodel->surface_lights[facenum]);
		}
	}
}

static void terbsp_3DCard_PolyDraw(dface_t *face, int clip, int facenum)
{
	texinfo_t *tex;
	u8 mip;
	int j, i, k, type, edge;
	Pal16 *palette;
	CardWaterPoly *water;
	BSPPoly input, clipped, *poly;
	vec3_t delta;
	vec2_t uv[MAX_POLY_VERTS], offset;
	float maxinvz, distance;
	dplane_t *plane;
	double light;
	Texture *texture;

	type = LIQUID_NONE;
	tex = &g_worldmodel->texinfo[face->texinfo];
	plane = &g_worldmodel->dplanes[face->planenum];
	if (tex->miptex == MIPTEX_NONE || tex->miptex < 0)
		return;

	if ((tex->miptex & MIPTEX_WATER) && plane->normal[1] == 0 && g_nosideh2o)
		return;
	if ((tex->miptex & MIPTEX_WATER) && s_numwpolys < MAX_CARDWATERPOLYS)
		type = LIQUID_WATER;
	else if ((tex->miptex & MIPTEX_LAVA) && s_numwpolys < MAX_CARDWATERPOLYS)
		type = LIQUID_LAVA;

	distance = DotProduct(bsp_cambase, plane->normal) - plane->dist;
	if (face->side == 1) {
		if (distance > BACKFACE_EPSILON)
			return;
	} else {
		if (distance < -BACKFACE_EPSILON)
			return;
	}

	for (i = 0, j = face->numedges - 1; j >= 0; i++, j--) {
		edge = g_worldmodel->dsurfedges[face->firstedge + j];
		if (edge < 0)
			k = g_worldmodel->dedges[-edge].v[1];
		else
			k = g_worldmodel->dedges[edge].v[0];
		VectorCopy(g_worldmodel->dvertexes[k].point, input.verts[i].xyz);
		input.verts[i].marker = (g_worldmodel->cornerFlags[facenum] & (1 << j)) != 0;
		k = i;
		light = g_worldmodel->dlightdata[face->firstedge + j];
		light += g_tlightadj;
		light *= 8.22f;
		input.verts[k].light = light;
		if (input.verts[i].light > 255)
			input.verts[i].light = 255;
		if (input.verts[i].light < 0)
			input.verts[i].light = 0;
	}
	input.numverts = face->numedges;

	if (clip) {
		clipped.numverts = 0;
		if (!ClipBSPPolyToFrustum(g_worldcam->planes, &input, &clipped))
			return;
		poly = &clipped;
	} else
		poly = &input;

	if (!poly->verts[0].marker)
		return;

	offset[0] = tex->vecs[0][3] / 4.0f;
	offset[1] = tex->vecs[1][3] / 4.0f;
	maxinvz = 0;

	for (i = 0; i < poly->numverts; i++) {
		VectorSubtract(poly->verts[i].xyz, tex->point, delta);
		uv[i][0] = (DotProduct(delta, tex->vecs[0]) + offset[0]) / 32.0f;
		uv[i][1] = (DotProduct(delta, tex->vecs[1]) + offset[1]) / 32.0f;
		asm_transform_proj_vec(poly->verts[i].xyz, poly->verts[i].xyz);
		poly->verts[i].xyz[0] += g_worldcam->x;
		poly->verts[i].xyz[1] += g_worldcam->y;
		if (g_invz > maxinvz)
			maxinvz = g_invz;
	}

	if (g_worldmodel->mipmap)
		mip = GetMipLevel(maxinvz * g_worldcam->scale);
	else
		mip = 0;

	if (type) {
		water = &s_bspwpolys[s_numwpolys++];
		memcpy(&water->polygon, poly, sizeof(BSPPoly));
		memcpy(water->uv, uv, sizeof(uv));
		water->type = type;
		if (type == LIQUID_WATER && g_worldmodel->transwater)
			water->alpha = 128;
		else
			water->alpha = 255;
	} else {
		if (!(tex->miptex & MIPTEX_WATER) && !(tex->miptex & MIPTEX_LAVA)) {
			texture = g_worldmodel->wad->textures[tex->miptex & MIPTEX_INDEX];
			palette = g_worldmodel->wad->palettes[texture->palette];
			Card_DrawVLitTri(poly, uv, texture, palette, mip,
			    &g_worldmodel->surface_lights[facenum]);
		}
	}
}

u8 bsp_3DCard_Draw(BSPFile *bsp, Camera *camera, int terrain)
{
	int i, j, facenum;
	dnode_t *node;
	u16 first, count;

	Card_NewModelDraw(1);
	if (!bsp)
		return 0;
	if (bsp->complete != 1)
		return 0;

	g_worldcam = camera;
	g_worldmodel = bsp;
	MarkDynLights(bsp);
	CreateWorldFrustum(bsp, camera);
	bsp_init_lists(bsp, camera);
	if (!gPCCamFlag || !g_NewCameraFlag)
		bsp_find_current_leaf(bsp, camera, bsp->dmodels[0].headnode[0]);
	bsp_check_visible_set(bsp);
	bsp_walk_nodes(bsp, camera, bsp->dmodels[0].headnode[0], 1);
	ptl_modify_lighttable(bsp);

	for (i = s_numsortednodes - 1; i >= 0; i--) {
		node = &bsp->dnodes[s_nodesort[i]];
		first = node->firstface;
		count = node->numfaces;
		for (j = 0; j < count; j++) {
			if (!s_faceisvisible[first + j])
				continue;
			facenum = first + j;
			if (s_nodeclip[i]) {
				if (!terrain)
					bsp_3DCard_PolyDraw(&bsp->dfaces[facenum], 1, facenum);
				else
					terbsp_3DCard_PolyDraw(&bsp->dfaces[facenum], 1, facenum);
			} else {
				if (!terrain)
					bsp_3DCard_PolyDraw(&bsp->dfaces[facenum], 0, facenum);
				else
					terbsp_3DCard_PolyDraw(&bsp->dfaces[facenum], 0, facenum);
			}
		}
	}

	Card_NewModelDraw(1);
	AddEntities(bsp, camera);
	ptl_cleanup_lighttable(bsp);
	return 1;
}

void BSP_D3DWaterDraw(void)
{
	int i;
	CardWaterPoly *water;

	if (s_numwpolys) {
		Card_InitWaterDraw();
		for (i = 0, water = s_bspwpolys; i < s_numwpolys; i++, water++)
			Card_DrawBSPWaterPoly(&water->polygon, water->uv, water->type, water->alpha);
		s_numwpolys = 0;
	}
}

void BSP_D3DTerPolyDraw(BSPFile *bsp, Camera *camera)
{
	int i;
	BSPPoly *poly;

	if (s_numterpolys) {
		Card_NewModelDraw(1);
		for (i = 0, poly = s_bspterpolys; i < s_numterpolys; i++, poly++)
			TerBSP_DrawBSPPolyAsTerrain(bsp, poly, camera, camera->canvas, camera->depth, 0);
		s_numterpolys = 0;
	}
}

void BSP_SetYonClipFlag(BSPFile *bsp, int flag)
{
	if (bsp) {
		if (!bsp->exterior)
			bsp->yon_clip = 1;
		else
			bsp->yon_clip = flag;
	}
}
