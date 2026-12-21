#ifndef COMMON_BASE_CORE_E_QUAT_H
#define COMMON_BASE_CORE_E_QUAT_H

#include "common/base/core/e_math.h"

class EMat4;
class EVec3;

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
    EQuat operator*(const EQuat& q) const
    {
        return EQuat(q.x * w + (q.y * z + (q.w * x - q.z * y)), q.y * w + ((q.z * x + q.w * y) - q.x * z),
                     q.z * w + (q.w * z + (-q.y * x + q.x * y)), q.w * w + ((-q.x * x - q.y * y) - q.z * z));
    }
    EQuat operator+(const EQuat& q) const { return EQuat(x + q.x, y + q.y, z + q.z, w + q.w); }
    float MagSq() const { return w * w + (z * z + (x * x + y * y)); }
    float Mag() const { return fastsqrtf(MagSq()); }
    EQuat& Id()
    {
        x = y = z = 0.0f;
        w = 1.0f;
        return *this;
    }
    EQuat GetInvert() const { return EQuat(-x, -y, -z, w); }
    EQuat& Normalize()
    {
        float mag = Mag();
        if (0.0f == mag)
        {
            Id();
        }
        else
        {
            float inv = 1.0f / mag;
            x *= inv;
            y *= inv;
            z *= inv;
            w *= inv;
        }
        return *this;
    }
    EQuat& Lerp(float u, const EQuat& qA, const EQuat& qB);
    float Dot(const EQuat& q) const { return w * q.w + (z * q.z + (x * q.x + y * q.y)); }
    void ToMat4(EMat4& m) const;
    void FromMat4(const EMat4& m);
    float ExtractAxisRotation(const EVec3& vAxis) const;
    EQuat& SetEuler(float rotX, float rotY, float rotZ);
    EQuat& Set(float rotX, float rotY, float rotZ);
    EQuat& Slerp(float u, const EQuat& qA, EQuat qB);
    EQuat& Scale(float u, const EQuat& q);
    EQuat& Set(const EVec3& vAxis, float angle);

    union
    {
        float d[4];
        struct
        { float x, y, z, w; };
    };
};

inline EQuat operator*(const EQuat& q, float s) { return EQuat(s * q.x, s * q.y, s * q.z, s * q.w); }

inline EQuat& EQuat::Lerp(float u, const EQuat& qA, const EQuat& qB)
{
    *this = qA + (qB - qA) * u;
    return *this;
}

#endif
