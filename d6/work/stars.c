#include <stdlib.h>
#include "camera.h"
#include "color.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "globals.h"
#include "menu.h"
#include "trig.h"
#include "wclock.h"
#include "screen.h"
#include "rgb16.h"
#include "stars.h"

static u8 starTwinkle[1024];
static u16 starRGB[256], starLight[1024];
static vec3_t starLoca[1024];
vec3_t gMoonVec, gSunVec;
int gMoonOrbit;

static int starNumRGB = 32;
static u32 StarsColorMax = 0xffffff, StarsColor = 0xffffff, StarsSkyColor = 0;
static float StarsBrightness = 1.0f;
extern int Random(int);
extern void StarsCreate(void);
extern void D6_Bitmap_ScaleStencilSunMoon555(Bmp16 *, int, int, int, int, Canvas *, int, int, int);
extern void D6_Bitmap_ScaleStencilSunMoon565(Bmp16 *, int, int, int, int, Canvas *, int, int, int);
extern void D6_Bitmap_FadeAlphaXDraw555(Bmp16 *, Bitmap *, int, int, int, int, Canvas *, int, int);
extern void D6_Bitmap_FadeAlphaXDraw565(Bmp16 *, Bitmap *, int, int, int, int, Canvas *, int, int);
extern void D6_Bitmap_ScaleFadeAlphaXDraw555(Bmp16 *, Bitmap *, int, int, int, int, Canvas *, int, int, int);
extern void D6_Bitmap_ScaleFadeAlphaXDraw565(Bmp16 *, Bitmap *, int, int, int, int, Canvas *, int, int, int);

void StarsSetColors(u32 sky, u32 maximum, float brightness)
{
	StarsColorMax = maximum;
	StarsSkyColor = sky;
	StarsBrightness = brightness;
	StarsColor = Color__Midpoint24(sky, maximum, brightness);
	Color__Gradient16(StarsSkyColor, StarsColor, starRGB, starNumRGB);
}

void StarsInit(u32 format)
{
	starNumRGB = 32;
	Color__Gradient16(StarsSkyColor, StarsColor, starRGB, starNumRGB);
	StarsCreate();
}

void StarsFini(void)
{
}

void RandomSphericalVector(float radius, vec3_t point)
{
	int a = Random(ANGLE_360);
	int b = Random(ANGLE_360);

	point[0] = gCos[a] * gCos[b] * radius;
	point[1] = gCos[a] * gSin[b] * radius;
	point[2] = gSin[a] * radius;
}

void StarsCreate(void)
{
	int i;

	for (i = 0; i < 1024; i++) {
		RandomSphericalVector(10240000000.0f, starLoca[i]);
		starLight[i] = rand() % starNumRGB;
	}
}

void StarsDraw(Canvas *canvas, Camera *camera)
{
	vec3_t view;
	vec2_t screen;
	int i, index, bottom;
	u16 color;

	if (StarsBrightness == 0.0f)
		return;
	bottom = canvas->clip.bottom;
	if (gD6StarHorizonClip < bottom)
		canvas->clip.bottom = gD6StarHorizonClip;
	for (i = 0; i < 1024; i++) {
		Camera_TransformVert(camera, starLoca[i], view);
		if (view[2] > 1.0f) {
			Camera_ProjectVert(camera, view, screen);
			index = Random(starNumRGB / 8) + starLight[i];
			if (index > starNumRGB - 1)
				index = starNumRGB - 1;
			color = starRGB[index];
			Canvas_Pixel(canvas, (int)screen[0], (int)screen[1], color);
		}
	}
	canvas->clip.bottom = bottom;
}

void StarsTwinkle(void)
{
	int i;

	for (i = 0; i < 1024; i++) {
		if (starTwinkle[i]) {
			if (!(rand() % 8))
				starTwinkle[i] = 0;
		} else if (!(rand() % 511)) {
			starTwinkle[i] = 1;
		}
	}
}

void SpaceSphericalVector(int a, int b, float radius, vec3_t point)
{
	point[0] = gCos[a] * gCos[b] * radius;
	point[1] = gCos[a] * gSin[b] * radius;
	point[2] = gSin[a] * radius;
}

void SetSunPosition(int time)
{
	int orbit = 0;
	int minutes;
	int angle;

	minutes = (time / 100) * 60 + time % 100;
	angle = 1280 + (minutes - 720) * 160 / 360;
	SpaceSphericalVector(orbit, angle % ANGLE_360, 10240000000.0f, gSunVec);
}

void SetMoonPosition(int time)
{
	int minutes = (time / 100) * 60 + time % 100;
	int orbit = 0;
	int angle;

	if (minutes < 720)
		minutes += 1440;
	angle = 1280 + (minutes - 1440) * 160 / 240;
	SpaceSphericalVector(orbit, angle % ANGLE_360, 10240000000.0f, gMoonVec);
}

