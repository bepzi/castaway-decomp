#ifndef TARGET_GAME_SIMULATOR_UTILITY_SRAND_H
#define TARGET_GAME_SIMULATOR_UTILITY_SRAND_H

int GetNextRandomNumber();

inline int SRand(unsigned int lim)
{
    if (lim == 0)
        return 0;
    return GetNextRandomNumber() % lim;
}

unsigned int GetSRandSeed();
void SetSRandSeed(unsigned int);
unsigned int RangedRandInt(unsigned int exclusiveMax);
inline int SRand256() { return GetNextRandomNumber() & 0xff; }

#endif
