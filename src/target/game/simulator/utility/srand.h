#ifndef TARGET_GAME_SIMULATOR_UTILITY_SRAND_H
#define TARGET_GAME_SIMULATOR_UTILITY_SRAND_H

int GetNextRandomNumber();

inline int SRand(unsigned int lim) { return lim == 0 ? 0 : GetNextRandomNumber() % lim; }

unsigned int GetSRandSeed();
void SetSRandSeed(unsigned int);
unsigned int RangedRandInt(unsigned int exclusiveMax);
inline int SRand256() { return GetNextRandomNumber() & 0xff; }

#endif
