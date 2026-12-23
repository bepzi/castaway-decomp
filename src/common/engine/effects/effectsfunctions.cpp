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

    static const int kMinStdRandMultiplier = 16807;
    static const int kMinStdRandModulus = 0x7FFFFFFF;

    static inline unsigned int MinStdRand()
    {
        unsigned int lo = (gRand & 0xFFFF) * kMinStdRandMultiplier;
        unsigned int hi = (gRand >> 16) * kMinStdRandMultiplier;
        gRand = lo + ((hi & 0x7FFF) << 16) + (hi >> 15);
        if ((int)gRand < 0)
        {
            gRand -= kMinStdRandModulus;
        }
        return gRand;
    }

    void SetSeed2(int seed)
    {
        gRandIndexk2 = kRandTable2Size;
        gRand = seed;
        for (int i = 0; i < kRandTable2Size; i++)
        {
            gRandTable2[i] = MinStdRand();
        }
    }
} // namespace Effects
