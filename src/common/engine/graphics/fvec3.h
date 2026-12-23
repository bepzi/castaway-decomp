#ifndef COMMON_ENGINE_GRAPHICS_FVEC3_H
#define COMMON_ENGINE_GRAPHICS_FVEC3_H

#include "common/base/core/e_vec3.h"

template <class T>
class FVec3
{
public:
    FVec3()
    {
        x = 0;
        y = 0;
        z = 0;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    FVec3& operator=(const FVec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
#endif

    EVec3 GetEVec3();
    float Convert(T v);
    T Convert(float f) { return (T)(65535.0f * f); }

    void Set(float fx, float fy, float fz)
    {
        x = Convert(fx);
        y = Convert(fy);
        z = Convert(fz);
    }

    void SetAll(float f) { x = y = z = Convert(f); }

    void SetEVec3(const EVec3& v)
    {
        x = Convert(v.x);
        y = Convert(v.y);
        z = Convert(v.z);
    }

private:
    union
    {
        T d[3] EA_PACKED;
        struct
        { T x, y, z; } EA_PACKED;
    };
} __attribute__((packed));

template <class T>
EVec3 FVec3<T>::GetEVec3()
{ return EVec3(Convert(x), Convert(y), Convert(z)); }

template <class T>
float FVec3<T>::Convert(T v)
{ return v / 65535.0f; }

#endif
