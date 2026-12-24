#include <string.h>
#include <stdio.h>
#include "camera.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "msgreq.h"
#include "tpoly2.h"
#include "soundefx.h"
#include "menu.h"
#include "terbsp.h"

#define MAX_TERNODES (256)
#define MAX_TERLEAFS (256)
#define MAX_TERSPLITS (128)
#define MAX_TERFACES (128)
#define MAX_TERVERTS (32)

#define TERAXIS_Z (0)
#define TERAXIS_X (1)

typedef struct {
	int axis;
	int split;
	int child[2];
} TerNode;

TerNode g_ternodes[MAX_TERNODES];

TerLeaf g_terleafs[MAX_TERLEAFS];

typedef struct {
	int count;
	vec3_t verts[MAX_TERVERTS];
	int markers[MAX_TERVERTS];
	float uvLight[MAX_TERVERTS][3];
	Tile *tile;
	TerMip *texture;
	int mip;
} TerFace;

int g_tersortleafs[MAX_TERLEAFS];
static TerrainPoly s_TerPoly;

typedef struct {
	TileBounds bounds;
	int count;
	int ids[MAX_TERSPLITS];
} Partition;

typedef struct {
	int axis;
	int pos;
	int from;
	int to;
	int area;
	int back;
} TerSplit;

int g_numternodes = 0;
int g_numterleafs = 0;
int g_numtersortleafs = 0;
static dplane_t s_PlaneList[4] = {
	{ { 1, 0, 0 }, 0, PLANE_X },
	{ { 0, 0, -1 }, 0, PLANE_Z },
	{ { -1, 0, 0 }, 0, PLANE_X },
	{ { 0, 0, 1 }, 0, PLANE_Z }
};

static float s_fLightMax = 31.5f;
static TerSplit s_TerSplits[MAX_TERSPLITS];

static int TerBSP_FetchSplitter(Partition *in, Partition *front, Partition *back)
{
	TerSplit *split, *other;
	int i, j;

	for (i = 0; i < in->count; i++) {
		split = &s_TerSplits[in->ids[i]];
		front->count = 0;
		back->count = 0;
		for (j = 0; j < in->count; j++) {
			if (i == j)
				continue;
			other = &s_TerSplits[in->ids[j]];
			if (other->axis == split->axis) {
				if (other->pos == split->pos)
					continue;
				if (other->pos > split->pos)
					front->ids[front->count++] = in->ids[j];
				else
					back->ids[back->count++] = in->ids[j];
			} else if (other->from >= split->pos) {
				front->ids[front->count++] = in->ids[j];
			} else if (other->to <= split->pos) {
				back->ids[back->count++] = in->ids[j];
			} else {
				split = NULL;
				break;
			}
		}
		if (split)
			return in->ids[i];
	}
	return -1;
}

static void TerBSP_CreateTree_r(Partition *part, int area, int *child)
{
	Partition frontPart, backPart, *front, *back;
	TerSplit *split;
	TerNode *node;
	TerLeaf *leaf;
	int id, index;

	front = &frontPart;
	back = &backPart;
	if (part->count) {
		id = TerBSP_FetchSplitter(part, front, back);
		if (id == -1) {
			sprintf(zStr, "TerBSP ERROR: splitter not found");
			D6Debug(zStr, 1);
			return;
		}
		split = &s_TerSplits[id];
		front->bounds.x0 = part->bounds.x0;
		front->bounds.z0 = part->bounds.z0;
		front->bounds.x1 = part->bounds.x1;
		front->bounds.z1 = part->bounds.z1;
		back->bounds.x0 = part->bounds.x0;
		back->bounds.z0 = part->bounds.z0;
		back->bounds.x1 = part->bounds.x1;
		back->bounds.z1 = part->bounds.z1;
		if (split->axis == TERAXIS_Z)
			back->bounds.z1 = front->bounds.z0 = split->pos;
		else
			back->bounds.x1 = front->bounds.x0 = split->pos;

		index = g_numternodes++;
		node = &g_ternodes[index];
		node->axis = split->axis;
		node->split = split->pos;
		if (child)
			*child = index;
		if (!split->back) {
			TerBSP_CreateTree_r(front, split->area, &node->child[0]);
			TerBSP_CreateTree_r(back, -1, &node->child[1]);
		} else {
			TerBSP_CreateTree_r(front, -1, &node->child[0]);
			TerBSP_CreateTree_r(back, split->area, &node->child[1]);
		}
	} else {
		index = g_numterleafs++;
		leaf = &g_terleafs[index];
		leaf->bounds.x0 = part->bounds.x0;
		leaf->bounds.z0 = part->bounds.z0;
		leaf->bounds.x1 = part->bounds.x1;
		leaf->bounds.z1 = part->bounds.z1;
		leaf->area = area;
		if (child)
			*child = -index;
	}
}

