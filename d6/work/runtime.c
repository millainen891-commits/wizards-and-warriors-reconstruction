#include <math.h>
#include <stddef.h>
#include "camera.h"
#include "bsp.h"
#include "d_span.h"
#include "globals.h"
#include "runtime.h"

edge_t newedges[MAX_SCREEN_HEIGHT];
span_t spans[MAX_SPANS];
edge_t edges[MAX_EDGES];
edge_t *removeedges[MAX_SCREEN_HEIGHT];
surf_t *psurfstacknext;
edge_t edgehead;
edge_t edge_aftertail;

edge_t maxedge = {0x7FFFFFFF};
extern void asm_rotate_vec(const float *, float *, float [3][3]);
surf_t surfs[MAX_SURFS], surfstack;
u16 g_availsurf;
surf_t *g_surflimit;
span_t *g_spans;
surf_t *pavailsurf;
edge_t *g_edgelimit;
edge_t *pavailedge;
span_t *g_spanlimit;
int g_y;
edge_t edgetail;
u16 g_availedge;

void ael_reset_lists(Camera *camera)
{
	int i;

	for (i = 0; i < camera->height + 1; i++) {
		newedges[i].pnext = &maxedge;
		removeedges[i] = NULL;
	}

	pavailsurf = surfs;
	pavailedge = edges;
	g_availsurf = 0;
	g_availedge = 0;
	g_spanlimit = &spans[MAX_SPANS - 256];
	g_edgelimit = &edges[MAX_EDGES - 50];
	g_surflimit = &surfs[MAX_SURFS - 4];
}

void ael_init_lists(void)
{
	int i;

	for (i = 0; i < MAX_SURFS; i++) {
		surfs[i].unused = -1;
		surfs[i].newspans = NULL;
		surfs[i].spans = NULL;
	}
}

u8 ael_add_edge(Camera *camera, PolyPoint *v1, PolyPoint *v2)
{
	int topy, bottomy, temp;
	float deltayinv, slope, x, y;
	edge_t *pedge;

	topy = (int)ceil(v1->xyz[1]);
	bottomy = (int)ceil(v2->xyz[1]);
	if (topy == bottomy)
		return 1;

	pavailedge->leading = bottomy > topy;
	if (pavailedge->leading) {
		deltayinv = 1.0 / (v2->xyz[1] - v1->xyz[1]);
		y = topy;
		pavailedge->lightstep = (v2->light - v1->light) * deltayinv;
		pavailedge->light = v1->light + (y - v1->xyz[1]) * pavailedge->lightstep;
		slope = (v2->xyz[0] - v1->xyz[0]) * deltayinv;
		x = v1->xyz[0] + (y - v1->xyz[1]) * slope;
	} else {
		deltayinv = 1.0 / (v1->xyz[1] - v2->xyz[1]);
		temp = topy;
		topy = bottomy;
		bottomy = temp;
		y = topy;
		pavailedge->lightstep = (v1->light - v2->light) * deltayinv;
		pavailedge->light = v2->light + (y - v2->xyz[1]) * pavailedge->lightstep;
		slope = (v1->xyz[0] - v2->xyz[0]) * deltayinv;
		x = v2->xyz[0] + (y - v2->xyz[1]) * slope;
	}

	pavailedge->xstep = (int)(slope * (float)0x10000);
	pavailedge->x = (int)(x * (float)0x10000 + (float)0xFFFF);

	pedge = &newedges[topy];
	while (pedge->pnext->x < pavailedge->x)
		pedge = pedge->pnext;
	pavailedge->pnext = pedge->pnext;
	pedge->pnext = pavailedge;

	pavailedge->pnextremove = removeedges[bottomy - 1];
	removeedges[bottomy - 1] = pavailedge;

	pavailedge->psurf = pavailsurf;
	pavailedge++;
	return 1;
}

u8 ael_add_surf(int key, i16 texinfo, dplane_t *plane, int mip, int face)
{
	vec3_t normal;
	float distinv;

	pavailsurf->model = NULL;
	pavailsurf->state = 0;
	pavailsurf->unused = 0;
	pavailsurf->leadx = 0;
	pavailsurf->leadlight = 0;
	pavailsurf->key = key;
	pavailsurf->texinfo = texinfo;
	pavailsurf->mip = mip;
	pavailsurf->facenum = face;

	distinv = 1.0 / (plane->dist - DotProduct(bsp_cambase, plane->normal));
	distinv *= ZISCALE;

	asm_rotate_vec(plane->normal, normal, g_viewmat);
	pavailsurf->zinvstepx = normal[0] * (distinv * g_maxscreenscaleinv);
	pavailsurf->zinvstepy = -normal[1] * (distinv * g_maxscreenscaleinv);
	pavailsurf->zinv00 = normal[2] * distinv - g_jhpxcenter * pavailsurf->zinvstepx -
	    g_jhpycenter * pavailsurf->zinvstepy;
	pavailsurf->izistep = pavailsurf->zinvstepx;

	pavailsurf++;
	return 1;
}

int num_overlaps;

