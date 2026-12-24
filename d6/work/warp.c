#include "warp.h"
#include <math.h>
#include "texture.h"
#include "trig.h"
#include "cardctrl.h"

#define WARP_FRAMES (64)

i16 g_warptable[WARP_FRAMES][WARPTEX_SIZE];
int g_watercycle;
TexWad *g_waterwad;
u8 g_watersurf[WARPTEX_SIZE * WARPTEX_SIZE + 1];
u8 g_lavasurf[WARPTEX_SIZE * WARPTEX_SIZE + 1];

static float wcycleaccum;
static float wcyclefrate;

void Build128WarpTable(void)
{
	int j, angle, i, start;

	start = 0;
	for (i = 0; i < WARP_FRAMES; i++, start += 16) {
		for (j = 0, angle = start; j < WARPTEX_SIZE; j++, angle += 8)
			g_warptable[i][j] = gSin[angle & ANGLE_MASK] * 8.0;
	}
	wcycleaccum = 0;
	wcyclefrate = 0.0625;
}

void Warp128(const u8 *src, u8 *dst, int frame)
{
	int sy, sx, y, x;
	i16 shift;
	i16 *table;

	table = g_warptable[frame % WARP_FRAMES];
	for (y = 0; y < WARPTEX_SIZE; y++) {
		shift = table[y];
		for (x = 0; x < WARPTEX_SIZE; x += 4) {
			sx = x + shift;
			sy = y + table[x];
			*dst++ = src[(sy & 127) * WARPTEX_SIZE + (sx++ & 127)];
			sy = y + table[x + 1];
			*dst++ = src[(sy & 127) * WARPTEX_SIZE + (sx++ & 127)];
			sy = y + table[x + 2];
			*dst++ = src[(sy & 127) * WARPTEX_SIZE + (sx++ & 127)];
			sy = y + table[x + 3];
			*dst++ = src[(sy & 127) * WARPTEX_SIZE + (sx & 127)];
		}
	}
}

void warp_advance(float elapsed)
{
	float frames;
	int count;

	frames = elapsed / wcyclefrate;
	wcycleaccum += frames;
	frames = floor(wcycleaccum);
	count = frames;
	if (count) {
		g_watercycle += count;
		g_watercycle %= WARP_FRAMES;
		wcycleaccum -= frames;
		if (g_waterwad->texture_count >= SYSWAT_WATER + 1) {
			Warp128(g_waterwad->textures[SYSWAT_WATER]->mips[0], g_watersurf, g_watercycle);
			if (g_CardFlag)
				Card_UpdateLiquid(g_watersurf, g_waterwad->palettes[g_waterwad->textures[SYSWAT_WATER]->palette], SYSWAT_WATER);
		}
		if (g_waterwad->texture_count >= SYSWAT_LAVA + 1) {
			Warp128(g_waterwad->textures[SYSWAT_LAVA]->mips[0], g_lavasurf, g_watercycle);
			if (g_CardFlag)
				Card_UpdateLiquid(g_lavasurf, g_waterwad->palettes[g_waterwad->textures[SYSWAT_LAVA]->palette], SYSWAT_LAVA);
		}
	}
}

void warp_start(void)
{
	g_watercycle %= WARP_FRAMES;
	if (g_waterwad->texture_count >= SYSWAT_WATER + 1) {
		Warp128(g_waterwad->textures[SYSWAT_WATER]->mips[0], g_watersurf, g_watercycle);
		if (g_CardFlag)
			Card_UpdateLiquid(g_watersurf, g_waterwad->palettes[g_waterwad->textures[SYSWAT_WATER]->palette], SYSWAT_WATER);
	}
	if (g_waterwad->texture_count >= SYSWAT_LAVA + 1) {
		Warp128(g_waterwad->textures[SYSWAT_LAVA]->mips[0], g_lavasurf, g_watercycle);
		if (g_CardFlag)
			Card_UpdateLiquid(g_lavasurf, g_waterwad->palettes[g_waterwad->textures[SYSWAT_LAVA]->palette], SYSWAT_LAVA);
	}
}