void TerBSP_Calculate(Terrain *terrain)
{
	Partition part, *root;
	TerSplit *split;
	int ids[MAX_TERRAIN_BSPS], count, i, n, id;
	Size size;

	size.width = terrain->width;
	size.height = terrain->height;
	count = 0;
	for (i = 0; i < terrain->nBsps; i++) {
		if (bspBounds[i][BOUND_X0] < size.width && bspBounds[i][BOUND_X1] >= 0 &&
			bspBounds[i][BOUND_Z0] < size.height && bspBounds[i][BOUND_Z1] >= 0)
			ids[count++] = i;
	}
	if (!count) {
		g_numternodes = 0;
		g_numterleafs = 1;
		g_terleafs[0].area = -1;
		g_terleafs[0].bounds.x0 = g_terleafs[0].bounds.z0 = 0;
		g_terleafs[0].bounds.x1 = terrain->width;
		g_terleafs[0].bounds.z1 = terrain->height;
		return;
	}

	n = 0;
	for (i = 0; i < count; i++) {
		id = ids[i];

		split = &s_TerSplits[n++];
		split->axis = TERAXIS_X;
		split->pos = bspBounds[id][BOUND_X0];
		split->from = bspBounds[id][BOUND_Z0];
		split->to = bspBounds[id][BOUND_Z1];
		split->area = id;
		split->back = 0;

		split = &s_TerSplits[n++];
		split->axis = TERAXIS_X;
		split->pos = bspBounds[id][BOUND_X1];
		split->from = bspBounds[id][BOUND_Z0];
		split->to = bspBounds[id][BOUND_Z1];
		split->area = id;
		split->back = 1;

		split = &s_TerSplits[n++];
		split->axis = TERAXIS_Z;
		split->pos = bspBounds[id][BOUND_Z0];
		split->from = bspBounds[id][BOUND_X0];
		split->to = bspBounds[id][BOUND_X1];
		split->area = id;
		split->back = 0;

		split = &s_TerSplits[n++];
		split->axis = TERAXIS_Z;
		split->pos = bspBounds[id][BOUND_Z1];
		split->from = bspBounds[id][BOUND_X0];
		split->to = bspBounds[id][BOUND_X1];
		split->area = id;
		split->back = 1;
	}

	root = &part;
	root->bounds.x0 = root->bounds.z0 = 0;
	root->bounds.x1 = terrain->width;
	root->bounds.z1 = terrain->height;
	root->count = n;
	for (i = 0; i < root->count; i++)
		root->ids[i] = i;
	g_numternodes = 0;
	g_numterleafs = 1;
	TerBSP_CreateTree_r(root, -1, NULL);
}

void TerBSP_Sort(int num, int x, int z)
{
	TerNode *node;
	int side;

	if (!g_numternodes) {
		g_tersortleafs[g_numtersortleafs++] = 0;
		return;
	}
	if (num < 0) {
		g_tersortleafs[g_numtersortleafs++] = -num;
		return;
	}

	node = &g_ternodes[num];
	if (node->axis == TERAXIS_Z)
		side = z >= node->split;
	else
		side = x >= node->split;
	if (side) {
		TerBSP_Sort(node->child[1], x, z);
		TerBSP_Sort(node->child[0], x, z);
	} else {
		TerBSP_Sort(node->child[0], x, z);
		TerBSP_Sort(node->child[1], x, z);
	}
}

int TerBSP_CurLeaf(int num, int x, int z)
{
	TerNode *node;
	int side;

	if (!g_numternodes)
		return 0;
	if (num < 0)
		return -num;

	node = &g_ternodes[num];
	if (node->axis == TERAXIS_Z)
		side = z >= node->split;
	else
		side = x >= node->split;
	if (side)
		return TerBSP_CurLeaf(node->child[0], x, z);
	return TerBSP_CurLeaf(node->child[1], x, z);
}

