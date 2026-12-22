#ifndef COMMON_ENGINE_GRAPHICS_E_LIGHTS_H
#define COMMON_ENGINE_GRAPHICS_E_LIGHTS_H

#include "common/base/core/e_vec3.h"
#include "common/engine/graphics/e_pointlight.h"

struct EAmbLight
{
    EVec3 vColor;
    unsigned int pad;
};

struct EDirLight
{
    EVec3 vColor;
    EVec3 vDir;
};

struct ELights
{
    static const int kMaxDirLights = 4;
    static const int kMaxPointLights = 4;

    ELights() : numDir(0), numPoint(0) {}

    EAmbLight amb;
    EDirLight dir[kMaxDirLights];
    EPointLight point[kMaxPointLights];
    int numDir;
    int numPoint;
};

#endif
