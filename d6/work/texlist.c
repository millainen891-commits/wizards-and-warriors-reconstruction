#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cardctrl.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "fileutil.h"
#include "globals.h"
#include "msgreq.h"
#include "rpal.h"
#include "terrain.h"
#include "rgb16.h"
#include "texlist.h"

#define SLOT_ACTIVE (0x04000000)
#define SLOT_ALLOCATED (0x08000000)
#define SLOT_MASK (0x0f000000)

int g_mastertwadSize = 0;
int g_texlist[MAX_TWADTEXTURES];
static int s_bspid;
int *g_wadinfo;
static Texture *s_tmptex;
TexWad *g_mastertwad;
int g_texlistpal[MAX_TWADPALETTES];
static int s_palref[MAX_TWADPALETTES];
extern int g_mipmap;

void Texlist_Init(void)
{
	int i;

	g_mastertwad = D6malloc(sizeof *g_mastertwad);
	memset(g_mastertwad, 0, sizeof *g_mastertwad);
	for (i = 0; i < MAX_TWADTEXTURES; i++)
		g_texlist[i] = 0;
	for (i = 0; i < MAX_TWADPALETTES; i++) {
		g_texlistpal[i] = 0;
		s_palref[i] = 0;
	}
	s_tmptex = malloc(sizeof *s_tmptex);
	s_tmptex->mips[0] = malloc(MIPTEX_SIZE * MIPTEX_SIZE);
	s_tmptex->mips[1] = malloc((MIPTEX_SIZE / 2) * (MIPTEX_SIZE / 2));
	s_tmptex->mips[2] = malloc((MIPTEX_SIZE / 4) * (MIPTEX_SIZE / 4));
	s_tmptex->mips[3] = malloc((MIPTEX_SIZE / 8) * (MIPTEX_SIZE / 8));
	s_tmptex->cache[0] = NULL;
	s_tmptex->cache[1] = NULL;
	s_tmptex->cache[2] = NULL;
	s_tmptex->cache[3] = NULL;
	s_tmptex->slot = NULL;
	s_tmptex->size.width = s_tmptex->size.height = MIPTEX_SIZE;
	g_wadinfo = malloc(2 * sizeof *g_wadinfo);
	memset(g_wadinfo, 0, 2 * sizeof *g_wadinfo);
	g_mastertwadSize = 0;
}

void Texlist_Free(void)
{
	free(g_mastertwad);
	free(s_tmptex->mips[0]);
	free(s_tmptex->mips[1]);
	free(s_tmptex->mips[2]);
	free(s_tmptex->mips[3]);
	free(s_tmptex);
	g_mastertwad = NULL;
	g_mastertwadSize = 0;
}

int Texlist_TexCompare(u8 *first, u8 *second, int count)
{
	int i;

	for (i = 0; i < count; i++)
		if (first[i] != second[i])
			return 0;
	return 1;
}

int Texlist_FindPaletteSlot(Pal16 **out)
{
	int i, slot = -1;

	for (i = 0; i < MAX_TWADPALETTES; i++)
		if (!(g_texlistpal[i] & SLOT_ACTIVE)) {
			slot = i;
			break;
		}
	if (slot == -1) {
		sprintf(zStr, "Texlist_FindPaletteSlot: palid == -1");
		D6Debug(zStr, 1);
	}
	if (!(g_texlistpal[slot] & SLOT_ALLOCATED)) {
		g_mastertwad->palettes[slot] = malloc(sizeof(Pal16));
		g_texlistpal[slot] |= SLOT_ALLOCATED;
		g_mastertwadSize += sizeof(Pal16);
		g_mastertwad->palette_count++;
		g_wadinfo[1] += sizeof(Pal16);
	}
	g_texlistpal[slot] |= SLOT_ACTIVE;
	*out = g_mastertwad->palettes[slot];
	return slot;
}

