#ifndef COMMON_BASE_CORE_E_VEC2_H
#define COMMON_BASE_CORE_E_VEC2_H

#include "common/base/core/e_math.h"

class EVec2;

class EVec2
{
public:
    EVec2() {}
    EVec2(float f) { x = y = f; }
    EVec2(float fx, float fy)
    {
        x = fx;
        y = fy;
    }
    EVec2(int ix, int iy)
    {
        x = ix;
        y = iy;
    }
    EVec2(const EVec2& v)
    {
        x = v.x;
        y = v.y;
    }
    float& operator[](int i) { return d[i]; }
    float operator[](int i) const { return d[i]; }


    EVec2 operator+(const EVec2& v) const { return EVec2(x + v.x, y + v.y); }
    EVec2& operator+=(const EVec2& v)
    {
        x += v.x;
        y += v.y;
        return *this;
    }
    EVec2 operator-(const EVec2& v) const { return EVec2(x - v.x, y - v.y); }
    EVec2 operator-() const { return EVec2(-x, -y); }
    EVec2& operator-=(const EVec2& v)
    {
        x -= v.x;
        y -= v.y;
        return *this;
    }
    EVec2 operator*(float scaler) const { return EVec2(x * scaler, y * scaler); }


    EVec2& operator*=(float f)
    {
        x = x * f;
        y = y * f;
        return *this;
    }

    float operator*(const EVec2& v) const { return x * v.x + y * v.y; }

    EVec2 operator/(float f) const
    {
        float invScaler = 1.0f / f;
        return EVec2(x * invScaler, y * invScaler);
    }
    EVec2& operator/=(float f)
    {
        float invScaler = 1.0f / f;
        x = x * invScaler;
        y = y * invScaler;
        return *this;
    }
    bool operator==(const EVec2& v) const { return x == v.x && y == v.y; }
    bool operator!=(const EVec2& v) const { return x != v.x || y != v.y; }
    float MagSq() const { return x * x + y * y; }
    float Mag() const { return fastsqrtf(MagSq()); }
    EVec2& Normalize()
    {
        float mag = Mag();
        if (0.0f != mag)
        {
            *this /= mag;
        }
        return *this;
    }
    void Set(float fx, float fy)
    {
        x = fx;
        y = fy;
    }
    void Set(float f) { x = y = f; }


    union
    {
        float d[2];
        struct
        { float x, y; };
    };
};

inline EVec2 operator*(float scaler, const EVec2& v) { return EVec2(scaler * v.x, scaler * v.y); }

#endif
