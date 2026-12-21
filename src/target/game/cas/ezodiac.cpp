#include "common/base/core/e_locstring.h"
#include "target/game/cas/ezodiac.h"
#include "target/game/global.h"
#include "target/game/simulator/core/neighbor.h"

static int sLocalToPersonDataMap[kNumPersonalityTraits] = { Neighbor::kNeighborDataOutgoing,
                                                            Neighbor::kNeighborDataNice, Neighbor::kNeighborDataPlayful,
                                                            Neighbor::kNeighborDataNeat,
                                                            Neighbor::kNeighborDataActive };
static ELocString sLocalized[kNumZodiacSigns];
static bool sInited;

bool InitZodiac()
{
    if (!sInited)
    {
        sLocalized[0] = _globals.GetPDAString("zodiac_aries");
        sLocalized[1] = _globals.GetPDAString("zodiac_taurus");
        sLocalized[2] = _globals.GetPDAString("zodiac_gemini");
        sLocalized[3] = _globals.GetPDAString("zodiac_cancer");
        sLocalized[4] = _globals.GetPDAString("zodiac_leo");
        sLocalized[5] = _globals.GetPDAString("zodiac_virgo");
        sLocalized[6] = _globals.GetPDAString("zodiac_libra");
        sLocalized[7] = _globals.GetPDAString("zodiac_scorpio");
        sLocalized[8] = _globals.GetPDAString("zodiac_sagittarius");
        sLocalized[9] = _globals.GetPDAString("zodiac_capricorn");
        sLocalized[10] = _globals.GetPDAString("zodiac_aquarius");
        sLocalized[11] = _globals.GetPDAString("zodiac_pisces");
        sInited = true;
    }
    return sInited;
}

signed short ComputeZodiacSignAux(const float* location)
{
    int i;
    int best_sign = -1;
    float best_distance = 7736.0f;
    for (i = 1; i <= kNumZodiacSigns; i++)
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
    if (best_sign < 1 || best_sign > kNumZodiacSigns)
    {
        best_sign = 1;
    }
    return best_sign;
}

signed short ComputeZodiacSign(const short* personData)
{
    float location[kNumPersonalityTraits];
    for (int i = 0; i < kNumPersonalityTraits; i++)
    {
        location[i] = 0.01f * personData[sLocalToPersonDataMap[i]];
    }
    return ComputeZodiacSignAux(location);
}

unsigned int ComputeZodiacSignFromSimDesc(const unsigned char* personality)
{
    float location[kNumPersonalityTraits];
    for (int i = 0; i < kNumPersonalityTraits; i++)
    {
        location[i] = personality[i];
    }
    return ComputeZodiacSignAux(location);
}

const unsigned short* GetZodiacName(short inZodiacSign)
{
    if (!sInited)
    {
        InitZodiac();
    }
    if (inZodiacSign < 1)
    {
        inZodiacSign = 1;
    }
    else if (inZodiacSign > kNumZodiacSigns)
    {
        inZodiacSign = kNumZodiacSigns;
    }
    return sLocalized[inZodiacSign - 1];
}
