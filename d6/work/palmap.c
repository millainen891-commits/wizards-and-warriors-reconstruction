#include <stdlib.h>
#include <string.h>
#include "model.h"
#include "palmap.h"

int *cubeArray;
RGB *colArray;

static RGB commonPal[256];

float Minimum(float a, float b, float c)
{
	if (a < b && a < c)
		return a;
	if (b < c)
		return b;
	return c;
}

float Maximum(float a, float b, float c)
{
	if (a > b && a > c)
		return a;
	if (b > c)
		return b;
	return c;
}

void HSV_to_RGB(HSV *in, RGB *out)
{
	float r, g, b, h, f, v, p, s, t, sector, q;

	h = in->h;
	s = in->s;
	v = in->v;

	if (s == 0.0f) {
		if (h == -1.0f) {
			r = v;
			b = v;
			g = v;
		}
	} else {
		if (h == 360.0f)
			h = 0.0f;
		h /= 60.0f;
		sector = (int)h;
		f = h - sector;
		p = v * (1.0f - s);
		q = v * (1.0f - s * f);
		t = v * (1.0f - s * (1.0f - f));
		if (sector == 0.0f) {
			r = v; g = t; b = p;
		} else if (sector == 1.0f) {
			r = q; g = v; b = p;
		} else if (sector == 2.0f) {
			r = p; g = v; b = t;
		} else if (sector == 3.0f) {
			r = p; g = q; b = v;
		} else if (sector == 4.0f) {
			r = t; g = p; b = v;
		} else if (sector == 5.0f) {
			r = v; g = p; b = q;
		}
	}
	out->r = (u8)(r * 255.0f);
	out->g = (u8)(g * 255.0f);
	out->b = (u8)(b * 255.0f);
}

void RGB_to_HSV(RGB *in, HSV *out)
{
	float maximum, minimum, d;
	float r, g, b;

	r = in->r / 255.0f;
	g = in->g / 255.0f;
	b = in->b / 255.0f;
	maximum = Maximum(r, b, g);
	minimum = Minimum(r, b, g);

	out->v = maximum;
	if (maximum != 0.0f)
		out->s = (maximum - minimum) / maximum;
	else
		out->s = 0.0f;
	if (out->s == 0.0f) {
		out->h = -1.0f;
		return;
	}

	d = maximum - minimum;
	if (r == maximum)
		out->h = (g - b) / d;
	else if (g == maximum)
		out->h = 2.0f + (b - r) / d;
	else if (b == maximum)
		out->h = 4.0f + (r - g) / d;
	out->h *= 60.0f;
	if (out->h < 0.0f)
		out->h += 360.0f;
}

void RGBPal_to_HSVPal(RGB *in, HSV *out)
{
	int i;

	for (i = 0; i < NUM_COLORS; i++)
		RGB_to_HSV(&in[i], &out[i]);
}

void HSVPal_to_RGBPal(HSV *in, RGB *out)
{
	int i;

	for (i = 0; i < NUM_COLORS; i++)
		HSV_to_RGB(&in[i], &out[i]);
}

int find_closest_match(RGB *palette, RGB color)
{
	int index = 0;
	int r, d, g;
	int best = 10000;
	int b, i;

	for (i = 0; i < NUM_COLORS; i++) {
		r = palette[i].r - color.r;
		b = palette[i].b - color.b;
		g = palette[i].g - color.g;
		if (r < 0)
			r = -r;
		if (b < 0)
			b = -b;
		if (g < 0)
			g = -g;
		d = r + b + g;
		if (d < best) {
			index = i;
			best = d;
		}
	}
	return index;
}

int exist_in_palette_delta(RGB *palette, RGB color, int threshold)
{
	int i, g, r, b, index = -1;

	if (!palette)
		return index;
	for (i = 0; i < NUM_COLORS; i++) {
		r = palette[i].r - color.r;
		b = palette[i].b - color.b;
		g = palette[i].g - color.g;
		if (r < 0)
			r = -r;
		if (b < 0)
			b = -b;
		if (g < 0)
			g = -g;
		if (r + b + g < threshold) {
			index = i;
			break;
		}
	}
	return index;
}

int CubeMin(int cube, int count, int channel)
{
	int i, value = 257;

	for (i = 0; i < count; i++) {
		if (cubeArray[i] == cube) {
			if (channel == 0) {
				if (colArray[i].r < value)
					value = colArray[i].r;
			} else if (channel == 1) {
				if (colArray[i].g < value)
					value = colArray[i].g;
			} else if (colArray[i].b < value)
				value = colArray[i].b;
		}
	}
	return value;
}

