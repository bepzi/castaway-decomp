#ifndef COMMON_BASE_CORE_E_VEC3_H
#define COMMON_BASE_CORE_E_VEC3_H

class EVec2;
class EVec3;

#include <math.h>
#include "common/base/core/e_vec2.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/MTX.h>
#endif

class EVec3
{
public:
    EVec3() {}
    EVec3(float f) { x = y = z = f; }
    EVec3(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }

    EVec3(const EVec2& v)
    {
        x = v.x;
        y = v.y;
        z = 0.0f;
    }
    EVec3(const EVec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
    }
    float& operator[](int i)
    {
        float* p = (float*)this + i;
        return *p;
    }

    float operator[](int i) const { return d[i]; }

    operator EVec2&() const { return *(EVec2*)this; }

    EVec3 operator+(const EVec3& o) const { return EVec3(x + o.x, y + o.y, z + o.z); }

    EVec3& operator+=(const EVec3& o)
    {
        x += o.x;
        y += o.y;
        z += o.z;
        return *this;
    }
    EVec3 operator-(const EVec3& o) const { return EVec3(x - o.x, y - o.y, z - o.z); }

    void Clamp(float fMin, float fMax)
    {
        for (int i = 0; i < 3; i++)
        {
            d[i] = d[i] < fMin ? fMin : (d[i] > fMax ? fMax : d[i]);
        }
    }
    EVec3 operator-() const { return EVec3(-x, -y, -z); }

    EVec3& operator-=(const EVec3& o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }

    EVec3 operator*(float scaler) const { return EVec3(x * scaler, y * scaler, z * scaler); }

    EVec3& operator*=(float s)
    {
        x = x * s;
        y = y * s;
        z = z * s;
        return *this;
    }

    EVec3& Lerp(float u, const EVec3& vA, const EVec3& vB)
    {
        *this = vA + (vB - vA) * u;
        return *this;
    }

    EVec3 Mult(const EVec3& o) const { return EVec3(x * o.x, y * o.y, z * o.z); }
    EVec3 operator/(float f) const
    {
        float invScaler = 1.0f / f;
        return EVec3(x * invScaler, y * invScaler, z * invScaler);
    }

    EVec3& operator/=(float f)
    {
        float invScaler = 1.0f / f;
        x = x * invScaler;
        y = y * invScaler;
        z = z * invScaler;
        return *this;
    }

    EVec3 operator/(const EVec3& o) const { return EVec3(y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x); }

    bool operator==(const EVec3& o) const { return x == o.x && y == o.y && z == o.z; }

    bool operator!=(const EVec3& o) const { return x != o.x || y != o.y || z != o.z; }

    void Set(float fx, float fy, float fz)
    {
        x = fx;
        y = fy;
        z = fz;
    }

    void Set(float f) { x = y = z = f; }

    float MagSq() const
    {
#if defined(EA_PLATFORM_REVOLUTION)
        return PSVECSquareMag((const Vec*)this);
#else
        return x * x + y * y + z * z;
#endif
    }

    float Mag() const
    {
#if defined(EA_PLATFORM_REVOLUTION)
        return PSVECMag((const Vec*)this);
#else
        return fastsqrtf(MagSq());
#endif
    }

    EVec3& Normalize()
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (0.0f != x || 0.0f != y || 0.0f != z)
        {
            PSVECNormalize((const Vec*)this, (Vec*)this);
        }
#else
        float mag = Mag();
        if (mag != 0.0f)
        {
            float invMag = 1.0f / mag;
            x *= invMag;
            y *= invMag;
            z *= invMag;
        }
#endif
        return *this;
    }

    float operator*(const EVec3& o) const
    {
#if defined(EA_PLATFORM_REVOLUTION)
        return PSVECDotProduct((const Vec*)this, (const Vec*)&o);
#else
        return x * o.x + y * o.y + z * o.z;
#endif
    }

    void ToU8s(unsigned char* pOut) const;
    void ToS8s(signed char* p) const;
    void FromS8s(signed char* p);

    union
    {
        float d[3];
        struct
        { float x, y, z; };
    };
};

inline EVec3 operator*(float scaler, const EVec3& v) { return EVec3(scaler * v.x, scaler * v.y, scaler * v.z); }

#endif
