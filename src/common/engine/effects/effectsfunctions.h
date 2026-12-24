#ifndef COMMON_ENGINE_EFFECTS_EFFECTSFUNCTIONS_H
#define COMMON_ENGINE_EFFECTS_EFFECTSFUNCTIONS_H

#include "common/engine/effects/effectsmath.h"

class EVec2;

namespace Effects
{
    inline unsigned int Rand2()
    {
        gPrecomputedTableIndex &= kPreComputedTableSize - 1;
        return gPrecomputedRand32Table[gPrecomputedTableIndex++];
    }

    inline float Rand2f()
    {
        float f;
        unsigned int bits = Rand2();
        RANDOM_BITS_TO_FLOAT(f, bits);
        return f;
    }

    void PreComputeRand32Table();
    void SetSeed2(int seed);
    void Rand2UnitCircle(EVec2& dest);
    void Mat4SetRandomYaw34(EMat4& dest);
} // namespace Effects

#endif
