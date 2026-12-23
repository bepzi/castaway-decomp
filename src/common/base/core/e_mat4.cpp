#include "common/base/core/e_mat4.h"
#include <EABase/eabase.h>
#include <math.h>
#include "common/base/core/e_vec4.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/MTX.h>
#elif defined(EA_PLATFORM_PS2)
#include <eekernel.h>
#endif
#include "common/base/core/e_storage.h"
#include "common/base/core/e_quat.h"
#include "common/base/e_standard_macros.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/MTX/mtx44.h>
#endif

#pragma push
#ifdef FORCE_WII_MATCH
#pragma opt_lifetimes off
#endif

EVec4 operator*(const EVec4& v, const EMat4& m)
{
    return EVec4(v.x * m.d[0][0] + v.y * m.d[1][0] + v.z * m.d[2][0] + v.w * m.d[3][0],
                 v.x * m.d[0][1] + v.y * m.d[1][1] + v.z * m.d[2][1] + v.w * m.d[3][1],
                 v.x * m.d[0][2] + v.y * m.d[1][2] + v.z * m.d[2][2] + v.w * m.d[3][2],
                 v.x * m.d[0][3] + v.y * m.d[1][3] + v.z * m.d[2][3] + v.w * m.d[3][3]);
}

void EMat4::Mult4x4(const EMat4& a, const EMat4& b)
{
#if defined(EA_PLATFORM_REVOLUTION)
    PSMTX44Concat(a.d, b.d, d);
#elif defined(EA_PLATFORM_PS2)
    DIntr();
    __asm__ __volatile__(
        "lqc2 $vf4, 0x0(%2)\n\t"
        "lqc2 $vf5, 0x10(%2)\n\t"
        "lqc2 $vf6, 0x20(%2)\n\t"
        "lqc2 $vf7, 0x30(%2)\n\t"
        "lqc2 $vf8, 0x0(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "lqc2 $vf10, 0x10(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf10x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf10y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf10z\n\t"
        "vmaddw.xyzw $vf8, $vf7, $vf10w\n\t"
        "sqc2 $vf9, 0x0(%0)\n\t"
        "lqc2 $vf11, 0x20(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf11x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf11y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf11z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf11w\n\t"
        "sqc2 $vf8, 0x10(%0)\n\t"
        "lqc2 $vf10, 0x30(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf10x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf10y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf10z\n\t"
        "vmaddw.xyzw $vf8, $vf7, $vf10w\n\t"
        "sqc2 $vf9, 0x20(%0)\n\t"
        "sqc2 $vf8, 0x30(%0)"
        :
        : "r"(this), "r"(&a), "r"(&b)
        : "memory");
    EIntr();
#endif
}

EMat4& EMat4::PreScale(float s)
{
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            d[i][j] *= s;
        }
    }
    return *this;
}

EMat4& EMat4::PreScale(const EVec3& v)
{
    float x = v.x;
    float y = v.y;
    float z = v.z;
    _00 *= x;
    _01 *= x;
    _02 *= x;
    _10 *= y;
    _11 *= y;
    _12 *= y;
    _20 *= z;
    _21 *= z;
    _22 *= z;
    return *this;
}

EMat4& EMat4::PreTranslate(const EVec3& v)
{
    for (int i = 0; i < 3; i++)
    {
        (*this)[3][i] += (*this)[0][i] * v[0] + (*this)[1][i] * v[1] + (*this)[2][i] * v[2];
    }
    return *this;
}

EStream& operator<<(EStream& s, const EMat4& m)
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            s << m.d[i][j];

    return s;
}

EStream& operator>>(EStream& s, EMat4& m)
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            s.Read(&m[i][j], sizeof(m[i][j]));
        }
    }
    return s;
}

static inline float& ColumnElement(EVec3& v, int j)
{
    EA_ALIGNED(float*, pf, 4) = (float*)&v;
    return pf[j];
}

