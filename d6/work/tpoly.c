#include <math.h>
#include "camera.h"
#include "bitmap.h"
#include "span.h"
#include "light.h"
#include <assert.h>
#include "vector.h"
#include "wlight.h"
#include "fixed.h"


int gNumNewVerts;


extern SpanKernel asm_PerspectiveScanline88, asm_PerspectiveScanline78, asm_PerspectiveScanline79;
extern SpanKernel Bsp_TexSpanSub16, Bsp_TexSpanSub16_Mip1, Bsp_TexSpanSub16_Mip2, Bsp_TexSpanSub16_Mip3;
extern SpanKernel Model_TexSpanSub16, Model_TexSpanSub16Trans;
extern void asm_TerrainFillZBuf(u16 *, int, int, int);

#define MAX_NEWVERTS (32)
#define MAX_CLIPVERTS (16)
#define MAX_SCREEN_HEIGHT (480)


typedef struct {
	vec3_t pos;
	float light;
	float screen[2];
	float u;
	float v;
	u32 flags;
} PolyVertex;


typedef struct {
	int x;
	int u;
	int v;
	int z;
	float q;
	float uq;
	float vq;
	u8 light;
} TerrainSpan;









extern void asm_TerrainScanline(int, int, int, int, int, int, u16 *, u8 *, int, int);









static TerrainSpan rightSpans[MAX_SCREEN_HEIGHT];
static TerrainSpan leftSpans[MAX_SCREEN_HEIGHT];
PolyVertex gNewVerts[MAX_NEWVERTS];









static u8 quickClip(const PolyVertex *vert, float slope, i16 plane)
{
	switch (plane) {
	case FRUSTUM_LEFT:
		return vert->pos[0] * slope > -vert->pos[2];
	case FRUSTUM_RIGHT:
		return vert->pos[0] * slope < vert->pos[2];
	case FRUSTUM_TOP:
		return vert->pos[1] * slope < vert->pos[2];
	case FRUSTUM_BOTTOM:
		return -vert->pos[2] < vert->pos[1] * slope;
	case FRUSTUM_NEAR:
		return vert->pos[2] > 0.1;
	}

	return 0;
}


float dOneOverZdX;
float dOneOverZdY;
float aOneOverZTop;
float aVOverZTop;
float originY;
float originX;
float aUOverZTop;
float dVOverZdY;
float dVOverZdX;
float dUOverZdY;
float dUOverZdX;









static int clipToFrustumPlane(PolyVertex **verts, int nVerts, PolyVertex **out, Camera *camera, int plane)
{
	FrustumPlane *p;
	u8 nextInside, inside;
	float duv[2], d1, d0;
	int nOut, j, i;
	PolyVertex *v;
	vec4_t delta;




	struct {
		PolyVertex **vert;
		float t;
	} edge;




	p = &camera->planes[plane];
	nOut = 0;
	inside = quickClip(verts[0], p->slope, (i16)plane);
	for (i = 0; i < nVerts; i++) {
		if (inside) {
			edge.vert = &out[nOut++];
			v = verts[i];
			*edge.vert = v;
		}




		j = (i + 1) % nVerts;
		nextInside = quickClip(verts[j], p->slope, (i16)plane);
		if (inside != nextInside) {
			out[nOut] = &gNewVerts[gNumNewVerts++];
			assert(gNumNewVerts < 32);
			d0 = Vec3_DotProduct(verts[i]->pos, p->local);
			d1 = Vec3_DotProduct(verts[j]->pos, p->local) - d0;
			if (plane == FRUSTUM_NEAR)
				edge.t = (0.0f - d0) / d1;
			else
				edge.t = -d0 / d1;
			Vec4_SubVec4Copy(verts[j]->pos, verts[i]->pos, delta);
			Vec4_MulScalar(delta, edge.t);
			Vec4_AddVec4Copy(verts[i]->pos, delta, out[nOut]->pos);
			edge.vert = &verts[j];
			duv[0] = ((*edge.vert)->u - verts[i]->u) * edge.t;
			duv[1] = ((*edge.vert)->v - verts[i]->v) * edge.t;
			out[nOut]->u = verts[i]->u + duv[0];
			out[nOut]->v = verts[i]->v + duv[1];
			Camera_ProjectVert(camera, out[nOut]->pos, out[nOut]->screen);
			nOut++;
		}

		inside = nextInside;
	}





	return nOut;
}