static u8 s_FaceUsed[MAX_TERFACES];

static TerFace s_TmpFace;
static TerFace s_FaceList[MAX_TERFACES];
static TerrainVertex s_TerrainVerts[MAX_TERVERTS];
static int s_ptri[MAX_TERVERTS][3];

static TerFace *TerBSP_AllocTerFace(void)
{
	long i;

	for (i = 0; i < MAX_TERFACES; i++) {
		if (!s_FaceUsed[i]) {
			s_FaceUsed[i] = 1;
			return &s_FaceList[i];
		}
	}
	return NULL;
}

static void TerBSP_SetClipPlanes(int x, int z)
{
	vec3_t point;

	point[0] = x << TILE_SHIFT;
	point[1] = 0;
	point[2] = z << TILE_SHIFT;
	s_PlaneList[0].dist = DotProduct(point, s_PlaneList[0].normal);
	s_PlaneList[3].dist = DotProduct(point, s_PlaneList[3].normal);
	point[0] += TILE_SIZE;
	point[2] += TILE_SIZE;
	s_PlaneList[1].dist = DotProduct(point, s_PlaneList[1].normal);
	s_PlaneList[2].dist = DotProduct(point, s_PlaneList[2].normal);
}

static int TerBSP_ClipToPlane(dplane_t *plane, TerFace *in, TerFace *out)
{
	vec3_t *vert, *outVert;
	float d1, d2, frac;
	int inside, nextInside, i, j, next, *marker, *outMarker;

	vert = in->verts;
	marker = in->markers;
	outVert = out->verts;
	outMarker = out->markers;
	d1 = DotProduct(vert[0], plane->normal);
	inside = d1 >= plane->dist;
	for (i = 0; i < in->count; i++) {
		next = (i + 1) % in->count;
		if (inside) {
			VectorCopy(vert[0], outVert[0]);
			*outMarker = *marker;
			outVert++;
			outMarker++;
		}
		d2 = DotProduct(in->verts[next], plane->normal);
		nextInside = d2 >= plane->dist;
		if (inside != nextInside) {
			frac = (plane->dist - d1) / (d2 - d1);
			for (j = 0; j < 3; j++) {
				if (plane->normal[j] == 1.0f)
					outVert[0][j] = plane->dist;
				else if (plane->normal[j] == -1.0f)
					outVert[0][j] = -plane->dist;
				else
					outVert[0][j] = vert[0][j] + (in->verts[next][j] - vert[0][j]) * frac;
			}
			*outMarker = 1;
			outVert++;
			outMarker++;
		}
		vert++;
		marker++;
		d1 = d2;
		inside = nextInside;
	}
	out->count = outVert - out->verts;
	return out->count >= 3;
}

static TerFace *TerBSP_ClipToTile(int x, int z, TerFace *face)
{
	int i, side = 0;
	TerFace *source = face, temp[2], *out;

	memset(s_FaceUsed, 0, sizeof(s_FaceUsed));
	TerBSP_SetClipPlanes(x, z);
	for (i = 0; i < 3; i++) {
		if (!TerBSP_ClipToPlane(&s_PlaneList[i], source, &temp[side]))
			return NULL;
		source = &temp[side];
		side ^= 1;
	}
	out = TerBSP_AllocTerFace();
	if (!TerBSP_ClipToPlane(&s_PlaneList[3], source, out))
		return NULL;
	out->tile = Terrain_XYToTile(gTerrain, x, z);
	return out;
}

