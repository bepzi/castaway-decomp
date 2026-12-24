#ifndef COMMON_BASE_CORE_E_VEC4_H
#define COMMON_BASE_CORE_E_VEC4_H

#include <stddef.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_math.h"
#include "common/base/core/e_vec3.h"

#if defined(EA_PLATFORM_PS2)
#define E_VECTOR_ALIGNMENT 16
#else
#define E_VECTOR_ALIGNMENT 4
#endif

class EVec2;
class EVec3;

class EVec4
{
public:
    void Set(float fx, float fy, float fz, float fw)
    {
        x = fx;
        y = fy;
        z = fz;
        w = fw;
    }

    EVec4(const EVec3& v, float fw) { Set(v.x, v.y, v.z, fw); }
    EVec4() {}
    EVec4(float f) { x = y = z = w = f; }
    EVec4(float fx, float fy, float fz, float fw)
    {
        x = fx;
        y = fy;
        z = fz;
        w = fw;
    }
    EVec4(const EVec4& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = v.w;
    }
    EVec4(const EVec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = 1.0f;
    }
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }

    EVec4& operator=(const EVec2& v)
    {
        x = v.x;
        y = v.y;
        return *this;
    }

    EVec4& operator=(const EVec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }

    EVec4& operator=(const EVec4& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = v.w;
        return *this;
    }

    EVec4& operator=(float f)
    {
        x = f;
        y = f;
        z = f;
        w = f;
        return *this;
    }
    float& operator[](int i) { return d[i]; }
    float operator[](int i) const { return d[i]; }
    operator EVec2&() const { return *(EVec2*)this; }
    operator EVec3&() const { return *(EVec3*)this; }
    EVec4 operator+(const EVec4& v) const { return EVec4(x + v.x, y + v.y, z + v.z, w + v.w); }
    EVec4& operator+=(const EVec3& v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        return *this;
    }

    EVec4& operator+=(const EVec4& v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
        w += v.w;
        return *this;
    }

    EVec4 operator-(const EVec4& v) const { return EVec4(x - v.x, y - v.y, z - v.z, w - v.w); }

    EVec4 operator-() const { return EVec4(-x, -y, -z, -w); }

    EVec4 operator*(float scaler) const { return EVec4(x * scaler, y * scaler, z * scaler, w * scaler); }

    EVec4 operator/(const EVec4& v) const
    { return EVec4(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x, 1.0f); }

    EVec4& operator-=(const EVec4& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
        w -= v.w;
        return *this;
    }
    EVec4& operator*=(float f)
    {
        x = x * f;
        y = y * f;
        z = z * f;
        w = w * f;
        return *this;
    }
    EVec4 Mult(const EVec4& v) const { return EVec4(x * v.x, y * v.y, z * v.z, w * v.w); }
    EVec4& Mult(const EVec4& a, const EVec4& b)
    {
        *this = a.Mult(b);
        return *this;
    }
    EVec4& Mult(const EVec3& a, const EVec3& b)
    {
        *this = a.Mult(b);
        return *this;
    }
    EVec4& operator/=(float f)
    {
        float invScaler = 1.0f / f;
        x = x * invScaler;
        y = y * invScaler;
        z = z * invScaler;
        w = w * invScaler;
        return *this;
    }
    bool operator==(const EVec3& v) const { return x == v.x && y == v.y && z == v.z && 1.0f == w; }

    bool operator!=(const EVec3& v) const { return x != v.x || y != v.y || z != v.z || 1.0f != w; }

    bool operator!=(const EVec4& v) const { return x != v.x || y != v.y || z != v.z || w != v.w; }

    float MagSq() const { return x * x + y * y + z * z + w * w; }

    float Mag() const { return fastsqrtf(MagSq()); }

    EVec4& Normalize()
    {
        float mag = Mag();
        if (0.0f != mag)
        {
            *this /= mag;
        }
        return *this;
    }

    EVec4& Normalize2()
    {
        float mag = ((EVec2*)this)->Mag();
        if (0.0f != mag)
        {
            *(EVec2*)this /= mag;
        }
        z = 0.0f;
        w = 1.0f;
        return *this;
    }

    EVec4& Normalize3()
    {
        ((EVec3*)this)->Normalize();
        w = 1.0f;
        return *this;
    }

    void Set(float f) { x = y = z = w = f; }
    void Clamp(float fMin, float fMax)
    {
        for (int i = 0; i < 4; i++)
        {
            d[i] = d[i] < fMin ? fMin : (d[i] > fMax ? fMax : d[i]);
        }
    }
    void ToU8s(unsigned char* out) const;
    void FromU8s(const unsigned char* in);

    union
    {
        float d[4];
        struct
        { float x, y, z, w; };
    };

    static EVec4 s_vZero;
    static EVec4 s_vX;
    static EVec4 s_vY;
    static EVec4 s_vZ;
    static EVec4 s_vW;
} __attribute__((aligned(E_VECTOR_ALIGNMENT)));

inline EVec4 operator*(float scaler, const EVec4& v)
{ return EVec4(scaler * v[0], scaler * v[1], scaler * v[2], scaler * v[3]); }

extern EVec3 _Z_AXIS;

#endif
