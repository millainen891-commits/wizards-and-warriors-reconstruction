#include <math.h>
#include "canvas.h"
#include "globals.h"
#include "rgb16.h"
#include "pixcolor.h"

#define NUM_PIXTABLES (16)
#define PIXTABLE_SIZE (65536)
#define PIXCALC_STEP (PIXTABLE_SIZE / 4)
#define PIXTABLES_PER_FRAME (4)

#define PIXCALC_IDLE (0)
#define PIXCALC_RUNNING (1)
#define PIXCALC_WAITING (2)

i8 s_pixZtable[PIXTABLE_SIZE];
u16 s_pixtables[NUM_PIXTABLES][PIXTABLE_SIZE];

int g_PixColor_ACTIVE = 1, g_PixColor_FORCE = 0;
u8 g_Underwater_LAST = 255;
int s_lastFadeColor = 0, s_lastPerc = -1;
float s_lastFadeOff = -1.0f, s_lastOffset = -1.0f;
int s_pixCalc_ACTIVE = 0;
static int s_pixCalc_curFC = 0, s_pixCalc_nextFC = 0;
static int s_pixCalc_curP = 0, s_pixCalc_nextP = 0, s_pixCalc_curTable = 0;
static int s_pixCalc_startVal = 0, s_pixCalc_endVal = 0;
static float s_pixCalc_skyPct = 0, s_pixCalc_skyStep = 0;
u16 *pxc_surf = 0, *pxc_zsurf = 0;
int pxc_height = 0, pxc_width = 0, pxc_Cwidth = 0, pxc_Zwidth = 0;
i8 *pxc_ztable = 0;
u16 (*pxc_tables)[PIXTABLE_SIZE] = 0;
float g_fGreen;
int g_maxRGBval;
float g_fBlue;
u16 *g_tableptr;
float g_origPct, g_fRed;
int g_RGBvalue;

static int s_pixCalc_zOrder[NUM_PIXTABLES];
static int s_pixCalc_uOrder[NUM_PIXTABLES];

static void Pix_SetUpdateOrder(void)
{
	int rank[NUM_PIXTABLES], next = 0, i, level;

	for (i = 0; i < NUM_PIXTABLES; i++)
		rank[i] = -1;
	for (i = 0; i < 4; i++) {
		level = (int)floor((i + 1) * 4.0f);
		if (level >= NUM_PIXTABLES)
			level = NUM_PIXTABLES - 1;
		if (rank[level] == -1)
			rank[level] = next++;
	}
	for (i = 0; i < 8; i++) {
		if (!(i & 1)) {
			level = (int)floor((i + 1) * 2.0f);
			if (level >= NUM_PIXTABLES)
				level = NUM_PIXTABLES - 1;
			if (rank[level] == -1)
				rank[level] = next++;
		}
	}
	if (next != NUM_PIXTABLES) {
		for (i = 0; i < NUM_PIXTABLES; i++)
			if (rank[i] == -1)
				rank[i] = next++;
		for (i = 0; i < NUM_PIXTABLES; i++)
			s_pixCalc_uOrder[rank[i]] = i;
	}
}

static void Pix_SetZOrder(void)
{
	int i, j;
	int level;
	int best;

	if (s_pixCalc_curTable == 0) {
		for (i = 0; i < NUM_PIXTABLES; i++)
			s_pixCalc_zOrder[i] = NUM_PIXTABLES - 1;
	} else {
		for (i = 0; i < NUM_PIXTABLES; i++) {
			level = s_pixCalc_uOrder[i];
			if (i < s_pixCalc_curTable) {
				s_pixCalc_zOrder[level] = level;
			} else {
				best = NUM_PIXTABLES - 1;
				for (j = 0; j < s_pixCalc_curTable; j++) {
					if (level <= s_pixCalc_uOrder[j] && best >= s_pixCalc_uOrder[j])
						best = s_pixCalc_uOrder[j];
					s_pixCalc_zOrder[level] = best;
				}
			}
		}
	}
}

static void Pix_SetPixZTable(float fadeOff, float offset, int force)
{
	u32 i;
	float distance, range, blend;
	i8 level;

	if (fadeOff == s_lastFadeOff && offset == s_lastOffset && !force)
		return;

	range = fadeOff - offset;
	i = 0;
	s_pixZtable[i++] = -1;
	for (; i < 65536; i++) {
		distance = 1.0f / (i / 65536.0f / 32.0f);
		if (distance <= offset)
			s_pixZtable[i] = -1;
		else if (distance >= fadeOff)
			s_pixZtable[i] = NUM_PIXTABLES - 1;
		else {
			blend = (distance - offset) / range;
			if (blend < 0.0f)
				blend = 0.0f;
			level = (i8)(blend * 16.0f);
			if (level >= NUM_PIXTABLES)
				level = NUM_PIXTABLES - 1;
			if (g_PixColor_FORCE)
				level = s_pixCalc_zOrder[level];
			s_pixZtable[i] = level;
		}
	}

	s_lastFadeOff = fadeOff;
	s_lastOffset = offset;
}

void Pix_MixRGB(Canvas *color, Canvas *depth, Point pos, Size size)
{
	u32 x, y;
	i8 level;
	u16 *pixel, *z;
	u16 *firstColor = (u16 *)color->surface + pos.y * color->size.width + pos.x;
	u16 *firstDepth = (u16 *)depth->surface + pos.y * depth->size.width + pos.x;

	for (y = 0; y < size.height; y++) {
		pixel = firstColor + y * color->size.width;
		z = firstDepth + y * depth->size.width;
		for (x = 0; x < size.width; x++) {
			level = s_pixZtable[*z];
			if (level >= 0)
				*pixel = s_pixtables[level][*pixel];
			z++;
			pixel++;
		}
	}
}