int Terrain_ClipPoly(PolyVertex **verts, int nVerts, Camera *camera)
{
	PolyVertex *buff[2][MAX_CLIPVERTS];
	PolyVertex **in;
	int plane, side;





	in = verts;
	side = 0;
	gNumNewVerts = 0;
	for (plane = 0; plane < FRUSTUM_BOTTOM; plane++) {
		if (plane == FRUSTUM_FAR)
			continue;
		nVerts = clipToFrustumPlane(in, nVerts, buff[side], camera, plane);
		if (!nVerts)
			return 0;
		in = buff[side];
		side ^= 1;
	}





	return clipToFrustumPlane(in, nVerts, verts, camera, FRUSTUM_BOTTOM);
}











int clipToPlane(PolyVertex **verts, int nVerts, PolyVertex **out, Camera *camera, const vec4_t plane)
{
	float d0, d1, t, dist, duv[2];
	int i, j, nOut;
	u8 nextInside, inside;
	vec3_t delta, normal;




	nOut = 0;
	dist = plane[3] - Vec3_DotProduct(camera->position, plane);
	Vec3_MulMat3Copy(plane, camera->transpose, normal);
	d0 = Vec3_DotProduct(verts[0]->pos, normal);
	inside = d0 >= dist;
	for (i = 0; i < nVerts; i++) {
		if (inside)
			out[nOut++] = verts[i];




		j = (i + 1) % nVerts;
		d1 = Vec3_DotProduct(verts[j]->pos, normal);
		nextInside = d1 >= dist;
		if (inside != nextInside) {
			out[nOut] = &gNewVerts[gNumNewVerts++];
			assert(gNumNewVerts < 32);
			t = (dist - d0) / (d1 - d0);
			Vec3_SubVec3Copy(verts[j]->pos, verts[i]->pos, delta);
			Vec3_MulScalar(delta, t);
			Vec3_AddVec3Copy(verts[i]->pos, delta, out[nOut]->pos);
			duv[0] = (verts[j]->u - verts[i]->u) * t;
			duv[1] = (verts[j]->v - verts[i]->v) * t;
			out[nOut]->u = verts[i]->u + duv[0];
			out[nOut]->v = verts[i]->v + duv[1];
			Camera_ProjectVert(camera, out[nOut]->pos, out[nOut]->screen);
			nOut++;
		}

		d0 = d1;
		inside = nextInside;
	}





	return nOut;
}











void clipToWater(PolyVertex **verts, int nVerts, PolyVertex **above, int *nAbove,
				 PolyVertex **below, int *nBelow, Camera *camera, int waterY)
{
	float dist, t, duv[2], d0, d1;
	vec3_t normal;
	u8 inside, nextInside;
	int j, i;
	vec4_t delta;




	*nAbove = 0;
	*nBelow = 0;
	normal[0] = 0;
	normal[1] = 1;
	normal[2] = 0;
	dist = waterY - Vec3_DotProduct(camera->position, normal);
	Vec3_MulMat3(normal, camera->transpose);
	d0 = Vec3_DotProduct(verts[0]->pos, normal);
	inside = d0 >= dist;
	for (i = 0; i < nVerts; i++) {
		if (inside)
			above[(*nAbove)++] = verts[i];
		else
			below[(*nBelow)++] = verts[i];




		j = (i + 1) % nVerts;
		d1 = Vec3_DotProduct(verts[j]->pos, normal);
		nextInside = d1 >= dist;
		if (inside != nextInside) {
			above[*nAbove] = &gNewVerts[gNumNewVerts];
			below[*nBelow] = &gNewVerts[gNumNewVerts++];
			assert(gNumNewVerts < 32);
			t = (dist - d0) / (d1 - d0);
			Vec4_SubVec4Copy(verts[j]->pos, verts[i]->pos, delta);
			Vec4_MulScalar(delta, t);
			Vec4_AddVec4Copy(verts[i]->pos, delta, above[*nAbove]->pos);
			duv[0] = t * (verts[j]->u - verts[i]->u);
			duv[1] = t * (verts[j]->v - verts[i]->v);
			above[*nAbove]->u = verts[i]->u + duv[0];
			above[*nAbove]->v = verts[i]->v + duv[1];
			Camera_ProjectVert(camera, above[*nAbove]->pos, above[*nAbove]->screen);
			(*nAbove)++;
			(*nBelow)++;
		}


		d0 = d1;
		inside = nextInside;
	}
}













