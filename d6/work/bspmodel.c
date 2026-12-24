#include <math.h>
#include <string.h>
#include <stddef.h>
#include "camera.h"
#include "bsp.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "newclip.h"
#include "runtime.h"
#include "vector.h"
#include "wlight.h"
#include "bspmodel.h"

#define ON_EPSILON (0.01)
#define MAXEDGES (32)
#define MAX_ENTFACES (128)
#define MAX_ENTITY_NODES (512)
static i16 s_entsort[MAX_ENTITY_NODES];
static vec3_t s_tvecs[2];
#define MAX_RPLANES (256)

#define ENTFACE_BACK (0x01)
#define ENTFACE_FRONT (0x02)

typedef struct {
	i16 numpoints;
	vec4_t pts[MAXEDGES];
	dplane_t *plane;
	u8 markers[MAXEDGES];
} face_t;

i16 g_nodeorder[MAX_NODEORDER];

ModSelect *s_bspms = 0;
static vec3_t g_tvecs[3][2] = {
	{ { 0, 0, 1 }, { 0, 1, 0 } },
	{ { 1, 0, 0 }, { 0, 0, 1 } },
	{ { 1, 0, 0 }, { 0, 1, 0 } }
};

static u8 s_clipent;
static i16 s_entnum;
static i16 s_parent;
static BSPFile *s_mbsp;
static dface_t *s_eface;
static BSPEntity *s_entity;
static int s_subsort;
static int s_numentsort;
static int s_efacenum;
static dmodel_t *s_emodel;
static vec3_t s_viewpt;
static Camera *s_camptr;

extern int g_fullbright;

face_t s_facestack[MAX_ENTFACES];

void PartitionEntityFace_r(BSPFile *, face_t *, i16, int);
extern void asm_rotate_vec(const float *, float *, float [3][3]);
static vec3_t rp_norms[MAX_RPLANES];
static int rplanes[MAX_RPLANES];
static float rp_dists[MAX_RPLANES];

static void SortEntity_r(BSPFile *bsp, const vec3_t viewpt, i16 nodenum)
{
	dnode_t *node;
	dplane_t *plane;
	float distance;

	if (nodenum >= 0) {
		node = &bsp->dnodes[nodenum];
		plane = &bsp->dplanes[node->planenum];
		distance = DotProduct(viewpt, plane->normal);
		distance -= plane->dist;
		if (distance > 0) {
			SortEntity_r(bsp, viewpt, node->children[1]);
			s_entsort[s_numentsort++] = nodenum;
			SortEntity_r(bsp, viewpt, node->children[0]);
		} else {
			SortEntity_r(bsp, viewpt, node->children[0]);
			s_entsort[s_numentsort++] = nodenum;
			SortEntity_r(bsp, viewpt, node->children[1]);
		}
	}
}

static int num_rplanes;

void MakeEntityLightVecs(vec3_t vecs[2], const dplane_t *p)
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

extern void asm_transform_proj_vec(float *, float *);

