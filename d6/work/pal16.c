#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "d6alloc.h"
#include "d6glob.h"
#include "globals.h"
#include "winmain.h"
#include "rgb16.h"
#include "pal16.h"

#define MAX_PALREFS (128)

struct PalRef {
	int uses;
	char name[64];
	RefPal16 *palette;
	u8 converted;
	PalRef *next;
};

static PalRef palRefs[MAX_PALREFS];
Pal16 *gDefaultPal16;
static int nPalRefs = 0;
static PalRef *refList = NULL;
static PalRef *freeRefList = palRefs;
int g_GammaVal = 0;
static void addRef(RefPal16 *, const char *);
static void removeRef(PalRef *);
static PalRef *findRef(const char *);
extern RefPal16 *RefPal16_Load(const char *);

RefPal16 *RefPal16_LoadShared(const char *name)
{
	PalRef *ref = findRef(name);
	RefPal16 *palette;

	if (ref) {
		ref->uses++;
		return ref->palette;
	}
	palette = RefPal16_Load(name);
	addRef(palette, name);
	return palette;
}

RefPal16 *RefPal16_Load(const char *name)
{
	RefPal16 *p;
	FILE *f = fopen(name, "rb");

	if (!f) {
		sprintf(zStr, "DEEP6: RefPal16_Load Error On %s", name);
		D6Err(zStr);
		return NULL;
	}
	p = D6malloc(sizeof(*p));
	fread(&p->pal, sizeof(p->pal), 1, f);
	fclose(f);
	p->ref = NULL;
	Pal16_SetRGBGamma(&p->pal, g_GammaVal);
	if (gRGBBitsType != RGB_565)
		RefPal16_ConvertRBGBits(p, gRGBBitsType);
	return p;
}

void RefPal16_ConvertRBGBits(RefPal16 *p, int format)
{
	long row, index;
	int red, green, blue;
	int r, g, b;

	if (p->ref && p->ref->converted)
		return;

	r = format % 1000 / 100;
	g = format % 100 / 10;
	b = format % 10;
	if (r == 5 && g == 6 && b == 5)
		return;

	for (row = 0; row < NUM_SHADES; row++) {
		for (index = 0; index < NUM_COLORS; index++) {
			red = (p->pal.shade[row][index] >> 11) & 31;
			green = (p->pal.shade[row][index] >> 5) & 63;
			blue = p->pal.shade[row][index] & 31;
			if (b > 5)
				blue <<= b - 5;
			else if (b < 5)
				blue >>= (5) - b;
			if (g > 6)
				green <<= g - 6;
			else if (g < 6)
				green >>= (6) - g;
			if (r > 5)
				red <<= r - 5;
			else if (r < 5)
				red >>= (5) - r;
			p->pal.shade[row][index] = blue | (green << b) | (red << (b + g));
		}
	}

	if (p->ref)
		p->ref->converted = 1;
}

RefPal16 *RefPal16_Calculate(const RGB *rgb)
{
	RefPal16 *p;
	long row, index;
	RGB color;

	p = D6malloc(sizeof(*p));
	for (row = 0; row < NUM_SHADES; row++) {
		for (index = 0; index < NUM_COLORS; index++) {
			color.r = (row + 1) * rgb[index].r / 32;
			color.g = (row + 1) * rgb[index].g / 32;
			color.b = (row + 1) * rgb[index].b / 32;
			p->pal.shade[row][index] = (color.b >> 3) | ((color.g >> 2) << 5) | ((color.r >> 3) << 11);
		}
	}
	p->ref = NULL;
	Pal16_SetRGBGamma(&p->pal, g_GammaVal);
	if (gRGBBitsType != RGB_565)
		RefPal16_ConvertRBGBits(p, gRGBBitsType);
	return p;
}

void RefPal16_CalculateCopy(const RGB *rgb, RefPal16 *p)
{
	long row, index;
	RGB color;

	for (row = 0; row < NUM_SHADES; row++) {
		for (index = 0; index < NUM_COLORS; index++) {
			color.r = (row + 1) * rgb[index].r / 32;
			color.g = (row + 1) * rgb[index].g / 32;
			color.b = (row + 1) * rgb[index].b / 32;
			p->pal.shade[row][index] = (color.b >> 3) | ((color.g >> 2) << 5) | ((color.r >> 3) << 11);
		}
	}
	p->ref = NULL;
	Pal16_SetRGBGamma(&p->pal, g_GammaVal);
	if (gRGBBitsType != RGB_565)
		RefPal16_ConvertRBGBits(p, gRGBBitsType);
}

RefPal16 *RefPal16_Create(void)
{
	RefPal16 *p = D6malloc(sizeof(*p));

	p->ref = NULL;
	return p;
}

void RefPal16_Free(RefPal16 *p)
{
	if (!p)
		return;
	if (p->ref) {
		if (--p->ref->uses <= 0) {
			removeRef(p->ref);
			free(p);
		}
	} else {
		free(p);
	}
}

static void addRef(RefPal16 *p, const char *name)
{
	PalRef *ref;

	if (nPalRefs >= MAX_PALREFS)
		D6Err("Overflow on shared palette refs");
	if (!nPalRefs) {
		for (ref = palRefs; ref < &palRefs[MAX_PALREFS - 1]; ref++)
			ref->next = ref + 1;
		palRefs[MAX_PALREFS - 1].next = NULL;
	}
	ref = freeRefList;
	freeRefList = ref->next;
	ref->uses = 1;
	ref->next = refList;
	refList = ref;
	strcpy(ref->name, name);
	ref->palette = p;
	p->ref = ref;
	nPalRefs++;
	ref->converted = 0;
}

