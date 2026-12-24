#ifndef WW_OLIST_H
#define WW_OLIST_H

#include "d6types.h"

#define OLIST_SIZE (96)
#define OLIST_CELL (8192)

void InitOList(void);
void AddOList(GraphObj *node, const float *position);
void RemOList(GraphObj *node, const float *position);
void OListXZ(const float *pos, int *x, int *z);
GraphObj *OListHeadXZ(int x, int z);
GraphObj *FindOListNext(GraphObj *node);

#endif
