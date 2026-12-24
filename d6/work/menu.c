#include <windows.h>
#include <mmsystem.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include "rgb16.h"
#include "screen.h"
#include "cardctrl.h"
#include "color.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "d6iosys.h"
#include "d6spoke.h"
#include "globals.h"
#include "msgreq.h"
#include "keybind.h"
#include "menu.h"

#define MAX_KEYBUFFER (128)
#define BLINK_TIME (300)
#define BLINK_RATE (50)

char TranslateKey[NUM_KEYS][2] = {
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{'\b', '\b'}, {0, 0}, {0, 0}, {0, 0}, {'\f', '\f'}, {'\r', '\r'}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {27, 27}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{' ', ' '}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{'0', ')'}, {'1', '!'}, {'2', '@'}, {'3', '#'}, {'4', '$'}, {'5', '%'}, {'6', '^'}, {'7', '&'},
	{'8', '*'}, {'9', '('}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {'a', 'A'}, {'b', 'B'}, {'c', 'C'}, {'d', 'D'}, {'e', 'E'}, {'f', 'F'}, {'g', 'G'},
	{'h', 'H'}, {'i', 'I'}, {'j', 'J'}, {'k', 'K'}, {'l', 'L'}, {'m', 'M'}, {'n', 'N'}, {'o', 'O'},
	{'p', 'P'}, {'q', 'Q'}, {'r', 'R'}, {'s', 'S'}, {'t', 'T'}, {'u', 'U'}, {'v', 'V'}, {'w', 'W'},
	{'x', 'X'}, {'y', 'Y'}, {'z', 'Z'}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {';', ':'}, {'=', '+'}, {',', '<'}, {'-', '_'}, {'.', '>'}, {'/', '?'},
	{'`', '~'}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {'[', '{'}, {'\\', '|'}, {']', '}'}, {'\'', '"'}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
	{0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}
};

u8 VirtKey[NUM_KEYS] = {
	0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1, 0, 0,
	1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1, 1, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 1, 1,
	1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};

Point STLpos;
Size STLdelta;
char KBBuff[MAX_KEYBUFFER];
int KBIdx;
extern void memset16(void *, u16, int);
extern void memsetpattern16(void *, u32, int);
extern void memcpy8to16(void *, const u8 *, int);
extern void memcpy8to16pal(void *, const u8 *, const u16 *, int);

unsigned long MMClockTicks(void)
{
	return timeGetTime();
}

void ClearKeyStates(void)
{
	int i;

	for (i = 0; i < NUM_KEYS; i++)
		if (VirtKey[i])
			GetAsyncKeyState(i);
	DI_FlushKeyboardBuffer();
}

void SetKeyStrokeEnable(int key, u8 c)
{
	TranslateKey[key][0] = c;
	TranslateKey[key][1] = c;
}

void ProcessKeyStroke(int key)
{
	int shifted, c;

	shifted = GetAsyncKeyState(VK_SHIFT) != 0;
	if (key >= 'A' && key <= 'Z')
		c = TranslateKey[key][shifted != (GetKeyState(VK_CAPITAL) != 0)];
	else
		c = TranslateKey[key][shifted];
	if (c)
		KBBuff[KBIdx++] = c;
	if (KBIdx >= MAX_KEYBUFFER)
		KBIdx = MAX_KEYBUFFER - 1;
}

int MyKBHit(void)
{
	return KBIdx > 0;
}

u8 MyKBGet(void)
{
	int c;

	if (KBIdx) {
		c = KBBuff[0];
		if (--KBIdx)
			memmove(KBBuff, KBBuff + 1, KBIdx);
		return c;
	}
	return 0;
}

void MyKBClear(int mode)
{
	gKeyBuffer = mode;
	KBIdx = 0;
}

void MyClip(int *x, int *y, int width, int height,
	int *skip_x, int *skip_y, int *draw_width, int *draw_height)
{
	if (*y < gMyClipT) {
		*skip_y = gMyClipT - *y;

		*y = gMyClipT;
	} else
		*skip_y = 0;
	if (*y + height - *skip_y > gMyClipB - 1)
		*draw_height = gMyClipB - *y;
	else
		*draw_height = height - *skip_y;
	if (*x < gMyClipL) {
		*skip_x = gMyClipL - *x;
		*x = gMyClipL;
	} else
		*skip_x = 0;
	if (*x + width - *skip_x > gMyClipR - 1)
		*draw_width = gMyClipR - *x;
	else
		*draw_width = width - *skip_x;
}

void D6_Canvas_Line(Canvas *canvas, Point start, Point end, u8 color)
{
	int dx, dy, diagonal, advance, error, straight;
	u8 *dest;
	const Pal16 *palette = gDefaultPal16;
	u16 rgb = palette->shade[MAX_SHADE][color];
	long x, y;

	if (abs(end.x - start.x) < abs(end.y - start.y)) {
		if (start.y > end.y)
			SwapPoints(&start, &end);
		if (end.x > start.x)
			advance = 2;
		else
			advance = -2;
		dy = end.y - start.y;
		dx = abs(end.x - start.x);
		error = 2 * dx - dy;
		diagonal = 2 * (dx - dy);
		straight = 2 * dx;
		x = start.x;
		y = start.y;
		dest = canvas->surface + y * canvas->pitch + x * 2;
		*(u16 *)dest = rgb;
		for (y = start.y + 1; y <= end.y; y++) {
			if (error >= 0) {
				dest += advance;
				error += diagonal;
			} else {
				error += straight;
			}
			*(u16 *)dest = rgb;
			dest += canvas->pitch;
		}
	} else {
		if (start.x > end.x)
			SwapPoints(&start, &end);
		if (end.y > start.y)
			advance = canvas->pitch;
		else
			advance = -canvas->pitch;
		dx = end.x - start.x;
		dy = abs(end.y - start.y);
		error = 2 * dy - dx;
		straight = 2 * dy;
		diagonal = 2 * (dy - dx);
		x = start.x;
		y = start.y;
		dest = canvas->surface + y * canvas->pitch + x * 2;
		*(u16 *)dest = rgb;
		for (x = start.x + 1; x <= end.x; x++) {
			if (error >= 0) {
				dest += advance;
				error += diagonal;
			} else {
				error += straight;
			}
			*(u16 *)dest = rgb;
			dest += 2;
		}
	}
}

void D6_Canvas_Dot(Canvas *c, int x, int y, u8 color)
{
	*(u16 *)(y * c->pitch + c->surface + x * 2) = gDefaultPal16->shade[MAX_SHADE][color];
}

void D6_Canvas_OutLArea(Canvas *canvas, int x, int y, int width, int height, u8 color)
{
	u16 rgb;
	u8 *row;

	if (x < gMyClipL) {
		width -= gMyClipL - x;
		x = gMyClipL;
	}
	if (x + width > gMyClipR)
		width = gMyClipR - x;
	if (y < gMyClipT) {
		height -= gMyClipT - y;
		y = gMyClipT;
	}
	if (y + height > gMyClipB)
		height = gMyClipB - y;
	if (x > gMyClipR || x + width < gMyClipL || y > gMyClipB || y + height < gMyClipT)
		return;
	rgb = gDefaultPal16->shade[MAX_SHADE][color];
	row = y * canvas->pitch + canvas->surface + x * 2;
	memset16(row, rgb, width);
	row += canvas->pitch;
	height -= 2;
	while (height--) {
		((u16 *)row)[0] = rgb;
		((u16 *)row)[width - 1] = rgb;
		row += canvas->pitch;
	}
	memset16(row, rgb, width);
}

