#ifndef WW_POLYGON_H
#define WW_POLYGON_H

#include "d6types.h"

#define COMPLEX (2)

struct PointListHeader {
	int Length;
	Point *PointPtr;
};

#endif
