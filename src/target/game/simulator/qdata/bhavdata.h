#ifndef TARGET_GAME_SIMULATOR_QDATA_BHAVDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_BHAVDATA_H

#include "common/base/core/e_vector.h"

struct BehaviorConstantValue;

struct BehaviorConstantValue
{
    signed short value;
    char* name;
};

struct BehaviorConstants
{
    int CountValues() const { return values.size(); }

    int resID;
    VECTOR<BehaviorConstantValue> values;
    char* setName;
    bool isTunable;
};

#endif
