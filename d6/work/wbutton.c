#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stddef.h>
#include "bmp16.h"
#include "d6glob.h"
#include "menu.h"
#include "msgreq.h"
#include "screen.h"
#include "wbutton.h"

Point g_dragDelta;
extern void D6_Bitmap_XDrawArea16(Bmp16 *, int, int, int, int, Canvas *, int, int);

ChatWindow *ChatWindow_Create(Size size, const char *name)
{
	int i;
	ChatWindow *w = calloc(sizeof(ChatWindow), 1);

	if (!w) {
		D6Debug("WOLAPIAI: Error allocating chat window!", 1);
		ChatWindow_Destroy(w);
		return NULL;
	}
	w->size.width = size.width;
	w->size.height = size.height;
	w->pos.x = 0;
	w->pos.y = 0;
	w->font = 6;
	w->line = malloc(size.height * sizeof(char *));
	if (!w->line) {
		D6Debug("WOLAPIAI: Error allocating chat buffer lines!", 1);
		ChatWindow_Destroy(w);
		return NULL;
	}
	for (i = 0; i < size.height; i++) {
		w->line[i] = malloc(size.width);
		if (!w->line[i]) {
			D6Debug("WOLAPIAI: Error allocating chat buffer!", 1);
			ChatWindow_Destroy(w);
			return NULL;
		}
		strcpy(w->line[i], "");
	}
	if (name)
		w->background = Bmp16_LoadFromBMP(name);
	return w;
}

int ChatWindow_Destroy(ChatWindow *window)
{
	int i;

	if (!window)
		return -1;
	if (window->size.height >= 0 && window->line) {
		for (i = 0; i < window->size.height; i++) {
			if (window->line[i]) {
				free(window->line[i]);
				window->line[i] = NULL;
			}
		}
		free(window->line);
	}
	if (window->background)
		Bitmap_Free(window->background);
	free(window);
	return 0;
}

int ChatWindow_SetFont(ChatWindow *window, int font)
{
	if (!window)
		return -1;
	window->font = font;
	return 0;
}

int ChatWindow_SetPosition(ChatWindow *window, Point pos)
{
	if (!window)
		return -1;
	window->pos.x = pos.x;
	window->pos.y = pos.y;
	return 0;
}

int ChatWindow_SetSize(ChatWindow *window, Size size)
{
	if (!window)
		return -1;
	window->size.width = size.width;
	window->size.height = size.height;
	return 0;
}

int ChatWindow_MakeRoomForLine(ChatWindow *window)
{
	int i;

	for (i = 0; i < window->size.height - 1; i++)
		strcpy(window->line[i], window->line[i + 1]);
	return 0;
}

int ChatWindow_AddLine(ChatWindow *w, const char *text)
{
	const char *space;
	const char *next;
	int length;

	next = text;
	if (!w)
		return -1;
	while (strlen(next) >= w->size.width) {
		ChatWindow_MakeRoomForLine(w);
		space = next + w->size.width;
		while (*space != ' ') {
			space--;
		}
		length = space - next;
		strncpy(w->line[w->size.height - 1], next, length);
		w->line[w->size.height - 1][length] = 0;
		next = space;
	}
	ChatWindow_MakeRoomForLine(w);
	strcpy(w->line[w->size.height - 1], next);
	return 0;
}

int ChatWindow_Draw(ChatWindow *w)
{
	Point at;
	int i;

	if (!w)
		return -1;
	if (w->background)
		D6_Bitmap_Draw16(w->background, gCanvas, w->pos);
	at.x = w->pos.x;
	at.y = w->pos.y;
	for (i = 0; i < w->size.height; i++) {
		if (strlen(w->line[i]))
			Text_FGSTR(w->font, w->line[i], at.x, at.y, 0);
		at.y += gFont[w->font]->height;
	}
	return 0;
}

Button *Button_Create(const char *up, const char *down)
{
	Button *button = calloc(sizeof(Button), 1);

	if (!button)
		return NULL;
	strcpy(button->text, "");
	button->image[BUTTON_UP] = Bmp16_LoadFromBMP(up);
	button->image[BUTTON_DOWN] = Bmp16_LoadFromBMP(down);
	button->pos.x = 0;
	button->pos.y = 0;
	button->size.width = button->image[BUTTON_UP]->size.width;
	button->size.height = button->image[BUTTON_UP]->size.height;
	button->state = BUTTON_UP;
	return button;
}

Button *Button_Mask_Create(const char *up, const char *down, unsigned mask)
{
	Button *button = calloc(sizeof(Button), 1);

	if (!button)
		return NULL;
	strcpy(button->text, "");
	button->image[BUTTON_UP] = Bmp16_MaskLoadFromBMP(up, mask);
	button->image[BUTTON_DOWN] = Bmp16_MaskLoadFromBMP(down, mask);
	button->pos.x = 0;
	button->pos.y = 0;
	button->size.width = button->image[BUTTON_UP]->size.width;
	button->size.height = button->image[BUTTON_UP]->size.height;
	button->state = BUTTON_UP;
	return button;
}

