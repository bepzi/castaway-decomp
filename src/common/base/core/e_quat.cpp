#include "common/base/core/e_quat.h"
#include <EABase/eabase.h>
#include <math.h>
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_math.h"

void EQuat::ToMat4(EMat4& m) const
{
    const float& x = this->x;
    const float& y = this->y;
    const float& z = this->z;
    const float& w = this->w;
    float fTx = 2.0f * x;
    float fTy = 2.0f * y;
    float fTz = 2.0f * z;
    float fTwx = fTx * w;
    float fTwy = fTy * w;
    float fTwz = fTz * w;
    float fTxx = fTx * x;
    float fTxy = fTy * x;
    float fTxz = fTz * x;
    float fTyy = fTy * y;
    float fTyz = fTz * y;
    float fTzz = fTz * z;
    m.d[0][0] = 1.0f - (fTyy + fTzz);
    m.d[0][1] = fTxy + fTwz;
    m.d[0][2] = fTxz - fTwy;
    m.d[0][3] = 0.0f;
    m.d[1][0] = fTxy - fTwz;
    m.d[1][1] = 1.0f - (fTxx + fTzz);
    m.d[1][2] = fTyz + fTwx;
    m.d[1][3] = 0.0f;
    m.d[2][0] = fTxz + fTwy;
    m.d[2][1] = fTyz - fTwx;
    m.d[2][2] = 1.0f - (fTxx + fTyy);
    m.d[2][3] = 0.0f;
    m.d[3][0] = 0.0f;
    m.d[3][1] = 0.0f;
    m.d[3][2] = 0.0f;
    m.d[3][3] = 1.0f;
}

void EQuat::FromMat4(const EMat4& m)
{
    static int s_iNext[3] = { 1, 2, 0 };
    float& x = this->x;
    float& y = this->y;
    float& z = this->z;
    float& w = this->w;
    float fTrace = m.d[2][2] + (m.d[0][0] + m.d[1][1]);
    if (fTrace > 0.0f)
    {
        float fRoot = fastsqrtf(1.0f + fTrace);
        w = 0.5f * fRoot;
        fRoot = 0.5f / fRoot;
        x = (m.d[1][2] - m.d[2][1]) * fRoot;
        y = (m.d[2][0] - m.d[0][2]) * fRoot;
        z = (m.d[0][1] - m.d[1][0]) * fRoot;
    }
    else
    {
        int i = 0;
        if (m.d[1][1] > m.d[0][0])
            i = 1;
        if (m.d[2][2] > m.d[i][i])
            i = 2;
        int j = s_iNext[i];
        int k = s_iNext[j];
        float fRoot = fastsqrtf(1.0f + (m.d[i][i] - m.d[j][j] - m.d[k][k]));
        EA_ALIGNED(float*, apkQuat[3], 4) = { &x, &y, &z };
        *apkQuat[i] = 0.5f * fRoot;
        fRoot = 0.5f / fRoot;
        w = (m.d[j][k] - m.d[k][j]) * fRoot;
        *apkQuat[j] = (m.d[i][j] + m.d[j][i]) * fRoot;
        *apkQuat[k] = (m.d[i][k] + m.d[k][i]) * fRoot;
    }
}

static inline void GetAxisAngle(const EQuat& q, EVec3& vRotAxis, float& rotAngle)
{
    float fSqrLength = q.z * q.z + (q.x * q.x + q.y * q.y);
    if (fSqrLength < 5.0e-07f)
    {
        rotAngle = 0.0f;
        vRotAxis.Set(1.0f, 0.0f, 0.0f);
    }
    else
    {
        rotAngle = 2.0f * (float)acos(q.w);
        float fInvLength = 1.0f / fastsqrtf(fSqrLength);
        vRotAxis.x = q.x * fInvLength;
        vRotAxis.y = q.y * fInvLength;
        vRotAxis.z = q.z * fInvLength;
    }
}

