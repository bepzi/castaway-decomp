#include "common/base/core/e_locstring.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/ezodiac.h"
#include "target/game/global.h"
#include "target/game/simulator/core/neighbor.h"

static int sLocalToPersonDataMap[kNumPersonalityTraits] = { Neighbor::kNeighborDataOutgoing,
                                                            Neighbor::kNeighborDataNice, Neighbor::kNeighborDataPlayful,
                                                            Neighbor::kNeighborDataNeat,
                                                            Neighbor::kNeighborDataActive };
static ELocString sLocalized[kNumZodiacSigns];
static bool sInited = false;

bool InitZodiac()
{
    if (!sInited)
    {
        sLocalized[kZodiacSignAries - 1] = _globals.GetPDAString("zodiac_aries");
        sLocalized[kZodiacSignTaurus - 1] = _globals.GetPDAString("zodiac_taurus");
        sLocalized[kZodiacSignGemini - 1] = _globals.GetPDAString("zodiac_gemini");
        sLocalized[kZodiacSignCancer - 1] = _globals.GetPDAString("zodiac_cancer");
        sLocalized[kZodiacSignLeo - 1] = _globals.GetPDAString("zodiac_leo");
        sLocalized[kZodiacSignVirgo - 1] = _globals.GetPDAString("zodiac_virgo");
        sLocalized[kZodiacSignLibra - 1] = _globals.GetPDAString("zodiac_libra");
        sLocalized[kZodiacSignScorpio - 1] = _globals.GetPDAString("zodiac_scorpio");
        sLocalized[kZodiacSignSagittarius - 1] = _globals.GetPDAString("zodiac_sagittarius");
        sLocalized[kZodiacSignCapricorn - 1] = _globals.GetPDAString("zodiac_capricorn");
        sLocalized[kZodiacSignAquarius - 1] = _globals.GetPDAString("zodiac_aquarius");
        sLocalized[kZodiacSignPisces - 1] = _globals.GetPDAString("zodiac_pisces");
        sInited = true;
    }

    return sInited;
}

signed short ComputeZodiacSignAux(const float* location)
{
    int i;
    int best_sign = -1;
    float best_distance = 7736.0f;
    for (i = kZodiacSignAries; i <= kNumZodiacSigns; i++)
    {
        float distance = 0.0f;
        for (int j = 0; j < kNumPersonalityTraits; j++)
        {
            float delta = location[j] - zodiacPersonalityValues[i - 1][j];
            distance += delta * delta;
        }

        if (distance < best_distance)
        {
            best_distance = distance;
            best_sign = i;
        }
    }

    if (best_sign < kZodiacSignAries || best_sign > kNumZodiacSigns)
    {
        best_sign = kZodiacSignAries;
    }

    return best_sign;
}

signed short ComputeZodiacSign(const short* personData)
{
    float location[kNumPersonalityTraits];
    for (int i = 0; i < kNumPersonalityTraits; i++)
    {
        location[i] = (1.0f / Neighbor::kPersonalityPointsPerLevel) * personData[sLocalToPersonDataMap[i]];
    }
    return ComputeZodiacSignAux(location);
}

unsigned int ComputeZodiacSignFromSimDesc(const unsigned char* personality)
{
    float location[kNumPersonalityTraits];
    location[kPersonalityOutgoing] = personality[kPersonalityOutgoing];
    location[kPersonalityNice] = personality[kPersonalityNice];
    location[kPersonalityPlayful] = personality[kPersonalityPlayful];
    location[kPersonalityNeat] = personality[kPersonalityNeat];
    location[kPersonalityActive] = personality[kPersonalityActive];
    return ComputeZodiacSignAux(location);
}

const unsigned short* GetZodiacName(short inZodiacSign)
{
    if (!sInited)
    {
        InitZodiac();
    }

    if (inZodiacSign < kZodiacSignAries)
    {
        inZodiacSign = kZodiacSignAries;
    }
    else if (inZodiacSign > kNumZodiacSigns)
    {
        inZodiacSign = kNumZodiacSigns;
    }

    return sLocalized[inZodiacSign - 1];
}
