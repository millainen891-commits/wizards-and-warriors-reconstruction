#include <conio.h>
#include <stdlib.h>
#include "d6types.h"
#include "bitmap.h"
#include "rect.h"
#include "polygon.h"
#include "screen.h"
#include "poly.h"

#define SWAP(a, b) {temp = a; a = b; b = temp;}

#define DRAW_POLYGON(PointList, Color, Shape, X, Y) \
	Polygon.Length = sizeof(PointList) / sizeof(Point); \
	Polygon.PointPtr = PointList; \
	FillPolygon(&Polygon, Color, Shape, X, Y, bmp);

struct EdgeState {
	struct EdgeState *NextEdge;
	int X;
	int StartY;
	int WholePixelXMove;
	int XDirection;
	int ErrorTerm;
	int ErrorTermAdjUp;
	int ErrorTermAdjDown;
	int Count;
};

void DrawHorizontalLineSeg(int, int, int, int, Bitmap *);
static void BuildGET(struct PointListHeader *, struct EdgeState *, int, int);
static void MoveXSortedToAET(int);
static void ScanOutAET(int, int, Bitmap *);
static void AdvanceAET(void);
static void XSortAET(void);
static void DrawPixel(int, int, int, Bitmap *);

static struct EdgeState *GETPtr, *AETPtr;

int FillPolygon(struct PointListHeader *VertexList, int Color, int PolygonShape, int XOffset, int YOffset, Bitmap *bmp)
{
	struct EdgeState *EdgeTableBuffer;
	int CurrentY;

	if (VertexList->Length < 3)
		return(1);
	if ((EdgeTableBuffer = (struct EdgeState *)(malloc(sizeof(struct EdgeState) * VertexList->Length))) == NULL)
		return(0);
	BuildGET(VertexList, EdgeTableBuffer, XOffset, YOffset);
	AETPtr = NULL;
	CurrentY = GETPtr->StartY;
	while ((GETPtr != NULL) || (AETPtr != NULL)) {
		MoveXSortedToAET(CurrentY);
		ScanOutAET(CurrentY, Color, bmp);
		AdvanceAET();
		XSortAET();
		CurrentY++;
	}
	free(EdgeTableBuffer);
	return(1);
}

static void BuildGET(struct PointListHeader *VertexList, struct EdgeState *NextFreeEdgeStruc, int XOffset, int YOffset)
{
	int i, StartX, StartY, EndX, EndY, DeltaY, DeltaX, Width, temp;
	struct EdgeState *NewEdgePtr;
	struct EdgeState *FollowingEdge, **FollowingEdgeLink;
	Point *VertexPtr;

	VertexPtr = VertexList->PointPtr;
	GETPtr = NULL;
	for (i = 0; i < VertexList->Length; i++) {
		StartX = VertexPtr[i].x + XOffset;
		StartY = VertexPtr[i].y + YOffset;
		if (i == 0) {
			EndX = VertexPtr[VertexList->Length-1].x + XOffset;
			EndY = VertexPtr[VertexList->Length-1].y + YOffset;
		} else {
			EndX = VertexPtr[i-1].x + XOffset;
			EndY = VertexPtr[i-1].y + YOffset;
		}
		if (StartY > EndY) {
			SWAP(StartX, EndX);
			SWAP(StartY, EndY);
		}
		if ((DeltaY = EndY - StartY) != 0) {
			NewEdgePtr = NextFreeEdgeStruc++;
			NewEdgePtr->XDirection = ((DeltaX = EndX - StartX) > 0) ? 1 : -1;
			Width = abs(DeltaX);
			NewEdgePtr->X = StartX;
			NewEdgePtr->StartY = StartY;
			NewEdgePtr->Count = DeltaY;
			NewEdgePtr->ErrorTermAdjDown = DeltaY;
			if (DeltaX >= 0)
				NewEdgePtr->ErrorTerm = 0;
			else
				NewEdgePtr->ErrorTerm = -DeltaY + 1;
			if (DeltaY >= Width) {
				NewEdgePtr->WholePixelXMove = 0;
				NewEdgePtr->ErrorTermAdjUp = Width;
			} else {
				NewEdgePtr->WholePixelXMove = (Width / DeltaY) * NewEdgePtr->XDirection;
				NewEdgePtr->ErrorTermAdjUp = Width % DeltaY;
			}
			FollowingEdgeLink = &GETPtr;
			for (;;) {
				FollowingEdge = *FollowingEdgeLink;
				if ((FollowingEdge == NULL) ||
				    (FollowingEdge->StartY > StartY) ||
				    ((FollowingEdge->StartY == StartY) &&
				    (FollowingEdge->X >= StartX))) {
					NewEdgePtr->NextEdge = FollowingEdge;
					*FollowingEdgeLink = NewEdgePtr;
					break;
				}
				FollowingEdgeLink = &FollowingEdge->NextEdge;
			}
		}
	}
}

static void XSortAET(void)
{
	struct EdgeState *CurrentEdge, **CurrentEdgePtr, *TempEdge;
	int SwapOccurred;

	if (AETPtr != NULL) {
		do {
			SwapOccurred = 0;
			CurrentEdgePtr = &AETPtr;
			while ((CurrentEdge = *CurrentEdgePtr)->NextEdge != NULL) {
				if (CurrentEdge->X > CurrentEdge->NextEdge->X) {
					TempEdge = CurrentEdge->NextEdge->NextEdge;
					*CurrentEdgePtr = CurrentEdge->NextEdge;
					CurrentEdge->NextEdge->NextEdge = CurrentEdge;
					CurrentEdge->NextEdge = TempEdge;
					SwapOccurred = 1;
				}
				CurrentEdgePtr = &(*CurrentEdgePtr)->NextEdge;
			}
		} while (SwapOccurred != 0);
	}
}

