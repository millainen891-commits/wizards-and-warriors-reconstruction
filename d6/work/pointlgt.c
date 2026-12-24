#include <math.h>
#include <string.h>
#include "graphobj.h"
#include "terrain.h"
#include "cardctrl.h"
#include "olist.h"
#include "pointlgt.h"

#define MAX_OLIGHTS (256)
#define MAX_TLIGHTS (1024)

typedef struct OLight {
	struct OLight *next;
	GraphObj *object;
	u8 active;
} OLight;

typedef struct {
	Tile *target;
	u8 previous[6][3];
} TLight;

static OLight *s_olight_head = 0;
static int s_numTLights = 0;
static OLight s_olights[MAX_OLIGHTS];

void ptl_reset(BSPFile *model)
{
	int i;
	PointLight *p;

	model->ptlight_head = 0;
	for (i = 0; i < MAX_PTLIGHTS; i++) {
		p = &model->ptlights[i];
		p->next = 0;
		p->count = 0;
		p->active = 0;
	}
}

void ptl_olight_reset(void)
{
	int i;
	OLight *p;

	s_olight_head = 0;
	for (i = 0; i < MAX_OLIGHTS; i++) {
		p = &s_olights[i];
		p->next = 0;
		p->object = 0;
		p->active = 0;
	}
}

static u8 s_facelit[MAX_MAP_FACES];

static i16 ptl_curleaf_r(BSPFile *model, const vec3_t pos, i16 index)
{
	dnode_t *node;
	dplane_t *plane;
	i16 front, back;
	float d;

	if (index < 0)
		return -(index + 1);
	node = &model->dnodes[index];
	front = node->children[0];
	back = node->children[1];
	plane = &model->dplanes[node->planenum];
	d = DotProduct(pos, plane->normal) - plane->dist;
	if (d > 0)
		return ptl_curleaf_r(model, pos, front);
	return ptl_curleaf_r(model, pos, back);
}

static float ptl_mag_nosq(float *v)
{
	int i;
	float sum = 0;

	for (i = 0; i < 3; i++)
		sum += v[i] * v[i];
	return sum;
}

static void ptl_make_dots(BSPFile *model, i16 index, const vec3_t pos,
	float radiusSquared, float strength, PointLight *slot)
{
	float delta[3], *vertex, distance;
	u8 *visible, mask, bitIndex;
	int faceNo, edge, edgeIndex, k, offset, decoded, faceCursor;
	dleaf_t *leaf = &model->dleafs[index];
	dface_t *face;

	slot->count = 0;
	if (leaf->contents == CONTENTS_SOLID || leaf->visofs == -1)
		return;
	memset(s_facelit, 0, sizeof(s_facelit));
	visible = model->dvisdata + leaf->visofs;
	for (offset = decoded = 0; decoded < model->dmodels->visleafs; offset++) {
		if (!visible[offset]) {
			decoded += visible[offset + 1] * 8;
			offset++;
			continue;
		}
		for (mask = 1, bitIndex = 0; bitIndex < 8; bitIndex++, mask <<= 1, decoded++) {
			if (!(visible[offset] & mask))
				continue;
			faceCursor = model->dleafs[decoded + 1].firstmarksurface;
			for (faceNo = 0; faceNo < model->dleafs[decoded + 1].nummarksurfaces; faceNo++, faceCursor++) {
				if (s_facelit[model->dmarksurfaces[faceCursor]])
					continue;
				s_facelit[model->dmarksurfaces[faceCursor]] = 1;
				face = &model->dfaces[model->dmarksurfaces[faceCursor]];
				for (k = 0; k < face->numedges; k++) {
					edgeIndex = face->firstedge + k;
					edge = model->dsurfedges[edgeIndex];
					if (edge < 0)
						vertex = model->dvertexes[model->dedges[-edge].v[1]].point;
					else
						vertex = model->dvertexes[model->dedges[edge].v[0]].point;
					VectorSubtract(vertex, pos, delta);
					distance = ptl_mag_nosq(delta);
					if (distance > radiusSquared)
						continue;
					slot->changes[slot->count].delta = (1.0 - distance / radiusSquared) * 31.0 * strength;
					slot->changes[slot->count].index = edgeIndex;
					if (++slot->count >= MAX_LIGHT_CHANGES)
						slot->count = MAX_LIGHT_CHANGES - 1;
				}
			}
		}
	}
}

