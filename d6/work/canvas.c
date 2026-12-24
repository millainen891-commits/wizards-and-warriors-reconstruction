#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "atmos.h"
#include "d6alloc.h"
#include "globals.h"
#include "trig.h"
#include "rgb16.h"
#include "canvas.h"



void CopyBlock(unsigned char *, const unsigned char *, int, int, int, int);
void backDouble(const unsigned short *, unsigned short *, int);


Canvas *Canvas_Create(Size size)
{
	Canvas *This = D6calloc(1, sizeof(*This));

	assert(This != NULL);
	This->size = size;
	This->surface = D6malloc(size.width * size.height);
	This->clip.top = This->clip.left = 0;
	This->clip.bottom = size.height;
	This->clip.right = size.width;
	This->pitch = size.width;
	return This;
}





Canvas *Canvas_Create16(Size size)
{
	Canvas *This = D6calloc(1, sizeof(*This));


	assert(This != NULL);
	This->size = size;
	This->surface = D6malloc(2 * size.width * size.height);
	This->clip.top = This->clip.left = 0;
	This->clip.right = size.width;
	This->clip.bottom = size.height;
	This->pitch = 2 * size.width;
	return This;
}







void Canvas_Free(Canvas *This)
{
	assert(This != NULL);
	if (This->surface)
		free(This->surface);
	free(This);
}

void Canvas_Clear(Canvas *This)
{
	if (This->surface)
		memset(This->surface, 0, This->size.height * This->pitch);
}

void Canvas_ClearArea(Canvas *This, const Rect *rect)
{
	unsigned char *row = This->surface + rect->top * This->pitch + rect->left;
	int i;

	for (i = 0; i < rect->bottom - rect->top; i++) {
		memset(row, 0, 2 * (rect->right - rect->left));
		row += This->pitch;
	}
}

void Canvas_SetPos(Canvas *This, Point pos)
{
	This->pos = pos;
}

void Canvas_Pixel(Canvas *This, int x, int y, unsigned short color)
{
	if (x >= This->clip.left && x < This->clip.right &&
	    y >= This->clip.top && y < This->clip.bottom)
		((unsigned short *)(This->surface + This->pitch * y))[x] = color;
}

void Canvas_Blt(Canvas *src, Canvas *dst, Point origin, Size size, Point pos)
{
	int width, height;
	Point first, last;
	Point dest, end;

	if (pos.x > dst->size.width || pos.y > dst->size.height ||
	    pos.x + src->size.width < 0 || pos.y + src->size.height < 0)
		return;

	dest.y = pos.y;
	first.y = origin.y;
	if (dest.y < 0) {
		first.y -= pos.y;
		dest.y = 0;
	}
	end.y = pos.y + size.height;
	last.y = origin.y + size.height;
	if (end.y > dst->size.height)
		last.y -= end.y - dst->size.height;

	dest.x = pos.x;
	first.x = origin.x;
	if (dest.x < 0) {
		first.x -= pos.x;
		dest.x = 0;
	}
	end.x = pos.x + size.width;
	last.x = origin.x + size.width;
	if (end.x > dst->size.width)
		last.x -= end.x - dst->size.width;

	width = last.x - first.x;
	height = last.y - first.y;
	CopyBlock(dst->surface + dest.y * dst->size.width + dest.x,
	    src->surface + first.y * src->size.width + first.x, width, height,
	    dst->pitch - width, src->pitch - width);
}

void SwapPoints(Point *a, Point *b)
{
	Point temp = *a;

	*a = *b;
	*b = temp;
}

static unsigned char OutCode(Canvas *canvas, Point pos)
{
	unsigned char code = 0;

	if (pos.y < canvas->clip.top)
		code |= 8;
	else if (pos.y >= canvas->clip.bottom)
		code |= 4;
	if (pos.x >= canvas->clip.right)
		code |= 2;
	if (pos.x < canvas->clip.left)
		code |= 1;
	return code;
}

static unsigned char ClipLine(Canvas *canvas, Point *a, Point *b)
{
	unsigned char ac, bc, side;
	float x, y;

	ac = OutCode(canvas, *a);
	bc = OutCode(canvas, *b);
	for (;;) {
		if (!ac && !bc)
			return 1;
		if (ac & bc)
			return 0;
		if (ac)
			side = ac;
		else
			side = bc;
		if (side & 4) {
			x = a->x + (canvas->clip.bottom - a->y) * (b->x - a->x) / (b->y - a->y);
			y = canvas->clip.bottom - 1;
		} else if (side & 8) {
			x = a->x + (canvas->clip.top - a->y) * (b->x - a->x) / (b->y - a->y);
			y = canvas->clip.top;
		} else if (side & 2) {
			y = a->y + (b->y - a->y) * (canvas->clip.right - a->x) / (b->x - a->x);
			x = canvas->clip.right - 1;
		} else if (side & 1) {
			y = a->y + (b->y - a->y) * (canvas->clip.left - a->x) / (b->x - a->x);
			x = canvas->clip.left;
		}
		if (side == ac) {
			a->x = x;
			a->y = y;
			ac = OutCode(canvas, *a);
		} else {
			b->x = x;
			b->y = y;
			bc = OutCode(canvas, *b);
		}
	}
}

