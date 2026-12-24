#include "stars.h"
#include "wclock.h"

u32 gWorldClock = 0;
u32 gWorldClockTime = 0;
u32 gWorldClockSecondsElapsed = 0;
int gWorldClockSpeed = 12;
int gWorldClockBellHour = -1;
u16 gNewHour = 0;
static u32 gWorldClockAccum;

void SetWorldClockSpeed(int speed)
{
	gWorldClockSpeed = speed;
}

u32 UpdateWorldClock(u32 ms)
{
	u32 seconds, minutes, hour, clock;

	gWorldClockAccum += ms;
	gWorldClockSecondsElapsed = gWorldClockAccum * gWorldClockSpeed / 1000;
	gWorldClockTime += gWorldClockSecondsElapsed;
	gWorldClockAccum -= (int)(gWorldClockSecondsElapsed * 1000) / gWorldClockSpeed;

	seconds = gWorldClockTime;
	minutes = seconds / 60;
	hour = minutes / 60;
	gMoonOrbit = (int)(minutes * 0.033898305);
	gMoonOrbit %= 1440;
	if (hour != gWorldClockBellHour) {
		gWorldClockBellHour = hour;
		gNewHour = 1;
	}

	clock = (hour % 24) * 100 + minutes % 60;
	gWorldClock = clock;
	return clock;
}

u32 SetWorldClock(u32 time)
{
	gWorldClockTime = time;
	gWorldClockAccum = 0;
	gWorldClockBellHour = -1;
	return UpdateWorldClock(0);
}

u32 SetWorldTime(u32 packed)
{
	u32 day, hour, minute, time;

	day = packed / 10000;
	hour = packed / 100 % 100;
	minute = packed % 100;
	time = day * 1440;
	time += hour * 60;
	time += minute;
	return SetWorldClock(time * 60);
}