void EMat4::GetColumn(int i, EVec3& v)
{
    ColumnElement(v, 0) = d[0][i];
    ColumnElement(v, 1) = d[1][i];
    ColumnElement(v, 2) = d[2][i];
}

EMat4& EMat4::Normalize()
{
    for (int i = 0; i < 3; i++)
    {
        EVec3 vCol;
        GetColumn(i, vCol);
        vCol.Normalize();
        SetColumn(i, vCol);
    }

    return *this;
}

EMat4& EMat4::Transpose(const EMat4& m)
{
    for (int y = 0; y < 4; y++)
    {
        for (int x = 0; x < 4; x++)
        {
            (*this)[y][x] = (m[x])[y];
        }
    }
    // POTENTIAL RETAIL BUG: returns the source matrix
    return (EMat4&)m;
}

EMat4& EMat4::Transpose()
{
    float temp = _01;
    _01 = _10;
    _10 = temp;
    temp = _02;
    _02 = _20;
    _20 = temp;
    temp = _03;
    _03 = _30;
    _30 = temp;
    temp = _12;
    _12 = _21;
    _21 = temp;
    temp = _13;
    _13 = _31;
    _31 = temp;
    temp = _23;
    _23 = _32;
    _32 = temp;
    return *this;
}

EMat4& EMat4::Id()
{
    _01 = 0.0f;
    _02 = 0.0f;
    _03 = 0.0f;
    _10 = 0.0f;
    _12 = 0.0f;
    _13 = 0.0f;
    _20 = 0.0f;
    _21 = 0.0f;
    _23 = 0.0f;
    _30 = 0.0f;
    _31 = 0.0f;
    _32 = 0.0f;
    _00 = 1.0f;
    _11 = 1.0f;
    _22 = 1.0f;
    _33 = 1.0f;
    return *this;
}

EMat4& EMat4::Translate(const EVec3& v)
{
    Id();
    _30 = v.x;
    _31 = v.y;
    _32 = v.z;
    return *this;
}

EMat4& EMat4::Scale(const EVec3& v)
{
    Id();
    _00 = v.x;
    _11 = v.y;
    _22 = v.z;
    return *this;
}

float EMat4::GetScaleX()
{
    EVec3 tmp;
    GetColumn(0, tmp);
    return tmp.Mag();
}

float EMat4::GetScaleY()
{
    EVec3 tmp;
    GetColumn(1, tmp);
    return tmp.Mag();
}

EMat4& EMat4::RotateX(float angle)
{
    Id();

    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    d[2][1] = -sinAngle;
    d[1][2] = sinAngle;
    d[2][2] = cosAngle;
    d[1][1] = cosAngle;
    return *this;
}

EMat4& EMat4::RotateY(float angle)
{
    Id();

    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    d[0][2] = -sinAngle;
    d[2][0] = sinAngle;
    d[2][2] = cosAngle;
    d[0][0] = cosAngle;
    return *this;
}

EMat4& EMat4::RotateZ(float angle)
{
    Id();

    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    d[1][0] = -sinAngle;
    d[0][1] = sinAngle;
    d[1][1] = cosAngle;
    d[0][0] = cosAngle;
    return *this;
}

