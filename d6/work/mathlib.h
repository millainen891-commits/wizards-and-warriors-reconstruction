#ifndef WW_MATHLIB_H
#define WW_MATHLIB_H

#include "d6types.h"

typedef float vec2_t[2];
typedef float vec3_t[3];
typedef float vec4_t[4];
typedef float mat2_t[2][2];
typedef float mat3_t[3][3];

typedef struct {
	float x;
	float y;
	float z;
} Vec3;

typedef struct {
	short x;
	short y;
	short z;
} SVec3;

#define EQUAL_EPSILON (0.001)
#define SIDE_FRONT (0)
#define SIDE_BACK (1)
#define SIDE_ON (2)
#define SIDE_CROSS (-2)

#define DotProduct(x,y) (x[0]*y[0]+x[1]*y[1]+x[2]*y[2])
#define VectorSubtract(a,b,c) {c[0]=a[0]-b[0];c[1]=a[1]-b[1];c[2]=a[2]-b[2];}
#define VectorAdd(a,b,c) {c[0]=a[0]+b[0];c[1]=a[1]+b[1];c[2]=a[2]+b[2];}
#define VectorCopy(a,b) {b[0]=a[0];b[1]=a[1];b[2]=a[2];}

u8 VectorCompare(const vec3_t v1, const vec3_t v2);
void CrossProduct(const vec3_t v1, const vec3_t v2, vec3_t cross);
void VectorNormalize(vec3_t v);
void VectorInverse(vec3_t v);
void VectorInverseCopy(const vec3_t v, vec3_t out);
void VectorScale(const vec3_t v, float scale, vec3_t out);
void Identity(mat3_t m);
void MConcat(const mat3_t in1, const mat3_t in2, mat3_t out);
float VectorMagnitude(const vec3_t v);
void MatrixMultiply(const mat3_t in1, const mat3_t in2, mat3_t out);

#endif