void D3D_AddLightFace(BSPFile *bsp, face_t *in)
{
	Pal16 *palette;
	CardWaterPoly *water;
	u8 mip;
	BSPPoly *poly, input, clipped;
	mat3_t inverse, rotation;
	int k, i, j;
	LightMap *light;
	vec3_t point, uaxis, origin, vaxis;
	vec2_t uv[MAX_POLY_VERTS], lightuv[MAX_POLY_VERTS];
	float maxinvz, voffset, uoffset, depth, t, s;
	texinfo_t *tex;
	Texture *texture;

	tex = &bsp->texinfo[s_eface->texinfo];
	k = s_efacenum;
	light = &bsp->surface_lights[k];
	if (tex->miptex == MIPTEX_NONE || tex->miptex < 0)
		return;

	for (i = 0, j = in->numpoints - 1; ; i++, j--) {
		if (j < 0)
			break;
		VectorCopy(in->pts[j], input.verts[i].xyz);
		input.verts[i].light = 255;
		input.verts[i].marker = in->markers[j];
	}
	input.numverts = in->numpoints;

	clipped.numverts = 0;
	if (!ClipBSPPolyToFrustum(s_camptr->planes, &input, &clipped))
		return;
	poly = &clipped;
	if (!poly->verts[0].marker)
		return;

	uoffset = tex->vecs[0][3] / 4.0f;
	voffset = tex->vecs[1][3] / 4.0f;
	maxinvz = 0;

	if (s_entity->type == ENTTYPE_ROTATE) {
		Identity(rotation);
		switch (s_entity->axis) {
		case AXIS_X:
			Mat3_RotateX(rotation, s_entity->angle);
			break;
		case AXIS_Y:
			Mat3_RotateY(rotation, s_entity->angle);
			break;
		case AXIS_Z:
			Mat3_RotateZ(rotation, s_entity->angle);
			break;
		}
		Mat3_TransposeCopy(rotation, inverse);
		asm_rotate_vec(tex->vecs[0], uaxis, rotation);
		asm_rotate_vec(tex->vecs[1], vaxis, rotation);
		VectorSubtract(tex->point, s_entity->pivot, origin);
		asm_rotate_vec(origin, origin, rotation);
		VectorAdd(origin, s_entity->pivot, origin);
	}

	for (i = 0; i < poly->numverts; i++) {
		if (s_entity->type == ENTTYPE_ROTATE) {
			VectorAdd(origin, s_emodel->origin, point);
			VectorSubtract(poly->verts[i].xyz, point, point);
			uv[i][0] = (DotProduct(point, uaxis) + uoffset) / 32.0f;
			uv[i][1] = (DotProduct(point, vaxis) + voffset) / 32.0f;

			VectorSubtract(poly->verts[i].xyz, s_emodel->origin, point);
			VectorSubtract(point, s_entity->pivot, point);
			asm_rotate_vec(point, point, inverse);
			VectorAdd(point, s_entity->pivot, point);
			s = (DotProduct(point, s_tvecs[0]) - light->texmins[0]) / 32.0;
			t = (DotProduct(point, s_tvecs[1]) - light->texmins[1]) / 32.0;
		} else {
			VectorAdd(tex->point, s_emodel->origin, point);
			VectorSubtract(poly->verts[i].xyz, point, point);
			uv[i][0] = (DotProduct(point, tex->vecs[0]) + uoffset) / 32.0f;
			uv[i][1] = (DotProduct(point, tex->vecs[1]) + voffset) / 32.0f;

			VectorSubtract(poly->verts[i].xyz, s_emodel->origin, point);
			s = (DotProduct(point, s_tvecs[0]) - light->texmins[0]) / 32.0;
			t = (DotProduct(point, s_tvecs[1]) - light->texmins[1]) / 32.0;
		}
		lightuv[i][0] = s / 16.0;
		lightuv[i][1] = t / 16.0;
		asm_transform_proj_vec(poly->verts[i].xyz, poly->verts[i].xyz);
		poly->verts[i].xyz[0] += s_camptr->x;
		poly->verts[i].xyz[1] += s_camptr->y;

		if (s_bspms) {
			for (k = 0; k < 2; k++) {
				if (s_bspms->low[k] > poly->verts[i].xyz[k])
					s_bspms->low[k] = poly->verts[i].xyz[k];
				if (s_bspms->high[k] < poly->verts[i].xyz[k])
					s_bspms->high[k] = poly->verts[i].xyz[k];
			}
			depth = poly->verts[i].xyz[2] * 16;
			if (s_bspms->low[2] > depth)
				s_bspms->low[2] = depth;
			if (s_bspms->high[2] < depth)
				s_bspms->high[2] = depth;
		}
		if (g_invz > maxinvz)
			maxinvz = g_invz;
		poly->verts[i].light = 255;
	}

	if (bsp->mipmap)
		mip = GetMipLevel(maxinvz * s_camptr->scale);
	else
		mip = 0;

	if ((tex->miptex & MIPTEX_WATER) || (tex->miptex & MIPTEX_LAVA)) {
		if ((tex->miptex & MIPTEX_WATER) && s_numwpolys < MAX_CARDWATERPOLYS) {
			water = &s_bspwpolys[s_numwpolys++];
			memcpy(&water->polygon, poly, sizeof(BSPPoly));
			memcpy(water->uv, uv, sizeof(uv));
			water->type = LIQUID_WATER;
			water->alpha = 128;
		}
	} else {
		texture = bsp->wad->textures[tex->miptex & MIPTEX_INDEX];
		palette = bsp->wad->palettes[texture->palette];
		Card_DrawTri(poly, uv, lightuv, texture, palette, mip, light);
	}
}