u8 ael_add_model_surf(int key, i16 texinfo, dmodel_t *model, dplane_t *plane, u16 entity, int mip, int face)
{
	float distinv;
	vec3_t normal, base;

	pavailsurf->state = 0;
	pavailsurf->unused = 0;
	pavailsurf->leadx = 0;
	pavailsurf->leadlight = 0;
	pavailsurf->key = key;
	pavailsurf->texinfo = texinfo;
	pavailsurf->model = model;
	pavailsurf->entity = entity;
	pavailsurf->mip = mip;
	pavailsurf->facenum = face;

	VectorSubtract(bsp_cambase, model->origin, base);
	distinv = plane->dist - DotProduct(base, plane->normal);
	distinv = 1.0 / distinv;
	distinv *= ZISCALE;

	asm_rotate_vec(plane->normal, normal, g_viewmat);
	pavailsurf->zinvstepx = normal[0] * (distinv * g_maxscreenscaleinv);
	pavailsurf->zinvstepy = -normal[1] * (distinv * g_maxscreenscaleinv);
	pavailsurf->zinv00 = normal[2] * distinv - g_jhpxcenter * pavailsurf->zinvstepx -
	    g_jhpycenter * pavailsurf->zinvstepy;
	pavailsurf->izistep = pavailsurf->zinvstepx;

	pavailsurf++;
	return 1;
}

void ael_insert_new_edges(edge_t *edgestoadd, edge_t *edgelist)
{
	edge_t *next_edge;

	while (edgestoadd != &maxedge) {
		next_edge = edgestoadd->pnext;
edgesearch:
		if (edgelist->x >= edgestoadd->x)
			goto addedge;
		edgelist = edgelist->pnext;
		if (edgelist->x >= edgestoadd->x)
			goto addedge;
		edgelist = edgelist->pnext;
		if (edgelist->x >= edgestoadd->x)
			goto addedge;
		edgelist = edgelist->pnext;
		if (edgelist->x >= edgestoadd->x)
			goto addedge;
		edgelist = edgelist->pnext;
		goto edgesearch;

addedge:
		edgestoadd->pnext = edgelist;
		edgestoadd->pprev = edgelist->pprev;
		edgelist->pprev->pnext = edgestoadd;
		edgelist->pprev = edgestoadd;
		edgestoadd = next_edge;
	}
}

void ael_leading_edge(surf_t *surf, edge_t *edge)
{
	span_t *span;
	surf_t *surf2;
	int iu;
	double fv, newzi, fu, testzi, newzibottom, newzitop;

	if (++surf->state == 1) {
		surf->leadx = iu = edge->x >> 16;
		surf->leadlight = edge->light;

		surf2 = psurfstacknext;
		if (surf->key > surf2->key)
			goto newtop;

		if (surf->model && (surf->key == surf2->key)) {
			fu = iu;
			fv = g_y;
			newzi = surf->zinv00 + fv * surf->zinvstepy + fu * surf->zinvstepx;
			testzi = surf2->zinv00 + fv * surf2->zinvstepy + fu * surf2->zinvstepx;
			newzibottom = newzi * 0.99;
			if (newzibottom >= testzi)
				goto newtop;
			newzitop = newzi * 1.01;
			if (newzitop >= testzi) {
				if (surf->zinvstepx >= surf2->zinvstepx)
					goto newtop;
			}
		}

continue_search:
		do {
			surf2 = surf2->pnext;
		} while (surf->key < surf2->key);

		if (surf->key == surf2->key) {
			if (!surf->model)
				goto continue_search;

			fu = iu;
			fv = g_y;
			newzi = surf->zinv00 + fv * surf->zinvstepy + fu * surf->zinvstepx;
			testzi = surf2->zinv00 + fv * surf2->zinvstepy + fu * surf2->zinvstepx;
			newzibottom = newzi * 0.99;
			if (newzibottom >= testzi)
				goto gotposition;
			newzitop = newzi * 1.01;
			if (newzitop >= testzi) {
				if (surf->zinvstepx >= surf2->zinvstepx)
					goto gotposition;
			}

			goto continue_search;
		}

		goto gotposition;

newtop:
		if (iu > surf2->visxstart) {
			span = g_spans++;
			span->x = surf2->visxstart;
			span->count = iu - surf2->visxstart;
			span->y = g_y;
			span->pnext = surf2->newspans;
			surf2->newspans = span;
		}

		surf->visxstart = iu;

gotposition:
		surf->pnext = surf2;
		surf->pprev = surf2->pprev;
		surf2->pprev->pnext = surf;
		surf2->pprev = surf;
	}
}

void ael_set_light(surf_t *surf, const edge_t *edge, int iu)
{
	float lightstep;
	span_t *span, *pnext_span;

	lightstep = (edge->light - surf->leadlight) / (iu - surf->leadx);

	span = surf->newspans;
	do {
		pnext_span = span->pnext;
		span->lightstep = lightstep;
		if (span->x == surf->leadx)
			span->light = surf->leadlight;
		else
			span->light = surf->leadlight + (span->x - surf->leadx) * lightstep;
		span->pnext = surf->spans;
		surf->spans = span;
	} while ((span = pnext_span) != NULL);

	surf->newspans = NULL;
}

