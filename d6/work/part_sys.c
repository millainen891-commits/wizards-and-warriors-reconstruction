#include <math.h>
#include "camera.h"
#include "bitmap.h"
#include "palette.h"
#include "part_sys.h"

#define CIRCLEMAP_SIZE (256)
#define MAX_CIRCLEFRAMES (16)

typedef struct {
	float start;
	float width;
} CircleSpan;

extern CircleSpan g_circleMap[][CIRCLEMAP_SIZE];
extern void memset16(void *, u16, int), memset16TL25(void *, u16, int), memset16TL50(void *, u16, int);
int g_numCircleFrames = 0, g_curframe = 0;
static float g_circleWidth = 256.0f;

void CreateCircleMap(void)
{
	int bottomRow, topRow;
	float radius, square;
	float left, offset, span;

	radius = 256.0;
	radius = radius * 0.5 - 1.0;
	square = radius * radius;
	for (topRow = -CIRCLEMAP_SIZE / 2; topRow < 0; topRow++) {
		offset = topRow;
		offset *= offset;
		offset = square - offset;
		span = sqrt(offset);
		left = radius - (int)span;
		g_circleMap[0][CIRCLEMAP_SIZE / 2 + topRow].start = left;
		g_circleMap[0][CIRCLEMAP_SIZE / 2 + topRow].width = 256.0 - 2.0 * left;
	}
	for (bottomRow = 0; bottomRow < CIRCLEMAP_SIZE / 2; bottomRow++) {
		offset = bottomRow;
		offset *= offset;
		offset = square - offset;
		span = sqrt(offset);
		left = radius - (int)span;
		g_circleMap[0][CIRCLEMAP_SIZE / 2 + bottomRow].start = left;
		g_circleMap[0][CIRCLEMAP_SIZE / 2 + bottomRow].width = 256.0 - 2.0 * left;
	}
	g_numCircleFrames = 1;
}

void Load256SmokeMap(const char *name, int index)
{
	int x, y, first;
	u8 *row;
	Bitmap *image = Bitmap_LoadFromBMP(name);

	if (!image) {
		CreateCircleMap();
		return;
	}
	if (image->size.width != CIRCLEMAP_SIZE || image->size.height != CIRCLEMAP_SIZE) {
		CreateCircleMap();
		return;
	}
	row = image->surface;
	for (y = 0; y < CIRCLEMAP_SIZE; y++) {
		for (first = 0; first < CIRCLEMAP_SIZE; first++)
			if (row[first])
				break;
		g_circleMap[index][y].start = first;
		for (x = first; x < CIRCLEMAP_SIZE; x++)
			if (!row[x])
				break;
		g_circleMap[index][y].width = x - first;
		row += image->size.width;
	}
	Bitmap_Free(image);
}

void Particle_Project(Camera *camera, const vec3_t pos, vec3_t screen)
{
	float iz = 1.0f / pos[2];

	screen[0] = pos[0] * iz * camera->scale + camera->center[0];
	screen[1] = camera->center[1] - pos[1] * iz * camera->scale;
	screen[2] = iz;
}

void CircleParticleTrans25(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette)
{
	u8 *out, *dst;
	Canvas *target;
	u16 value, *z;
	float toMap, fromMap;
	int side, temp, index, length, row, start, height;
	Rect rect;

	target = camera->canvas;
	value = palette->shade[MAX_SHADE][color];
	side = (int)(screen[2] * size);
	rect.left = (int)screen[0] - (side >> 1);
	rect.right = rect.left + side;
	temp = (int)screen[1] - (side >> 1);
	rect.top = temp;
	rect.bottom = temp + side;

	if (rect.bottom < camera->y || rect.top > camera->y + camera->height - 1 ||
	    rect.right < camera->x || rect.left > camera->x + camera->width - 1)
		return;
	if (rect.bottom > camera->y + camera->height - 1 || rect.top < camera->y ||
	    rect.right > camera->x + camera->width - 1 || rect.left < camera->x)
		return;
	temp = rect.right - rect.left + 1;
	height = rect.bottom - rect.top + 1;
	toMap = g_circleWidth / temp;
	fromMap = temp / g_circleWidth;
	dst = target->surface + target->pitch * rect.top + rect.left * 2;
	z = (u16 *)(camera->depth->surface + camera->depth->pitch * rect.top) + rect.left;
	if (*z > (int)(screen[2] * 32.0 * 65536.0))
		return;

	for (row = 0; row < height; row++) {
		index = (int)(row * toMap) & (CIRCLEMAP_SIZE - 1);
		start = (int)(g_circleMap[g_curframe][index].start * fromMap);
		start *= 2;
		out = dst + start;
		length = (int)(g_circleMap[g_curframe][index].width * fromMap);
		if (length > 0)
			memset16TL25(out, value, length);
		dst += target->pitch;
	}
}

