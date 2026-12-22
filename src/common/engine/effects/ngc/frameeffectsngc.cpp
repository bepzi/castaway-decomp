#include "common/engine/effects/ngc/frameeffectsngc.h"
#include <revolution/GX/GXFrameBuf.h>
#include "common/engine/ngc/e_ngcrenderstatecache.h"
#include <revolution/GX/GXTexture.h>
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_rect.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "revolution/GX.h"
#include "common/engine/ngc/gx_missing.h"

namespace
{
    inline void CopyEFBToTexture(void* destMem,
                                 int dstWidth,
                                 int dstHeight,
                                 const TRect<float>& viewport,
                                 const EVec2& offset)
    {
        float width = dstWidth * viewport.Width();
        float height = dstHeight * viewport.Height();
        float x = dstWidth * viewport.left + offset[0];
        float y = dstHeight * viewport.top + offset[1];
        GXSetTexCopySrc(x, y, width, height);
        GXSetTexCopyDst(width, height, ENgcRenderer::kFrameEffectsBufferFormat, GX_FALSE);
        GXCopyTex(destMem, GX_FALSE);
        GXPixModeSync();
    }

    void CopyBufferToBufferScaled(void* destMem,
                                  _GXTexObj* pTexObj,
                                  int dstWidth,
                                  int dstHeight,
                                  int efbWidth,
                                  int efbHeight,
                                  const TRect<float>& viewport,
                                  ENgcRenderStateCache* rsCache,
                                  const EVec2& normalizedSrcTexOffset,
                                  const EVec2& normalizedSrcTexWidth)
    {
        GXLoadTexObj(pTexObj, GX_TEXMAP0);
        rsCache->texGens = 1;
        rsCache->SetNumTevStages(1);
        rsCache->SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        rsCache->SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_ZERO);
        rsCache->SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);

        rsCache->SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
        rsCache->SetVtxAttrType(GX_VA_NRM, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
        rsCache->SetVtxAttrTypeNoFlag(GX_VA_POS, GX_DIRECT);
        rsCache->SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);

        rsCache->SaveViewportState();
        EVec2 windowOffset(efbWidth * viewport.left, efbHeight * viewport.top);
        rsCache->viewport.left = dstWidth * viewport.left + windowOffset[0];
        rsCache->viewport.top = dstHeight * viewport.top + windowOffset[1];
        rsCache->viewport.width = dstWidth * viewport.Width();
        rsCache->viewport.height = dstHeight * viewport.Height();

        rsCache->Apply(false);
        GXInvalidateTexAll();

        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT5, 4);
        GXPosition3f32(0.0f, 0.0f, 0.0f);
        GXTexCoord2f32(normalizedSrcTexOffset[0], normalizedSrcTexOffset[1]);
        GXPosition3f32(0.0f, 1.0f, 0.0f);
        GXTexCoord2f32(normalizedSrcTexOffset[0], normalizedSrcTexOffset[1] + normalizedSrcTexWidth[1]);
        GXPosition3f32(1.0f, 0.0f, 0.0f);
        GXTexCoord2f32(normalizedSrcTexOffset[0] + normalizedSrcTexWidth[0], normalizedSrcTexOffset[1]);
        GXPosition3f32(1.0f, 1.0f, 0.0f);
        GXTexCoord2f32(normalizedSrcTexOffset[0] + normalizedSrcTexWidth[0],
                       normalizedSrcTexOffset[1] + normalizedSrcTexWidth[1]);

        GXDrawDone();
        if (destMem)
        {
            CopyEFBToTexture(destMem, dstWidth, dstHeight, viewport, windowOffset);
        }

        rsCache->RestoreViewportState();
    }
} // namespace

namespace
{
    void SetDefaultRenderStates(ENgcRenderStateCache* pCache, const _GXRenderModeObj& rmode)
    {
        pCache->SetViewportAndScissor(rmode.fbWidth, rmode.efbHeight);
        pCache->SetZMode(0, GX_ALWAYS, 0);
        pCache->SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        pCache->SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
        pCache->ClearGeometryMode(E_GEOMETRY_LIGHTING);
        pCache->SetChanCtrl(GX_COLOR0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        pCache->SetChanCtrl(GX_ALPHA0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        pCache->SetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE4, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE5, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE6, GX_TEV_SWAP0, GX_TEV_SWAP0);
        pCache->SetTevSwapMode(GX_TEVSTAGE7, GX_TEV_SWAP0, GX_TEV_SWAP0);

        for (int texIndex = 0; texIndex < E_NGCRS_NUM_TEXGENS; texIndex++)
        {
            pCache->SetTexCoordGen((_GXTexCoordID)texIndex, GX_TG_MTX2x4, (_GXTexGenSrc)(texIndex + GX_TG_TEX0),
                                   GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
        }

        pCache->SetCurrentMtx(GX_PNMTX5);
        pCache->SetProjection(E_NGCRS_PROJRECT, GX_PNMTX5);
    }
} // namespace

void MotionBlurNGC::Draw(ERC*) {}

void BloomNGC::Draw(ERC*) {}

void DepthOfFieldNGC::Draw(ERC*) {}

void DrawPrevFrameBufferToScreen()
{
    ENgcRenderStateCache* rsCache = _ngcRenderer.GetRenderStateCache();
    _GXRenderModeObj renderMode = _ngcRenderer.GetCurrentRenderMode();
    TRect<float> viewport(0.0f, 0.0f, 1.0f, 1.0f);

    rsCache->SaveViewportState();
    rsCache->SaveState();
    SetDefaultRenderStates(rsCache, renderMode);

    int prevW;
    int prevH;
    void* prevFrameMem = _ngcRenderer.GetPreviousFrameBuffer(&prevW, &prevH);
    _GXTexObj prevFrameTex;
    GXInitTexObj(&prevFrameTex, prevFrameMem, prevW, prevH, ENgcRenderer::kFrameEffectsBufferFormat, GX_CLAMP, GX_CLAMP,
                 GX_FALSE);

    float srcFactor = 1.0f;
    float dstFactor = 1.0f;
    CopyBufferToBufferScaled(NULL, &prevFrameTex, rsCache->viewport.width, rsCache->viewport.height, prevW, prevH,
                             viewport, rsCache, EVec2(viewport.left, viewport.top),
                             EVec2(viewport.right - viewport.left, viewport.bottom - viewport.top));

    rsCache->RestoreViewportState();
    rsCache->RestoreState();
    rsCache->SetProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
}
