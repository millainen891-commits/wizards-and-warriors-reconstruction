#include <stdlib.h>
#include <string.h>
#include "cardctrl.h"
#include "d6alloc.h"
#include "globals.h"
#include "terrain.h"
#include "swcache.h"

#define SURFCACHE_SIZE (512)
#define NUM_CACHE512 (8)
#define NUM_CACHE256 (64)
#define NUM_CACHE128 (128)
#define NUM_CACHE64 (256)
#define NUM_CACHE32 (512)

static int s_nLightStep_L, s_nLight_L, s_nLight_R;

typedef struct {
	CacheItem *free_head[CACHELEVELS];
	CacheItem *active_head[CACHELEVELS];
	CacheItem *active_tail[CACHELEVELS];
	int count[CACHELEVELS];
} SurfaceCache;

static BSPFile *s_pBsp = NULL;
static LightMap *s_pFaceLight = NULL;
static dface_t *s_pFace = NULL;
static SurfaceCache s_SurfCache;

void swc_CreateCache(void)
{
	int i, j, size;
	CacheItem *p, *prev;

	memset(&s_SurfCache, 0, sizeof(s_SurfCache));

	s_SurfCache.free_head[0] = D6malloc(NUM_CACHE512 * sizeof(CacheItem));
	s_SurfCache.free_head[1] = D6malloc(NUM_CACHE256 * sizeof(CacheItem));
	s_SurfCache.free_head[2] = D6malloc(NUM_CACHE128 * sizeof(CacheItem));
	s_SurfCache.free_head[3] = D6malloc(NUM_CACHE64 * sizeof(CacheItem));
	s_SurfCache.free_head[4] = D6malloc(NUM_CACHE32 * sizeof(CacheItem));
	s_SurfCache.count[0] = NUM_CACHE512;
	s_SurfCache.count[1] = NUM_CACHE256;
	s_SurfCache.count[2] = NUM_CACHE128;
	s_SurfCache.count[3] = NUM_CACHE64;
	s_SurfCache.count[4] = NUM_CACHE32;
	s_SurfCache.active_head[0] = s_SurfCache.active_tail[0] = NULL;
	s_SurfCache.active_head[1] = s_SurfCache.active_tail[1] = NULL;
	s_SurfCache.active_head[2] = s_SurfCache.active_tail[2] = NULL;
	s_SurfCache.active_head[3] = s_SurfCache.active_tail[3] = NULL;
	s_SurfCache.active_head[4] = s_SurfCache.active_tail[4] = NULL;

	size = SURFCACHE_SIZE;
	for (i = 0; i < CACHELEVELS; i++) {
		prev = NULL;
		for (j = 0; j < s_SurfCache.count[i]; j++) {
			p = &s_SurfCache.free_head[i][j];
			if (prev)
				prev->next = p;
			p->prev = prev;
			p->pixels = D6malloc(size * size * 2);
			if (!p->pixels)
				p->pixels = NULL;
			p->texture = NULL;
			p->bitmap = NULL;
			p->lightmap = NULL;
			p->mip = 0;
			prev = p;
		}
		p->next = NULL;
		size /= 2;
	}
}

void swc_ActivateCache(int reload)
{
	int i;
	BSPFile *bsp;
	char name[1024];

	if (g_cacheactive || g_CardFlag)
		return;

	swc_CreateCache();
	if (reload) {
		for (i = 0; i < bspListN; i++) {
			bsp = bspListBSP[i];
			if (bsp && !bsp->light_flag) {
				bsp->light_data = NULL;
				bsp->surface_lights = NULL;
				bsp->light_data_size = 0;
				bsp->num_surface_lights = 0;
				strcpy(name, bsp->filename);
				BSP_LoadSWSurfLight(bsp, name);
			}
		}
	}

	g_cacheactive = 1;
}

void swc_UnloadCache(void)
{
	int i;
	CacheItem *p;
	BSPFile *bsp;

	if (!g_cacheactive || g_CardFlag)
		return;

	swc_FlushCache();
	for (i = 0; i < CACHELEVELS; i++) {
		for (p = s_SurfCache.free_head[i]; p; p = p->next) {
			free(p->pixels);
			p->pixels = NULL;
		}
	}
	free(s_SurfCache.free_head[0]);
	free(s_SurfCache.free_head[1]);
	free(s_SurfCache.free_head[2]);
	free(s_SurfCache.free_head[3]);
	free(s_SurfCache.free_head[4]);

	for (i = 0; i < bspListN; i++) {
		bsp = bspListBSP[i];
		if (bsp) {
			free(bsp->light_data);
			bsp->light_data = NULL;
			free(bsp->surface_lights);
			bsp->surface_lights = NULL;
			bsp->light_data_size = 0;
			bsp->light_flag = 0;
			bsp->num_surface_lights = 0;
		}
	}

	g_cacheactive = 0;
}