void AddEntityFace(face_t *in, i16 order)
{
	BSPPoly clipped, input, *poly;
	texinfo_t *tex;
	int i, mip;
	int key;
	int facenum;
	dmodel_t *model;
	float maxinvz;
	WaterPoly *water;

	for (i = 0; i < in->numpoints; i++) {
		VectorCopy(in->pts[i], input.verts[i].xyz);
		input.verts[i].light = in->pts[i][3] + g_tlightadj;
		if (input.verts[i].light > MAX_SHADE)
			input.verts[i].light = MAX_SHADE;
		if (input.verts[i].light < 0.0f)
			input.verts[i].light = 0.0f;
	}
	input.numverts = in->numpoints;

	if (s_clipent) {
		clipped.numverts = 0;
		if (!ClipBSPPolyToFrustum(s_camptr->planes, &input, &clipped))
			return;
		poly = &clipped;
	} else
		poly = &input;

	maxinvz = 0;
	for (i = 0; i < poly->numverts; i++) {
		asm_transform_proj_vec(poly->verts[i].xyz, poly->verts[i].xyz);
		if (g_invz > maxinvz)
			maxinvz = g_invz;
		poly->verts[i].light = jhp_bsp_lightfade(poly->verts[i].light, poly->verts[i].xyz[2]);
	}

	tex = &s_mbsp->texinfo[s_eface->texinfo];
	if ((tex->miptex & MIPTEX_WATER) && g_numwaterpolys < MAX_WATERPOLYS) {
		water = &s_waterpolys[g_numwaterpolys++];
		memcpy(&water->polygon, poly, sizeof(BSPPoly));
		if (s_mbsp->mipmap)
			water->mip = GetMipLevel(maxinvz * s_camptr->scale);
		else
			water->mip = 0;
		water->key = order;
		water->face = s_eface;
		water->plane = &s_mbsp->dplanes[s_eface->planenum];
		facenum = s_efacenum;
		water->facenum = facenum;
		return;
	}

	for (i = 0; i < poly->numverts; i++)
		ael_add_edge(s_camptr, &poly->verts[i], &poly->verts[(i + 1) % poly->numverts]);

	if (s_mbsp->mipmap)
		mip = GetMipLevel(maxinvz * s_camptr->scale);
	else
		mip = 0;
	key = order << 16;
	facenum = s_efacenum;
	model = s_emodel;
	ael_add_model_surf(key, s_eface->texinfo, model, in->plane, s_entnum, mip, facenum);
}

static int GatherModelPlanes(const BSPFile *bsp, const dmodel_t *model)
{
	int i, j, planenum, add;
	dface_t *face;

	for (i = 0; i < model->numfaces; i++) {
		face = &bsp->dfaces[model->firstface + i];
		planenum = face->planenum;
		add = 1;
		for (j = 0; j < num_rplanes; j++) {
			if (rplanes[j] == planenum) {
				add = 0;
				break;
			}
		}
		if (add) {
			rp_dists[num_rplanes] = bsp->dplanes[planenum].dist;
			VectorCopy(bsp->dplanes[planenum].normal, rp_norms[num_rplanes]);
			rplanes[num_rplanes++] = planenum;
			if (num_rplanes == MAX_RPLANES)
				return 0;
		}
	}

	return 1;
}

static void ResetModelPlanes(BSPFile *bsp, dmodel_t *model)
{
	int i;
	dplane_t *plane;

	for (i = 0; i < num_rplanes; i++) {
		plane = &bsp->dplanes[rplanes[i]];
		plane->dist = rp_dists[i];
		VectorCopy(rp_norms[i], plane->normal);
	}
}

