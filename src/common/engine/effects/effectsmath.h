#ifndef COMMON_ENGINE_EFFECTS_EFFECTSMATH_H
#define COMMON_ENGINE_EFFECTS_EFFECTSMATH_H

#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/effects/ps2/effectsmathps2.h"
#else
#define EFFECTS_TABLE_ALIGNMENT 4

// Maps the low 23 bits of a random number to [0, 1).
#define RANDOM_BITS_TO_FLOAT(f, bits)                          \
    union                                                      \
    {                                                          \
        unsigned int asInt;                                    \
        float asFloat;                                         \
    } one;                                                     \
    one.asInt = ((bits) & kFloatMantissaMask) | kFloatOneBits; \
    (f) = one.asFloat - 1.0f
#endif

#define PRECOMPUTED_TABLE_SIZE 128

class EMat4;
class EVec3;

namespace Effects
{
    inline void Vec3CrossProduct(const EVec3& A, const EVec3& B, EVec3& dest)
    {
        dest[0] = A[1] * B[2] - A[2] * B[1];
        dest[1] = A[2] * B[0] - A[0] * B[2];
        dest[2] = A[0] * B[1] - A[1] * B[0];
    }
    inline EVec3 Vec3TransformPoint(EMat4& mat, EVec4& v)
    {
        float w = v[0] * mat[0][3] + v[1] * mat[1][3] + v[2] * mat[2][3] + mat[3][3];
        return EVec3(v[0] * mat[0][0] + v[1] * mat[1][0] + v[2] * mat[2][0] + mat[3][0],
                     v[0] * mat[0][1] + v[1] * mat[1][1] + v[2] * mat[2][1] + mat[3][1],
                     v[0] * mat[0][2] + v[1] * mat[1][2] + v[2] * mat[2][2] + mat[3][2]);
    }
    inline void Vec3CombineRows(const EMat4& mat, float a, float b, EVec4& dest)
    {
        dest[0] = a * mat[0][0] + b * mat[1][0];
        dest[1] = a * mat[0][1] + b * mat[1][1];
        dest[2] = a * mat[0][2] + b * mat[1][2];
    }

    void InitEffectsMath();
    void SinCosf(float x, float& sinOut, float& cosOut);
    void Mat4GetColumn(const EMat4& mat, int column, EVec4& dest);
    bool Mat4IsIdentity34(const EMat4& mat);
    void Mat4SetEulerAngles34(float y, float p, float r, EMat4& dest);
    void Mat4Multiply34(const EMat4& A, const EMat4& B, EMat4& dest);

    static const int kRandTable2Size = 20;
    static const int kRandTable2Lag = 3;
    static const unsigned int kFloatMantissaMask = 0x7FFFFF;
    static const unsigned int kFloatOneBits = 0x3F800000;

    inline float RandomBitsToFloat(unsigned int bits)
    {
        float f;
        RANDOM_BITS_TO_FLOAT(f, bits);
        return f;
    }

    extern unsigned int gPrecomputedRand32Table[PRECOMPUTED_TABLE_SIZE];
    extern const EMat4* gpCurrentMatrix1Ptr;
    extern unsigned int gRandTable2[kRandTable2Size];
    extern int gRandIndexk2;
    extern unsigned int gRand;
    extern int gPrecomputedTableIndex;
    extern const int kPreComputedTableSize;
} // namespace Effects

#endif