static void FloorDivMod(int num, int den, int *floor, int *mod)
{
	assert(den > 0);

	if (num >= 0) {
		*floor = num / den;
		*mod = num % den;
	} else {
		*floor = -((-num) / den);
		*mod = (-num) % den;
		if (*mod) {
			(*floor)--;
			*mod = den - *mod;
		}
	}
}

static void scanTerrainEdge(const PolyVertex *top, const PolyVertex *bottom, TerrainSpan *spans)
{
	int height, dz, dx, count, den, v, u, z, light, endLight, dv, x, dl, du, invHeight, y, xStep, num, errorTerm;
	TerrainSpan *span;

	height = ceil(bottom->screen[1]) - ceil(top->screen[1]);
	if (height <= 0)
		return;

	count = height;
	den = height;
	y = top->screen[1];
	dx = bottom->screen[0] - top->screen[0];
	u = top->u * 65536.0;
	v = top->v * 65536.0;
	invHeight = fixedDivide(1 << 16, height << 16);
	du = fixedMultiply((int)(bottom->u * 65536.0) - u, invHeight);
	dv = fixedMultiply((int)(bottom->v * 65536.0) - v, invHeight);
	z = fixedDivide(1 << 16, (int)(top->pos[2] * 65536.0) >> 8);
	dz = fixedMultiply(fixedDivide(1 << 16, (int)(bottom->pos[2] * 65536.0) >> 8) - z, invHeight);
	light = top->light * 65536.0;
	endLight = bottom->light * 65536.0;
	if (light < 0)
		light = 0;
	if (endLight < 0)
		endLight = 0;
	dl = fixedMultiply(endLight - light, invHeight);

	if (count > 0) {
		FloorDivMod(-1, height, &x, &errorTerm);
		x += 1.0f + top->screen[0];
		FloorDivMod(dx, height, &xStep, &num);
		span = &spans[y];
		while (count) {
			span->x = x;
			span->u = u;
			span->v = v;
			span->z = z;
			span->light = light >> 16;
			x += xStep;
			u += du;
			v += dv;
			z += dz;
			light += dl;
			span++;
			errorTerm += num;
			if (errorTerm > den) {
				x++;
				errorTerm -= den;
			}
			count--;
		}
	}
}

static void terrainScanline(Bitmap *texture, u16 *dest, u16 *zbuf, int width,
	int u, int v, int endU, int endV, u8 light, u8 endLight, int z, int endZ)
{
	int du, dv, dl, dz, invWidth;

	invWidth = fixedDivide(1 << 16, width << 16);
	du = fixedMultiply(endU - u, invWidth);
	dv = fixedMultiply(endV - v, invWidth);
	dl = fixedMultiply((endLight - light) << 16, invWidth);
	dz = fixedMultiply(endZ - z, invWidth);
	asm_TerrainScanline(v, u, dv, du, width, texture->size.width, dest,
	    texture->surface + (v >> 16) * texture->size.width + (u >> 16), light << 16, dl << 3);
	asm_TerrainFillZBuf(zbuf, z, dz, width);
}

void newPerspect(Bitmap *, Canvas *, Canvas *, PolyVertex **, int);

