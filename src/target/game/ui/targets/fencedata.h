#ifndef TARGET_GAME_UI_TARGETS_FENCEDATA_H
#define TARGET_GAME_UI_TARGETS_FENCEDATA_H

#include "target/game/simulator/core/wallstyles_enums.h"
#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vector.h"

struct FenceData
{
    unsigned int shaderID;
    unsigned int cost;
    ELocString name;
    WallStyle type;
    signed short cultureFlags;
};

struct FenceSet : public VECTOR<FenceData*>
{
};

#endif