static void TerBSP_SetLightData(TerFace *face, int tx, int tz)
{
	u8 (*light)[3];
	int i, xOrg, zOrg;
	float x, z, frac, edge;

	light = face->tile->light;
	for (i = 0; i < face->count; i++) {
		xOrg = tx << TILE_SHIFT;
		zOrg = tz << TILE_SHIFT;
		x = face->verts[i][0] - xOrg;
		z = face->verts[i][2] - zOrg;
		frac = z / TILE_SIZE;
		if (z >= x) {
			float ratio, diagonal;

			edge = (light[TLIGHT_NW][0] - light[TLIGHT_SW][0]) * frac;
			edge += light[TLIGHT_SW][0];
			diagonal = (light[TLIGHT_NE][0] - light[TLIGHT_SW][0]) * frac;
			diagonal += light[TLIGHT_SW][0];
			if (z > 0.5f)
				ratio = x / z;
			else
				ratio = 0;
			face->uvLight[i][2] = edge + 0.5f + (diagonal - edge) * ratio;
		} else {
			float ratio, diagonal;

			edge = (light[TLIGHT_NE][0] - light[TLIGHT_SE][0]) * frac;
			edge += light[TLIGHT_SE][0];
			diagonal = (light[TLIGHT_NE][0] - light[TLIGHT_SW][0]) * frac;
			diagonal += light[TLIGHT_SW][0];
			if (z < TILE_SIZE - 0.5f)
				ratio = (TILE_SIZE - x) / (TILE_SIZE - z);
			else
				ratio = 0;
			face->uvLight[i][2] = edge + 0.5f + (diagonal - edge) * ratio;
		}
		if (face->uvLight[i][2] > s_fLightMax)
			face->uvLight[i][2] = s_fLightMax;
		else if (face->uvLight[i][2] < 0)
			face->uvLight[i][2] = 0;
	}
}

static void TerBSP_SetUVData(TerFace *face, int x, int z)
{
	u8 rotation;
	u16 num;
	float uScale, vScale, uOrg, vOrg, width, height, val;
	int i, uAxis, vAxis;

	num = face->tile->texture;
	face->texture = gTerrain->mips[num];
	width = face->texture->width;
	height = face->texture->height;
	rotation = gTerrain->textureRotations[num];
	switch (rotation) {
	case 0:
		uAxis = 0;
		uOrg = x << TILE_SHIFT;
		uScale = 1;
		vAxis = 2;
		vOrg = -((z << TILE_SHIFT) + 1024.0f);
		vScale = -1;
		break;
	case 1:
		uAxis = 2;
		uOrg = z << TILE_SHIFT;
		uScale = 1;
		vAxis = 0;
		vOrg = x << TILE_SHIFT;
		vScale = 1;
		break;
	case 2:
		uAxis = 0;
		uOrg = -((x << TILE_SHIFT) + 1024.0f);
		uScale = -1;
		vAxis = 2;
		vOrg = z << TILE_SHIFT;
		vScale = 1;
		break;
	case 3:
		uAxis = 2;
		uOrg = -((z << TILE_SHIFT) + 1024.0f);
		uScale = -1;
		vAxis = 0;
		vOrg = -((x << TILE_SHIFT) + 1024.0f);
		vScale = -1;
		break;
	}

	for (i = 0; i < face->count; i++) {
		val = (face->verts[i][uAxis] * uScale - uOrg) / TILE_SIZE * width;
		if (val < 0.5f)
			val = 0.5f;
		if (val > width - 0.5f)
			val = width - 0.5f;
		face->uvLight[i][0] = val;
		val = (face->verts[i][vAxis] * vScale - vOrg) / TILE_SIZE * height;
		if (val < 0.5f)
			val = 0.5f;
		if (val > height - 0.5f)
			val = height - 0.5f;
		face->uvLight[i][1] = val;
	}
}

static void TerBSP_SetProjection(TerFace *face, Camera *camera)
{
	int i;
	float maxz;

	maxz = 0;
	for (i = 0; i < face->count; i++) {
		Camera_TransformVert(camera, face->verts[i], face->verts[i]);
		Camera_ProjectVert3_jp(camera, face->verts[i], face->verts[i]);
		if (face->verts[i][2] > maxz)
			maxz = face->verts[i][2];
	}
	face->mip = GetMipLevel(maxz * camera->scale * 16.0f);
}

static int TerBSP_SetTriList(TerFace *face)
{
	int count = 0, unmarked = 0, marked = 0;
	int i, first, cur, last, sum;

	for (i = 0; i < face->count; i++) {
		if (face->markers[i])
			marked++;
		else
			unmarked++;
	}

	first = 0;
	cur = 1;
	last = face->count - 1;
	while (marked) {
		sum = face->markers[cur];
		sum += face->markers[last];
		if (sum != 2 || marked > 3) {
			marked--;
			if (!face->markers[cur]) {
				face->markers[cur] = 1;
				unmarked--;
				marked++;
			}
			if (!face->markers[last]) {
				face->markers[last] = 1;
				unmarked--;
				marked++;
			}
			s_ptri[count][0] = first;
			s_ptri[count][1] = cur;
			s_ptri[count][2] = last;
			count++;
			first = cur;
			cur = (cur + 1) % face->count;
		} else if (!unmarked) {
			s_ptri[count][0] = first;
			s_ptri[count][1] = cur;
			s_ptri[count][2] = last;
			count++;
			marked = 0;
		} else {
			for (i = 0; i < unmarked + 1; i++) {
				s_ptri[count][0] = first;
				s_ptri[count][1] = cur;
				cur = (cur + 1) % face->count;
				s_ptri[count][2] = cur;
				count++;
			}
			unmarked = 0;
			marked = 0;
		}
	}
	return count;
}

