#ifndef COMMON_ENGINE_GRAPHICS_E_SHADERDEF_H
#define COMMON_ENGINE_GRAPHICS_E_SHADERDEF_H

#include "common/engine/graphics/e_rc_enums.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_array.h"
#include "common/engine/graphics/e_material.h"

struct EShaderRenderPassDef;
class ETexture;
class TArrayDefaultAllocator;

struct EShaderRenderPassDef
{
#if defined(EA_PLATFORM_PS2)
    static const int kFullBlendFix = 0x7F;
#else
    static const int kFullBlendFix = 0xFF;
#endif

    void MakeDefault()
    {
        pTexture = NULL;
        ppTextureList = NULL;
        sequenceIdxList = NULL;

        rasterModes = E_RASTER_GOURAUD;
        passFlags = E_PASS_ZTEST | E_PASS_ZWRITE;
        blendSettings = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
        blendFix = kFullBlendFix;
        combine = E_COMBINE_MODULATE;
        textureGen = E_TEXGEN_UV0;
        projection = 0;

        textureCount = 0;
        framesPerTexture = 0;
        sequenceCount = 0;

        alphaTestThreshold = 0.5f;
        mipmapShift = 0.0f;
        vScrollSpeed = EVec2(0.0f);
        vUVScale = EVec2(0.0f);
        vUVOffset = EVec2(0.0f);
    }
    EShaderRenderPassDef()
    {
        MakeDefault();
        passFlags = E_PASS_ZTEST | E_PASS_ZWRITE;
    }

    bool IsAlphaPass() const
    {
        return (rasterModes & E_RASTER_ALPHABLEND) &&
               (E_BLEND_GET_A(blendSettings) == E_BLEND_DST || E_BLEND_GET_B(blendSettings) == E_BLEND_DST ||
                E_BLEND_GET_D(blendSettings) == E_BLEND_DST);
    }

    ETexture* pTexture;
    ETexture** ppTextureList;
    unsigned char* sequenceIdxList;
    unsigned short rasterModes;
    unsigned char passFlags;
    unsigned char blendSettings;
    float alphaTestThreshold;
    float mipmapShift;
    unsigned char blendFix;
    unsigned char combine;
    unsigned char textureGen;
    unsigned char projection;
    unsigned char textureCount;
    unsigned char framesPerTexture;
    unsigned short sequenceCount;
    EVec2 vScrollSpeed;
    EVec2 vUVScale;
    EVec2 vUVOffset;
};

static const int E_MAX_RENDER_PASSES = 2;

struct EShaderDef
{
    EShaderDef()
    {
        shaderFlags = 0;
        geometryModes = E_GEOMETRY_LIGHTING;
        nRenderPasses = 1;
        sortOffset = 0;
        rp.SetSize(1, 0);
    }

    bool IsAlphaShader() const { return rp[0].IsAlphaPass(); }

    unsigned char nRenderPasses;
    signed short sortOffset;
    unsigned int shaderFlags;
    unsigned int geometryModes;
    EMaterial mat;
    TArray<EShaderRenderPassDef, TArrayDefaultAllocator> rp;
};

#endif
