#ifndef COMMON_ENGINE_GRAPHICS_EGEPARTICLELISTINFO_H
#define COMMON_ENGINE_GRAPHICS_EGEPARTICLELISTINFO_H

#include "common/base/core/e_vec4.h"

enum EGEParticleType
{
    kParticleType_Cell = 0,
    kParticleType_Sprite = 1,
    kParticleType_Ballistic = 2
};

struct EGEParticleListInfo
{
    float negClrRatio;
    float negClrRatio2;
    float negSclRatio;
    float pad0;
    float ooCR;
    float ooCR2MinusCR;
    float ooOneMinusCR2;
    float pad1;
    float ooSR;
    float ooOneMinusSR;
    float width;
    float height;
    EVec4 color0;
    EVec4 color1;
    EVec4 color2;
    EVec4 color3;
    float scale0;
    float scale1;
    float scale2;
    float pad2;
    EVec4 offset;
    EVec4 gravity;
};

struct EGESpriteParticle
{
    float x;
    float y;
    float z;
    float lifeRatio;
    float rot;
    float rot180;
    float pad0;
    float pad1;
};

#endif
