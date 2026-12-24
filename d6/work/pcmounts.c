#include "d6glob.h"
#include "msgreq.h"
#include "pcmounts.h"

PCMount gPCMount[MAX_PCMOUNT];

void InitPCMounts(void)
{
	int i;

	for (i = 0; i < MAX_PCMOUNT; i++)
		gPCMount[i].owner = -1;
}

int FindMountIndex(void)
{
	int i;

	for (i = 0; i < MAX_PCMOUNT; i++)
		if (gPCMount[i].owner == -1)
			return i;
	return -1;
}

int AddPCToMount(int rider, int mount)
{
	long i;
	int index = gMonster[mount].mountSlot;

	if (index == -1) {
		index = FindMountIndex();
		if (index == -1) {
			gMonster[rider].mount = -1;
			return -1;
		}
		gMonster[rider].mount = mount;
		gMonster[mount].mountSlot = index;
		gPCMount[index].owner = mount;
		gPCMount[index].queued = 0;
		gPCMount[index].steering = 0;
		gPCMount[index].capacity = gMonster[mount].status == STATUS_INANIMATE ? MAX_SEATS : 1;
		for (i = 0; i < MAX_SEATS; i++)
			gPCMount[index].seats[i] = -1;
		gPCMount[index].seats[0] = rider;
		return index;
	}
	for (i = 0; i < gPCMount[index].capacity; i++) {
		if (gPCMount[index].seats[i] == -1) {
			gMonster[rider].mount = mount;
			gPCMount[index].seats[i] = rider;
			return index;
		}
	}
	gMonster[rider].mount = -1;
	return -1;
}

void RemovePCFromMount(int rider, int mount)
{
	int i, index, empty;

	gMonster[rider].mount = -1;
	index = gMonster[mount].mountSlot;
	if (index == -1) {
		D6Debug("DEEP6: REMOVEMOUNT PC MOUNT HAS NO INDEX", 1);
		return;
	}
	empty = 1;
	for (i = 0; i < gPCMount[index].capacity; i++) {
		if (gPCMount[index].seats[i] == rider)
			gPCMount[index].seats[i] = -1;
		else if (gPCMount[index].seats[i] != -1)
			empty = 0;
	}
	if (empty) {
		gPCMount[index].owner = -1;
		gMonster[mount].mountSlot = -1;
	}
}