void CircleParticleTrans50(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette)
{
	u8 *out, *dst;
	Canvas *target;
	u16 value, *z;
	float toMap, fromMap;
	int side, temp, index, length, row, start, height;
	Rect rect;

	target = camera->canvas;
	value = palette->shade[MAX_SHADE][color];
	side = (int)(screen[2] * size);
	rect.left = (int)screen[0] - (side >> 1);
	rect.right = rect.left + side;
	temp = (int)screen[1] - (side >> 1);
	rect.top = temp;
	rect.bottom = temp + side;

	if (rect.bottom < camera->y || rect.top > camera->y + camera->height - 1 ||
	    rect.right < camera->x || rect.left > camera->x + camera->width - 1)
		return;
	if (rect.bottom > camera->y + camera->height - 1 || rect.top < camera->y ||
	    rect.right > camera->x + camera->width - 1 || rect.left < camera->x)
		return;
	temp = rect.right - rect.left + 1;
	height = rect.bottom - rect.top + 1;
	toMap = g_circleWidth / temp;
	fromMap = temp / g_circleWidth;
	dst = target->surface + target->pitch * rect.top + rect.left * 2;
	z = (u16 *)(camera->depth->surface + camera->depth->pitch * rect.top) + rect.left;
	if (*z > (int)(screen[2] * 32.0 * 65536.0))
		return;

	for (row = 0; row < height; row++) {
		index = (int)(row * toMap) & (CIRCLEMAP_SIZE - 1);
		start = (int)(g_circleMap[g_curframe][index].start * fromMap);
		start *= 2;
		out = dst + start;
		length = (int)(g_circleMap[g_curframe][index].width * fromMap);
		if (length > 0)
			memset16TL50(out, value, length);
		dst += target->pitch;
	}
}

void TextureParticleNoTrans(Camera *camera, const vec3_t screen, float size, Bitmap *texture)
{
	Canvas *target;
	float du, dv, u, v, firstU;
	Rect rect;
	int row, col, width, height, threshold, skipX, skipY;
	u16 *pixel, *z, *line, *zline;
	u8 color, behind[4], *pixels, *dst;

	skipX = skipY = 0;
	target = camera->canvas;
	height = (int)(screen[2] * size);
	width = height;
	rect.left = (int)screen[0] - (width >> 1);
	rect.right = rect.left + width;
	rect.top = (int)screen[1] - (height >> 1);
	rect.bottom = rect.top + height;

	if (rect.bottom < camera->y || rect.top > camera->height + camera->y - 1 ||
	    rect.right < camera->x || rect.left > camera->width + camera->x - 1)
		return;
	if (rect.bottom > camera->height - 1 + camera->y)
		rect.bottom = camera->height - 1 + camera->y;
	if (rect.top < camera->y) {
		skipY = camera->y - rect.top;
		rect.top = camera->y;
	}
	if (rect.right > camera->width - 1 + camera->x)
		rect.right = camera->width - 1 + camera->x;
	if (rect.left < camera->x) {
		skipX = camera->x - rect.left;
		rect.left = camera->x;
	}

	du = (float)texture->size.width / width;
	dv = (float)texture->size.height / height;
	pixels = texture->surface;
	firstU = skipX * du - 0.5;
	u = firstU;
	v = skipY * dv - 0.5;

	width = rect.right - rect.left + 1;
	height = rect.bottom - rect.top + 1;
	line = (u16 *)(target->surface + target->pitch * rect.top) + rect.left;
	dst = (u8 *)line;
	zline = (u16 *)(camera->depth->surface + camera->depth->pitch * rect.top) + rect.left;
	z = zline;
	threshold = (int)(screen[2] * 32.0 * 65536.0);

	behind[0] = *z > threshold;
	z += width;
	behind[1] = *z > threshold;
	z += (camera->depth->pitch >> 1) * height;
	behind[2] = *z > threshold;
	z -= width;
	behind[3] = *z > threshold;
	if (behind[0] && behind[1] && behind[2] && behind[3])
		return;

	for (row = 0; row < height; row++) {
		pixel = (u16 *)dst;
		for (col = 0; col < width; col++) {
			color = pixels[(int)v * 64 + (int)u];
			if (color)
				*pixel = texture->palette->shade[MAX_SHADE][color];
			pixel++;
			u += du;
		}
		u = firstU;
		v += dv;
		dst += target->pitch;
	}
}

void FillParticleNoTrans(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette)
{
	u8 *dst;
	Canvas *target;
	u16 *z, value;
	int row, side, width, height, half;
	Rect rect;

	target = camera->canvas;
	value = palette->shade[MAX_SHADE][color];
	side = (int)(screen[2] * size);
	half = side >> 1;
	rect.left = (int)screen[0] - half;
	rect.right = rect.left + side;
	rect.top = (int)screen[1] - half;
	rect.bottom = rect.top + side;

	if (rect.bottom < camera->y || rect.top > camera->height + camera->y - 1 ||
	    rect.right < camera->x || rect.left > camera->width + camera->x - 1)
		return;
	if (rect.bottom > camera->height - 1 + camera->y)
		rect.bottom = camera->height - 1 + camera->y;
	if (rect.top < camera->y)
		rect.top = camera->y;
	if (rect.right > camera->width - 1 + camera->x)
		rect.right = camera->width - 1 + camera->x;
	if (rect.left < camera->x)
		rect.left = camera->x;

	width = rect.right - rect.left + 1;
	height = rect.bottom - rect.top + 1;
	dst = target->surface + target->pitch * rect.top + rect.left * 2;
	z = (u16 *)(camera->depth->surface + camera->depth->pitch * rect.top) + rect.left;
	if (*z > (int)(screen[2] * 32.0 * 65536.0))
		return;

	for (row = 0; row < height; row++) {
		memset16(dst, value, width);
		dst += target->pitch;
	}
}

