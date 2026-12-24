#ifndef FIXED_H
#define FIXED_H

int fixedMultiply(int a, int b);
#pragma aux fixedMultiply = \
	"imul edx" \
	"shrd eax, edx, 16" \
	parm [eax] [edx] \
	value [eax] \
	modify exact [eax edx];

int fixedDivide(int dividend, int divisor);
#pragma aux fixedDivide = \
	"mov eax, edx" \
	"sar edx, 16" \
	"shl eax, 16" \
	"idiv ecx" \
	parm [edx] [ecx] \
	value [eax] \
	modify exact [eax edx];

#endif
