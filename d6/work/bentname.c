#include <string.h>
#include "bentname.h"

extern int gSpokeNumber;

BspEntityName bspEntityName[ENTITYNAME_NUMOF] = {
	{ 0, 400002, "Shaman's Door" },
	{ 0, 600001, "Gates Of Valeia" },
	{ 0, 700002, "Gates Of Valeia" },
	{ 0, 800003, "Gates Of Ishad N'ha" },
	{ 2, 200017, "Deadly Crusher" },
	{ 2, 200122, "Death Wheel" },
	{ 2, 200123, "Flask Grill" },
	{ 3, 1400002, "Gates Of Ishad N'ha" },
	{ 3, 1500003, "Port Of Brimloch Roon" },
	{ 5, 200048, "Lift Crank" },
	{ 5, 200049, "Lift Crank" },
	{ 7, 200059, "Bridge Crank" },
	{ 7, 200060, "Bridge Crank" },
	{ 7, 300066, "Flywheel Rope" },
	{ 9, 100015, "Sewer Grate" },
	{ 10, 100041, "Stone Button" },
	{ 10, 100042, "Stone Button" },
	{ 10, 100043, "Stone Button" },
	{ 10, 100044, "Stone Button" },
	{ 10, 100084, "Serene Altar" },
	{ 10, 100093, "Holy Pedestal" },
	{ 10, 100098, "Holy Altar" },
	{ 10, 100095, "Small Alcove" },
	{ 11, 56, "Lift Rope" },
	{ 11, 700005, "Missing Tablet" },
	{ 11, 700007, "Missing Tablet" },
	{ 11, 700009, "Missing Tablet" },
	{ 11, 800003, "Port Of Brimloch Roon" },
	{ 12, 100068, "Pool Of Holiness" }
};

char *GetBspEntityName(int id, char *out)
{
	int i;

	out[0] = 0;
	for (i = 0; i < ENTITYNAME_NUMOF; i++) {
		if (bspEntityName[i].spoke == gSpokeNumber &&
		    id == bspEntityName[i].entity) {
			strcpy(out, bspEntityName[i].name);
			break;
		}
	}
	return out;
}
