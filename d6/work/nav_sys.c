#include <stdio.h>
#include <string.h>
#include "bspfile.h"
#include "collide.h"
#include "d6alloc.h"
#include "d6glob.h"
#include "fileutil.h"
#include "msgreq.h"
#include "winmain.h"
#include "nav_sys.h"

u8 ReadNavFile(BSPFile *bsp, const char *name)
{
	FILE *fp;
	u32 header;
	int record, i, j;
	NavPoint *pt;

	fp = fopen(name, "rb");
	if (!fp)
		return 0;
	fread(&header, 4, 1, fp);
	fread(&header, 4, 1, fp);
	fread(&bsp->numnavpnts, 4, 1, fp);
	bsp->navpnts = D6malloc(sizeof(NavPoint) * (bsp->numnavpnts + 1));
	for (record = 0; record < bsp->numnavpnts; record++)
		fread(&bsp->navpnts[record + 1], 32, 1, fp);
	fclose(fp);
	bsp->numnavpnts++;
	for (i = 1; i < bsp->numnavpnts; i++) {
		pt = &bsp->navpnts[i];
		Bsp2WorldTrans(bsp, pt->xyz, pt->xyz);
		for (j = 0; j < MAX_NAVLINKS; j++)
			pt->neighbours[j]++;
	}
	return 1;
}

u8 ReadLeaf2NavFile(BSPFile *bsp, const char *name)
{
	FILE *fp = fopen(name, "rb");
	int i;

	if (!fp)
		return 0;
	bsp->leaf2nav = D6malloc(sizeof(u16) * bsp->numleafs);
	fread(bsp->leaf2nav, sizeof(u16), bsp->numleafs, fp);
	fclose(fp);
	for (i = 0; i < bsp->numleafs; i++)
		bsp->leaf2nav[i]++;
	return 1;
}

void GenerateNavLookups(BSPFile *bsp)
{
	int i;

	if (!bsp->numnavpnts)
		return;
	for (i = 0; i < MAX_NAV_LOOKUP; i++)
		bsp->navlookup[i] = 0;
	for (i = 1; i < bsp->numnavpnts; i++) {
		if (bsp->navpnts[i].id >= MAX_NAV_LOOKUP)
			D6Err("DEEP6: Bsp NavID > MAX_NAV_LOOKUP");
		if (bsp->navlookup[bsp->navpnts[i].id] > 0) {
			sprintf(zStr, "DEEP6: Bsp NavID# %d Index %d NOT UNIQUE!",
			        bsp->navpnts[i].id, i);
			D6Debug(zStr, 1);
		}
		bsp->navlookup[bsp->navpnts[i].id] = i;
	}
}

int GetNavPntIdx(BSPFile *bsp, int id)
{
	if (id < 0 || id >= MAX_NAV_LOOKUP) {
		sprintf(zStr, "DEEP6: GetNavPntIdx ID=%d Out Of Range", id);
		D6Err(zStr);
	}
	return bsp->navlookup[id];
}

void LoadNavSystem(BSPFile *bsp, const char *name)
{
	char path[1024];

	strcpy(path, name);
	DefaultExtension(path, ".nvs");
	if (!ReadNavFile(bsp, path))
		return;
	StripExtension(path);
	DefaultExtension(path, ".l2n");
	if (ReadLeaf2NavFile(bsp, path))
		GenerateNavLookups(bsp);
}

static u16 FindCurrentNavPt_r(BSPFile *bsp, const vec3_t point, i16 index)
{
	dnode_t *node;
	dplane_t *plane;
	i16 front, back;
	int planeIndex;
	float distance;

	if (index < 0)
		return bsp->leaf2nav[(i16)-(index + 1)];
	node = &bsp->dnodes[index];
	front = node->children[0];
	back = node->children[1];
	planeIndex = node->planenum;
	plane = &bsp->dplanes[planeIndex];
	distance = DotProduct(point, plane->normal);
	distance -= plane->dist;
	if (distance > 0)
		return FindCurrentNavPt_r(bsp, point, front);
	return FindCurrentNavPt_r(bsp, point, back);
}

NavPoint *FindCurrentNavPt(BSPFile *bsp, const vec3_t position)
{
	vec3_t local;
	u16 index;

	World2BspTrans(bsp, position, local);
	index = FindCurrentNavPt_r(bsp, local, 0);
	if (index)
		return &bsp->navpnts[index];
	return 0;
}

u8 bsp_cansee(BSPFile *bsp, const vec3_t from, const vec3_t to)
{
	vec3_t a, b;

	World2BspTrans(bsp, from, a);
	World2BspTrans(bsp, to, b);
	if (StopAtBSPCollision(bsp, a, b, 0))
		return 0;
	return 1;
}
