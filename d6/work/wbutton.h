#ifndef WW_WBUTTON_H
#define WW_WBUTTON_H

#include "bitmap.h"
#include "rect.h"

#define BUTTON_UP (0)
#define BUTTON_DOWN (1)

typedef struct ChatWindow {
	char **line;
	Size size;
	Point pos;
	Bmp16 *background;
	int font;
} ChatWindow;

typedef struct Button {
	Bmp16 *image[2];
	Point pos;
	char text[32];
	Size size;
	int state;
} Button;

typedef struct PingIndicator {
	int count;
	Bmp16 **images;
	Point pos;
	int state;
	int maximum;
	int current;
} PingIndicator;

typedef struct ScrollBar {
	int current;
	int total;
	Button *up;
	Button *down;
	Point pos;
	Size size;
	Button *indicator;
	Bmp16 *background;
} ScrollBar;

typedef struct TextBox {
	Size size;
	Point pos;
	int font;
	unsigned capacity;
	char *buffer;
	Bmp16 *background;
} TextBox;

typedef struct ProgressIndicator {
	Point pos;
	Bmp16 *background;
	Bmp16 *foreground;
	int total;
	int current;
} ProgressIndicator;

ChatWindow *ChatWindow_Create(Size size, const char *name);
int ChatWindow_Destroy(ChatWindow *window);
int ChatWindow_SetPosition(ChatWindow *window, Point pos);
int ChatWindow_AddLine(ChatWindow *w, const char *text);
int ChatWindow_Draw(ChatWindow *w);
Button *Button_Create(const char *up, const char *down);
Button *Button_Mask_Create(const char *up, const char *down, unsigned mask);
int Button_Destroy(Button *button);
int Button_SetState(Button *button, int state);
int Button_GetState(Button *button);
int Button_SetPosition(Button *button, Point pos);
int Button_Draw(Button *b);
int Button_Draw_Trans(Button *b);
int Button_XDraw(Button *button);
TextBox *TextBox_Create(unsigned capacity);
int TextBox_Destroy(TextBox *box);
int TextBox_SetSize(TextBox *box, Size size);
int TextBox_SetPosition(TextBox *box, Point pos);
int TextBox_Clear(TextBox *box);
int TextBox_AddChar(TextBox *box, char c);
int TextBox_Backspace(TextBox *box);
int TextBox_Draw(TextBox *box);

#endif