void SunMoonDraw(Canvas *canvas, Camera *camera)
{
	vec3_t view;
	vec2_t screen;
	Point pos;
	int bottom;
	int w, h;
	int clip, srcY, remain;
	float ratio;

	SetSunPosition(gWorldClock);
	SetMoonPosition(gWorldClock);
	gMyClipL = gWorldView_x;
	gMyClipR = gWorldView_x + gWorldView_w;
	gMyClipT = gWorldView_y;
	bottom = gMyClipB = gWorldView_y + gWorldView_h;

	Camera_TransformVert(camera, gSunVec, view);
	if (view[2] > 1.0f) {
		Camera_ProjectVert(camera, view, screen);
		if (gWorldView_h != 374) {
			w = sunMap->size.width * gWorldView_h / 374;
			h = sunMap->size.height * gWorldView_h / 374;
			pos.x = (int)(screen[0] - w / 2);
			pos.y = (int)(screen[1] - h / 2);
			if (pos.y < gD6TreeHorizonTop) {
				if (pos.y < gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6StarHorizonClip)
						gMyClipB = gD6StarHorizonClip;
					if (gRGBBitsType == RGB_555)
						D6_Bitmap_ScaleAlphaXDraw555(sunMap, sunAlpha, canvas, pos.x, pos.y, w, h);
					else
						D6_Bitmap_ScaleAlphaXDraw565(sunMap, sunAlpha, canvas, pos.x, pos.y, w, h);
				}
				if (pos.y + h >= gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6TreeHorizonTop)
						gMyClipB = gD6TreeHorizonTop;
					clip = gD6StarHorizonClip - pos.y;
					if (clip < 0)
						clip = 0;
					ratio = (float)sunMap->size.height / h;
					srcY = (int)(clip * ratio);
					remain = (int)((sunMap->size.height - srcY) / ratio);
					if (gRGBBitsType == RGB_555)
						D6_Bitmap_ScaleFadeAlphaXDraw555(sunMap, sunAlpha, 0, srcY, w, remain,
						    canvas, pos.x, pos.y + clip, h);
					else
						D6_Bitmap_ScaleFadeAlphaXDraw565(sunMap, sunAlpha, 0, srcY, w, remain,
						    canvas, pos.x, pos.y + clip, h);
				}
			}
		} else {
			pos.x = (int)(screen[0] - sunMap->size.width / 2);
			pos.y = (int)(screen[1] - sunMap->size.height / 2);
			if (pos.y < gD6TreeHorizonTop) {
				if (pos.y < gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6StarHorizonClip)
						gMyClipB = gD6StarHorizonClip;
					if (gRGBBitsType == RGB_555)
						D6_Bitmap_AlphaXDraw555(sunMap, sunAlpha, canvas, pos);
					else
						D6_Bitmap_AlphaXDraw565(sunMap, sunAlpha, canvas, pos);
				}
				if (pos.y + sunMap->size.height >= gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6TreeHorizonTop)
						gMyClipB = gD6TreeHorizonTop;
					clip = gD6StarHorizonClip - pos.y;
					if (clip < 0)
						clip = 0;
					remain = sunMap->size.height - clip;
					if (gRGBBitsType == RGB_555)
						D6_Bitmap_FadeAlphaXDraw555(sunMap, sunAlpha, 0, clip, sunMap->size.width, remain,
						    canvas, pos.x, pos.y + clip);
					else
						D6_Bitmap_FadeAlphaXDraw565(sunMap, sunAlpha, 0, clip, sunMap->size.width, remain,
						    canvas, pos.x, pos.y + clip);
				}
			}
		}
	}

	Camera_TransformVert(camera, gMoonVec, view);
	if (view[2] > 1.0f) {
		Camera_ProjectVert(camera, view, screen);
		if (gWorldView_h != 374) {
			w = moonMap[0]->size.width * gWorldView_h / 374;
			h = moonMap[0]->size.height * gWorldView_h / 374;
			pos.x = (int)(screen[0] - w / 2);
			pos.y = (int)(screen[1] - h / 2);
			if (pos.y < gD6TreeHorizonTop) {
				if (pos.y < gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6StarHorizonClip)
						gMyClipB = gD6StarHorizonClip;
					D6_Bitmap_ScaleXDraw16(moonMap[0], canvas, pos.x, pos.y, w, h);
				}
				if (pos.y + h >= gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6TreeHorizonTop)
						gMyClipB = gD6TreeHorizonTop;
					clip = gD6StarHorizonClip - pos.y;
					if (clip < 0)
						clip = 0;
					ratio = (float)moonMap[0]->size.height / h;
					srcY = (int)(clip * ratio);
					remain = (int)((moonMap[0]->size.height - srcY) / ratio);
					if (gRGBBitsType == RGB_555)
						D6_Bitmap_ScaleStencilSunMoon555(moonMap[0], 0, srcY, w, remain,
						    canvas, pos.x, pos.y + clip, h);
					else
						D6_Bitmap_ScaleStencilSunMoon565(moonMap[0], 0, srcY, w, remain,
						    canvas, pos.x, pos.y + clip, h);
				}
			}
		} else {
			pos.x = (int)(screen[0] - moonMap[0]->size.width / 2);
			pos.y = (int)(screen[1] - moonMap[0]->size.height / 2);
			if (pos.y < gD6TreeHorizonTop) {
				if (pos.y < gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6StarHorizonClip)
						gMyClipB = gD6StarHorizonClip;
					D6_Bitmap_XDraw16(moonMap[0], canvas, pos);
				}
				if (pos.y + moonMap[0]->size.height >= gD6StarHorizonClip) {
					gMyClipB = bottom;
					if (gMyClipB > gD6TreeHorizonTop)
						gMyClipB = gD6TreeHorizonTop;
					clip = gD6StarHorizonClip - pos.y;
					if (clip < 0)
						clip = 0;
					remain = moonMap[0]->size.height - clip;
					if (gRGBBitsType == RGB_555)
						D6_Bitmap_StencilSunMoon555(moonMap[0], 0, clip, moonMap[0]->size.width, remain,
						    canvas, pos.x, pos.y + clip);
					else
						D6_Bitmap_StencilSunMoon565(moonMap[0], 0, clip, moonMap[0]->size.width, remain,
						    canvas, pos.x, pos.y + clip);
				}
			}
		}
	}

	gMyClipL = 0;
	gMyClipR = SCREEN_WIDTH;
	gMyClipT = 0;
	gMyClipB = SCREEN_HEIGHT;
}