float EQuat::ExtractAxisRotation(const EVec3& vAxis) const
{
    EVec3 vRotAxis;
    float rotAngle;
    GetAxisAngle(*this, vRotAxis, rotAngle);
    float dot = vRotAxis * vAxis;
    return dot * rotAngle;
}

EQuat& EQuat::SetEuler(float rotX, float rotY, float rotZ)
{
    float sinAngleX = sin(0.5f * rotX);
    float cosAngleX = cos(0.5f * rotX);
    float sinAngleY = sin(0.5f * rotY);
    float cosAngleY = cos(0.5f * rotY);
    float sinAngleZ = sin(0.5f * rotZ);
    float cosAngleZ = cos(0.5f * rotZ);
    x = cosAngleZ * (sinAngleX * cosAngleY) - sinAngleZ * (cosAngleX * sinAngleY);
    y = cosAngleZ * (cosAngleX * sinAngleY) + sinAngleZ * (sinAngleX * cosAngleY);
    z = sinAngleZ * (cosAngleX * cosAngleY) - cosAngleZ * (sinAngleX * sinAngleY);
    w = cosAngleZ * (cosAngleX * cosAngleY) + sinAngleZ * (sinAngleX * sinAngleY);
    return *this;
}

EQuat& EQuat::Set(float rotX, float rotY, float rotZ)
{
    EQuat qRotX(EVec3(1.0f, 0.0f, 0.0f), rotX);
    EQuat qRotY(EVec3(0.0f, 1.0f, 0.0f), rotY);
    EQuat qRotZ(EVec3(0.0f, 0.0f, 1.0f), rotZ);
    *this = qRotX * qRotY * qRotZ;
    return *this;
}

EQuat& EQuat::Slerp(float u, const EQuat& qA, EQuat qB)
{
    float dot = qA.Dot(qB);
    if (dot < 0.0f)
    {
        dot = -dot;
        qB.x = -qB.x;
        qB.y = -qB.y;
        qB.z = -qB.z;
        qB.w = -qB.w;
    }
    if (u == 0.0f)
    {
        *this = qA;
    }
    else if (u == 1.0f)
    {
        *this = qB;
    }
    else if (dot >= 0.999f)
    {
        Lerp(u, qA, qB);
        Normalize();
    }
    else
    {
        float theta = acos(dot);
        float sinTheta = sin(theta);
        float invSinTheta = 1.0f / sinTheta;
        *this = qA * (invSinTheta * (float)sin((1.0f - u) * theta)) + qB * (invSinTheta * (float)sin(u * theta));
    }
    return *this;
}

static inline void SlerpNoFlip(EQuat& qOut, float u, const EQuat& qA, const EQuat& qB)
{
    if (u == 0.0f)
    {
        qOut = qA;
    }
    else if (u == 1.0f)
    {
        qOut = qB;
    }
    else
    {
        float dot = qA.w * qB.w + (qA.z * qB.z + (qA.x * qB.x + qA.y * qB.y));
        if (dot >= 0.999f)
        {
            qOut.Lerp(u, qA, qB);
            qOut.Normalize();
        }
        else
        {
            float theta = acos(dot);
            float sinTheta = sin(theta);
            float invSinTheta = 1.0f / sinTheta;
            qOut = qA * (invSinTheta * (float)sin((1.0f - u) * theta)) + qB * (invSinTheta * (float)sin(u * theta));
        }
    }
}

EQuat& EQuat::Scale(float u, const EQuat& q)
{
    if (u == 0.0f)
    {
        Id();
    }
    else if (u == 1.0f)
    {
        *this = q;
    }
    else
    {
        EQuat qId;
        qId.Id();
        SlerpNoFlip(*this, u, qId, q);
        Slerp(u, qId, q);
    }
    return *this;
}

EQuat& EQuat::Set(const EVec3& vAxis, float angle)
{
    float sinAngle = sin(0.5f * angle);
    float cosAngle = cos(0.5f * angle);
    x = vAxis.x * sinAngle;
    y = vAxis.y * sinAngle;
    z = vAxis.z * sinAngle;
    w = cosAngle;
    return *this;
}
