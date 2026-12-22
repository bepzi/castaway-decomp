#ifndef COMMON_ENGINE_EFFECTS_EFFECTSMATH_H
#define COMMON_ENGINE_EFFECTS_EFFECTSMATH_H
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_vec3.h"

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
} // namespace Effects
namespace Effects
{
    void InitEffectsMath();
}
namespace Effects
{
    void SinCosf(float x, float& sinOut, float& cosOut);
}
namespace Effects
{
    void Mat4SetEulerAngles34(float y, float p, float r, EMat4& dest);
}
namespace Effects
{
    static const int kRandTable2Size = 20;
    static const int kRandTable2Lag = 3;
    static const unsigned int kFloatMantissaMask = 0x7FFFFF;
    static const unsigned int kFloatOneBits = 0x3F800000;
    extern unsigned int gRandTable2[kRandTable2Size];
} // namespace Effects
namespace Effects
{
    extern unsigned int gPrecomputedRand32Table[PRECOMPUTED_TABLE_SIZE];
}
namespace Effects
{
    extern const EMat4* gpCurrentMatrix1Ptr;
}
namespace Effects
{
    extern int gRandIndexk2;
}
namespace Effects
{
    extern unsigned int gRand;
}
namespace Effects
{
    extern int gPrecomputedTableIndex;
}
namespace Effects
{
    extern const int kPreComputedTableSize;
}

#endif
