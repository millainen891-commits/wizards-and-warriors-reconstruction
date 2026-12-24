#ifndef WW_MSGHDR_H
#define WW_MSGHDR_H

#include "d6types.h"

typedef struct MsgHeader {
	int id;
	long offset;
	u32 bytes;
} MsgHeader;

#endif