u8 ptl_add(BSPFile *model, const vec3_t pos, float radius, float strength)
{
	float squared;
	vec3_t local;
	PointLight *slot = NULL, *tail;
	i16 leaf;
	int i;

	World2BspTrans(model, pos, local);
	for (i = 0; i < MAX_PTLIGHTS; i++) {
		if ((!model->ptlights[i].active) & 1) {
			slot = &model->ptlights[i];
			slot->count = 0;
			slot->next = NULL;
			slot->active |= 1;
			break;
		}
	}
	if (!slot)
		return 0;
	leaf = ptl_curleaf_r(model, local, 0);
	squared = radius * radius;
	ptl_make_dots(model, leaf, local, squared, strength, slot);
	if (!model->ptlight_head)
		model->ptlight_head = slot;
	else {
		tail = model->ptlight_head;
		while (tail->next)
			tail = tail->next;
		tail->next = slot;
	}
	return 1;
}

void ptl_modify_lighttable(BSPFile *model)
{
	PointLight *p;
	int i;

	for (p = model->ptlight_head; p; p = p->next) {
		if (p->count <= MAX_LIGHT_CHANGES)
			for (i = 0; i < p->count; i++)
				model->dlightdata[p->changes[i].index] +=
				    p->changes[i].delta;
	}
}

void ptl_cleanup_lighttable(BSPFile *model)
{
	PointLight *p;
	int i;

	for (p = model->ptlight_head; p; p = p->next) {
		if (p->count <= MAX_LIGHT_CHANGES)
			for (i = 0; i < p->count; i++)
				model->dlightdata[p->changes[i].index] -=
				    p->changes[i].delta;
	}
	model->ptlight_head = NULL;
	for (i = 0; i < MAX_PTLIGHTS; i++) {
		p = &model->ptlights[i];
		p->active = 0;
		p->next = NULL;
		p->count = 0;
	}
}

void ptl_add_objlight(GraphObj *source, const vec3_t pos, float radius, float strength)
{
	GraphObj *obj;
	OLight *slot, *tail;
	int cz, cx;

	struct {
		vec3_t delta;
		int x;
	} column;
	int z, i, half;
	float squared, distance, change;

	OListXZ(pos, &cx, &cz);
	squared = radius * radius;
	slot = NULL;
	if (source) {
		source->brightness = 0;
		for (i = 0; i < MAX_OLIGHTS; i++) {
			if (!s_olights[i].active & 1) {
				slot = &s_olights[i];
				slot->next = NULL;
				slot->object = source;
				slot->active |= 1;
				break;
			}
		}
		if (!s_olight_head)
			s_olight_head = slot;
		else {
			tail = s_olight_head;
			while (tail->next)
				tail = tail->next;
			tail->next = slot;
		}
	}
	for (z = cz - 1; z <= cz + 1; z++) {
		if (z < 0 || z >= OLIST_SIZE)
			continue;
		for (column.x = cx - 1; column.x <= cx + 1; column.x++) {
			if (column.x < 0 || column.x >= OLIST_SIZE)
				continue;
			for (obj = OListHeadXZ(column.x, z); obj; obj = FindOListNext(obj)) {
				if (obj == source)
					continue;
				VectorSubtract(obj->collBase, pos, column.delta);
				distance = ptl_mag_nosq(column.delta);
				if (distance > squared) {
					if (!(obj->flags & OBJF_POINTLIT))
						obj->brightness = 0;
					continue;
				}
				obj->flags |= OBJF_POINTLIT;
				change = (1.0 - distance / squared) * 24.0 * strength;
				change -= obj->brightness;
				if (change > 2.0f)
					change = 2.0f;
				if (change < -2.0f)
					change = -2.0f;
				obj->brightness += (signed char)change;
				if (obj->brightness > 24)
					obj->brightness = 24;
				if (obj->brightness < 0)
					obj->brightness = 0;
				for (i = 0; i < obj->model->nAttachments; i++)
					if (obj->attachments[i])
						obj->attachments[i]->brightness = obj->brightness;
				if (source) {
					source->flags |= OBJF_POINTLIT;
					half = obj->brightness >> 1;
					if (source->brightness < half)
						source->brightness = half;
				}
				slot = NULL;
				for (i = 0; i < MAX_OLIGHTS; i++) {
					if (!s_olights[i].active & 1) {
						slot = &s_olights[i];
						slot->next = NULL;
						slot->object = obj;
						slot->active |= 1;
						break;
					}
				}
				if (!slot)
					return;
				if (!s_olight_head)
					s_olight_head = slot;
				else {
					tail = s_olight_head;
					while (tail->next)
						tail = tail->next;
					tail->next = slot;
				}
			}
		}
	}
}

void ptl_clearobjlights(void)
{
	OLight *p;

	for (p = s_olight_head; p; p = p->next)
		p->object->flags &= ~OBJF_POINTLIT;
	ptl_olight_reset();
}

static TLight s_TLights[MAX_TLIGHTS];

static int GetTLightIncrement(vec3_t a, vec3_t b, float radius, float intensity)
{
	int increment;
	float delta[3], distance, gain, q;

	VectorSubtract(b, a, delta);
	distance = VectorMagnitude(delta);
	if (distance > radius)
		return 0;
	q = 1.0f - distance / radius;
	gain = q * intensity * 0.75 + 1.0;
	increment = (int)(gain * (q * 31.0));
	if (increment < 0)
		increment = 0;
	if (increment > 31)
		increment = 31;
	if (g_CardFlag)
		increment *= 8;
	return increment;
}