void FillParticleTrans25(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette)
{
	u8 *dst;
	Canvas *target;
	u16 *z, value;
	int row, side, width, height, half;
	Rect rect;

	target = camera->canvas;
	value = palette->shade[MAX_SHADE][color];
	side = (int)(screen[2] * size);
	half = side >> 1;
	rect.left = (int)screen[0] - half;
	rect.right = rect.left + side;
	rect.top = (int)screen[1] - half;
	rect.bottom = rect.top + side;

	if (rect.bottom < camera->y || rect.top > camera->height + camera->y - 1 ||
	    rect.right < camera->x || rect.left > camera->width + camera->x - 1)
		return;
	if (rect.bottom > camera->height - 1 + camera->y)
		rect.bottom = camera->height - 1 + camera->y;
	if (rect.top < camera->y)
		rect.top = camera->y;
	if (rect.right > camera->width - 1 + camera->x)
		rect.right = camera->width - 1 + camera->x;
	if (rect.left < camera->x)
		rect.left = camera->x;

	width = rect.right - rect.left + 1;
	height = rect.bottom - rect.top + 1;
	dst = target->surface + target->pitch * rect.top + rect.left * 2;
	z = (u16 *)(camera->depth->surface + camera->depth->pitch * rect.top) + rect.left;
	if (*z > (int)(screen[2] * 32.0 * 65536.0))
		return;

	for (row = 0; row < height; row++) {
		memset16TL25(dst, value, width);
		dst += target->pitch;
	}
}

void FillParticleTrans50(Camera *camera, const vec3_t screen, float size, u8 color, const Pal16 *palette)
{
	u8 *dst;
	Canvas *target;
	u16 *z, value;
	int row, side, width, height, half;
	Rect rect;

	target = camera->canvas;
	value = palette->shade[MAX_SHADE][color];
	side = (int)(screen[2] * size);
	half = side >> 1;
	rect.left = (int)screen[0] - half;
	rect.right = rect.left + side;
	rect.top = (int)screen[1] - half;
	rect.bottom = rect.top + side;

	if (rect.bottom < camera->y || rect.top > camera->height + camera->y - 1 ||
	    rect.right < camera->x || rect.left > camera->width + camera->x - 1)
		return;
	if (rect.bottom > camera->height - 1 + camera->y)
		rect.bottom = camera->height - 1 + camera->y;
	if (rect.top < camera->y)
		rect.top = camera->y;
	if (rect.right > camera->width - 1 + camera->x)
		rect.right = camera->width - 1 + camera->x;
	if (rect.left < camera->x)
		rect.left = camera->x;

	width = rect.right - rect.left + 1;
	height = rect.bottom - rect.top + 1;
	dst = target->surface + target->pitch * rect.top + rect.left * 2;
	z = (u16 *)(camera->depth->surface + camera->depth->pitch * rect.top) + rect.left;
	if (*z > (int)(screen[2] * 32.0 * 65536.0))
		return;

	for (row = 0; row < height; row++) {
		memset16TL50(dst, value, width);
		dst += target->pitch;
	}
}

void DotParticleTrans25(Camera *camera, const vec3_t screen, u8 color, const Pal16 *palette)
{
	Canvas *target;
	u16 *pixel, *depth;
	int src, dst, x, y;

	if (screen[0] < camera->x - 0.5 || screen[0] > camera->width + camera->x - 0.5 ||
	    screen[1] < camera->y - 0.5 || screen[1] > camera->height + camera->y - 0.5)
		return;
	x = (int)screen[0];
	y = (int)screen[1];
	depth = (u16 *)(camera->depth->surface + y * camera->depth->pitch + x * 2);
	if (*depth > (int)(screen[2] * 32.0 * 65536.0))
		return;

	src = color;
	target = camera->canvas;
	src = palette->shade[MAX_SHADE][src];
	pixel = (u16 *)(target->surface + y * target->pitch + x * 2);
	dst = *pixel;
	src &= 0xe79c;
	src >>= 1;
	src = src + (dst & 0xf7de);
	*pixel = src >> 1;
}

CircleSpan g_circleMap[MAX_CIRCLEFRAMES][CIRCLEMAP_SIZE];
Pal16 *g_particle_Pal16, *g_expanim_Pal16, *g_rainbow_Pal16;
