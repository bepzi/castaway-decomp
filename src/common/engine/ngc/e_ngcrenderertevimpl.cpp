#include "common/engine/ngc/e_ngcrenderertevimpl.h"
#include "target/game/global.h"

unsigned int ENgcRSTevFlagMap[GX_MAX_TEVSTAGE] = {
    1 << 0, 1 << 1, 1 << 2,  1 << 3,  1 << 4,  1 << 5,  1 << 6,  1 << 7,
    1 << 8, 1 << 9, 1 << 10, 1 << 11, 1 << 12, 1 << 13, 1 << 14, 1 << 15
};
unsigned int ENgcRSLightFlagMap[E_NGCRS_NUM_COLOR_CHANNELS] = { 1 << 8, 1 << 9, 1 << 10, 1 << 11 };

static const int kBlendOpaque = 0;
static const int kBlendAdditive = 0x100;

static inline void CopyTexturePtMatrix(const EMat4& m, float (*dst)[4])
{
    dst[0][0] = m.d[0][0];
    dst[0][1] = m.d[1][0];
    dst[0][2] = m.d[2][0];
    dst[0][3] = m.d[3][0];
    dst[1][0] = m.d[0][1];
    dst[1][1] = m.d[1][1];
    dst[1][2] = m.d[2][1];
    dst[1][3] = m.d[3][1];
    dst[2][0] = m.d[0][2];
    dst[2][1] = m.d[1][2];
    dst[2][2] = m.d[2][2];
    dst[2][3] = m.d[3][2];
}

void NGCRendererTevImpl::SetupTextureCoordinateGeneration(int passCount)
{
    renderStateCache.texGens = 0;
    for (int pass = 0; pass < passCount; pass++)
    {
        if (m_renderPassDefs[pass].textureGen == E_TEXGEN_POSITION)
        {
            renderStateCache.geometryModes |= E_GEOMETRY_TEXTUREMATRIX0 << pass;
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src = GX_TG_POS;
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_TRUE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTTEXMTX0 + pass * 3;
            CopyTexturePtMatrix(m_texturePtMatrix[pass], renderStateCache.texturePtMatrix[pass]);
            renderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEXTUREPTMATRIX;
        }
        else if (m_renderPassDefs[pass].textureGen == E_TEXGEN_UV0_TRANSFORMED)
        {
            renderStateCache.geometryModes |= E_GEOMETRY_TEXTUREMATRIX0 << pass;
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src = GX_TG_TEX0;
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_FALSE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTTEXMTX0 + pass * 3;
            renderStateCache.texGen[renderStateCache.texGens].sideProjection = 0;
            CopyTexturePtMatrix(m_texturePtMatrix[pass], renderStateCache.texturePtMatrix[pass]);
            renderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEXTUREPTMATRIX;
        }
        else if (m_renderPassDefs[pass].textureGen == E_TEXGEN_UV1_TRANSFORMED)
        {
            renderStateCache.geometryModes |= E_GEOMETRY_TEXTUREMATRIX0 << pass;
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src = GX_TG_TEX1;
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_FALSE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTTEXMTX0 + pass * 3;
            renderStateCache.texGen[renderStateCache.texGens].sideProjection = 0;
            CopyTexturePtMatrix(m_texturePtMatrix[pass], renderStateCache.texturePtMatrix[pass]);
            renderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEXTUREPTMATRIX;
            m_shaderUses2ndUV = true;
        }
        else if (m_renderPassDefs[pass].textureGen == E_TEXGEN_REFLECTION)
        {
            m_hasReflection = false;
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src = GX_TG_TEX0;
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_FALSE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTIDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].sideProjection = 0;
        }
        else if (m_renderPassDefs[pass].textureGen == E_TEXGEN_UV0)
        {
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src = GX_TG_TEX0;
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_FALSE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTIDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].sideProjection = 0;
        }
        else if (m_renderPassDefs[pass].textureGen == E_TEXGEN_UV1)
        {
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src = GX_TG_TEX1;
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_FALSE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTIDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].sideProjection = 0;
            m_shaderUses2ndUV = true;
        }
        else
        {
            renderStateCache.texGen[renderStateCache.texGens].dst = (_GXTexCoordID)renderStateCache.texGens;
            renderStateCache.texGen[renderStateCache.texGens].func = GX_TG_MTX2x4;
            renderStateCache.texGen[renderStateCache.texGens].src =
                (_GXTexGenSrc)(GX_TG_TEX0 + renderStateCache.texGens);
            renderStateCache.texGen[renderStateCache.texGens].mtx = GX_IDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].normalize = GX_FALSE;
            renderStateCache.texGen[renderStateCache.texGens].postmtx = GX_PTIDENTITY;
            renderStateCache.texGen[renderStateCache.texGens].sideProjection = 0;
        }

        renderStateCache.texGens++;
    }
}

