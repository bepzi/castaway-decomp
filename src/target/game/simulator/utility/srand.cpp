#include "target/game/simulator/utility/srand.h"
#include <stdlib.h>

static unsigned int srandSeed;

unsigned int GetSRandSeed() { return srandSeed; }

void SetSRandSeed(unsigned int seed) { srandSeed = seed; }

static const unsigned int kRandMultiplier = 0x41C64E6D;
static const unsigned int kRandMultiplierHigh = kRandMultiplier >> 16;
static const unsigned int kRandMultiplierLow = kRandMultiplier & 0xFFFF;
static const unsigned int kRandIncrement = 12345;

int GetNextRandomNumber()
{
    unsigned int lo = srandSeed & 0xFFFF;
    unsigned int hi = srandSeed >> 16;
    srandSeed = srandSeed * kRandMultiplier + kRandIncrement;
    return ((lo * kRandMultiplierLow + kRandIncrement) >> 16) + lo * kRandMultiplierHigh + hi * kRandMultiplierLow +
           (hi * kRandMultiplierHigh << 16);
}

unsigned int RangedRandInt(unsigned int exclusiveMax) { return (unsigned int)rand() % exclusiveMax; }
