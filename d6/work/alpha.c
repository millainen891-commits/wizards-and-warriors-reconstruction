#include <stdio.h>
#include <stdlib.h>
#include "camera.h"
#include "card.h"
#include "canvas.h"
#include "rect.h"
#include "mathlib.h"
#include "ppdrawl.h"
#include "d6types.h"
#include "monster.h"
#include "fixed.h"
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "efx.h"
#include "globals.h"
#include "winmain.h"
#include "rgb16.h"
#include "alpha.h"

u8 aDivTable32[32][32], aDivTable64[32][64];
extern int asm_dXDst, asm_xStep, asm_xNum, asm_xE, asm_width;
extern u16 asm_invZ;
extern void asm_ScaleAlphaLine(u8 *, u8 *, u16 *, u8 *);
void drawAlpha(Alpha *, Camera *, int, int, int, int, float);

void Alpha_Init(void)
{
	int row, col;

	for (row = 0; row < 32; row++)
		for (col = 0; col < 32; col++)
			aDivTable32[row][col] = (row + 1) * col / 32;
	for (row = 0; row < 32; row++)
		for (col = 0; col < 64; col++)
			aDivTable64[row][col] = ((col / 2) * (row + 1) / 32) * 2;
}

Alpha *Alpha_Load(const char *name)
{
	FILE *file = fopen(name, "rb");
	u32 tag, version;
	Alpha *alpha;
	u16 *pixel;

	if (!file) {
		sprintf(zStr, "Unable to load %s", name);
		D6Err(zStr);
		return NULL;
	}
	fread(&tag, 4, 1, file);
	fread(&version, 4, 1, file);
	if (tag != IDALPHA || version != 1) {
		sprintf(zStr, "Invalid .alf file (%s)", name);
		D6Err(zStr);
		return NULL;
	}
	alpha = D6calloc(sizeof(*alpha), 1);
	g_EFXRAM += sizeof(*alpha);
	fread(&alpha->width, 4, 1, file);
	fread(&alpha->height, 4, 1, file);
	alpha->color = D6malloc(alpha->width * alpha->height * sizeof(u16));
	g_EFXRAM += alpha->width * alpha->height * sizeof(u16);
	alpha->alpha = D6malloc(alpha->width * alpha->height);
	g_EFXRAM += alpha->width * alpha->height;
	fread(alpha->alpha, alpha->width, alpha->height, file);
	fread(alpha->color, alpha->width * sizeof(u16), alpha->height, file);
	if (g_CardFlag)
		Card_InitAlphaTex(alpha);
	if (gRGBBitsType != RGB_565)
		for (pixel = alpha->color; pixel < alpha->color + alpha->width * alpha->height; pixel++)
			*pixel = (*pixel & BLUE565_MASK) | ((*pixel & 0xffc0) >> 1);
	fclose(file);
	return alpha;
}

void Alpha_Free(Alpha *alpha)
{
	if (g_CardFlag)
		Card_FreeAlphaTex(alpha);
	if (alpha->color)
		free(alpha->color);
	if (alpha->alpha)
		free(alpha->alpha);
	free(alpha);
}

void Alpha_DrawSpriteFixedSize(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height)
{
	PPAlphaData *sprite = D6malloc(sizeof(*sprite));

	sprite->alpha = alpha;
	sprite->camera = camera;
	sprite->width = width;
	sprite->height = height;
	AddToPPDrawList(sprite, PPDRAW_ALPHA, pos, PPDRAWF_FIXEDSIZE);
}

void Alpha_DisplaySpriteFixedSize(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height)
{
	float top, left, bottom, right;
	vec2_t delta, center;
	vec3_t extent;

	Camera_ProjectVert(camera, pos, center);
	extent[0] = width * 0.5f;
	extent[1] = -height * 0.5f;
	extent[2] = 1600.0f;
	Camera_ProjectVert(camera, extent, delta);
	delta[0] -= camera->center[0];
	delta[1] -= camera->center[1];
	right = center[0] + delta[0];
	bottom = center[1] + delta[1];
	left = center[0] - delta[0];
	top = center[1] - delta[1];
	if (g_CardFlag)
		Card_DrawAlphaTex(alpha, camera, (int)left, (int)top, (int)right, (int)bottom, pos[2]);
	else
		drawAlpha(alpha, camera, (int)left, (int)top, (int)right, (int)bottom, pos[2]);
}

