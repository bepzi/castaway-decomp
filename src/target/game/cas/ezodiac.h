#ifndef TARGET_GAME_CAS_EZODIAC_H
#define TARGET_GAME_CAS_EZODIAC_H

#include <stddef.h>

enum ZodiacSign
{
    kZodiacSignAries = 1,
    kZodiacSignTaurus = 2,
    kZodiacSignGemini = 3,
    kZodiacSignCancer = 4,
    kZodiacSignLeo = 5,
    kZodiacSignVirgo = 6,
    kZodiacSignLibra = 7,
    kZodiacSignScorpio = 8,
    kZodiacSignSagittarius = 9,
    kZodiacSignCapricorn = 10,
    kZodiacSignAquarius = 11,
    kZodiacSignPisces = 12
};

static const int kNumZodiacSigns = 12;
static const int kNumPersonalityTraits = 5;
static const int kMaxPersonalityValue = 10;

static const signed char zodiacPersonalityValues[kNumZodiacSigns][kNumPersonalityTraits] = {
    { 8, 3, 3, 5, 6 }, { 5, 4, 8, 5, 3 }, { 7, 3, 3, 4, 8 }, { 3, 6, 4, 6, 6 }, { 10, 3, 4, 4, 4 }, { 2, 5, 3, 9, 6 },
    { 8, 7, 6, 2, 2 }, { 5, 3, 3, 6, 8 }, { 3, 4, 7, 2, 9 }, { 4, 5, 8, 7, 1 }, { 4, 6, 7, 4, 4 },  { 3, 7, 3, 5, 7 },
};

signed short ComputeZodiacSign(const short* personData);
unsigned int ComputeZodiacSignFromSimDesc(const unsigned char* personality);
const unsigned short* GetZodiacName(short inZodiacSign);

#endif
