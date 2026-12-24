#include <string.h>
#include "camera.h"
#include "d6glob.h"
#include "d6spoke.h"
#include "globals.h"
#include "mpoly.h"
#include "runtime.h"
#include "swcache.h"
#include "warp.h"
#include "rgb16.h"
#include "d_span.h"

static u16 zbuf_mval;

float r_xcenter, r_ycenter;
int r_rowbytes;
float ga0, ga1, ga2, gb0, gb1, gb2;

extern void surf_draw_128_x_128_sub_16(void), surf_draw_128_x_128_sub_16_nz(void);
extern void surf_draw_64_x_64_sub_16(void), surf_draw_64_x_64_sub_16_nz(void);
extern void surf_draw_32_x_32_sub_16(void), surf_draw_32_x_32_sub_16_nz(void);
extern void surf_draw_16_x_16_sub_16(void), surf_draw_16_x_16_sub_16_nz(void);
extern void stipple_draw_128_x_128_sub_16(void);

float r_gradients[3][3], (*tg)[3];
u16 *g_spandest;
u8 *g_zbufdest;
float f_width, f_x, f_y;
TexWad *tw;
float gc0, gc1, gc2;
surf_t *psurf;
texinfo_t *t;
float uz_0, vz_0, wz_0, uz_1;
extern void memset16(void *, u16, int);
extern void swc_draw_512_x_512_sub_16(void), swc_draw_256_x_256_sub_16(void);
extern void swc_draw_128_x_128_sub_16(void), swc_draw_64_x_64_sub_16(void);
extern void swc_draw_32_x_32_sub_16(void);

int g_fill_sentinel = 0;
static u16 wFillColor = 0;
u8 no_zbuf = 0;
int g_BSPMouseClear = 1;

int remainder, spancount;
u8 *jhpdestptr, *sourceptr;
span_t *curspan;
int spanx, spany, subreps;
float dl_16, dw_16, dx_16, du_16, dv_16;
float vz_1, wz_1, vofs, uofs;

static u32 BSPSpan_SetSentinelColor(int rgb)
{
	int r, g, b, color;

	b = rgb & 0xff;
	b >>= 3;
	if (gRGBBitsType == RGB_565) {
		r = ((rgb & 0xff0000) >> 19) << 11;
		g = (rgb & 0xff00) >> 10;
	} else {
		r = ((rgb & 0xff0000) >> 19) << 10;
		g = (rgb & 0xff00) >> 11;
	}

	color = (u16)r;
	color |= g << 5;
	return (u16)color | b;
}

static void r_solidfill_surface(span_t *span, u16 color)
{
	do {
		memset16(g_spandest + (r_rowbytes >> 1) * span->y + span->x, color, span->count);
		memset(g_zbufdest + r_rowbytes * span->y + span->x * 2, 0, span->count * 2);
		span = span->pnext;
	} while (span);
}

