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

#define POINT_LIGHTS_TO_DIRECTIONAL(lights, vTarget)                                 \
    {                                                                                \
        int nDir = (lights).numDir;                                                  \
        for (int i = 0; i < (lights).numPoint && nDir < ELights::kMaxDirLights; i++) \
        {                                                                            \
            EVec3 vDir = (vTarget) - (lights).point[i].vPos;                         \
            float distance = vDir.Mag();                                             \
            float invDistance = distance > 0.000001f ? 1.0f / distance : 1000000.0f; \
            vDir *= invDistance;                                                     \
                                                                                     \
            float falloff = (lights).point[i].radius * invDistance;                  \
            if (falloff > 1.0f)                                                      \
            {                                                                        \
                falloff = 1.0f;                                                      \
            }                                                                        \
            falloff *= falloff;                                                      \
                                                                                     \
            (lights).dir[nDir].vDir = vDir;                                          \
            (lights).dir[nDir++].vColor = (lights).point[i].vColor * falloff;        \
        }                                                                            \
                                                                                     \
        (lights).numDir = nDir;                                                      \
        (lights).numPoint = 0;                                                       \
    }

#endif
