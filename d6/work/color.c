#include "globals.h"
#include "rgb16.h"
#include "color.h"

u16 Color__888to555(u32 color)
{
	return ((color & 0xf80000) >> 9) | ((color & 0xf800) >> 6) |
	    ((color & 0xf8) >> 3);
}

u16 Color__888to565(u32 color)
{
	return ((color & 0xf80000) >> 8) | ((color & 0xfc00) >> 5) |
	    ((color & 0xf8) >> 3);
}

u32 Color__555to888(u32 color)
{
	return ((color & RED555_MASK) << 9) | ((color & GREEN555_MASK) << 6) |
	    ((color & BLUE555_MASK) << 3);
}

u32 Color__565to888(u32 color)
{
	return ((color & RED565_MASK) << 8) | ((color & GREEN565_MASK) << 5) |
	    ((color & BLUE565_MASK) << 3);
}

u16 Color__555to565(u16 color)
{
	return ((color & ~BLUE555_MASK) << 1) | (color & BLUE555_MASK);
}

u16 Color__565to555(u32 color)
{
	return ((color & 0xffc0) >> 1) | (color & BLUE565_MASK);
}

u16 Color__24to16(u32 color)
{
	if (gRGBBitsType == RGB_565)
		return Color__888to565(color);
	return Color__888to555(color);
}

u32 Color__16to24(u32 color)
{
	if (gRGBBitsType == RGB_565)
		return Color__565to888(color);
	return Color__555to888(color);
}

u32 Color__Midpoint24(u32 first, u32 last, float fraction)
{
	vec3_t start, end, mid;
	u32 result;
	u8 *src = (u8 *)&first;
	u8 *dst = (u8 *)&last;
	u8 *color = (u8 *)&result;

	start[0] = src[0];
	start[1] = src[1];
	start[2] = src[2];
	end[0] = dst[0];
	end[1] = dst[1];
	end[2] = dst[2];

	mid[0] = start[0] + (end[0] - start[0]) * fraction;
	color[0] = (u8)mid[0];
	mid[1] = start[1] + (end[1] - start[1]) * fraction;
	color[1] = (u8)mid[1];
	mid[2] = start[2] + (end[2] - start[2]) * fraction;
	color[2] = (u8)mid[2];
	color[3] = 0;
	return result;
}

void Color__Gradient16(u32 first, u32 last, u16 *colors, int count)
{
	int b = first & 255;
	int g = (first >> 8) & 255;
	int r = (first >> 16) & 255;
	int g1 = (last >> 8) & 255;
	int b1 = last & 255;
	int r1 = (last >> 16) & 255;
	int db = (b1 - b) * (0x1000000 / count);
	int dg = (g1 - g) * (0x1000000 / count);
	int dr = (r1 - r) * (0x1000000 / count);
	int blue, green, red, i, color;

	blue = b << 24;
	green = g << 24;
	red = r << 24;
	colors[0] = Color__24to16(first);

	i = 1;
	while (i < count - 1) {
		blue += db;
		green += dg;
		red += dr;
		color = ((blue >> 24) & 0xff) | ((green >> 16) & 0xff00) | ((red >> 8) & 0xff0000);
		colors[i++] = Color__24to16(color);
	}
	colors[count - 1] = Color__24to16(last);
}
