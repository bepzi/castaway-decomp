#ifndef COMMON_ENGINE_GRAPHICS_EGEPARTICLELISTINFO_H
#define COMMON_ENGINE_GRAPHICS_EGEPARTICLELISTINFO_H

#include "common/base/core/e_vec4.h"

enum EGEParticleType
{
    kParticleType_Unknown0 = 0,
    kParticleType_Sprite = 1
};

struct EGEParticleListInfo
{
    float unknown0[4];
    float unknown1[4];
    float unknown2[2];
    float width;
    float height;
    EVec4 color0;
    EVec4 color1;
    EVec4 color2;
    EVec4 color3;
    float unknown7[4];
    float unknown8[4];
    float unknown9[4];
};

struct EGESpriteParticle
{
    float x;
    float y;
    float z;
    float unknownC;
    float rot;
    float unknown14;
    float unknown18;
    float unknown1C;
};

#endif
