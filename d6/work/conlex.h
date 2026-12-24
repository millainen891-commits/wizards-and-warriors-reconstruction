#ifndef WW_CONLEX_H
#define WW_CONLEX_H

#include "d6types.h"
#include "keybind.h"

extern char Cmd_argv[MAX_CMDARGS][MAX_CMDARG];
extern int Cmd_argc;

void ConLex_Process(const char *line, int release);
int ConLex_GetString(const char *line, char *out);

#endif