void Pix_ChangePixTables(int color, int percent, float fadeOff, float offset, int force)
{
	if (force && !g_PixColor_FORCE)
		g_PixColor_FORCE = force;
	if (g_PixColor_FORCE) {
		Pix_SetPixZTable(fadeOff, offset, 0);
		if (color == s_lastFadeColor && percent == s_lastPerc)
			return;
		Pix_SetUpdateOrder();
		s_pixCalc_ACTIVE = PIXCALC_RUNNING;
		s_pixCalc_curFC = color;
		s_pixCalc_curP = percent;
		s_pixCalc_curTable = 0;
		s_pixCalc_startVal = 0;
		s_pixCalc_endVal = PIXTABLE_SIZE;
		s_pixCalc_skyPct = percent / 255.0f / 16.0f;
		s_lastFadeColor = color;
		s_lastPerc = percent;
		s_pixCalc_skyStep = s_pixCalc_skyPct;
		g_origPct = 1.0f - s_pixCalc_skyPct;
	} else {
		Pix_SetPixZTable(fadeOff, offset, 0);
		if (color == s_lastFadeColor && percent == s_lastPerc)
			return;
		if (s_pixCalc_ACTIVE) {
			s_pixCalc_nextFC = color;
			s_pixCalc_nextP = percent;
			s_pixCalc_ACTIVE = PIXCALC_WAITING;
		} else {
			s_pixCalc_ACTIVE = PIXCALC_RUNNING;
			s_pixCalc_curFC = color;
			s_pixCalc_curP = percent;
			s_pixCalc_curTable = 0;
			s_pixCalc_startVal = 0;
			s_pixCalc_endVal = PIXCALC_STEP;
			s_pixCalc_skyPct = percent / 255.0f / 16.0f;
			s_pixCalc_skyStep = s_pixCalc_skyPct;
			g_origPct = 1.0f - s_pixCalc_skyPct;
		}
	}
}

static void Pix_NormalChanges(void)
{
	int color, percent;

	if (!s_pixCalc_ACTIVE || g_PixColor_FORCE)
		return;
	color = s_pixCalc_curFC;
	percent = s_pixCalc_curP;
	g_fRed = ((color & 0xff0000) >> 16) * s_pixCalc_skyPct;
	g_fGreen = ((color & 0xff00) >> 8) * s_pixCalc_skyPct;
	g_fBlue = (color & 0xff) * s_pixCalc_skyPct;
	g_RGBvalue = s_pixCalc_startVal;
	g_maxRGBval = s_pixCalc_endVal;
	g_tableptr = s_pixtables[s_pixCalc_curTable] + g_RGBvalue;
	if (gRGBBitsType == RGB_565)
		pix_set_ctable_565();
	else
		pix_set_ctable_555();
	s_pixCalc_startVal = s_pixCalc_endVal;
	if (s_pixCalc_startVal >= PIXTABLE_SIZE) {
		if (++s_pixCalc_curTable >= NUM_PIXTABLES) {
			s_lastFadeColor = color;
			s_lastPerc = percent;
			if (s_pixCalc_ACTIVE == PIXCALC_WAITING) {
				s_pixCalc_ACTIVE = PIXCALC_IDLE;
				Pix_ChangePixTables(s_pixCalc_nextFC, s_pixCalc_nextP, s_lastFadeOff, s_lastOffset, 0);
			} else {
				s_pixCalc_ACTIVE = PIXCALC_IDLE;
			}
		} else {
			s_pixCalc_startVal = 0;
			s_pixCalc_endVal = PIXCALC_STEP;
			s_pixCalc_skyPct += s_pixCalc_skyStep;
			g_origPct = 1.0f - s_pixCalc_skyPct;
		}
	} else {
		s_pixCalc_endVal = s_pixCalc_startVal + PIXCALC_STEP;
		if (s_pixCalc_endVal > PIXTABLE_SIZE)
			s_pixCalc_endVal = PIXTABLE_SIZE;
	}
}

static void Pix_ForcedChanges(void)
{
	int i, color, green, blue, red, level, step;

	if (!s_pixCalc_ACTIVE || !g_PixColor_FORCE)
		return;

	i = 0;
	color = s_pixCalc_curFC;
	red = (color & 0xff0000) >> 16;
	green = (color & 0xff00) >> 8;
	blue = color & 0xff;

	for (; i < PIXTABLES_PER_FRAME; i++) {
		level = s_pixCalc_uOrder[s_pixCalc_curTable];
		step = level + 1;

		s_pixCalc_skyPct = step * s_pixCalc_skyStep;
		g_fRed = red * s_pixCalc_skyPct;
		g_fGreen = green * s_pixCalc_skyPct;
		g_fBlue = blue * s_pixCalc_skyPct;
		g_origPct = 1.0f - s_pixCalc_skyPct;
		g_RGBvalue = 0;
		g_maxRGBval = PIXTABLE_SIZE;
		g_tableptr = s_pixtables[level] + g_RGBvalue;
		if (gRGBBitsType == RGB_565)
			pix_set_ctable_565();
		else
			pix_set_ctable_555();
		if (++s_pixCalc_curTable >= NUM_PIXTABLES) {
			s_pixCalc_ACTIVE = PIXCALC_IDLE;
			g_PixColor_FORCE = 0;
			break;
		}
	}

	Pix_SetZOrder();
	Pix_SetPixZTable(s_lastFadeOff, s_lastOffset, 1);
}

void Pix_HandlePixChanges(void)
{
	if (g_PixColor_FORCE)
		Pix_ForcedChanges();
	else
		Pix_NormalChanges();
}
