#ifndef COMMON_ENGINE_NGC_E_NGCRENDERERTEVIMPL_H
#define COMMON_ENGINE_NGC_E_NGCRENDERERTEVIMPL_H

#include <revolution/GX/GXTypes.h>
#include <revolution/GX.h>

class EMat4;
class ENgcRenderStateCache;
class ENgcTexture;
struct EShaderRenderPassDef;

class NGCRendererTevImpl
{
public:
    NGCRendererTevImpl(ENgcRenderStateCache& cache,
                       EShaderRenderPassDef* renderPassDefs,
                       ENgcTexture** pCurrentTextures,
                       EMat4* texturePtMatrix,
                       bool& hasReflection,
                       bool& shaderUses2ndUV,
                       bool& usesVertexIntensity)
        : renderStateCache(cache)
        , m_renderPassDefs(renderPassDefs)
        , m_pCurrentTextures(pCurrentTextures)
        , m_texturePtMatrix(texturePtMatrix)
        , m_hasReflection(hasReflection)
        , m_shaderUses2ndUV(shaderUses2ndUV)
        , m_usesVertexIntensity(usesVertexIntensity)
    {
    }
    void SetupTextureCoordinateGeneration(int passCount);
    void SetupTEVStageVertexIntensity(int& tevStageIdInt);
    void Setup2TEVStageTexture(int pass, int& tevStageIdInt, int texcoord, int& texmap, _GXTevRegID outputRegister);
    void SetTevStage(_GXTevStageID stage,
                     _GXTexCoordID coord,
                     _GXTexMapID map,
                     _GXChannelID color,
                     _GXTevColorArg colorA,
                     _GXTevColorArg colorB,
                     _GXTevColorArg colorC,
                     _GXTevColorArg colorD,
                     _GXTevAlphaArg alphaA,
                     _GXTevAlphaArg alphaB,
                     _GXTevAlphaArg alphaC,
                     _GXTevAlphaArg alphaD,
                     _GXTevRegID outputRegister,
                     _GXTevSwapSel texSwap);
    void SetupFinalBlendMode(int blendSettings, int& tevStageId, int passCount, float fixedAlpha, int);
    void UpdateTEVStages(int passCount, float fixedAlpha, unsigned int overrideColor, bool useShadowTexture);
    void UpdateTEVStagesSimple(int nPasses, int iPass, float fixedAlpha, bool useShadowTexture);
    void SetupModulateStage(_GXTevStageID stage, int coord, int map)
    {
        renderStateCache.SetTevOrder(stage, (_GXTexCoordID)coord, (_GXTexMapID)map, GX_COLOR0A0);
        renderStateCache.SetTevColorIn(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_TEXC, GX_CC_ZERO);
        renderStateCache.SetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_APREV, GX_CA_TEXA, GX_CA_ZERO);
        renderStateCache.SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
    void SetupTextureStage(const EShaderRenderPassDef& def, _GXTevStageID stage, int coord, int& map);
    void SetupReplaceStage(_GXTevStageID stage, int coord, int map)
    {
        renderStateCache.SetTevOrder(stage, (_GXTexCoordID)coord, (_GXTexMapID)map, GX_COLOR_NULL);
        renderStateCache.SetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
        renderStateCache.SetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
        renderStateCache.SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
    void SetupKonstModulateStage(_GXTevStageID stage)
    {
        renderStateCache.SetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        renderStateCache.SetTevColorIn(stage, GX_CC_ZERO, GX_CC_KONST, GX_CC_CPREV, GX_CC_ZERO);
        renderStateCache.SetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_KONST, GX_CA_APREV, GX_CA_ZERO);
        renderStateCache.SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
    void SetupColorStage(_GXTevStageID stage)
    {
        renderStateCache.SetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        renderStateCache.SetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
        renderStateCache.SetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        renderStateCache.SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }
    void SetupPremultiplyAlphaStage(_GXTevStageID stage)
    {
        renderStateCache.SetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
        renderStateCache.SetTevColorIn(stage, GX_CC_ZERO, GX_CC_CPREV, GX_CC_APREV, GX_CC_ZERO);
        renderStateCache.SetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
        renderStateCache.SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
    }

private:
    ENgcRenderStateCache& renderStateCache;
    EShaderRenderPassDef* m_renderPassDefs;
    ENgcTexture** m_pCurrentTextures;
    EMat4* m_texturePtMatrix;
    bool& m_hasReflection;
    bool& m_shaderUses2ndUV;
    bool& m_usesVertexIntensity;
};

#endif