int Button_SetText(Button *button, const char *text)
{
	if (!button)
		return -1;
	strcpy(button->text, text);
	return 0;
}

int Button_Destroy(Button *button)
{
	if (!button)
		return -1;
	if (button->image[BUTTON_UP])
		Bitmap_Free(button->image[BUTTON_UP]);
	if (button->image[BUTTON_DOWN])
		Bitmap_Free(button->image[BUTTON_DOWN]);
	free(button);
	return 0;
}

int Button_SetState(Button *button, int state)
{
	if (!button)
		return -1;
	if (state != BUTTON_DOWN && state != BUTTON_UP)
		return -2;
	button->state = state;
	return 0;
}

int Button_GetState(Button *button)
{
	if (!button)
		return -1;
	if (button->state != BUTTON_DOWN && button->state != BUTTON_UP)
		return -2;
	return button->state;
}

int Button_SetPosition(Button *button, Point pos)
{
	if (!button)
		return -1;
	button->pos.x = pos.x;
	button->pos.y = pos.y;
	return 0;
}

int Button_SetSize(Button *button, Size size)
{
	if (!button)
		return -1;
	button->size.width = size.width;
	button->size.height = size.height;
	return 0;
}

int Button_Draw(Button *b)
{
	Point center;
	int half;
	const char *caption;

	if (!b)
		return -1;
	D6_Bitmap_Draw16(b->image[b->state], gCanvas, b->pos);
	caption = b->text;
	if (caption) {
		center.x = b->pos.x + b->image[b->state]->size.width / 2;
		center.x -= Font_StrWidth(6, caption) / 2;
		center.y = b->pos.y + b->image[b->state]->size.height / 2;
		half = gFont[6]->height / 2;
		if (b->state)
			Text_FGSTR(6, caption, center.x + 1, center.y - half + 1, 0);
		else
			Text_FGSTR(6, caption, center.x, center.y - half, 0);
	}
	return 0;
}

int Button_Draw_Trans(Button *b)
{
	Point center;
	int half;
	const char *caption;

	if (!b)
		return -1;
	D6_Bitmap_XDraw16(b->image[b->state], gCanvas, b->pos);
	caption = b->text;
	if (caption) {
		center.x = b->pos.x + b->image[b->state]->size.width / 2;
		center.x -= Font_StrWidth(6, caption) / 2;
		center.y = b->pos.y + b->image[b->state]->size.height / 2;
		half = gFont[6]->height / 2;
		if (b->state)
			Text_FGSTR(6, caption, center.x + 1, center.y - half + 1, 0);
		else
			Text_FGSTR(6, caption, center.x, center.y - half, 0);
	}
	return 0;
}

int Button_XDraw(Button *button)
{
	if (!button)
		return -1;
	D6_Bitmap_XDraw16(button->image[button->state], gCanvas, button->pos);
	return 0;
}

PingIndicator *PingIndicator_Create(void)
{
	PingIndicator *ping = calloc(sizeof(PingIndicator), 1);

	if (!ping)
		return NULL;
	ping->count = 0;
	ping->images = NULL;
	ping->pos.x = 0;
	ping->pos.y = 0;
	ping->state = 0;
	ping->maximum = 1000;
	ping->current = 0;
	return ping;
}

int PingIndicator_Destroy(PingIndicator *ping)
{
	int i;

	if (!ping)
		return -1;
	for (i = 0; i < ping->count; i++) {
		if (ping->images && ping->images[i])
			free(ping->images[i]);
	}
	free(ping);
	return 0;
}

int PingIndicator_SetMaxPingVal(PingIndicator *ping, int maximum)
{
	if (!ping)
		return -1;
	ping->maximum = maximum;
	return 0;
}

int PingIndicator_SetCurrentPingVal(PingIndicator *ping, int current)
{
	if (!ping)
		return -1;
	ping->current = current;
	return 0;
}

int PingIndicator_SetStateNum(PingIndicator *ping, int count)
{
	if (!ping)
		return -1;
	ping->count = count;
	return 0;
}

int PingIndicator_SetState(PingIndicator *ping, int state)
{
	if (!ping)
		return -1;
	ping->state = state;
	return 0;
}

int PingIndicator_LoadBmps(PingIndicator *ping, const char *name, ...)
{
	char names[128][32];
	va_list args;
	int i, count = 0;
	const char *file = name;

	if (!ping)
		return -1;
	va_start(args, name);
	while (file) {
		strcpy(names[count], file);
		count++;
		file = va_arg(args, const char *);
	}
	va_end(args);
	ping->images = malloc(count * sizeof(*ping->images));
	for (i = 0; i < count; i++)
		ping->images[i] = Bmp16_LoadFromBMP(names[i]);
	ping->count = count;
	return 0;
}

