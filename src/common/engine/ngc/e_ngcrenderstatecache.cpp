#include "common/engine/ngc/e_ngcrenderstatecache.h"
#include <revolution/GX/GXTypes.h>

static const _GXLightID _gxLightId[E_NGCRS_NUM_LIGHTS] = { GX_LIGHT0, GX_LIGHT1, GX_LIGHT2, GX_LIGHT3,
                                                           GX_LIGHT4, GX_LIGHT5, GX_LIGHT6, GX_LIGHT7 };
ENgcRenderStateStack ENgcRenderStateCache::s_stateStack[E_NGCRS_STATE_STACK_SIZE];
ENgcRSViewportStack ENgcRenderStateCache::s_viewportStack[E_NGCRS_VIEWPORT_STACK_SIZE];
float ENgcRenderStateCache::rectOrthoMtx[4][4];
float ENgcRenderStateCache::screenOrthoMtx[4][4];
float ENgcRenderStateCache::projMtx[4][4];
int ENgcRenderStateCache::s_stackPos;
int ENgcRenderStateCache::s_vpStackPos;
extern const _GXColor _gxBlack = { 0, 0, 0, 0 };

inline void ENgcRenderStateCache::InitMatrices()
{
    PSMTXIdentity(modelMatrix[0]);
    PSMTXIdentity(modelMatrix[1]);
    PSMTXIdentity(modelMatrix[2]);
    PSMTXIdentity(modelMatrix[3]);
    PSMTXIdentity(viewMatrix);
    PSMTXIdentity(textureMatrix[0]);
    PSMTXIdentity(textureMatrix[1]);
    PSMTXIdentity(texturePtMatrix[0]);
    PSMTXIdentity(texturePtMatrix[1]);
    modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_MODELMATRIX | E_NGCRS_MODIFIED_VIEWMATRIX |
                E_NGCRS_MODIFIED_TEXTUREMATRIX | E_NGCRS_MODIFIED_TEXTUREPTMATRIX;
}