void AddEntity(BSPFile *bsp, dmodel_t *model, Camera *camera)
{
	vec3_t point, temp;
	int edge, i, k, j;
	float distance;
	dplane_t *plane;
	face_t *face;
	texinfo_t *tex;
	u16 firstface, vertnum, numfaces;
	dnode_t *node;
	mat3_t rotation;

	s_numentsort = 0;
	s_mbsp = bsp;
	s_subsort = 1;
	if (g_CardFlag) {
		if (g_NumModSel < MAX_MODSEL) {
			s_bspms = &g_ModSelList[g_NumModSel++];
			s_bspms->model = NULL;
			s_bspms->bsp = gTerrainBSPNUM;
			s_bspms->entity = s_entity->id;
			for (i = 0; i < 3; i++) {
				s_bspms->low[i] = 9999999.0f;
				s_bspms->high[i] = -999999.0f;
			}
		} else
			s_bspms = NULL;
	}

	if (s_entity->type == ENTTYPE_ROTATE) {
		num_rplanes = 0;
		if (!GatherModelPlanes(bsp, model))
			return;
		Identity(rotation);
		switch (s_entity->axis) {
		case AXIS_X:
			Mat3_RotateX(rotation, s_entity->angle);
			break;
		case AXIS_Y:
			Mat3_RotateY(rotation, s_entity->angle);
			break;
		case AXIS_Z:
			Mat3_RotateZ(rotation, s_entity->angle);
			break;
		}

		for (i = 0; i < num_rplanes; i++) {
			plane = &bsp->dplanes[rplanes[i]];
			VectorScale(plane->normal, plane->dist, temp);
			VectorSubtract(temp, s_entity->pivot, temp);
			asm_rotate_vec(temp, point, rotation);
			VectorAdd(point, s_entity->pivot, point);
			asm_rotate_vec(plane->normal, plane->normal, rotation);
			plane->dist = DotProduct(plane->normal, point);
		}
		VectorCopy(bsp_cambase, s_viewpt);
	} else {
		VectorSubtract(bsp_cambase, model->origin, s_viewpt);
	}

	SortEntity_r(bsp, s_viewpt, model->headnode[0]);
	for (i = 0; i < s_numentsort; i++, s_subsort += 16) {
		node = &bsp->dnodes[s_entsort[i]];
		firstface = node->firstface;
		numfaces = node->numfaces;
		for (j = 0; j < numfaces; j++) {
			if (!g_CardFlag && (pavailedge > g_edgelimit || pavailsurf > g_surflimit))
				continue;
			s_eface = &bsp->dfaces[firstface + j];
			s_efacenum = firstface + j;
			plane = &bsp->dplanes[s_eface->planenum];
			tex = &bsp->texinfo[s_eface->texinfo];
			if (bsp->light_flag || g_CardFlag)
				MakeEntityLightVecs(s_tvecs, plane);
			if (tex->miptex == -1 || tex->miptex == MIPTEX_NONE)
				continue;

			distance = DotProduct(s_viewpt, plane->normal) - plane->dist;
			if (s_eface->side == 1) {
				if (distance > BACKFACE_EPSILON)
					continue;
			} else {
				if (distance < -BACKFACE_EPSILON)
					continue;
			}
			if (s_eface->numedges > MAXEDGES)
				continue;

			face = s_facestack;
			face->plane = plane;
			face->numpoints = s_eface->numedges;
			for (k = 0; k < s_eface->numedges; k++) {
				edge = bsp->dsurfedges[s_eface->firstedge + k];
				if (edge < 0)
					vertnum = bsp->dedges[-edge].v[1];
				else
					vertnum = bsp->dedges[edge].v[0];
				if (s_entity->type == ENTTYPE_ROTATE) {
					VectorSubtract(bsp->dvertexes[vertnum].point, s_entity->pivot, point);
					asm_rotate_vec(point, face->pts[k], rotation);
					VectorAdd(face->pts[k], s_entity->pivot, face->pts[k]);
				} else {
					VectorAdd(bsp->dvertexes[vertnum].point, model->origin, face->pts[k]);
				}
				if (g_CardFlag) {
					if (bsp->cornerFlags[s_efacenum] & (1U << k))
						face->markers[k] = 1;
					else
						face->markers[k] = 0;
				} else if (g_fullbright)
					face->pts[k][3] = MAX_SHADE;
				else {
					face->pts[k][3] = bsp->dlightdata[s_eface->firstedge + k];
					if (face->pts[k][3] > MAX_SHADE)
						face->pts[k][3] = MAX_SHADE;
					if (face->pts[k][3] < 0)
						face->pts[k][3] = 0;
				}
			}
			PartitionEntityFace_r(bsp, face, 0, 1);
		}
	}

	if (s_entity->type == ENTTYPE_ROTATE)
		ResetModelPlanes(bsp, model);
	s_bspms = NULL;
}