int PingIndicator_Draw(PingIndicator *ping)
{
	if (!ping)
		return -1;
	if (ping->state >= ping->count)
		return -2;
	D6_Bitmap_Draw16(ping->images[ping->state], gCanvas, ping->pos);
	return 0;
}

ScrollBar *ScrollBar_Create(void)
{
	ScrollBar *bar = calloc(sizeof(ScrollBar), 1);

	if (!bar)
		return NULL;
	bar->current = 0;
	bar->total = 0;
	bar->up = NULL;
	bar->down = NULL;
	bar->background = NULL;
	bar->pos.x = 607;
	bar->pos.y = 27;
	bar->size.width = 20;
	bar->size.height = 386;
	bar->indicator = NULL;
	return bar;
}

int ScrollBar_Destroy(ScrollBar *bar)
{
	if (!bar)
		return -1;
	if (bar->up)
		Button_Destroy(bar->up);
	if (bar->down)
		Button_Destroy(bar->down);
	if (bar->indicator)
		Button_Destroy(bar->indicator);
	free(bar);
	return 0;
}

int ScrollBar_SetCurrentItem(ScrollBar *bar, int current)
{
	if (!bar)
		return -1;
	bar->current = current;
	return 0;
}

int ScrollBar_SetTotalItem(ScrollBar *bar, int total)
{
	if (!bar)
		return -1;
	bar->total = total;
	return 0;
}

int ScrollBar_SetPosition(ScrollBar *bar, Point pos)
{
	if (!bar)
		return -1;
	bar->pos.x = pos.x;
	bar->pos.y = pos.y;
	return 0;
}

int ScrollBar_SetSize(ScrollBar *bar, Size size)
{
	if (!bar)
		return -1;
	bar->size.width = size.width;
	bar->size.height = size.height;
	return 0;
}

int ScrollBar_LoadBackground(ScrollBar *bar, const char *name)
{
	if (!bar)
		return -1;
	bar->background = Bmp16_LoadFromBMP(name);
	return 0;
}

int ScrollBar_LoadIndicator(ScrollBar *bar, const char *up, const char *down)
{
	if (!bar)
		return -1;
	bar->indicator = Button_Create(up, down);
	return 0;
}

int ScrollBar_LoadButtons(ScrollBar *bar, const char *up1, const char *up2,
	const char *down1, const char *down2)
{
	if (!bar)
		return -1;
	bar->up = Button_Create(up1, up2);
	bar->down = Button_Create(down1, down2);
	return 0;
}

int ScrollBar_OnIndicator(ScrollBar *bar, Point click)
{
	Point origin;

	origin.x = bar->pos.x;
	origin.y = bar->pos.y;

	origin.y += 15;
	origin.y += ((float)bar->current / bar->total) * (bar->size.height - 30);
	if (click.x > origin.x && click.y > origin.y &&
	    click.x < origin.x + 15 && click.y < origin.y + 15) {
		g_dragDelta.x = click.x - origin.x;
		g_dragDelta.y = click.y - origin.y;
		return 1;
	}
	g_dragDelta.x = 0;
	g_dragDelta.y = 0;
	return 0;
}

int ScrollBar_Drag(ScrollBar *bar, Point click)
{
	int current;
	int drag;
	double height;

	height = bar->size.height;
	drag = (click.y - g_dragDelta.y - bar->pos.y - 15) * bar->total;
	current = drag / (height - 30.0);
	if (current < 0)
		current = 0;
	if (current > bar->total)
		current = bar->total;
	bar->current = current;
	return 0;
}

int ScrollBar_Drop(ScrollBar *bar, Point click)
{
	return 0;
}

int ScrollBar_ScrollUp(ScrollBar *bar)
{
	if (bar->current >= 1)
		bar->current--;
	return 0;
}

int ScrollBar_ScrollDown(ScrollBar *bar)
{
	if (bar->current < bar->total)
		bar->current++;
	return 0;
}

int ScrollBar_Draw(ScrollBar *bar)
{
	Point pos;

	if (!bar)
		return -1;
	if (bar->background)
		D6_Bitmap_Draw16(bar->background, gCanvas, bar->pos);
	pos.x = bar->pos.x;
	pos.y = bar->pos.y;
	Button_SetPosition(bar->up, pos);
	Button_Draw(bar->up);
	pos.x = bar->pos.x;
	pos.y = bar->pos.y;
	pos.y += bar->size.height;
	Button_SetPosition(bar->down, pos);
	Button_Draw(bar->down);
	pos.x = bar->pos.x + 1;
	pos.y = bar->pos.y;
	pos.y += 15;
	if (bar->total)
		pos.y += ((float)bar->current / bar->total) * (bar->size.height - 30);
	Button_SetPosition(bar->indicator, pos);
	Button_XDraw(bar->indicator);
	return 0;
}

