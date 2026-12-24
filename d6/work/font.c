#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "rgb16.h"
#include "screen.h"
#include <assert.h>
#include "d6alloc.h"
#include "d6glob.h"
#include "globals.h"
#include "winmain.h"
#include "palette.h"
#include "font.h"




Pal16 *gFontPal16 = 0;
int dialogcolor[NUM_DIALOGCOLORS][3] = {
	{205,211,212}, {224,252,255}, {181,158,99}, {216,51,32},
	{46,122,204}, {69,199,50}, {199,204,45}, {194,158,72},
	{53,195,188}, {204,43,129}, {108,158,194}, {154,123,99},
	{149,152,152}, {81,81,81}
};




int FontPalNDX = 0;
Pal16 *FontPAL[NUM_FONTS];
u8 gBGColor;
u8 gFontMode;
u8 gFGColor;
u8 gSGColor;
void asm_DrawChar1Plane16(void *, const u8 *, int, int, int, int);
void asm_DrawCharColor16(void *, const u8 *, int, int, int, int);














void MakeFontPalColor(Pal16 *pal, int shade, int bank,
	int red, int green, int blue)
{
	int r, g, b;





	r = red * (63 - shade) / 63;

	if (r > 255)
		r = 255;
	g = green * (63 - shade) / 63;

	if (g > 255)
		g = 255;
	b = blue * (63 - shade) / 63;

	if (b > 255)
		b = 255;

	if (gRGBBitsType == RGB_565)
		pal->shade[bank][shade] = MAKE565(r, g, b);
	else
		pal->shade[bank][shade] = MAKE555(r, g, b);
}














void Font_CreateDialogColorPals(int slot)
{
	int blue, bank, j, i, green, red;





	for (i = 1; i < NUM_DIALOGCOLORS; i++) {
		bank = MAX_SHADE - i;

		for (j = 0; j < 64; j++) {
			blue = dialogcolor[i][2];
			green = dialogcolor[i][1];
			red = dialogcolor[i][0];
			MakeFontPalColor(gFont[slot]->palette, j, bank, red, green, blue);
		}
	}
}














void SetDialogFontColor(int slot, int color)
{
	int bank;
	Pal16 *pal;





	if (gFontRemapColor[slot] != color) {
		bank = MAX_SHADE - color;
		pal = gFont[slot]->palette;
		memcpy(pal->shade[MAX_SHADE], pal->shade[bank], sizeof(pal->shade[MAX_SHADE]));
		gFontRemapColor[slot] = color;
	}
}














Font *Font_Load(const char *name)
{
	FILE *fp;
	Font *font;
	long bytes;





	fp = fopen(name, "rb");

	if (!fp) {
		sprintf(zStr, "DEEP6: Font_Load Error On %s", name);
		D6Err(zStr);
		return NULL;
	}


	fseek(fp, 0, SEEK_END);
	bytes = ftell(fp) - offsetof(Font, glyphs);
	fseek(fp, 0, SEEK_SET);
	font = D6malloc(sizeof(*font));
	fread(font, offsetof(Font, glyphs), 1, fp);
	font->glyphs = D6malloc(bytes);
	fread(font->glyphs, bytes, 1, fp);
	font->fg = 255;
	font->bg = 0;
	font->sg = 255;
	font->mode = 0;
	font->palette = gDefaultPal16;
	fclose(fp);
	return font;
}













void Font_LoadPal16(int slot, const char *name)
{
	gFont[slot]->palette = Pal16_Load(name);
	FontPAL[FontPalNDX++] = gFont[slot]->palette;
}













void Font_DrawChar(Font *font, u8 c)
{
	u8 *dst = fontCanvas->surface + (fontCanvas->pos.y * fontCanvas->pitch + fontCanvas->pos.x * 2);
	const u8 *glyph = font->glyphs + c * font->stride;
	u16 width = *(const u16 *)glyph;





	gFontMode = font->mode;
	gFontPal16 = font->palette;
	gFGColor = font->fg;
	gBGColor = font->bg;
	gSGColor = font->sg;
	glyph += 2;

	switch (font->type) {
	case FONTTYPE_1PLANE:
		asm_DrawChar1Plane16(dst, glyph, width, font->height,
			fontCanvas->pitch - width * 2, font->spacing);
		break;
	case FONTTYPE_COLOR:
		asm_DrawCharColor16(dst, glyph, width, font->height,
			fontCanvas->pitch - width * 2, font->spacing);
		break;
	}


	fontCanvas->pos.x += (width + font->spacing) * 2;
}