static void removeRef(PalRef *ref)
{
	PalRef *p;

	if (refList == ref) {
		refList = ref->next;
	} else {
		for (p = refList; p; p = p->next)
			if (p->next == ref) {
				p->next = ref->next;
				break;
			}
		if (!p)
			D6Err("Attempted to remove an invalid palette reference");
	}
	p = freeRefList;
	freeRefList = ref;
	nPalRefs--;
	ref->next = p->next;
}

static PalRef *findRef(const char *name)
{
	PalRef *ref;

	for (ref = refList; ref; ref = ref->next)
		if (!strcmpi(ref->name, name))
			return ref;
	return NULL;
}

Pal16 *Pal16_Load(const char *name)
{
	Pal16 *p;
	void Pal16_ConvertRBGBits(Pal16 *, int);
	FILE *f = fopen(name, "rb");

	if (!f) {
		sprintf(zStr, "DEEP6: Pal16_Load Error On %s", name);
		D6Err(zStr);
		return NULL;
	}
	p = D6malloc(sizeof(*p));
	fread(p, sizeof(*p), 1, f);
	fclose(f);
	Pal16_SetRGBGamma(p, g_GammaVal);
	if (gRGBBitsType != RGB_565)
		Pal16_ConvertRBGBits(p, gRGBBitsType);
	return p;
}

void Pal16_ConvertRBGBits(Pal16 *p, int format)
{
	long row, index;
	int red, green, blue;
	int r, g, b;

	r = format % 1000 / 100;
	g = format % 100 / 10;
	b = format % 10;
	if (r == 5 && g == 6 && b == 5)
		return;

	for (row = 0; row < NUM_SHADES; row++) {
		for (index = 0; index < NUM_COLORS; index++) {
			red = (p->shade[row][index] >> 11) & 31;
			green = (p->shade[row][index] >> 5) & 63;
			blue = p->shade[row][index] & 31;
			if (b > 5)
				blue <<= b - 5;
			else if (b < 5)
				blue >>= (5) - b;
			if (g > 6)
				green <<= g - 6;
			else if (g < 6)
				green >>= (6) - g;
			if (r > 5)
				red <<= r - 5;
			else if (r < 5)
				red >>= (5) - r;
			p->shade[row][index] = blue | (green << b) | (red << (b + g));
		}
	}
}

Pal16 *Pal16_Calculate(const RGB *rgb)
{
	Pal16 *p;
	long row, index;
	RGB color;

	p = D6malloc(sizeof(*p));
	for (row = 0; row < NUM_SHADES; row++) {
		for (index = 0; index < NUM_COLORS; index++) {
			color.r = (row + 1) * rgb[index].r / 32;
			color.g = (row + 1) * rgb[index].g / 32;
			color.b = (row + 1) * rgb[index].b / 32;
			p->shade[row][index] = (color.b >> 3) | ((color.g >> 2) << 5) | ((color.r >> 3) << 11);
		}
	}
	Pal16_SetRGBGamma(p, g_GammaVal);
	if (gRGBBitsType != RGB_565)
		Pal16_ConvertRBGBits(p, gRGBBitsType);
	return p;
}

void Pal16_CalculateCopy(const RGB *rgb, Pal16 *p)
{
	long row, index;
	RGB color;

	for (row = 0; row < NUM_SHADES; row++) {
		for (index = 0; index < NUM_COLORS; index++) {
			color.r = (row + 1) * rgb[index].r / 32;
			color.g = (row + 1) * rgb[index].g / 32;
			color.b = (row + 1) * rgb[index].b / 32;
			p->shade[row][index] = (color.b >> 3) | ((color.g >> 2) << 5) | ((color.r >> 3) << 11);
		}
	}
	Pal16_SetRGBGamma(p, g_GammaVal);
	if (gRGBBitsType != RGB_565)
		Pal16_ConvertRBGBits(p, gRGBBitsType);
}

Pal16 *Pal16_Create(void)
{
	return D6malloc(sizeof(Pal16));
}

void Pal16_Free(Pal16 *p)
{
	if (p)
		free(p);
}

void Pal16_SetRGBGamma(Pal16 *p, int gamma)
{
	long i, j;
	int r, g, b, adjustment;

	if (!p)
		return;

	for (i = 0; i < NUM_SHADES; i++) {
		for (j = 0; j < NUM_COLORS; j++) {
			r = ((p->shade[i][j] >> 11) & 31) << 3;
			adjustment = r * gamma / 128;
			if (adjustment > gamma)
				adjustment = gamma;
			r += adjustment;
			if (r < 0)
				r = 0;
			if (r > 255)
				r = 255;
			g = ((p->shade[i][j] >> 5) & 63) << 2;
			adjustment = g * gamma / 128;
			if (adjustment > gamma)
				adjustment = gamma;
			g += adjustment;
			if (g < 0)
				g = 0;
			if (g > 255)
				g = 255;
			b = (p->shade[i][j] & 31) << 3;
			adjustment = b * gamma / 128;
			if (adjustment > gamma)
				adjustment = gamma;
			b += adjustment;
			if (b < 0)
				b = 0;
			if (b > 255)
				b = 255;
			p->shade[i][j] = (b >> 3) | ((g >> 2) << 5) | ((r >> 3) << 11);
		}
	}
}