bool EMat4::Invert(const EMat4& m)
{
    float determinant = m.d[0][0] * m.d[1][1] * m.d[2][2] - m.d[0][0] * m.d[2][1] * m.d[1][2] -
                        m.d[1][0] * m.d[0][1] * m.d[2][2] + m.d[1][0] * m.d[2][1] * m.d[0][2] +
                        m.d[2][0] * m.d[0][1] * m.d[1][2] - m.d[2][0] * m.d[1][1] * m.d[0][2];
    if (determinant == 0.0f)
    {
        return false;
    }

    float invDet = 1.0f / determinant;

    d[0][0] = (m.d[1][1] * m.d[2][2] - m.d[2][1] * m.d[1][2]) * invDet;
    d[0][1] = -(m.d[0][1] * m.d[2][2] - m.d[2][1] * m.d[0][2]) * invDet;
    d[0][2] = (m.d[0][1] * m.d[1][2] - m.d[1][1] * m.d[0][2]) * invDet;
    d[0][3] = 0.0f;

    d[1][0] = (-m.d[1][0] * m.d[2][2] + m.d[2][0] * m.d[1][2]) * invDet;
    d[1][1] = (m.d[0][0] * m.d[2][2] - m.d[2][0] * m.d[0][2]) * invDet;
    d[1][2] = -(m.d[0][0] * m.d[1][2] - m.d[1][0] * m.d[0][2]) * invDet;
    d[1][3] = 0.0f;

    d[2][0] = -(-m.d[1][0] * m.d[2][1] + m.d[2][0] * m.d[1][1]) * invDet;
    d[2][1] = (-m.d[0][0] * m.d[2][1] + m.d[2][0] * m.d[0][1]) * invDet;
    d[2][2] = -(-m.d[0][0] * m.d[1][1] + m.d[1][0] * m.d[0][1]) * invDet;
    d[2][3] = 0.0f;

    d[3][0] =
        (-m.d[1][0] * m.d[2][1] * m.d[3][2] + m.d[1][0] * m.d[2][2] * m.d[3][1] + m.d[2][0] * m.d[1][1] * m.d[3][2] -
         m.d[2][0] * m.d[1][2] * m.d[3][1] - m.d[3][0] * m.d[1][1] * m.d[2][2] + m.d[3][0] * m.d[2][1] * m.d[1][2]) *
        invDet;
    d[3][1] =
        (m.d[0][0] * m.d[2][1] * m.d[3][2] - m.d[0][0] * m.d[2][2] * m.d[3][1] - m.d[2][0] * m.d[0][1] * m.d[3][2] +
         m.d[2][0] * m.d[0][2] * m.d[3][1] + m.d[3][0] * m.d[0][1] * m.d[2][2] - m.d[3][0] * m.d[2][1] * m.d[0][2]) *
        invDet;
    d[3][2] =
        -(m.d[0][0] * m.d[1][1] * m.d[3][2] - m.d[0][0] * m.d[1][2] * m.d[3][1] - m.d[1][0] * m.d[0][1] * m.d[3][2] +
          m.d[1][0] * m.d[0][2] * m.d[3][1] + m.d[3][0] * m.d[0][1] * m.d[1][2] - m.d[3][0] * m.d[1][1] * m.d[0][2]) *
        invDet;
    d[3][3] = 1.0f;

    return true;
}

EMat4& EMat4::Rotate(const EVec3& vAxis, float angle)
{
    float fSin, fCos;
    SinCos(angle, fSin, fCos);
    float fOneMinusCos = 1.0f - fCos;
    float fX2 = vAxis[0] * vAxis[0];
    float fY2 = vAxis[1] * vAxis[1];
    float fZ2 = vAxis[2] * vAxis[2];
    float fXYM = fOneMinusCos * (vAxis[0] * vAxis[1]);
    float fXZM = fOneMinusCos * (vAxis[0] * vAxis[2]);
    float fYZM = fOneMinusCos * (vAxis[1] * vAxis[2]);
    float fXSin = fSin * vAxis[0];
    float fYSin = fSin * vAxis[1];
    float fZSin = fSin * vAxis[2];

    d[0][0] = fCos + fX2 * fOneMinusCos;
    d[0][1] = fXYM + fZSin;
    d[0][2] = fXZM - fYSin;
    d[0][3] = 0.0f;

    d[1][0] = fXYM - fZSin;
    d[1][1] = fCos + fY2 * fOneMinusCos;
    d[1][2] = fYZM + fXSin;
    d[1][3] = 0.0f;

    d[2][0] = fXZM + fYSin;
    d[2][1] = fYZM - fXSin;
    d[2][2] = fCos + fZ2 * fOneMinusCos;
    d[2][3] = 0.0f;

    d[3][0] = 0.0f;
    d[3][1] = 0.0f;
    d[3][2] = 0.0f;
    d[3][3] = 1.0f;

    return *this;
}

