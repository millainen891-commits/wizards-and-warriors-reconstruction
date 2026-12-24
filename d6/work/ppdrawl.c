#include <stdio.h>
#include <stdlib.h>
#include "graphobj.h"
#include "ppdrawl.h"
#include "alpha.h"
#include "cardctrl.h"
#include "d6glob.h"
#include "mpoly.h"
#include "msgreq.h"
#include "spelleff.h"

typedef int (*Comparator)(const void *, const void *);

PPDraw g_PPDrawList[MAX_PPDRAW];
int g_iPPDrawListSize = 0;
static int s_PostFogListNum = 0;
static PPDraw *s_PostFogList[MAX_PPDRAW];
void *gSavePDATAPointer[MAX_PPDRAW];

void VerifyPPDrawListPDATA(int tag)
{
	int i, j, found;
	char message[256];

	for (i = 0; i < g_iPPDrawListSize; i++) {
		found = 0;
		for (j = 0; j < g_iPPDrawListSize && !found; j++)
			if (gSavePDATAPointer[i] == g_PPDrawList[j].pData)
				found = 1;
		if (!found) {
			sprintf(message, "ERR@%d PPDRAWLIST#%d BAD PDATA", tag, i);
			D6Debug(message, 1);
		}
	}
}

void AddToPPDrawList(void *pData, int type, vec3_t position, i16 flags)
{
	if (g_iPPDrawListSize < MAX_PPDRAW) {
		gSavePDATAPointer[g_iPPDrawListSize] = pData;
		g_PPDrawList[g_iPPDrawListSize].pData = pData;
		g_PPDrawList[g_iPPDrawListSize].type = type;
		VectorCopy(position, g_PPDrawList[g_iPPDrawListSize].position);
		g_PPDrawList[g_iPPDrawListSize].flags = flags;
		g_iPPDrawListSize++;
	}
}

int PPDrawListComparePC(PPDraw *a, PPDraw *b)
{
	GraphObj *left, *right;
	int i, j;

	if (a->type == PPDRAW_PART && b->type == PPDRAW_PART) {
		left = ((PPPartData *)a->pData)->object;
		right = ((PPPartData *)b->pData)->object;
		i = left->objID;
		j = right->objID;
		if ((i & OBJID_MONSTER) && (j & OBJID_MONSTER)) {
			i &= OBJID_INDEX;
			j &= OBJID_INDEX;
			if (i >= 0 && j >= 0 && i < MAX_PC && j < MAX_PC && pc[i].orderOps.banner == pc[j].orderOps.banner) {
				if (GraphObj_GetTL(left) < GraphObj_GetTL(right))
					return -1;
				if (GraphObj_GetTL(left) > GraphObj_GetTL(right))
					return 1;
				return i < j ? 1 : -1;
			}
		}
	}
	return 0;
}

int PPDrawListCompare(PPDraw *a, PPDraw *b)
{
	if (a->position[2] > b->position[2])
		return 1;
	if (a->position[2] < b->position[2])
		return -1;
	return 0;
}

void ClearPPDrawList(void)
{
	g_iPPDrawListSize = 0;
	s_PostFogListNum = 0;
	g_TLModelStoreToPostDrawList = 1;
	g_TLSpriteStoreToPostDrawList = 1;
}

void FlushPPDrawList(int deferred)
{
	int i, j;
	PPDraw *entry;
	PPPartData *part;
	PPSpriteData *sprite;
	PPAlphaData *alpha;

	g_TLModelStoreToPostDrawList = 0;
	g_TLSpriteStoreToPostDrawList = 0;
	if (!deferred) {
		s_PostFogListNum = 0;
		qsort(g_PPDrawList, g_iPPDrawListSize, sizeof(PPDraw), (Comparator)PPDrawListCompare);
		qsort(g_PPDrawList, g_iPPDrawListSize, sizeof(PPDraw), (Comparator)PPDrawListComparePC);
		for (i = 0; i < g_iPPDrawListSize; i++) {
			if (!g_PPDrawList[i].pData)
				continue;
			switch (g_PPDrawList[i].type) {
			case PPDRAW_ALPHA:
				s_PostFogList[s_PostFogListNum++] = &g_PPDrawList[i];
				break;
			case PPDRAW_SPRITE:
				s_PostFogList[s_PostFogListNum++] = &g_PPDrawList[i];
				break;
			case PPDRAW_PART:
			case PPDRAW_HALFTRANS:
				gCurGraphObj = ((PPPartData *)g_PPDrawList[i].pData)->object;
				if (g_CardFlag && g_NumModSel < MAX_MODSEL && gCurGraphObj) {
					s_ms = &g_ModSelList[g_NumModSel++];
					s_ms->model = gCurGraphObj;
					for (j = 0; j < 3; j++) {
						s_ms->low[j] = 9999999.0f;
						s_ms->high[j] = -999999.0f;
					}
				}
				if (g_PPDrawList[i].type == PPDRAW_HALFTRANS) {
					g_bHalfTrans = 1;
					g_iHalfTransType = 1;
				}
				part = g_PPDrawList[i].pData;
				Part_Draw(part->part, part->camera, part->object, part->clip);
				g_bHalfTrans = 0;
				if (g_CardFlag)
					s_ms = NULL;
				break;
			}
		}
	} else {
		for (i = 0; i < s_PostFogListNum; i++) {
			entry = s_PostFogList[i];
			if (!entry->pData)
				continue;
			switch (entry->type) {
			case PPDRAW_ALPHA:
				if (entry->flags & PPDRAWF_FIXEDSIZE) {
					alpha = entry->pData;
					Alpha_DisplaySpriteFixedSize(alpha->alpha, alpha->camera,
					    entry->position, alpha->width, alpha->height);
				} else {
					alpha = entry->pData;
					Alpha_DisplaySprite(alpha->alpha, alpha->camera,
					    entry->position, alpha->width, alpha->height);
				}
				break;
			case PPDRAW_SPRITE:
				if (g_CardFlag)
					s_vTex = ((PPSpriteData *)entry->pData)->texture;
				sprite = entry->pData;
				drawSprite(entry->position, sprite->bitmap, sprite->width, sprite->height,
				    sprite->camera, sprite->mode, sprite->alpha);
				break;
			}
		}
		for (i = 0; i < g_iPPDrawListSize; i++) {
			if (g_PPDrawList[i].pData) {
				free(g_PPDrawList[i].pData);
				g_PPDrawList[i].pData = NULL;
			}
		}
		s_PostFogListNum = 0;
		g_iPPDrawListSize = 0;
		g_TLModelStoreToPostDrawList = 1;
		g_TLSpriteStoreToPostDrawList = 1;
	}
}
