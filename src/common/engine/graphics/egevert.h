#ifndef COMMON_ENGINE_GRAPHICS_EGEVERT_H
#define COMMON_ENGINE_GRAPHICS_EGEVERT_H

#include "common/base/core/e_vec4.h"

struct EGEVert
{
    EVec4 vModel;
    int normal[4];
    EVec4 tc;
    unsigned int color[4];
    unsigned int weights[4];
};

#endif