static void BSPModel_SetRotBounds(i16 *mins, i16 *maxs, BSPEntity *entity, dmodel_t *model, dnode_t *node)
{
	vec3_t corners[8];
	mat3_t rotation;
	int i, j;

	if (entity->type != ENTTYPE_ROTATE)
		return;

	VectorCopy(node->mins, corners[0]);
	corners[1][0] = node->mins[0];
	corners[1][1] = node->maxs[1];
	corners[1][2] = node->mins[2];
	corners[2][0] = node->maxs[0];
	corners[2][1] = node->maxs[1];
	corners[2][2] = node->mins[2];
	corners[3][0] = node->maxs[0];
	corners[3][1] = node->mins[1];
	corners[3][2] = node->mins[2];
	corners[4][0] = node->mins[0];
	corners[4][1] = node->mins[1];
	corners[4][2] = node->maxs[2];
	corners[5][0] = node->mins[0];
	corners[5][1] = node->maxs[1];
	corners[5][2] = node->maxs[2];
	VectorCopy(node->maxs, corners[6]);
	corners[7][0] = node->maxs[0];
	corners[7][1] = node->mins[1];
	corners[7][2] = node->maxs[2];

	mins[0] = mins[1] = mins[2] = 32767;
	maxs[0] = maxs[1] = maxs[2] = -32768;
	for (i = 0; i < 8; i++) {
		Identity(rotation);
		switch (entity->axis) {
		case AXIS_X:
			Mat3_RotateX(rotation, s_entity->angle);
			break;
		case AXIS_Y:
			Mat3_RotateY(rotation, s_entity->angle);
			break;
		case AXIS_Z:
			Mat3_RotateZ(rotation, s_entity->angle);
			break;
		}
		VectorSubtract(corners[i], entity->pivot, corners[i]);
		asm_rotate_vec(corners[i], corners[i], rotation);
		VectorAdd(corners[i], entity->pivot, corners[i]);
		for (j = 0; j < 3; j++) {
			if (mins[j] > (i16)corners[i][j])
				mins[j] = corners[i][j];
			if (maxs[j] < (i16)corners[i][j])
				maxs[j] = corners[i][j];
		}
	}
}

static int ent_bbox_inside_plane(const i16 *mins, const i16 *maxs, const FrustumPlane *p)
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

static u8 ent_node_in_frustum(dnode_t *node, Camera *camera, dmodel_t *model)
{
	i16 mins[3], maxs[3];
	int i;

	if (s_entity->type == ENTTYPE_ROTATE)
		BSPModel_SetRotBounds(mins, maxs, s_entity, model, node);
	else {
		for (i = 0; i < 3; i++) {
			mins[i] = node->mins[i] + (i16)model->origin[i];
			maxs[i] = node->maxs[i] + (i16)model->origin[i];
		}
	}

	for (i = 0; i < FRUSTUM_NUMOF; i++) {
		if (!ent_bbox_inside_plane(mins, maxs, &camera->planes[i]))
			return 0;
	}

	return 1;
}

void AddEntities(BSPFile *bsp, Camera *camera)
{
	int i;

	s_camptr = camera;
	for (i = 0; i < bsp->num_entities; i++) {
		s_entity = &bsp->entities[i];
		if (s_entity->type == ENTTYPE_NONE)
			continue;
		s_emodel = &bsp->dmodels[s_entity->model_index];
		s_entnum = i;
		if (ent_node_in_frustum(&bsp->dnodes[s_emodel->headnode[0]], camera, s_emodel)) {
			s_clipent = 1;
			AddEntity(bsp, s_emodel, camera);
		}
	}
}