int CubeMax(int cube, int count, int channel)
{
	int i, value = 0;

	for (i = 0; i < count; i++) {
		if (cubeArray[i] == cube) {
			if (channel == 0) {
				if (colArray[i].r > value)
					value = colArray[i].r;
			} else if (channel == 1) {
				if (colArray[i].g > value)
					value = colArray[i].g;
			} else if (colArray[i].b > value)
				value = colArray[i].b;
		}
	}
	return value;
}

void Palmap_Reduce(RGB *colors, int palettes, Model *model)
{
	int maximum, minimum, middle;
	int rMax[256], gMax[256], bMax[256], rMin[256], gMin[256], bMin[256];
	int active;
	int i, j, k, n;
	int split, axis;

	active = 1;
	split = 0;
	axis = 0;
	colArray = colors;
	cubeArray = calloc(palettes * NUM_COLORS, sizeof(*cubeArray));
	do {
		maximum = -1;
		minimum = 267;
		for (i = 0; i < NUM_COLORS; i++) {
			rMax[i] = -1;
			gMax[i] = -1;
			bMax[i] = -1;
			rMin[i] = 257;
			gMin[i] = 257;
			bMin[i] = 257;
		}
		k = 0;
		for (j = 0; j < palettes; j++) {
			for (n = 0; n < NUM_COLORS; n++) {
				if (colArray[k].r > rMax[cubeArray[k]])
					rMax[cubeArray[k]] = colArray[k].r;
				if (colArray[k].r < rMin[cubeArray[k]])
					rMin[cubeArray[k]] = colArray[k].r;
				if (colArray[k].g > gMax[cubeArray[k]])
					gMax[cubeArray[k]] = colArray[k].g;
				if (colArray[k].g < gMin[cubeArray[k]])
					gMin[cubeArray[k]] = colArray[k].g;
				if (colArray[k].b > bMax[cubeArray[k]])
					bMax[cubeArray[k]] = colArray[k].b;
				if (colArray[k].b < bMin[cubeArray[k]])
					bMin[cubeArray[k]] = colArray[k].b;
				k++;
			}
		}
		maximum = -1;
		minimum = 267;
		for (k = 0; k < active; k++) {
			if (rMax[k] - rMin[k] > maximum - minimum) {
				axis = 0;
				split = k;
				maximum = rMax[k];
				minimum = rMin[k];
			}
			if (gMax[k] - gMin[k] > maximum - minimum) {
				axis = 1;
				split = k;
				maximum = gMax[k];
				minimum = gMin[k];
			}
			if (bMax[k] - bMin[k] > maximum - minimum) {
				axis = 2;
				split = k;
				maximum = bMax[k];
				minimum = bMin[k];
			}
		}
		middle = minimum + (maximum - minimum) / 2;
		for (i = 0; i < palettes * NUM_COLORS; i++) {
			if (cubeArray[i] == split) {
				if (axis == 0) {
					if (colArray[i].r > middle)
						cubeArray[i] = active;
				} else if (axis == 1) {
					if (colArray[i].g > middle)
						cubeArray[i] = active;
				} else if (colArray[i].b > middle)
					cubeArray[i] = active;
			}
		}
		active++;
	} while (active < NUM_COLORS - 1);
	for (j = 0; j < NUM_COLORS; j++) {
		maximum = CubeMax(j, palettes * NUM_COLORS, 0);
		minimum = CubeMin(j, palettes * NUM_COLORS, 0);
		commonPal[j].r = minimum + (maximum - minimum) / 2;
		maximum = CubeMax(j, palettes * NUM_COLORS, 1);
		minimum = CubeMin(j, palettes * NUM_COLORS, 1);
		commonPal[j].g = minimum + (maximum - minimum) / 2;
		maximum = CubeMax(j, palettes * NUM_COLORS, 2);
		minimum = CubeMin(j, palettes * NUM_COLORS, 2);
		commonPal[j].b = minimum + (maximum - minimum) / 2;
	}
	for (i = 0; i < NUM_COLORS; i++) {
		if (commonPal[i].r == 0 &&
		    commonPal[i].g == 255 &&
		    commonPal[i].b == 0) {
			commonPal[i].r = commonPal[0].r;
			commonPal[i].b = commonPal[0].b;
			commonPal[i].g = commonPal[0].g;
			commonPal[0].r = 0;
			commonPal[0].b = 0;
			commonPal[0].g = 255;
		}
	}
	free(cubeArray);
	RefPal16_CalculateCopy(commonPal, model->palette);
}

void Palmap_RemapTexture(RGB *palette, int width, int height, u8 *pixels)
{
	u8 *pixel;
	int index, closest, count, i, map[256];

	memset(map, -1, sizeof(map));
	count = width * height;
	for (i = 0, pixel = pixels; i < count; i++, pixel++) {
		index = *pixel;
		if (map[index] != -1)
			*pixel = map[index];
		else {
			closest = find_closest_match(commonPal, palette[index]);
			map[index] = closest;
			*pixel = closest;
		}
	}
}
