#ifndef TARGET_GAME_SIMULATOR_UTILITY_SWIZZLE_H
#define TARGET_GAME_SIMULATOR_UTILITY_SWIZZLE_H

#include <EABase/eabase.h>

#if defined(EA_SYSTEM_BIG_ENDIAN)
static const bool kIsBigEndian = true;
#else
static const bool kIsBigEndian = false;
#endif

void Swizzle2(void* val);
void Swizzle4(void* val);

#endif