void swc_FreeCacheItem(int level)
{
	CacheItem *p;

	if (!s_SurfCache.active_head[level])
		return;

	p = s_SurfCache.active_head[level];
	s_SurfCache.active_head[level] = p->next;
	if (s_SurfCache.active_head[level])
		s_SurfCache.active_head[level]->prev = NULL;
	else
		s_SurfCache.active_tail[level] = NULL;
	if (p->lightmap)
		p->lightmap->cache[level] = NULL;

	p->prev = NULL;
	p->next = s_SurfCache.free_head[level];
	s_SurfCache.free_head[level] = p;
}

static u16 *s_pDest;
static int s_nDestInc;
static u8 *s_pSrc;
static int s_nLightStep_R;

void swc_FlushCache(void)
{
	int level;
	CacheItem *p;

	for (level = 0; level < CACHELEVELS; level++) {
		while (s_SurfCache.active_head[level]) {
			p = s_SurfCache.active_head[level];
			s_SurfCache.active_head[level] = p->next;
			if (s_SurfCache.active_head[level])
				s_SurfCache.active_head[level]->prev = NULL;
			else
				s_SurfCache.active_tail[level] = NULL;
			if (p->texture)
				p->texture->cache[level] = NULL;
			if (p->bitmap)
				p->bitmap->cache = NULL;
			if (p->lightmap)
				p->lightmap->cache[level] = NULL;

			p->texture = NULL;
			p->bitmap = NULL;
			p->lightmap = NULL;
			p->mip = 0;
			p->prev = NULL;
			p->next = s_SurfCache.free_head[level];
			s_SurfCache.free_head[level] = p;
		}
	}
}

void swc_FreeSpecificItem(CacheItem *p, int level)
{
	if (!s_SurfCache.active_head[level])
		return;

	if (!p->prev)
		s_SurfCache.active_head[level] = p->next;
	else
		p->prev->next = p->next;
	if (!p->next)
		s_SurfCache.active_tail[level] = p->prev;
	else
		p->next->prev = p->prev;
	if (p->lightmap)
		p->lightmap->cache[level] = NULL;

	p->prev = NULL;
	p->next = s_SurfCache.free_head[level];
	s_SurfCache.free_head[level] = p;
}

CacheItem *swc_AllocCacheItem(int level)
{
	CacheItem *p;

	if (!s_SurfCache.free_head[level])
		return NULL;

	p = s_SurfCache.free_head[level];
	s_SurfCache.free_head[level] = p->next;
	if (s_SurfCache.free_head[level])
		s_SurfCache.free_head[level]->prev = NULL;

	p->next = NULL;
	p->prev = s_SurfCache.active_tail[level];
	s_SurfCache.active_tail[level] = p;
	if (!p->prev)
		s_SurfCache.active_head[level] = p;
	else
		p->prev->next = p;
	return p;
}

void SetMip0_LightBlocks(Texture *texture, Pal16 *palette, int level, u16 *pixels)
{
	int x, y, bx, by, u_start, v_start, u, v, light, lightstep, x_offset;
	int y_offset;
	u8 pix, *sample;
	texinfo_t *tex;
	u16 *row;

	s_nDestInc = SURFCACHE_SIZE >> level;
	tex = &s_pBsp->texinfo[s_pFace->texinfo];
	u_start = (int)tex->vecs[0][3] + s_pFaceLight->texmins[0] * 2;
	v_start = (int)tex->vecs[1][3] + s_pFaceLight->texmins[1] * 2;
	u_start &= 127;
	v_start &= 127;

	for (by = 0; by < s_pFaceLight->height - 1; by++) {
		y_offset = by * 64;
		v = (v_start + y_offset) & 127;
		row = pixels + y_offset * s_nDestInc;
		sample = (u8 *)s_pFaceLight->samples + s_pFaceLight->width * by;

		for (bx = 0; bx < s_pFaceLight->width - 1; bx++, sample++) {
			x_offset = bx * 64;
			u = (u_start + x_offset) & 127;
			s_pDest = row + x_offset;
			s_pSrc = texture->mips[0] + v * 128;

			s_nLight_L = sample[0];
			s_nLight_R = sample[1];
			s_nLightStep_L = sample[s_pFaceLight->width] - s_nLight_L;
			s_nLightStep_R = sample[s_pFaceLight->width + 1] - s_nLight_R;
			s_nLight_L <<= 12;
			s_nLight_R <<= 12;
			s_nLightStep_L *= 64;
			s_nLightStep_R *= 64;

			for (y = 0; y < 64; y++) {
				lightstep = s_nLight_R - s_nLight_L;
				lightstep >>= 6;
				light = s_nLight_L;
				for (x = 0; x < 64; x++) {
					pix = s_pSrc[(u + x) & 127];
					s_pDest[x] = palette->shade[light >> 12][pix];
					light += lightstep;
				}
				s_pDest += s_nDestInc;
				s_pSrc = texture->mips[0] + ((y + v) & 127) * 128;
				s_nLight_R += s_nLightStep_R;
				s_nLight_L += s_nLightStep_L;
			}
		}
	}
}

