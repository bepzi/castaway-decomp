#include "target/game/simulator/utility/srand.h"

static unsigned int srandSeed;

unsigned int GetSRandSeed() { return srandSeed; }

void SetSRandSeed(unsigned int p0) { srandSeed = p0; }

static const unsigned int kRandMultiplier = 0x41C64E6D;
static const unsigned int kRandMultiplierHigh = kRandMultiplier >> 16;
static const unsigned int kRandMultiplierLow = kRandMultiplier & 0xFFFF;
static const unsigned int kRandIncrement = 12345;

int GetNextRandomNumber()
{
    unsigned int lo = srandSeed & 0xFFFF;
    unsigned int hi = srandSeed >> 16;
    srandSeed = srandSeed * kRandMultiplier + kRandIncrement;
    return (hi * kRandMultiplierHigh << 16) + hi * kRandMultiplierLow +
           (((lo * kRandMultiplierLow + kRandIncrement) >> 16) + lo * kRandMultiplierHigh);
}

unsigned int RangedRandInt(unsigned int exclusiveMax) { return (unsigned int)rand() % exclusiveMax; }
