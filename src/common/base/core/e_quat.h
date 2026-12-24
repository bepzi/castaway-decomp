#ifndef COMMON_BASE_CORE_E_QUAT_H
#define COMMON_BASE_CORE_E_QUAT_H

#include "common/base/core/e_math.h"

class EMat4;
class EVec3;
class EQuat;

EQuat operator*(const EQuat& q, float s);

class EQuat
{
public:
    EQuat() {}
    EQuat(const EQuat& q)
    {
        x = q.x;
        y = q.y;
        z = q.z;
        w = q.w;
    }
    EQuat(float fx, float fy, float fz, float fw)
    {
        x = fx;
        y = fy;
        z = fz;
        w = fw;
    }
    EQuat(const EVec3& vAxis, float angle) { Set(vAxis, angle); }
    EQuat(float fx, float fy, float fz) { Set(fx, fy, fz); }
    EQuat operator-(const EQuat& q) const { return EQuat(x - q.x, y - q.y, z - q.z, w - q.w); }
    EQuat operator+(const EQuat& q) const { return EQuat(x + q.x, y + q.y, z + q.z, w + q.w); }
    EQuat operator*(const EQuat& q) const
    {
        return EQuat(q.w * x - q.z * y + q.y * z + q.x * w, q.z * x + q.w * y - q.x * z + q.y * w,
                     -q.y * x + q.x * y + q.w * z + q.z * w, -q.x * x - q.y * y - q.z * z + q.w * w);
    }
    float& operator[](int i) { return d[i]; }
    float operator[](int i) const { return d[i]; }
    float Dot(const EQuat& q) const { return x * q.x + y * q.y + z * q.z + w * q.w; }
    float MagSq() const { return x * x + y * y + z * z + w * w; }
    float Mag() const { return fastsqrtf(MagSq()); }
    EQuat& Normalize()
    {
        float mag = Mag();
        if (mag == 0.0f)
        {
            Id();
        }
        else
        {
            float invMag = 1.0f / mag;
            x *= invMag;
            y *= invMag;
            z *= invMag;
            w *= invMag;
        }
        return *this;
    }
    EQuat& Lerp(float u, const EQuat& qA, const EQuat& qB)
    {
        *this = qA + (qB - qA) * u;
        return *this;
    }
    EQuat& Id()
    {
        x = y = z = 0.0f;
        w = 1.0f;
        return *this;
    }
    EQuat GetInvert() const { return EQuat(-x, -y, -z, w); }
    void ToMat4(EMat4& m) const;
    void FromMat4(const EMat4& m);
    void GetAxis(EVec3& vRotAxis) const;
    void GetAxisAngle(EVec3& vRotAxis, float& rotAngle) const;
    float ExtractAxisRotation(const EVec3& vAxis) const;
    EQuat& SetEuler(float rotX, float rotY, float rotZ);
    EQuat& Set(float rotX, float rotY, float rotZ);
    EQuat& Slerp(float u, const EQuat& qA, EQuat qB);
    EQuat& SlerpNoFlip(float u, const EQuat& qA, const EQuat& qB);
    EQuat& Align(const EQuat& q);
    EQuat& Scale(float u, const EQuat& q);
    EQuat& Set(const EVec3& vAxis, float angle);
    EQuat& Set(const EVec3& vFrom, const EVec3& vTo);

    union
    {
        float d[4];
        struct
        { float x, y, z, w; };
    };
};

inline EQuat operator*(const EQuat& q, float s) { return EQuat(s * q.x, s * q.y, s * q.z, s * q.w); }

#endif
