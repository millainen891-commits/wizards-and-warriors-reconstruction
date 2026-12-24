#include "pal16.h"
#include "d6alloc.h"
#include "globals.h"
#include "palette.h"
#include "rgb16.h"

void RGB16_ConvertRBGBits(u16 *pal, int format)
{
	int i;
	int red, green, blue;
	int red_bits, green_bits, blue_bits;

	red_bits = format % 1000 / 100;
	green_bits = format % 100 / 10;
	blue_bits = format % 10;
	if (red_bits == 5 && green_bits == 6 && blue_bits == 5)
		return;
	for (i = 0; i < NUM_COLORS; i++) {
		red = (pal[i] >> 11) & 31;
		green = (pal[i] >> 5) & 63;
		blue = pal[i] & 31;
		if (blue_bits > 5)
			blue <<= blue_bits - 5;
		else if (blue_bits < 5)
			blue >>= 5 - blue_bits;
		if (green_bits > 6)
			green <<= green_bits - 6;
		else if (green_bits < 6)
			green >>= 6 - green_bits;
		if (red_bits > 5)
			red <<= red_bits - 5;
		else if (red_bits < 5)
			red >>= 5 - red_bits;
		pal[i] = red << (blue_bits + green_bits) | (u16)(green << blue_bits | blue);
	}
}

u16 *RGB16_Calculate(const RGB *colors)
{
	u16 *pal;
	int i, r, g, b, rAdjust, gAdjust, bAdjust;
	RGB color;

	pal = D6malloc(NUM_COLORS * sizeof(*pal));
	for (i = 0; i < NUM_COLORS; i++) {
		color.r = colors[i].r;
		color.g = colors[i].g;
		color.b = colors[i].b;
		r = color.r;
		rAdjust = r * g_GammaVal / 128;
		if (rAdjust > g_GammaVal)
			rAdjust = g_GammaVal;
		r += rAdjust;
		if (r < 0)
			r = 0;
		if (r > 255)
			r = 255;
		color.r = r;
		g = color.g;
		gAdjust = g * g_GammaVal / 128;
		if (gAdjust > g_GammaVal)
			gAdjust = g_GammaVal;
		g += gAdjust;
		if (g < 0)
			g = 0;
		if (g > 255)
			g = 255;
		color.g = g;
		b = color.b;
		bAdjust = b * g_GammaVal / 128;
		if (bAdjust > g_GammaVal)
			bAdjust = g_GammaVal;
		b += bAdjust;
		if (b < 0)
			b = 0;
		if (b > 255)
			b = 255;
		color.b = b;
		pal[i] = (color.b >> 3) | ((color.g >> 2) << 5) | ((color.r >> 3) << 11);
		if (i == 0)
			pal[i] = 0;
		else if (pal[i] == 0)
			pal[i] = 1;
	}
	if (gRGBBitsType != RGB_565)
		RGB16_ConvertRBGBits(pal, gRGBBitsType);
	return pal;
}

u16 *MakeRGB16FromBMP(const char *name)
{
	Palette *pal = Palette_LoadFromBMP(name);
	u16 *result = RGB16_Calculate(pal->colors);

	Palette_Free(pal);
	return result;
}
