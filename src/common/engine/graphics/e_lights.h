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
    ELights() : numDir(0), numPoint(0) {}

    EAmbLight amb;
    EDirLight dir[4];
    EPointLight point[4];
    int numDir;
    int numPoint;
};

#endif
