#ifndef COMMON_ENGINE_GRAPHICS_EGEVERT_H
#define COMMON_ENGINE_GRAPHICS_EGEVERT_H

#include "common/base/core/e_vec4.h"

struct EGEVert
{
#if defined(EA_PLATFORM_PS2)
    static const int kFullBrightness = 0x80;
#else
    static const int kFullBrightness = 0xFF;
#endif

    EVec4 vModel;
    int normal[4]; // normal[3] is the brightness of the lit color
    EVec4 tc;
    unsigned int color[4];
    unsigned int weights[4];
};

#endif
