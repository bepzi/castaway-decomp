#include "common/engine/effects/effectsfunctions.h"
#include "common/engine/effects/effectsmath.h"

namespace Effects
{
    static inline unsigned int Rand32()
    {
        int k = gRandIndexk2 - 1;
        int j = k + kRandTable2Lag;
        if (k < 0)
        {
            k = kRandTable2Size - 1;
        }
        else if (j > kRandTable2Size - 1)
        {
            j -= kRandTable2Size;
        }

        gRandIndexk2 = k;
        return gRandTable2[k] += gRandTable2[j];
    }

    void PreComputeRand32Table()
    {
        for (int i = 0; i < PRECOMPUTED_TABLE_SIZE; i++)
        {
            gPrecomputedRand32Table[i] = Rand32();
        }
        gPrecomputedTableIndex = 0;
    }
} // namespace Effects

namespace Effects
{
    static const int kMinStdRandMultiplier = 16807;

    static inline int MinStdRand(int seed)
    {
        unsigned int lo = (seed & 0xFFFF) * kMinStdRandMultiplier;
        unsigned int hi = ((unsigned int)seed >> 16) * kMinStdRandMultiplier;
        hi = (hi >> 15) + ((hi << 16) & 0x7FFF0000);
        seed = lo;
        seed += hi;
        if (seed < 0)
        {
            seed += 0x80000001;
        }
        return seed;
    }

    void SetSeed2(int seed)
    {
        gRandIndexk2 = kRandTable2Size;
        for (int i = 0; i < kRandTable2Size; i++)
        {
            seed = MinStdRand(seed);
            gRandTable2[i] = seed;
        }
        gRand = seed;
    }
} // namespace Effects