TextBox *TextBox_Create(unsigned capacity)
{
	TextBox *box = calloc(sizeof(TextBox), 1);

	if (!box)
		return NULL;
	box->capacity = capacity;
	box->buffer = malloc(capacity);
	strcpy(box->buffer, "");
	box->font = 6;
	box->size.width = gFont[6]->height + 8;
	box->size.height = gFont[6]->width + 8;
	box->pos.x = 0;
	box->pos.y = 0;
	box->background = NULL;
	return box;
}

int TextBox_Destroy(TextBox *box)
{
	if (!box)
		return -1;
	if (box->background)
		Bitmap_Free(box->background);
	if (box->buffer)
		free(box->buffer);
	free(box);
	return 0;
}

int TextBox_SetSize(TextBox *box, Size size)
{
	if (!box)
		return -1;
	box->size.width = size.width;
	box->size.height = size.height;
	return 0;
}

int TextBox_SetPosition(TextBox *box, Point pos)
{
	if (!box)
		return -1;
	box->pos.x = pos.x;
	box->pos.y = pos.y;
	return 0;
}

int TextBox_LoadBackground(TextBox *box, const char *name)
{
	if (!box)
		return -1;
	if (name)
		box->background = Bmp16_LoadFromBMP(name);
	return 0;
}

int TextBox_Clear(TextBox *box)
{
	if (!box)
		return -1;
	if (!box->buffer)
		return -2;
	strcpy(box->buffer, "");
	return 0;
}

int TextBox_AddChar(TextBox *box, char c)
{
	unsigned length;

	if (!box)
		return -1;
	if (!box->buffer)
		return -2;
	if (strlen(box->buffer) >= box->capacity)
		return -3;
	length = strlen(box->buffer);
	box->buffer[length] = c;
	box->buffer[length + 1] = 0;
	return 0;
}

int TextBox_Backspace(TextBox *box)
{
	unsigned length;

	if (!box)
		return -1;
	if (!box->buffer)
		return -2;
	length = strlen(box->buffer);
	if (length == 0)
		return -3;
	box->buffer[length - 1] = 0;
	return 0;
}

int TextBox_SetFont(TextBox *box, int font)
{
	if (!box)
		return -1;
	box->font = font;
	return 0;
}

int TextBox_SetBuffer(TextBox *box, const char *text)
{
	if (!box)
		return -1;
	if (!box->buffer)
		return -2;
	if (strlen(text) >= box->capacity)
		return -3;
	strcpy(box->buffer, text);
	return 0;
}

int TextBox_Draw(TextBox *box)
{
	if (!box)
		return -1;
	if (box->background)
		D6_Bitmap_Draw16(box->background, gCanvas, box->pos);
	if (strlen(box->buffer))
		Text_FGSTR(box->font, box->buffer, box->pos.x, box->pos.y + 8, 0);
	return 0;
}

ProgressIndicator *ProgressIndicator_Create(const char *back, const char *front)
{
	ProgressIndicator *progress = calloc(sizeof(ProgressIndicator), 1);

	memset(progress, 0, sizeof(*progress));
	if (back)
		progress->background = Bmp16_LoadFromBMP(back);
	if (front)
		progress->foreground = Bmp16_LoadFromBMP(front);
	return progress;
}

void ProgressIndicator_Destroy(ProgressIndicator *progress)
{
	if (progress->background)
		Bitmap_Free(progress->background);
	if (progress->foreground)
		Bitmap_Free(progress->foreground);
	memset(progress, 0, sizeof(*progress));
	free(progress);
}

int ProgressIndicator_Draw(ProgressIndicator *p, Canvas *canvas)
{
	Rect area;

	if (p->background)
		D6_Bitmap_XDraw16(p->background, canvas, p->pos);
	if (p->foreground) {
		area.left = 0;
		area.top = 0;
		if (p->total)
			area.right = (float)p->current / p->total * p->foreground->size.width;
		else
			area.right = 0;
		area.bottom = p->foreground->size.height;
		if (area.right != area.left) {
			D6_Bitmap_XDrawArea16(p->foreground, area.left, area.top,
				area.right - area.left, area.bottom - area.top, canvas,
				p->pos.x + 14, p->pos.y + 50);
		}
	}
	return 0;
}

int ProgressIndicator_SetPosition(ProgressIndicator *progress, Point pos)
{
	progress->pos = pos;
	return 0;
}

int ProgressIndicator_SetTotal(ProgressIndicator *progress, int total)
{
	progress->total = total;
	return 0;
}

int ProgressIndicator_SetCurrent(ProgressIndicator *progress, int current)
{
	progress->current = current;
	return 0;
}
