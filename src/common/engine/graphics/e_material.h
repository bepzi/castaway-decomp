#ifndef COMMON_ENGINE_GRAPHICS_E_MATERIAL_H
#define COMMON_ENGINE_GRAPHICS_E_MATERIAL_H

#include "common/base/core/e_vec4.h"

struct EMaterial
{
    EMaterial() { vDiffuseColor = vAmbientColor = 1.0f; }

    EVec4 vDiffuseColor;
    EVec4 vAmbientColor;
};

#endif
