#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "anim.h"
#include "trans.h"
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "efx.h"
#include "globals.h"
#include "winmain.h"
#include "animtex.h"

Anim *Anim_Compressed_Load(const char *filename, u8 loadPalette, float scale)
{
	Anim *anim;
	int i;
	u16 width, height;
	u32 tag, size;
	FILE *file;
	Bitmap *bmp;

	file = fopen(filename, "rb");
	if (!file) {
		sprintf(zStr, "Unable to load animated texture %s", filename);
		D6Err(zStr);
		return NULL;
	}
	fread(&tag, 4, 1, file);
	if (tag != IDANIM_COMPRESSED) {
		sprintf(zStr, "Compressed animated texture %s has invalid id tag", filename);
		D6Err(zStr);
		return NULL;
	}
	anim = D6calloc(1, sizeof(*anim));
	if (!anim)
		D6Err("ERROR: Anim_Compressed_Load() anim Malloc Error");
	g_EFXRAM += sizeof(*anim);
	anim->textures = NULL;
	fread(&anim->nFrames, 4, 1, file);
	fread(&width, 2, 1, file);
	fread(&height, 2, 1, file);
	anim->spans = D6calloc(anim->nFrames, sizeof(Trans));
	if (!anim->spans)
		D6Err("ERROR: Anim_Compress_Load() anim->spans Malloc Error");
	g_EFXRAM += anim->nFrames * sizeof(Trans);
	if (loadPalette) {
		anim->palette = D6malloc(sizeof(Pal16));
		g_EFXRAM += sizeof(Pal16);
		fread(anim->palette, sizeof(Pal16), 1, file);
		Pal16_SetRGBGamma(anim->palette, g_GammaVal);
		Pal16_ConvertRBGBits(anim->palette, gRGBBitsType);
	} else {
		anim->palette = NULL;
		fseek(file, sizeof(Pal16), SEEK_CUR);
	}
	for (i = 0; i < anim->nFrames; i++) {
		fread(&size, 4, 1, file);
		anim->spans[i].size = size;
		anim->spans[i].width = width;
		anim->spans[i].height = height;
		anim->spans[i].offsets = D6malloc(height * sizeof(u32));
		if (!anim->spans[i].offsets)
			D6Err("ERROR: Anim_Compress_Load() spans[]->offsets Malloc Error");
		g_EFXRAM += height * sizeof(u32);
		fread(anim->spans[i].offsets, sizeof(u32), height, file);
		anim->spans[i].surface = D6malloc(size);
		if (!anim->spans[i].surface)
			D6Err("ERROR: Anim_Compress_Load() spans[]->surface Malloc Error");
		g_EFXRAM += size;
		fread(anim->spans[i].surface, 1, size, file);
		anim->spans[i].palette = anim->palette;
	}
	fclose(file);
	if (!g_CardFlag) {
		anim->bmps = NULL;
	} else {
		anim->bmps = D6calloc(anim->nFrames, sizeof(Bitmap));
		if (!anim->bmps)
			D6Err("ERROR: Anim_Compress_Load() anim->bmps Malloc Error");
		for (i = 0; i < anim->nFrames; i++) {
			bmp = &anim->bmps[i];
			bmp->size.width = anim->spans[i].width;
			bmp->size.height = anim->spans[i].height;
			bmp->surface = D6calloc(1, bmp->size.width * bmp->size.height);
			bmp->palette = anim->palette;
			Trans_Decode(&anim->spans[i], bmp);
			free(anim->spans[i].offsets);
			anim->spans[i].offsets = NULL;
			free(anim->spans[i].surface);
			anim->spans[i].surface = NULL;
		}
		free(anim->spans);
		anim->spans = NULL;
		if (g_CardFlag && loadPalette) {
			Card_CreateAnimTextures(anim, scale);
			for (i = 0; i < anim->nFrames; i++)
				anim->textures[i].format = CARDTEX_COMPRESSED;
		}
	}
	return anim;
}