void NGCRendererTevImpl::SetupTEVStageVertexIntensity(int& tevStageIdInt)
{
    _GXTevStageID tevStageId = (_GXTevStageID)tevStageIdInt;
    renderStateCache.SetTevOrder(tevStageId, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);

    if (_globals.Cheats.m_UseWiiVertexIntensity && m_usesVertexIntensity &&
        (renderStateCache.GetGeometryModes() & E_GEOMETRY_LIGHTING))
    {
        GXSetTevKAlphaSel(tevStageId, GX_TEV_KASEL_8_8);
        renderStateCache.SetTevColorIn(tevStageId, GX_CC_ZERO, GX_CC_RASC, GX_CC_RASA, GX_CC_ZERO);
        renderStateCache.SetTevAlphaIn(tevStageId, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_KONST);
        renderStateCache.SetTevColorOp(tevStageId, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(tevStageId, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }
    else
    {
        renderStateCache.SetTevColorIn(tevStageId, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        renderStateCache.SetTevAlphaIn(tevStageId, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        renderStateCache.SetTevColorOp(tevStageId, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        renderStateCache.SetTevAlphaOp(tevStageId, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }

    tevStageIdInt++;
}

inline void NGCRendererTevImpl::SetTevStage(_GXTevStageID stage,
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
                                            _GXTevSwapSel texSwap)
{
    renderStateCache.SetTevOrder(stage, coord, map, color);
    renderStateCache.SetTevColorIn(stage, colorA, colorB, colorC, colorD);
    renderStateCache.SetTevAlphaIn(stage, alphaA, alphaB, alphaC, alphaD);
    renderStateCache.SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, outputRegister);
    renderStateCache.SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, outputRegister);
    renderStateCache.SetTevSwapMode(stage, GX_TEV_SWAP0, texSwap);
}

void NGCRendererTevImpl::Setup2TEVStageTexture(int pass,
                                               int& tevStageIdInt,
                                               int texcoord,
                                               int& texmap,
                                               _GXTevRegID outputRegister)
{
    _GXTevStageID tevStageId = (_GXTevStageID)tevStageIdInt;
    GXColor kColor1 = { 0xFF, 0xFF, 0x00, 0x00 };
    GXSetTevKColor(GX_KCOLOR1, kColor1);
    GXSetTevKColorSel(tevStageId, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(tevStageId, GX_TEV_KASEL_K1_A);
    SetTevStage(tevStageId, (_GXTexCoordID)texcoord, (_GXTexMapID)texmap, GX_COLOR_NULL, GX_CC_ZERO, GX_CC_TEXC,
                GX_CC_KONST, GX_CC_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_TEVREG2, GX_TEV_SWAP1);
    tevStageId = (_GXTevStageID)++tevStageIdInt;
    texmap++;

    GXColor kColor2 = { 0x00, 0x00, 0xFF, 0xFF };
    GXSetTevKColor(GX_KCOLOR2, kColor2);
    GXSetTevKColorSel(tevStageId, GX_TEV_KCSEL_K2);
    GXSetTevKAlphaSel(tevStageId, GX_TEV_KASEL_K2_A);
    SetTevStage(tevStageId, (_GXTexCoordID)texcoord, (_GXTexMapID)texmap, GX_COLOR_NULL, GX_CC_ZERO, GX_CC_TEXC,
                GX_CC_KONST, GX_CC_C2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_TEVREG2, GX_TEV_SWAP2);
    tevStageId = (_GXTevStageID)++tevStageIdInt;
    texmap++;

    if (m_renderPassDefs[pass].combine == E_COMBINE_MODULATE)
    {
        SetTevStage(tevStageId, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0, GX_CC_ZERO, GX_CC_CPREV, GX_CC_C2,
                    GX_CC_ZERO, GX_CA_ZERO, GX_CA_APREV, GX_CA_A2, GX_CA_ZERO, outputRegister, GX_TEV_SWAP0);
    }
    else
    {
        SetTevStage(tevStageId, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO,
                    GX_CC_C2, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A2, outputRegister, GX_TEV_SWAP0);
    }

    tevStageIdInt++;
}

static inline void SetOverrideKColor(unsigned int rgb, unsigned char alpha)
{
    GXColor color;
    color.r = rgb >> 16;
    color.g = rgb >> 8;
    color.b = rgb;
    color.a = alpha;
    GXSetTevKColor(GX_KCOLOR3, color);
}

static inline void SetBlendFixKColor(unsigned char k0, unsigned char k1)
{
    GXColor color = { 0, 0, k1, k0 };
    GXSetTevKColor(GX_KCOLOR0, color);
}

void NGCRendererTevImpl::SetupFinalBlendMode(int blendSettings, int& tevStageId, int passCount, float fixedAlpha, int)
{
    bool firstPassSrcAlphaAsTevStage = false;
    switch (blendSettings)
    {
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_SRC):
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_SRC):
        case kBlendOpaque:
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
            break;

        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST):
            if (passCount > 1 && fixedAlpha == 1.0f)
            {
                firstPassSrcAlphaAsTevStage = true;
                renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            }
            else
            {
                renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            }
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;

        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_DST, E_BLEND_DST):
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_DSTALPHA, GX_BL_INVDSTALPHA, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;

        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_FIX, E_BLEND_DST):
        {
            unsigned char k0 = m_renderPassDefs[0].blendFix;
            unsigned char k1 = m_renderPassDefs[1].blendFix;
            SetBlendFixKColor(k0, k1);
            GXSetTevKAlphaSel((_GXTevStageID)(tevStageId - 1), GX_TEV_KASEL_K0_A);
            renderStateCache.SetTevAlphaIn((_GXTevStageID)(tevStageId - 1), GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                                           GX_CA_KONST);
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;
        }

        case kBlendAdditive:
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;

        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_DST):
            if (passCount > 1 && fixedAlpha == 1.0f)
            {
                firstPassSrcAlphaAsTevStage = true;
                renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
            }
            else
            {
                renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
            }
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;

        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_DSTALPHA, GX_BL_ONE, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;

        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
        {
            unsigned char k0 = m_renderPassDefs[0].blendFix;
            unsigned char k1 = m_renderPassDefs[1].blendFix;
            SetBlendFixKColor(k0, k1);
            GXSetTevKAlphaSel((_GXTevStageID)(tevStageId - 1), GX_TEV_KASEL_K0_A);
            renderStateCache.SetTevAlphaIn((_GXTevStageID)(tevStageId - 1), GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                                           GX_CA_KONST);
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;
        }

        case E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_SRC, E_BLENDALPHA_SRC, E_BLEND_SRC):
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_INVSRCALPHA, GX_BL_SRCALPHA, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_DST):
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_ONE, GX_LO_CLEAR);
            break;

        case E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST):
            if (passCount > 1 && fixedAlpha == 1.0f)
            {
                renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            }
            else
            {
                renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
                renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            }
            break;

        case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_SRC, E_BLENDALPHA_FIX, E_BLEND_DST):
        {
            unsigned char k0 = m_renderPassDefs[0].blendFix;
            unsigned char k1 = m_renderPassDefs[1].blendFix;
            SetBlendFixKColor(k0, k1);
            GXSetTevKAlphaSel((_GXTevStageID)(tevStageId - 1), GX_TEV_KASEL_K0_A);
            renderStateCache.SetTevAlphaIn((_GXTevStageID)(tevStageId - 1), GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO,
                                           GX_CA_KONST);
            renderStateCache.SetTevAlphaOp((_GXTevStageID)(tevStageId - 1), GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, 1,
                                           GX_TEVPREV);
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_ONE, GX_LO_CLEAR);
            renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
            break;
        }

        case E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
        default:
            renderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_ONE, GX_LO_CLEAR);
            break;
    }

    if (passCount > 1 && firstPassSrcAlphaAsTevStage)
    {
        SetupPremultiplyAlphaStage((_GXTevStageID)tevStageId);
        tevStageId++;
    }
}

