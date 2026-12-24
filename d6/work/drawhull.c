#include "bspfile.h"
#include "vector.h"
#include "drawhull.h"

#define ON_EPSILON (0.001)

typedef struct {
	vec3_t p[2];
} HullSegment;

vec3_t bound_pad[2] = { { -8, -8, -8 }, { 8, 8, 8 } };
BSPFile *bsp_p;

static u8 s_cansee;
extern void asm_rotate_vec(const float *, float *, float [3][3]);

static void dh_splitseg(HullSegment *in, dplane_t *plane, HullSegment **front, HullSegment **back)
{
	int counts[3], sides[2];
	float dists[2], frac;
	vec3_t mid;
	HullSegment *f, *b;

	counts[0] = counts[1] = counts[2] = 0;
	dists[0] = DotProduct(in->p[0], plane->normal);
	dists[0] -= plane->dist;
	if (dists[0] > ON_EPSILON)
		sides[0] = SIDE_FRONT;
	else if (dists[0] < -ON_EPSILON)
		sides[0] = SIDE_BACK;
	else
		sides[0] = SIDE_ON;
	counts[sides[0]]++;
	dists[1] = DotProduct(in->p[1], plane->normal);
	dists[1] -= plane->dist;
	if (dists[1] > ON_EPSILON)
		sides[1] = SIDE_FRONT;
	else if (dists[1] < -ON_EPSILON)
		sides[1] = SIDE_BACK;
	else
		sides[1] = SIDE_ON;
	counts[sides[1]]++;
	if (!counts[SIDE_BACK]) {
		*front = in;
		*back = 0;
		return;
	}
	if (!counts[SIDE_FRONT]) {
		*back = in;
		*front = 0;
		return;
	}
	f = *front;
	b = *back;
	frac = dists[0] / (dists[0] - dists[1]);
	VectorSubtract(in->p[1], in->p[0], mid);
	VectorScale(mid, frac, mid);
	VectorAdd(mid, in->p[0], mid);
	if (sides[0] != SIDE_BACK) {
		VectorCopy(in->p[0], f->p[0]);
		VectorCopy(mid, f->p[1]);
		VectorCopy(mid, b->p[0]);
		VectorCopy(in->p[1], b->p[1]);
	} else {
		VectorCopy(in->p[0], b->p[0]);
		VectorCopy(mid, b->p[1]);
		VectorCopy(mid, f->p[0]);
		VectorCopy(in->p[1], f->p[1]);
	}
}

static void dh_find_collision_r(i16 node, HullSegment *seg)
{
	HullSegment f, *front, b, *back;
	i16 leaf;

	if (!s_cansee)
		return;
	if (node < 0) {
		leaf = -(node + 1);
		if (bsp_p->dleafs[leaf].contents == CONTENTS_SOLID)
			s_cansee = 0;
		return;
	}
	front = &f;
	back = &b;
	dh_splitseg(seg, &bsp_p->dplanes[bsp_p->dnodes[node].planenum], &front, &back);
	if (front)
		dh_find_collision_r(bsp_p->dnodes[node].children[0], front);
	if (back)
		dh_find_collision_r(bsp_p->dnodes[node].children[1], back);
}

static u8 dh_collide(vec3_t start, vec3_t end, int num)
{
	HullSegment seg;
	mat3_t inverse;
	dmodel_t *model;
	BSPEntity *entity;
	i16 headnode;

	model = &bsp_p->dmodels[num];
	entity = &bsp_p->entities[model->entity];
	if (entity->type == ENTTYPE_ROTATE) {
		Mat3_TransposeCopy(entity->rotation, inverse);
		VectorSubtract(start, entity->pivot, seg.p[0]);
		VectorSubtract(end, entity->pivot, seg.p[1]);
		asm_rotate_vec(seg.p[0], seg.p[0], inverse);
		asm_rotate_vec(seg.p[1], seg.p[1], inverse);
		VectorAdd(seg.p[0], entity->pivot, seg.p[0]);
		VectorAdd(seg.p[1], entity->pivot, seg.p[1]);
	} else {
		VectorSubtract(start, model->origin, seg.p[0]);
		VectorSubtract(end, model->origin, seg.p[1]);
	}
	s_cansee = 1;
	headnode = bsp_p->dmodels[num].headnode[0];
	dh_find_collision_r(headnode, &seg);
	if (s_cansee)
		return 0;
	return 1;
}

void dh_setbounds(vec3_t bounds[2], vec3_t start, vec3_t end)
{
	int i;

	for (i = 0; i < 3; i++) {
		bounds[0][i] = 99999;
		bounds[1][i] = -99999;
	}
	for (i = 0; i < 3; i++) {
		if (start[i] < bounds[0][i])
			bounds[0][i] = start[i];
		if (start[i] > bounds[1][i])
			bounds[1][i] = start[i];
		if (end[i] < bounds[0][i])
			bounds[0][i] = end[i];
		if (end[i] > bounds[1][i])
			bounds[1][i] = end[i];
	}
	VectorAdd(bounds[0], bound_pad[0], bounds[0]);
	VectorAdd(bounds[1], bound_pad[1], bounds[1]);
}

int dh_modelinbounds(dmodel_t *model, vec3_t bounds[2])
{
	int i;
	vec3_t maxs, mins;

	VectorAdd(model->mins, model->origin, mins);
	VectorAdd(model->maxs, model->origin, maxs);
	for (i = 0; i < 3; i++) {
		if (maxs[i] < bounds[0][i])
			return 0;
		if (mins[i] > bounds[1][i])
			return 0;
	}
	return 1;
}

u8 dh_cansee(BSPFile *bsp, vec3_t start, vec3_t end)
{
	vec3_t localEnd, localStart, bounds[2];
	int i;

	World2BspTrans(bsp, start, localStart);
	World2BspTrans(bsp, end, localEnd);
	bsp_p = bsp;
	dh_setbounds(bounds, localStart, localEnd);
	for (i = 0; i < bsp->nummodels; i++) {
		if (dh_modelinbounds(&bsp->dmodels[i], bounds) && dh_collide(localStart, localEnd, i))
			return 0;
	}
	return 1;
}
