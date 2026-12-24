#ifndef WW_TEXTURE_H
#define WW_TEXTURE_H

#include "d6types.h"
#include "pal16.h"
#include "bitmap.h"
#include "mathlib.h"
#include "d6const.h"

#define MIPTEX_SIZE (128)
#define CACHELEVELS (5)

#define SYSWAT_WATER (0)
#define SYSWAT_LAVA (1)

#define MAX_TWADPALETTES (512)
#define MAX_TWADTEXTURES (1024)
#define TWAD_MIPMAPS (-666)

struct Texture {
	char name[64];
	i16 palette;
	Size size;
	u8 *mips[MIPLEVELS];
	CacheItem *cache[MIPLEVELS];
	CardTexture *mipmap[MIPLEVELS];
	WorldSlot *slot;
};

struct TexWad {
	int palette_count;
	Pal16 *palettes[MAX_TWADPALETTES];
	int texture_count;
	Texture *textures[MAX_TWADTEXTURES];
};

struct CacheItem {
	CacheItem *next;
	CacheItem *prev;
	int mip;
	Texture *texture;
	Bitmap *bitmap;
	LightMap *lightmap;
	u16 *pixels;
};

void Tex_CalcGradients(const texinfo_t *tex, mat3_t out, Camera *camera, unsigned mip);
void Tex_CalcModelGradients(BSPFile *bsp, const texinfo_t *tex, mat3_t out, Camera *camera, const dmodel_t
	*model, unsigned mip);
int GetMipLevel(float scale);
void CalcMipDists(Camera *camera);
void CalcSCMipDists(Camera *camera);

#endif
