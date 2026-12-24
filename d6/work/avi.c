#include <windows.h>
#include <string.h>
#include "avi.h"

#define __inline

#include <vfw.h>

#undef __inline

#define MAX_AVIFILES (4)
#define MAX_AVISTREAMS (4)

HDC Avi__hdc[MAX_AVIFILES][MAX_AVISTREAMS];

void *Avi__bits[MAX_AVIFILES][MAX_AVISTREAMS];
PAVIFILE Avi__pfile[MAX_AVIFILES];
AVICOMPRESSOPTIONS Avi__options[MAX_AVIFILES][MAX_AVISTREAMS];
AVISTREAMINFO Avi__streaminfo[MAX_AVIFILES][MAX_AVISTREAMS];
PAVISTREAM Avi__pstream[MAX_AVIFILES][MAX_AVISTREAMS];
PGETFRAME Avi__pgetframe[MAX_AVIFILES][MAX_AVISTREAMS];
HDRAWDIB Avi__drawdib[MAX_AVIFILES][MAX_AVISTREAMS];
AVICOMPRESSOPTIONS *Avi__poptions[MAX_AVIFILES][MAX_AVISTREAMS];
HBITMAP Avi__hbitmap[MAX_AVIFILES][MAX_AVISTREAMS];
HWND Avi__hwnd;

extern int Avi__DrawInit(int, int, BITMAPINFO *);
extern int Avi__DrawFini(int, int);
extern int Avi__StreamInit(int, BITMAPINFO *);
extern int Avi__StreamsInit(int, BITMAPINFO *);

int Avi__Init(HWND window)
{
	Avi__hwnd = window;
	AVIFileInit();
	return 0;
}

int Avi__Fini(void)
{
	int i;

	for (i = 0; i < MAX_AVIFILES; i++)
		Avi__FileFini(i);
	Avi__hwnd = 0;
	AVIFileExit();
	return 0;
}

int Avi__FileHandleFind(void)
{
	int i;

	for (i = 0; i < MAX_AVIFILES; i++)
		if (!Avi__pfile[i])
			return i;
	return -1;
}

int Avi__FileFini(int file)
{
	int i;

	for (i = 0; i < MAX_AVISTREAMS; i++) {
		Avi__DrawFini(file, i);
		if (Avi__pgetframe[file][i]) {
			AVIStreamGetFrameClose(Avi__pgetframe[file][i]);
			Avi__pgetframe[file][i] = 0;
		}
		if (Avi__drawdib[file][i]) {
			DrawDibClose(Avi__drawdib[file][i]);
			Avi__drawdib[file][i] = 0;
		}
		if (Avi__pstream[file][i]) {
			AVIStreamRelease(Avi__pstream[file][i]);
			Avi__pstream[file][i] = 0;
		}
		if (Avi__poptions[file][i])
			Avi__poptions[file][i] = 0;
		memset(&Avi__options[file][i], 0, sizeof(AVICOMPRESSOPTIONS));
		memset(&Avi__streaminfo[file][i], 0, sizeof(AVISTREAMINFO));
	}
	if (Avi__pfile[file]) {
		AVIFileRelease(Avi__pfile[file]);
		Avi__pfile[file] = 0;
	}
	return 0;
}

#define FOURCC_INDEO4 mmioFOURCC('I', 'V', '4', '1')

typedef struct IndeoState {
	DWORD size;
	DWORD fourcc;
	DWORD version;
	DWORD type;
	DWORD environment;
	DWORD flags;
} IndeoState;