void SetMip1_LightBlocks(Texture *texture, Pal16 *palette, int level, u16 *pixels)
{
	int x, y, bx, by, u_start, v_start, u, v, light, lightstep, x_offset;
	int y_offset, pitch;
	u8 *sample, pix;
	texinfo_t *tex;
	u16 *row;

	s_nDestInc = SURFCACHE_SIZE >> level;
	tex = &s_pBsp->texinfo[s_pFace->texinfo];
	u_start = (int)(tex->vecs[0][3] * 0.5) + s_pFaceLight->texmins[0];
	v_start = (int)(tex->vecs[1][3] * 0.5) + s_pFaceLight->texmins[1];
	u_start &= 63;
	v_start &= 63;
	pitch = s_nDestInc;

	for (by = 0; by < s_pFaceLight->height - 1; by++) {
		y_offset = by * 32;
		v = (v_start + y_offset) & 63;
		row = pixels + y_offset * pitch;
		sample = (u8 *)s_pFaceLight->samples + s_pFaceLight->width * by;

		for (bx = 0; bx < s_pFaceLight->width - 1; bx++, sample++) {
			x_offset = bx * 32;
			u = (u_start + x_offset) & 63;
			s_pDest = row + x_offset;
			s_pSrc = texture->mips[1] + v * 64;

			s_nLight_L = sample[0];
			s_nLight_R = sample[1];
			s_nLightStep_L = sample[s_pFaceLight->width] - s_nLight_L;
			s_nLightStep_R = sample[s_pFaceLight->width + 1] - s_nLight_R;
			s_nLight_L <<= 12;
			s_nLight_R <<= 12;
			s_nLightStep_L *= 128;
			s_nLightStep_R *= 128;

			for (y = 0; y < 32; y++) {
				lightstep = s_nLight_R - s_nLight_L;
				lightstep >>= 5;
				light = s_nLight_L;
				for (x = 0; x < 32; x++) {
					pix = s_pSrc[(u + x) & 63];
					s_pDest[x] = palette->shade[light >> 12][pix];
					light += lightstep;
				}
				s_pDest += s_nDestInc;
				s_pSrc = texture->mips[1] + ((y + v) & 63) * 64;
				s_nLight_R += s_nLightStep_R;
				s_nLight_L += s_nLightStep_L;
			}
		}
	}
}

void SetMip2_LightBlocks(Texture *texture, Pal16 *palette, int level, u16 *pixels)
{
	int x, y, bx, by, u_start, v_start, u, v, light, lightstep, x_offset;
	int y_offset, pitch;
	u8 pix, *sample;
	texinfo_t *tex;
	u16 *row;

	s_nDestInc = SURFCACHE_SIZE >> level;
	tex = &s_pBsp->texinfo[s_pFace->texinfo];
	u_start = (int)(tex->vecs[0][3] * 0.25) + (s_pFaceLight->texmins[0] >> 1);
	v_start = (int)(tex->vecs[1][3] * 0.25) + (s_pFaceLight->texmins[1] >> 1);
	u_start &= 31;
	v_start &= 31;
	pitch = s_nDestInc;

	for (by = 0; by < s_pFaceLight->height - 1; by++) {
		y_offset = by * 16;
		v = (v_start + y_offset) & 31;
		row = pixels + y_offset * pitch;
		sample = (u8 *)s_pFaceLight->samples + s_pFaceLight->width * by;

		for (bx = 0; bx < s_pFaceLight->width - 1; bx++, sample++) {
			x_offset = bx * 16;
			u = (u_start + x_offset) & 31;
			s_pDest = row + x_offset;
			s_pSrc = texture->mips[2] + v * 32;

			s_nLight_L = sample[0];
			s_nLight_R = sample[1];
			s_nLightStep_L = sample[s_pFaceLight->width] - s_nLight_L;
			s_nLightStep_R = sample[s_pFaceLight->width + 1] - s_nLight_R;
			s_nLight_L <<= 12;
			s_nLight_R <<= 12;
			s_nLightStep_L *= 256;
			s_nLightStep_R *= 256;

			for (y = 0; y < 16; y++) {
				lightstep = s_nLight_R - s_nLight_L;
				lightstep >>= 4;
				light = s_nLight_L;
				for (x = 0; x < 16; x++) {
					pix = s_pSrc[(u + x) & 31];
					s_pDest[x] = palette->shade[light >> 12][pix];
					light += lightstep;
				}
				s_pDest += s_nDestInc;
				s_pSrc = texture->mips[2] + ((y + v) & 31) * 32;
				s_nLight_R += s_nLightStep_R;
				s_nLight_L += s_nLightStep_L;
			}
		}
	}
}