void r_BlitSpans(BSPFile *bsp, Camera *camera, u8 reset)
{
	int offset, entity;
	unsigned texnum;
	u8 mip;

	wFillColor = BSPSpan_SetSentinelColor(gSkyColor);
	if (bsp->complete != 1)
		return;

	zbuf_mval = *gTerrainZBufAdr;
	if (gTerrainBSPONLY != -1 && g_BSPMouseClear) {
		*gTerrainZBufAdr = 0;
		zbuf_mval = 0;
	}

	r_rowbytes = camera->canvas->pitch;
	r_xcenter = camera->center_x;
	r_ycenter = camera->center_y;
	tg = r_gradients;
	offset = camera->y * r_rowbytes + camera->x * 2;
	g_spandest = (u16 *)(camera->canvas->surface + offset);
	g_zbufdest = camera->depth->surface + offset;
	if (g_fill_sentinel && surfstack.spans)
		r_solidfill_surface(surfstack.spans, wFillColor);
	tw = bsp->wad;

	for (psurf = surfs; !psurf->unused; psurf++) {
		if (psurf->spans) {
			if (psurf->texinfo < 0)
				r_solidfill_surface(psurf->spans, wFillColor);
			else {
				t = &bsp->texinfo[psurf->texinfo];
				if ((t->miptex & MIPTEX_WATER) || (t->miptex & MIPTEX_LAVA))
					mip = 0;
				else
					mip = psurf->mip;

				if (!psurf->model)
					Tex_CalcGradients(t, tg, camera, mip);
				else
					Tex_CalcModelGradients(bsp, t, tg, camera, psurf->model, mip);
				ga0 = tg[0][0];
				ga1 = tg[0][1];
				ga2 = tg[0][2];
				gb0 = tg[1][0];
				gb1 = tg[1][1];
				gb2 = tg[1][2];
				gc0 = tg[2][0];
				gc1 = tg[2][1];
				gc2 = tg[2][2];

				if (t->miptex >= 0 && !(t->miptex & MIPTEX_TERRAIN)) {
					if ((t->miptex & MIPTEX_WATER) || (t->miptex & MIPTEX_LAVA)) {
						uofs = vofs = 0;
						if (t->miptex & MIPTEX_LAVA) {
							gPal16 = g_waterwad->palettes[g_waterwad->textures[SYSWAT_LAVA]->palette];
							sourceptr = g_lavasurf;
						} else {
							gPal16 = g_waterwad->palettes[g_waterwad->textures[SYSWAT_WATER]->palette];
							sourceptr = g_watersurf;
							if (bsp->transwater) {
								stipple_draw_128_x_128_sub_16();
								goto check_mouse;
							}
						}
					} else {
						texnum = t->miptex & ~MIPTEX_WATER;
						gPal16 = tw->palettes[tw->textures[texnum]->palette];
						if (!tw->textures[texnum]->mips[mip])
							mip = 0;
						sourceptr = tw->textures[texnum]->mips[mip];
						uofs = t->vecs[0][3];
						vofs = t->vecs[1][3];
					}

					switch (mip) {
					case 0:
						if (no_zbuf)
							surf_draw_128_x_128_sub_16_nz();
						else
							surf_draw_128_x_128_sub_16();
						break;
					case 1:
						uofs *= 0.5;
						vofs *= 0.5;
						if (no_zbuf)
							surf_draw_64_x_64_sub_16_nz();
						else
							surf_draw_64_x_64_sub_16();
						break;
					case 2:
						uofs *= 0.25;
						vofs *= 0.25;
						if (no_zbuf)
							surf_draw_32_x_32_sub_16_nz();
						else
							surf_draw_32_x_32_sub_16();
						break;
					case 3:
						uofs *= 0.125;
						vofs *= 0.125;
						if (no_zbuf)
							surf_draw_16_x_16_sub_16_nz();
						else
							surf_draw_16_x_16_sub_16();
						break;
					}

check_mouse:
					if (!no_zbuf && *gTerrainZBufAdr != zbuf_mval) {
						if (psurf->model) {
							entity = psurf->entity;
							gTargetId = TARGET_BSPENTITY + ((gTerrainBSPNUM & 255) << 16) +
							    bsp->entities[entity].id;
						}
						zbuf_mval = *gTerrainZBufAdr;
					}
				}
			}
		}

		if (reset)
			ael_reset_surf(psurf);
		else
			ael_reset_surf_spans_only(psurf);
	}
}

static LightMap *s_surf;