EMat4& EMat4::PostRotateX(float angle)
{
    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    float nsinAngle = -sinAngle;

    float a = d[0][1];
    d[0][1] = a * cosAngle + d[0][2] * nsinAngle;
    d[0][2] = a * sinAngle + d[0][2] * cosAngle;
    a = d[1][1];
    d[1][1] = a * cosAngle + d[1][2] * nsinAngle;
    d[1][2] = a * sinAngle + d[1][2] * cosAngle;
    a = d[2][1];
    d[2][1] = a * cosAngle + d[2][2] * nsinAngle;
    d[2][2] = a * sinAngle + d[2][2] * cosAngle;
    a = d[3][1];
    d[3][1] = a * cosAngle + d[3][2] * nsinAngle;
    d[3][2] = a * sinAngle + d[3][2] * cosAngle;

    return *this;
}

EMat4& EMat4::PostRotateY(float angle)
{
    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    float nsinAngle = -sinAngle;

    float a = d[0][0];
    d[0][0] = a * cosAngle + d[0][2] * sinAngle;
    d[0][2] = a * nsinAngle + d[0][2] * cosAngle;
    a = d[1][0];
    d[1][0] = a * cosAngle + d[1][2] * sinAngle;
    d[1][2] = a * nsinAngle + d[1][2] * cosAngle;
    a = d[2][0];
    d[2][0] = a * cosAngle + d[2][2] * sinAngle;
    d[2][2] = a * nsinAngle + d[2][2] * cosAngle;
    a = d[3][0];
    d[3][0] = a * cosAngle + d[3][2] * sinAngle;
    d[3][2] = a * nsinAngle + d[3][2] * cosAngle;

    return *this;
}

EMat4& EMat4::PreRotateZ(float angle)
{
    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    float nsinAngle = -sinAngle;

    float a = d[0][0];
    d[0][0] = cosAngle * a + sinAngle * d[1][0];
    d[1][0] = nsinAngle * a + cosAngle * d[1][0];
    a = d[0][1];
    d[0][1] = cosAngle * a + sinAngle * d[1][1];
    d[1][1] = nsinAngle * a + cosAngle * d[1][1];
    a = d[0][2];
    d[0][2] = cosAngle * a + sinAngle * d[1][2];
    d[1][2] = nsinAngle * a + cosAngle * d[1][2];

    return *this;
}

EMat4& EMat4::PostRotateZ(float angle)
{
    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    float nsinAngle = -sinAngle;

    float a = d[0][0];
    d[0][0] = a * cosAngle + d[0][1] * nsinAngle;
    d[0][1] = a * sinAngle + d[0][1] * cosAngle;
    a = d[1][0];
    d[1][0] = a * cosAngle + d[1][1] * nsinAngle;
    d[1][1] = a * sinAngle + d[1][1] * cosAngle;
    a = d[2][0];
    d[2][0] = a * cosAngle + d[2][1] * nsinAngle;
    d[2][1] = a * sinAngle + d[2][1] * cosAngle;
    a = d[3][0];
    d[3][0] = a * cosAngle + d[3][1] * nsinAngle;
    d[3][1] = a * sinAngle + d[3][1] * cosAngle;

    return *this;
}

EMat4& EMat4::PostTranslate(const EVec3& v)
{
    float x = v.x;
    float y = v.y;
    float z = v.z;
    _30 += x;
    _31 += y;
    _32 += z;
    return *this;
}

EMat4& EMat4::PostScale(const EVec3& v)
{
    float x = v.x;
    float y = v.y;
    float z = v.z;
    _00 *= x;
    _10 *= x;
    _20 *= x;
    _30 *= x;
    _01 *= y;
    _11 *= y;
    _21 *= y;
    _31 *= y;
    _02 *= z;
    _12 *= z;
    _22 *= z;
    _32 *= z;
    return *this;
}

EMat4& EMat4::PostScale(float s)
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            d[i][j] *= s;
        }
    }
    return *this;
}

