#ifndef WW_CHEATKEY_H
#define WW_CHEATKEY_H

typedef struct {
	int value[100];
} cheatkey_t;

extern "C" const cheatkey_t *__stdcall cheatkey_get();

#endif