int Avi__FileInit(const char *name, BITMAPINFO *format)
{
	HIC codec;
	AVISTREAMINFO info;

	struct { IndeoState header; DWORD settings[15]; } state;
	struct { IndeoState header; DWORD settings[5]; } capabilities;
	int result, file = Avi__FileHandleFind();

	if (file < 0)
		return -1;
	Avi__FileFini(file);
	result = file;
	if (AVIFileOpen(&Avi__pfile[file], name, OF_READ, 0))
		return -2;
	if (Avi__StreamInit(file, format) < 0)
		return -3;
	codec = ICLocate(ICTYPE_VIDEO, FOURCC_INDEO4, &format->bmiHeader, 0, ICMODE_DECOMPRESS);
	AVIStreamInfo(Avi__pstream[0][0], &info, sizeof(info));
	if (info.fccHandler == FOURCC_INDEO4) {
		capabilities.header.size = sizeof(capabilities);
		capabilities.header.fourcc = FOURCC_INDEO4;
		capabilities.header.version = 0x10001;
		capabilities.header.type = 3;
		capabilities.header.environment = 2;
		capabilities.header.flags = 0x80000000UL;
		ICGetState(codec, &capabilities, sizeof(capabilities));
		state.header.size = sizeof(state);
		state.header.fourcc = FOURCC_INDEO4;
		state.header.version = 0x10001;
		state.header.type = 1;
		state.header.environment = 2;
		state.header.flags = 0x80000000UL;
		ICGetState(codec, &state, sizeof(state));
	}
	return result;
}

int Avi__StreamInit(int file, BITMAPINFO *format)
{
	int i;
	HRESULT error;

	for (i = 0; i < MAX_AVISTREAMS; i++) {
		error = AVIFileGetStream(Avi__pfile[file], &Avi__pstream[file][i], 0, i);
		if (error == AVIERR_MEMORY)
			return -1;
		if (error)
			break;
	}
	if (!Avi__pstream[file][0]) {
		if (Avi__pfile[file])
			AVIFileRelease(Avi__pfile[file]);
		return -2;
	}
	if (Avi__StreamsInit(file, format) < 0)
		return -3;
	return 0;
}

int Avi__StreamsInit(int file, BITMAPINFO *format)
{
	int i;

	for (i = 0; i < MAX_AVISTREAMS; i++) {
		if (Avi__pstream[file][i]) {
			if (AVIStreamInfo(Avi__pstream[file][i], &Avi__streaminfo[file][i], sizeof(AVISTREAMINFO)))
				return -1;
			Avi__poptions[file][i] = &Avi__options[file][i];
			memset(&Avi__options[file][i], 0, sizeof(AVICOMPRESSOPTIONS));
			Avi__options[file][i].fccType = Avi__streaminfo[file][i].fccType;
			switch (Avi__streaminfo[file][i].fccType) {
			case streamtypeVIDEO:
				Avi__options[file][i].dwFlags = AVICOMPRESSF_VALID | AVICOMPRESSF_KEYFRAMES | AVICOMPRESSF_DATARATE;
				Avi__options[file][i].fccHandler = 0;
				Avi__options[file][i].dwQuality = -1;
				Avi__options[file][i].dwKeyFrameEvery = -1;
				Avi__options[file][i].dwBytesPerSecond = 0;
				Avi__options[file][i].dwInterleaveEvery = 1;
				if (Avi__DrawInit(file, i, format) < 0)
					return -2;
				break;
			}
			if (Avi__streaminfo[file][i].fccType == streamtypeVIDEO) {
				Avi__pgetframe[file][i] = AVIStreamGetFrameOpen(Avi__pstream[file][i], 0);
				if (!Avi__pgetframe[file][i])
					return -3;
				Avi__drawdib[file][i] = DrawDibOpen();
				if (!Avi__drawdib[file][i])
					return -4;
			}
		}
	}
	return 0;
}

BITMAPINFO *Avi__bmi[MAX_AVIFILES][MAX_AVISTREAMS];

int Avi__DrawInit(int file, int stream, BITMAPINFO *format)
{
	Avi__hdc[file][stream] = CreateCompatibleDC(GetDC(Avi__hwnd));
	if (!Avi__hdc[file][stream])
		return -1;
	Avi__hbitmap[file][stream] = CreateDIBSection(Avi__hdc[file][stream], format, DIB_RGB_COLORS,
	    &Avi__bits[file][stream], 0, 0);
	if (!Avi__hbitmap[file][stream])
		return -2;
	SelectObject(Avi__hdc[file][stream], Avi__hbitmap[file][stream]);
	Avi__bmi[file][stream] = format;
	return 0;
}

