#ifndef WW_PPDRAWL_H
#define WW_PPDRAWL_H

#include "d6types.h"
#include "mathlib.h"

#define MAX_PPDRAW (2048)

#define PPDRAW_ALPHA (0)
#define PPDRAW_PART (1)
#define PPDRAW_SPRITE (2)
#define PPDRAW_HALFTRANS (3)

#define PPDRAWF_FIXEDSIZE (1)

struct PPDraw {
	void *pData;
	int type;
	vec3_t position;
	i16 flags;
};

struct PPAlphaData {
	Alpha *alpha;
	Camera *camera;
	float width;
	float height;
};

struct PPPartData {
	Part *part;
	Camera *camera;
	GraphObj *object;
	u8 clip;
};

struct PPSpriteData {
	Bitmap *bitmap;
	float width;
	float height;
	Camera *camera;
	int mode;
	CardTexture *texture;
	int alpha;
};

extern PPDraw g_PPDrawList[MAX_PPDRAW];

void AddToPPDrawList(void *pData, int type, vec3_t position, i16 flags);
void ClearPPDrawList(void);
void FlushPPDrawList(int deferred);

#endif
