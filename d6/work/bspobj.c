#include "graphobj.h"
#include "model.h"
#include "terrain.h"
#include "palette.h"
#include "bspobj.h"

static BSPFile *s_bsp;
static float *s_point;

void bsp_flush_objects(BSPFile *bsp)
{
	int i;

	for (i = 0; i < bsp->numleafs; i++)
		bsp->leaf_objs[i] = 0;
}

static i16 bsp_object_curleaf_r(i16 num)
{
	dnode_t *node;
	dplane_t *plane;
	int planenum;
	i16 front, back;
	float d;

	if (num < 0)
		return -(num + 1);

	node = &s_bsp->dnodes[num];
	front = node->children[0];
	back = node->children[1];
	planenum = node->planenum;
	plane = &s_bsp->dplanes[planenum];
	d = DotProduct(s_point, plane->normal);
	d -= plane->dist;
	if (d > 0)
		return bsp_object_curleaf_r(front);
	return bsp_object_curleaf_r(back);
}

i16 bsp_get_object_leaf(BSPFile *bsp, const vec3_t pos)
{
	vec3_t point;

	World2BspTrans(bsp, pos, point);
	s_bsp = bsp;
	s_point = point;
	return bsp_object_curleaf_r(0);
}

void bsp_remove_object(BSPFile *bsp, GraphObj *object)
{
	GraphObj *p, **head;

	if (object->leaf < 0 || object->leaf > bsp->numleafs - 1) {
		object->leaf = -1;
		object->area = -1;
		object->next = 0;
		return;
	}
	head = &bsp->leaf_objs[object->leaf];
	p = *head;
	if (!p) {
		object->leaf = -1;
		object->area = -1;
		object->next = 0;
		return;
	}
	if (p == object) {
		*head = p->next;
	} else {
		while (p->next != object) {
			if (!p->next) {
				object->leaf = -1;
				object->area = -1;
				object->next = 0;
				return;
			}
			p = p->next;
		}
		p->next = p->next->next;
	}
	object->next = 0;
	object->leaf = -1;
	object->area = -1;
}

void bsp_add_object(BSPFile *bsp, GraphObj *object, i16 leaf, i16 area)
{
	GraphObj *p;

	if (leaf < 0)
		return;

	p = bsp->leaf_objs[leaf];
	if (!p) {
		bsp->leaf_objs[leaf] = object;
		object->leaf = leaf;
		object->area = area;
		object->next = 0;
		return;
	}
	while (p->next) {
		if (p == object) {
			object->leaf = leaf;
			object->area = area;
			return;
		}
		p = p->next;
	}
	p->next = object;
	object->leaf = leaf;
	object->area = area;
	object->next = 0;
}

void set_ambient_light(BSPFile *bsp, GraphObj *object, i16 leaf)
{
	int i, delta, level;

	if ((object->flags & OBJF_STATIC) && !(object->objID & OBJID_MONSTER)) {
		object->ambient = bsp->dleafs[leaf].ambient_level[0] + g_tlightadj;
		if (object->ambient > MAX_SHADE)
			object->ambient = MAX_SHADE;
		if (object->ambient < 0)
			object->ambient = 0;
	} else {
		level = bsp->dleafs[leaf].ambient_level[0] + g_tlightadj;
		if (level > MAX_SHADE)
			level = MAX_SHADE;
		if (level < 0)
			level = 0;
		delta = level - object->ambient;
		if (delta > 2)
			delta = 2;
		if (delta < -2)
			delta = -2;
		object->ambient += delta;
		if (object->ambient > MAX_SHADE)
			object->ambient = MAX_SHADE;
		if (object->ambient < 0)
			object->ambient = 0;
	}
	for (i = 0; i < object->model->nAttachments; i++) {
		if (object->attachments[i])
			object->attachments[i]->ambient = object->ambient;
	}
}

void bsp_move_object(BSPFile *bsp, GraphObj *object, i16 area, const vec3_t pos)
{
	i16 leaf;

	leaf = bsp_get_object_leaf(bsp, pos);
	set_ambient_light(bsp, object, leaf);
	if (leaf == object->leaf && area == object->area)
		return;

	if (object->leaf != -1 && object->area != -1)
		bsp_remove_object(bspListBSP[object->area], object);
	bsp_add_object(bsp, object, leaf, area);
}
