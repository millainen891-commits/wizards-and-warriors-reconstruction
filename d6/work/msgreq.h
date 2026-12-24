#ifndef WW_MSGREQ_H
#define WW_MSGREQ_H

#include "d6types.h"

void MsgReqInputStr(char *text, int x, int y, int maximum);
int MsgReqInputStrVerify(char *text, int x, int y, int maximum, int left, int right);
int MsgReqSpokeInputStrVerify(void *context, char *text, int x, int y, int baseline, int maximum, int left,
	int right, int font);
Window *MsgReqWindow(int x, int y, int capture);
void FreeMsgReqWindow(Window *window);
void MsgReqWindow_Update(Window *window);
void DrawMsgReq(int x, int y, int insert);
void D6WarnSpoke(const char *message, int pc, int mode);
void D6Warn(const char *msg);
Window *MessageWindow(const char *msg);
int YNReqSpoke(const char *message, int pc, int mode);
int YNReq(const char *msg);
void D6DebugMessage(const char *msg, int wait, int color);
void D6Debug(const char *msg, int wait);

#endif
