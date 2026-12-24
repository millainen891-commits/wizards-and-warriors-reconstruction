#include <math.h>
#include <string.h>
#include "screen.h"
#include "trig.h"
#include "vector.h"

#define PI (3.1415926535898)

#define PRODUCT3(a,b,i,j) ((a)[0][j]*(b)[i][0] \
	+ (a)[1][j]*(b)[i][1] + (a)[2][j]*(b)[i][2])

void Vec4_AddVec4Copy(const vec4_t a, const vec4_t b, vec4_t out)
{
	VectorAdd(a, b, out);
	out[3] = a[3] + b[3];
}

void Vec4_SubVec4Copy(const vec4_t a, const vec4_t b, vec4_t out)
{
	VectorSubtract(a, b, out);
	out[3] = a[3] - b[3];
}

void Vec4_MulScalar(vec4_t v, float scale)
{
	v[0] *= scale;
	v[1] *= scale;
	v[2] *= scale;
	v[3] *= scale;
}

void Vec3_AddVec3(vec3_t v, const vec3_t delta)
{
	VectorAdd(v, delta, v);
}

void Vec3_AddVec3Copy(const vec3_t a, const vec3_t b, vec3_t out)
{
	VectorAdd(a, b, out);
}

void Vec3_SubVec3(vec3_t v, const vec3_t delta)
{
	VectorSubtract(v, delta, v);
}

void Vec3_SubVec3Copy(const vec3_t a, const vec3_t b, vec3_t out)
{
	VectorSubtract(a, b, out);
}

void Vec3_MulScalar(vec3_t v, float scale)
{
	v[0] *= scale;
	v[1] *= scale;
	v[2] *= scale;
}

void Vec3_MulScalarCopy(const vec3_t v, float scale, vec3_t out)
{
	out[0] = v[0] * scale;
	out[1] = v[1] * scale;
	out[2] = v[2] * scale;
}

void Vec3_MulMat3(vec3_t v, const mat3_t m)
{
	vec3_t r;

	r[0] = m[0][0]*v[0] + m[1][0]*v[1] + m[2][0]*v[2];
	r[1] = m[0][1]*v[0] + m[1][1]*v[1] + m[2][1]*v[2];
	r[2] = m[0][2]*v[0] + m[1][2]*v[1] + m[2][2]*v[2];
	memcpy(v, r, sizeof(r));
}

void Vec3_MulMat3Copy(const vec3_t v, const mat3_t m, vec3_t r)
{
	r[0] = m[0][0]*v[0] + m[1][0]*v[1] + m[2][0]*v[2];
	r[1] = m[0][1]*v[0] + m[1][1]*v[1] + m[2][1]*v[2];
	r[2] = m[0][2]*v[0] + m[1][2]*v[1] + m[2][2]*v[2];
}

void Vec3_Normalize(vec3_t v)
{
	float scale;

	scale = 1.0 / sqrt(DotProduct(v, v));
	Vec3_MulScalar(v, scale);
}

void Vec3_CrossProduct(const vec3_t a, const vec3_t b, vec3_t out)
{
	out[0] = a[1]*b[2] - b[1]*a[2];
	out[1] = a[2]*b[0] - b[2]*a[0];
	out[2] = a[0]*b[1] - b[0]*a[1];
}

float Vec3_DotProduct(const vec3_t a, const vec3_t b)
{
	return DotProduct(a, b);
}

void Mat3_Identity(mat3_t m)
{
	memset(m, 0, sizeof(mat3_t));
	m[0][0] = 1.0f;
	m[1][1] = 1.0f;
	m[2][2] = 1.0f;
}

void Mat3_Copy(mat3_t dst, const mat3_t src)
{
	memcpy(dst, src, sizeof(mat3_t));
}

void Mat3_TransposeCopy(const mat3_t src, mat3_t dst)
{
	int i, j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			dst[j][i] = src[i][j];
}

void Mat3_Negate(mat3_t m)
{
	int i, j;

	for (i = 0; i < 3; i++)
		for (j = 0; j < 3; j++)
			m[i][j] *= -1.0f;
}

void Mat3_Inverse(void)
{
}

void Mat3_MulMat3(mat3_t a, const mat3_t b)
{
	mat3_t r;

	r[0][0] = PRODUCT3(a, b, 0, 0);
	r[0][1] = PRODUCT3(a, b, 0, 1);
	r[0][2] = PRODUCT3(a, b, 0, 2);
	r[1][0] = PRODUCT3(a, b, 1, 0);
	r[1][1] = PRODUCT3(a, b, 1, 1);
	r[1][2] = PRODUCT3(a, b, 1, 2);
	r[2][0] = PRODUCT3(a, b, 2, 0);
	r[2][1] = PRODUCT3(a, b, 2, 1);
	r[2][2] = PRODUCT3(a, b, 2, 2);
	memcpy(a, r, sizeof(r));
}

void Mat3_MulMat3Copy(const mat3_t a, const mat3_t b, mat3_t out)
{
	out[0][0] = PRODUCT3(a, b, 0, 0);
	out[0][1] = PRODUCT3(a, b, 0, 1);
	out[0][2] = PRODUCT3(a, b, 0, 2);
	out[1][0] = PRODUCT3(a, b, 1, 0);
	out[1][1] = PRODUCT3(a, b, 1, 1);
	out[1][2] = PRODUCT3(a, b, 1, 2);
	out[2][0] = PRODUCT3(a, b, 2, 0);
	out[2][1] = PRODUCT3(a, b, 2, 1);
	out[2][2] = PRODUCT3(a, b, 2, 2);
}

