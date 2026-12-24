#ifndef WW_RUNTIME_H
#define WW_RUNTIME_H

#include "d6types.h"
#include "bspdraw.h"

extern surf_t surfs[MAX_SURFS];
extern surf_t surfstack;
extern surf_t *g_surflimit;
extern surf_t *pavailsurf;
extern edge_t *g_edgelimit;
extern edge_t *pavailedge;

void ael_reset_lists(Camera *camera);
void ael_init_lists(void);
u8 ael_add_edge(Camera *camera, PolyPoint *v1, PolyPoint *v2);
u8 ael_add_surf(int key, i16 texinfo, dplane_t *plane, int mip, int face);
u8 ael_add_model_surf(int key, i16 texinfo, dmodel_t *model, dplane_t *plane, u16 entity, int mip, int face);
u8 ael_scan_edges(BSPFile *bsp, Camera *camera);
void ael_reset_surf(surf_t *surf);
void ael_reset_surf_spans_only(surf_t *surf);

#endif