void Terrain_Poly(Bitmap *texture, Canvas *canvas, Canvas *depth,
				  PolyVertex **verts, int nVerts)
{
	int xmin;
	i8 left, right;
	u16 *zbuf;
	int ymin;
	i8 top, bottom, current;
	u8 *dest;
	float area;
	int ymax, width, i, xmax;

	ymin = canvas->size.height;
	xmin = canvas->size.width;
	ymax = -1;
	xmax = -1;
	for (i = 0; i < nVerts; i++) {
		verts[i]->light = terrain_lightfade(verts[i]->light, verts[i]->pos[2]);
		if (verts[i]->light > MAX_SHADE)
			verts[i]->light = MAX_SHADE;
		if (verts[i]->light < 0.0f)
			verts[i]->light = 0.0f;
	}
	if (verts[0]->pos[2] < 3072.0f) {
		newPerspect(texture, canvas, depth, verts, nVerts);
		return;
	}

	gPal16 = texture->palette;
	for (i = 0; i < nVerts; i++) {
		if (xmin > verts[i]->screen[0])
			xmin = verts[i]->screen[0];
		if (xmax < verts[i]->screen[0])
			xmax = verts[i]->screen[0];
		if (ymin > verts[i]->screen[1]) {
			ymin = verts[i]->screen[1];
			top = i;
		}
		if (ymax < verts[i]->screen[1]) {
			ymax = verts[i]->screen[1];
			bottom = i;
		}
		if (verts[i]->pos[2] < 128.0f)
			verts[i]->pos[2] = 128.0f;
	}
	if (xmax < 0 || xmin >= canvas->clip.right || ymax < 0 || ymin >= canvas->clip.bottom ||
	    xmin == xmax || ymin == ymax)
		return;

	right = (top + 1) % nVerts;
	left = (top - 1 + nVerts) % nVerts;
	area = (verts[right]->screen[0] - verts[top]->screen[0]) *
	       (verts[left]->screen[1] - verts[top]->screen[1]) -
	       (verts[right]->screen[1] - verts[top]->screen[1]) *
	       (verts[left]->screen[0] - verts[top]->screen[0]);
	if (area < 0.0f)
		return;

	current = top;
	do {
		scanTerrainEdge(verts[current], verts[left], leftSpans);
		current = left;
		left = (left - 1 + nVerts) % nVerts;
	} while (current != bottom);
	current = top;
	do {
		scanTerrainEdge(verts[current], verts[right], rightSpans);
		current = right;
		right = (right + 1) % nVerts;
	} while (current != bottom);

	dest = canvas->surface + canvas->pitch * ymin;
	zbuf = (u16 *)(depth->surface + depth->pitch * ymin);
	for (i = ymin; i < ymax; i++) {
		if (leftSpans[i].x < canvas->clip.right && rightSpans[i].x >= canvas->clip.left) {
			width = rightSpans[i].x - leftSpans[i].x;
			if (width > 0)
				terrainScanline(texture, (u16 *)dest + leftSpans[i].x, zbuf + leftSpans[i].x, width,
				                leftSpans[i].u, leftSpans[i].v, rightSpans[i].u, rightSpans[i].v,
				                leftSpans[i].light, rightSpans[i].light,
				                leftSpans[i].z, rightSpans[i].z);
		}
		dest += canvas->pitch;
		zbuf += depth->pitch >> 1;
	}
}

static void perspectScanEdge(const PolyVertex *top, const PolyVertex *bottom, TerrainSpan *spans)
{
	int height, dx, den, z, endLight, light, y, dl, dz, x, xStep, num, invHeight, errorTerm, count;
	TerrainSpan *span;

	height = ceil(bottom->screen[1]) - ceil(top->screen[1]);
	if (height <= 0)
		return;

	count = height;
	den = height;
	y = top->screen[1];
	dx = bottom->screen[0] - top->screen[0];
	invHeight = fixedDivide(1 << 16, height << 16);
	z = fixedDivide(1 << 16, (int)(top->pos[2] * 65536.0) >> 8);
	dz = fixedMultiply(fixedDivide(1 << 16, (int)(bottom->pos[2] * 65536.0) >> 8) - z, invHeight);
	light = terrain_lightfade(MAX_SHADE << 16, top->pos[2]);
	endLight = terrain_lightfade(MAX_SHADE << 16, bottom->pos[2]);
	if (light < 0)
		light = 0;
	if (light > (MAX_SHADE << 16))
		light = MAX_SHADE << 16;
	if (endLight < 0)
		endLight = 0;
	if (endLight > (MAX_SHADE << 16))
		endLight = MAX_SHADE << 16;
	dl = fixedMultiply(endLight - light, invHeight);

	if (count > 0) {
		FloorDivMod(-1, height, &x, &errorTerm);
		x += 1.0f + top->screen[0];
		FloorDivMod(dx, height, &xStep, &num);
		span = &spans[y];
		while (count) {
			span->x = x;
			span->z = z;
			span->light = light >> 16;
			x += xStep;
			light += dl;
			z += dz;
			span++;
			errorTerm += num;
			if (errorTerm > den) {
				x++;
				errorTerm -= den;
			}
			count--;
		}
	}
}

