#ifndef WW_BMI_H
#define WW_BMI_H

#include <windows.h>

typedef struct ScreenBMI {
	BITMAPINFOHEADER header;
	DWORD masks[3];
} ScreenBMI;

#endif
