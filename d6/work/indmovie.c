#include <windows.h>
#include <mmsystem.h>
#include <digitalv.h>
#include <string.h>
#include "screen.h"
#include "d6glob.h"
#include "deep6.h"
#include "winmain.h"

#define __inline

#include <vfw.h>

#undef __inline

extern HWND gHWnd;

MCIERROR DevPlayMovie(u16 device, DWORD from, DWORD to)
{
	MCI_PLAY_PARMS play;
	MCI_ANIM_RECT_PARMS put;
	DWORD flags = 0;

	if (from) {
		flags = MCI_FROM;
		play.dwFrom = from;
	}
	if (to) {
		play.dwTo = to;
		flags |= MCI_TO;
	}
	put.dwCallback = 0;
	put.rc.left = put.rc.top = 0;
	put.rc.right = SCREEN_WIDTH;
	put.rc.bottom = SCREEN_HEIGHT;
	mciSendCommand(device, MCI_PUT, MCI_ANIM_RECT | MCI_ANIM_PUT_DESTINATION, (DWORD)&put);
	return mciSendCommand(device, MCI_PLAY, flags, (DWORD)&play);
}

int Movie_Init(const char *name)
{
	char path[256];
	MCI_ANIM_OPEN_PARMS open;
	MCI_ANIM_RECT_PARMS where;
	MCI_ANIM_WINDOW_PARMS window;
	MCIERROR error;

	strcpy(path, name);
	open.lpstrElementName = path;
	open.dwStyle = WS_CHILD;
	open.hWndParent = gHWnd;
	if (!mciSendCommand(0, MCI_OPEN, MCI_OPEN_ELEMENT | MCI_ANIM_OPEN_WS | MCI_ANIM_OPEN_PARENT, (DWORD)&open)) {
		error = mciSendCommand(open.wDeviceID, MCI_WHERE, MCI_ANIM_WHERE_SOURCE, (DWORD)&where);
		if (error)
			goto failed;
		if (gHWnd) {
			window.hWnd = gHWnd;
			error = mciSendCommand(open.wDeviceID, MCI_WINDOW,
			    MCI_ANIM_WINDOW_HWND | MCI_ANIM_WINDOW_ENABLE_STRETCH, (DWORD)&window);
			if (error)
				goto failed;
		}
	}
	return open.wDeviceID;
failed:
	mciGetErrorString(error, zStr, 255);
	D6Err(zStr);
	return -1;
}

int Movie_Fini(int device)
{
	MCI_GENERIC_PARMS close;
	MCIERROR error = mciSendCommand(device, MCI_CLOSE, MCI_WAIT, (DWORD)&close);

	if (error) {
		mciGetErrorString(error, zStr, 255);
		D6Err(zStr);
		return -1;
	}
	return 0;
}

int Movie_Play(const char *name)
{
	char path[256];
	MCI_ANIM_OPEN_PARMS open;
	MCI_DGV_STATUS_PARMS status;
	MCI_ANIM_RECT_PARMS where;
	MCI_ANIM_WINDOW_PARMS window;
	MCI_GENERIC_PARMS close;
	MCIERROR error;

	gMovieEscape = 0;
	strcpy(path, name);
	open.lpstrElementName = path;
	open.dwStyle = WS_CHILD;
	open.hWndParent = gHWnd;
	error = mciSendCommand(0, MCI_OPEN, MCI_OPEN_ELEMENT | MCI_ANIM_OPEN_WS | MCI_ANIM_OPEN_PARENT, (DWORD)&open);
	if (error)
		goto finished;
	error = mciSendCommand(open.wDeviceID, MCI_WHERE, MCI_ANIM_WHERE_SOURCE, (DWORD)&where);
	if (error)
		goto failed;
	if (gHWnd) {
		window.hWnd = gHWnd;
		error = mciSendCommand(open.wDeviceID, MCI_WINDOW, MCI_ANIM_WINDOW_HWND, (DWORD)&window);
		if (error)
			goto failed;
		DevPlayMovie(open.wDeviceID, 0, 0);
		status.dwItem = MCI_STATUS_MODE;
		error = mciSendCommand(open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status);
		if (error)
			goto failed;
		while (status.dwReturn != MCI_MODE_STOP) {
			if (GetAsyncKeyState(VK_ESCAPE)) {
				gMovieEscape = 1;
				break;
			}
			status.dwItem = MCI_STATUS_MODE;
			error = mciSendCommand(open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status);
			if (error)
				goto failed;
		}
		error = mciSendCommand(open.wDeviceID, MCI_CLOSE, MCI_WAIT, (DWORD)&close);
		if (error)
			goto failed;
	}
finished:
	if (error) {
failed:
		mciGetErrorString(error, zStr, 255);
		D6Err(zStr);
		return -1;
	}
	return 0;
}

int Movie_Test(void)
{
	char path[256];
	MCI_ANIM_OPEN_PARMS open;
	MCI_DGV_STATUS_PARMS status;
	MCI_ANIM_RECT_PARMS where;
	MCI_ANIM_WINDOW_PARMS window;
	MCI_GENERIC_PARMS close;
	MCIERROR error;

	strcpy(path, "townavi\\xintro.avi");
	open.lpstrElementName = path;
	open.dwStyle = WS_CHILD;
	open.hWndParent = gHWnd;
	error = mciSendCommand(0, MCI_OPEN, MCI_OPEN_ELEMENT | MCI_ANIM_OPEN_WS | MCI_ANIM_OPEN_PARENT, (DWORD)&open);
	if (error)
		goto finished;
	error = mciSendCommand(open.wDeviceID, MCI_WHERE, MCI_ANIM_WHERE_SOURCE, (DWORD)&where);
	if (error)
		goto failed;
	if (gHWnd) {
		window.hWnd = gHWnd;
		error = mciSendCommand(open.wDeviceID, MCI_WINDOW, MCI_ANIM_WINDOW_HWND, (DWORD)&window);
		if (error)
			goto failed;
		DevPlayMovie(open.wDeviceID, 0, 0);
		status.dwItem = MCI_STATUS_MODE;
		error = mciSendCommand(open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status);
		if (error)
			goto failed;
		while (status.dwReturn != MCI_MODE_STOP) {
			if (GetAsyncKeyState(VK_ESCAPE))
				break;
			status.dwItem = MCI_STATUS_MODE;
			error = mciSendCommand(open.wDeviceID, MCI_STATUS, MCI_STATUS_ITEM, (DWORD)&status);
			if (error)
				goto failed;
		}
		error = mciSendCommand(open.wDeviceID, MCI_CLOSE, MCI_WAIT, (DWORD)&close);
		if (error)
			goto failed;
	}
finished:
	if (error) {
failed:
		mciGetErrorString(error, zStr, 255);
		D6Err(zStr);
		return -1;
	}
	return 0;
}