void Font_DrawString(Font *font, const u8 *text)
{
	u8 *dst = fontCanvas->surface + (fontCanvas->pos.y * fontCanvas->pitch + fontCanvas->pos.x * 2);
	const u8 *glyph;
	u16 width;





	gFontMode = font->mode;
	gFontPal16 = font->palette;
	gFGColor = font->fg;
	gBGColor = font->bg;
	gSGColor = font->sg;

	while (*text) {
		glyph = font->glyphs + *text * font->stride;
		width = *(const u16 *)glyph;
		glyph += 2;

		if (fontCanvas->pos.x + width > SCREEN_WIDTH - 1)
			break;

		switch (font->type) {
		case FONTTYPE_1PLANE:
			asm_DrawChar1Plane16(dst, glyph, width, font->height,
				fontCanvas->pitch - width * 2, font->spacing);
			break;
		case FONTTYPE_COLOR:
			asm_DrawCharColor16(dst, glyph, width, font->height,
				fontCanvas->pitch - width * 2, font->spacing);
			break;
		}


		fontCanvas->pos.x += width + font->spacing;
		dst += (width + font->spacing) * 2;
		text++;
	}
}













int Font_StrWidth(int slot, const u8 *text)
{
	const u8 *glyph;
	int width = 0;
	Font *font = gFont[slot];





	while (*text) {
		glyph = font->glyphs + *text * font->stride;
		width += *(const i16 *)glyph;
		width += font->spacing;
		text++;
	}


	return width;
}













int Font_StrMax(int slot, const u8 *text, int limit)
{
	int width = 0;
	int count = 0;
	Font *font = gFont[slot];





	while (*text) {
		width += *(const i16 *)(font->glyphs + *text * font->stride);
		width += font->spacing;

		if (width > limit)
			break;
		count++;
		text++;
	}


	return count;
}













int Font_RevStrMax(int slot, const u8 *text, int limit)
{
	Font *font = gFont[slot];
	int width = 0;
	int i;
	const u8 *glyph;





	for (i = strlen(text) - 1; i >= 0; i--) {
		glyph = font->glyphs + text[i] * font->stride;
		width += *(const i16 *)glyph;
		width += font->spacing;

		if (width > limit)
			return i + 1;
	}


	return i + 1;
}













void Font_Free(Font *font)
{
	assert(font != NULL);
	free(font->glyphs);
	free(font);
}

void Font_Mode(int slot, u8 mode)
{
	gFont[slot]->mode = mode;
}

void Font_SetPalette(int slot, Pal16 *pal)
{
	gFont[slot]->palette = pal;
}

void Font_FgBgSg(int slot, int fg, int bg, int sg)
{
	Font *font = gFont[slot];

	if (fg != -1)
		font->fg = fg;
	if (bg != -1)
		font->bg = bg;
	if (sg != -1)
		font->sg = sg;
}

void Text_XY(int x, int y)
{
	Canvas *canvas = fontCanvas;

	canvas->pos.y = y;
	canvas->pos.x = x;
}

void Text_GetXY(int *x, int *y)
{
	Canvas *canvas = fontCanvas;

	*x = canvas->pos.x;
	*y = canvas->pos.y;
}

void Text_Def(int slot, int x, int y, int fg, int bg, int sg, int mode)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	if (fg != -1)
		font->fg = fg;
	if (bg != -1)
		font->bg = bg;
	if (sg != -1)
		font->sg = sg;
	if (mode != -1)
		font->mode = mode;
}

void Text_DCH(int slot, u8 c, int x, int y, int fg, int bg,
	int sg, int mode)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	if (fg != -1)
		font->fg = fg;
	if (bg != -1)
		font->bg = bg;
	if (sg != -1)
		font->sg = sg;
	if (mode != -1)
		font->mode = mode;
	Font_DrawChar(font, c);
}

void Text_DSTR(int slot, const u8 *text, int x, int y,
	int fg, int bg, int sg, int mode)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	if (fg != -1)
		font->fg = fg;
	if (bg != -1)
		font->bg = bg;
	if (sg != -1)
		font->sg = sg;
	if (mode != -1)
		font->mode = mode;
	Font_DrawString(font, text);
}

void Text_CHXY(int slot, u8 c, int x, int y)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	Font_DrawChar(font, c);
}

void Text_STRXY(int slot, const u8 *text, int x, int y)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	Font_DrawString(font, text);
}

void Text_FGSTR(int slot, const u8 *text, int x, int y, int fg)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	if (fg != -1)
		font->fg = fg;
	font->mode = 0;
	Font_DrawString(font, text);
}

void Text_FGSGSTR(int slot, const u8 *text, int x, int y, int fg, int sg)
{
	Font *font = gFont[slot];

	if (x != -1)
		fontCanvas->pos.x = x;
	if (y != -1)
		fontCanvas->pos.y = y;
	if (fg != -1)
		font->fg = fg;
	if (sg != -1)
		font->sg = sg;
	font->mode = FONTMODE_SHADOW;
	Font_DrawString(font, text);
}

int Font_Height(int slot)
{
	return gFont[slot]->height;
}
