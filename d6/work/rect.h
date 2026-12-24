#ifndef WW_RECT_H
#define WW_RECT_H

typedef struct {
	int x;
	int y;
} Point;

typedef struct {
	int width;
	int height;
} Size;

typedef struct {
	int top;
	int left;
	int bottom;
	int right;
} Rect;

typedef struct {
	Point pos;
	Size size;
} Area;

#endif
