#ifndef COMMON_BASE_CORE_E_MAT4_H
#define COMMON_BASE_CORE_E_MAT4_H

#include <stddef.h>
#include <EABase/eabase.h>
#include "common/base/e_standard_heap.h"

#include "common/base/core/e_debug.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"

#if defined(EA_PLATFORM_PS2)
#include <eetypes.h>
#endif

#if defined(EA_PLATFORM_REVOLUTION)
#define E_MATRIX_ALIGNMENT 8
#else
#define E_MATRIX_ALIGNMENT 16
#endif

class EMat4;
class EQuat;
class EStream;
class EVec3;
class EVec4;

class EMat4
{
public:
    EMat4() {}

    EMat4(const EMat4& m) { *this = m; }
    EMat4(const EMat4& a, const EMat4& b) { Mult4x4(a, b); }
    void* operator new(size_t size) { return MainHeap()->MallocAlignedWrapper(size, 16, 0, 0); }
    void operator delete(void* p) { MainHeap()->Free(p); }
    operator float*() { return &d[0][0]; }
    EVec4& operator[](int i) { return *(EVec4*)d[i]; }
    const EVec4& operator[](int i) const { return *(const EVec4*)d[i]; }

    float& operator()(int i, int j)
    {
        E_ASSERT(i >= 0 && i < 4 && j >= 0 && j < 4);
        return ((float*)this)[i * 4 + j];
    }

    float operator()(int i, int j) const
    {
        E_ASSERT(i >= 0 && i < 4 && j >= 0 && j < 4);
        return ((const float*)this)[i * 4 + j];
    }

    EMat4 operator*(const EMat4& m) const { return EMat4(*this, m); }

    EMat4 operator*=(const EMat4& m)
    {
        *this = *this * m;
        return *this;
    }

    EVec3 VectorRotate(const EVec3& v) const
    {
        EVec3 r(v.x * d[0][0] + v.y * d[1][0] + v.z * d[2][0], v.x * d[0][1] + v.y * d[1][1] + v.z * d[2][1],
                v.x * d[0][2] + v.y * d[1][2] + v.z * d[2][2]);
        return r;
    }

