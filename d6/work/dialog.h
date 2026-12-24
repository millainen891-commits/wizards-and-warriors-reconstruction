#ifndef WW_DIALOG_H
#define WW_DIALOG_H

#define DIALOGSIZE_SMALL (0)
#define DIALOGSIZE_LARGE (1)
#define DIALOGSIZE_TRAP (2)
#define DIALOGSIZE_NUMOF (3)
#define LARGEDIALOG_Y (289)

#define DIALOGLINE_NUMOF (128)
#define DIALOGLINE_LEN (80)
#define DIALOGCOLOR_LEN (16)

#define MAX_DIALOGQUEUE (128)
#define DIALOGTIME_REPLY (10000000)

#define DIALOG_STRING (2)
#define DIALOG_NPC (3)
#define DIALOG_TEXT (4)
#define DIALOG_SHOP (5)

extern int gDialogYSizeIndex;
extern int gDialogSkullX[3];
extern int gDialogSkullY[3];
extern int gDialogQueueTimer;

int GetMaxDialogScroll(void);
void SetDialogScroll(int line);
void SetDialogStringColor(char *text, char color);
void SetDialogWindow(int size);
void UpdateDialogWindow(void);
void ClearDialogWindow(int update);
void DisplayDialogAlign3(char *first, char *second, char *third, int update);
void FixFormatDialogWindow(char *a, char *b, char *c, char *d, int update);
void DisplayDialogText(int redraw);
void DisplayDialogTrapReqText(int unused);
void QueueDialogMsgString(const char *msg);
void QueueDialogMsgText(int id);
void QueueDialogMsgNPC(const char *msg, int num);
void QueueDialogMsgSHOP(const char *msg, int num);
void CheckDialogQueue(void);
void InitDialogWindow(void);
void DoneDialogWindow(void);

#endif