static void perspectScanline(Bitmap *texture, u16 *dest, u16 *zbuf, int x0, int x1, int y,
					  u8 light, u8 endLight, int z, int endZ, Camera *camera, const mat3_t gradients)
{
	float l1, left, dl, stepQ, u0, rowU, stepV, rowV, scale;
	u8 *surface;
	float q1, du;
	u16 *out;
	double rowQ;
	float stepU, u1, right;
	int groups, first, tail, count, width, dz, last;
	float row, dv, v0, q0, v1, l0;

	if (light > 0 && endLight > 0) {
		surface = texture->surface;
		out = dest;
		first = x0;
		last = x1;
		count = x1 - x0 + 1;
		groups = count >> 4;
		tail = count & 15;
		if (!tail) {
			tail = 16;
			groups--;
		}

		left = first - camera->center[0];
		right = last - camera->center[0];
		row = y - camera->center[1];
		width = last - first;
		scale = 1.0f / width * 16.0;
		rowU = row * gradients[0][1] + gradients[0][2];
		rowV = row * gradients[1][1] + gradients[1][2];
		rowQ = row * gradients[2][1] + gradients[2][2];
		u0 = left * gradients[0][0] + rowU;
		v0 = left * gradients[1][0] + rowV;
		q0 = left * gradients[2][0] + rowQ;
		l0 = light;
		u1 = right * gradients[0][0] + rowU;
		v1 = right * gradients[1][0] + rowV;
		q1 = right * gradients[2][0] + rowQ;
		stepU = (u1 - u0) * scale;
		stepV = (v1 - v0) * scale;
		stepQ = (q1 - q0) * scale;
		l1 = endLight;
		dl = (l1 - l0) * scale;
		dv = 0;
		du = 0;

		if (texture->size.width == 256 && texture->size.height == 256)
			asm_PerspectiveScanline88(surface, out, u0, v0, q0, stepU, stepV, stepQ,
			    u1, v1, q1, tail, groups, du, dv, dl, l0);
		else if (texture->size.width == 128 && texture->size.height == 256)
			asm_PerspectiveScanline78(surface, out, u0, v0, q0, stepU, stepV, stepQ,
			    u1, v1, q1, tail, groups, du, dv, dl, l0);
		else if (texture->size.width == 128 && texture->size.height == 512)
			asm_PerspectiveScanline79(surface, out, u0, v0, q0, stepU, stepV, stepQ,
			    u1, v1, q1, tail, groups, du, dv, dl, l0);

		if (z > 0x8000 || endZ > 0x8000) {
			z = 0x7fff;
			dz = 0;
		} else
			dz = fixedDivide(endZ - z, count << 16);
		asm_TerrainFillZBuf(zbuf, z, dz, count);
	}
}