void ael_trailing_edge(surf_t *surf, edge_t *edge)
{
	span_t *span;
	int iu;

	if (--surf->state == 0) {
		iu = edge->x >> 16;
		if (surf == surfstack.pnext) {
			if (iu > surf->visxstart) {
				span = g_spans++;
				span->x = surf->visxstart;
				span->count = iu - span->x;
				span->y = g_y;
				span->pnext = surf->newspans;
				surf->newspans = span;
			}
			surf->pnext->visxstart = iu;
		}

		if (surf->newspans)
			ael_set_light(surf, edge, iu);

		surf->pnext->pprev = surf->pprev;
		surf->pprev->pnext = surf->pnext;
	}
}

void ael_generate_spans(void)
{
	edge_t *edge;
	surf_t *surf;

	for (edge = edgehead.pnext; edge != &edge_aftertail; edge = edge->pnext) {
		surf = edge->psurf;
		if (edge->leading) {
			psurfstacknext = surfstack.pnext;
			ael_leading_edge(surf, edge);
		} else
			ael_trailing_edge(surf, edge);
	}
}

void ael_remove_edges(edge_t *pedge)
{
	do {
		pedge->pprev->pnext = pedge->pnext;
		pedge->pnext->pprev = pedge->pprev;
	} while ((pedge = pedge->pnextremove) != NULL);
}

void ael_step_edges(edge_t *pedge)
{
	edge_t *pnext_edge, *pwedge;

	while (1) {
nextedge:
		pedge->x += pedge->xstep;
		pedge->light += pedge->lightstep;
		if (pedge->x < pedge->pprev->x)
			goto pushback;
		pedge = pedge->pnext;

		pedge->x += pedge->xstep;
		pedge->light += pedge->lightstep;
		if (pedge->x < pedge->pprev->x)
			goto pushback;
		pedge = pedge->pnext;

		pedge->x += pedge->xstep;
		pedge->light += pedge->lightstep;
		if (pedge->x < pedge->pprev->x)
			goto pushback;
		pedge = pedge->pnext;

		pedge->x += pedge->xstep;
		pedge->light += pedge->lightstep;
		if (pedge->x < pedge->pprev->x)
			goto pushback;
		pedge = pedge->pnext;

		goto nextedge;

pushback:
		if (pedge == &edge_aftertail)
			return;

		pnext_edge = pedge->pnext;

		pedge->pnext->pprev = pedge->pprev;
		pedge->pprev->pnext = pedge->pnext;

		pwedge = pedge->pprev->pprev;
		while (pwedge->x > pedge->x)
			pwedge = pwedge->pprev;

		pedge->pnext = pwedge->pnext;
		pedge->pprev = pwedge;
		pedge->pnext->pprev = pedge;
		pwedge->pnext = pedge;

		pedge = pnext_edge;
		if (pedge == &edgetail)
			return;
	}
}

u8 ael_scan_edges(BSPFile *bsp, Camera *camera)
{
	if (bsp->complete != 1)
		return 1;

	num_overlaps = 0;
	g_spans = spans;

	edgehead.pnext = &edgetail;
	edgehead.pprev = NULL;
	edgehead.x = -0xFFFF;
	edgehead.xstep = 0;
	edgehead.leading = 1;
	edgehead.psurf = &surfstack;

	edgetail.pnext = &edge_aftertail;
	edgetail.pprev = &edgehead;
	edgetail.x = (camera->width << 16) + 0xFFFF;
	edgetail.xstep = 0;
	edgetail.leading = 0;
	edgetail.psurf = &surfstack;

	edge_aftertail.pnext = NULL;
	edge_aftertail.pprev = &edgetail;
	edge_aftertail.x = -1;
	edge_aftertail.xstep = 0;

	surfstack.pnext = surfstack.pprev = &surfstack;
	surfstack.key = -1;
	surfstack.newspans = NULL;
	surfstack.spans = NULL;
	surfstack.unused = 0;
	surfstack.texinfo = -1;

	for (g_y = 0; g_y < camera->height; g_y++) {
		surfstack.state = 1;
		surfstack.visxstart = 0;

		if (newedges[g_y].pnext != &maxedge)
			ael_insert_new_edges(newedges[g_y].pnext, &edgehead);

		ael_generate_spans();

		if (g_spans > g_spanlimit) {
			num_overlaps++;
			if (bsp->light_flag && bsp->mipmap)
				r_scBlitSpans(bsp, camera, 0);
			else
				r_BlitSpans(bsp, camera, 0);
			g_spans = spans;
			surfstack.newspans = NULL;
			surfstack.spans = NULL;
		}

		if (removeedges[g_y])
			ael_remove_edges(removeedges[g_y]);

		if (edgehead.pnext != &edgetail)
			ael_step_edges(edgehead.pnext);
	}

	return 1;
}

void ael_reset_surf(surf_t *surf)
{
	surf->unused = -1;
	surf->newspans = NULL;
	surf->spans = NULL;
}

void ael_reset_surf_spans_only(surf_t *surf)
{
	surf->newspans = NULL;
	surf->spans = NULL;
}
