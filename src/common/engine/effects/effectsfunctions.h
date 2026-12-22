#ifndef COMMON_ENGINE_EFFECTS_EFFECTSFUNCTIONS_H
#define COMMON_ENGINE_EFFECTS_EFFECTSFUNCTIONS_H

#include "common/engine/effects/effectsmath.h"

namespace Effects
{
    inline unsigned int Rand2()
    {
        gPrecomputedTableIndex &= kPreComputedTableSize - 1;
        return gPrecomputedRand32Table[gPrecomputedTableIndex++];
    }
} // namespace Effects
namespace Effects
{
    inline float Rand2f()
    {
        union
        {
            unsigned int i;
            float f;
        } r;
        r.i = (Rand2() & kFloatMantissaMask) | kFloatOneBits;
        return r.f - 1.0f;
    }
} // namespace Effects
namespace Effects
{
    void PreComputeRand32Table();
}
namespace Effects
{
    void SetSeed2(int seed);
}

#endif