void Canvas_LineTransluc555(Canvas *This, Point start, Point end, int rgb)
{
	int error, dy, diagonal, straight, xStep, yStep, x, y, dx;
	unsigned char *pixel;
	unsigned short color = rgb;

	if (abs(end.x - start.x) < abs(end.y - start.y)) {
		if (start.y > end.y)
			SwapPoints(&start, &end);
		if (!ClipLine(This, &start, &end))
			return;
		if (end.x > start.x)
			xStep = 2;
		else
			xStep = -2;
		dy = end.y - start.y;
		dx = abs(end.x - start.x);
		error = 2 * dx - dy;
		diagonal = 2 * (dx - dy);
		straight = 2 * dx;
		x = start.x;
		y = start.y;
		pixel = This->surface + y * This->pitch + x * 2;
		*(unsigned short *)pixel = ((color & HALF555_MASK) >> 1) +
		    ((*(unsigned short *)pixel & HALF555_MASK) >> 1);
		for (y = start.y + 1; y < end.y; y++) {
			if (error >= 0) {
				pixel += xStep;
				error += diagonal;
			} else {
				error += straight;
			}
			*(unsigned short *)pixel = ((color & HALF555_MASK) >> 1) +
			    ((*(unsigned short *)pixel & HALF555_MASK) >> 1);
			pixel += This->pitch;
		}
	} else {
		if (start.x > end.x)
			SwapPoints(&start, &end);
		if (!ClipLine(This, &start, &end))
			return;
		if (end.y > start.y)
			yStep = This->pitch;
		else
			yStep = -This->pitch;
		dx = end.x - start.x;
		dy = abs(end.y - start.y);
		error = 2 * dy - dx;
		diagonal = 2 * (dy - dx);
		straight = 2 * dy;
		x = start.x;
		y = start.y;
		pixel = This->surface + y * This->pitch + x * 2;
		*(unsigned short *)pixel = ((color & HALF555_MASK) >> 1) +
		    ((*(unsigned short *)pixel & HALF555_MASK) >> 1);
		for (x = start.x + 1; x < end.x; x++) {
			if (error >= 0) {
				pixel += yStep;
				error += diagonal;
			} else {
				error += straight;
			}
			*(unsigned short *)pixel = ((color & HALF555_MASK) >> 1) +
			    ((*(unsigned short *)pixel & HALF555_MASK) >> 1);
			pixel += 2;
		}
	}
}

void Canvas_LineTranslucent(Canvas *This, Point start, Point end, int rgb)
{
	unsigned short color = rgb;
	int dx, error, straight, xStep, yStep, dy, x, y, diagonal;
	unsigned char *pixel;

	if (gTLSwitch) {
		Canvas_LineTransluc555(This, start, end, color);
		return;
	}
	if (abs(end.x - start.x) < abs(end.y - start.y)) {
		if (start.y > end.y)
			SwapPoints(&start, &end);
		if (!ClipLine(This, &start, &end))
			return;
		if (end.x > start.x)
			xStep = 2;
		else
			xStep = -2;
		dy = end.y - start.y;
		dx = abs(end.x - start.x);
		error = 2 * dx - dy;
		diagonal = 2 * (dx - dy);
		straight = 2 * dx;
		x = start.x;
		y = start.y;
		pixel = This->surface + y * This->pitch + x * 2;
		*(unsigned short *)pixel = ((color & HALF565_MASK) >> 1) +
		    ((*(unsigned short *)pixel & HALF565_MASK) >> 1);
		for (y = start.y + 1; y < end.y; y++) {
			if (error >= 0) {
				pixel += xStep;
				error += diagonal;
			} else {
				error += straight;
			}
			*(unsigned short *)pixel = ((color & HALF565_MASK) >> 1) +
			    ((*(unsigned short *)pixel & HALF565_MASK) >> 1);
			pixel += This->pitch;
		}
	} else {
		if (start.x > end.x)
			SwapPoints(&start, &end);
		if (!ClipLine(This, &start, &end))
			return;
		if (end.y > start.y)
			yStep = This->pitch;
		else
			yStep = -This->pitch;
		dx = end.x - start.x;
		dy = abs(end.y - start.y);
		error = 2 * dy - dx;
		diagonal = 2 * (dy - dx);
		straight = 2 * dy;
		x = start.x;
		y = start.y;
		pixel = This->surface + y * This->pitch + x * 2;
		*(unsigned short *)pixel = ((color & HALF565_MASK) >> 1) +
		    ((*(unsigned short *)pixel & HALF565_MASK) >> 1);
		for (x = start.x + 1; x < end.x; x++) {
			if (error >= 0) {
				pixel += yStep;
				error += diagonal;
			} else {
				error += straight;
			}
			*(unsigned short *)pixel = ((color & HALF565_MASK) >> 1) +
			    ((*(unsigned short *)pixel & HALF565_MASK) >> 1);
			pixel += 2;
		}
	}
}

