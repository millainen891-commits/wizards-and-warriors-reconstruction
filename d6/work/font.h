#ifndef WW_FONT_H
#define WW_FONT_H

#include "d6types.h"
#include "pal16.h"

#define FONTTYPE_1PLANE (0)
#define FONTTYPE_COLOR (1)

#define FONTMODE_BACKGROUND (0x01)
#define FONTMODE_SHADOW (0x02)

#define FONT_DIALOG (12)
#define FONT_SCRIBE (13)
#define NUM_FONTS (17)

#define DIALOGCOLOR_SILVER (0)
#define DIALOGCOLOR_WHITE (1)
#define DIALOGCOLOR_TAN (2)
#define DIALOGCOLOR_RED (3)
#define DIALOGCOLOR_BLUE (4)
#define DIALOGCOLOR_GREEN (5)
#define DIALOGCOLOR_YELLOW (6)
#define DIALOGCOLOR_GOLD (7)
#define DIALOGCOLOR_TEAL (8)
#define DIALOGCOLOR_MAGENTA (9)
#define DIALOGCOLOR_LIGHTBLUE (10)
#define DIALOGCOLOR_BROWN (11)
#define DIALOGCOLOR_GRAY (12)
#define DIALOGCOLOR_DARKGRAY (13)
#define NUM_DIALOGCOLORS (14)

#pragma pack(push, 2)
struct Font {
	i16 width;
	i16 height;
	i16 type;
	i16 nChars;
	i16 spacing;
	i16 unk_000A;
	i16 stride;
	u8 *glyphs;
	Pal16 *palette;
	u8 mode;
	u8 fg;
	u8 bg;
	u8 sg;
};
#pragma pack(pop)

extern short gFontRemapColor[22];

extern int FontPalNDX;
extern Pal16 *FontPAL[NUM_FONTS];

void Font_CreateDialogColorPals(int slot);
void SetDialogFontColor(int slot, int color);
Font *Font_Load(const char *name);
void Font_LoadPal16(int slot, const char *name);
void Font_DrawChar(Font *font, u8 c);
int Font_StrWidth(int slot, const u8 *text);
int Font_StrMax(int slot, const u8 *text, int limit);
int Font_RevStrMax(int slot, const u8 *text, int limit);
void Font_Free(Font *font);
void Font_FgBgSg(int slot, int fg, int bg, int sg);
void Text_XY(int x, int y);
void Text_GetXY(int *x, int *y);
void Text_DSTR(int slot, const u8 *text, int x, int y, int fg, int bg, int sg, int mode);
void Text_CHXY(int slot, u8 c, int x, int y);
void Text_STRXY(int slot, const u8 *text, int x, int y);
void Text_FGSTR(int slot, const u8 *text, int x, int y, int fg);
void Text_FGSGSTR(int slot, const u8 *text, int x, int y, int fg, int sg);
int Font_Height(int slot);

#endif
