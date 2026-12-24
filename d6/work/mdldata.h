#ifndef WW_MDLDATA_H
#define WW_MDLDATA_H

#include "d6types.h"
#include "model.h"
#include "monmdl.h"
#include <stddef.h>

#pragma pack(push, 1)
typedef struct {
	char name[80];
	u8 extension;
	float scale;
} MonsterModel;
#pragma pack(pop)

extern MDLData ItemMDLData[ITEMMDL_NUMOF];
extern MonsterModel MonMDLData[MONMDL_NUMOF];
extern MDLData PropMDLData[PROPMDL_NUMOF];
extern MDLExtendRec MDLExtend[64];
extern MDLExAlphaRec MDLExAlpha[32];

#endif