float EMat4::GetMaxScale() const
{
    float maxScale = 0.0f;
    for (int i = 0; i < 3; i++)
    {
        float axisScale = 0.0f;
        for (int j = 0; j < 3; j++)
            axisScale += fabsf(d[j][i]);
        if (axisScale > maxScale)
            maxScale = axisScale;
    }

    return maxScale;
}

static inline float Length2(float a, float b) { return fastsqrtf(Sqr(a) + b * b); }

void EMat4::GetHPR(float& heading, float& pitch, float& roll)
{
    heading = atan2f(d[2][0], d[2][2]);
    float len = Length2(d[2][2], d[2][0]);
    pitch = -atan2f(d[2][1], len);
    roll = -atan2f(-d[0][1], d[1][1]);
}

float EMat4::ExtractAxisRotation(const EVec3& vAxis) const
{
    EQuat q;
    q.FromMat4(*this);
    return q.ExtractAxisRotation(vAxis);
}

void EMat4::GetLookAtPos(EVec3& vPos, EVec3& vLookAt, EVec3& vUp)
{
    vPos = *(const EVec3*)d[3];
    vLookAt = vPos - *(const EVec3*)d[2];
    vUp = EVec4(d[2][1] * d[0][2] - d[2][2] * d[0][1], d[2][2] * d[0][0] - d[2][0] * d[0][2],
                d[2][0] * d[0][1] - d[2][1] * d[0][0], 1.0f);
}

EMat4& EMat4::LookAtPos(const EVec3& vEye, const EVec3& vAt, const EVec3& vUp)
{
    EVec3 zbody = vEye - vAt;
    zbody.Normalize();

    EVec3 xbody(vUp.y * zbody.z - vUp.z * zbody.y, vUp.z * zbody.x - vUp.x * zbody.z,
                vUp.x * zbody.y - vUp.y * zbody.x);
    xbody.Normalize();

    EVec3 ybody(zbody.y * xbody.z - zbody.z * xbody.y, zbody.z * xbody.x - zbody.x * xbody.z,
                zbody.x * xbody.y - zbody.y * xbody.x);
    ybody.Normalize();

    d[0][0] = xbody.x;
    d[0][1] = xbody.y;
    d[0][2] = xbody.z;
    d[0][3] = 0.0f;
    d[1][0] = ybody.x;
    d[1][1] = ybody.y;
    d[1][2] = ybody.z;
    d[1][3] = 0.0f;
    d[2][0] = zbody.x;
    d[2][1] = zbody.y;
    d[2][2] = zbody.z;
    d[2][3] = 0.0f;
    d[3][0] = vEye.x;
    d[3][1] = vEye.y;
    d[3][2] = vEye.z;
    d[3][3] = 1.0f;

    return *this;
}

EMat4& EMat4::LookAt(const EVec3& vEye, const EVec3& vAt, const EVec3& vUp)
{
    EVec3 ybody;
    EVec3 xbody;
    EVec3 zbody = vEye - vAt;
    zbody.Normalize();

    xbody.Set(vUp.y * zbody.z - vUp.z * zbody.y, vUp.z * zbody.x - vUp.x * zbody.z, vUp.x * zbody.y - vUp.y * zbody.x);
    xbody.Normalize();

    ybody.Set(zbody.y * xbody.z - zbody.z * xbody.y, zbody.z * xbody.x - zbody.x * xbody.z,
              zbody.x * xbody.y - zbody.y * xbody.x);
    ybody.Normalize();

    d[0][0] = xbody.x;
    d[0][1] = xbody.y;
    d[0][2] = xbody.z;
    d[0][3] = 0.0f;
    d[1][0] = ybody.x;
    d[1][1] = ybody.y;
    d[1][2] = ybody.z;
    d[1][3] = 0.0f;
    d[2][0] = zbody.x;
    d[2][1] = zbody.y;
    d[2][2] = zbody.z;
    d[2][3] = 0.0f;
    d[3][0] = vEye.x;
    d[3][1] = vEye.y;
    d[3][2] = vEye.z;
    d[3][3] = 1.0f;

    EMat4 m;
    m = *this;
    Invert(m);
    return *this;
}

