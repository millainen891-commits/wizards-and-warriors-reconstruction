#include <stdio.h>
#include <stddef.h>
#include "d6glob.h"
#include "terrain.h"
#include "winmain.h"
#include "bspcache.h"

#define MAX_CACHESIZE (0x300000)
#define MAX_CACHEDISTANCE (70000)

typedef struct {
	int active;
	u32 size;
	BSPFile *bsp;
	float distance;
} BSPCacheEntry;

u32 s_dwCacheSize = 0;
BSPCacheEntry BSPCacheList[MAX_TERRAIN_BSPS];

void bspCache_InitLists(void)
{
	int i;

	for (i = 0; i < MAX_TERRAIN_BSPS; i++) {
		BSPCacheList[i].active = 0;
		BSPCacheList[i].size = 0;
		BSPCacheList[i].bsp = NULL;
	}
	s_dwCacheSize = 0;
}

void bspCache_UpdateList(const vec3_t position)
{
	BSPCacheEntry *entry;
	int i;
	vec3_t delta;
	BSPFile *bsp;

	for (i = 0, entry = BSPCacheList; i < bspListN; i++, entry++) {
		bsp = bspListBSP[i];
		if (!bsp || !bsp->exterior) {
			entry->active = 0;
			entry->size = 0;
			entry->bsp = NULL;
			continue;
		}
		VectorSubtract(bsp->center, position, delta);
		delta[1] = 0;
		entry->distance = VectorMagnitude(delta);
		entry->distance -= bsp->radius;

		if (entry->distance <= 0 && !bsp->complete) {
			entry->active = 1;
			if (!CompleteBSPFile(bsp)) {
				sprintf(zStr, "DEEP6: Unable To Load BSP %s", bsp->filename);
				D6Err(zStr);
			}
			entry->size = bsp->cachesize;
			entry->bsp = bsp;
			s_dwCacheSize += entry->size;
		}
	}

	if (s_dwCacheSize > MAX_CACHESIZE) {
		for (i = 0, entry = BSPCacheList; i < bspListN; i++, entry++) {
			bsp = bspListBSP[i];
			if (bsp && bsp->exterior && entry->distance >= MAX_CACHEDISTANCE && bsp->complete == 1) {
				s_dwCacheSize -= entry->size;
				RevertBSPFile(bsp);
				entry->active = 0;
				entry->size = 0;
				entry->bsp = NULL;
			}
		}
	}
}