int Texlist_FindTextureSlot(Texture **out, Texture *temp, int *duplicate, u8 *key)
{
	int i, size, slot = -1;

	*duplicate = 0;
	for (i = 0; i < g_mastertwad->texture_count; i++)
		if (g_texlist[i] & SLOT_ACTIVE)
			if (Texlist_TexCompare(g_mastertwad->textures[i]->mips[3], key, (MIPTEX_SIZE / 8) * (MIPTEX_SIZE / 8))) {
				slot = i;
				g_wadinfo[0]++;
				*duplicate = 1;
				break;
			}
	if (slot == -1)
		for (i = 0; i < MAX_TWADTEXTURES; i++)
			if (!(g_texlist[i] & SLOT_ACTIVE)) {
				slot = i;
				break;
			}
	if (slot == -1) {
		sprintf(zStr, "Texlist_FindTextureSlot: texid == -1");
		D6Debug(zStr, 1);
	}
	if (!(g_texlist[slot] & SLOT_ALLOCATED)) {
		g_mastertwad->textures[slot] = malloc(sizeof(Texture));
		memset(g_mastertwad->textures[slot], 0, sizeof(Texture));
		size = MIPTEX_SIZE * MIPTEX_SIZE;
		g_mastertwadSize += sizeof(Texture);
		g_wadinfo[1] += sizeof(Texture);
		for (i = 0; i < MIPLEVELS; i++) {
			g_mastertwad->textures[slot]->mips[i] = malloc(size);
			g_mastertwadSize += size;
			g_wadinfo[1] += size;
			size /= 4;
		}
		g_texlist[slot] |= SLOT_ALLOCATED;
		g_mastertwad->texture_count++;
	}
	g_texlist[slot] |= SLOT_ACTIVE;
	g_texlist[slot] |= 1U << s_bspid;
	*out = g_mastertwad->textures[slot];
	return slot;
}

static void Texlist_PrepareTexinfo(BSPFile *bsp)
{
	int i;
	texinfo_t *info = bsp->texinfo;

	for (i = 0; i < bsp->numtexinfo; i++, info++)
		info->flags = 0;
}

void Texlist_AssignFaceTex(BSPFile *bsp, int old_id, int new_id)
{
	int i;
	texinfo_t *info;

	for (i = 0; i < bsp->numtexinfo; i++) {
		info = &bsp->texinfo[i];
		if (info->miptex == MIPTEX_NONE || info->miptex < 0 || (info->miptex & MIPTEX_WATER) ||
		    (info->miptex & MIPTEX_LAVA))
			continue;
		if ((info->miptex & MIPTEX_INDEX) == old_id && !info->flags) {
			info->flags = 1;
			info->miptex = (info->miptex & ~MIPTEX_INDEX) | (new_id & MIPTEX_INDEX);
		}
	}
}