EMat4& EMat4::LookAtDirect(const EVec3& vOldUnitDir, const EVec3& vNewUnitDir, float multiplier)
{
    float dot = vOldUnitDir * vNewUnitDir;
    float angle = acos(dot);
    EVec3 vAxis = vOldUnitDir / vNewUnitDir;
    float mag = vAxis.Mag();
    if (mag == 0.0f)
    {
        vAxis.x = 0.0f;
        vAxis.y = 1.0f;
        vAxis.z = 0.0f;
    }
    else
    {
        vAxis *= 1.0f / mag;
    }

    Rotate(vAxis, multiplier * angle);
    return *this;
}

EMat4& EMat4::Projection(float fovYDegrees, float aspect, float nearPlane, float farPlane)
{
    float fovy = 0.5f * (PI / 180.0f * fovYDegrees);
    float cot = (float)cos(fovy) / (float)sin(fovy);

    Id();
    d[0][0] = cot / aspect;
    d[1][1] = cot;
    d[2][2] = nearPlane / (nearPlane - farPlane);
    d[3][2] = (nearPlane * farPlane) / (nearPlane - farPlane);
    d[2][3] = -1.0f;
    d[3][3] = 0.0f;
    return *this;
}

EMat4& EMat4::Ortho(float left, float right, float bottom, float top, float nearPlane, float farPlane)
{
    Id();

    float rml = right - left;
    float tmb = top - bottom;

    d[3][3] = 1.0f;
    d[0][0] = 2.0f / rml;
    d[1][1] = 2.0f / tmb;
    d[3][0] = -(right + left) / rml;
    d[3][1] = -(top + bottom) / tmb;

    float fmn = farPlane - nearPlane;

    d[2][2] = -1.0f / fmn;
    d[3][2] = -farPlane / fmn;
    return *this;
}

static inline EQuat SlerpTarget(const EQuat* pqFrom, const EQuat& qTo)
{
    if (!pqFrom)
        return EQuat();
    return qTo;
}

static inline void BlendQuatSlerp(EQuat& qOut, float u, const EQuat& qA, EQuat qB)
{ qOut.Slerp(u, qA, SlerpTarget(&qA, qB)); }
static inline void BlendVec3(EVec3& vOut, const EVec3& vA, const EVec3& vB, float u) { vOut = vA + (vB - vA) * u; }

EMat4& EMat4::BlendQuat(float u, const EMat4& mA, const EMat4& mB)
{
    EQuat qA;
    EQuat qB;
    EVec3 vA;
    EVec3 vB;
    EQuat qBlended;
    EVec3 vBlended;

    qA.FromMat4(mA);
    qB.FromMat4(mB);
    vA = *(const EVec3*)mA.d[3];
    vB = *(const EVec3*)mB.d[3];

    BlendQuatSlerp(qBlended, u, qA, qB);
    qBlended.ToMat4(*this);
    BlendVec3(vBlended, vA, vB, u);

    d[3][0] = vBlended.x;
    d[3][1] = vBlended.y;
    d[3][2] = vBlended.z;
    return *this;
}

static const float kGimbalLockEpsilon = 1.9073486e-6f;

EVec3 EMat4::ToEulerXYZ() const
{
    EMat4 m = *this;
    EVec3 ea;

    m[0].Normalize();
    m[1].Normalize();
    m[2].Normalize();

    float cy = fastsqrtf(m[0][0] * m[0][0] + m[0][1] * m[0][1]);
    if (cy > kGimbalLockEpsilon)
    {
        ea.x = atan2f(m[1][2], m[2][2]);
        ea.y = atan2f(-m[0][2], cy);
        ea.z = atan2f(m[0][1], m[0][0]);
    }
    else
    {
        ea.x = atan2f(-m[2][1], m[1][1]);
        ea.y = atan2f(-m[0][2], cy);
        ea.z = 0.0f;
    }

    return ea;
}
#pragma pop