void ENgcRenderStateCache::InitToDefaults(unsigned short viWidth, unsigned short viHeight)
{
    InitMatrices();

    memset(&lightState, 0, sizeof(lightState));
    Invalidate();

    ClearVtxAttrTypes();
    SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    SetVtxAttrType(GX_VA_NRM, GX_DIRECT);
    SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
    SetVtxAttrType(GX_VA_TEX1, GX_NONE);

    geometryModes = 0;
    SetRasterModes(0);
    SetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
    SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    SetZCompBeforeTex(1);

    SetAmbientColor(_gxBlack);
    SetMaterialColor(_gxBlack);

    SetChanCtrl(GX_COLOR0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    SetChanCtrl(GX_COLOR1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    SetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    SetChanCtrl(GX_ALPHA1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);

    SetNumTevStages(1);
    for (int i = 0; i < E_NGCRS_NUM_TEV_STAGES; i++)
    {
        _GXTevStageID stage = (_GXTevStageID)i;
        SetTevSwapMode(stage, GX_TEV_SWAP0, GX_TEV_SWAP0);
        SetTevOrder(stage, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
        SetTevColorIn(stage, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        SetTevAlphaIn(stage, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
        SetTevColorOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
        SetTevAlphaOp(stage, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    }

    texGens = 1;
    for (int i = 0; i < E_NGCRS_NUM_TEXGENS; i++)
    {
        SetTexCoordGenNoSide((_GXTexCoordID)i, GX_TG_MTX2x4, (_GXTexGenSrc)(GX_TG_TEX0 + i), GX_IDENTITY, GX_FALSE,
                             GX_PTIDENTITY);
    }

    SetZMode(1, GX_LEQUAL, 1);
    cullMode = GX_CULL_NONE;
    SetViewportAndScissor(viWidth, viHeight);
    SetCurrentMtx(GX_PNMTX4);
    SetProjectionType(E_NGCRS_PROJNORMAL);
    Invalidate();

    PSMTXIdentity(modelMatrix[0]);
    PSMTXIdentity(modelMatrix[1]);
    PSMTXIdentity(modelMatrix[2]);
    PSMTXIdentity(modelMatrix[3]);
}

void ENgcRenderStateCache::SaveState()
{
    ENgcRenderStateStack* pEntry = &s_stateStack[s_stackPos];
    pEntry->alphaCompareMode.comp0 = alphaCompareMode.comp0;
    pEntry->alphaCompareMode.ref0 = alphaCompareMode.ref0;
    pEntry->alphaCompareMode.op = alphaCompareMode.op;
    pEntry->alphaCompareMode.comp1 = alphaCompareMode.comp1;
    pEntry->alphaCompareMode.ref1 = alphaCompareMode.ref1;
    pEntry->alphaCompareMode.zCompBeforeTex = alphaCompareMode.zCompBeforeTex;

    pEntry->zMode.compare_enable = zMode.compare_enable;
    pEntry->zMode.func = zMode.func;
    pEntry->zMode.update_enable = zMode.update_enable;

    pEntry->geometryModes = geometryModes;
    pEntry->rasterModes = rasterModes;
    s_stackPos++;
}

void ENgcRenderStateCache::RestoreState()
{
    s_stackPos--;
    ENgcRenderStateStack* pEntry = &s_stateStack[s_stackPos];
    alphaCompareMode.comp0 = pEntry->alphaCompareMode.comp0;
    alphaCompareMode.ref0 = pEntry->alphaCompareMode.ref0;
    alphaCompareMode.op = pEntry->alphaCompareMode.op;
    alphaCompareMode.comp1 = pEntry->alphaCompareMode.comp1;
    alphaCompareMode.ref1 = pEntry->alphaCompareMode.ref1;
    alphaCompareMode.zCompBeforeTex = pEntry->alphaCompareMode.zCompBeforeTex;

    ENgcRenderStateStack* pZ = &s_stateStack[s_stackPos];
    zMode.compare_enable = s_stateStack[s_stackPos].zMode.compare_enable;
    zMode.func = pZ->zMode.func;
    zMode.update_enable = pZ->zMode.update_enable;

    geometryModes = s_stateStack[s_stackPos].geometryModes;
    rasterModes = s_stateStack[s_stackPos].rasterModes;
    modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE;
}

void ENgcRenderStateCache::SaveViewportState()
{
    s_viewportStack[s_vpStackPos].viewport = viewport;
    s_viewportStack[s_vpStackPos].scissor = scissor;
    s_vpStackPos++;
}

void ENgcRenderStateCache::RestoreViewportState()
{
    s_vpStackPos--;
    viewport = s_viewportStack[s_vpStackPos].viewport;
    scissor = s_viewportStack[s_vpStackPos].scissor;
    modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT | E_NGCRS_MODIFIED_SCISSOR;
}

void ENgcRenderStateCache::Reset(bool isWeighted)
{
    _rsPrev_attrType[GX_VA_POS] = attrType[GX_VA_POS];
    _rsPrev_attrType[GX_VA_NRM] = attrType[GX_VA_NRM];
    _rsPrev_attrType[GX_VA_CLR0] = attrType[GX_VA_CLR0];
    _rsPrev_attrType[GX_VA_TEX0] = attrType[GX_VA_TEX0];
    _rsPrev_attrType[GX_VA_TEX1] = attrType[GX_VA_TEX1];
    _rsPrev_attrType[GX_VA_TEX2] = attrType[GX_VA_TEX2];
    _rsPrev_attrType[GX_VA_TEX3] = attrType[GX_VA_TEX3];
    _rsPrev_attrType[GX_VA_TEX4] = attrType[GX_VA_TEX4];
    _rsPrev_attrType[GX_VA_TEX5] = attrType[GX_VA_TEX5];
    _rsPrev_attrType[GX_VA_PNMTXIDX] = attrType[GX_VA_PNMTXIDX];

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_PNMTXIDX, attrType[GX_VA_PNMTXIDX]);
    GXSetVtxDesc(GX_VA_POS, attrType[GX_VA_POS]);
    GXSetVtxDesc(GX_VA_NRM, attrType[GX_VA_NRM]);
    GXSetVtxDesc(GX_VA_CLR0, attrType[GX_VA_CLR0]);
    GXSetVtxDesc(GX_VA_TEX0, attrType[GX_VA_TEX0]);
    GXSetVtxDesc(GX_VA_TEX1, attrType[GX_VA_TEX1]);
    GXSetVtxDesc(GX_VA_TEX2, attrType[GX_VA_TEX2]);
    GXSetVtxDesc(GX_VA_TEX3, attrType[GX_VA_TEX3]);
    GXSetVtxDesc(GX_VA_TEX4, attrType[GX_VA_TEX4]);
    GXSetVtxDesc(GX_VA_TEX5, attrType[GX_VA_TEX5]);

    _rsPrev_viewport = viewport;
    GXSetViewport(viewport.left, viewport.top, viewport.width, viewport.height, viewport.nearz, viewport.farz);

    int w = scissor.width;
    _rsPrev_scissor = scissor;
    if ((w + scissor.left) > SCREEN_WIDTH - 1)
    {
        w = SCREEN_WIDTH - 1 - scissor.left;
    }
    GXSetScissor(scissor.left, scissor.top, w, scissor.height);

    _rsPrev_cullMode = cullMode;
    GXSetCullMode(cullMode);

    _rsPrev_blendMode = blendMode;
    if (rasterModes & E_RASTER_ALPHABLEND)
    {
        GXSetBlendMode(blendMode.type, blendMode.src_factor, blendMode.dst_factor, blendMode.op);
    }
    else
    {
        GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
    }

    if ((rasterModes & E_RASTER_DITHER) != (_rsPrev_rasterModes & E_RASTER_DITHER))
    {
        if (rasterModes & E_RASTER_DITHER)
        {
            _rsPrev_rasterModes |= E_RASTER_DITHER;
            GXSetDither(GX_TRUE);
        }
        else
        {
            _rsPrev_rasterModes &= ~E_RASTER_DITHER;
            GXSetDither(GX_FALSE);
        }
    }

    _rsPrev_zMode = zMode;
    GXSetZMode(zMode.compare_enable, zMode.func, zMode.update_enable);
    _rsPrev_alphaCompareMode.zCompBeforeTex = alphaCompareMode.zCompBeforeTex;
    GXSetZCompLoc(alphaCompareMode.zCompBeforeTex);
    _rsPrev_alphaCompareMode = alphaCompareMode;
    GXSetAlphaCompare(alphaCompareMode.comp0, alphaCompareMode.ref0, alphaCompareMode.op, alphaCompareMode.comp1,
                      alphaCompareMode.ref1);

    _rsPrev_weighted = weighted = isWeighted;
    if (weighted)
    {
        for (int i = 0; i < E_NGCRS_NUM_MODEL_MATRICES; i++)
        {
            float mv[3][4];
            PSMTXConcat(viewMatrix, modelMatrix[i], mv);
            GXLoadPosMtxImm(mv, i * 3);
            GXLoadNrmMtxImm(mv, i * 3);
        }
    }
    else
    {
        PSMTXConcat(viewMatrix, modelMatrix[0], modelViewMatrix);
        GXLoadPosMtxImm(modelViewMatrix, GX_PNMTX4);
        GXLoadNrmMtxImm(modelViewMatrix, GX_PNMTX4);
        GXSetCurrentMtx(currentMtx);
    }

    _rsPrev_projType = projType;
    if (projType == E_NGCRS_PROJRECT)
    {
        GXSetProjection(rectOrthoMtx, GX_ORTHOGRAPHIC);
    }
    else if (projType == E_NGCRS_PROJSCREEN)
    {
        GXSetProjection(screenOrthoMtx, GX_ORTHOGRAPHIC);
    }
    else if (projType == E_NGCRS_PROJNORMAL)
    {
        GXProjectionType projectionType = GX_PERSPECTIVE;
        if (projMtx[3][2] == -1.0f)
        {
            projectionType = GX_PERSPECTIVE;
        }
        else if (projMtx[3][2] == 0.0f)
        {
            projectionType = GX_ORTHOGRAPHIC;
        }
        GXSetProjection(projMtx, projectionType);
    }

    _rsPrev_tevState.nStages = tevState.nStages;
    GXSetNumTevStages(tevState.nStages);
    for (int i = 0; i < E_NGCRS_NUM_TEV_STAGES; i++)
    {
        _GXTevStageID s = (_GXTevStageID)i;
        _rsPrev_tevState.stage[s].rasSwapIndex = tevState.stage[s].rasSwapIndex;
        _rsPrev_tevState.stage[s].texSwapIndex = tevState.stage[s].texSwapIndex;
        GXSetTevSwapMode(s, tevState.stage[s].rasSwapIndex, tevState.stage[s].texSwapIndex);
    }

    for (int i = 0; i < E_NGCRS_NUM_TEV_STAGES; i++)
    {
        _GXTevStageID s = (_GXTevStageID)i;
        _rsPrev_tevState.stage[s] = tevState.stage[s];
        GXSetTevOrder(s, tevState.stage[s].orderCoord, tevState.stage[s].orderMap, tevState.stage[s].orderColor);
        GXSetTevColorIn(s, tevState.stage[s].colorA, tevState.stage[s].colorB, tevState.stage[s].colorC,
                        tevState.stage[s].colorD);
        GXSetTevAlphaIn(s, tevState.stage[s].alphaA, tevState.stage[s].alphaB, tevState.stage[s].alphaC,
                        tevState.stage[s].alphaD);
        GXSetTevColorOp(s, tevState.stage[s].colorOp, tevState.stage[s].colorBias, tevState.stage[s].colorScale,
                        tevState.stage[s].colorClamp, tevState.stage[s].colorOutReg);
        GXSetTevAlphaOp(s, tevState.stage[s].alphaOp, tevState.stage[s].alphaBias, tevState.stage[s].alphaScale,
                        tevState.stage[s].alphaClamp, tevState.stage[s].alphaOutReg);
    }

    _rsPrev_lightState.ambientColor = lightState.ambientColor;
    GXSetChanAmbColor(GX_COLOR0A0, lightState.ambientColor);
    _rsPrev_lightState.materialColor = lightState.materialColor;
    GXSetChanMatColor(GX_COLOR0A0, lightState.materialColor);

    for (int light = 0; light < E_NGCRS_NUM_LIGHTS; light++)
    {
        GXLoadLightObjImm(&lightState.lights[light], _gxLightId[light]);
    }

    for (int c = 0; c < E_NGCRS_NUM_COLOR_CHANNELS; c++)
    {
        GXSetChanCtrl((_GXChannelID)c, lightState.colorChannel[c].enable, lightState.colorChannel[c].ambientSrc,
                      lightState.colorChannel[c].materialSrc, (GXLightID)lightState.colorChannel[c].lightMask,
                      lightState.colorChannel[c].diffuseFunc, lightState.colorChannel[c].attenuationFunc);
    }

    _rsPrev_currentMtx = currentMtx;
    GXSetCurrentMtx(currentMtx);
    _rsPrev_texGens = texGens;
    GXSetNumTexGens(texGens);
    for (int i = 0; i < texGens; i++)
    {
        _rsPrev_texGen[i] = texGen[i];
        GXSetTexCoordGen2(texGen[i].dst, texGen[i].func, texGen[i].src, texGen[i].mtx, texGen[i].normalize,
                          texGen[i].postmtx);
    }

    for (int pass = 0; pass < E_NGCRS_MAX_RENDER_PASSES; pass++)
    {
        PSMTXCopy(texturePtMatrix[pass], _rsPrev_texturePtMatrix[pass]);
        GXLoadTexMtxImm(texturePtMatrix[pass], GX_PTTEXMTX0 + pass * 3, GX_MTX3x4);
        PSMTXCopy(textureMatrix[pass], _rsPrev_textureMatrix[pass]);
        GXLoadTexMtxImm(textureMatrix[pass], GX_TEXMTX0 + pass * 3, GX_MTX3x4);
    }

    modified = 0;
    tevModified = 0;
    lightModified = 0;
    _rsPrev_geometryModes = geometryModes;
    _rsPrev_rasterModes = rasterModes;
}

void ENgcRenderStateCache::Apply(bool isWeighted)
{
    if (!modified)
    {
        return;
    }
    if (modified == E_NGCRS_MODIFIED_ALL)
    {
        Reset(isWeighted);
        return;
    }

    if ((modified & E_NGCRS_MODIFIED_VTXDESC) &&
        (attrType[GX_VA_POS] != _rsPrev_attrType[GX_VA_POS] || attrType[GX_VA_NRM] != _rsPrev_attrType[GX_VA_NRM] ||
         attrType[GX_VA_CLR0] != _rsPrev_attrType[GX_VA_CLR0] || attrType[GX_VA_TEX0] != _rsPrev_attrType[GX_VA_TEX0] ||
         attrType[GX_VA_TEX1] != _rsPrev_attrType[GX_VA_TEX1] || attrType[GX_VA_TEX2] != _rsPrev_attrType[GX_VA_TEX2] ||
         attrType[GX_VA_TEX3] != _rsPrev_attrType[GX_VA_TEX3] || attrType[GX_VA_TEX4] != _rsPrev_attrType[GX_VA_TEX4] ||
         attrType[GX_VA_TEX5] != _rsPrev_attrType[GX_VA_TEX5] ||
         attrType[GX_VA_PNMTXIDX] != _rsPrev_attrType[GX_VA_PNMTXIDX]))
    {
        modified &= ~E_NGCRS_MODIFIED_VTXDESC;
        _rsPrev_attrType[GX_VA_POS] = attrType[GX_VA_POS];
        _rsPrev_attrType[GX_VA_NRM] = attrType[GX_VA_NRM];
        _rsPrev_attrType[GX_VA_CLR0] = attrType[GX_VA_CLR0];
        _rsPrev_attrType[GX_VA_TEX0] = attrType[GX_VA_TEX0];
        _rsPrev_attrType[GX_VA_TEX1] = attrType[GX_VA_TEX1];
        _rsPrev_attrType[GX_VA_TEX2] = attrType[GX_VA_TEX2];
        _rsPrev_attrType[GX_VA_TEX3] = attrType[GX_VA_TEX3];
        _rsPrev_attrType[GX_VA_TEX4] = attrType[GX_VA_TEX4];
        _rsPrev_attrType[GX_VA_TEX5] = attrType[GX_VA_TEX5];
        _rsPrev_attrType[GX_VA_PNMTXIDX] = attrType[GX_VA_PNMTXIDX];

        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_PNMTXIDX, attrType[GX_VA_PNMTXIDX]);
        GXSetVtxDesc(GX_VA_POS, attrType[GX_VA_POS]);
        GXSetVtxDesc(GX_VA_NRM, attrType[GX_VA_NRM]);
        GXSetVtxDesc(GX_VA_CLR0, attrType[GX_VA_CLR0]);
        GXSetVtxDesc(GX_VA_TEX0, attrType[GX_VA_TEX0]);
        GXSetVtxDesc(GX_VA_TEX1, attrType[GX_VA_TEX1]);
        GXSetVtxDesc(GX_VA_TEX2, attrType[GX_VA_TEX2]);
        GXSetVtxDesc(GX_VA_TEX3, attrType[GX_VA_TEX3]);
        GXSetVtxDesc(GX_VA_TEX4, attrType[GX_VA_TEX4]);
        GXSetVtxDesc(GX_VA_TEX5, attrType[GX_VA_TEX5]);
    }

    if (modified & (E_NGCRS_MODIFIED_VIEWPORT | E_NGCRS_MODIFIED_SCISSOR))
    {
        int vpChanged = viewport.width != _rsPrev_viewport.width || viewport.height != _rsPrev_viewport.height ||
                        viewport.left != _rsPrev_viewport.left || viewport.top != _rsPrev_viewport.top ||
                        viewport.nearz != _rsPrev_viewport.nearz || viewport.farz != _rsPrev_viewport.farz;
        if (vpChanged)
        {
            _rsPrev_viewport = viewport;
            GXSetViewport(viewport.left, viewport.top, viewport.width, viewport.height, viewport.nearz, viewport.farz);
        }

        if (scissor != _rsPrev_scissor)
        {
            int w = scissor.width;
            _rsPrev_scissor = scissor;
            if ((w + scissor.left) > SCREEN_WIDTH - 1)
            {
                w = SCREEN_WIDTH - 1 - scissor.left;
            }
            GXSetScissor(scissor.left, scissor.top, w, scissor.height);
        }
    }

    if (cullMode != _rsPrev_cullMode)
    {
        _rsPrev_cullMode = cullMode;
        GXSetCullMode(cullMode);
    }

    if ((modified & E_NGCRS_MODIFIED_PIXELMODE) ||
        (rasterModes & E_RASTER_ALPHABLEND) != (_rsPrev_rasterModes & E_RASTER_ALPHABLEND))
    {
        if ((rasterModes & E_RASTER_ALPHABLEND) != (_rsPrev_rasterModes & E_RASTER_ALPHABLEND) ||
            blendMode.type != _rsPrev_blendMode.type || blendMode.src_factor != _rsPrev_blendMode.src_factor ||
            blendMode.dst_factor != _rsPrev_blendMode.dst_factor || blendMode.op != _rsPrev_blendMode.op)
        {
            _rsPrev_blendMode = blendMode;
            if (rasterModes & E_RASTER_ALPHABLEND)
            {
                GXSetBlendMode(blendMode.type, blendMode.src_factor, blendMode.dst_factor, blendMode.op);
            }
            else
            {
                GXSetBlendMode(GX_BM_NONE, GX_BL_ZERO, GX_BL_ZERO, GX_LO_CLEAR);
            }
        }

        if ((rasterModes & E_RASTER_DITHER) != (_rsPrev_rasterModes & E_RASTER_DITHER))
        {
            if (rasterModes & E_RASTER_DITHER)
            {
                _rsPrev_rasterModes |= E_RASTER_DITHER;
                GXSetDither(GX_TRUE);
            }
            else
            {
                _rsPrev_rasterModes &= ~E_RASTER_DITHER;
                GXSetDither(GX_FALSE);
            }
        }

        if (zMode.compare_enable != _rsPrev_zMode.compare_enable || zMode.func != _rsPrev_zMode.func ||
            zMode.update_enable != _rsPrev_zMode.update_enable)
        {
            _rsPrev_zMode = zMode;
            GXSetZMode(zMode.compare_enable, zMode.func, zMode.update_enable);
        }

        if (alphaCompareMode.zCompBeforeTex != _rsPrev_alphaCompareMode.zCompBeforeTex)
        {
            _rsPrev_alphaCompareMode.zCompBeforeTex = alphaCompareMode.zCompBeforeTex;
            GXSetZCompLoc(alphaCompareMode.zCompBeforeTex);
        }

        if (alphaCompareMode.comp0 != _rsPrev_alphaCompareMode.comp0 ||
            alphaCompareMode.ref0 != _rsPrev_alphaCompareMode.ref0 ||
            alphaCompareMode.op != _rsPrev_alphaCompareMode.op ||
            alphaCompareMode.comp1 != _rsPrev_alphaCompareMode.comp1 ||
            alphaCompareMode.ref1 != _rsPrev_alphaCompareMode.ref1)
        {
            _rsPrev_alphaCompareMode = alphaCompareMode;
            GXSetAlphaCompare(alphaCompareMode.comp0, alphaCompareMode.ref0, alphaCompareMode.op,
                              alphaCompareMode.comp1, alphaCompareMode.ref1);
        }
    }

    weighted = isWeighted;
    if ((modified & E_NGCRS_MODIFIED_MODELMATRIX) || isWeighted != _rsPrev_weighted ||
        (modified & E_NGCRS_MODIFIED_VIEWMATRIX))
    {
        _rsPrev_weighted = weighted;
        if (weighted)
        {
            for (int i = 0; i < E_NGCRS_NUM_MODEL_MATRICES; i++)
            {
                float mv[3][4];
                PSMTXConcat(viewMatrix, modelMatrix[i], mv);
                GXLoadPosMtxImm(mv, i * 3);
                GXLoadNrmMtxImm(mv, i * 3);
            }
        }
        else
        {
            PSMTXConcat(viewMatrix, modelMatrix[0], modelViewMatrix);
            GXLoadPosMtxImm(modelViewMatrix, GX_PNMTX4);
            GXLoadNrmMtxImm(modelViewMatrix, GX_PNMTX4);
            GXSetCurrentMtx(currentMtx);
        }
    }

    if ((modified & E_NGCRS_MODIFIED_PROJECTION) || projType != _rsPrev_projType)
    {
        _rsPrev_projType = projType;
        if (projType == E_NGCRS_PROJRECT)
        {
            GXSetProjection(rectOrthoMtx, GX_ORTHOGRAPHIC);
        }
        else if (projType == E_NGCRS_PROJSCREEN)
        {
            GXSetProjection(screenOrthoMtx, GX_ORTHOGRAPHIC);
        }
        else if (projType == E_NGCRS_PROJNORMAL)
        {
            GXProjectionType projectionType = GX_PERSPECTIVE;
            if (projMtx[3][2] == -1.0f)
            {
                projectionType = GX_PERSPECTIVE;
            }
            else if (projMtx[3][2] == 0.0f)
            {
                projectionType = GX_ORTHOGRAPHIC;
            }
            GXSetProjection(projMtx, projectionType);
        }
    }

    if (modified & E_NGCRS_MODIFIED_TEV)
    {
        if (tevState.nStages != _rsPrev_tevState.nStages)
        {
            _rsPrev_tevState.nStages = tevState.nStages;
            GXSetNumTevStages(tevState.nStages);
        }

        if (tevModified & E_NGCRS_TEVMODIFIED_SWAPMODE)
        {
            for (int i = 0; i < E_NGCRS_NUM_TEV_STAGES; i++)
            {
                _GXTevStageID s = (_GXTevStageID)i;
                if (tevState.stage[s].rasSwapIndex != _rsPrev_tevState.stage[s].rasSwapIndex ||
                    tevState.stage[s].texSwapIndex != _rsPrev_tevState.stage[s].texSwapIndex)
                {
                    _rsPrev_tevState.stage[s].rasSwapIndex = tevState.stage[s].rasSwapIndex;
                    _rsPrev_tevState.stage[s].texSwapIndex = tevState.stage[s].texSwapIndex;
                    GXSetTevSwapMode(s, tevState.stage[s].rasSwapIndex, tevState.stage[s].texSwapIndex);
                }
            }
        }

        if (tevModified & E_NGCRS_TEVMODIFIED_STAGE_MASK)
        {
            for (int i = 0; i < E_NGCRS_NUM_TEV_STAGES; i++)
            {
                _GXTevStageID s = (_GXTevStageID)i;
                if ((tevModified & ENgcRSTevFlagMap[s]) &&
                    (tevState.stage[s].orderCoord != _rsPrev_tevState.stage[s].orderCoord ||
                     tevState.stage[s].orderMap != _rsPrev_tevState.stage[s].orderMap ||
                     tevState.stage[s].orderColor != _rsPrev_tevState.stage[s].orderColor ||
                     tevState.stage[s].colorA != _rsPrev_tevState.stage[s].colorA ||
                     tevState.stage[s].colorB != _rsPrev_tevState.stage[s].colorB ||
                     tevState.stage[s].colorC != _rsPrev_tevState.stage[s].colorC ||
                     tevState.stage[s].colorD != _rsPrev_tevState.stage[s].colorD ||
                     tevState.stage[s].colorOp != _rsPrev_tevState.stage[s].colorOp ||
                     tevState.stage[s].colorBias != _rsPrev_tevState.stage[s].colorBias ||
                     tevState.stage[s].colorScale != _rsPrev_tevState.stage[s].colorScale ||
                     tevState.stage[s].colorClamp != _rsPrev_tevState.stage[s].colorClamp ||
                     tevState.stage[s].colorOutReg != _rsPrev_tevState.stage[s].colorOutReg ||
                     tevState.stage[s].alphaA != _rsPrev_tevState.stage[s].alphaA ||
                     tevState.stage[s].alphaB != _rsPrev_tevState.stage[s].alphaB ||
                     tevState.stage[s].alphaC != _rsPrev_tevState.stage[s].alphaC ||
                     tevState.stage[s].alphaD != _rsPrev_tevState.stage[s].alphaD ||
                     tevState.stage[s].alphaOp != _rsPrev_tevState.stage[s].alphaOp ||
                     tevState.stage[s].alphaBias != _rsPrev_tevState.stage[s].alphaBias ||
                     tevState.stage[s].alphaScale != _rsPrev_tevState.stage[s].alphaScale ||
                     tevState.stage[s].alphaClamp != _rsPrev_tevState.stage[s].alphaClamp ||
                     tevState.stage[s].alphaOutReg != _rsPrev_tevState.stage[s].alphaOutReg))
                {
                    _rsPrev_tevState.stage[s] = tevState.stage[s];
                    GXSetTevOrder(s, tevState.stage[s].orderCoord, tevState.stage[s].orderMap,
                                  tevState.stage[s].orderColor);
                    GXSetTevColorIn(s, tevState.stage[s].colorA, tevState.stage[s].colorB, tevState.stage[s].colorC,
                                    tevState.stage[s].colorD);
                    GXSetTevAlphaIn(s, tevState.stage[s].alphaA, tevState.stage[s].alphaB, tevState.stage[s].alphaC,
                                    tevState.stage[s].alphaD);
                    GXSetTevColorOp(s, tevState.stage[s].colorOp, tevState.stage[s].colorBias,
                                    tevState.stage[s].colorScale, tevState.stage[s].colorClamp,
                                    tevState.stage[s].colorOutReg);
                    GXSetTevAlphaOp(s, tevState.stage[s].alphaOp, tevState.stage[s].alphaBias,
                                    tevState.stage[s].alphaScale, tevState.stage[s].alphaClamp,
                                    tevState.stage[s].alphaOutReg);
                }
            }
        }
    }

    if (modified & E_NGCRS_MODIFIED_LIGHTING)
    {
        unsigned int lightModifiedVar = lightModified;
        if ((lightModifiedVar & E_NGCRS_LIGHTMODIFIED_AMBIENT) &&
            *(int*)&lightState.ambientColor != *(int*)&_rsPrev_lightState.ambientColor)
        {
            _rsPrev_lightState.ambientColor = lightState.ambientColor;
            GXSetChanAmbColor(GX_COLOR0A0, lightState.ambientColor);
        }

        if ((lightModifiedVar & E_NGCRS_LIGHTMODIFIED_MATERIAL) &&
            *(int*)&lightState.materialColor != *(int*)&_rsPrev_lightState.materialColor)
        {
            _rsPrev_lightState.materialColor = lightState.materialColor;
            GXSetChanMatColor(GX_COLOR0A0, lightState.materialColor);
        }

        for (int light = 0; light < E_NGCRS_NUM_LIGHTS; light++)
        {
            if (lightModifiedVar & (1 << light))
            {
                GXLoadLightObjImm(&lightState.lights[light], _gxLightId[light]);
            }
        }

        for (int c = 0; c < E_NGCRS_NUM_COLOR_CHANNELS; c++)
        {
            if (lightModifiedVar & ENgcRSLightFlagMap[c])
            {
                GXSetChanCtrl((_GXChannelID)c, lightState.colorChannel[c].enable, lightState.colorChannel[c].ambientSrc,
                              lightState.colorChannel[c].materialSrc, (GXLightID)lightState.colorChannel[c].lightMask,
                              lightState.colorChannel[c].diffuseFunc, lightState.colorChannel[c].attenuationFunc);
            }
        }
    }

    if (currentMtx != _rsPrev_currentMtx && !weighted)
    {
        _rsPrev_currentMtx = currentMtx;
        GXSetCurrentMtx(currentMtx);
    }

    if (texGens != _rsPrev_texGens)
    {
        _rsPrev_texGens = texGens;
        GXSetNumTexGens(texGens);
    }
    for (int i = 0; i < texGens; i++)
    {
        if (texGen[i].dst != _rsPrev_texGen[i].dst || texGen[i].func != _rsPrev_texGen[i].func ||
            texGen[i].src != _rsPrev_texGen[i].src || texGen[i].mtx != _rsPrev_texGen[i].mtx ||
            texGen[i].normalize != _rsPrev_texGen[i].normalize || texGen[i].postmtx != _rsPrev_texGen[i].postmtx ||
            texGen[i].sideProjection != _rsPrev_texGen[i].sideProjection)
        {
            _rsPrev_texGen[i] = texGen[i];
            GXSetTexCoordGen2(texGen[i].dst, texGen[i].func, texGen[i].src, texGen[i].mtx, texGen[i].normalize,
                              texGen[i].postmtx);
        }
    }

    for (int pass = 0; pass < E_NGCRS_MAX_RENDER_PASSES; pass++)
    {
        if (modified & E_NGCRS_MODIFIED_TEXTUREPTMATRIX)
        {
            bool same = texturePtMatrix[pass][0][0] == _rsPrev_texturePtMatrix[pass][0][0] &&
                        texturePtMatrix[pass][0][1] == _rsPrev_texturePtMatrix[pass][0][1] &&
                        texturePtMatrix[pass][0][2] == _rsPrev_texturePtMatrix[pass][0][2] &&
                        texturePtMatrix[pass][0][3] == _rsPrev_texturePtMatrix[pass][0][3] &&
                        texturePtMatrix[pass][1][0] == _rsPrev_texturePtMatrix[pass][1][0] &&
                        texturePtMatrix[pass][1][1] == _rsPrev_texturePtMatrix[pass][1][1] &&
                        texturePtMatrix[pass][1][2] == _rsPrev_texturePtMatrix[pass][1][2] &&
                        texturePtMatrix[pass][1][3] == _rsPrev_texturePtMatrix[pass][1][3] &&
                        texturePtMatrix[pass][2][0] == _rsPrev_texturePtMatrix[pass][2][0] &&
                        texturePtMatrix[pass][2][1] == _rsPrev_texturePtMatrix[pass][2][1] &&
                        texturePtMatrix[pass][2][2] == _rsPrev_texturePtMatrix[pass][2][2] &&
                        texturePtMatrix[pass][2][3] == _rsPrev_texturePtMatrix[pass][2][3];
            if (!same)
            {
                PSMTXCopy(texturePtMatrix[pass], _rsPrev_texturePtMatrix[pass]);
                GXLoadTexMtxImm(texturePtMatrix[pass], GX_PTTEXMTX0 + pass * 3, GX_MTX3x4);
            }
        }

        if (modified & E_NGCRS_MODIFIED_TEXTUREMATRIX)
        {
            bool same = textureMatrix[pass][0][0] == _rsPrev_textureMatrix[pass][0][0] &&
                        textureMatrix[pass][0][1] == _rsPrev_textureMatrix[pass][0][1] &&
                        textureMatrix[pass][0][2] == _rsPrev_textureMatrix[pass][0][2] &&
                        textureMatrix[pass][0][3] == _rsPrev_textureMatrix[pass][0][3] &&
                        textureMatrix[pass][1][0] == _rsPrev_textureMatrix[pass][1][0] &&
                        textureMatrix[pass][1][1] == _rsPrev_textureMatrix[pass][1][1] &&
                        textureMatrix[pass][1][2] == _rsPrev_textureMatrix[pass][1][2] &&
                        textureMatrix[pass][1][3] == _rsPrev_textureMatrix[pass][1][3] &&
                        textureMatrix[pass][2][0] == _rsPrev_textureMatrix[pass][2][0] &&
                        textureMatrix[pass][2][1] == _rsPrev_textureMatrix[pass][2][1] &&
                        textureMatrix[pass][2][2] == _rsPrev_textureMatrix[pass][2][2] &&
                        textureMatrix[pass][2][3] == _rsPrev_textureMatrix[pass][2][3];
            if (!same)
            {
                PSMTXCopy(textureMatrix[pass], _rsPrev_textureMatrix[pass]);
                GXLoadTexMtxImm(textureMatrix[pass], GX_TEXMTX0 + pass * 3, GX_MTX3x4);
            }
        }
    }

    modified = 0;
    tevModified = 0;
    lightModified = 0;
    _rsPrev_geometryModes = geometryModes;
    _rsPrev_rasterModes = rasterModes;
}

void SetOrthoProjectionMode(bool bWideScreen)
{
    if (!_pGfx->GetWiiWideScreen())
    {
        return;
    }

    float offset1 = bWideScreen ? _pGfx->GetWiiWideScreenXOffsetScaled() : 0.0f;
    float offset2 = bWideScreen ? _pGfx->GetWiiWideScreenXOffset() : 0.0f;
    C_MTXOrtho(ENgcRenderStateCache::rectOrthoMtx, 0.0f, 1.0f, -offset1, 1.0f + offset1, 0.0f, -1.001f);
    C_MTXOrtho(ENgcRenderStateCache::screenOrthoMtx, 0.0f, _ngcRenderer.GetRenderMode()->efbHeight, -offset2,
               offset2 + _ngcRenderer.GetRenderMode()->fbWidth, 0.0f, -1.001f);
}