void r_scBlitSpans(BSPFile *bsp, Camera *camera, u8 reset)
{
	int level, offset;
	Texture *texture;
	u16 entity;
	u8 mip;

	wFillColor = BSPSpan_SetSentinelColor(gSkyColor);
	if (bsp->complete != 1)
		return;

	zbuf_mval = *gTerrainZBufAdr;
	if (gTerrainBSPONLY != -1 && g_BSPMouseClear) {
		*gTerrainZBufAdr = 0;
		zbuf_mval = 0;
	}

	r_rowbytes = camera->canvas->pitch;
	r_xcenter = camera->center_x;
	r_ycenter = camera->center_y;
	tg = r_gradients;
	offset = camera->x * 2 + camera->y * r_rowbytes;
	g_spandest = (u16 *)(camera->canvas->surface + offset);
	g_zbufdest = camera->depth->surface + offset;
	if (g_fill_sentinel && surfstack.spans)
		r_solidfill_surface(surfstack.spans, wFillColor);
	tw = bsp->wad;

	for (psurf = surfs; !psurf->unused; psurf++) {
		if (psurf->spans) {
			if (psurf->texinfo < 0)
				r_solidfill_surface(psurf->spans, wFillColor);
			else {
				t = &bsp->texinfo[psurf->texinfo];
				s_surf = &bsp->surface_lights[psurf->facenum];
				if ((((const u8 *)&t->miptex)[1] & (MIPTEX_WATER >> 8)) || (((const u8 *)&t->miptex)[1] & (MIPTEX_LAVA >> 8)))
					mip = 0;
				else
					mip = psurf->mip;

				if (!psurf->model)
					Tex_CalcGradients(t, tg, camera, mip);
				else
					Tex_CalcModelGradients(bsp, t, tg, camera, psurf->model, mip);
				ga0 = tg[0][0];
				ga1 = tg[0][1];
				ga2 = tg[0][2];
				gb0 = tg[1][0];
				gb1 = tg[1][1];
				gb2 = tg[1][2];
				gc0 = tg[2][0];
				gc1 = tg[2][1];
				gc2 = tg[2][2];

				if (t->miptex >= 0 && !(t->miptex & MIPTEX_TERRAIN)) {
					if ((t->miptex & MIPTEX_WATER) || (t->miptex & MIPTEX_LAVA)) {
						if (t->miptex & MIPTEX_LAVA) {
							gPal16 = g_waterwad->palettes[g_waterwad->textures[SYSWAT_LAVA]->palette];
							sourceptr = g_lavasurf;
						} else {
							gPal16 = g_waterwad->palettes[g_waterwad->textures[SYSWAT_WATER]->palette];
							sourceptr = g_watersurf;
						}
						uofs = vofs = 0;

						if (no_zbuf)
							surf_draw_128_x_128_sub_16_nz();
						else if (bsp->transwater && (t->miptex & MIPTEX_WATER))
							stipple_draw_128_x_128_sub_16();
						else
							surf_draw_128_x_128_sub_16();
					} else {
						level = s_surf->level + mip;
						if (level > CACHELEVELS - 1)
							level = CACHELEVELS - 1;
						texture = tw->textures[t->miptex & MIPTEX_INDEX];
						gPal16 = tw->palettes[texture->palette];
						if (!s_surf->cache[level])
							swc_AddSurfToCache(texture, gPal16, psurf->facenum, level, mip, bsp);
						else if (s_surf->cache[level]->mip != mip)
							swc_ModSurfInCache(texture, gPal16, psurf->facenum, level, mip, bsp);
						sourceptr = (u8 *)s_surf->cache[level]->pixels;

						switch (mip) {
						case 0:
							uofs = -(float)s_surf->texmins[0] * 2.0f;
							vofs = -(float)s_surf->texmins[1] * 2.0f;
							break;
						case 1:
							uofs = -(float)s_surf->texmins[0];
							vofs = -(float)s_surf->texmins[1];
							break;
						case 2:
							uofs = -(float)s_surf->texmins[0] * 0.5;
							vofs = -(float)s_surf->texmins[1] * 0.5;
							break;
						case 3:
							uofs = -(float)s_surf->texmins[0] * 0.25;
							vofs = -(float)s_surf->texmins[1] * 0.25;
							break;
						}

						switch (level) {
						case 0:
							swc_draw_512_x_512_sub_16();
							break;
						case 1:
							swc_draw_256_x_256_sub_16();
							break;
						case 2:
							swc_draw_128_x_128_sub_16();
							break;
						case 3:
							swc_draw_64_x_64_sub_16();
							break;
						case 4:
							swc_draw_32_x_32_sub_16();
							break;
						}
					}

					if (!no_zbuf && *gTerrainZBufAdr != zbuf_mval) {
						if (psurf->model) {
							entity = psurf->entity;
							gTargetId = TARGET_BSPENTITY + ((gTerrainBSPNUM & 255) << 16) +
							    bsp->entities[entity].id;
						}
						zbuf_mval = *gTerrainZBufAdr;
					}
				}
			}
		}

		if (reset)
			ael_reset_surf(psurf);
		else
			ael_reset_surf_spans_only(psurf);
	}
}
