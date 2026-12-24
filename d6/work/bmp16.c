#include <stdio.h>
#include "d6alloc.h"
#include "d6glob.h"
#include "globals.h"
#include "winmain.h"
#include "bmp16.h"

Bmp16 *Bmp16_LoadFromBMP(const char *name)
{
	Size size;
	int redBits, greenBits, blueBits, value, x, y;
	int pad = 0;
	int adjustment;
	long offset;
	Bmp16 *bmp;
	FILE *fp;
	u16 *out;
	u8 padding[4], bgr[4];

	fp = fopen(name, "rb");
	if (!fp) {
		sprintf(zStr, "DEEP6: Bmp16_Load Error On %s", name);
		D6Err(zStr);
		return NULL;
	}

	redBits = gRGBBitsType % 1000 / 100;
	greenBits = gRGBBitsType % 100 / 10;
	blueBits = gRGBBitsType % 10;

	fseek(fp, 10, SEEK_SET);
	fread(&offset, 4, 1, fp);
	fseek(fp, 18, SEEK_SET);
	fread(&size.width, 4, 1, fp);
	fread(&size.height, 4, 1, fp);
	if ((3U * size.width) & 3)
		pad = (4 - 3U * size.width) & 3;

	bmp = D6malloc(sizeof(*bmp));
	bmp->surface = D6malloc(size.width * 2 * size.height);
	bmp->size.width = size.width;
	bmp->size.height = size.height;

	fseek(fp, offset, SEEK_SET);
	for (y = bmp->size.height - 1; y >= 0; y--) {
		out = (u16 *)bmp->surface + y * bmp->size.width;
		for (x = 0; x < bmp->size.width; x++) {
			fread(bgr, 3, 1, fp);
			value = bgr[2];
			adjustment = value * g_GammaVal / 128;
			if (adjustment > g_GammaVal)
				adjustment = g_GammaVal;
			value += adjustment;
			if (value < 0)
				value = 0;
			if (value > 255)
				value = 255;
			bgr[2] = value;
			value = bgr[1];
			adjustment = value * g_GammaVal / 128;
			if (adjustment > g_GammaVal)
				adjustment = g_GammaVal;
			value += adjustment;
			if (value < 0)
				value = 0;
			if (value > 255)
				value = 255;
			bgr[1] = value;
			value = bgr[0];
			adjustment = value * g_GammaVal / 128;
			if (adjustment > g_GammaVal)
				adjustment = g_GammaVal;
			value += adjustment;
			if (value < 0)
				value = 0;
			if (value > 255)
				value = 255;
			bgr[0] = value;
			bgr[2] >>= 8 - redBits;
			bgr[1] >>= 8 - greenBits;
			bgr[0] >>= 8 - blueBits;

			*out++ = (bgr[2] << (blueBits + greenBits)) | (bgr[1] << blueBits) | bgr[0];
		}
		fread(padding, 1, pad, fp);
	}

	fclose(fp);
	return bmp;
}

Bmp16 *Bmp16_MaskLoadFromBMP(const char *name, u32 key)
{
	Bmp16 *bmp;
	long offset;
	u8 padding[4], greenDrop;
	int pad = 0;
	int redBits, greenBits, x, opaque, value, adjustment, blueBits, y;
	Size size;
	u8 redDrop, blueDrop, bgr[4];
	u16 *out;
	FILE *fp;

	fp = fopen(name, "rb");
	if (!fp) {
		sprintf(zStr, "DEEP6: Bmp16_MaskLoad Error On %s", name);
		D6Err(zStr);
		return NULL;
	}

	redBits = gRGBBitsType % 1000 / 100;
	greenBits = gRGBBitsType % 100 / 10;
	blueBits = gRGBBitsType % 10;

	fseek(fp, 10, SEEK_SET);
	fread(&offset, 4, 1, fp);
	fseek(fp, 18, SEEK_SET);
	fread(&size.width, 4, 1, fp);
	fread(&size.height, 4, 1, fp);
	if ((3U * size.width) & 3)
		pad = (4 - 3U * size.width) & 3;

	bmp = D6malloc(sizeof(*bmp));
	bmp->surface = D6malloc(size.width * 2 * size.height);
	bmp->size.width = size.width;
	bmp->size.height = size.height;

	fseek(fp, offset, SEEK_SET);
	for (y = bmp->size.height - 1; y >= 0; y--) {
		out = (u16 *)bmp->surface + y * bmp->size.width;
		for (x = 0; x < bmp->size.width; x++) {
			fread(bgr, 3, 1, fp);
			if ((bgr[1] << 8) + (bgr[2] << 16) + bgr[0] == key) {
				bgr[0] = bgr[1] = bgr[2] = 0;
				opaque = 0;
			} else {
				opaque = 1;
				value = bgr[2];
				adjustment = value * g_GammaVal / 128;
				if (adjustment > g_GammaVal)
					adjustment = g_GammaVal;
				value += adjustment;
				if (value < 0)
					value = 0;
				if (value > 255)
					value = 255;
				bgr[2] = value;
				value = bgr[1];
				adjustment = value * g_GammaVal / 128;
				if (adjustment > g_GammaVal)
					adjustment = g_GammaVal;
				value += adjustment;
				if (value < 0)
					value = 0;
				if (value > 255)
					value = 255;
				bgr[1] = value;
				value = bgr[0];
				adjustment = value * g_GammaVal / 128;
				if (adjustment > g_GammaVal)
					adjustment = g_GammaVal;
				value += adjustment;
				if (value < 0)
					value = 0;
				if (value > 255)
					value = 255;
				bgr[0] = value;
			}

			redDrop = 8 - redBits;
			bgr[2] >>= redDrop;
			greenDrop = 8 - greenBits;
			bgr[1] >>= greenDrop;
			blueDrop = 8 - blueBits;
			bgr[0] >>= blueDrop;

			*out = (bgr[2] << (blueBits + greenBits)) | (bgr[1] << blueBits) | bgr[0];
			if (opaque && !*out)
				*out = 1;
			out++;
		}
		fread(padding, 1, pad, fp);
	}

	fclose(fp);
	return bmp;
}