void Alpha_DrawSprite(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height)
{
	PPAlphaData *sprite = malloc(sizeof(*sprite));

	sprite->alpha = alpha;
	sprite->camera = camera;
	sprite->width = width;
	sprite->height = height;
	AddToPPDrawList(sprite, PPDRAW_ALPHA, pos, 0);
}

void Alpha_DisplaySprite(Alpha *alpha, Camera *camera, const vec3_t pos, float width, float height)
{
	float top, left, bottom, right;
	vec2_t delta, center;
	vec3_t extent;

	if (pos[2] < 256.0f)
		return;
	Camera_ProjectVert(camera, pos, center);
	extent[0] = width * 0.5f;
	extent[1] = -height * 0.5f;
	extent[2] = pos[2];
	Camera_ProjectVert(camera, extent, delta);
	delta[0] -= camera->center[0];
	delta[1] -= camera->center[1];
	right = center[0] + delta[0];
	bottom = center[1] + delta[1];
	left = center[0] - delta[0];
	top = center[1] - delta[1];
	if (g_CardFlag)
		Card_DrawAlphaTex(alpha, camera, (int)left, (int)top, (int)right, (int)bottom, pos[2]);
	else
		drawAlpha(alpha, camera, (int)left, (int)top, (int)right, (int)bottom, pos[2]);
}

void drawAlpha(Alpha *alpha, Camera *camera, int x0, int y0, int x1, int y1, float z)
{
	u16 *srcColor;
	int remainder, inverseZ, error, y, clipped, rowStep, srcX, srcY;
	int srcWidth, srcHeight, dstHeight;
	u8 *dst, *zbuf, *srcAlpha;

	srcX = 0;
	srcY = 0;
	error = 0;
	if (x0 >= camera->canvas->clip.right || x1 < camera->canvas->clip.left ||
	    y0 >= camera->canvas->clip.bottom || y1 < camera->canvas->clip.top)
		return;
	inverseZ = fixedDivide(65536, (int)(z * 65536.0) >> 5);
	asm_invZ = inverseZ;
	dstHeight = y1 - y0;
	srcHeight = alpha->height;
	if (!dstHeight)
		return;
	rowStep = alpha->width * (srcHeight / dstHeight);
	remainder = srcHeight % dstHeight;
	srcWidth = alpha->width;
	asm_dXDst = x1 - x0;
	if (!asm_dXDst)
		return;
	asm_xStep = srcWidth / asm_dXDst;
	asm_xNum = srcWidth % asm_dXDst;
	if (y0 < camera->canvas->clip.top) {
		clipped = (camera->canvas->clip.top - y0) * srcHeight;
		srcY = clipped / dstHeight;
		error = clipped % dstHeight;
		y0 = camera->canvas->clip.top;
	}
	if (x0 < camera->canvas->clip.left) {
		clipped = srcWidth * (camera->canvas->clip.left - x0);
		srcX += clipped / asm_dXDst;
		asm_xE = clipped % asm_dXDst;
		x0 = camera->canvas->clip.left;
	}
	if (y1 >= camera->canvas->clip.bottom)
		y1 = camera->canvas->clip.bottom - 1;
	if (x1 >= camera->canvas->clip.right)
		x1 = camera->canvas->clip.right - 1;
	if (y0 >= y1 || x0 >= x1)
		return;
	dst = camera->canvas->surface + y0 * camera->canvas->pitch + x0 * 2;
	zbuf = camera->depth->surface + y0 * camera->canvas->pitch + x0 * 2;
	srcColor = alpha->color + srcY * alpha->width + srcX;
	srcAlpha = alpha->alpha + srcY * alpha->width + srcX;
	asm_width = x1 - x0;
	for (y = y0; y < y1; y++) {
		asm_ScaleAlphaLine(dst, zbuf, srcColor, srcAlpha);
		error += remainder;
		srcColor += rowStep;
		srcAlpha += rowStep;
		if (error > dstHeight) {
			srcColor += alpha->width;
			srcAlpha += alpha->width;
			error -= dstHeight;
		}
		dst += camera->canvas->pitch;
		zbuf += camera->depth->pitch;
	}
}
