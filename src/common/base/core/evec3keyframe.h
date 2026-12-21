#ifndef COMMON_BASE_CORE_EVEC3KEYFRAME_H
#define COMMON_BASE_CORE_EVEC3KEYFRAME_H

#include "common/base/core/e_vec3.h"

struct EVec3Keyframe
{
    EVec3 v;
    int time;
    float bias;
    bool c1continuous;
};

#endif
