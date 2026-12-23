#ifndef COMMON_BASE_PS2_E_PS2MAT4_H
#define COMMON_BASE_PS2_E_PS2MAT4_H

#include "common/base/core/e_mat4.h"

void VU0Transform(float* pOut, const float* pMatrix, const float* pVector);
void VU0PreScale(EMat4& mOut, const EMat4& m, float s);
void VU0PreScale(EMat4& mOut, const EMat4& m, const EVec3& v);

inline EMat4& EMat4::PreScale(float s)
{
    VU0PreScale(*this, *this, s);
    return *this;
}

inline EMat4& EMat4::PreScale(const EVec3& v)
{
    VU0PreScale(*this, *this, v);
    return *this;
}

inline EVec4 operator*(const EVec4& v, const EMat4& m)
{
    EVec4 vResult;
    VU0Transform(&vResult[0], m.d[0], v.d);
    return vResult;
}

#endif