int Avi__DrawFini(int file, int stream)
{
	if (Avi__hdc[file][stream]) {
		DeleteDC(Avi__hdc[file][stream]);
		Avi__hdc[file][stream] = 0;
	}
	if (Avi__hbitmap[file][stream]) {
		DeleteObject(Avi__hbitmap[file][stream]);
		Avi__hbitmap[file][stream] = 0;
	}
	Avi__bmi[file][stream] = 0;
	return 0;
}

void Avi__FrameCopy16(const u16 *src, unsigned width, int height, u16 *dst,
	int x, int y, int pitch)
{
	int i;

	dst += y * pitch + x;
	for (i = 0; i < height; i++) {
		memcpy(dst, src, width * sizeof(*src));
		src += width;
		dst += pitch;
	}
}

int Avi__FrameGet(int file, int stream, int frame)
{
	AVISTREAMINFO info;
	BITMAPINFOHEADER *image;

	if (!Avi__pstream[file][stream])
		return -1;
	if (AVIStreamInfo(Avi__pstream[file][stream], &info, sizeof(info)))
		return -2;
	if (info.fccType != streamtypeVIDEO)
		return -3;
	if (!Avi__pgetframe[file][stream])
		return -4;
	image = AVIStreamGetFrame(Avi__pgetframe[file][stream], frame);
	if (!image)
		return -5;
	if (!DrawDibDraw(Avi__drawdib[file][stream], Avi__hdc[file][stream], 0, 0, -1, -1,
	    image, 0, 0, 0, -1, -1, 0))
		return -6;
	return 0;
}

int Avi__FrameDraw(HDC dc, int file, int stream, RECT rect, int frame, int mode, int x, int y)
{
	AVISTREAMINFO info;
	BITMAPINFOHEADER *image;

	if (!Avi__pstream[file][stream])
		return -1;
	if (AVIStreamInfo(Avi__pstream[file][stream], &info, sizeof(info)))
		return -2;
	if (info.fccType != streamtypeVIDEO)
		return -3;
	if (!Avi__pgetframe[file][stream])
		return -4;
	image = AVIStreamGetFrame(Avi__pgetframe[file][stream], frame);
	if (!image)
		return -5;
	if (mode == 'DECO' || mode == 'BOTH') {
		if (!DrawDibDraw(Avi__drawdib[file][stream], Avi__hdc[file][stream], 0, 0, -1, -1,
		    image, 0, 0, 0, -1, -1, 0))
			return -6;
	}
	y = 400 - y;
	if (mode < 'AAAA') {
		float dx, dy;
		float destY, destX;
		float cx, cy, zoom;
		float height, width;
		float srcw, srch, radius;

		zoom = mode;
		destX = 0;
		destY = 0;
		width = 440.0f;
		height = 400.0f;
		radius = 220.0f;
		dx = x - width / 2.0f;
		dy = y - height / 2.0f;

		if (zoom > 220.0f / 3.0f)
			zoom = 220.0f / 3.0f;
		srcw = width - 2.0f * zoom;
		srch = height - 2.0f * zoom * height / width;
		if (zoom <= radius) {
			cx = width * 0.5f + zoom * dx * (1.0f / radius);
			cy = height * 0.5f + zoom * dy * (1.0f / radius);
		} else {
			cx = x;
			cy = y;
		}
		cx -= srcw * 0.5f;
		cy -= srch * 0.5f;
		if (StretchDIBits(dc, (int)destX + rect.left, (int)destY + rect.top, width, height, cx, cy, srcw, srch,
		    Avi__bits[file][stream], Avi__bmi[file][stream], DIB_RGB_COLORS, SRCCOPY) == GDI_ERROR)
			return -7;
	}
	if (mode == 'DRAW' || mode == 'BOTH') {
		if (!BitBlt(dc, rect.left, rect.top, rect.right - rect.left, rect.bottom - rect.top,
		    Avi__hdc[file][stream], 0, 0, SRCCOPY))
			return -8;
	}
	return 0;
}

void *Avi__GetBits(int file, int stream)
{
	return Avi__bits[file][stream];
}
