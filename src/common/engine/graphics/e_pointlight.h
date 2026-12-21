#ifndef COMMON_ENGINE_GRAPHICS_E_POINTLIGHT_H
#define COMMON_ENGINE_GRAPHICS_E_POINTLIGHT_H

#include "common/base/core/e_vec3.h"

class EILight;

struct EPointLight
{
    EPointLight() : radius(0.0f), pLight(NULL) {}

    EVec3 vPos;
    float radius;
    EVec3 vColor;
    EILight* pLight;
};

#endif
