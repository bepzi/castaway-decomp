#include "common/base/core/e_mat4.h"
#include <EABase/eabase.h>
#include <math.h>
#include "common/base/core/e_vec4.h"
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

#if defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2mat4.cpp"
#else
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
#else
    for (int i = 0; i < 4; i++)
    {
        (*this)[i] = a[i] * b;
    }
#endif
}

EMat4& EMat4::PreScale(float s)
{
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            (*this)(i, j) *= s;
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
#endif

EStream& operator<<(EStream& s, const EMat4& m)
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            s << m.d[i][j];
        }
    }

    return s;
}

EStream& operator>>(EStream& s, EMat4& m)
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            s >> m.d[i][j];
        }
    }
    return s;
}

EMat4& EMat4::Set(float f)
{
    _03 = _02 = _01 = _00 = f;
    _13 = _12 = _11 = _10 = f;
    _23 = _22 = _21 = _20 = f;
    _33 = _32 = _31 = _30 = f;
    return *this;
}

void EMat4::GetColumn(int i, EVec3& v)
{
    EA_ALIGNED(float*, pColumn, 4) = v.d;
    pColumn[0] = d[0][i];
    pColumn[1] = d[1][i];
    pColumn[2] = d[2][i];
}

void EMat4::GetColumn(int i, EVec4& v) const
{
    v.x = d[0][i];
    v.y = d[1][i];
    v.z = d[2][i];
    v.w = d[3][i];
}