void Canvas_Line(Canvas *This, Point start, Point end, int rgb)
{
	unsigned char *pixel;
	unsigned short color = rgb;
	int dy, straight, x, y, diagonal, dx, xStep, yStep, error;

	if (abs(end.x - start.x) < abs(end.y - start.y)) {
		if (start.y > end.y)
			SwapPoints(&start, &end);
		if (!ClipLine(This, &start, &end))
			return;
		if (end.x > start.x)
			xStep = 2;
		else
			xStep = -2;
		dy = end.y - start.y;
		dx = abs(end.x - start.x);
		error = 2 * dx - dy;
		diagonal = 2 * (dx - dy);
		straight = 2 * dx;
		x = start.x;
		y = start.y;
		pixel = This->surface + y * This->pitch + x * 2;
		*(unsigned short *)pixel = color;
		for (y = start.y + 1; y < end.y; y++) {
			if (error >= 0) {
				pixel += xStep;
				error += diagonal;
			} else {
				error += straight;
			}
			*(unsigned short *)pixel = color;
			pixel += This->pitch;
		}
	} else {
		if (start.x > end.x)
			SwapPoints(&start, &end);
		if (!ClipLine(This, &start, &end))
			return;
		if (end.y > start.y)
			yStep = This->pitch;
		else
			yStep = -This->pitch;
		dx = end.x - start.x;
		dy = abs(end.y - start.y);
		error = 2 * dy - dx;
		diagonal = 2 * (dy - dx);
		straight = 2 * dy;
		x = start.x;
		y = start.y;
		pixel = This->surface + y * This->pitch + x * 2;
		*(unsigned short *)pixel = color;
		for (x = start.x + 1; x < end.x; x++) {
			if (error >= 0) {
				pixel += yStep;
				error += diagonal;
			} else {
				error += straight;
			}
			*(unsigned short *)pixel = color;
			pixel += 2;
		}
	}
}

void Canvas_DoubleSize(Canvas *This, int x, int y, int width, int height)
{
	unsigned short *dest, *source;
	int i;

	width *= 2;
	height *= 2;
	dest = (unsigned short *)(This->surface + (y + height - 1) * This->pitch) + x + width - 1;
	source = (unsigned short *)(This->surface + (y + (height >> 1) - 1) * This->pitch + x * 2 + width) - 1;
	for (i = 0; i < height; i += 2) {
		backDouble(source, dest, width >> 1);
		dest -= This->pitch >> 1;
		backDouble(source, dest, width >> 1);
		dest -= This->pitch >> 1;
		source -= This->pitch >> 1;
	}
}

void Canvas_DoubleSizeWater(Canvas *This, int x, int y, int width, int height)
{
	unsigned short *dest, *source;
	int phase, shift;

	width *= 2;
	height *= 2;
	dest = (unsigned short *)(This->surface + (y + height - 1) * This->pitch) + x + width - 1;
	source = (unsigned short *)(This->surface + (y + (height >> 1) - 1) * This->pitch + x * 2 + width) - 1;
	for (phase = 0; phase < height; phase += 2) {
		shift = gSin[(gWaterPhase + phase * 8) & ANGLE_MASK] * 4.0f * 0.5f;
		if (shift < 0)
			backDouble(source, dest + 2 * shift, (width >> 1) - shift);
		else
			backDouble(source - shift, dest, (width >> 1) - shift);
		dest -= This->pitch >> 1;
		if (shift < 0)
			backDouble(source, dest + 2 * shift, (width >> 1) - shift);
		else
			backDouble(source - shift, dest, (width >> 1) - shift);
		dest -= This->pitch >> 1;
		source -= This->pitch >> 1;
	}
}

void Canvas_Water(Canvas *This, int x, int y, int width, int height)
{
	unsigned short *row = (unsigned short *)This->surface +
	    y * (This->pitch >> 1) + x;
	int phase, shift, i;
	unsigned short fill, *edge;

	for (phase = 0; phase < height; phase++) {
		shift = gSin[(gWaterPhase + phase * 8) & ANGLE_MASK] * 4.0f;
		if (shift < 0) {
			memmove(row, row - shift, width * 2 - shift * 2);
			edge = row + width;
			edge += shift;
			fill = *(edge - 1);
			for (i = 0; i < -shift; i++)
				edge[i] = fill;
		} else if (shift > 0) {
			memmove(row + shift, row, width * 2 - shift * 2);
			edge = row;
			fill = *edge;
			for (i = 0; i < shift; i++)
				*edge++ = fill;
		}
		row += This->pitch >> 1;
	}
}
