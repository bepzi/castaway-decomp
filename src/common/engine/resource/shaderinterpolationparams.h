#ifndef COMMON_ENGINE_RESOURCE_SHADERINTERPOLATIONPARAMS_H
#define COMMON_ENGINE_RESOURCE_SHADERINTERPOLATIONPARAMS_H

#include <stddef.h>
#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_material.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/manager/e_shaderman.h"

struct ShaderInterpolationParams
{
    void* operator new(size_t size) { return _shaderman.Alloc(size, 16); }
    void operator delete(void* p) { _shaderman.Free(p); }

    ShaderInterpolationParams(int count)
    {
        alphaTestThreshold.SetSize(count, 0);
        blendFix.SetSize(count, 0);
        mipMapShift.SetSize(count, 0);
        for (int i = 0; i < count; i++)
        {
            alphaTestThreshold[i] = 0.0f;
            mipMapShift[i] = 0.0f;
            blendFix[i] = 0;
        }
    }

    ShaderInterpolationParams(EShader* pShader)
    {
        alphaTestThreshold.SetSize(pShader->GetShaderDef()->nRenderPasses, 0);
        blendFix.SetSize(pShader->GetShaderDef()->nRenderPasses, 0);
        mipMapShift.SetSize(pShader->GetShaderDef()->nRenderPasses, 0);
        for (int i = 0; i < pShader->GetShaderDef()->nRenderPasses; i++)
        {
            alphaTestThreshold[i] = pShader->GetShaderDef()->rp[i].alphaTestThreshold;
            blendFix[i] = pShader->GetShaderDef()->rp[i].blendFix;
            mipMapShift[i] = pShader->GetShaderDef()->rp[i].mipmapShift;
        }

        mat.vAmbientColor = pShader->GetShaderDef()->mat.vAmbientColor;
        mat.vDiffuseColor = pShader->GetShaderDef()->mat.vDiffuseColor;
    }

    TArray<float, TArrayDefaultAllocator> alphaTestThreshold;
    TArray<float, TArrayDefaultAllocator> mipMapShift;
    TArray<unsigned char, TArrayDefaultAllocator> blendFix;
    EMaterial mat;
};

#endif