void Mat3_RotateX(mat3_t m, int angle)
{
	mat3_t r;

	Mat3_Identity(r);
	r[1][1] = gCos[angle & ANGLE_MASK];
	r[1][2] = gSin[angle & ANGLE_MASK];
	r[2][1] = -r[1][2];
	r[2][2] = r[1][1];
	Mat3_MulMat3(m, r);
}

void Mat3_RotateX_REAL(mat3_t m, float angle)
{
	mat3_t r;

	for (;;) {
		if (angle > 1024.0f)
			angle -= 1024.0f;
		else if (angle < 0.0f)
			angle += 1024.0f;
		else
			break;
	}
	Mat3_Identity(r);
	r[1][1] = cos(2 * PI * angle / 1024);
	r[1][2] = sin(2 * PI * angle / 1024);
	r[2][1] = -r[1][2];
	r[2][2] = r[1][1];
	Mat3_MulMat3(m, r);
}

void Mat3_RotateY(mat3_t m, int angle)
{
	mat3_t r;

	Mat3_Identity(r);
	r[0][0] = gCos[angle & ANGLE_MASK];
	r[0][2] = -gSin[angle & ANGLE_MASK];
	r[2][0] = -r[0][2];
	r[2][2] = r[0][0];
	Mat3_MulMat3(m, r);
}

void Mat3_RotateY_REAL(mat3_t m, float angle)
{
	mat3_t r;

	for (;;) {
		if (angle >= 1024.0f)
			angle -= 1024.0f;
		else if (angle < 0.0f)
			angle += 1024.0f;
		else
			break;
	}
	Mat3_Identity(r);
	r[0][0] = cos(2 * PI * angle / 1024);
	r[0][2] = -sin(2 * PI * angle / 1024);
	r[2][0] = -r[0][2];
	r[2][2] = r[0][0];
	Mat3_MulMat3(m, r);
}

void Mat3_RotateZ(mat3_t m, int angle)
{
	mat3_t r;

	Mat3_Identity(r);
	r[0][0] = gCos[angle & ANGLE_MASK];
	r[0][1] = gSin[angle & ANGLE_MASK];
	r[1][0] = -r[0][1];
	r[1][1] = r[0][0];
	Mat3_MulMat3(m, r);
}

void Mat3_RotateZ_REAL(mat3_t m, float angle)
{
	mat3_t r;

	for (;;) {
		if (angle >= 1024.0f)
			angle -= 1024.0f;
		else if (angle < 0.0f)
			angle += 1024.0f;
		else
			break;
	}
	Mat3_Identity(r);
	r[0][0] = cos(2 * PI * angle / 1024);
	r[0][1] = sin(2 * PI * angle / 1024);
	r[1][0] = -r[0][1];
	r[1][1] = r[0][0];
	Mat3_MulMat3(m, r);
}

void Mat3_Scale(mat3_t m, float scale)
{
	m[0][0] *= scale;
	m[0][1] *= scale;
	m[0][2] *= scale;
	m[1][0] *= scale;
	m[1][1] *= scale;
	m[1][2] *= scale;
	m[2][0] *= scale;
	m[2][1] *= scale;
	m[2][2] *= scale;
}

void Vec2_MulMat2(vec2_t v, const mat2_t m)
{
	vec2_t r;

	r[0] = v[0]*m[0][0] + v[1]*m[1][0];
	r[1] = v[0]*m[0][1] + v[1]*m[1][1];
	v[0] = r[0];
	v[1] = r[1];
}

void Vec2_MulScalarCopy(const vec2_t v, float scale, vec2_t out)
{
	out[0] = v[0] * scale;
	out[1] = v[1] * scale;
}

void Vec2_MulScalar(vec2_t v, float scale)
{
	v[0] *= scale;
	v[1] *= scale;
}

void Vec2_AddVec2Copy(const vec2_t a, const vec2_t b, vec2_t out)
{
	out[0] = a[0] + b[0];
	out[1] = a[1] + b[1];
}

void Vec2_SubVec2Copy(const vec2_t a, const vec2_t b, vec2_t out)
{
	out[0] = a[0] - b[0];
	out[1] = a[1] - b[1];
}

void SVec3_MulMat3Copy(const SVec3 *v, const mat3_t m, vec3_t r)
{
	r[0] = v->x*m[0][0] + v->y*m[1][0] + v->z*m[2][0];
	r[1] = v->x*m[0][1] + v->y*m[1][1] + v->z*m[2][1];
	r[2] = v->x*m[0][2] + v->y*m[1][2] + v->z*m[2][2];
}

void Mat2_Identity(mat2_t m)
{
	m[0][0] = m[1][1] = 1.0f;
	m[0][1] = m[1][0] = 0.0f;
}

void Mat2_MulMat2(mat2_t a, const mat2_t b)
{
	mat2_t r;

	r[0][0] = a[0][0]*b[0][0] + a[1][0]*b[0][1];
	r[0][1] = a[0][1]*b[0][0] + a[1][1]*b[0][1];
	r[1][0] = a[0][0]*b[1][0] + a[1][0]*b[1][1];
	r[1][1] = a[0][1]*b[1][0] + a[1][1]*b[1][1];
	memcpy(a, r, sizeof(r));
}