void perspectPoly(Bitmap *texture, Camera *camera, PolyVertex **verts,
				  int nVerts, const mat3_t gradients)
{
	Canvas *depth = camera->depth, *canvas = camera->canvas;
	u16 *zbuf;
	u8 *dest;
	int xmax, xmin, ymax, width, ymin, i;
	i8 bottom, current, top, right, left;
	float area;

	ymin = canvas->size.height;
	xmin = canvas->size.width;
	ymax = -1;
	xmax = -1;
	gPal16 = texture->palette;
	for (i = 0; i < nVerts; i++) {
		if (xmin > verts[i]->screen[0])
			xmin = verts[i]->screen[0];
		if (xmax < verts[i]->screen[0])
			xmax = verts[i]->screen[0];
		if (ymin > verts[i]->screen[1]) {
			ymin = verts[i]->screen[1];
			top = i;
		}
		if (ymax < verts[i]->screen[1]) {
			ymax = verts[i]->screen[1];
			bottom = i;
		}
		if (verts[i]->pos[2] < 128.0f)
			verts[i]->pos[2] = 128.0f;
	}
	if (xmax < 0 || xmin >= canvas->clip.right || ymax < 0 || ymin >= canvas->clip.bottom ||
	    xmin == xmax || ymin == ymax)
		return;

	right = (top + 1) % nVerts;
	left = (top - 1 + nVerts) % nVerts;
	area = (verts[right]->screen[0] - verts[top]->screen[0]) *
	       (verts[left]->screen[1] - verts[top]->screen[1]) -
	       (verts[right]->screen[1] - verts[top]->screen[1]) *
	       (verts[left]->screen[0] - verts[top]->screen[0]);
	if (area < 0.0f)
		return;

	current = top;
	do {
		perspectScanEdge(verts[current], verts[left], leftSpans);
		current = left;
		left = (left - 1 + nVerts) % nVerts;
	} while (current != bottom);
	current = top;
	do {
		perspectScanEdge(verts[current], verts[right], rightSpans);
		current = right;
		right = (right + 1) % nVerts;
	} while (current != bottom);

	dest = canvas->surface + canvas->pitch * ymin;
	zbuf = (u16 *)(depth->surface + depth->pitch * ymin);
	for (i = ymin; i < ymax; i++) {
		if (leftSpans[i].x < canvas->clip.right && rightSpans[i].x >= canvas->clip.left) {
			width = rightSpans[i].x - leftSpans[i].x;
			if (width > 0)
				perspectScanline(texture, (u16 *)dest + leftSpans[i].x, zbuf + leftSpans[i].x,
				                 leftSpans[i].x, rightSpans[i].x, i,
				                 leftSpans[i].light, rightSpans[i].light,
				                 leftSpans[i].z, rightSpans[i].z, camera, gradients);
		}
		dest += canvas->pitch;
		zbuf += depth->pitch >> 1;
	}
}

static void newScanEdge(PolyVertex *top, PolyVertex *bottom, TerrainSpan *spans)
{
	int count, height, y, x, den, z, dz, dx, xStep, num, errorTerm;
	float dl, light, endLight;
	TerrainSpan *span;

	height = ceil(bottom->screen[1]) - ceil(top->screen[1]);
	if (height <= 0)
		return;

	count = height;
	den = height;
	y = top->screen[1];
	dx = bottom->screen[0] - top->screen[0];
	light = top->light;
	endLight = bottom->light;
	if (light < 0.0f)
		light = 0.0f;
	if (endLight < 0.0f)
		endLight = 0.0f;
	dl = (endLight - light) / height;
	z = fixedDivide(1 << 16, (int)(top->pos[2] * 65536.0) >> 8);
	dz = fixedDivide(fixedDivide(1 << 16, (int)(bottom->pos[2] * 65536.0) >> 8) - z, height << 16);

	if (count > 0) {
		FloorDivMod(-1, height, &x, &errorTerm);
		x += 1.0f + top->screen[0];
		FloorDivMod(dx, height, &xStep, &num);
		span = &spans[y];
		while (count) {
			span->x = x;
			span->z = z;
			span->light = light;
			span->q = (x - originX) * dOneOverZdX + aOneOverZTop + (y - originY) * dOneOverZdY;
			span->uq = (x - originX) * dUOverZdX + aUOverZTop + (y - originY) * dUOverZdY;
			span->vq = (x - originX) * dVOverZdX + aVOverZTop + (y - originY) * dVOverZdY;
			span++;
			x += xStep;
			y++;
			light += dl;
			z += dz;
			errorTerm += num;
			if (errorTerm > den) {
				x++;
				errorTerm -= den;
			}
			count--;
		}
	}
}