inline void NGCRendererTevImpl::SetupTextureStage(const EShaderRenderPassDef& def,
                                                  _GXTevStageID stage,
                                                  int coord,
                                                  int& map)
{
    if (def.combine == E_COMBINE_MODULATE)
    {
        SetupModulateStage(stage, coord, map);
    }
    else
    {
        SetupReplaceStage(stage, coord, map);
    }
}

void NGCRendererTevImpl::UpdateTEVStages(int passCount,
                                         float fixedAlpha,
                                         unsigned int overrideColor,
                                         bool useShadowTexture)
{
    int tevStageIdInt = 0;
    int texMap = 0;
    int texCoord = 0;
    ENgcTexture* tex0 = m_pCurrentTextures[0];
    ENgcTexture* tex1 = m_pCurrentTextures[1];

    SetupTEVStageVertexIntensity(tevStageIdInt);
    unsigned char inShadowGeometryMode = (renderStateCache.GetGeometryModes() & E_GEOMETRY_SHADOW) != 0;

    if (useShadowTexture)
    {
        passCount = 1;
        SetupReplaceStage((_GXTevStageID)tevStageIdInt, 0, texMap);
        texCoord = 1;
        tevStageIdInt++;
        texMap++;
    }
    else if (tex0 && !inShadowGeometryMode)
    {
        if (tex0->GetTEVStageCount() == 1)
        {
            SetupTextureStage(m_renderPassDefs[0], (_GXTevStageID)tevStageIdInt, 0, texMap);
            tevStageIdInt++;
            texMap++;
        }
        else
        {
            Setup2TEVStageTexture(0, tevStageIdInt, 0, texMap, GX_TEVPREV);
        }
        texCoord = 1;
    }
    else
    {
        SetupColorStage((_GXTevStageID)tevStageIdInt);
        tevStageIdInt++;
    }

    int firstPassBlendMode = m_renderPassDefs[0].blendSettings;
    int secondPassBlendMode = m_renderPassDefs[1].blendSettings;
    if (!inShadowGeometryMode)
    {
        if (!(renderStateCache.rasterModes & E_RASTER_ALPHABLEND))
        {
            firstPassBlendMode = kBlendOpaque;
        }
        else if (passCount > 1)
        {
            bool updateFirstPassMode = true;
            switch (firstPassBlendMode)
            {
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST):
                case E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
                    updateFirstPassMode = false;
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_DST):
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
                    if (_globals.Cheats.m_UseNewShaderSystem)
                    {
                        break;
                    }

                    switch (secondPassBlendMode)
                    {
                        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
                        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
                            if (updateFirstPassMode)
                            {
                                firstPassBlendMode = kBlendAdditive;
                            }
                            renderStateCache.SetTevColorIn((_GXTevStageID)(tevStageIdInt - 1), GX_CC_ZERO, GX_CC_ZERO,
                                                           GX_CC_ZERO, GX_CC_ZERO);
                            break;

                        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_DST, E_BLEND_DST):
                            if (updateFirstPassMode)
                            {
                                firstPassBlendMode =
                                    E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
                            }
                            renderStateCache.SetTevColorIn((_GXTevStageID)(tevStageIdInt - 1), GX_CC_ZERO, GX_CC_ZERO,
                                                           GX_CC_ZERO, GX_CC_ZERO);
                            break;
                    }
                    break;
            }
        }
    }

    if (!inShadowGeometryMode && fixedAlpha < 1.0f)
    {
        switch (firstPassBlendMode)
        {
            case kBlendOpaque:
            case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_SRC):
            case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_SRC):
            case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
                firstPassBlendMode = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
                renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
                break;
        }
    }

    if (passCount > 1 && !inShadowGeometryMode)
    {
        if (_globals.Cheats.m_UseNewShaderSystem)
        {
            for (int passIndex = 1; passIndex < passCount; passIndex++)
            {
                renderStateCache.SetTevOutRegs((_GXTevStageID)(tevStageIdInt - 1), GX_TEVREG1, GX_TEVREG1);
                if (m_pCurrentTextures[passIndex])
                {
                    if (tex1->GetTEVStageCount() == 1)
                    {
                        SetupTextureStage(m_renderPassDefs[passIndex], (_GXTevStageID)tevStageIdInt, texCoord, texMap);
                        tevStageIdInt++;
                        texMap++;
                    }
                    else
                    {
                        Setup2TEVStageTexture(passIndex, tevStageIdInt, texCoord, texMap, GX_TEVPREV);
                    }
                }
                else
                {
                    SetupColorStage((_GXTevStageID)tevStageIdInt);
                    tevStageIdInt++;
                }
            }
        }
        else
        {
            renderStateCache.SetTevOutRegs((_GXTevStageID)(tevStageIdInt - 1), GX_TEVREG1, GX_TEVREG1);
            if (m_pCurrentTextures[1])
            {
                if (tex1->GetTEVStageCount() == 1)
                {
                    SetupTextureStage(m_renderPassDefs[1], (_GXTevStageID)tevStageIdInt, texCoord, texMap);
                    tevStageIdInt++;
                    texMap++;
                }
                else
                {
                    Setup2TEVStageTexture(1, tevStageIdInt, texCoord, texMap, GX_TEVPREV);
                }
            }
            else
            {
                SetupColorStage((_GXTevStageID)tevStageIdInt);
                tevStageIdInt++;
            }

            renderStateCache.SetTevOrder((_GXTevStageID)tevStageIdInt, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
            renderStateCache.SetTevSwapMode((_GXTevStageID)tevStageIdInt, GX_TEV_SWAP0, GX_TEV_SWAP0);
            renderStateCache.SetTevColorOp((_GXTevStageID)tevStageIdInt, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1,
                                           GX_TEVPREV);
            renderStateCache.SetTevAlphaOp((_GXTevStageID)tevStageIdInt, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1,
                                           GX_TEVPREV);
            renderStateCache.SetTevAlphaIn((_GXTevStageID)tevStageIdInt, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A1);

            if (!(m_renderPassDefs[1].rasterModes & E_RASTER_ALPHABLEND))
            {
                secondPassBlendMode = kBlendOpaque;
            }
            switch (secondPassBlendMode)
            {
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_SRC):
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_SRC):
                case kBlendOpaque:
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_ZERO, GX_CC_ONE, GX_CC_CPREV,
                                                   GX_CC_ZERO);
                    break;
                case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST):
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_C1, GX_CC_CPREV, GX_CC_APREV,
                                                   GX_CC_ZERO);
                    break;
                case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_DST, E_BLEND_DST):
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_C1, GX_CC_CPREV, GX_CC_A1,
                                                   GX_CC_ZERO);
                    break;

                case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_FIX, E_BLEND_DST):
                {
                    unsigned char k0 = m_renderPassDefs[0].blendFix;
                    unsigned char k1 = m_renderPassDefs[1].blendFix;
                    SetBlendFixKColor(k0, k1);
                    GXSetTevKColorSel((_GXTevStageID)tevStageIdInt, GX_TEV_KCSEL_K0_B);
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_C1, GX_CC_CPREV, GX_CC_KONST,
                                                   GX_CC_ZERO);
                    break;
                }

                case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_DST):
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_ZERO, GX_CC_CPREV, GX_CC_APREV,
                                                   GX_CC_C1);
                    break;
                case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_ZERO, GX_CC_CPREV, GX_CC_A1,
                                                   GX_CC_C1);
                    break;

                case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
                {
                    unsigned char k0 = m_renderPassDefs[0].blendFix;
                    unsigned char k1 = m_renderPassDefs[1].blendFix;
                    SetBlendFixKColor(k0, k1);
                    GXSetTevKColorSel((_GXTevStageID)tevStageIdInt, GX_TEV_KCSEL_K0_B);
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST,
                                                   GX_CC_C1);
                    break;
                }

                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_SRC, E_BLENDALPHA_FIX, E_BLEND_DST):
                {
                    unsigned char k0 = m_renderPassDefs[0].blendFix;
                    unsigned char k1 = m_renderPassDefs[1].blendFix;
                    SetBlendFixKColor(k0, k1);
                    GXSetTevKColorSel((_GXTevStageID)tevStageIdInt, GX_TEV_KCSEL_K0_B);
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_ZERO, GX_CC_CPREV, GX_CC_KONST,
                                                   GX_CC_C1);
                    renderStateCache.SetTevColorOp((_GXTevStageID)tevStageIdInt, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1,
                                                   1, GX_TEVPREV);
                    break;
                }

                case E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_SRC, E_BLENDALPHA_FIX, E_BLEND_SRC):
                {
                    unsigned char k0 = m_renderPassDefs[0].blendFix;
                    unsigned char k1 = m_renderPassDefs[1].blendFix;
                    SetBlendFixKColor(k0, k1);
                    GXSetTevKColorSel((_GXTevStageID)tevStageIdInt, GX_TEV_KCSEL_K0_B);
                    renderStateCache.SetTevColorIn((_GXTevStageID)tevStageIdInt, GX_CC_CPREV, GX_CC_C1, GX_CC_KONST,
                                                   GX_CC_ZERO);
                    break;
                }
            }

            tevStageIdInt++;
        }
    }

    if (fixedAlpha < 1.0f || overrideColor != kNoOverrideColor)
    {
        unsigned char k = 255.0f * fixedAlpha;
        SetOverrideKColor(overrideColor, k);
        GXSetTevKColorSel((_GXTevStageID)tevStageIdInt, GX_TEV_KCSEL_K3);
        GXSetTevKAlphaSel((_GXTevStageID)tevStageIdInt, GX_TEV_KASEL_K3_A);
        SetupKonstModulateStage((_GXTevStageID)tevStageIdInt);
        tevStageIdInt++;
    }

    renderStateCache.SetNumTevStages(tevStageIdInt);
    m_hasReflection = false;
    m_shaderUses2ndUV = false;

    if (!inShadowGeometryMode)
    {
        if (useShadowTexture)
        {
            renderStateCache.SetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
            renderStateCache.texGens = 1;
            m_hasReflection = false;
            renderStateCache.texGen[0].dst = GX_TEXCOORD0;
            renderStateCache.texGen[0].func = GX_TG_MTX3x4;
            renderStateCache.texGen[0].src = GX_TG_POS;
            renderStateCache.texGen[0].mtx = GX_TEXMTX0;
            renderStateCache.texGen[0].normalize = GX_TRUE;
            renderStateCache.texGen[0].postmtx = GX_PTIDENTITY;
            renderStateCache.texGen[0].sideProjection = 0;
        }
        else
        {
            SetupFinalBlendMode(firstPassBlendMode, tevStageIdInt, passCount, fixedAlpha, 0);
            SetupTextureCoordinateGeneration(passCount);
        }
    }
    else
    {
        SetupFinalBlendMode(kBlendOpaque, tevStageIdInt, 0, 0.0f, 0);
    }

    renderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
}