void D6_Canvas_ClearZBuffer(Canvas *c, int x, int y, int width, int height)
{
	u8 *row = y * c->pitch + c->surface + x * 2;

	while (height--) {
		memset16(row, 0, width);
		row += c->pitch;
	}
}

void D6_Canvas_FillArea(Canvas *c, int x, int y, int width, int height, u8 color)
{
	u16 rgb = gDefaultPal16->shade[MAX_SHADE][color];
	u8 *row = y * c->pitch + c->surface + x * 2;

	while (height--) {
		memset16(row, rgb, width);
		row += c->pitch;
	}
}

void D6_Canvas_FillArea16(Canvas *c, int x, int y, int width, int height, int color)
{
	u8 *row = c->surface + y * c->pitch + x * 2;

	while (height--) {
		memset16(row, color, width);
		row += c->pitch;
	}
}

void D6_Canvas_FillPattern16(Canvas *c, int x, int y, int width, int height,
	int period, const u32 *patterns)
{
	u8 *row = c->surface + y * c->pitch + x * 2;
	int i = 0;

	while (height--) {
		memsetpattern16(row, patterns[i], width / 2);
		row += c->pitch;
		i = (i + 1) % period;
	}
}

void D6_Canvas_ShadeArea16(Canvas *c, int x, int y, int width, int height)
{
	int i, j;
	u16 mask;
	u16 color = gDefaultPal16->shade[MAX_SHADE][191];
	u8 *row = c->surface + y * c->pitch + x * 2;

	mask = gRGBBitsType == RGB_555 ? HALF555_MASK : HALF565_MASK;
	while (height--) {
		j = height & 1;
		for (i = 0; i < width; i++, j++) {
			if (j & 1)
				((u16 *)row)[i] = color;
			else
				((u16 *)row)[i] = (((u16 *)row)[i] & mask) >> 1;
		}
		row += c->pitch;
	}
}

void D6_Canvas_DarkArea16(Canvas *c, int x, int y, int width, int height)
{
	int i;
	u8 *row = c->surface + y * c->pitch + x * 2;
	u16 *pixels;

	if (gRGBBitsType == RGB_555) {
		while (height--) {
			pixels = (u16 *)row;
			i = width;
			while (i--)
				pixels[i] = (pixels[i] & HALF555_MASK) >> 1;
			row += c->pitch;
		}
	} else {
		while (height--) {
			pixels = (u16 *)row;
			i = width;
			while (i--)
				pixels[i] = (pixels[i] & HALF565_MASK) >> 1;
			row += c->pitch;
		}
	}
}

void D6_Canvas_WhiteArea16(Canvas *c, int x, int y, int width, int height)
{
	int i;
	u8 *row = c->surface + y * c->pitch + x * 2;
	u16 *pixels;

	if (gRGBBitsType == RGB_555) {
		while (height--) {
			pixels = (u16 *)row;
			i = width;
			while (i--)
				pixels[i] = ((pixels[i] & HALF555_MASK) >> 1) + HALFWHITE555;
			row += c->pitch;
		}
	} else {
		while (height--) {
			pixels = (u16 *)row;
			i = width;
			while (i--)
				pixels[i] = ((pixels[i] & HALF565_MASK) >> 1) + HALFWHITE565;
			row += c->pitch;
		}
	}
}

void D6_Canvas_ColorArea16(Canvas *canvas, int x, int y, int width, int height, int rgb)
{
	u16 color = rgb;
	u16 *pixels;
	int i;
	u8 *row = canvas->surface + y * canvas->pitch + x * 2;

	if (gRGBBitsType == RGB_555) {
		color = RGB565TO555(color);
		color = (color & HALF555_MASK) >> 1;
		while (height--) {
			pixels = (u16 *)row;
			i = width;
			while (i--)
				pixels[i] = color + ((pixels[i] & HALF555_MASK) >> 1);
			row += canvas->pitch;
		}
	} else {
		color = (color & HALF565_MASK) >> 1;
		while (height--) {
			pixels = (u16 *)row;
			i = width;
			while (i--)
				pixels[i] = ((pixels[i] & HALF565_MASK) >> 1) + color;
			row += canvas->pitch;
		}
	}
}

void D6_Canvas_SaveArea(Canvas *canvas, int x, int y, int width, int height, u8 *dest)
{
	u8 *source;

	if (x < 0 || x + width > SCREEN_WIDTH || y < 0 || y + height > SCREEN_HEIGHT) {
		sprintf(zStr, "SAVEAREA BOUND ERROR %d,%d TO %d,%d", x, y, x + width - 1, y + height - 1);
		D6Debug(zStr, 1);
	}
	if (x + width > SCREEN_WIDTH)
		width = SCREEN_WIDTH - x;
	if (y + height > SCREEN_HEIGHT)
		height = SCREEN_HEIGHT - y;
	width *= 2;
	source = canvas->surface + y * canvas->pitch + x * 2;
	while (height--) {
		memcpy(dest, source, width);
		dest += width;
		source += canvas->pitch;
	}
}

void D6_Bitmap_ScaleStencilSunMoon555(Bmp16 *image, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int scale_height)
{
	u16 *source;
	int fade_blue, fade_red, green, fade, skip_y, draw_h, skip_x, sky_red, red;
	long i;
	u8 *dest;
	u16 pixel;
	int draw_w, blue, foreground, sky_green, fade_green, sky_blue;
	float step_y, step_x, src_y, offset;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	step_x = step_y = (float)image->size.height / scale_height;
	fade = (dest_y - gD6StarHorizonClip) * step_y * 16;
	src_y = skip_y * step_y + y;
	skip_x = skip_x * step_x + x;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		source = (u16 *)(image->surface + image->size.width * 2 * (int)src_y) + skip_x;
		offset = 0;
		for (i = 0; i < draw_w; i++) {
			pixel = source[(int)offset];

			if (pixel) {
				red = RED565(pixel) * foreground;
				green = GREEN565(pixel) * foreground;
				blue = BLUE565(pixel) * foreground;
				pixel = FIXEDTO565(fade_red + red, fade_green + green, fade_blue + blue);
				((u16 *)dest)[i] = pixel;
			}
			offset += step_x;
		}
		dest += canvas->pitch;
		src_y += step_y;
		draw_h--;
		fade += step_y * 16;
	}
}

void D6_Bitmap_ScaleStencilSunMoon565(Bmp16 *image, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int scale_height)
{
	float offset, step_x, src_y, step_y;
	long i;
	u16 *source, pixel;
	u8 *dest;
	int fade_blue, sky_red, fade_red, fade, green, skip_y, draw_h, red;
	int foreground, skip_x, draw_w, blue, sky_green, fade_green, sky_blue;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	step_x = step_y = (float)image->size.height / scale_height;
	fade = (dest_y - gD6StarHorizonClip) * step_y * 16;
	src_y = skip_y * step_y + y;
	skip_x = skip_x * step_x + x;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		source = (u16 *)(image->surface + image->size.width * 2 * (int)src_y) + skip_x;
		offset = 0;
		for (i = 0; i < draw_w; i++) {
			pixel = source[(int)offset];

			if (pixel) {
				red = RED565(pixel) * foreground;
				green = GREEN565(pixel) * foreground;
				blue = BLUE565(pixel) * foreground;
				pixel = FIXEDTO565(fade_red + red, fade_green + green, fade_blue + blue);
				((u16 *)dest)[i] = pixel;
			}
			offset += step_x;
		}
		dest += canvas->pitch;
		src_y += step_y;
		draw_h--;
		fade += step_y * 16;
	}
}