Anim *Anim_Load(const char *filename, u8 loadPalette, float scale)
{
	FILE *file;
	Anim *anim;
	u32 tag;
	int width, height, i;

	file = fopen(filename, "rb");
	if (!file) {
		sprintf(zStr, "Unable to load animated texture %s", filename);
		D6Err(zStr);
		return NULL;
	}
	fread(&tag, 4, 1, file);
	if (tag != IDANIM && tag != IDANIM_COMPRESSED) {
		sprintf(zStr, "Animated texture %s has invalid id tag", filename);
		D6Err(zStr);
		return NULL;
	}
	if (tag == IDANIM) {
		anim = D6calloc(1, sizeof(*anim));
		if (!anim)
			D6Err("ERROR: Load_Anim() anim Malloc Error");
		anim->textures = NULL;
		anim->spans = NULL;
		g_EFXRAM += sizeof(*anim);
		fread(&anim->nFrames, 4, 1, file);
		anim->bmps = D6calloc(anim->nFrames, sizeof(Bitmap));
		if (!anim->bmps)
			D6Err("ERROR: Load_Anim() anim->bmps Malloc Error");
		g_EFXRAM += anim->nFrames * sizeof(Bitmap);
		fread(&width, 4, 1, file);
		fread(&height, 4, 1, file);
		if (loadPalette) {
			anim->palette = D6malloc(sizeof(Pal16));
			fread(anim->palette, sizeof(Pal16), 1, file);
			g_EFXRAM += sizeof(Pal16);
			Pal16_SetRGBGamma(anim->palette, g_GammaVal);
			Pal16_ConvertRBGBits(anim->palette, gRGBBitsType);
		} else {
			anim->palette = NULL;
			fseek(file, sizeof(Pal16), SEEK_CUR);
		}
		for (i = 0; i < anim->nFrames; i++) {
			anim->bmps[i].size.width = width;
			anim->bmps[i].size.height = height;
			anim->bmps[i].surface = D6malloc(width * height);
			if (!anim->bmps[i].surface)
				D6Err("ERROR: Load_Anim() bmps[]->surface Malloc Error");
			g_EFXRAM += width * height;
			fread(anim->bmps[i].surface, anim->bmps[i].size.width, anim->bmps[i].size.height, file);
			anim->bmps[i].palette = anim->palette;
		}
		if (g_CardFlag && loadPalette)
			Card_CreateAnimTextures(anim, scale);
		fclose(file);
	} else {
		fclose(file);
		anim = Anim_Compressed_Load(filename, loadPalette, scale);
	}
	return anim;
}

Anim *Anim_CA_Load(const char *filename, u8 loadPalette, float scale)
{
	FILE *file;
	Anim *anim;
	u32 tag;
	int width, height, i;

	file = fopen(filename, "rb");
	if (!file) {
		sprintf(zStr, "Unable to load animated texture %s", filename);
		D6Err(zStr);
		return NULL;
	}
	fread(&tag, 4, 1, file);
	if (tag != IDANIM && tag != IDANIM_COMPRESSED) {
		sprintf(zStr, "Animated texture %s has invalid id tag", filename);
		D6Err(zStr);
		return NULL;
	}
	if (tag == IDANIM) {
		anim = D6calloc(1, sizeof(*anim));
		if (!anim)
			D6Err("ERROR: Load_Anim() anim Malloc Error");
		anim->textures = NULL;
		anim->spans = NULL;
		g_EFXRAM += sizeof(*anim);
		fread(&anim->nFrames, 4, 1, file);
		anim->bmps = D6malloc(anim->nFrames * sizeof(Bitmap));
		if (!anim->bmps)
			D6Err("ERROR: Load_Anim() anim->bmps Malloc Error");
		g_EFXRAM += anim->nFrames * sizeof(Bitmap);
		fread(&width, 4, 1, file);
		fread(&height, 4, 1, file);
		if (loadPalette) {
			anim->palette = D6malloc(sizeof(Pal16));
			fread(anim->palette, sizeof(Pal16), 1, file);
			g_EFXRAM += sizeof(Pal16);
			Pal16_SetRGBGamma(anim->palette, g_GammaVal);
			Pal16_ConvertRBGBits(anim->palette, gRGBBitsType);
		} else {
			anim->palette = NULL;
			fseek(file, sizeof(Pal16), SEEK_CUR);
		}
		for (i = 0; i < anim->nFrames; i++) {
			anim->bmps[i].size.width = width;
			anim->bmps[i].size.height = height;
			anim->bmps[i].surface = D6malloc(width * height);
			if (!anim->bmps[i].surface)
				D6Err("ERROR: Load_Anim() bmps[]->surface Malloc Error");
			g_EFXRAM += width * height;
			fread(anim->bmps[i].surface, anim->bmps[i].size.width, anim->bmps[i].size.height, file);
			anim->bmps[i].palette = anim->palette;
		}
		if (g_CardFlag && loadPalette)
			Card_Create_CA_AnimTextures(anim, scale);
		fclose(file);
	} else {
		fclose(file);
		anim = Anim_Compressed_Load(filename, loadPalette, scale);
	}
	return anim;
}

void Anim_Free(Anim *anim)
{
	int i;

	if (anim) {
		for (i = 0; i < anim->nFrames; i++) {
			if (anim->bmps && anim->bmps[i].surface)
				free(anim->bmps[i].surface);
			if (anim->spans) {
				if (anim->spans[i].offsets)
					free(anim->spans[i].offsets);
				if (anim->spans[i].surface)
					free(anim->spans[i].surface);
			}
		}
		if (anim->palette)
			free(anim->palette);
		if (anim->spans)
			free(anim->spans);
		if (anim->bmps)
			free(anim->bmps);
		if (g_CardFlag && anim->textures) {
			for (i = 0; i < anim->nFrames; i++)
				Card_FreeCardTexItems(&anim->textures[i]);
			free(anim->textures);
			anim->textures = NULL;
		}
		free(anim);
	}
}