void SetMip3_LightBlocks(Texture *texture, Pal16 *palette, int level, u16 *pixels)
{
	int x, y, bx, by, u_start, v_start, u, v, light, lightstep, x_offset;
	int y_offset, pitch;
	u8 pix, *sample;
	texinfo_t *tex;
	u16 *row;

	s_nDestInc = SURFCACHE_SIZE >> level;
	tex = &s_pBsp->texinfo[s_pFace->texinfo];
	u_start = (int)(tex->vecs[0][3] * 0.125) + (s_pFaceLight->texmins[0] >> 2);
	v_start = (int)(tex->vecs[1][3] * 0.125) + (s_pFaceLight->texmins[1] >> 2);
	u_start &= 15;
	v_start &= 15;
	pitch = s_nDestInc;

	for (by = 0; by < s_pFaceLight->height - 1; by++) {
		y_offset = by * 8;
		v = (v_start + y_offset) & 15;
		row = pixels + y_offset * pitch;
		sample = (u8 *)s_pFaceLight->samples + s_pFaceLight->width * by;

		for (bx = 0; bx < s_pFaceLight->width - 1; bx++, sample++) {
			x_offset = bx * 8;
			u = (u_start + x_offset) & 15;
			s_pDest = row + x_offset;
			s_pSrc = texture->mips[3] + v * 16;

			s_nLight_L = sample[0];
			s_nLight_R = sample[1];
			s_nLightStep_L = sample[s_pFaceLight->width] - s_nLight_L;
			s_nLightStep_R = sample[s_pFaceLight->width + 1] - s_nLight_R;
			s_nLight_L <<= 8;
			s_nLight_R <<= 8;
			s_nLightStep_L *= 32;
			s_nLightStep_R *= 32;

			for (y = 0; y < 8; y++) {
				lightstep = s_nLight_R - s_nLight_L;
				lightstep >>= 3;
				light = s_nLight_L;
				for (x = 0; x < 8; x++) {
					pix = s_pSrc[(u + x) & 15];
					s_pDest[x] = palette->shade[light >> 8][pix];
					light += lightstep;
				}
				s_pDest += s_nDestInc;
				s_pSrc = texture->mips[3] + ((y + v) & 15) * 16;
				s_nLight_R += s_nLightStep_R;
				s_nLight_L += s_nLightStep_L;
			}
		}
	}
}

void swc_AddSurfToCache(Texture *texture, Pal16 *palette, int facenum, int level, int mip, BSPFile *bsp)
{
	CacheItem *p;

	s_pBsp = bsp;
	s_pFaceLight = &bsp->surface_lights[facenum];
	s_pFace = &bsp->dfaces[facenum];
	if (s_pFaceLight->cache[level])
		return;

	if (!s_SurfCache.free_head[level])
		swc_FreeCacheItem(level);
	p = swc_AllocCacheItem(level);
	p->lightmap = s_pFaceLight;
	s_pFaceLight->cache[level] = p;
	p->mip = mip;

	switch (mip) {
	case 3:
		SetMip3_LightBlocks(texture, palette, level, p->pixels);
		break;
	case 2:
		SetMip2_LightBlocks(texture, palette, level, p->pixels);
		break;
	case 1:
		SetMip1_LightBlocks(texture, palette, level, p->pixels);
		break;
	case 0:
		SetMip0_LightBlocks(texture, palette, level, p->pixels);
		break;
	}
}

void swc_ModSurfInCache(Texture *texture, Pal16 *palette, int facenum, int level, int mip, BSPFile *bsp)
{
	CacheItem *p;

	s_pBsp = bsp;
	s_pFaceLight = &bsp->surface_lights[facenum];
	s_pFace = &bsp->dfaces[facenum];
	if (!s_pFaceLight->cache[level])
		return;

	p = s_pFaceLight->cache[level];
	p->mip = mip;

	switch (mip) {
	case 3:
		SetMip3_LightBlocks(texture, palette, level, p->pixels);
		break;
	case 2:
		SetMip2_LightBlocks(texture, palette, level, p->pixels);
		break;
	case 1:
		SetMip1_LightBlocks(texture, palette, level, p->pixels);
		break;
	case 0:
		SetMip0_LightBlocks(texture, palette, level, p->pixels);
		break;
	}
}
