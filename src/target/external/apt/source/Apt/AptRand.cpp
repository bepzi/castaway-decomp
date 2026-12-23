#include "target/external/apt/source/Apt/_Apt.h"
#include "target/external/apt/source/Apt/_Apt.inl"

static unsigned int* s_RandNext;
static unsigned int s_RandState[625];
static int s_RandLeft = -1;

#define MT_N 624
#define MT_M 397
#define MT_K 0x9908B0DFU
#define hiBit(u) ((u) & 0x80000000U)
#define loBit(u) ((u) & 0x00000001U)
#define loBits(u) ((u) & 0x7FFFFFFFU)
#define mixBits(u, v) (hiBit(u) | loBits(v))

void AptSeedRand(unsigned int seed);

static unsigned int _randReloadMersenneTwister()
{
    unsigned int* p0 = s_RandState;
    unsigned int* p2 = s_RandState + 2;
    unsigned int* pM = s_RandState + MT_M;
    unsigned int s0;
    unsigned int s1;
    int j;

    if (s_RandLeft < -1)
    {
        AptSeedRand(4357U);
    }

    s_RandLeft = MT_N - 1, s_RandNext = s_RandState + 1;
    for (s0 = s_RandState[0], s1 = s_RandState[1], j = MT_N - MT_M + 1; --j; s0 = s1, s1 = *p2++)
    {
        *p0++ = *pM++ ^ (mixBits(s0, s1) >> 1) ^ (loBit(s1) ? MT_K : 0U);
    }
    for (pM = s_RandState, j = MT_M; --j; s0 = s1, s1 = *p2++)
    {
        *p0++ = *pM++ ^ (mixBits(s0, s1) >> 1) ^ (loBit(s1) ? MT_K : 0U);
    }
    s1 = s_RandState[0], *p0 = *pM ^ (mixBits(s0, s1) >> 1) ^ (loBit(s1) ? MT_K : 0U);

    s1 ^= (s1 >> 11);
    s1 ^= (s1 << 7) & 0x9D2C5680U;
    s1 ^= (s1 << 15) & 0xEFC60000U;
    return s1 ^ (s1 >> 18);
}

unsigned int AptRand()
{
    if (--s_RandLeft < 0)
    {
        return _randReloadMersenneTwister();
    }

    unsigned int y = *s_RandNext++;
    y ^= (y >> 11);
    y ^= (y << 7) & 0x9D2C5680U;
    y ^= (y << 15) & 0xEFC60000U;
    return y ^ (y >> 18);
}

void AptSeedRand(unsigned int seed)
{
    unsigned int x = (seed | 1U) & 0xFFFFFFFFU;
    unsigned int* s = s_RandState;
    int j;
    for (s_RandLeft = 0, *s++ = x, j = MT_N; --j; *s++ = (x *= 69069U) & 0xFFFFFFFFU) {}
}
