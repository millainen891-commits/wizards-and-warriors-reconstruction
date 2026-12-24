#ifndef WW_BODY_H
#define WW_BODY_H

#include "d6types.h"

extern float g_lean_table[10];
extern float g_bob_table[16];
extern float g_fLastCamBase;
extern float g_fCamCatchSpeed;
extern int g_it_right;
extern int g_it_left;
extern int g_it_bob;
extern u8 player_forward;
extern u8 player_back;
extern u8 player_moveright;
extern u8 player_moveleft;
extern u8 player_jump;
extern u8 player_lookup;
extern u8 player_lookdown;
extern u8 player_lookright;
extern u8 player_lookleft;
extern u8 player_run;
extern int vc_dobob;

void ViewCam_Walking(GraphObj *object);

#endif
