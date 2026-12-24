#include <stdlib.h>
#include <string.h>
#include "anim.h"
#include "fixed.h"
#include "d6alloc.h"
#include "trans.h"

#define MAX_RUN (255)

static int EncodeLine(u8 *out, const u8 *src, u16 width)
{
	u8 run[1024];
	u8 *dest;
	const u8 *p;
	int len;

	p = src;
	dest = out;
	do {
		len = 0;
		while (!*p && p - src < width) {
			if (++len > MAX_RUN) {
				*dest++ = MAX_RUN;
				*dest++ = 0;
				len = 1;
			}
			p++;
		}
		*dest++ = len;

		len = 0;
		while (*p && p - src < width) {
			run[len++] = *p;
			if (len > MAX_RUN) {
				*dest++ = MAX_RUN;
				memcpy(dest, run, MAX_RUN);
				dest += MAX_RUN;
				*dest++ = 0;
				run[0] = *p;
				len = 1;
			}
			p++;
		}
		*dest++ = len;
		memcpy(dest, run, len);
		dest += len;
	} while (p - src < width);

	return dest - out;
}

void Trans_Decode(Trans *f, Bitmap *bitmap)
{
	int left, len, skip, row;
	const u8 *p;
	u8 *out;

	for (row = 0; row < f->height; row++) {
		p = f->surface + f->offsets[row];
		out = bitmap->surface + row * bitmap->size.width;
		left = f->width;
		skip = 1;
		do {
			len = *p++;
			if (len) {
				if (skip) {
					out += len;
					left -= len;
				} else {
					memcpy(out, p, len);
					out += len;
					p += len;
					left -= len;
				}
			}
			skip ^= 1;
		} while (left > 0);
	}
}

Trans *Trans_Encode(Bitmap *bitmap)
{
	Trans *f;
	u8 *out;
	u16 row;

	f = D6calloc(1, sizeof(Trans));
	f->width = bitmap->size.width;
	f->height = bitmap->size.height;
	f->offsets = D6calloc(f->height, sizeof(u32));
	f->surface = D6malloc(f->width * f->height);

	out = f->surface;
	for (row = 0; row < f->height; row++) {
		f->offsets[row] = out - f->surface;
		out += EncodeLine(out, bitmap->surface + row * bitmap->size.width, bitmap->size.width);
	}

	f->size = out - f->surface;
	f->surface = realloc(f->surface, f->size);
	f->palette = bitmap->palette;
	return f;
}

void Trans_Free(Trans *frame)
{
	free(frame->offsets);
	free(frame->surface);
	free(frame);
}

void Anim_Encode(Anim *anim)
{
	int i;
	Trans *f;

	anim->spans = D6malloc(anim->nFrames * sizeof(Trans));
	for (i = 0; i < anim->nFrames; i++) {
		f = Trans_Encode(&anim->bmps[i]);
		anim->spans[i].width = f->width;
		anim->spans[i].height = f->height;
		anim->spans[i].offsets = f->offsets;
		anim->spans[i].surface = f->surface;
		anim->spans[i].size = f->size;
		anim->spans[i].palette = f->palette;
		free(anim->bmps[i].surface);
	}
	anim->bmps = NULL;
}

extern u8 *t_dest, *t_zbuf, *t_surface;
extern u32 *t_offsets;
extern int t_height, t_light, t_srcScale, t_dstScale, t_yScale, t_yPos;
extern int t_twidth, t_clipR, t_clipL, t_rowBytes, t_x, t_zbufVal;
extern void trans8to16(u8 *, const u8 *, u8 *, u8 *);
extern void asm_ScaleAlphaTrans(void), asm_ScaleAlphaTransZBuf(void);

void Trans_Draw(const Trans *f, Canvas *canvas, int x, int y)
{
	int row, skip, top, bottom, left, right;
	u8 *out, *base;
	const u8 *p;

	skip = 0;
	top = y;
	bottom = y + f->height;
	out = canvas->surface + canvas->pitch * y + x * 2;
	if (y < canvas->clip.top) {
		top = canvas->clip.top;
		skip = top - y;
		out += canvas->pitch * skip;
	}
	if (bottom > canvas->clip.bottom - 1)
		bottom = canvas->clip.bottom - 1;

	left = x;
	if (left < canvas->clip.left)
		left = canvas->clip.left;
	right = x + f->width;
	if (right > canvas->clip.right - 1)
		right = canvas->clip.right - 1;
	if (left >= right)
		return;

	gPal16 = f->palette;
	for (row = top; row < bottom; row++) {
		p = f->surface + f->offsets[skip + (row - top)];
		base = canvas->surface + canvas->pitch * row;
		trans8to16(out, p, base + left * 2, base + right * 2);
		out += canvas->pitch;
	}
}

void Trans_DrawScaled(const Trans *f, Canvas *canvas, Canvas *zbuf,
	int x, int y, int width, int height, u8 light, u16 depth)
{
	int top, skip = 0;

	if (x >= canvas->clip.right || y >= canvas->clip.bottom ||
	    x + width <= canvas->clip.left || y + height <= canvas->clip.top)
		return;

	t_height = height;
	if (y < canvas->clip.top) {
		top = canvas->clip.top;
		skip = top - y;
		t_height = height - skip;
	} else
		top = y;
	if (y + height >= canvas->clip.bottom)
		t_height -= y + height - canvas->clip.bottom;

	gPal16 = f->palette;
	t_light = light;
	t_srcScale = fixedDivide(f->width << 16, width << 16);
	t_dstScale = fixedDivide(1 << 16, t_srcScale);
	t_yScale = fixedDivide(f->height << 16, height << 16);
	t_dest = canvas->surface + top * canvas->pitch;
	t_zbuf = zbuf->surface + top * zbuf->pitch;
	t_yPos = skip * t_yScale;
	t_offsets = f->offsets;
	t_surface = f->surface;
	t_twidth = f->width;
	t_clipR = canvas->clip.right;
	t_clipL = canvas->clip.left;
	t_rowBytes = canvas->pitch;
	t_x = x;
	t_zbufVal = depth;
	asm_ScaleAlphaTrans();
}

void Trans_DrawScaledZ(const Trans *f, Canvas *canvas, Canvas *zbuf,
	int x, int y, int width, int height, u8 light, u16 depth)
{
	int top, skip = 0;

	if (x >= canvas->clip.right || y >= canvas->clip.bottom ||
	    x + width <= canvas->clip.left || y + height <= canvas->clip.top)
		return;

	t_height = height;
	if (y < canvas->clip.top) {
		top = canvas->clip.top;
		skip = top - y;
		t_height = height - skip;
	} else
		top = y;
	if (y + height >= canvas->clip.bottom)
		t_height -= y + height - canvas->clip.bottom;

	gPal16 = f->palette;
	t_light = light;
	t_srcScale = fixedDivide(f->width << 16, width << 16);
	t_dstScale = fixedDivide(1 << 16, t_srcScale);
	t_yScale = fixedDivide(f->height << 16, height << 16);
	t_dest = canvas->surface + top * canvas->pitch;
	t_zbuf = zbuf->surface + top * zbuf->pitch;
	t_yPos = skip * t_yScale;
	t_offsets = f->offsets;
	t_surface = f->surface;
	t_twidth = f->width;
	t_clipR = canvas->clip.right;
	t_clipL = canvas->clip.left;
	t_rowBytes = canvas->pitch;
	t_x = x;
	t_zbufVal = depth;
	asm_ScaleAlphaTransZBuf();
}