static void AdvanceAET(void)
{
	struct EdgeState *CurrentEdge, **CurrentEdgePtr;

	CurrentEdgePtr = &AETPtr;
	while ((CurrentEdge = *CurrentEdgePtr) != NULL) {
		if ((--(CurrentEdge->Count)) == 0) {
			*CurrentEdgePtr = CurrentEdge->NextEdge;
		} else {
			CurrentEdge->X += CurrentEdge->WholePixelXMove;
			if ((CurrentEdge->ErrorTerm += CurrentEdge->ErrorTermAdjUp) > 0) {
				CurrentEdge->X += CurrentEdge->XDirection;
				CurrentEdge->ErrorTerm -= CurrentEdge->ErrorTermAdjDown;
			}
			CurrentEdgePtr = &CurrentEdge->NextEdge;
		}
	}
}

static void MoveXSortedToAET(int YToMove)
{
	struct EdgeState *AETEdge, **AETEdgePtr, *TempEdge;
	int CurrentX;

	AETEdgePtr = &AETPtr;
	while ((GETPtr != NULL) && (GETPtr->StartY == YToMove)) {
		CurrentX = GETPtr->X;
		for (;;) {
			AETEdge = *AETEdgePtr;
			if ((AETEdge == NULL) || (AETEdge->X >= CurrentX)) {
				TempEdge = GETPtr->NextEdge;
				*AETEdgePtr = GETPtr;
				GETPtr->NextEdge = AETEdge;
				AETEdgePtr = &GETPtr->NextEdge;
				GETPtr = TempEdge;
				break;
			} else {
				AETEdgePtr = &AETEdge->NextEdge;
			}
		}
	}
}

static void ScanOutAET(int YToScan, int Color, Bitmap *bmp)
{
	int LeftX;
	struct EdgeState *CurrentEdge;

	CurrentEdge = AETPtr;
	while (CurrentEdge != NULL) {
		LeftX = CurrentEdge->X;
		CurrentEdge = CurrentEdge->NextEdge;
		DrawHorizontalLineSeg(YToScan, LeftX, CurrentEdge->X-1, Color, bmp);
		CurrentEdge = CurrentEdge->NextEdge;
	}
}

void DrawHorizontalLineSeg(int Y, int LeftX, int RightX, int Color, Bitmap *bmp)
{
	int X;

	for (X = LeftX; X <= RightX; X++)
		DrawPixel(X, Y, Color, bmp);
}

static void DrawPixel(int X, int Y, int Color, Bitmap *bmp)
{
	if (bmp)
		bmp->surface[bmp->size.width * Y + X] = Color;
}

int Polygon_Draw(Point *points, int count, int color, int dx, int dy, Bitmap *bmp)
{
	struct PointListHeader Polygon;

	Polygon.Length = count;
	Polygon.PointPtr = points;
	return FillPolygon(&Polygon, color, COMPLEX, dx, dy, bmp);
}

void PolyTest(Bitmap *bmp)
{
	int i, j;
	struct PointListHeader Polygon;
	static Point Polygon1[] =
		{{0,0},{100,150},{320,0},{0,200},{220,50},{320,200}};
	static Point Polygon2[] =
		{{0,0},{320,0},{320,200},{0,200},{0,0},{50,50},
		{270,50},{270,150},{50,150},{50,50}};
	static Point Polygon3[] =
		{{0,0},{10,0},{105,185},{260,30},{15,150},{5,150},{5,140},
		{260,5},{300,5},{300,15},{110,200},{100,200},{0,10}};
	static Point Polygon4[] =
		{{0,0},{30,-20},{30,0},{0,20},{-30,0},{-30,-20}};
	static Point Triangle1[] = {{30,0},{15,20},{0,0}};
	static Point Triangle2[] = {{30,20},{15,0},{0,20}};
	static Point Triangle3[] = {{0,20},{20,10},{0,0}};
	static Point Triangle4[] = {{20,20},{20,0},{0,10}};

	DRAW_POLYGON(Polygon1, 0x1f, COMPLEX, 0, 0);
	Screen_Update();
	getch();
	DRAW_POLYGON(Polygon2, 0x3e0, COMPLEX, 0, 0);
	Screen_Update();
	getch();
	DRAW_POLYGON(Polygon3, 0x7c00, COMPLEX, 0, 0);
	Screen_Update();
	getch();

	for (i=0; i<5; i++) {
		for (j=0; j<8; j++) {
			DRAW_POLYGON(Polygon4, 16+i*8+j, COMPLEX, 40+(i*60), 30+(j*20));
			Screen_Update();
		}
	}
	getch();

	for (j=0; j<=80; j+=20) {
		for (i=0; i<290; i += 30) {
			DRAW_POLYGON(Triangle1, 2, COMPLEX, i, j);
			DRAW_POLYGON(Triangle2, 4, COMPLEX, i+15, j);
			Screen_Update();
		}
	}
	for (j=100; j<=170; j+=20) {
		for (i=0; i<290; i += 20) {
			DRAW_POLYGON(Triangle3, 40, COMPLEX, i, j);
			Screen_Update();
		}
		for (i=0; i<290; i += 20) {
			DRAW_POLYGON(Triangle4, 1, COMPLEX, i, j+10);
			Screen_Update();
		}
	}
	getch();
}
