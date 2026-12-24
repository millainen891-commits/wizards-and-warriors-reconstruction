#include <windows.h>
#include <stdio.h>
#include "rgb16.h"
#include "screen.h"
#include "globals.h"
#include "scrncap.h"

void DumpScreenToFile(int number)
{
	BITMAPINFOHEADER info;
	BITMAPFILEHEADER header;
	u32 base;
	FILE *file;
	int color, rowOffset, y, x, pad = 0;
	char padding[4], name[64];
	u8 r, g, b;
	u16 *pixel;

	sprintf(name, "scrn%04d.bmp", number);
	file = fopen(name, "wb");
	if (!file)
		return;
	header.bfType = 'MB';
	header.bfSize = sizeof(header) + sizeof(info) + SCREEN_WIDTH * SCREEN_HEIGHT * 3 + 2;
	header.bfReserved1 = 0;
	header.bfReserved2 = 0;
	header.bfOffBits = sizeof(header) + sizeof(info);
	info.biSize = sizeof(info);
	info.biWidth = SCREEN_WIDTH;
	info.biHeight = SCREEN_HEIGHT;
	info.biPlanes = 1;
	info.biBitCount = 24;
	info.biCompression = BI_RGB;
	info.biSizeImage = 0;
	info.biXPelsPerMeter = 2834;
	info.biYPelsPerMeter = 2834;
	info.biClrUsed = 0;
	info.biClrImportant = 0;
	fwrite(&header, sizeof(header), 1, file);
	fwrite(&info, sizeof(info), 1, file);
	if (info.biBitCount == 24 && ((info.biWidth * 3) & 3))
		pad = 4 - ((info.biWidth * 3) & 3);
	fseek(file, header.bfOffBits, SEEK_SET);
	for (y = info.biHeight - 1; y >= 0; --y) {
		rowOffset = y * gCanvas->pitch;
		base = (u32)gCanvas->surface;
		pixel = (u16 *)(rowOffset + base);
		for (x = 0; x < info.biWidth; ++x) {
			if (gRGBBitsType == RGB_565) {
				color = *pixel;
				r = (color & RED565_MASK) >> 8;
				g = (color & 0x07c0) >> 3;
				b = (color & BLUE565_MASK) << 3;
				fwrite(&b, 1, 1, file);
				fwrite(&g, 1, 1, file);
				fwrite(&r, 1, 1, file);
			} else {
				color = *pixel;
				r = (color & RED555_MASK) >> 7;
				g = (color & GREEN555_MASK) >> 2;
				b = (color & BLUE555_MASK) << 3;
				fwrite(&b, 1, 1, file);
				fwrite(&g, 1, 1, file);
				fwrite(&r, 1, 1, file);
			}
			++pixel;
		}
		fwrite(padding, pad, 1, file);
	}
	fclose(file);
}