    EMat4& Translate(float x, float y, float z) { return Translate(EVec3(x, y, z)); }
    EMat4& Scale(float x, float y, float z) { return Scale(EVec3(x, y, z)); }
    EMat4& Scale(float f) { return Scale(EVec3(f)); }
    EMat4& PostTranslate(float x, float y, float z) { return PostTranslate(EVec3(x, y, z)); }
    EMat4& PreTranslate(float x, float y, float z) { return PreTranslate(EVec3(x, y, z)); }
    EMat4& PreScale(float x, float y, float z) { return PreScale(EVec3(x, y, z)); }
    EMat4& PostScale(float x, float y, float z) { return PostScale(EVec3(x, y, z)); }
    bool Invert()
    {
        EMat4 mTemp = *this;
        return Invert(mTemp);
    }
    void SwapXY()
    {
        float* pRow = d[0];
        for (int i = 0; i < 4; i++, pRow += 4)
        {
            float temp = pRow[0];
            pRow[0] = pRow[1];
            pRow[1] = temp;
        }
    }
    EVec3 operator*(const EVec3& v) const
    {
        return EVec3(v.x * d[0][0] + v.y * d[1][0] + v.z * d[2][0] + d[3][0],
                     v.x * d[0][1] + v.y * d[1][1] + v.z * d[2][1] + d[3][1],
                     v.x * d[0][2] + v.y * d[1][2] + v.z * d[2][2] + d[3][2]);
    }
    EMat4& operator=(const EMat4& m)
    {
#if defined(EA_PLATFORM_PS2)
        u_long128* pDst = (u_long128*)d;
        const u_long128* pSrc = (const u_long128*)m.d;
        pDst[0] = pSrc[0];
        pDst[1] = pSrc[1];
        pDst[2] = pSrc[2];
        pDst[3] = pSrc[3];
#else
        ((long long*)d)[0] = ((const long long*)m.d)[0];
        ((long long*)d)[1] = ((const long long*)m.d)[1];
        ((long long*)d)[2] = ((const long long*)m.d)[2];
        ((long long*)d)[3] = ((const long long*)m.d)[3];
        ((long long*)d)[4] = ((const long long*)m.d)[4];
        ((long long*)d)[5] = ((const long long*)m.d)[5];
        ((long long*)d)[6] = ((const long long*)m.d)[6];
        ((long long*)d)[7] = ((const long long*)m.d)[7];
#endif
        return *this;
    }
    void Mult4x4(const EMat4& a, const EMat4& b);
    EMat4& PreScale(float s);
    EMat4& PreScale(const EVec3& v);
    EMat4& PreTranslate(const EVec3& v);
    EMat4& Set(float f);
    void GetColumn(int i, EVec3& v);
    void GetColumn(int i, EVec4& v) const;
    void SetColumn(int i, const EVec3& v);
    EMat4& Normalize();
    EMat4& Transpose(const EMat4& m);
    EMat4& Transpose();
    EMat4& Id();
    EMat4& Translate(const EVec3& v);
    EMat4& Scale(const EVec3& v);
    float GetScaleX();
    float GetScaleY();
    float GetScaleZ();
    EMat4& RotateX(float angle);
    EMat4& RotateY(float angle);
    EMat4& RotateZ(float angle);
    bool Invert(const EMat4& m);
    void InvertOrthonormal(const EMat4& m);
    EMat4& Rotate(const EVec3& vAxis, float angle);
    EMat4& PreRotateX(float angle);
    EMat4& PostRotateX(float angle);
    EMat4& PreRotateY(float angle);
    EMat4& PostRotateY(float angle);
    EMat4& PreRotateZ(float angle);
    EMat4& PostRotateZ(float angle);
    EMat4& PostTranslate(const EVec3& v);
    EMat4& PostScale(const EVec3& v);
    EMat4& PostScale(float s);
    float GetMaxScale() const;
    void GetHPR(float& heading, float& pitch, float& roll);
    float ExtractAxisRotation(const EVec3& vAxis) const;
    void GetLookAtPos(EVec3& vPos, EVec3& vLookAt, EVec3& vUp);
    EMat4& LookAtPos(const EVec3& vEye, const EVec3& vAt, const EVec3& vUp);
    EMat4& LookAt(const EVec3& vEye, const EVec3& vAt, const EVec3& vUp);
    EMat4& LookAtDirect(const EVec3& vOldUnitDir, const EVec3& vNewUnitDir, float multiplier);
    EMat4& LookDirection(const EVec3& vDir, const EVec3& vUp);
    EMat4& Projection(float fovYDegrees, float aspect, float nearPlane, float farPlane);
    EMat4& Ortho(float left, float right, float bottom, float top, float nearPlane, float farPlane);
    void Decompose(EVec3& vPos, EQuat& qRot, EVec3& vScale) const;
    EMat4& BlendQuat(float u, const EMat4& mA, const EMat4& mB);
    EVec3 ToEulerXYZ() const;

    union
    {
        float d[4][4];
        struct
        {
            float _00, _01, _02, _03;
            float _10, _11, _12, _13;
            float _20, _21, _22, _23;
            float _30, _31, _32, _33;
        };
    };
} __attribute__((aligned(E_MATRIX_ALIGNMENT)));

inline EVec3 operator*(const EVec3& v, const EMat4& m)
{
    return EVec3(v.x * m.d[0][0] + v.y * m.d[1][0] + v.z * m.d[2][0] + m.d[3][0],
                 v.x * m.d[0][1] + v.y * m.d[1][1] + v.z * m.d[2][1] + m.d[3][1],
                 v.x * m.d[0][2] + v.y * m.d[1][2] + v.z * m.d[2][2] + m.d[3][2]);
}
inline EVec3& operator*=(EVec3& vLeft, const EMat4& m)
{
    vLeft = vLeft * m;
    return vLeft;
}
EVec4 operator*(const EVec4& v, const EMat4& m);
inline EVec4& operator*=(EVec4& vLeft, const EMat4& m)
{
    vLeft = vLeft * m;
    return vLeft;
}

EStream& operator<<(EStream& s, const EMat4& m);
EStream& operator>>(EStream& s, EMat4& m);

#if defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2mat4.h"
#endif

#endif
