#ifndef WW_KEYBIND_H
#define WW_KEYBIND_H

#include "d6types.h"

#define K_MOUSE1 (0xf0)
#define K_MOUSE2 (0xf1)
#define K_MOUSE3 (0xf2)

#define NUM_KEYS (256)
#define MAX_BINDINGS (128)
#define MAX_KEYNAMES (130)
#define MAX_KEYCOMMAND (128)
#define MAX_KEYTOKENS (8)

#define MAX_CMDARGS (16)
#define MAX_CMDARG (64)

#define MOUSEAXIS_LOOK (0)
#define MOUSEAXIS_MOVE (1)

typedef struct Binding Binding;
struct Binding {
	Binding *next;
	u8 key;
	u8 state;
	u8 mode;
	char command[MAX_KEYCOMMAND];
};

#endif
