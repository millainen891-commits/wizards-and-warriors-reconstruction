#ifndef WW_WINDOW_H
#define WW_WINDOW_H

#include "d6types.h"
#include "bitmap.h"
#include "rect.h"

#define MSGREQ_PLAIN (0)
#define MSGREQ_SPOKE (1)
#define MSGREQ_STATUS (2)

struct Window {
	Point pos;
	Bitmap savearea;
};

#endif