static void TerBSP_CopyToTerPoly(TerFace *face, TerrainPoly *poly, int tri, int reverse)
{
	int i, j;
	float light;

	if (reverse) {
		for (i = 2, j = 0; j < 3; i--, j++) {
			VectorCopy(face->verts[s_ptri[tri][j]], poly->verts[i].pos);
			poly->verts[i].u = face->uvLight[s_ptri[tri][j]][0];
			poly->verts[i].v = face->uvLight[s_ptri[tri][j]][1];
			light = face->uvLight[s_ptri[tri][j]][2];
			poly->verts[i].light = light;
			if (g_CardFlag) {
				poly->verts[i].color[0] = light;
				poly->verts[i].color[1] = light;
				poly->verts[i].color[2] = light;
			}
		}
	} else {
		for (i = 0; i < 3; i++) {
			VectorCopy(face->verts[s_ptri[tri][i]], poly->verts[i].pos);
			poly->verts[i].u = face->uvLight[s_ptri[tri][i]][0];
			poly->verts[i].v = face->uvLight[s_ptri[tri][i]][1];
			light = face->uvLight[s_ptri[tri][i]][2];
			poly->verts[i].light = light;
			if (g_CardFlag) {
				poly->verts[i].color[0] = light;
				poly->verts[i].color[1] = light;
				poly->verts[i].color[2] = light;
			}
		}
	}
	poly->count = 3;
	poly->mip_source = face->texture;
	poly->mip = face->mip;
	poly->depth = 1;
	poly->kind = TERPOLY_SOLID;
	poly->texture = NULL;
	poly->cardTexture = 0;
}

void TerBSP_DrawBSPPolyAsTerrain(BSPFile *bsp, BSPPoly *src, Camera *camera,
	Canvas *canvas, Canvas *zcanvas, int reverse)
{
	TerrainPoly *poly;
	int i, j, x, z, minx, minz, maxx, maxz, count;
	vec3_t mins, maxs;
	TerFace *face, *out;

	poly = &s_TerPoly;
	poly->verts = s_TerrainVerts;
	maxs[0] = maxs[1] = maxs[2] = -1.0e10f;
	mins[0] = mins[1] = mins[2] = 1.0e10f;
	if (g_CardFlag)
		s_fLightMax = 255.5f;
	else
		s_fLightMax = 31.5f;

	face = &s_TmpFace;
	face->count = src->numverts;
	face->tile = NULL;
	for (i = 0; i < face->count; i++) {
		Bsp2WorldTrans(bsp, src->verts[i].xyz, face->verts[i]);
		face->markers[i] = src->verts[i].marker;
		for (j = 0; j < 3; j++) {
			if (face->verts[i][j] < mins[j])
				mins[j] = face->verts[i][j];
			if (face->verts[i][j] > maxs[j])
				maxs[j] = face->verts[i][j];
		}
	}

	minx = (int)mins[0] >> TILE_SHIFT;
	minz = (int)mins[2] >> TILE_SHIFT;
	maxx = (int)maxs[0] >> TILE_SHIFT;
	maxz = (int)maxs[2] >> TILE_SHIFT;
	for (x = minx; x < maxx + 1; x++) {
		for (z = minz; z < maxz + 1; z++) {
			out = TerBSP_ClipToTile(x, z, face);
			if (!out)
				continue;
			TerBSP_SetUVData(out, x, z);
			TerBSP_SetLightData(out, x, z);
			TerBSP_SetProjection(out, camera);
			count = TerBSP_SetTriList(out);
			for (i = 0; i < count; i++) {
				TerBSP_CopyToTerPoly(out, poly, i, reverse);
				if (!g_CardFlag)
					Terrain_NewerPoly(poly, canvas, zcanvas);
				else
					Card_DrawTerrainPoly(poly);
			}
		}
	}
}
