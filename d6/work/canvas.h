#ifndef WW_CANVAS_H
#define WW_CANVAS_H

#include "d6types.h"
#include "rect.h"

typedef struct {
	Size size;
	float floatWidth;
	float floatHeight;
	float halfWidth;
	float halfHeight;
	int pitch;
	Point pos;
	Rect clip;
	u8 *surface;
} Canvas;

Canvas *Canvas_Create16(Size size);
void Canvas_Clear(Canvas *This);
void Canvas_Pixel(Canvas *This, int x, int y, unsigned short color);
void SwapPoints(Point *a, Point *b);
void Canvas_LineTranslucent(Canvas *This, Point start, Point end, int rgb);
void Canvas_DoubleSize(Canvas *This, int x, int y, int width, int height);

#endif