void D6_Bitmap_StencilSunMoon555(Bmp16 *image, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	long fade;
	int sky_green, red, sky_red, i, skip_y, draw_h, fade_green, green;
	int skip_x, foreground, sky_blue, draw_w, blue, fade_blue, fade_red;
	u8 *dest;
	u16 *source, pixel;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	i = skip_y * image->size.width;
	source = (u16 *)image->surface + i + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	fade = (dest_y - gD6StarHorizonClip) * 16;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		for (i = 0; i < draw_w; i++) {
			pixel = source[i];

			if (pixel) {
				red = RED555(pixel) * foreground;
				green = GREEN555(pixel) * foreground;
				blue = BLUE555(pixel) * foreground;
				pixel = FIXEDTO555(fade_red + red, fade_green + green, fade_blue + blue);
				((u16 *)dest)[i] = pixel;
			}
		}
		dest += canvas->pitch;
		source += image->size.width;
		draw_h--;
		fade += 16;
	}
}

void D6_Bitmap_StencilSunMoon565(Bmp16 *image, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	int sky_red, sky_green, skip_y, foreground, red, draw_h, green;
	int skip_x, fade_green, fade_blue, draw_w, sky_blue, fade_red, blue;
	u8 *dest;
	u16 *source, pixel;
	long fade, i;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	i = skip_y * image->size.width;
	source = (u16 *)image->surface + i + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	fade = (dest_y - gD6StarHorizonClip) * 16;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		for (i = 0; i < draw_w; i++) {
			pixel = source[i];

			if (pixel) {
				red = RED565(pixel) * foreground;
				green = GREEN565(pixel) * foreground;
				blue = BLUE565(pixel) * foreground;
				pixel = FIXEDTO565(fade_red + red, fade_green + green, fade_blue + blue);
				((u16 *)dest)[i] = pixel;
			}
		}
		dest += canvas->pitch;
		source += image->size.width;
		draw_h--;
		fade += 16;
	}
}

void D6_Bitmap_MultiMaskDraw16(Bmp16 *bitmap, Bitmap *mask, Canvas *canvas,
	int x, int y, const int *enabled)
{
	int height, skip_x, i, skip_y, width;
	u8 *source, *dest;
	const u8 *indices;

	skip_x = 0;
	skip_y = 0;
	width = bitmap->size.width;
	height = bitmap->size.height;
	indices = mask->surface + skip_y * mask->size.width + skip_x;
	source = bitmap->surface + skip_y * height + skip_x * 2;
	dest = canvas->surface + y * canvas->pitch + x * 2;

	while (height > 0) {
		for (i = 0; i < width; i++)
			if (enabled[indices[i]])
				((u16 *)dest)[i] = ((u16 *)source)[i];
		dest += canvas->pitch;
		source += bitmap->size.width * 2;
		indices += mask->size.width;
		height--;
	}
}

void D6_Bitmap_StencilDraw16(Bmp16 *image, Bitmap *stencil, Canvas *canvas, int sx, int sy,
	int mx, int my)
{
	int skip_x, skip_y, draw_w, draw_h, dx, dy, i;
	u16 color;
	u8 *source, *mask, *dest, shade;

	if (sx + image->size.width < mx || sx > mx + stencil->size.width
	    || sy + image->size.height < my || sy > my + stencil->size.height)
		return;

	skip_x = 0;
	skip_y = 0;
	draw_w = image->size.width;
	dx = sx - mx;
	draw_h = image->size.height;
	dy = sy - my;
	if (dx < 0) {
		sx += abs(dx);
		skip_x += abs(dx);
		draw_w -= abs(dx);
		dx = 0;
	}
	if (dx > stencil->size.width)
		return;
	if (dy < 0) {
		sy += abs(dy);
		skip_y += abs(dy);
		draw_h -= abs(dy);
		dy = 0;
	}
	if (dy > stencil->size.height)
		return;
	i = mx + stencil->size.width - sx;
	if (i < draw_w)
		draw_w = i;
	i = my + stencil->size.height - sy;
	if (i < draw_h)
		draw_h = i;

	source = image->surface + skip_y * image->size.height + skip_x * 2;
	dy *= stencil->size.width;
	mask = stencil->surface + dy + dx;
	i = sy * canvas->pitch;
	sx *= 2;
	dest = canvas->surface + i + sx;

	if (gRGBBitsType == RGB_555) {
		while (draw_h > 0) {
			for (i = 0; i < draw_w; i++) {
				shade = mask[i];
				if (shade) {
					if (shade & 1)
						((u16 *)dest)[i] = ((u16 *)source)[i];
					else {
						color = ((u16 *)source)[i] & HALF555_MASK;
						((u16 *)dest)[i] = color >> 1;
					}
				}
			}
			dest += canvas->pitch;
			source += image->size.width * 2;
			mask += stencil->size.width;
			draw_h--;
		}
	} else {
		while (draw_h > 0) {
			for (i = 0; i < draw_w; i++) {
				shade = mask[i];
				if (shade) {
					if (shade & 1)
						((u16 *)dest)[i] = ((u16 *)source)[i];
					else {
						color = ((u16 *)source)[i] & HALF565_MASK;
						((u16 *)dest)[i] = color >> 1;
					}
				}
			}
			dest += canvas->pitch;
			source += image->size.width * 2;
			mask += stencil->size.width;
			draw_h--;
		}
	}
}

