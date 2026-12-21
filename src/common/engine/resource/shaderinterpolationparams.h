#ifndef COMMON_ENGINE_RESOURCE_SHADERINTERPOLATIONPARAMS_H
#define COMMON_ENGINE_RESOURCE_SHADERINTERPOLATIONPARAMS_H

#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_material.h"

class TArrayDefaultAllocator;
class EShader;
#include <stddef.h>

struct ShaderInterpolationParams
{
    void* operator new(size_t size);
    void operator delete(void* p);
    ShaderInterpolationParams(int count);
    ShaderInterpolationParams(EShader* pShader);

    TArray<float, TArrayDefaultAllocator> alphaTestThreshold;
    TArray<float, TArrayDefaultAllocator> mipMapShift;
    TArray<unsigned char, TArrayDefaultAllocator> blendFix;
    EMaterial mat;
};

#endif
