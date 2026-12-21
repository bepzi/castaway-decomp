#include "target/game/simulator/utility/srand.h"

static unsigned int srandSeed;

unsigned int GetSRandSeed() { return srandSeed; }

void SetSRandSeed(unsigned int p0) { srandSeed = p0; }

int GetNextRandomNumber()
{
    unsigned int lo = srandSeed & 0xFFFF;
    unsigned int hi = srandSeed >> 16;
    srandSeed = srandSeed * 0x41C64E6D + 0x3039;
    return (hi * 0x41C6 << 16) + hi * 0x4E6D + (((lo * 0x4E6D + 0x3039) >> 16) + lo * 0x41C6);
}

unsigned int RangedRandInt(unsigned int exclusiveMax) { return (unsigned int)rand() % exclusiveMax; }