void D6_Bitmap_ScaleDrawArea16(Bmp16 *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	u16 *source;
	u8 *dest;
	int skip_y, draw_h, skip_x, i, draw_w;
	float src_y = 0.0f, offset = 0.0f;
	float step_x, step_y;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	step_y = (float)bitmap->size.height / height;
	step_x = step_y;
	src_y = skip_y * step_y + y;
	skip_x = skip_x * step_x + x;

	while (draw_h > 0) {
		source = (u16 *)(bitmap->surface + bitmap->size.width * 2 * (int)src_y) + skip_x;
		offset = 0.0f;
		for (i = 0; i < draw_w; i++) {
			((u16 *)dest)[i] = source[(int)offset];
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
	}
}

void D6_Bitmap_DrawArea16(Bmp16 *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	int skip_y, draw_h, skip_x, draw_w;
	u16 *source;
	u8 *dest;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	source = (u16 *)bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;

	while (draw_h > 0) {
		memcpy(dest, source, draw_w * 2);
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_Bitmap_XDrawArea16(Bmp16 *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	int skip_y;
	u16 *source;
	int draw_h, i, skip_x;
	u8 *dest;
	int draw_w;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;
	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	i = skip_y * bitmap->size.width;
	source = (u16 *)bitmap->surface + i + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	while (draw_h > 0) {
		for (i = 0; i < draw_w; ++i)
			if (source[i])
				((u16 *)dest)[i] = source[i];
		dest += canvas->pitch;
		source += bitmap->size.width;
		--draw_h;
	}
}

void D6_Bitmap_DrawArea(Bitmap *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	int skip_y, draw_h, skip_x, draw_w;
	const u8 *source;
	u8 *dest;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	source = bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;

	while (draw_h > 0) {
		memcpy8to16(dest, source, draw_w);
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_Bitmap_ScaleDrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int light)
{
	u8 *source, *dest;
	u16 *palette;
	int skip_y, i, draw_h, skip_x, draw_w;
	float offset = 0.0f, src_y = 0.0f;
	float step_x, step_y;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	step_y = (float)bitmap->size.height / height;
	step_x = step_y;
	src_y = skip_y * step_y + y;
	skip_x = skip_x * step_x + x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	palette = bitmap->palette->shade[light];

	while (draw_h > 0) {
		source = bitmap->surface + (int)src_y * bitmap->size.width + skip_x;
		offset = 0.0f;
		for (i = 0; i < draw_w; i++) {
			((u16 *)dest)[i] = palette[source[(int)offset]];
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
	}
}

void D6_Bitmap_DrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int light)
{
	int skip_y, draw_h, skip_x, draw_w;
	u8 *source, *dest;
	u16 *palette;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	source = bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	palette = bitmap->palette->shade[light];

	while (draw_h > 0) {
		memcpy8to16pal(dest, source, palette, draw_w);
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_Bitmap_ScaleXDrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int light)
{
	u8 *source, *dest;
	u16 *palette;
	int i, skip_y, draw_h, skip_x, draw_w;
	float src_y = 0.0f, offset = 0.0f;
	float step_x, step_y;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	step_y = (float)bitmap->size.height / height;
	step_x = step_y;
	src_y = skip_y * step_y + y;
	skip_x = skip_x * step_x + x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	palette = bitmap->palette->shade[light];

	while (draw_h > 0) {
		source = bitmap->surface + (int)src_y * bitmap->size.width + skip_x;
		offset = 0.0f;
		for (i = 0; i < draw_w; i++) {
			if (source[(int)offset])
				((u16 *)dest)[i] = palette[source[(int)offset]];
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
	}
}

void D6_Bitmap_XDrawArea8PalLight(Bitmap *bitmap, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int light)
{
	int i;
	int skip_y, draw_h, skip_x, draw_w;
	u8 *source, *dest;
	u16 *palette;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	source = bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	palette = bitmap->palette->shade[light];

	while (draw_h > 0) {
		for (i = 0; i < draw_w; i++)
			if (source[i])
				((u16 *)dest)[i] = palette[source[i]];
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_Bitmap_ScaleDrawAreaM2K(Bmp2K *bitmap, int x, int y, int width,
	int height, Canvas *canvas, int dest_x, int dest_y)
{
	float src_y, offset, step_x, step_y;
	u8 *dest;
	const u16 *palette, *source;
	int skip_y, i, draw_h, skip_x, draw_w;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	step_y = (float)bitmap->size.height / height;
	step_x = step_y;
	palette = bitmap->palette;
	src_y = skip_y * step_y + y;
	skip_x = (int)(skip_x * step_x + x);

	while (draw_h > 0) {
		source = (u16 *)((u8 *)bitmap->surface + (int)src_y * (bitmap->size.width * 2)) + skip_x;
		offset = 0.0f;
		for (i = 0; i < draw_w; i++) {
			((u16 *)dest)[i] = palette[source[(int)offset]];
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
	}
}

void D6_Bitmap_DrawAreaM2K(Bmp2K *bitmap, int x, int y, int width,
	int height, Canvas *canvas, int dest_x, int dest_y)
{
	int skip_y, draw_h, skip_x, draw_w, i;
	const u16 *source, *palette;
	u8 *dest;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;

	source = bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	palette = bitmap->palette;

	while (draw_h > 0) {
		for (i = 0; i < draw_w; i++)
			((u16 *)dest)[i] = palette[source[i]];
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_GhostDraw(Bmp16 *image, Canvas *canvas, Point at)
{
	int skip_y, height, skip_x, width, i;
	u16 color = gDefaultPal16->shade[MAX_SHADE][23];
	u8 *dest;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;
	MyClip(&at.x, &at.y, image->size.width, image->size.height,
	    &skip_x, &skip_y, &width, &height);
	dest = canvas->surface + at.y * canvas->pitch + at.x * 2;
	while (height--) {
		for (i = height & 1; i < width; i += 2)
			((u16 *)dest)[i] = color;
		dest += canvas->pitch;
	}
}

void D6_GhostArea(Canvas *c, int x, int y, int width, int height)
{
	int i;
	u16 color = gDefaultPal16->shade[MAX_SHADE][23];
	u8 *row = c->surface + y * c->pitch + x * 2;

	while (height--) {
		for (i = height & 1; i < width; i += 2)
			((u16 *)row)[i] = color;
		row += c->pitch;
	}
}

Bitmap *CreateShadeIcon16(Bmp16 *image, Bitmap *mask)
{
	int dx, dy, y, n, x;
	u16 *source;

	if (!mask) {
		mask = D6malloc(sizeof *mask);
		mask->size.width = image->size.width + 2;
		mask->size.height = image->size.height + 2;
		mask->surface = D6malloc(mask->size.width * mask->size.height);
	}
	n = mask->size.width * mask->size.height;
	memset(mask->surface, 0, n);
	for (y = 0; y < image->size.height; y++) {
		dy = y * image->size.width;
		source = (u16 *)image->surface + dy;
		for (x = 0; x < image->size.width; x++) {
			if (*source) {
				for (dy = y - 1; dy <= y + 1; dy++) {
					for (dx = x - 1; dx <= x + 1; dx++) {
						n = (dy + 1) * mask->size.width;
						*(mask->surface + n + dx + 1) = 1;
					}
				}
			}
			source++;
		}
	}
	return mask;
}

void Draw_ShadeIcon16(Bitmap *mask, Canvas *canvas, Point at)
{
	int skip_y, i, y, height, shade, skip_x, width;
	u8 *dest, *source;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;
	MyClip(&at.x, &at.y, mask->size.width, mask->size.height, &skip_x, &skip_y, &width, &height);
	source = mask->surface + skip_y * mask->size.width;
	source += skip_x;
	y = at.y;
	dest = canvas->surface + canvas->pitch * y + at.x * 2;
	if (gRGBBitsType == RGB_555)
		shade = 0x20c2;
	else
		shade = 0x4182;
	while (height > 0) {
		for (i = 0; i < width; ++i)
			if (source[i])
				((u16 *)dest)[i] = shade;
		dest += canvas->pitch;
		source += mask->size.width;
		--height;
	}
}

void D6_Bitmap_ScaleFadeAlphaXDraw555(Bmp16 *image, Bitmap *mask, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int scale_height)
{
	int green, red;
	u8 *opacity;
	u16 pixel;
	float src_y;
	int skip_y, back_blue, draw_h, inverse;
	u8 *dest;
	int fade, fade_red, fade_green, sky_blue, foreground, skip_x, blue, sky_red, draw_w, back_red;
	int back_green, i, fade_blue, sky_green;
	u16 *source, background;
	float offset, step_x, step_y;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	step_y = (float)image->size.height / scale_height;
	step_x = step_y;
	src_y = y + skip_y * step_y;
	skip_x = skip_x * step_x + x;
	fade = (dest_y - gD6StarHorizonClip) * step_y * 16;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		source = (u16 *)(image->surface + image->size.width * 2 * (int)src_y) + skip_x;
		opacity = mask->surface + (int)src_y * image->size.width + skip_x;
		offset = 0;
		for (i = 0; i < draw_w; i++) {
			int a = opacity[(int)offset];

			if (a) {
				pixel = source[(int)offset];
				red = RED555(pixel) * a;
				green = GREEN555(pixel) * a;
				blue = BLUE555(pixel) * a;

				inverse = 255 - a;
				background = ((u16 *)dest)[i];
				back_red = RED555(background) * inverse;
				back_green = GREEN555(background) * inverse;
				back_blue = BLUE555(background) * inverse;

				red = ((red + back_red) >> 8) * foreground;
				green = ((green + back_green) >> 8) * foreground;
				blue = ((blue + back_blue) >> 8) * foreground;

				pixel = FIXEDTO555(red + fade_red, green + fade_green, blue + fade_blue);
				((u16 *)dest)[i] = pixel;
			}
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
		fade += step_y * 16;
	}
}

void D6_Bitmap_ScaleAlphaXDraw555(Bmp16 *image, Bitmap *mask, Canvas *canvas, int x, int y, int width, int height)
{
	u8 *opacity, *dest;
	u16 background, *source, pixel;
	float step_y, step_x, src_y, offset;
	int skip_y, green, draw_h, skip_x, back_blue, draw_w, i, red, blue, back_red, back_green, inverse, a;

	if (x > gMyClipR - 1 || y > gMyClipB - 1)
		return;

	MyClip(&x, &y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	step_x = step_y = (float)image->size.height / height;
	skip_x = skip_x * step_x;
	dest = canvas->surface + y * canvas->pitch + x * 2;
	src_y = skip_y * step_y;

	while (draw_h > 0) {
		source = (u16 *)(image->surface + image->size.width * 2 * (int)src_y) + skip_x;
		opacity = mask->surface + (int)src_y * image->size.width + skip_x;
		offset = 0;
		for (i = 0; i < draw_w; i++) {
			a = opacity[(int)offset];
			if (a) {
				if (a == 255)
					((u16 *)dest)[i] = source[(int)offset];
				else {
					pixel = source[(int)offset];
					red = RED555(pixel) * a;
					green = GREEN555(pixel) * a;
					blue = BLUE555(pixel) * a;

					inverse = 255 - a;
					background = ((u16 *)dest)[i];
					back_red = RED555(background) * inverse;
					back_green = GREEN555(background) * inverse;
					back_blue = BLUE555(background) * inverse;

					pixel = FIXEDTO555(back_red + red, back_green + green, back_blue + blue);
					((u16 *)dest)[i] = pixel;
				}
			}
			offset += step_x;
		}
		dest += canvas->pitch;
		draw_h--;
		src_y += step_y;
	}
}

void D6_Bitmap_ScaleFadeAlphaXDraw565(Bmp16 *image, Bitmap *mask, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y, int scale_height)
{
	u8 *opacity;
	int green, red;
	float offset, src_y;
	u16 *source, pixel;
	int skip_y, inverse, draw_h, i;
	u8 *dest;
	int fade_blue, back_blue, blue, sky_red, sky_blue, skip_x, fade_green;
	u16 background;
	float step_x;
	int draw_w, back_red, back_green, fade_red, foreground, sky_green, fade;
	float step_y;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	step_y = (float)image->size.height / scale_height;
	step_x = step_y;
	src_y = y + skip_y * step_y;
	skip_x = skip_x * step_x + x;
	fade = (dest_y - gD6StarHorizonClip) * step_y * 16;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		source = (u16 *)(image->surface + image->size.width * 2 * (int)src_y) + skip_x;
		opacity = mask->surface + (int)src_y * image->size.width + skip_x;
		offset = 0;
		for (i = 0; i < draw_w; i++) {
			int a = opacity[(int)offset];

			if (a) {
				pixel = source[(int)offset];
				red = RED565(pixel) * a;
				green = GREEN565(pixel) * a;
				blue = BLUE565(pixel) * a;

				inverse = 255 - a;
				background = ((u16 *)dest)[i];
				back_red = RED565(background) * inverse;
				back_green = GREEN565(background) * inverse;
				back_blue = BLUE565(background) * inverse;

				red = ((red + back_red) >> 8) * foreground;
				green = ((green + back_green) >> 8) * foreground;
				blue = ((blue + back_blue) >> 8) * foreground;

				pixel = FIXEDTO565(red + fade_red, green + fade_green, blue + fade_blue);
				((u16 *)dest)[i] = pixel;
			}
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
		fade += step_y * 16;
	}
}

void D6_Bitmap_ScaleAlphaXDraw565(Bmp16 *image, Bitmap *mask, Canvas *canvas, int x, int y, int width, int height)
{
	u16 background, pixel, *source;
	float src_y, step_x, step_y, offset;
	u8 *opacity, *dest;
	int skip_y, draw_h, i, skip_x, inverse, draw_w, red, green, blue, back_red, back_green, back_blue, a;

	if (x > gMyClipR - 1 || y > gMyClipB - 1)
		return;

	MyClip(&x, &y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	step_x = step_y = (float)image->size.height / height;
	skip_x = skip_x * step_x;
	dest = canvas->surface + y * canvas->pitch + x * 2;
	src_y = skip_y * step_y;

	while (draw_h > 0) {
		source = (u16 *)(image->surface + image->size.width * 2 * (int)src_y) + skip_x;
		opacity = mask->surface + (int)src_y * image->size.width + skip_x;
		offset = 0;
		for (i = 0; i < draw_w; i++) {
			a = opacity[(int)offset];
			if (a) {
				if (a == 255)
					((u16 *)dest)[i] = source[(int)offset];
				else {
					pixel = source[(int)offset];
					red = RED565(pixel) * a;
					green = GREEN565(pixel) * a;
					blue = BLUE565(pixel) * a;

					inverse = 255 - a;
					background = ((u16 *)dest)[i];
					back_red = RED565(background) * inverse;
					back_green = GREEN565(background) * inverse;
					back_blue = BLUE565(background) * inverse;

					pixel = FIXEDTO565(back_red + red, back_green + green, blue + back_blue);
					((u16 *)dest)[i] = pixel;
				}
			}
			offset += step_x;
		}
		dest += canvas->pitch;
		draw_h--;
		src_y += step_y;
	}
}

void D6_Bitmap_FadeAlphaXDraw555(Bmp16 *image, Bitmap *mask, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	u16 background, pixel;
	u8 *dest;
	int blue, fade_red, skip_y, foreground, sky_green;
	u16 *source;
	int fade_green, a, draw_h, skip_x, draw_w, inverse, red, fade, back_red, green, sky_blue;
	int back_green, sky_red;
	u8 *opacity;
	int back_blue, fade_blue;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	source = (u16 *)image->surface + skip_y * image->size.width + skip_x;
	opacity = mask->surface + skip_y * image->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	fade = (dest_y - gD6StarHorizonClip) * 16;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		for (x = 0; x < draw_w; x++) {
			a = opacity[x];
			if (a) {
				pixel = source[x];
				red = RED555(pixel) * a;
				green = GREEN555(pixel) * a;
				blue = BLUE555(pixel) * a;

				inverse = 255 - a;
				background = ((u16 *)dest)[x];
				back_red = RED555(background) * inverse;
				back_green = GREEN555(background) * inverse;
				back_blue = BLUE555(background) * inverse;

				red = ((red + back_red) >> 8) * foreground;
				green = ((green + back_green) >> 8) * foreground;
				blue = ((blue + back_blue) >> 8) * foreground;

				pixel = FIXEDTO555(red + fade_red, green + fade_green, blue + fade_blue);
				((u16 *)dest)[x] = pixel;
			}
		}
		dest += canvas->pitch;
		source += image->size.width;
		opacity += mask->size.width;
		draw_h--;
		fade += 16;
	}
}

void D6_Bitmap_AlphaXDraw555(Bmp16 *image, Bitmap *mask, Canvas *canvas, Point at)
{
	int skip_y, draw_h, skip_x, draw_w, i, red, a, green, blue, back_red, back_green, back_blue;
	u16 *source, *dest;
	u8 *opacity;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;

	MyClip(&at.x, &at.y, image->size.width, image->size.height,
	       &skip_x, &skip_y, &draw_w, &draw_h);
	source = (u16 *)(image->surface + skip_y * image->size.width * 2) + skip_x;
	opacity = mask->surface + skip_y * image->size.width + skip_x;
	dest = (u16 *)(canvas->surface + at.y * canvas->pitch) + at.x;

	while (draw_h > 0) {
		for (i = 0; i < draw_w; ++i) {
			a = opacity[i];
			if (a) {
				if (a == 255)
					dest[i] = source[i];
				else {
					u16 background;
					u16 pixel = source[i];

					red = RED555(pixel) * a;
					green = GREEN555(pixel) * a;
					blue = BLUE555(pixel) * a;

					a = 255 - a;
					background = dest[i];
					back_red = RED555(background) * a;
					back_green = GREEN555(background) * a;
					back_blue = BLUE555(background) * a;

					dest[i] = FIXEDTO555(back_red + red, back_green + green, back_blue + blue);
				}
			}
		}
		dest = (u16 *)((u8 *)dest + canvas->pitch);
		source += image->size.width;
		opacity += mask->size.width;
		--draw_h;
	}
}

void D6_Bitmap_FadeAlphaXDraw565(Bmp16 *image, Bitmap *mask, int x, int y, int width, int height,
	Canvas *canvas, int dest_x, int dest_y)
{
	u16 pixel;
	int a;
	u16 background;
	int sky_red, skip_y, sky_blue, fade_green;
	u8 *dest;
	int foreground, green, sky_green, draw_h, skip_x, draw_w, fade_red, back_blue, fade_blue, back_red, blue;
	u16 *source;
	int fade, back_green, red;
	u8 *opacity;
	int inverse;

	if (dest_x > gMyClipR - 1 || dest_y > gMyClipB - 1)
		return;

	Color__24to16(gSkyColor);
	sky_red = (gSkyColor >> 16) & 255;
	sky_green = (gSkyColor >> 8) & 255;
	sky_blue = gSkyColor & 255;

	MyClip(&dest_x, &dest_y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	skip_x += x;
	skip_y += y;
	source = (u16 *)image->surface + skip_y * image->size.width + skip_x;
	opacity = mask->surface + skip_y * image->size.width + skip_x;
	dest = canvas->surface + dest_y * canvas->pitch + dest_x * 2;
	fade = (dest_y - gD6StarHorizonClip) * 16;
	if (fade < 0)
		fade = 0;

	while (draw_h > 0 && fade < 255) {
		foreground = 256 - fade;
		fade_red = sky_red * fade;
		fade_green = sky_green * fade;
		fade_blue = sky_blue * fade;
		for (x = 0; x < draw_w; x++) {
			a = opacity[x];
			if (a) {
				pixel = source[x];
				red = RED565(pixel) * a;
				green = GREEN565(pixel) * a;
				blue = BLUE565(pixel) * a;

				inverse = 255 - a;
				background = ((u16 *)dest)[x];
				back_red = RED565(background) * inverse;
				back_green = GREEN565(background) * inverse;
				back_blue = BLUE565(background) * inverse;

				red = ((red + back_red) >> 8) * foreground;
				green = ((green + back_green) >> 8) * foreground;
				blue = ((blue + back_blue) >> 8) * foreground;

				pixel = FIXEDTO565(red + fade_red, green + fade_green, blue + fade_blue);
				((u16 *)dest)[x] = pixel;
			}
		}
		dest += canvas->pitch;
		source += image->size.width;
		opacity += mask->size.width;
		draw_h--;
		fade += 16;
	}
}

void D6_Bitmap_AlphaXDraw565(Bmp16 *image, Bitmap *mask, Canvas *canvas, Point at)
{
	u8 *opacity;
	u16 *dest, *source;
	int skip_y, draw_h, skip_x, draw_w, i, red, green, blue, back_red;
	int back_blue, back_green, a, inverse;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;

	MyClip(&at.x, &at.y, image->size.width, image->size.height,
	       &skip_x, &skip_y, &draw_w, &draw_h);
	source = (u16 *)(image->surface + skip_y * image->size.width * 2) + skip_x;
	opacity = mask->surface + skip_y * image->size.width + skip_x;
	dest = (u16 *)(canvas->surface + at.y * canvas->pitch) + at.x;

	while (draw_h > 0) {
		for (i = 0; i < draw_w; i++) {
			a = opacity[i];
			if (a) {
				if (a == 255)
					dest[i] = source[i];
				else {
					u16 pixel = source[i], background;

					red = RED565(pixel) * a;
					green = GREEN565(pixel) * a;
					blue = BLUE565(pixel) * a;

					inverse = 255 - a;
					background = dest[i];
					back_red = RED565(background) * inverse;
					back_green = GREEN565(background) * inverse;
					back_blue = BLUE565(background) * inverse;

					pixel = FIXEDTO565(back_red + red, back_green + green, back_blue + blue);
					dest[i] = pixel;
				}
			}
		}
		dest = (u16 *)((u8 *)dest + canvas->pitch);
		source += image->size.width;
		opacity += mask->size.width;
		draw_h--;
	}
}

void D6_Bitmap_Draw16(Bmp16 *bitmap, Canvas *canvas, Point at)
{
	int skip_y, draw_h, skip_x, draw_w;
	u16 *source;
	u8 *dest;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;

	MyClip(&at.x, &at.y, bitmap->size.width, bitmap->size.height,
	    &skip_x, &skip_y, &draw_w, &draw_h);
	source = (u16 *)bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + at.y * canvas->pitch + at.x * 2;

	while (draw_h > 0) {
		memcpy(dest, source, draw_w * 2);
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_Bitmap_XDraw16(Bmp16 *bitmap, Canvas *canvas, Point at)
{
	int i;
	int skip_y, draw_h, skip_x, draw_w;
	u16 *source;
	u8 *dest;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;

	MyClip(&at.x, &at.y, bitmap->size.width, bitmap->size.height,
	    &skip_x, &skip_y, &draw_w, &draw_h);
	source = (u16 *)bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + at.y * canvas->pitch + at.x * 2;

	while (draw_h > 0) {
		for (i = 0; i < draw_w; i++)
			if (source[i])
				((u16 *)dest)[i] = source[i];
		dest += canvas->pitch;
		source += bitmap->size.width;
		draw_h--;
	}
}

void D6_Bitmap_ScaleDraw16(Bmp16 *bitmap, Canvas *canvas, int x, int y, int width, int height)
{
	u16 *source;
	u8 *dest;
	int i, skip_y, draw_h, skip_x, draw_w;
	float offset = 0.0f, src_y = 0.0f;
	float step_x, step_y;

	if (x > gMyClipR - 1 || y > gMyClipB - 1)
		return;

	MyClip(&x, &y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	step_y = (float)bitmap->size.height / height;
	step_x = step_y;
	src_y = skip_y * step_y;
	skip_x = skip_x * step_x;
	dest = canvas->surface + y * canvas->pitch + x * 2;

	while (draw_h > 0) {
		source = (u16 *)(bitmap->surface + bitmap->size.width * 2 * (int)src_y) + skip_x;
		offset = 0.0f;
		for (i = 0; i < draw_w; i++) {
			((u16 *)dest)[i] = source[(int)offset];
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
	}
}

void D6_Bitmap_ScaleXDraw16(Bmp16 *bitmap, Canvas *canvas, int x, int y, int width, int height)
{
	u16 *source;
	u8 *dest;
	int skip_y, draw_h, skip_x, draw_w, i;
	float src_y = 0.0f, offset = 0.0f;
	float step_x, step_y;

	if (x > gMyClipR - 1 || y > gMyClipB - 1)
		return;

	MyClip(&x, &y, width, height, &skip_x, &skip_y, &draw_w, &draw_h);
	step_y = (float)bitmap->size.height / height;
	step_x = step_y;
	src_y = skip_y * step_y;
	skip_x = skip_x * step_x;
	dest = canvas->surface + y * canvas->pitch + x * 2;

	while (draw_h > 0) {
		source = (u16 *)(bitmap->surface + bitmap->size.width * 2 * (int)src_y) + skip_x;
		offset = 0.0f;
		for (i = 0; i < draw_w; i++) {
			if (source[(int)offset])
				((u16 *)dest)[i] = source[(int)offset];
			offset += step_x;
		}
		src_y += step_y;
		dest += canvas->pitch;
		draw_h--;
	}
}

void D6_Bitmap_Draw(Bitmap *bitmap, Canvas *canvas, Point at)
{
	int skip_y, height, skip_x, width;
	u8 *source, *dest;

	if (at.x > gMyClipR - 1 || at.y > gMyClipB - 1)
		return;
	MyClip(&at.x, &at.y, bitmap->size.width, bitmap->size.height,
	    &skip_x, &skip_y, &width, &height);
	source = bitmap->surface + skip_y * bitmap->size.width + skip_x;
	dest = canvas->surface + at.y * canvas->pitch + at.x * 2;
	while (height > 0) {
		memcpy8to16(dest, source, width);
		dest += canvas->pitch;
		source += bitmap->size.width;
		height--;
	}
}

void DrawBmp16(Bmp16 *bitmap, int x, int y)
{
	Point at;

	at.x = x;
	at.y = y;
	D6_Bitmap_Draw16(bitmap, gCanvas, at);
}

void WipeUp(int x0, int y0, int w0, int h0)
{
	const int frames = 48;
	int i;
	const float left = (x0 - gMyClipL) * (1.0f / frames);
	const float right = (gMyClipR - (x0 + w0)) * (1.0f / frames);
	const float top = (y0 - gMyClipT) * (1.0f / frames);
	const float bottom = (gMyClipB - (y0 + h0)) * (1.0f / frames);
	float x = x0, y = y0;
	float w = w0, h = h0;
	Point p;
	Size s;

	for (i = 0; i < frames; i++) {
		p.x = x;
		p.y = y;
		s.width = w;
		s.height = h;
		Screen_UpdateArea(p, s);

		x -= left;
		w += left + right;
		y -= top;
		h += top + bottom;

		if ((int)x < gMyClipL)
			x = gMyClipL;
		if ((int)x + (int)w > gMyClipR)
			w = gMyClipR - x;
		if ((int)y < gMyClipT)
			y = gMyClipT;
		if ((int)y + (int)h > gMyClipB)
			h = gMyClipB - y;
		delay(1);
	}
	Screen_Update();
}

void FadeOut(Canvas *canvas)
{
	int x, y, r, g, b;
	long pass;
	u16 *row, color;

	for (pass = 0; pass < 32; pass++) {
		if (g_CardFlag)
			Card_InitScene();
		row = (u16 *)canvas->surface;
		for (y = SCREEN_HEIGHT; y > 0; y--) {
			for (x = 0; x < SCREEN_WIDTH; x++) {
				color = row[x];
				r = ((color >> 11) & 31) - 1;
				if (r < 0)
					r = 0;
				g = ((color >> 5) & 63) - 2;
				if (g < 0)
					g = 0;
				b = (color & 31) - 1;
				if (b < 0)
					b = 0;
				row[x] = (g << 5) + (r << 11) + b;
			}
			row += SCREEN_WIDTH;
		}
		delay(1);
		Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
}

void FadeIn(Canvas *canvas)
{
	long y;
	u16 *dst, *src, color, *saved;
	int b, r, g, x, pass;

	saved = malloc(SCREEN_WIDTH * SCREEN_HEIGHT * sizeof *saved);
	memcpy(saved, canvas->surface, SCREEN_WIDTH * SCREEN_HEIGHT * sizeof *saved);
	memset(canvas->surface, 0, SCREEN_WIDTH * SCREEN_HEIGHT * sizeof *saved);
	for (pass = 0; pass < 8; pass++) {
		if (g_CardFlag)
			Card_InitScene();
		dst = (u16 *)canvas->surface;
		src = saved;
		for (y = SCREEN_HEIGHT; y > 0; y--) {
			for (x = 0; x < SCREEN_WIDTH; x++) {
				color = src[x];
				r = ((color >> 11) & 31) * pass / 8;
				g = ((color >> 5) & 63) * pass / 8;
				b = (color & 31) * pass / 8;
				dst[x] = (r << 11) + (g << 5) + b;
			}
			dst += SCREEN_WIDTH;
			src += SCREEN_WIDTH;
		}
		Screen_Update();
		if (g_CardFlag)
			Card_CompleteScene(SCENE_NOVIEW);
	}
	memcpy(canvas->surface, saved, SCREEN_WIDTH * SCREEN_HEIGHT * sizeof *saved);
	Screen_Update();
	free(saved);
}

void UpdateOPButt(int slot)
{
	Point at;
	Size area;

	at.x = buttX[slot];
	at.y = buttY[slot];
	area.width = gButtOP[0]->size.width;
	area.height = gButtOP[0]->size.height;
	Screen_UpdateArea(at, area);
	if (g_CardFlag) {
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
	}
}

void DrawOPButt(int slot, int state)
{
	Point at;
	char *text;
	int x, y;

	at.x = buttX[slot];
	at.y = buttY[slot];
	text = buttText[slot];
	D6_Bitmap_Draw(gButtOP[state], gCanvas, at);
	x = at.x + gButtOP[0]->size.width / 2 - Font_StrWidth(0, text) / 2;
	y = at.y + gButtOP[0]->size.height / 2 - gFont[0]->height / 2;
	x += state;
	Text_FGSTR(0, text, x, y + state + 1, COLOR_WHITE);
}

void MakeOPButt(int slot, char *text, int x, int y)
{
	buttX[slot] = x;
	buttY[slot] = y;
	buttText[slot] = text;
	SetMField(buttX[slot], buttY[slot],
	    buttX[slot] + gButtOP[0]->size.width, buttY[slot] + gButtOP[0]->size.height);
	DrawOPButt(slot, 0);
}

void BlinkOPButt(int slot)
{
	i32 deadline = timeGetTime() + BLINK_TIME, now;

	while ((now = timeGetTime()) < deadline) {
		DrawOPButt(slot, 1);
		if (((deadline - now) / BLINK_RATE) & 1)
			D6_Canvas_OutLArea(gCanvas, buttX[slot], buttY[slot],
			    gButtOP[0]->size.width, gButtOP[0]->size.height, 0x7d);
		UpdateOPButt(slot);
	}
}

void UpdateLOButt(int slot)
{
	Point at;
	Size area;

	at.x = buttX[slot];
	at.y = buttY[slot];
	area.width = gButtLO[BUTT_UP]->size.width;
	area.height = gButtLO[BUTT_UP]->size.height;
	Screen_UpdateArea(at, area);
	if (g_CardFlag) {
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
	}
}

void DrawLOButt(int slot, int state)
{
	Point at;
	char *text;
	int x, y;

	at.x = buttX[slot];
	at.y = buttY[slot];
	text = buttText[slot];
	D6_Bitmap_Draw16(gButtLO[state], gCanvas, at);
	x = at.x + gButtLO[BUTT_UP]->size.width / 2 - Font_StrWidth(FONT_DIALOG, text) / 2;
	y = at.y + gButtLO[BUTT_UP]->size.height / 2 - gFont[12]->height / 2;
	Text_FGSTR(FONT_DIALOG, text, x, y + state, COLOR_WHITE);
}

void MakeLOButt(int slot, char *text, int x, int y)
{
	buttX[slot] = x;
	buttY[slot] = y;
	buttText[slot] = text;
	SetMField(buttX[slot], buttY[slot],
	    buttX[slot] + gButtLO[BUTT_UP]->size.width, buttY[slot] + gButtLO[BUTT_UP]->size.height);
	DrawLOButt(slot, 0);
}

void BlinkLOButt(int slot)
{
	i32 deadline;

	DrawLOButt(slot, 1);
	UpdateLOButt(slot);
	deadline = timeGetTime() + BLINK_TIME;
	while ((i32)timeGetTime() < deadline)
		;
	DrawLOButt(slot, 0);
	UpdateLOButt(slot);
}

void UpdateSELButt(int slot)
{
	Point at;
	Size area;

	at.x = buttX[slot];
	at.y = buttY[slot];
	area.width = gButtSEL[0]->size.width;
	area.height = gButtSEL[0]->size.height;
	Screen_UpdateArea(at, area);
	if (g_CardFlag) {
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
	}
}

void DrawSELButt(int slot, int state)
{
	Point at;

	at.x = buttX[slot];
	at.y = buttY[slot];
	D6_Bitmap_Draw(gButtSEL[state], gCanvas, at);
}

void MakeSELButt(int slot, int x, int y)
{
	buttX[slot] = x;
	buttY[slot] = y;
	SetMField(buttX[slot], buttY[slot],
	    buttX[slot] + gButtSEL[0]->size.width, buttY[slot] + gButtSEL[0]->size.height);
	DrawSELButt(slot, 0);
}

void DrawLabel(const char *label, int x, int y, int font, int refresh)
{
	Point at;
	Size area;
	int half = Font_StrWidth(font, label) / 2;
	int extent = half + 8;

	at.x = x - extent;
	at.y = y - 4;
	area.width = extent * 2;
	area.height = gFont[font]->height + 8;
	D6_Canvas_OutLArea(gCanvas, at.x, at.y, area.width, area.height, COLOR_WHITE);
	D6_Canvas_FillArea(gCanvas, at.x + 1, at.y + 1, area.width - 2, area.height - 2, COLOR_DARKPURPLE);
	Text_FGSTR(font, label, x - half, y + 1, COLOR_YELLOW);
	if (refresh)
		Screen_UpdateArea(at, area);
}

void StatusLabel(const char *text, int font, Bmp16 *background)
{
	int half, extent;

	if (background) {
		D6_Bitmap_DrawArea16(background, STLpos.x, STLpos.y, STLdelta.width, STLdelta.height,
		    gCanvas, STLpos.x, STLpos.y);
		Screen_UpdateArea(STLpos, STLdelta);
	}
	half = Font_StrWidth(font, text) / 2;
	extent = half + 8;
	STLpos.x = SCREEN_WIDTH / 2 - extent;
	STLpos.y = 416;
	STLdelta.width = 2 * extent;
	STLdelta.height = gFont[font]->height + 8;
	D6_Canvas_OutLArea(gCanvas, STLpos.x, STLpos.y, STLdelta.width, STLdelta.height, COLOR_WHITE);
	D6_Canvas_FillArea(gCanvas, STLpos.x + 1, STLpos.y + 1,
	    STLdelta.width - 2, STLdelta.height - 2, COLOR_DARKPURPLE);
	Text_FGSTR(font, text, SCREEN_WIDTH / 2 - half, 421, COLOR_YELLOW);
	Screen_UpdateArea(STLpos, STLdelta);
}

void DrawICONButt(Bitmap *base, Bmp16 *icon, int slot, int displacement)
{
	Point at, inside;

	at.x = buttX[slot];
	at.y = buttY[slot];
	inside.x = at.x + 4 + displacement;
	inside.y = at.y + 4 + displacement;
	D6_Bitmap_Draw(base, gCanvas, at);
	D6_Bitmap_Draw16(icon, gCanvas, inside);
}

void MakeICONButt(int slot, Bitmap *base, int value, Bmp16 *icon,
	int x, int y, int displacement)
{
	buttX[slot] = x;
	buttY[slot] = y;
	buttVal[slot] = value;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + base->size.width,
	    buttY[slot] + base->size.height);
	DrawICONButt(base, icon, slot, displacement);
}

void UpdateICONButt(Bitmap *image, int slot)
{
	Size area;
	Point at;

	at.x = buttX[slot];
	at.y = buttY[slot];
	area.width = image->size.width;
	area.height = image->size.height;
	Screen_UpdateArea(at, area);
	if (g_CardFlag) {
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
		Card_InitScene();
		Card_CompleteScene(SCENE_NOVIEW);
	}
}

void GhostICONButt(Bmp16 *image, int slot)
{
	Point at;

	at.x = buttX[slot];
	at.y = buttY[slot];
	D6_GhostDraw(image, gCanvas, at);
}

void BlinkICONButt(Bitmap *base, Bmp16 *icon, int slot)
{
	i32 deadline = timeGetTime() + BLINK_TIME, now;

	while ((now = timeGetTime()) < deadline) {
		DrawICONButt(base, icon, slot, 1);
		if (((deadline - now) / BLINK_RATE) & 1)
			D6_Canvas_OutLArea(gCanvas, buttX[slot], buttY[slot],
			    base->size.width, base->size.height, 0x7d);
		UpdateICONButt(base, slot);
	}
}

void DrawICON8Butt(Bitmap *base, Bitmap *icon, int slot, int displacement)
{
	Point at, inside;

	at.x = buttX[slot];
	at.y = buttY[slot];
	inside.x = at.x + 4 + displacement;
	inside.y = at.y + 4 + displacement;
	D6_Bitmap_Draw(base, gCanvas, at);
	D6_Bitmap_Draw(icon, gCanvas, inside);
}

void MakeICON8Butt(int slot, Bitmap *base, int value, Bitmap *icon,
	int x, int y, int displacement)
{
	buttX[slot] = x;
	buttY[slot] = y;
	buttVal[slot] = value;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + base->size.width,
	    buttY[slot] + base->size.height);
	DrawICON8Butt(base, icon, slot, displacement);
}

void DrawICONButt16(Bmp16 *base, Bmp16 *icon, int slot, int displacement,
	int inset_x, int inset_y)
{
	Point at, inside;

	at.x = buttX[slot];
	at.y = buttY[slot];
	D6_Bitmap_Draw16(base, gCanvas, at);
	if (icon) {
		inside.x = at.x + inset_x + displacement;
		inside.y = at.y + inset_y + displacement;
		D6_Bitmap_Draw16(icon, gCanvas, inside);
	}
}

void MakeICONButt16(int slot, Bmp16 *base, int value, Bmp16 *icon,
	int x, int y, int displacement, int inset_x, int inset_y)
{
	buttX[slot] = x;
	buttY[slot] = y;
	buttVal[slot] = value;
	SetMField(buttX[slot], buttY[slot], buttX[slot] + base->size.width,
	    buttY[slot] + base->size.height);
	DrawICONButt16(base, icon, slot, displacement, inset_x, inset_y);
}