void terlight_reset(void)
{
	s_numTLights = 0;
}

void terlight_cleanup(void)
{
	int i, j, channel;
	TLight *light = s_TLights;

	for (i = 0; i < s_numTLights; i++, light++)
		for (j = 0; j < 6; j++)
			for (channel = 0; channel < 3; channel++)
				light->target->light[j][channel] = light->previous[j][channel];
	s_numTLights = 0;
}

void terlight_add(Terrain *terrain, float *pos, float radius, float strength)
{
	int limit, side, x0, n, row, column, x, z;
	int i, j, changed, inc, value;
	Tile *tile, *right, *nextRow, *diagonal;
	float corner[3];
	TLight *light;
	float scaledRadius;
	long cornerIndex;
	u8 rgb[NUM_TILELIGHTS][3];

	if (!terrain)
		return;
	limit = g_CardFlag ? 255 : MAX_SHADE;
	radius *= 1.25;
	x = (int)pos[0] >> TILE_SHIFT;
	z = (int)pos[2] >> TILE_SHIFT;
	side = (int)ceil(radius * 2.0 / 1024.0);
	x0 = x - (side >> 1);
	z -= side >> 1;
	scaledRadius = radius;
	for (row = 0; row < side; row++, z++) {
		for (column = 0, x = x0; column < side; column++, x++) {
			changed = 0;
			if (x < 0 || z < 0 || x >= terrain->width || z >= terrain->height)
				continue;
			if (x + 1 >= terrain->width || z + 1 >= terrain->height)
				continue;
			tile = Terrain_XYToTile(terrain, x, z);
			right = tile + 1;
			nextRow = tile + terrain->width;
			diagonal = nextRow + 1;
			for (inc = 0; inc < NUM_TILELIGHTS; inc++)
				for (j = 0; j < 3; j++)
					rgb[inc][j] = tile->light[inc][j];
			corner[0] = x * 1024.0;
			corner[2] = z * 1024.0;
			corner[1] = tile->height;
			inc = GetTLightIncrement(pos, corner, scaledRadius, strength);
			if (inc) {
				for (i = 0; i < 3; i++) {
					value = rgb[TLIGHT_SW][i] + inc;
					if (value > limit)
						value = limit;
					rgb[TLIGHT_SW][i] = value;
				}
				changed = 1;
			}
			corner[2] += 1024.0;
			corner[1] = nextRow->height;
			inc = GetTLightIncrement(pos, corner, scaledRadius, strength);
			if (inc) {
				for (i = 0; i < 3; i++) {
					value = rgb[TLIGHT_NW][i] + inc;
					if (value > limit)
						value = limit;
					rgb[TLIGHT_NW][i] = value;
				}
				changed = 1;
			}
			corner[0] += 1024.0;
			corner[1] = diagonal->height;
			inc = GetTLightIncrement(pos, corner, scaledRadius, strength);
			if (inc) {
				for (i = 0; i < 3; i++) {
					value = rgb[TLIGHT_NE][i] + inc;
					if (value > limit)
						value = limit;
					rgb[TLIGHT_NE][i] = value;
				}
				changed = 1;
			}
			corner[2] -= 1024.0;
			corner[1] = right->height;
			inc = GetTLightIncrement(pos, corner, scaledRadius, strength);
			if (inc) {
				for (i = 0; i < 3; i++) {
					value = rgb[TLIGHT_SE][i] + inc;
					if (value > limit)
						value = limit;
					rgb[TLIGHT_SE][i] = value;
				}
				changed = 1;
			}
			if (!changed)
				continue;
			light = s_TLights;
			for (n = 0; n < s_numTLights; n++, light++)
				if (light->target == tile)
					break;
			if (n != s_numTLights) {
				for (cornerIndex = 0; cornerIndex < NUM_TILELIGHTS; cornerIndex++)
					for (j = 0; j < 3; j++)
						tile->light[cornerIndex][j] = rgb[cornerIndex][j];
				continue;
			}
			if (s_numTLights >= MAX_TLIGHTS)
				continue;
			light->target = tile;
			for (cornerIndex = 0; cornerIndex < NUM_TILELIGHTS; cornerIndex++)
				for (j = 0; j < 3; j++)
					light->previous[cornerIndex][j] = tile->light[cornerIndex][j];
			for (cornerIndex = 0; cornerIndex < NUM_TILELIGHTS; cornerIndex++)
				for (j = 0; j < 3; j++)
					tile->light[cornerIndex][j] = rgb[cornerIndex][j];
			s_numTLights++;
		}
	}
}