void EMat4::SetColumn(int i, const EVec3& v)
{
    d[0][i] = v.x;
    d[1][i] = v.y;
    d[2][i] = v.z;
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
            (*this)(y, x) = m(x, y);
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
    (*this)[3] = v;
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

float EMat4::GetScaleZ()
{
    EVec3 tmp;
    GetColumn(2, tmp);
    return tmp.Mag();
}

EMat4& EMat4::RotateX(float angle)
{
    Id();

    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    d[1][2] = sinAngle;
    d[2][1] = -sinAngle;
    d[2][2] = cosAngle;
    d[1][1] = cosAngle;
    return *this;
}

EMat4& EMat4::RotateY(float angle)
{
    Id();

    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    d[2][0] = sinAngle;
    d[0][2] = -sinAngle;
    d[2][2] = cosAngle;
    d[0][0] = cosAngle;
    return *this;
}

EMat4& EMat4::RotateZ(float angle)
{
    Id();

    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    d[0][1] = sinAngle;
    d[1][0] = -sinAngle;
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

void EMat4::InvertOrthonormal(const EMat4& m)
{
    for (int i = 0; i < 3; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            d[j][i] = m.d[i][j];
        }
    }

    for (int i = 0; i < 3; i++)
    {
        d[3][i] = -(m[3][0] * d[0][i] + m[3][1] * d[1][i] + m[3][2] * d[2][i]);
    }
    _33 = 1.0f;
}

EMat4& EMat4::Rotate(const EVec3& vAxis, float angle)
{
    float fSin, fCos;
    SinCos(angle, fSin, fCos);
    float fOneMinusCos = 1.0f - fCos;

    float fX2 = vAxis[0] * vAxis[0];
    float fY2 = vAxis[1] * vAxis[1];
    float fZ2 = vAxis[2] * vAxis[2];
    float fXYM = vAxis[0] * vAxis[1] * fOneMinusCos;
    float fXZM = vAxis[0] * vAxis[2] * fOneMinusCos;
    float fYZM = vAxis[1] * vAxis[2] * fOneMinusCos;
    float fXSin = vAxis[0] * fSin;
    float fYSin = vAxis[1] * fSin;
    float fZSin = vAxis[2] * fSin;

    d[0][0] = fX2 * fOneMinusCos + fCos;
    d[0][1] = fXYM + fZSin;
    d[0][2] = fXZM - fYSin;
    d[0][3] = 0.0f;

    d[1][0] = fXYM - fZSin;
    d[1][1] = fY2 * fOneMinusCos + fCos;
    d[1][2] = fYZM + fXSin;
    d[1][3] = 0.0f;

    d[2][0] = fXZM + fYSin;
    d[2][1] = fYZM - fXSin;
    d[2][2] = fZ2 * fOneMinusCos + fCos;
    d[2][3] = 0.0f;

    d[3][0] = 0.0f;
    d[3][1] = 0.0f;
    d[3][2] = 0.0f;
    d[3][3] = 1.0f;

    return *this;
}

EMat4& EMat4::PreRotateX(float angle)
{
    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    float nsinAngle = -sinAngle;

    float a = d[1][0];
    d[1][0] = cosAngle * a + sinAngle * d[2][0];
    d[2][0] = nsinAngle * a + cosAngle * d[2][0];
    a = d[1][1];
    d[1][1] = cosAngle * a + sinAngle * d[2][1];
    d[2][1] = nsinAngle * a + cosAngle * d[2][1];
    a = d[1][2];
    d[1][2] = cosAngle * a + sinAngle * d[2][2];
    d[2][2] = nsinAngle * a + cosAngle * d[2][2];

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

EMat4& EMat4::PreRotateY(float angle)
{
    float sinAngle, cosAngle;
    SinCos(angle, sinAngle, cosAngle);
    float nsinAngle = -sinAngle;

    float a = d[0][0];
    d[0][0] = cosAngle * a + nsinAngle * d[2][0];
    d[2][0] = sinAngle * a + cosAngle * d[2][0];
    a = d[0][1];
    d[0][1] = cosAngle * a + nsinAngle * d[2][1];
    d[2][1] = sinAngle * a + cosAngle * d[2][1];
    a = d[0][2];
    d[0][2] = cosAngle * a + nsinAngle * d[2][2];
    d[2][2] = sinAngle * a + cosAngle * d[2][2];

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
    d[3][0] += v[0];
    d[3][1] += v[1];
    d[3][2] += v[2];
    return *this;
}

EMat4& EMat4::PostScale(const EVec3& v)
{
    d[0][0] *= v[0];
    d[1][0] *= v[0];
    d[2][0] *= v[0];
    d[3][0] *= v[0];
    d[0][1] *= v[1];
    d[1][1] *= v[1];
    d[2][1] *= v[1];
    d[3][1] *= v[1];
    d[0][2] *= v[2];
    d[1][2] *= v[2];
    d[2][2] *= v[2];
    d[3][2] *= v[2];
    return *this;
}

EMat4& EMat4::PostScale(float s)
{
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            (*this)(i, j) *= s;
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
        {
            axisScale += fabsf(d[j][i]);
        }
        if (axisScale > maxScale)
        {
            maxScale = axisScale;
        }
    }

    return maxScale;
}

void EMat4::GetHPR(float& heading, float& pitch, float& roll)
{
    heading = atan2f(d[2][0], d[2][2]);
    float xSq = Sqr(d[2][0]);
    float zSq = Sqr(d[2][2]);
    pitch = -atan2f(d[2][1], fastsqrtf(xSq + zSq));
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
    vPos = (*this)[3];
    vLookAt = vPos - (*this)[2];
    vUp = (*this)[2] / (*this)[0];
}

EMat4& EMat4::LookAtPos(const EVec3& vEye, const EVec3& vAt, const EVec3& vUp)
{
    EVec3 zbody = vEye - vAt;
    zbody.Normalize();

    EVec3 xbody = vUp / zbody;
    xbody.Normalize();

    EVec3 ybody = zbody / xbody;
    ybody.Normalize();

    (*this)[0] = xbody;
    (*this)[0][3] = 0.0f;
    (*this)[1] = ybody;
    (*this)[1][3] = 0.0f;
    (*this)[2] = zbody;
    (*this)[2][3] = 0.0f;
    (*this)[3] = vEye;
    (*this)[3][3] = 1.0f;

    return *this;
}

EMat4& EMat4::LookAt(const EVec3& vEye, const EVec3& vAt, const EVec3& vUp)
{
    LookAtPos(vEye, vAt, vUp);
    Invert();
    return *this;
}

EMat4& EMat4::LookAtDirect(const EVec3& vOldUnitDir, const EVec3& vNewUnitDir, float multiplier)
{
    float dot = vOldUnitDir * vNewUnitDir;
    float angle = acosf(dot);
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

EMat4& EMat4::LookDirection(const EVec3& vDir, const EVec3& vUp)
{
    EVec3 zbody = -vDir;
    zbody.Normalize();

    EVec3 xbody = vUp / zbody;
    xbody.Normalize();

    EVec3 ybody = zbody / xbody;
    ybody.Normalize();

    (*this)[0] = xbody;
    (*this)[0][3] = 0.0f;
    (*this)[1] = ybody;
    (*this)[1][3] = 0.0f;
    (*this)[2] = zbody;
    (*this)[2][3] = 0.0f;
    d[3][0] = 0.0f;
    d[3][1] = 0.0f;
    d[3][2] = 0.0f;
    d[3][3] = 1.0f;

    return *this;
}

EMat4& EMat4::Projection(float fovYDegrees, float aspect, float nearPlane, float farPlane)
{
    float fovy = ANGLE_DTOR(fovYDegrees) * 0.5f;
    float cot = cosf(fovy) / sinf(fovy);

    Id();
    d[0][0] = cot / aspect;
    d[1][1] = cot;
#if defined(EA_PLATFORM_REVOLUTION)
    d[2][2] = nearPlane / (nearPlane - farPlane);
    d[3][2] = (nearPlane * farPlane) / (nearPlane - farPlane);
#else
    d[2][2] = (nearPlane + farPlane) / (nearPlane - farPlane);
    d[3][2] = (2.0f * nearPlane * farPlane) / (nearPlane - farPlane);
#endif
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
#if defined(EA_PLATFORM_REVOLUTION)
    d[2][2] = -1.0f / fmn;
    d[3][2] = -farPlane / fmn;
#else
    d[2][2] = -2.0f / fmn;
    d[3][2] = -(farPlane + nearPlane) / fmn;
#endif
    return *this;
}

void EMat4::Decompose(EVec3& vPos, EQuat& qRot, EVec3& vScale) const
{
    EMat4 m = *this;
    EVec3 vRowScale(m.GetScaleX(), m.GetScaleY(), m.GetScaleZ());
    m.Normalize();
    vPos = m[3];
    qRot.FromMat4(m);
    vScale = vRowScale;
}

static inline EQuat SlerpTarget(const EQuat* pqFrom, const EQuat& qTo)
{
    if (!pqFrom)
    {
        return EQuat();
    }
    return qTo;
}

static inline void BlendQuatSlerp(EQuat& qOut, float u, const EQuat& qA, EQuat qB)
{ qOut.Slerp(u, qA, SlerpTarget(&qA, qB)); }

EMat4& EMat4::BlendQuat(float u, const EMat4& mA, const EMat4& mB)
{
    EQuat qA;
    EQuat qB;
    EVec3 vA;
    EVec3 vB;
    qA.FromMat4(mA);
    qB.FromMat4(mB);
    vA = mA[3];
    vB = mB[3];

    EQuat qBlended;
    BlendQuatSlerp(qBlended, u, qA, qB);
    qBlended.ToMat4(*this);

    EVec3 vBlended;
    vBlended.Lerp(u, vA, vB);
    d[3][0] = vBlended[0];
    d[3][1] = vBlended[1];
    d[3][2] = vBlended[2];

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
