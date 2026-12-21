#ifndef COMMON_ENGINE_RESOURCE_HOUSEDATA_H
#define COMMON_ENGINE_RESOURCE_HOUSEDATA_H

#include "common/base/core/e_vector.h"
#include "common/base/core/e_locstring.h"

struct HouseGoal;

struct HouseData
{
    ELocString houseName;
    ELocString topLineHouseSelectName;
    ELocString bottomLineHouseSelectName;
    ELocString introText;
    ELocString outroText;
    ELocString dialogHouseName;
    unsigned int unused1;
    unsigned int unused2;
    VECTOR<HouseGoal> goals;
    unsigned int lotType;
    unsigned int grassShader;
};

#endif