int SplitEntityFace(face_t *in, dplane_t *split, face_t *front, face_t *back)
{
	float dot, dists[MAXEDGES + 1], *p2, *p1;
	int sides[MAXEDGES + 1], counts[3], i, j;
	vec4_t mid;

	if (in->numpoints < 0)
		return -1;
	counts[0] = counts[1] = counts[2] = 0;

	for (i = 0; i < in->numpoints; i++) {
		dot = DotProduct(in->pts[i], split->normal);
		dot -= split->dist;
		dists[i] = dot;
		if (dot > ON_EPSILON)
			sides[i] = SIDE_FRONT;
		else if (dot < -ON_EPSILON)
			sides[i] = SIDE_BACK;
		else
			sides[i] = SIDE_ON;
		counts[sides[i]]++;
	}
	sides[i] = sides[0];
	dists[i] = dists[0];

	if (!counts[0])
		return ENTFACE_BACK;
	if (!counts[1])
		return ENTFACE_FRONT;

	back->numpoints = front->numpoints = 0;

	for (i = 0; i < in->numpoints; i++) {
		p1 = in->pts[i];

		if (sides[i] == SIDE_ON) {
			VectorCopy(p1, back->pts[back->numpoints]);
			back->pts[back->numpoints][3] = p1[3];
			back->markers[back->numpoints] = in->markers[i];
			back->numpoints++;
			VectorCopy(p1, front->pts[front->numpoints]);
			front->pts[front->numpoints][3] = p1[3];
			front->markers[front->numpoints] = in->markers[i];
			front->numpoints++;
			continue;
		}

		if (sides[i] == SIDE_FRONT) {
			VectorCopy(p1, front->pts[front->numpoints]);
			front->pts[front->numpoints][3] = p1[3];
			front->markers[front->numpoints] = in->markers[i];
			front->numpoints++;
		} else {
			VectorCopy(p1, back->pts[back->numpoints]);
			back->pts[back->numpoints][3] = p1[3];
			back->markers[back->numpoints] = in->markers[i];
			back->numpoints++;
		}

		if (sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i])
			continue;

		p2 = in->pts[(i + 1) % in->numpoints];

		dot = dists[i] / (dists[i] - dists[i + 1]);
		for (j = 0; j < 4; j++) {
			if (split->normal[j] == 1)
				mid[j] = split->dist;
			else if (split->normal[j] == -1)
				mid[j] = -split->dist;
			else
				mid[j] = p1[j] + dot * (p2[j] - p1[j]);
		}

		VectorCopy(mid, back->pts[back->numpoints]);
		back->pts[back->numpoints][3] = mid[3];
		back->markers[back->numpoints] = 1;
		back->numpoints++;
		VectorCopy(mid, front->pts[front->numpoints]);
		front->pts[front->numpoints][3] = mid[3];
		front->markers[front->numpoints] = 1;
		front->numpoints++;
	}

	if (back->numpoints && front->numpoints)
		return ENTFACE_FRONT | ENTFACE_BACK;
	if (back->numpoints && !front->numpoints)
		return ENTFACE_BACK;
	return ENTFACE_FRONT;
}

void PartitionEntityFace_r(BSPFile *bsp, face_t *in, i16 nodenum, int free)
{
	face_t *front, *back;
	int planenum, sides;
	u8 hasback, hasfront;
	i16 leaf;
	dplane_t *planes;

	if (nodenum < 0) {
		leaf = -(nodenum + 1);
		if (leaf && g_nodeorder[s_parent] != -1) {
			if (g_CardFlag)
				D3D_AddLightFace(bsp, in);
			else
				AddEntityFace(in, g_nodeorder[s_parent]);
		}
		return;
	}

	front = in + free;
	planenum = bsp->dnodes[nodenum].planenum;
	planes = bsp->dplanes;
	back = front + 1;
	sides = SplitEntityFace(in, &planes[planenum], front, back);
	hasfront = hasback = 0;
	if (sides & 2)
		hasfront = 1;
	if (sides & 1)
		hasback = 1;

	if (!hasfront) {
		s_parent = nodenum;
		PartitionEntityFace_r(bsp, in, bsp->dnodes[nodenum].children[1], 2);
	} else if (!hasback) {
		s_parent = nodenum;
		PartitionEntityFace_r(bsp, in, bsp->dnodes[nodenum].children[0], 2);
	} else {
		front->plane = in->plane;
		back->plane = in->plane;
		s_parent = nodenum;
		PartitionEntityFace_r(bsp, front, bsp->dnodes[nodenum].children[0], 3);
		s_parent = nodenum;
		PartitionEntityFace_r(bsp, back, bsp->dnodes[nodenum].children[1], 2);
	}
}

