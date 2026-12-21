#ifndef TARGET_GAME_SIMULATOR_OBJECTDATA_FLOATCONSTANTITEM_H
#define TARGET_GAME_SIMULATOR_OBJECTDATA_FLOATCONSTANTITEM_H

#include "common/base/core/e_vector.h"

struct FloatConstantItem
{
    float fValue;
    const char* fName;
};

struct FloatConstantsData : public VECTOR<FloatConstantItem>
{ int resID; };

#endif
