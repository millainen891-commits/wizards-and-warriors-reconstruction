#include <windows.h>
#include <mmsystem.h>
#include "frate.h"

static u32 framecount = 0, frametime = 0, frametime0 = 0;
int framerate = 0, g_frameMS = 0;
float g_sysframetime = 0;
float time_throttle;

u32 InitTimeThrottleClock(u32 offset)
{
	return frametime0 = timeGetTime() - offset;
}

int GetFrameRate_ms(void)
{
	if (!frametime0)
		frametime0 = timeGetTime();
	framecount++;
	frametime = timeGetTime();
	g_frameMS = frametime - frametime0;
	framerate = g_frameMS;
	frametime0 = frametime;
	g_sysframetime = g_frameMS * 0.001;
	return framerate;
}

void IgnoreTime(void)
{
	g_frameMS = 0;
	g_sysframetime = 0;
	time_throttle = 0;
}