static void ent_3DCard_PolyDraw(dmodel_t *model, dface_t *face, int clip, int facenum)
{
	float maxinvz;
	vec2_t offset, uv[MAX_POLY_VERTS], lightuv[MAX_POLY_VERTS];
	vec3_t lightvecs[2], delta;
	Pal16 *palette;
	u8 mip;
	LightMap *light;
	dplane_t *plane;
	texinfo_t *tex;
	int edge, i, j, k;
	Texture *texture;
	BSPPoly *poly, clipped, input;

	tex = &s_mbsp->texinfo[face->texinfo];
	plane = &s_mbsp->dplanes[face->planenum];
	light = &s_mbsp->surface_lights[facenum];
	MakeLightVecs(lightvecs, plane);
	if (tex->miptex == MIPTEX_NONE || tex->miptex < 0)
		return;

	for (i = 0, j = face->numedges - 1; j >= 0; i++, j--) {
		edge = s_mbsp->dsurfedges[face->firstedge + j];
		if (edge < 0)
			k = s_mbsp->dedges[-edge].v[1];
		else
			k = s_mbsp->dedges[edge].v[0];
		VectorCopy(s_mbsp->dvertexes[k].point, input.verts[i].xyz);
		input.verts[i].marker = (s_mbsp->cornerFlags[facenum] & (1 << j)) != 0;
		input.verts[i].light = 255;
	}
	input.numverts = face->numedges;

	if (clip) {
		clipped.numverts = 0;
		for (i = 0; i < input.numverts; i++) {
			VectorAdd(input.verts[i].xyz, model->origin, input.verts[i].xyz);
		}
		if (!ClipBSPPolyToFrustum(s_camptr->planes, &input, &clipped))
			return;
		poly = &clipped;
		for (i = 0; i < poly->numverts; i++) {
			VectorSubtract(poly->verts[i].xyz, model->origin, poly->verts[i].xyz);
		}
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
		lightuv[i][0] = (DotProduct(poly->verts[i].xyz, lightvecs[0]) - light->texmins[0]) / 32.0;
		lightuv[i][1] = (DotProduct(poly->verts[i].xyz, lightvecs[1]) - light->texmins[1]) / 32.0;
		lightuv[i][0] /= 16.0;
		lightuv[i][1] /= 16.0;
		VectorAdd(poly->verts[i].xyz, model->origin, poly->verts[i].xyz);
		asm_transform_proj_vec(poly->verts[i].xyz, poly->verts[i].xyz);
		poly->verts[i].xyz[0] += s_camptr->x;
		poly->verts[i].xyz[1] += s_camptr->y;
		if (g_invz > maxinvz)
			maxinvz = g_invz;
		poly->verts[i].light = 255;
	}

	if (s_mbsp->mipmap)
		mip = GetMipLevel(maxinvz * s_camptr->scale);
	else
		mip = 0;

	if (!(tex->miptex & MIPTEX_WATER) && !(tex->miptex & MIPTEX_LAVA)) {
		texture = s_mbsp->wad->textures[tex->miptex & MIPTEX_INDEX];
		palette = s_mbsp->wad->palettes[texture->palette];
		Card_DrawTri(poly, uv, lightuv, texture, palette, mip,
		    &s_mbsp->surface_lights[facenum]);
	}
}

void Card_AddEntity(BSPFile *bsp, dmodel_t *model, Camera *camera)
{
	int i, j;
	dnode_t *node;
	u16 firstface, numfaces;

	s_numentsort = 0;
	s_mbsp = bsp;
	s_subsort = 1;
	if (s_entity->type == ENTTYPE_ROTATE)
		return;

	VectorSubtract(bsp_cambase, model->origin, s_viewpt);
	SortEntity_r(bsp, s_viewpt, model->headnode[0]);
	for (i = 0; i < s_numentsort; i++) {
		node = &bsp->dnodes[s_entsort[i]];
		firstface = node->firstface;
		numfaces = node->numfaces;
		for (j = 0; j < numfaces; j++)
			ent_3DCard_PolyDraw(model, &bsp->dfaces[firstface + j], 1, firstface + j);
	}
}
