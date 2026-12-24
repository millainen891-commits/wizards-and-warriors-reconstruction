#include <stdlib.h>
#include <string.h>
#include "camera.h"
#include "d6spoke.h"
#include "frate.h"
#include "part_sys.h"
#include "trig.h"
#include "vector.h"
#include "screen.h"
#include "rain.h"

#define MAX_FLAKES (2048)
#define MAX_RAINDROPS (256)

vec3_t flake[MAX_FLAKES];
float flakeSize;

static int rainNumRGB = 0;

void FlakeSetSize(float size)
{
	flakeSize = size * 1024.0f;
}

float FlakeGetSize(void)
{
	return flakeSize;
}

void FlakeDraw(Canvas *canvas, Camera *camera, const vec3_t position)
{
	vec3_t local, screen;

	Camera_TransformVert(camera, position, local);
	if (local[2] >= 1.0f) {
		Particle_Project(camera, local, screen);
		FillParticleNoTrans(camera, screen, flakeSize, 255, gDefaultPal16);
	}
}

static u16 rainRGB[256];
Point rainDropPos[MAX_RAINDROPS];

void SnowDraw(Canvas *canvas, Camera *camera)
{
	int i;

	for (i = 0; i < MAX_FLAKES; i++)
		FlakeDraw(canvas, camera, flake[i]);
}

void SnowFini(void)
{
}

void SnowInit(void)
{
	int i;

	for (i = 0; i < MAX_FLAKES; i++) {
		flake[i][0] = rand() % 4096;
		flake[i][1] = rand() % 4096;
		flake[i][2] = rand() % 4096;
	}
	FlakeSetSize(1.5f);
}

extern int Random(int);

void SnowFall(const float *center)
{
	int i, j;
	int dx;
	int dy;
	int dz;

	for (i = 0; i < MAX_FLAKES; i++) {
		dx = rand() % 32 - 16;
		dy = -64 - rand() % 16;
		dz = rand() % 32 - 16;
		flake[i][0] += dx;
		flake[i][1] += dy;
		flake[i][2] += dz;
		for (j = 0; j < 3; j++) {
			while (center[j] - 2048.0f > flake[i][j])
				flake[i][j] += 4096.0f;
			while (center[j] + 2048.0f < flake[i][j])
				flake[i][j] -= 4096.0f;
		}
	}
}

static int rainDropLen;

static int rainVelocity, rainVEL, rainSnow;

void RainSetVelocity(int rate)
{
	rainVEL = (int)(rate * 0.8);
	rainVelocity = rate * 250;
}

void RainSetDropLen(int length)
{
	rainDropLen = length;
}

short rainDropDist[MAX_RAINDROPS];
static Point rainVec;

void RainTrig(Camera *camera, int direction, int strength)
{
	vec3_t world, delta, view, end;
	vec2_t startScreen, endScreen;
	int speed = strength * 250;

	direction &= ANGLE_MASK;
	view[0] = 0;
	view[1] = 0;
	view[2] = 1024.0f;
	Camera_UnTransformVert(camera, view, world);
	delta[0] = speed * gCos[direction];
	delta[1] = rainVelocity;
	delta[2] = speed * gSin[direction];
	Vec3_Normalize(delta);
	if (rainSnow)
		Vec3_MulScalar(delta, 8.0f);
	else
		Vec3_MulScalar(delta, rainDropLen);
	Vec3_AddVec3(delta, world);
	Camera_TransformVert(camera, world, view);
	Camera_TransformVert(camera, delta, end);
	Camera_ProjectVert(camera, view, startScreen);
	Camera_ProjectVert(camera, end, endScreen);
	rainVec.x = (int)(endScreen[0] - startScreen[0]);
	rainVec.y = (int)(endScreen[1] - startScreen[1]);
}

void RainInit(int format)
{
	int i, blue, green, red;

	red = (format & 255) - '0';
	format >>= 8;
	green = (format & 255) - '0';
	format >>= 8;
	blue = (format & 255) - '0';
	rainNumRGB = 1 << (red + green + blue + 2) / 3;
	for (i = 0; i < rainNumRGB; i++) {
		u16 color;
		int value;

		color = 0;
		value = i >> ((red + green + blue + 2) / 3 - blue);
		color |= value;
		color <<= green;
		value = i >> ((red + green + blue + 2) / 3 - green);
		color |= value;
		color <<= red;
		value = i >> ((red + green + blue + 2) / 3 - red);
		color |= value;
		rainRGB[i] = color;
	}
	RainSetVelocity(48);
	RainSetDropLen(64);
	memset(rainDropPos, 0, sizeof(rainDropPos));
	SnowInit();
}

void RainFini(void)
{
}

void RainDraw(Canvas *canvas, Camera *camera, int direction, int strength,
	int count, int temperature, int velocity, int length)
{
	Point start, end;
	float brightness;
	int base, rate, color, i, width, height;

	width = WORLDVIEW_WIDTH;
	height = WORLDVIEW_HEIGHT;
	if (count > MAX_RAINDROPS)
		count = MAX_RAINDROPS;
	rainSnow = temperature < 32;
	if (rainSnow) {
		SnowFall(camera->position);
		SnowDraw(canvas, camera);
		return;
	}
	RainSetVelocity(velocity);
	RainSetDropLen(length);
	RainTrig(camera, direction, strength);
	brightness = 0.25 + (255 - gSkyColorPerc) * 0.15 / 128.0;
	if (brightness < 0.25f)
		brightness = 0.25f;
	else if (brightness > 0.4)
		brightness = 0.4f;
	base = (int)(rainNumRGB * brightness);
	brightness = (rainNumRGB / 32.0f) * 0.25;
	for (i = 0; i < count; i++) {
		if (!rainDropPos[i].x && !rainDropPos[i].y) {
			rainDropPos[i].x = Random(width) + WORLDVIEW_X;
			rainDropPos[i].y = Random(height);
			rainDropDist[i] = Random(24);
		}
		start.x = rainDropPos[i].x;
		start.y = rainDropPos[i].y;
		end.x = start.x - rainVec.x + rainVec.x * rainDropDist[i] / 32;
		end.y = start.y - rainVec.y + rainVec.y * rainDropDist[i] / 32;
		rate = rainVEL - rainDropDist[i];
		rainDropPos[i].x -= g_sysframetime * (rainVec.x * rate);
		rainDropPos[i].y -= g_sysframetime * (rainVec.y * rate);
		if (rainDropPos[i].x == start.x && rainDropPos[i].y == start.y) {
			rainDropPos[i].x = Random(width) + WORLDVIEW_X;
			rainDropPos[i].y = Random(height);
		}
		if (rainDropPos[i].x < WORLDVIEW_X || rainDropPos[i].x - rainVec.x < WORLDVIEW_X ||
		    rainDropPos[i].x > WORLDVIEW_RIGHT || rainDropPos[i].x - rainVec.x > WORLDVIEW_RIGHT ||
		    rainDropPos[i].y < WORLDVIEW_Y || rainDropPos[i].y - rainVec.y < WORLDVIEW_Y ||
		    rainDropPos[i].y > WORLDVIEW_BOTTOM || rainDropPos[i].y - rainVec.y > WORLDVIEW_BOTTOM) {
			rainDropPos[i].x = 0;
			rainDropPos[i].y = 0;
		}
		color = (int)(base - rainDropDist[i] * brightness);
		if (color < 0)
			color = 0;
		else if (color >= rainNumRGB)
			color = rainNumRGB - 1;
		Canvas_LineTranslucent(canvas, start, end, rainRGB[color]);
	}
}
