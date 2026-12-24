#ifndef WW_D6IOSYS_H
#define WW_D6IOSYS_H

#include "d6types.h"
#include "keybind.h"
#include "mouse.h"
#include "rect.h"

extern int g_mouse_X_axis;
extern int g_mouse_Y_axis;
extern Point g_DImouseMove;
extern u8 g_DImouseButtons[NUM_MOUSEBUTTS];
extern Binding *cmd_bindings;
extern int g_keymode;

int SetGameMouseParams(void);
int RestoreSystemMouseParams(void);
void DI_Kill(void);
int DI_Init(void);
int IO_KeyDown(int key);
void DI_FlushKeyboardBuffer(void);
int DI_FillKeyboardBuffer(void);
int DI_InitKeyboard(void);
int GetMouseButton(int button);
int DI_ParseMouseBuffer(void);
int DI_InitMouse(void);
void Init_Bindings(void);
void KeyBind_Delete(u8 key);
void KeyBind_Wipe(void);
void KeyBind_Add(u8 key, const char *name, u8 mode);
void KeyBind_Input(int mode);
int FetchKeyName(u8 key, char *out);
u8 KeyBind_FindVKey(const char *name);
int KeyBind_Query(u8 key, char *out);
void WriteConfigKBD(void);

#endif
