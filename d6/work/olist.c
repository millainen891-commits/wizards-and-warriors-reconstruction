#include <stdio.h>
#include "graphobj.h"
#include "d6glob.h"
#include "msgreq.h"
#include "winmain.h"
#include "olist.h"

GraphObj *oListHead[OLIST_SIZE][OLIST_SIZE];

void InitOList(void)
{
	int x, z;

	for (x = 0; x < OLIST_SIZE; x++)
		for (z = 0; z < OLIST_SIZE; z++)
			oListHead[x][z] = 0;
}

void AddOList(GraphObj *node, const float *position)
{
	int x = position[0] / OLIST_CELL;
	int z = position[2] / OLIST_CELL;

	if (x < 0 || x >= OLIST_SIZE || z < 0 || z >= OLIST_SIZE) {
		sprintf(zStr, "DEEP6: ADDOLIST BOUND ERROR X:%d Z:%d", x, z);
		D6Err(zStr);
	}
	if (!node)
		D6Err("DEEP6: ADDOLIST NULL GOBJ!");
	if (node->oNext || node->oPrev) {
		sprintf(zStr, "DEEP6: ADDOLIST OBJID:%d NOT REMOVED!", node->objID);
		D6Debug(zStr, 1);
	}
	node->oPrev = 0;
	node->oNext = oListHead[x][z];
	if (node->oNext)
		node->oNext->oPrev = node;
	oListHead[x][z] = node;
}

void RemOList(GraphObj *node, const float *position)
{
	int x = position[0] / OLIST_CELL;
	int z = position[2] / OLIST_CELL;

	if (x < 0 || x >= OLIST_SIZE || z < 0 || z >= OLIST_SIZE) {
		sprintf(zStr, "DEEP6: REMOLIST BOUND ERROR X:%d Z:%d", x, z);
		D6Err(zStr);
	}
	if (oListHead[x][z] == node)
		oListHead[x][z] = node->oNext;
	if (node->oPrev)
		node->oPrev->oNext = node->oNext;
	if (node->oNext)
		node->oNext->oPrev = node->oPrev;
	node->oPrev = 0;
	node->oNext = 0;
}

void OListXZ(const float *pos, int *x, int *z)
{
	*x = pos[0] / OLIST_CELL;
	*z = pos[2] / OLIST_CELL;
	if (*x < 0 || *x >= OLIST_SIZE || *z < 0 || *z >= OLIST_SIZE)
		D6Err("DEEP6: OLISTXZ() BOUND ERROR!");
}

GraphObj *OListHeadXZ(int x, int z)
{
	if (x < 0 || x >= OLIST_SIZE || z < 0 || z >= OLIST_SIZE)
		D6Err("DEEP6: OLISTHEADXZ() BOUND ERROR!");
	return oListHead[x][z];
}

GraphObj *FindOListHead(const float *pos)
{
	int x = pos[0] / OLIST_CELL;
	int z = pos[2] / OLIST_CELL;

	if (x < 0 || x >= OLIST_SIZE || z < 0 || z >= OLIST_SIZE)
		D6Err("DEEP6: FINDOLISTHEAD() BOUND ERROR!");
	return oListHead[x][z];
}

GraphObj *FindOListNext(GraphObj *node)
{
	return node->oNext;
}