static void newScanline(Bitmap *texture, u16 *dest, u16 *zbuf, int width, float u, float v, float q,
				 u8 light, u8 endLight, int z, int endZ)
{
	float dl, q0, stepV, v0, v1, stepU, u0, u1, stepQ, q1;
	int groups, tail;

	groups = width >> 4;
	tail = width & 15;
	if (!tail) {
		tail = 16;
		groups--;
	}

	stepU = dUOverZdX * 16.0f;
	stepV = dVOverZdX * 16.0f;
	stepQ = dOneOverZdX * 16.0f;
	u0 = u;
	v0 = v;
	q0 = q;
	u1 = dUOverZdX * width + u0;
	v1 = dVOverZdX * width + v0;
	q1 = dOneOverZdX * width + q0;
	dl = (endLight - light) * 16.0 / width;

	if (texture->size.width == 256 && texture->size.height == 256)
		asm_PerspectiveScanline88(texture->surface, dest, u0, v0, q0, stepU, stepV, stepQ,
		    u1, v1, q1, tail, groups, 0, 0, dl, light);
	else if (texture->size.width == 128 && texture->size.height == 128)
		Bsp_TexSpanSub16(texture->surface, dest, u0, v0, q0, stepU, stepV, stepQ,
		    u1, v1, q1, tail, groups, 0, 0, dl, light);
	else if (texture->size.width == 128 && texture->size.height == 256)
		asm_PerspectiveScanline78(texture->surface, dest, u0, v0, q0, stepU, stepV, stepQ,
		    u1, v1, q1, tail, groups, 0, 0, dl, light);
	else if (texture->size.width == 128 && texture->size.height == 512)
		asm_PerspectiveScanline79(texture->surface, dest, u0, v0, q0, stepU, stepV, stepQ,
		    u1, v1, q1, tail, groups, 0, 0, dl, light);

	asm_TerrainFillZBuf(zbuf, z, fixedDivide(endZ - z, width << 16), width);
}

static void calcPerspGradients(PolyVertex **verts, int nVerts, int top)
{
	int right, left;
	float oneOverdY, oneOverdX, aOneOverZ[MAX_CLIPVERTS];
	float aUOverZ[MAX_CLIPVERTS], aVOverZ[MAX_CLIPVERTS], dy0, dy1;
	PolyVertex **vert;

	left = (top - 1 + nVerts) % nVerts;
	right = (top + 1) % nVerts;
	vert = verts + right;
	oneOverdX = 1.0 / ((verts[top]->screen[0] - (*vert)->screen[0]) *
	                   (verts[left]->screen[1] - (*vert)->screen[1]) -
	                   (verts[left]->screen[0] - (*vert)->screen[0]) *
	                   (verts[top]->screen[1] - (*vert)->screen[1]));
	oneOverdY = -oneOverdX;

	aOneOverZ[left] = 1.0f / verts[left]->pos[2];
	aUOverZ[left] = verts[left]->u * aOneOverZ[left];
	aVOverZ[left] = verts[left]->v * aOneOverZ[left];
	aOneOverZ[top] = 1.0f / verts[top]->pos[2];
	aUOverZ[top] = verts[top]->u * aOneOverZ[top];
	aVOverZ[top] = verts[top]->v * aOneOverZ[top];
	aOneOverZ[right] = 1.0f / verts[right]->pos[2];
	aUOverZ[right] = verts[right]->u * aOneOverZ[right];
	aVOverZ[right] = verts[right]->v * aOneOverZ[right];

	aOneOverZTop = aOneOverZ[top];
	originX = verts[top]->screen[0];
	originY = verts[top]->screen[1];
	dOneOverZdX = ((aOneOverZ[top] - aOneOverZ[right]) * (dy0 = verts[left]->screen[1] - verts[right]->screen[1]) -
	               (aOneOverZ[left] - aOneOverZ[right]) * (dy1 = verts[top]->screen[1] - verts[right]->screen[1])) * oneOverdX;
	aUOverZTop = aUOverZ[top];
	aVOverZTop = aVOverZ[top];
	dOneOverZdY = ((aOneOverZ[top] - aOneOverZ[right]) * (verts[left]->screen[0] - verts[right]->screen[0]) -
	               (aOneOverZ[left] - aOneOverZ[right]) * (verts[top]->screen[0] - verts[right]->screen[0])) * oneOverdY;
	dUOverZdX = ((aUOverZ[top] - aUOverZ[right]) * dy0 - (aUOverZ[left] - aUOverZ[right]) * dy1) * oneOverdX;
	dUOverZdY = ((aUOverZ[top] - aUOverZ[right]) * (verts[left]->screen[0] - verts[right]->screen[0]) -
	             (aUOverZ[left] - aUOverZ[right]) * (verts[top]->screen[0] - verts[right]->screen[0])) * oneOverdY;
	dVOverZdX = ((aVOverZ[top] - aVOverZ[right]) * dy0 - (aVOverZ[left] - aVOverZ[right]) * dy1) * oneOverdX;
	dVOverZdY = ((aVOverZ[top] - aVOverZ[right]) * (verts[left]->screen[0] - verts[right]->screen[0]) -
	             (aVOverZ[left] - aVOverZ[right]) * (verts[top]->screen[0] - verts[right]->screen[0])) * oneOverdY;
}

