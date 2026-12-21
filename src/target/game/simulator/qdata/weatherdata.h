#ifndef TARGET_GAME_SIMULATOR_QDATA_WEATHERDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_WEATHERDATA_H
#include <string.h>

namespace Weather
{
    enum eDamageType
    {
        kDAMAGE_TYPE_BEGIN = 0,
        kDAMAGE_TYPE_NORMAL_BEGIN = 0,
        kDAMAGE_TYPE_CUTTING = 0,
        kDAMAGE_TYPE_CORROSION = 1,
        kDAMAGE_TYPE_TIME = 2,
        kDAMAGE_TYPE_NORMAL_END = 3,
        kDAMAGE_TYPE_SUN = 3,
        kDAMAGE_TYPE_END = 4,
        kNUM_DAMAGE_TYPES = 4,
        kNUM_DAMAGE_TYPES_NORMAL = 3
    };

    struct DamageEvent
    {
        DamageEvent() { memset(this, 0, sizeof(DamageEvent)); }

        signed short nAmount[kNUM_DAMAGE_TYPES];
    };
    struct Armor
    {
        Armor() { memset(nAmount, 0, sizeof(nAmount)); }

        signed short nAmount[kNUM_DAMAGE_TYPES];
    };
} // namespace Weather

#include "target/game/weather/weather_manager.h"

#endif
