#ifndef WW_SWCACHE_H
#define WW_SWCACHE_H

#include "d6types.h"
#include "pal16.h"

void swc_ActivateCache(int reload);
void swc_UnloadCache(void);
void swc_FlushCache(void);
void swc_FreeSpecificItem(CacheItem *p, int level);
void swc_AddSurfToCache(Texture *texture, Pal16 *palette, int facenum, int level, int mip, BSPFile *bsp);
void swc_ModSurfInCache(Texture *texture, Pal16 *palette, int facenum, int level, int mip, BSPFile *bsp);

#endif
