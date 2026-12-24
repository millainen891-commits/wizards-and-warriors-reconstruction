#include <stddef.h>
#include <math.h>
#include "terrain.h"
#include "d6glob.h"
#include "rayterr.h"

float IXsy, IYsy, IYsx;

static float dx1, dy2, dy1;
int returnStatus;
float IXsx;
static float gRCcy;
Tile *gRCDestTile;
static float dx2;

static float gRCcx;

int XTileSight(u8 mask)
{
	Tile *tile = &gTerrain->tiles[((int)IXsy >> TILE_SHIFT) * gTerrain->width + ((int)IXsx >> TILE_SHIFT)];

	if (tile == gRCDestTile)
		return 1;
	if (tile->flags & mask)
		return -1;
	tile->wallStyle |= TILE_INSIGHT;
	return 0;
}

int YTileSight(u8 mask)
{
	Tile *tile = &gTerrain->tiles[((int)IYsy >> TILE_SHIFT) * gTerrain->width + ((int)IYsx >> TILE_SHIFT)];

	if (tile == gRCDestTile)
		return 1;
	if (tile->flags & mask)
		return -1;
	tile->wallStyle |= TILE_INSIGHT;
	return 0;
}

void RayTerr_InitCam(const vec3_t pos)
{
	gRCcx = pos[0];
	gRCcy = pos[2];
	dx1 = fmod(gRCcx, 1024.0);
	dy1 = fmod(gRCcy, 1024.0);
	dx2 = 1023.99 - fmod(gRCcx, 1024.0);
	if (dx2 < 0.0f)
		dx2 = 0.0f;
	dy2 = 1023.99 - fmod(gRCcy, 1024.0);
	if (dy2 < 0.0f)
		dy2 = 0.0f;
}

#define STEP_EAST(YSIGN) \
	IYsy YSIGN stepY; \
	IYsx += 1024.0

#define STEP_WEST(YSIGN) \
	IYsx -= 1024.0; \
	IYsy YSIGN stepY

#define TRACE_TILES(X_FIRST, Y_FIRST, XSIGN, YSIGN, XPAST, YPAST, XNEXT, STEP, MASK) \
	if (IXsx XPAST IYsx) \
		goto Y_FIRST; \
X_FIRST: \
	if (IXsx XPAST x || IXsy YPAST y) \
		return 1; \
	result = XTileSight(MASK); \
	if (result) \
		return result; \
	IXsx XSIGN stepX; \
	IXsy YSIGN 1024.0; \
	if (IXsx XNEXT IYsx) \
		goto X_FIRST; \
Y_FIRST: \
	if (IYsx XPAST x || IYsy YPAST y) \
		return 1; \
	result = YTileSight(MASK); \
	if (result) \
		return result; \
	STEP(YSIGN); \
	if (IYsy YPAST IXsy) \
		goto X_FIRST; \
	goto Y_FIRST

int RayTerr_RayCast(float x, float y)
{
	float deltaX, deltaY, slopeX, slopeY, stepX, stepY;
	int result;

	gRCDestTile = &gTerrain->tiles[((int)y >> TILE_SHIFT) * gTerrain->width + ((int)x >> TILE_SHIFT)];
	deltaX = fabs(x - gRCcx);
	deltaY = fabs(y - gRCcy);
	if (deltaX)
		slopeY = deltaY / deltaX;
	else
		slopeY = gTerrain->height << TILE_SHIFT;
	if (deltaY)
		slopeX = deltaX / deltaY;
	else
		slopeX = gTerrain->width << TILE_SHIFT;
	stepX = slopeX * 1024.0;
	stepY = slopeY * 1024.0;

	if (x > gRCcx) {
		if (y > gRCcy)
			goto northEast;
		goto southEast;
	} else {
		if (y < gRCcy)
			goto southWest;
		goto northWest;
	}

northEast:
	IXsy = gRCcy + dy2;
	IYsx = gRCcx + dx2;
	IYsy = gRCcy + dx2 * stepY / 1024.0;
	IXsx = gRCcx + dy2 * stepX / 1024.0;
	TRACE_TILES(northEastX, northEastY, +=, +=, >, >, <=, STEP_EAST, TILE_WALLS | TILE_NE);

southEast:
	IXsy = gRCcy - dy1;
	IYsx = gRCcx + dx2;
	IYsy = gRCcy - dx2 * stepY / 1024.0;
	IXsx = gRCcx + dy1 * stepX / 1024.0;
	TRACE_TILES(southEastX, southEastY, +=, -=, >, <, <=, STEP_EAST, TILE_WALLS | TILE_SE);

southWest:
	IXsy = gRCcy - dy1;
	IYsx = gRCcx - dx1;
	IYsy = gRCcy - dx1 * stepY / 1024.0;
	IXsx = gRCcx - dy1 * stepX / 1024.0;
	TRACE_TILES(southWestX, southWestY, -=, -=, <, <, >=, STEP_WEST, TILE_WALLS | TILE_SW);

northWest:
	IXsy = gRCcy + dy2;
	IYsx = gRCcx - dx1;
	IYsy = gRCcy + dx1 * stepY / 1024.0;
	IXsx = gRCcx - dy2 * stepX / 1024.0;
	TRACE_TILES(northWestX, northWestY, -=, +=, <, >, >=, STEP_WEST, TILE_WALLS | TILE_NW);
}