int Texlist_LoadBSPWadfile(BSPFile *bsp)
{
	char name[MAX_TWADTEXTURES];
	FILE *file;
	int i, j, palettes, textures, mips, duplicate, slot;
	Pal16 *palette;
	Texture *texture;

	if (bsp->wad)
		return 0;
	strcpy(name, bsp->filename);
	StripExtension(name);
	DefaultExtension(name, ".twd");
	file = fopen(name, "rb");
	if (!file)
		return 0;
	s_bspid = bsp->id;
	fread(&palettes, 4, 1, file);
	if (palettes == TWAD_MIPMAPS) {
		fread(&palettes, 4, 1, file);
		g_mipmap = 1;
		mips = MIPLEVELS;
	} else {
		g_mipmap = 0;
		mips = 1;
	}
	fread(&textures, 4, 1, file);
	for (i = 0; i < palettes; i++) {
		s_palref[i] = Texlist_FindPaletteSlot(&palette);
		fread(palette, sizeof(Pal16), 1, file);
		Pal16_SetRGBGamma(palette, g_GammaVal);
		if (gRGBBitsType != RGB_565)
			Pal16_ConvertRBGBits(palette, gRGBBitsType);
		RPal__Add(palette);
	}
	Texlist_PrepareTexinfo(bsp);
	for (i = 0; i < textures; i++) {
		fread(s_tmptex->name, 1, sizeof s_tmptex->name, file);
		fread(&s_tmptex->palette, sizeof(s_tmptex->palette), 1, file);
		s_tmptex->palette = s_palref[s_tmptex->palette];
		fread(&s_tmptex->size, sizeof(s_tmptex->size), 1, file);
		for (j = 0; j < mips; j++)
			fread(s_tmptex->mips[j], 1, (s_tmptex->size.width >> j) * (s_tmptex->size.height >> j), file);
		slot = Texlist_FindTextureSlot(&texture, s_tmptex, &duplicate, s_tmptex->mips[3]);
		Texlist_AssignFaceTex(bsp, i, slot);
		if (!duplicate) {
			texture->cache[0] = texture->cache[1] = texture->cache[2] = texture->cache[3] = NULL;
			texture->slot = NULL;
			strcpy(texture->name, s_tmptex->name);
			memcpy(&texture->palette, &s_tmptex->palette, sizeof(texture->palette));
			memcpy(&texture->size, &s_tmptex->size, sizeof(texture->size));
			for (j = 0; j < mips; j++)
				memcpy(texture->mips[j], s_tmptex->mips[j], (MIPTEX_SIZE >> j) * (MIPTEX_SIZE >> j));
		}
		g_texlistpal[texture->palette]++;
	}
	for (i = 0; i < palettes; i++)
		if (!(g_texlistpal[s_palref[i]] & SLOT_MASK))
			g_texlistpal[s_palref[i]] &= ~SLOT_ACTIVE;
	fclose(file);
	bsp->wad = g_mastertwad;
	bsp->mipmap = g_mipmap;
	return 1;
}

void Texlist_FreeBSPWadfile(BSPFile *bsp)
{
	int i, bit;

	if (!bsp->wad)
		return;
	bit = 1U << bsp->id;
	for (i = 0; i < g_mastertwad->texture_count; i++)
		if (g_texlist[i] & SLOT_ACTIVE) {
			g_texlist[i] &= ~bit;
			if (!(g_texlist[i] & ~SLOT_MASK)) {
				g_texlist[i] &= ~SLOT_ACTIVE;
				g_texlistpal[g_mastertwad->textures[i]->palette]--;
				if (!(g_texlistpal[g_mastertwad->textures[i]->palette] & ~SLOT_MASK))
					g_texlistpal[g_mastertwad->textures[i]->palette] &= ~SLOT_ACTIVE;
			}
		}
	bsp->wad = NULL;
}

void Texlist_Purge(void)
{
	int i, j;

	if (!g_mastertwad)
		return;
	for (i = 0; i < g_mastertwad->palette_count; i++) {
		free(g_mastertwad->palettes[i]);
		g_mastertwad->palettes[i] = NULL;
	}
	for (i = 0; i < g_mastertwad->texture_count; i++) {
		for (j = 0; j < MIPLEVELS; j++)
			if (g_mastertwad->textures[i]->mips[j]) {
				free(g_mastertwad->textures[i]->mips[j]);
				g_mastertwad->textures[i]->mips[j] = NULL;
			}
		if (g_CardFlag)
			Card_FreeWCacheSlot_BSP(g_mastertwad->textures[i]);
		free(g_mastertwad->textures[i]);
		g_mastertwad->textures[i] = NULL;
	}
	memset(g_mastertwad, 0, sizeof *g_mastertwad);
	for (i = 0; i < MAX_TWADTEXTURES; i++)
		g_texlist[i] = 0;
	for (i = 0; i < MAX_TWADPALETTES; i++) {
		g_texlistpal[i] = 0;
		s_palref[i] = 0;
	}
	for (i = 0; i < bspListN; i++)
		if (bspListBSP[i]) {
			bspListBSP[i]->wad = NULL;
			bspListBSP[i]->mipmap = 0;
		}
	memset(g_wadinfo, 0, 2 * sizeof *g_wadinfo);
	g_mastertwadSize = 0;
}
