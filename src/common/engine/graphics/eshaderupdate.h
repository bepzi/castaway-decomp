#ifndef COMMON_ENGINE_GRAPHICS_ESHADERUPDATE_H
#define COMMON_ENGINE_GRAPHICS_ESHADERUPDATE_H

#include "common/base/core/e_vec2.h"

class EShader;

struct EShaderUpdate
{
    EShaderUpdate()
    {
        vScrollPos[0] = EVec2(0.0f, 0.0f);
        vScrollPos[1] = EVec2(0.0f, 0.0f);
        vScrollPos[2] = EVec2(0.0f, 0.0f);
    }

    EShader* pShader;
    EVec2 vScrollPos[3];
    EShaderUpdate* pLast;
    EShaderUpdate* pNext;
};

#endif