void newPerspect(Bitmap *texture, Canvas *canvas, Canvas *depth,
				 PolyVertex **verts, int nVerts)
{
	int xmin, i, ymin, xmax, ymax, width;
	u8 *dest;
	u16 *zbuf;
	float area;
	i8 top, right, left, bottom, current;

	ymin = canvas->size.height;
	xmin = canvas->size.width;
	ymax = -1;
	xmax = -1;
	gPal16 = texture->palette;
	for (i = 0; i < nVerts; i++) {
		if (xmin > verts[i]->screen[0])
			xmin = verts[i]->screen[0];
		if (xmax < verts[i]->screen[0])
			xmax = verts[i]->screen[0];
		if (ymin > verts[i]->screen[1]) {
			ymin = verts[i]->screen[1];
			top = i;
		}
		if (ymax < verts[i]->screen[1]) {
			ymax = verts[i]->screen[1];
			bottom = i;
		}
		if (verts[i]->pos[2] < 128.0f)
			verts[i]->pos[2] = 128.0f;
	}
	if (xmax < 0 || xmin >= canvas->clip.right || ymax < 0 || ymin >= canvas->clip.bottom ||
	    xmin == xmax || ymin == ymax)
		return;

	right = (top + 1) % nVerts;
	left = (top - 1 + nVerts) % nVerts;
	area = (verts[right]->screen[0] - verts[top]->screen[0]) *
	       (verts[left]->screen[1] - verts[top]->screen[1]) -
	       (verts[right]->screen[1] - verts[top]->screen[1]) *
	       (verts[left]->screen[0] - verts[top]->screen[0]);
	if (area < 0.0f)
		return;

	calcPerspGradients(verts, nVerts, top);
	current = top;
	do {
		newScanEdge(verts[current], verts[left], leftSpans);
		current = left;
		left = (left - 1 + nVerts) % nVerts;
	} while (current != bottom);
	current = top;
	do {
		newScanEdge(verts[current], verts[right], rightSpans);
		current = right;
		right = (right + 1) % nVerts;
	} while (current != bottom);

	dest = canvas->surface + canvas->pitch * ymin;
	zbuf = (u16 *)(depth->surface + depth->pitch * ymin);
	for (i = ymin; i < ymax; i++) {
		if (leftSpans[i].x < canvas->clip.right && rightSpans[i].x >= canvas->clip.left) {
			width = rightSpans[i].x - leftSpans[i].x;
			if (width > 0)
				newScanline(texture, (u16 *)dest + leftSpans[i].x, zbuf + leftSpans[i].x, width,
				            leftSpans[i].uq, leftSpans[i].vq, leftSpans[i].q,
				            leftSpans[i].light, rightSpans[i].light, leftSpans[i].z, rightSpans[i].z);
		}
		dest += canvas->pitch;
		zbuf += depth->pitch >> 1;
	}
}
