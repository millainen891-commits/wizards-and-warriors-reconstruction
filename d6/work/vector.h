#ifndef WW_VECTOR_H
#define WW_VECTOR_H

#include "d6types.h"
#include "mathlib.h"

void Vec4_AddVec4Copy(const vec4_t a, const vec4_t b, vec4_t out);
void Vec4_SubVec4Copy(const vec4_t a, const vec4_t b, vec4_t out);
void Vec4_MulScalar(vec4_t v, float scale);
void Vec3_AddVec3(vec3_t v, const vec3_t delta);
void Vec3_AddVec3Copy(const vec3_t a, const vec3_t b, vec3_t out);
void Vec3_SubVec3(vec3_t v, const vec3_t delta);
void Vec3_SubVec3Copy(const vec3_t a, const vec3_t b, vec3_t out);
void Vec3_MulScalar(vec3_t v, float scale);
void Vec3_MulScalarCopy(const vec3_t v, float scale, vec3_t out);
void Vec3_MulMat3(vec3_t v, const mat3_t m);
void Vec3_MulMat3Copy(const vec3_t v, const mat3_t m, vec3_t r);
void Vec3_Normalize(vec3_t v);
void Vec3_CrossProduct(const vec3_t a, const vec3_t b, vec3_t out);
float Vec3_DotProduct(const vec3_t a, const vec3_t b);
void Mat3_Identity(mat3_t m);
void Mat3_Copy(mat3_t dst, const mat3_t src);
void Mat3_TransposeCopy(const mat3_t src, mat3_t dst);
void Mat3_Negate(mat3_t m);
void Mat3_MulMat3(mat3_t a, const mat3_t b);
void Mat3_MulMat3Copy(const mat3_t a, const mat3_t b, mat3_t out);
void Mat3_RotateX(mat3_t m, int angle);
void Mat3_RotateX_REAL(mat3_t m, float angle);
void Mat3_RotateY(mat3_t m, int angle);
void Mat3_RotateY_REAL(mat3_t m, float angle);
void Mat3_RotateZ(mat3_t m, int angle);
void Mat3_RotateZ_REAL(mat3_t m, float angle);
void Mat3_Scale(mat3_t m, float scale);
void Vec2_MulMat2(vec2_t v, const mat2_t m);

#endif
