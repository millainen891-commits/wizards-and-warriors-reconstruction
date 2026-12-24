#include "camera.h"
#include "d6glob.h"
#include "deep6.h"
#include "frate.h"
#include "globals.h"
#include "rain.h"
#include "stars.h"
#include "wclock.h"
#include "trig.h"
#include "atmos.h"

int gWeather = 0, gTemperature = 72, gWaterPhase = 0;
static int gWindTimer = 0;
static int windDirection = 100, windVelocity = 10, rainDrops = 64;
static int stormTime = 0, stormValue = 0, stormMax = 0, stormDur = 0, stormDirection = 0, stormFlag = 0;
static int dropVel = 48, dropLen = 64;
static float windSpeed, windMaxSpeed;
extern int Random(int);

void EndStorm(void);

void InitAtmos(void)
{
	int color;

	gWeather = 0;
	gTemperature = 72;
	gWindTimer = 0;
	windDirection = 100;
	windVelocity = 5;
	dropVel = 48;
	stormTime = 0;
	dropLen = 64;
	EndStorm();
	gWaterPhase = 0;
	color = ((gRGBBitsType % 1000 / 100 + '0') << 16) +
	    ((gRGBBitsType % 100 / 10 + '0') << 8) + (gRGBBitsType % 10 + '0');
	StarsInit(color);
	RainInit(color);
}

void WaterPhase(void)
{
	gWaterPhase += 64;
	gWaterPhase &= ANGLE_MASK;
}

void StartStorm(void)
{
	gWeather = 1;
	stormFlag = 1;
	stormTime = 0;
	stormValue = 0;
	stormMax = Random(80) + 20;
	stormDur = (stormMax * 225 * 64) / 100;
	stormDirection = Random(ANGLE_360);
	windSpeed = 1.0f;
	dropVel = 44;
	dropLen = 64;
}

int WaneStorm(void)
{
	return stormDur = stormTime / 2 + 10;
}

void EndStorm(void)
{
	stormFlag = 0;
	stormTime = 0;
	stormDur = Random(57600) + 28800;
	gWeather = 0;
}

void HandleWeather(Canvas *canvas, Camera *camera)
{
	WaterPhase();
	if (gUnderwater || gBspLevelNum != -1)
		return;
	if (!gWeather) {
		if (gWindTimer > g_frameMS)
			gWindTimer -= g_frameMS;
		else {
			gWindTimer = 1000;
			stormTime += gWorldClockSpeed;
			if (stormTime > stormDur) {
				gWeather = 1;
				stormFlag = 1;
				stormTime = 0;
				stormValue = 0;
				stormMax = Random(80) + 20;
				stormDur = (stormMax * 225 * 64) / 100;
				stormDirection = Random(ANGLE_360);
				windSpeed = 1.0f;
				dropVel = 44;
				dropLen = 64;
			}
		}
		return;
	}
	if (gWindTimer > g_frameMS)
		gWindTimer -= g_frameMS;
	else {
		gWindTimer = 1000;
		stormTime += gWorldClockSpeed;
		if (stormFlag == 2) {
			stormValue += Random(4) - 2;
			if (stormTime < stormDur && stormValue < 10)
				stormValue = 10;
		} else {
			stormValue += Random(4) - 1;
			if (stormValue > stormMax)
				stormValue = stormMax;
			if (stormTime > stormDur / 2)
				stormFlag = 2;
		}
		if (stormTime > stormDur) {
			stormValue -= Random(2);
			if (stormValue < 1)
				EndStorm();
		}
		if (Random(100) < stormMax) {
			stormDirection = Random(ANGLE_360);
			windSpeed = 1.0f;
		}
	}
	windMaxSpeed = (stormValue * (stormValue * 2 + 256)) * g_sysframetime * 0.01f;
	if (windMaxSpeed < 1.0f)
		windMaxSpeed = 1.0f;
	if (windSpeed < 1.0f)
		windSpeed = 1.0f;
	if (windSpeed < windMaxSpeed)
		windSpeed *= 1.66;
	if (windSpeed > windMaxSpeed)
		windSpeed = windMaxSpeed;
	if (VecAngleDif(windDirection, stormDirection) > 0)
		windDirection += windSpeed;
	else
		windDirection -= windSpeed;
	windDirection %= ANGLE_360;
	if (windDirection < 0)
		windDirection += ANGLE_360;
	windVelocity = stormValue;
	if (windVelocity < 0)
		windVelocity = 0;
	else if (windVelocity > 64)
		windVelocity = 64;
	dropVel = 48 + stormValue * 16 / 100;
	dropLen = 64 + stormValue * 32 / 100;
	rainDrops = 2 * stormValue + windVelocity;
	if (rainDrops < 1)
		rainDrops = 1;
	switch (gWeather) {
	case 1:
		if (gTemperature < 32)
			gTemperature = 32;
		RainDraw(canvas, camera, windDirection, windVelocity, rainDrops, gTemperature, dropVel, dropLen);
		break;
	case 2:
		if (gTemperature > 31)
			gTemperature = 31;
		RainDraw(canvas, camera, 100, 10, 128, gTemperature, dropVel, dropLen);
		break;
	case 3:
		RainDraw(canvas, camera, 100, 10, 128, gTemperature, dropVel, dropLen);
		break;
	}
}

void HandleSky(Canvas *canvas, Camera *camera)
{
	if (!gUnderwater && gBspLevelNum == -1) {
		StarsDraw(canvas, camera);
		SunMoonDraw(canvas, camera);
	}
}
