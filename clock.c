/* clock YEAR MONTH DAY HOUR MINUTE SECOND PROGRAM [ARGUMENTS]
   Runs a program that sees this local time instead of the present one. The clock of the computer is not changed. */
#include <windows.h>

static char *number(char *text, WORD *value)
{
	*value = 0;
	while (*text == ' ')
		text++;
	while (*text >= '0' && *text <= '9')
		*value = (WORD)(*value * 10 + *text++ - '0');
	return text;
}

void clock(void)
{
	static STARTUPINFO start;
	static SYSTEMTIME now;
	static PROCESS_INFORMATION process;
	static DEBUG_EVENT event;
	static CONTEXT context;
	DWORD stack[2], done, how;
	BYTE stop = 0xCC;
	FARPROC entry;
	char *text;
	int ready = 0;

	text = GetCommandLine();
	if (*text == '"') {
		text++;
		while (*text && *text != '"')
			text++;
	}
	while (*text && *text != ' ')
		text++;
	text = number(text, &now.wYear);
	text = number(text, &now.wMonth);
	text = number(text, &now.wDay);
	text = number(text, &now.wHour);
	text = number(text, &now.wMinute);
	text = number(text, &now.wSecond);
	while (*text == ' ')
		text++;

	entry = GetProcAddress(GetModuleHandle("KERNEL32.DLL"), "GetLocalTime");
	SetEnvironmentVariable("_NO_DEBUG_HEAP", "1");
	start.cb = sizeof(start);
	if (!CreateProcess(NULL, text, NULL, NULL, TRUE, DEBUG_ONLY_THIS_PROCESS, NULL, NULL, &start, &process))
		ExitProcess(1);
	while (WaitForDebugEvent(&event, INFINITE)) {
		how = DBG_CONTINUE;
		switch (event.dwDebugEventCode) {
		case EXIT_PROCESS_DEBUG_EVENT:
			ContinueDebugEvent(event.dwProcessId, event.dwThreadId, how);
			ExitProcess(event.u.ExitProcess.dwExitCode);
		case EXCEPTION_DEBUG_EVENT:
			if (event.u.Exception.ExceptionRecord.ExceptionCode != EXCEPTION_BREAKPOINT) {
				how = DBG_EXCEPTION_NOT_HANDLED;
			} else if (!ready) {
				ready = 1;
				WriteProcessMemory(process.hProcess, (LPVOID)entry, &stop, 1, &done);
			} else if (event.u.Exception.ExceptionRecord.ExceptionAddress == (PVOID)entry) {
				context.ContextFlags = CONTEXT_CONTROL;
				GetThreadContext(process.hThread, &context);
				ReadProcessMemory(process.hProcess, (LPVOID)context.Esp, stack, sizeof(stack), &done);
				WriteProcessMemory(process.hProcess, (LPVOID)stack[1], &now, sizeof(now), &done);
				context.Eip = stack[0];
				context.Esp += sizeof(stack);
				SetThreadContext(process.hThread, &context);
			}
			break;
		}
		ContinueDebugEvent(event.dwProcessId, event.dwThreadId, how);
	}
	ExitProcess(1);
}