static inline GXColor MakeWhiteKColor(unsigned char alpha)
{
    GXColor color = { 0xFF, 0xFF, 0xFF, alpha };
    return color;
}

void NGCRendererTevImpl::UpdateTEVStagesSimple(int nPasses, int iPass, float fixedAlpha, bool useShadowTexture)
{
    int tevStageIdInt = 0;
    int texMap = 0;
    for (int i = 0; i < iPass; i++)
    {
        texMap = m_pCurrentTextures[i]->GetTEVStageCount();
    }

    ENgcTexture* tex0 = m_pCurrentTextures[iPass];
    SetupTEVStageVertexIntensity(tevStageIdInt);
    unsigned char inShadowGeometryMode = (renderStateCache.GetGeometryModes() & E_GEOMETRY_SHADOW) != 0;

    if (useShadowTexture)
    {
        nPasses = 1;
        SetupReplaceStage((_GXTevStageID)tevStageIdInt, 0, texMap);
        tevStageIdInt++;
        texMap++;
    }
    else if (tex0 && !inShadowGeometryMode)
    {
        if (tex0->GetTEVStageCount() == 1)
        {
            SetupTextureStage(m_renderPassDefs[iPass], (_GXTevStageID)tevStageIdInt, iPass, texMap);
            tevStageIdInt++;
            texMap++;
        }
        else
        {
            Setup2TEVStageTexture(iPass, tevStageIdInt, iPass, texMap, GX_TEVPREV);
        }
    }
    else
    {
        SetupColorStage((_GXTevStageID)tevStageIdInt);
        tevStageIdInt++;
    }

    int firstPassBlendMode = m_renderPassDefs[iPass].blendSettings;
    if (!inShadowGeometryMode)
    {
        if (!(renderStateCache.rasterModes & E_RASTER_ALPHABLEND))
        {
            firstPassBlendMode = kBlendOpaque;
        }
        else if (nPasses > 1 && iPass + 1 < nPasses)
        {
            int secondPassBlendMode = m_renderPassDefs[iPass + 1].blendSettings;
            bool updateFirstPassMode = true;
            switch (firstPassBlendMode)
            {
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST):
                case E_BLEND_SETTINGS(E_BLEND_DST, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
                    updateFirstPassMode = false;
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_DST):
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
                case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
                    switch (secondPassBlendMode)
                    {
                        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_DST):
                        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_DST):
                            if (updateFirstPassMode)
                            {
                                firstPassBlendMode = kBlendAdditive;
                            }
                            renderStateCache.SetTevColorIn((_GXTevStageID)(tevStageIdInt - 1), GX_CC_ZERO, GX_CC_ZERO,
                                                           GX_CC_ZERO, GX_CC_ZERO);
                            break;

                        case E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_DST, E_BLEND_DST):
                            if (updateFirstPassMode)
                            {
                                firstPassBlendMode =
                                    E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
                            }
                            renderStateCache.SetTevColorIn((_GXTevStageID)(tevStageIdInt - 1), GX_CC_ZERO, GX_CC_ZERO,
                                                           GX_CC_ZERO, GX_CC_ZERO);
                            break;
                    }
                    break;
            }
        }
    }

    if (fixedAlpha < 1.0f)
    {
        switch (firstPassBlendMode)
        {
            case kBlendOpaque:
            case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_SRC, E_BLEND_SRC):
            case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_DST, E_BLEND_SRC):
            case E_BLEND_SETTINGS(E_BLEND_ZERO, E_BLEND_ZERO, E_BLENDALPHA_FIX, E_BLEND_SRC):
                firstPassBlendMode = E_BLEND_SETTINGS(E_BLEND_SRC, E_BLEND_DST, E_BLENDALPHA_SRC, E_BLEND_DST);
                renderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
                break;
        }

        unsigned char k = 255.0f * fixedAlpha;
        GXSetTevKColor(GX_KCOLOR3, MakeWhiteKColor(k));
        GXSetTevKColorSel((_GXTevStageID)tevStageIdInt, GX_TEV_KCSEL_K3);
        GXSetTevKAlphaSel((_GXTevStageID)tevStageIdInt, GX_TEV_KASEL_K3_A);
        SetupKonstModulateStage((_GXTevStageID)tevStageIdInt);
        tevStageIdInt++;
    }

    renderStateCache.SetNumTevStages(tevStageIdInt);
    if (!inShadowGeometryMode)
    {
        if (useShadowTexture)
        {
            renderStateCache.SetBlendMode(GX_BM_SUBTRACT, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
            renderStateCache.texGens = 1;
            m_hasReflection = false;
            renderStateCache.texGen[0].dst = GX_TEXCOORD0;
            renderStateCache.texGen[0].func = GX_TG_MTX3x4;
            renderStateCache.texGen[0].src = GX_TG_POS;
            renderStateCache.texGen[0].mtx = GX_TEXMTX0;
            renderStateCache.texGen[0].normalize = GX_TRUE;
            renderStateCache.texGen[0].postmtx = GX_PTIDENTITY;
            renderStateCache.texGen[0].sideProjection = 0;
        }
        else
        {
            SetupFinalBlendMode(firstPassBlendMode, tevStageIdInt, 0, 0.0f, iPass);
            if (iPass == 0)
            {
                m_hasReflection = false;
                m_shaderUses2ndUV = false;
                SetupTextureCoordinateGeneration(nPasses);
            }
        }
    }
    else
    {
        SetupFinalBlendMode(kBlendOpaque, tevStageIdInt, 0, 0.0f, 0);
        m_hasReflection = false;
        m_shaderUses2ndUV = false;
    }

    renderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
}
