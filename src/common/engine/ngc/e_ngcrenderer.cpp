#include "common/engine/graphics/eshaderupdate.h"
#include "common/base/core/e_debug.h"
#include "common/engine/graphics/edlentry.h"
#include "common/engine/ngc/e_ngcrendersurface.h"
#include <revolution/VI/vi.h>
#include <revolution/OS/OSCache.h>
#include <revolution/OS/OSFastCast.h>
#include "common/engine/ngc/e_ngcrenderer.h"
#include "common/base/core/e_mutex.h"
#include <revolution/GX.h>
#include "common/engine/ngc/gx_missing.h"
#include <revolution/GD.h>
#include "common/base/core/e_automutex.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_submodelshader.h"
#include "common/engine/graphics/egevert.h"
#include "common/engine/graphics/egepackedparticle.h"
#include "common/engine/ngc/e_ngcmovie.h"
#include "common/base/ngc/dvd_fileinfo.h"
#include <revolution/GX/GXLight.h>
#include <revolution/GX/GXTypes.h>
#include <revolution/MTX.h>
#include "target/game/global.h"
#include "common/engine/graphics/e_window.h"

ERenderer* _pRend;
int _ngcSkip2D;
int _vertsperframe;
float _aveclockspervert;
float _avestriplength;
float _ngcAveClocksPerVert;
float _ngcAveStripLength;
int _ngcStrips;
int _ngcVerts;
int _ngcFrameCount;
int _ngcStateChangesPerFrame;
ENgcPerfStat _ngcPerf0Stats[kNumPerf0Stats] = {
    { 0, 0, 0, "P0_VERTICES:" },      { 0, 0, 11, "P0_TRIANGLES:" },    { 0, 0, 1, "P0_CLIP_VTX:" },
    { 0, 0, 2, "P0_CLIP_CLKS:" },     { 0, 0, 3, "P0_XF_WAIT_IN:" },    { 0, 0, 4, "P0_XF_WAIT_OUT:" },
    { 0, 0, 5, "P0_XF_XFRM_CLKS:" },  { 0, 0, 6, "P0_XF_LIT_CLKS:" },   { 0, 0, 7, "P0_XF_BOT_CLKS:" },
    { 0, 0, 8, "P0_XF_REGLD_CLKS:" }, { 0, 0, 9, "P0_XF_REGRD_CLKS:" }, { 0, 0, 10, "P0_CLIP_RATIO:" },
};
static _GXLightObj gBaseDirLightObj;
static _GXLightObj gBasePointLightObj;
ENgcRenderer _ngcRenderer;
static _GXColor _gxWaitColor = _gxWhite;
EMutex ENgcRenderer::s_copyMutex;
EMutex _ngcCreateGXMutex;
void (ENgcRenderer::* ENgcRenderer::m_jumpTable[kNumDLCommands])(EDLEntry*) = {
    &ENgcRenderer::TriStrip,
    &ENgcRenderer::TriFan,
    &ENgcRenderer::TriList,
    &ENgcRenderer::QuadList,
    &ENgcRenderer::PointList,
    &ENgcRenderer::SpriteList,
    &ENgcRenderer::DisplayList,
    &ENgcRenderer::Goto,
    &ENgcRenderer::End,
    &ENgcRenderer::Viewport,
    0,
    &ENgcRenderer::Scissor,
    &ENgcRenderer::ModelMatrices,
    &ENgcRenderer::ViewMatrix,
    &ENgcRenderer::ProjectionMatrix,
    &ENgcRenderer::WindowMatrix,
    &ENgcRenderer::TextureMatrix,
    &ENgcRenderer::Texture,
    &ENgcRenderer::EnableGeometryModes,
    &ENgcRenderer::DisableGeometryModes,
    &ENgcRenderer::SetGeometryModes,
    &ENgcRenderer::EnableRasterModes,
    &ENgcRenderer::DisableRasterModes,
    &ENgcRenderer::SetRasterModes,
    &ENgcRenderer::Lights,
    &ENgcRenderer::SendGSDisplayList,
    &ENgcRenderer::LineList,
    &ENgcRenderer::LineStrip,
    &ENgcRenderer::SaveState,
    &ENgcRenderer::RestoreState,
    &ENgcRenderer::CallbackParam,
    &ENgcRenderer::Callback,
    &ENgcRenderer::GEList,
    &ENgcRenderer::Rect,
    &ENgcRenderer::ModelMatrixIndices,
    &ENgcRenderer::Material,
    &ENgcRenderer::MipMapSetup,
    &ENgcRenderer::RecalcMatrices,
    &ENgcRenderer::Debug,
    &ENgcRenderer::SetMipMap,
    &ENgcRenderer::GeometrySetup,
    &ENgcRenderer::DirectRect,
    &ENgcRenderer::TriStripPacked,
    &ENgcRenderer::ZTest,
    &ENgcRenderer::AlphaTest,
    &ENgcRenderer::RenderSurface,
    &ENgcRenderer::Vertex,
    &ENgcRenderer::TriIndexed,
    &ENgcRenderer::SaveImageData,
    &ENgcRenderer::PointListPacked,
    &ENgcRenderer::SpriteListPacked,
    &ENgcRenderer::SetCombineMode,
    &ENgcRenderer::SetBlendMode,
    &ENgcRenderer::NoOp,
    &ENgcRenderer::ClipRect,
    &ENgcRenderer::MovieFrame,
    &ENgcRenderer::TriStripPackedInt,
    &ENgcRenderer::VerifyMpg,
    &ENgcRenderer::RectList,
    &ENgcRenderer::RectListRot,
    &ENgcRenderer::ParticleList,
    &ENgcRenderer::ParticleListRot,
    &ENgcRenderer::LineStreakList,
    &ENgcRenderer::SetAlpha,
    &ENgcRenderer::CopyScreenToTexture,
    &ENgcRenderer::Stencil,
    &ENgcRenderer::NgcTexInvalidateAll,
    &ENgcRenderer::NgcGXDisplayListInt,
    &ENgcRenderer::NgcGXDisplayList,
    &ENgcRenderer::NgcTriListInt,
    &ENgcRenderer::NgcTriList,
    &ENgcRenderer::NgcScreenTriList,
    &ENgcRenderer::ReadMetrics,
    &ENgcRenderer::Shader,
    &ENgcRenderer::ScrambleRect,
    &ENgcRenderer::VertexMorph,
    &ENgcRenderer::VertexMorphEnd,
};
static int _ngcScrambleRectPixels = 16;
float _gxAmbientLightMultiplier = 0.91f;
float _gxDiffuseLightMultiplier = 1.39f;
static unsigned char clear_alpha = 127;
static float _ngcAlphaTestThresholdMultiplier = 255.0f;
static const int kGXFifoSize = 864 * 1024;
static const int kDrawCommandSize = 3;
static const int kTexCoordFracBits = 12;
static const unsigned int kMaxZ24 = 0xFFFFFF;
static const unsigned char kGXLoadXFReg = 0x10;
static const unsigned char kGXLoadBPReg = 0x61;
static const int kMaxMissedVBlanks = 60;
static const float kDirLightDistance = 3402823.5f;
long ENgcRenderer::s_missedVBlanks = -1;
int _tvHZ;
unsigned short ENgcRenderer::s_lastTokenFromGX;
unsigned char ENgcRenderer::s_breakPointSet;
bool ENgcRenderer::s_frameAvailable;
void* ENgcRenderer::s_frameXfb;
EEvent* ENgcRenderer::s_frameEvent;
extern const _GXColor _gxWhite = { 255, 255, 255, 255 };

ENgcRenderer::ENgcRenderer()
    : m_tevImpl(gNGCRenderStateCache,
                m_renderPassDefs,
                m_pCurrentTextures,
                m_texturePtMatrix,
                m_hasReflection,
                m_shaderUses2ndUV,
                m_usesVertexIntensity)
    , m_aaImpl(m_renderMode, m_xFrameBuffer)
{
    _pRend = this;
    m_isInitialized = false;
    m_isUsingShadowTexture = false;
    m_vertexMorphingOnOff = true;
    _tvHZ = _iVideoMode == E_VIDEO_MODE_PAL ? 50 : 60;
    m_xFrameBuffer = NULL;
    m_clear = true;
    m_overrideColor = kNoOverrideColor;
    m_tevStagesSetupNeeded = true;
    m_isLightSetupNeeded = true;
    m_usesVertexIntensity = false;
    m_shadowAlpha = 0x20;
    m_nSyncPerEntity = 0;
}

ENgcRenderer::~ENgcRenderer() { _pRend = NULL; }

ETexture* ENgcRenderer::GetCurrentTexture(int i) { return (ETexture*)m_pCurrentTextures[i]; }

bool ENgcRenderer::Init(int& screenx, int& screeny) { return InitVideo(screenx, screeny); }

void* ENgcRenderer::CreateGXDisplayList(EDL* pDL,
                                        _GXPrimitive prim,
                                        int nIndices,
                                        const unsigned short* indices,
                                        int nVerts,
                                        const float*,
                                        const float* texcoords,
                                        const unsigned char* colors,
                                        const signed char* normals,
                                        unsigned int& byteCount,
                                        bool dualTexCoords)
{
    int components = 1;
    if (normals)
    {
        components = 2;
    }
    if (colors)
    {
        components++;
    }
    if (texcoords)
    {
        components++;
        if (dualTexCoords)
        {
            components++;
        }
    }

    int indexSize = 2;
    if (nVerts < kMinIndex16Verts)
    {
        indexSize = 1;
    }

    byteCount = ROUND_UP(nIndices * (components * indexSize) + kDrawCommandSize, 32);
    void* gxDL = pDL->m_allocGroup.m_allocHeap->MallocAlignedWrapper(byteCount, 32, 0, 0);
    pDL->m_allocGroup.m_allocList.AddHead(gxDL);

    EAutoMutex gatekeeper(_ngcCreateGXMutex);
    GDLObj dlObj;
    GDInitGDLObj(&dlObj, gxDL, byteCount);
    GDSetCurrent(&dlObj);
    GDWrite_u8(prim | GX_VTXFMT7);
    GDWrite_u16(nVerts);

    if (nVerts < kMinIndex16Verts)
    {
        for (int i = 0; i < nIndices; i++)
        {
            unsigned char index = indices[i];
            GDWrite_u8(index);
            if (normals)
            {
                GDWrite_u8(index);
            }
            if (colors)
            {
                GDWrite_u8(index);
            }
            if (texcoords)
            {
                GDWrite_u8(index);
                if (dualTexCoords)
                {
                    GDWrite_u8(index);
                }
            }
        }
    }
    else
    {
        for (int i = 0; i < nIndices; i++)
        {
            unsigned short index = indices[i];
            GDWrite_u16(index);
            if (normals)
            {
                GDWrite_u16(index);
            }
            if (colors)
            {
                GDWrite_u16(index);
            }
            if (texcoords)
            {
                GDWrite_u16(index);
                if (dualTexCoords)
                {
                    GDWrite_u16(index);
                }
            }
        }
    }

    GDPadCurr32();
    GDFlushCurrToMem();
    return gxDL;
}

void* ENgcRenderer::CreateGXDisplayList(EDL* pDL,
                                        _GXPrimitive prim,
                                        int nIndices,
                                        const unsigned short* indices,
                                        int nVerts,
                                        const short*,
                                        const short* texcoords,
                                        const unsigned char* colors,
                                        const signed char* normals,
                                        unsigned int& byteCount,
                                        bool dualTexCoords)
{
    int components = 1;
    if (normals)
    {
        components = 2;
    }
    if (colors)
    {
        components++;
    }
    if (texcoords)
    {
        components++;
        if (dualTexCoords)
        {
            components++;
        }
    }

    int indexSize = 2;
    if (nVerts < kMinIndex16Verts)
    {
        indexSize = 1;
    }

    byteCount = ROUND_UP(nIndices * (components * indexSize) + kDrawCommandSize, 32);
    void* gxDL = pDL->m_allocGroup.m_allocHeap->MallocAlignedWrapper(byteCount, 32, 0, 0);
    pDL->m_allocGroup.m_allocList.AddHead(gxDL);

    EAutoMutex gatekeeper(_ngcCreateGXMutex);
    GDLObj dlObj;
    GDInitGDLObj(&dlObj, gxDL, byteCount);
    GDSetCurrent(&dlObj);
    GDWrite_u8(prim | GX_VTXFMT6);
    GDWrite_u16(nVerts);

    if (nVerts < kMinIndex16Verts)
    {
        for (int i = 0; i < nIndices; i++)
        {
            unsigned char index = indices[i];
            GDWrite_u8(index);
            if (normals)
            {
                GDWrite_u8(index);
            }
            if (colors)
            {
                GDWrite_u8(index);
            }
            if (texcoords)
            {
                GDWrite_u8(index);
                if (dualTexCoords)
                {
                    GDWrite_u8(index);
                }
            }
        }
    }
    else
    {
        for (int i = 0; i < nIndices; i++)
        {
            unsigned short index = indices[i];
            GDWrite_u16(index);
            if (normals)
            {
                GDWrite_u16(index);
            }
            if (colors)
            {
                GDWrite_u16(index);
            }
            if (texcoords)
            {
                GDWrite_u16(index);
                if (dualTexCoords)
                {
                    GDWrite_u16(index);
                }
            }
        }
    }

    GDPadCurr32();
    GDFlushCurrToMem();
    return gxDL;
}

void* ENgcRenderer::CreateGXDisplayList(EDL* pDL,
                                        _GXPrimitive prim,
                                        int nVerts,
                                        const float*,
                                        const float* texcoords,
                                        const unsigned char* colors,
                                        const signed char* normals,
                                        unsigned int& byteCount,
                                        bool dualTexCoords)
{
    int components = 1;
    if (normals)
    {
        components = 2;
    }
    if (colors)
    {
        components++;
    }
    if (texcoords)
    {
        components++;
        if (dualTexCoords)
        {
            components++;
        }
    }

    int indexSize = 2;
    if (nVerts < kMinIndex16Verts)
    {
        indexSize = 1;
    }

    byteCount = ROUND_UP(nVerts * (components * indexSize) + kDrawCommandSize, 32);
    void* gxDL = pDL->m_allocGroup.m_allocHeap->MallocAlignedWrapper(byteCount, 32, 0, 0);
    pDL->m_allocGroup.m_allocList.AddHead(gxDL);

    EAutoMutex gatekeeper(_ngcCreateGXMutex);
    GDLObj dlObj;
    GDInitGDLObj(&dlObj, gxDL, byteCount);
    GDSetCurrent(&dlObj);
    GDWrite_u8(prim | GX_VTXFMT7);
    GDWrite_u16(nVerts);

    if (nVerts < kMinIndex16Verts)
    {
        for (int i = 0; i < nVerts; i++)
        {
            GDWrite_u8(i);
            if (normals)
            {
                GDWrite_u8(i);
            }
            if (colors)
            {
                GDWrite_u8(i);
            }
            if (texcoords)
            {
                GDWrite_u8(i);
                if (dualTexCoords)
                {
                    GDWrite_u8(i);
                }
            }
        }
    }
    else
    {
        for (int i = 0; i < nVerts; i++)
        {
            GDWrite_u16(i);
            if (normals)
            {
                GDWrite_u16(i);
            }
            if (colors)
            {
                GDWrite_u16(i);
            }
            if (texcoords)
            {
                GDWrite_u16(i);
                if (dualTexCoords)
                {
                    GDWrite_u16(i);
                }
            }
        }
    }

    GDPadCurr32();
    GDFlushCurrToMem();
    return gxDL;
}

void* ENgcRenderer::CreateGXDisplayList(EDL* pDL,
                                        _GXPrimitive prim,
                                        int nVerts,
                                        const short* xyzs,
                                        const short* texcoords,
                                        const unsigned char* colors,
                                        const signed char* normals,
                                        unsigned int& byteCount,
                                        bool dualTexCoords,
                                        bool skinned)
{
    int components = 1;
    if (normals)
    {
        components = 2;
    }
    if (colors)
    {
        components++;
    }
    if (texcoords)
    {
        components++;
        if (dualTexCoords)
        {
            components++;
        }
    }

    int indexSize = 2;
    if (nVerts < kMinIndex16Verts)
    {
        indexSize = 1;
    }

    int skinningFactor = 0;
    if (skinned)
    {
        skinningFactor = 1;
    }

    byteCount = ROUND_UP(nVerts * (skinningFactor + components * indexSize) + kDrawCommandSize, 32);
    void* gxDL = pDL->m_allocGroup.m_allocHeap->MallocAlignedWrapper(byteCount, 32, 0, 0);
    pDL->m_allocGroup.m_allocList.AddHead(gxDL);

    EAutoMutex gatekeeper(_ngcCreateGXMutex);
    GDLObj dlObj;
    GDInitGDLObj(&dlObj, gxDL, byteCount);
    GDSetCurrent(&dlObj);
    GDWrite_u8(prim | GX_VTXFMT6);
    GDWrite_u16(nVerts);

    if (nVerts < kMinIndex16Verts)
    {
        for (int i = 0; i < nVerts; i++)
        {
            if (skinned)
            {
                unsigned char maxWeightIx = xyzs[i * 4 + 3] & 3;
                GDWrite_u8(maxWeightIx * 3);
            }
            GDWrite_u8(i);
            if (normals)
            {
                GDWrite_u8(i);
            }
            if (colors)
            {
                GDWrite_u8(i);
            }
            if (texcoords)
            {
                GDWrite_u8(i);
                if (dualTexCoords)
                {
                    GDWrite_u8(i);
                }
            }
        }
    }
    else
    {
        for (int i = 0; i < nVerts; i++)
        {
            if (skinned)
            {
                unsigned char maxWeightIx = xyzs[i * 4 + 3] & 3;
                GDWrite_u8(maxWeightIx * 3);
            }
            GDWrite_u16(i);
            if (normals)
            {
                GDWrite_u16(i);
            }
            if (colors)
            {
                GDWrite_u16(i);
            }
            if (texcoords)
            {
                GDWrite_u16(i);
                if (dualTexCoords)
                {
                    GDWrite_u16(i);
                }
            }
        }
    }

    GDPadCurr32();
    GDFlushCurrToMem();
    return gxDL;
}

void ENgcRenderer::SetClearColor(const EVec3& color, int alpha, bool clear)
{
    unsigned char* gxcolor = (unsigned char*)&m_clearColor;
    m_clear = clear;
    color.ToU8s(gxcolor);
    gxcolor[3] = clear_alpha;
    m_clearZ = kMaxZ24;
    if (m_isInitialized)
    {
        GXSetCopyClear(m_clearColor, m_clearZ);
    }
}

void* ENgcRenderer::GetExternalFrameBuffer()
{
    if (m_xFrameBuffer == m_xFrameBuffers[0])
    {
        return m_xFrameBuffers[1];
    }
    return m_xFrameBuffers[0];
}

void ENgcRenderer::VIPreRetraceCallback(unsigned long retraceCount)
{
    static unsigned long lastSwap;
    _pSched->m_vblankCount++;

    if (s_frameAvailable)
    {
        if (retraceCount > lastSwap)
        {
            VISetNextFrameBuffer(s_frameXfb);
            VIFlush();
            s_copyMutex.Release();
            s_frameAvailable = false;
            s_frameEvent->Signal();

            _d_retraces = retraceCount - _ngcRenderer.m_lastRetraceCount;
            _pSched->m_frameCount++;
            _ngcRenderer.m_lastRetraceCount = retraceCount;
            _fps = _tvHZ / _d_retraces;
            lastSwap = retraceCount;
        }

        s_missedVBlanks = 0;
    }
    else if (s_missedVBlanks >= 0)
    {
        s_missedVBlanks++;
    }
}

void ENgcRenderer::VIPostRetraceCallback(unsigned long) {}

void ENgcRenderer::BreakPtCallback()
{
    s_frameAvailable = true;
    s_breakPointSet = 0;
    GXDisableBreakPt();
}

void ENgcRenderer::DrawSyncCallback(unsigned short token) { s_lastTokenFromGX = token; }

int ENgcRenderer::GetNumberOfFullScenePasses() { return m_aaImpl.GetNumberOfFullScenePasses(); }

void ENgcRenderer::BeginFullScenePass(int p0) { m_aaImpl.BeginFullScenePass(p0); }

void ENgcRenderer::EndFullScenePass(int p0) { m_aaImpl.EndFullScenePass(p0); }

void ENgcRenderer::InitGX(_GXRenderModeObj* rMode)
{
    unsigned long hi;
    unsigned long lo;
    m_FifoMem = MainHeap()->MallocAlignedWrapper(kGXFifoSize, 32, 0, 0);
    DCInvalidateRange(m_FifoMem, kGXFifoSize);
    m_FifoObj = GXInit(m_FifoMem, kGXFifoSize);
    GXGetFifoLimits(m_FifoObj, &hi, &lo);

    GXSetViewport(0.0f, 0.0f, rMode->fbWidth, rMode->efbHeight, 0.0f, 1.0f);
    GXSetScissor(0, 0, rMode->fbWidth, rMode->efbHeight);
    GXSetZScaleOffset(1.0f, 0.0f);

    float yScale = GXGetYScaleFactor(rMode->efbHeight, rMode->xfbHeight);
    GXSetDispCopyYScale(yScale);
    GXSetDispCopySrc(0, 0, rMode->fbWidth, rMode->efbHeight);
    GXSetDispCopyDst(rMode->fbWidth, rMode->xfbHeight);
    GXSetCopyFilter(rMode->aa, rMode->sample_pattern, GX_TRUE, rMode->vfilter);

    if (rMode->aa)
    {
        GXSetPixelFmt(GX_PF_RGBA565_Z16, GX_ZC_LINEAR);
    }
    else
    {
        GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
    }

    GXSetCullMode(GX_CULL_BACK);
    GXSetDispCopyGamma(GX_GM_1_0);
    GXSetDither(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXLoadPosMtxImm(m_IdentityMtx, GX_PNMTX5);
    GXLoadNrmMtxImm(m_IdentityMtx, GX_PNMTX5);

    InitGXVertexFormats();
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXLoadTexMtxImm(m_IdentityMtx, GX_TEXMTX0, GX_MTX2x4);
    GXSetTevSwapModeTable(GX_TEV_SWAP1, GX_CH_RED, GX_CH_ALPHA, GX_CH_ALPHA, GX_CH_ALPHA);
    GXSetTevSwapModeTable(GX_TEV_SWAP2, GX_CH_BLUE, GX_CH_BLUE, GX_CH_BLUE, GX_CH_ALPHA);

    GXSetBreakPtCallback(BreakPtCallback);
    GXSetDrawSyncCallback(DrawSyncCallback);

    C_MTXOrtho(ENgcRenderStateCache::rectOrthoMtx, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, -1.001f);
    C_MTXOrtho(ENgcRenderStateCache::screenOrthoMtx, 0.0f, m_renderMode.efbHeight, 0.0f, m_renderMode.fbWidth, 0.0f,
               -1.001f);
    PSMTXIdentity(ENgcRenderStateCache::projMtx);
    m_isInitialized = true;
}

void ENgcRenderer::InitGXVertexFormats()
{
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_U16, 0);

    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX2, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX3, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT1, GX_VA_TEX4, GX_TEX_ST, GX_F32, 0);

    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX2, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX3, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX4, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX5, GX_TEX_ST, GX_F32, 0);

    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST, GX_S16, kTexCoordFracBits);
    GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX1, GX_TEX_ST, GX_S16, kTexCoordFracBits);

    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT5, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);

    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX0, GX_TEX_ST, GX_S16, kTexCoordFracBits);
    GXSetVtxAttrFmt(GX_VTXFMT6, GX_VA_TEX1, GX_TEX_ST, GX_S16, kTexCoordFracBits);

    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX0, GX_TEX_ST, GX_F32, kTexCoordFracBits);
    GXSetVtxAttrFmt(GX_VTXFMT7, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);

    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_S8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_F32, kTexCoordFracBits);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_F32, 0);
}

static inline void FillXFB(unsigned char* xfb, unsigned int size)
{
    for (unsigned char* q = xfb; q < xfb + size; q += 4)
    {
        *(unsigned int*)q = kBlackYUYV;
    }
}

bool ENgcRenderer::InitVideo(int& screenx, int& screeny)
{
    _GXRenderModeObj defRenderMode;
    unsigned short verticlePixels;
    if (_iVideoMode == E_VIDEO_MODE_PAL)
    {
        defRenderMode = GXPal528IntDf;
        verticlePixels = 8;
    }
    else
    {
        defRenderMode = ((unsigned int)VIGetScanMode() == VI_SCAN_MODE_PROG) ? GXNtsc480Prog : GXNtsc480IntDf;
        verticlePixels = 16;
    }

    defRenderMode.viWidth = 680;
    defRenderMode.viXOrigin = 20;
    GXAdjustForOverscan(&defRenderMode, &m_renderMode, 0, verticlePixels);
    bool interlaced = (m_renderMode.viTVmode & 1) == 0;

    m_aaImpl.Init();
    screenx = m_renderMode.fbWidth;
    screeny = m_renderMode.efbHeight;
    m_xFBPitch = (unsigned short)ROUND_UP(m_renderMode.fbWidth, 16) * 2;
    m_xFBSize = m_xFBPitch * m_renderMode.xfbHeight;

    for (int i = 0; i < kNumFrameBuffers; i++)
    {
        m_xFrameBuffers[i] = (unsigned char*)MainHeap()->MallocAlignedWrapper(m_xFBSize, 32, 0, 0);
        unsigned char* xfb = m_xFrameBuffers[i];
        FillXFB(xfb, m_xFBSize);
        DCFlushRange(xfb, m_xFBSize);
    }

    m_currentBufferIndex = 0;
    m_xFrameBuffer = m_xFrameBuffers[m_currentBufferIndex];

    InitData();
    VIInit();
    VIConfigure(&m_renderMode);
    VISetBlack(FALSE);

    InitGX(&m_renderMode);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    GXSetCopyClear(m_clearColor, m_clearZ);

    int numOfFullScenePasses = GetNumberOfFullScenePasses();
    for (int i = 0; i < numOfFullScenePasses * 2; i++)
    {
        BeginFullScenePass(i % numOfFullScenePasses);
        EndFullScenePass(i % numOfFullScenePasses);
    }
    GXDrawDone();
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_TRUE);

    VISetNextFrameBuffer(m_xFrameBuffer);
    m_currentBufferIndex = (m_currentBufferIndex + 1) % kNumFrameBuffers;
    m_xFrameBuffer = m_xFrameBuffers[m_currentBufferIndex];
    VIFlush();
    VIWaitForRetrace();
    if (!interlaced)
    {
        VIWaitForRetrace();
    }

    VISetPreRetraceCallback(VIPreRetraceCallback);
    VISetPostRetraceCallback(VIPostRetraceCallback);

    GXSetGPMetric(GX_PERF0_NONE, GX_PERF1_NONE);
    GXCmd1u8(kGXLoadBPReg);
    GXCmd1u32(0x2402C004);
    GXCmd1u8(kGXLoadBPReg);
    GXCmd1u32(0x23000020);
    GXCmd1u8(kGXLoadXFReg);
    GXCmd1u16(0);
    GXCmd1u16(0x1006);
    GXCmd1u32(0x84400);

    GXInitLightSpot(&gBaseDirLightObj, 0.0f, GX_SP_OFF);
    GXInitLightSpot(&gBasePointLightObj, 0.0f, GX_SP_OFF);
    GXInitLightDistAttn(&gBaseDirLightObj, 0.0f, 0.0f, GX_DA_OFF);
    GXInitLightAttnA(&gBasePointLightObj, 1.0f, 0.0f, 0.0f);
    GXInitLightAttnA(&gBasePointLightObj, 1.0f, 0.0f, 0.0f);

    _pGfx->SetWiiWideScreen(SCGetAspectRatio() == 1);
    SetViewport(0.0f, 0.0f, screenx, screeny);
    return true;
}

static inline void SetGXColor(_GXColor& c, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    c.r = r;
    c.g = g;
    c.b = b;
    c.a = a;
}

void ENgcRenderer::InitData()
{
    SetGXColor(m_clearColor, 0, 0, 0, clear_alpha);
    m_clearZ = kMaxZ24;
    m_pc = NULL;
    m_passCount = 0;
    m_tevStagesSetupNeeded = true;
    m_isLightSetupNeeded = true;
    m_material = EMaterial();
    m_fixedAlpha = 1.0f;

    m_dirLights = 0;
    m_pointLights = 0;
    m_lights.amb.vColor = EVec3(0.0f);
    m_lights.dir[0].vColor = EVec3(0.0f);
    m_lights.dir[1].vColor = EVec3(0.0f);
    m_lights.dir[2].vColor = EVec3(0.0f);
    m_lights.dir[0].vDir = EVec3(0.0f);
    m_lights.dir[1].vDir = EVec3(0.0f);
    m_lights.dir[2].vDir = EVec3(0.0f);

    PSMTXIdentity(m_IdentityMtx);
    m_activeTextures = 0;
    m_pCurrentTextures[0] = NULL;
    m_pCurrentTextures[1] = NULL;

    gNGCRenderStateCache.InitToDefaults(m_renderMode.viWidth, m_renderMode.viHeight);
    UpdateLightingEquation();
    m_tevImpl.UpdateTEVStages(m_passCount, m_fixedAlpha, m_overrideColor, m_isUsingShadowTexture);
    m_particles = NULL;
}

void ENgcRenderer::ClearRect(EVec4& rect, EVec4& color)
{
    unsigned char u8color[4];
    rect[0] /= m_renderMode.viWidth;
    rect[2] /= m_renderMode.viWidth;
    rect[1] /= m_renderMode.viHeight;
    rect[3] /= m_renderMode.viHeight;
    color.ToU8s(u8color);

    gNGCRenderStateCache.SaveViewportState();
    gNGCRenderStateCache.SaveState();
    gNGCRenderStateCache.SetViewportAndScissor(m_renderMode.viWidth, m_renderMode.viHeight);
    gNGCRenderStateCache.SetZMode(0, GX_ALWAYS, 1);
    gNGCRenderStateCache.SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    SetLightingOff();
    m_isLightSetupNeeded = true;

    gNGCRenderStateCache.SetChanCtrl(GX_COLOR0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    gNGCRenderStateCache.SetChanCtrl(GX_ALPHA0, 0, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
    gNGCRenderStateCache.texGens = 0;
    gNGCRenderStateCache.SetNumTevStages(1);
    gNGCRenderStateCache.SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    gNGCRenderStateCache.SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
    gNGCRenderStateCache.SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    gNGCRenderStateCache.SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    gNGCRenderStateCache.SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);

    gNGCRenderStateCache.SetProjectionType(E_NGCRS_PROJRECT);
    gNGCRenderStateCache.currentMtx = GX_PNMTX5;
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.Apply(false);

    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
    GXPosition3f32(rect[0], rect[1], gNGCRenderStateCache.viewport.farz);
    GXColor4u8(u8color[0], u8color[1], u8color[2], u8color[3]);
    GXPosition3f32(rect[0], rect[3], gNGCRenderStateCache.viewport.farz);
    GXColor4u8(u8color[0], u8color[1], u8color[2], u8color[3]);
    GXPosition3f32(rect[2], rect[3], gNGCRenderStateCache.viewport.farz);
    GXColor4u8(u8color[0], u8color[1], u8color[2], u8color[3]);
    GXPosition3f32(rect[2], rect[1], gNGCRenderStateCache.viewport.farz);
    GXColor4u8(u8color[0], u8color[1], u8color[2], u8color[3]);

    gNGCRenderStateCache.RestoreViewportState();
    gNGCRenderStateCache.RestoreState();
    gNGCRenderStateCache.SetProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
}

void ENgcRenderer::EndFrame(ENgcRendCommand* pCmd)
{
    EEvent* event = (EEvent*)pCmd->pData;
    gNGCRenderStateCache.SaveState();
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    gNGCRenderStateCache.SetZMode(GX_TRUE, GX_ALWAYS, GX_TRUE);
    gNGCRenderStateCache.Apply(false);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);

    void* fifoRead = NULL;
    void* fifoWrite = NULL;
    s_copyMutex.Acquire(ESyncObject::kWaitForever);
    s_frameEvent = event;
    s_frameXfb = m_xFrameBuffer;
    m_aaImpl.EndFrame();
    GXFlush();

    GXFifoObj fifo;
    GXGetCPUFifo(&fifo);
    GXGetFifoPtrs(&fifo, &fifoRead, &fifoWrite);
    unsigned char restore = OSDisableInterrupts() != 0;
    GXEnableBreakPt(fifoWrite);
    s_breakPointSet = 1;
    OSRestoreInterrupts(restore);

    m_currentBufferIndex = (m_currentBufferIndex + 1) % kNumFrameBuffers;
    m_xFrameBuffer = m_xFrameBuffers[m_currentBufferIndex];

    gNGCRenderStateCache.RestoreState();
    m_tevStagesSetupNeeded = true;
    m_isLightSetupNeeded = true;
}

static inline void ScaleColorToGX(_GXColor& out, const float* a, const float* b)
{
    for (int c = 2; c >= 0; c--)
    {
        float f = 255.0f * a[c] * b[c];
        f = f < 0.0f ? 0.0f : f > 255.0f ? 255.0f : f;
        OSf32tou8(&f, &(&out.r)[c]);
    }
}

void ENgcRenderer::UpdateLightingEquation()
{
    _GXColor shadowColor;
    _GXColor ambient;
    int lightCount;
    _GXLightObj lightObj;
    Vec dirVec;
    Vec posVec;

    if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_SHADOW)
    {
        shadowColor.r = m_shadowAlpha;
        shadowColor.g = m_shadowAlpha;
        shadowColor.b = m_shadowAlpha;
        shadowColor.a = 0xFF;
        gNGCRenderStateCache.SetChanCtrl(GX_COLOR0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        gNGCRenderStateCache.SetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
        gNGCRenderStateCache.SetAmbientColor(shadowColor);
        gNGCRenderStateCache.SetMaterialColor(shadowColor);
        gNGCRenderStateCache.rasterModes |= E_RASTER_ALPHABLEND;
        return;
    }

    if (!(gNGCRenderStateCache.geometryModes & E_GEOMETRY_LIGHTING))
    {
        gNGCRenderStateCache.SetChanCtrl(GX_COLOR0, 0, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        gNGCRenderStateCache.SetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_VTX, 0, GX_DF_CLAMP, GX_AF_NONE);
        gNGCRenderStateCache.SetAmbientColor(_gxWhite);
        gNGCRenderStateCache.SetMaterialColor(_gxWhite);
        return;
    }

    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    ScaleColorToGX(ambient, &m_material.vAmbientColor.x, &m_lights.amb.vColor.x);
    ambient.a = 0xFF;
    lightCount = 0;
    gNGCRenderStateCache.SetAmbientColor(ambient);
    unsigned int mask = 0;
    gNGCRenderStateCache.SetMaterialColor(_gxWhite);

    lightObj = gBaseDirLightObj;
    int i;
    for (i = 0; i < m_dirLights; i++)
    {
        PSMTXMultVec(m_ViewInvXpose, (Vec*)&m_lights.dir[i].vDir, &dirVec);
        if (PSVECMag(&dirVec) > 0.0f)
        {
            PSVECNormalize(&dirVec, &dirVec);
        }
        PSVECScale(&dirVec, &posVec, -kDirLightDistance);

        _GXColor gxColor;
        ScaleColorToGX(gxColor, &m_material.vDiffuseColor.x, &m_lights.dir[i].vColor.x);
        gxColor.a = 0xFF;

        GXInitLightColor(&lightObj, gxColor);
        GXInitLightPos(&lightObj, posVec.x, posVec.y, posVec.z);
        GXInitLightDir(&lightObj, dirVec.x, dirVec.y, dirVec.z);
        gNGCRenderStateCache.SetLight(lightCount, lightObj);
        mask |= 1 << lightCount;
        lightCount++;
    }

    lightObj = gBasePointLightObj;
    for (i = 0; i < m_pointLights; i++)
    {
        float r = m_lights.point[i].radius;
        if (r < 0.01f)
        {
            continue;
        }

        if (m_lights.point[i].vColor.x < 0.1f && m_lights.point[i].vColor.y < 0.1f && m_lights.point[i].vColor.z < 0.1f)
        {
            continue;
        }

        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, (Vec*)&m_lights.point[i].vPos, &posVec);
        GXInitLightPos(&lightObj, posVec.x, posVec.y, posVec.z);

        _GXColor gxColor;
        ScaleColorToGX(gxColor, &m_material.vDiffuseColor.x, &m_lights.point[i].vColor.x);
        gxColor.a = 0xFF;
        GXInitLightColor(&lightObj, gxColor);

        float k2 = 2.0f / (r * r);
        GXInitLightAttnK(&lightObj, 0.8f, 0.0f, k2);
        gNGCRenderStateCache.SetLight(lightCount, lightObj);
        mask |= 1 << lightCount;
        lightCount++;
    }

    gNGCRenderStateCache.SetChanCtrl(GX_COLOR0, 1, GX_SRC_REG, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_SPOT);
    if (_globals.Cheats.m_UseWiiVertexIntensity && m_usesVertexIntensity)
    {
        gNGCRenderStateCache.SetChanCtrl(GX_ALPHA0, 1, GX_SRC_REG, GX_SRC_VTX, mask, GX_DF_CLAMP, GX_AF_SPOT);
        return;
    }

    gNGCRenderStateCache.SetChanCtrl(GX_ALPHA0, 1, GX_SRC_REG, GX_SRC_REG, mask, GX_DF_CLAMP, GX_AF_SPOT);
}

void ENgcRenderer::SetLightingOff()
{
    if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_LIGHTING)
    {
        m_isLightSetupNeeded = true;
        gNGCRenderStateCache.geometryModes &= ~E_GEOMETRY_LIGHTING;
    }
}

void ENgcRenderer::Execute(EDLEntry* pe)
{
    m_pc = pe;
    m_done = false;
    do
    {
        EDLEntry* pCurrentEntry = m_pc;
        unsigned int command = ((EDLEntryCommandU32*)pCurrentEntry)->command;
        m_pc = pCurrentEntry + 1;
        if (command >= kNumDLCommands)
        {
            break;
        }

        (this->*m_jumpTable[command])(pCurrentEntry);
    } while (!m_done);

    if (m_nSyncPerEntity > 0)
    {
        GXDrawDone();
    }
}

#pragma push
#pragma auto_inline off
void ReflectionCoord(const Vec&, const Vec&, float (*)[4], Vec& tc)
{
    tc.x = 0.5f;
    tc.y = 0.5f;
    tc.z = 1.0f;
}
#pragma pop

void ENgcRenderer::TriStrip(EDLEntry* pe)
{
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)pe;
    TriStrip((const EGEVert*)p->dw[0], p->dn[0]);
}

void ENgcRenderer::TriStrip(const EGEVert* verts, int nVerts)
{
    UpdateDrawState();
    if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_UNKNOWN6)
    {
        return;
    }

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);

    if (m_hasReflection)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
        gNGCRenderStateCache.Apply(false);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            GXPosition3f32(verts[i].vModel[0], verts[i].vModel[1], verts[i].vModel[2]);
            GXNormal3s8(verts[i].normal[0], verts[i].normal[1], verts[i].normal[2]);
            GXColor4u8(verts[i].color[0], verts[i].color[1], verts[i].color[2], verts[i].color[3]);
            GXTexCoord2f32(verts[i].tc.x, verts[i].tc.y);

            Vec tc;
            Vec p = { verts[i].vModel[0], verts[i].vModel[1], verts[i].vModel[2] };
            Vec n = { verts[i].normal[0], verts[i].normal[1], verts[i].normal[2] };
            ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);
            GXTexCoord2f32(tc.x, tc.y);
        }
        return;
    }

    gNGCRenderStateCache.Apply(false);
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, nVerts);
    for (int i = 0; i < nVerts; i++)
    {
        GXPosition3f32(verts[i].vModel[0], verts[i].vModel[1], verts[i].vModel[2]);
        GXNormal3s8(verts[i].normal[0], verts[i].normal[1], verts[i].normal[2]);
        GXColor4u8(verts[i].color[0], verts[i].color[1], verts[i].color[2], verts[i].color[3]);
        GXTexCoord2f32(verts[i].tc.x, verts[i].tc.y);
    }
}

static inline void GXNormal3s8(const Vec& v)
{
    signed char x = v.x;
    signed char y = v.y;
    signed char z = v.z;
    GXNormal3s8(x, y, z);
}

void ENgcRenderer::WeightedBlend(_GXPrimitive prim,
                                 int nVerts,
                                 const float* pos,
                                 const signed char* normals,
                                 const float* tcs,
                                 const unsigned char* colors,
                                 const unsigned char* weights,
                                 bool dualTexCoords)
{
    static int numWeights[4];
    Vec v;
    Vec n;
    Vec outPos;
    Vec outNorm;

    GXBegin(prim, GX_VTXFMT7, nVerts);
    for (int i = 0; i < nVerts; i++)
    {
        v.x = pos[0];
        v.y = pos[1];
        v.z = pos[2];
        outPos.x = outPos.y = outPos.z = 0.0f;
        if (normals)
        {
            n.x = normals[0];
            n.y = normals[1];
            n.z = normals[2];
            outNorm.x = outNorm.y = outNorm.z = 0.0f;
        }

        for (int cm = 0; cm < E_NGCRS_NUM_MODEL_MATRICES; cm++)
        {
            unsigned int weight = weights[cm];
            int weightsUsed = 0;
            if (weight)
            {
                Vec vecWeight;
                Vec vecWeightN;
                weightsUsed = 1;
                float fweight = weight / 255.0f;
                PSMTXMultVec(gNGCRenderStateCache.modelMatrix[cm], &v, &vecWeight);
                PSVECScale(&vecWeight, &vecWeight, fweight);
                PSVECAdd(&outPos, &vecWeight, &outPos);
                if (normals)
                {
                    PSMTXMultVecSR(gNGCRenderStateCache.modelMatrix[cm], &n, &vecWeightN);
                    PSVECScale(&vecWeightN, &vecWeightN, fweight);
                    PSVECAdd(&outNorm, &vecWeightN, &outNorm);
                }
            }
            numWeights[weightsUsed]++;
        }

        pos += 4;
        weights += 4;
        GXPosition3f32(outPos.x, outPos.y, outPos.z);
        if (normals)
        {
            if (PSVECMag(&outNorm) != 0.0f)
            {
                PSVECNormalize(&outNorm, &outNorm);
                PSVECScale(&outNorm, &outNorm, 127.0f);
            }
            normals += 4;
            GXNormal3s8(outNorm);
        }
        if (colors)
        {
            GXColor4u8(colors[0], colors[1], colors[2], colors[3]);
            colors += 4;
        }
        if (tcs)
        {
            GXTexCoord2f32(tcs[0], tcs[1]);
            tcs += dualTexCoords ? 4 : 2;
        }
    }
}

void ENgcRenderer::TriStripPacked(EDLEntry* pe)
{
    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    float* xyzs = (float*)*p32++;
    float* texcoords = (float*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* weights = (unsigned char*)*p32++;
    unsigned char* pCallDL = (unsigned char*)*p32++;
    TriStripPacked(((EDLEntryCommandU16andU32*)pe)->dw[0], xyzs, texcoords, colors, normals, weights, pCallDL,
                   ((EDLEntryCommandU16andU32*)pe)->db[0]);
}

void ENgcRenderer::TriStripPacked(int nVerts,
                                  const float* pos,
                                  const float* texcoords,
                                  const unsigned char* colors,
                                  const signed char* normals,
                                  const unsigned char* weights,
                                  const unsigned char* pCallDL,
                                  bool dualTexCoords)
{
    UpdateDrawState();
    _GXAttrType type = nVerts < kMinIndex16Verts ? GX_INDEX8 : GX_INDEX16;
    if (!pCallDL)
    {
        type = GX_DIRECT;
    }

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, type);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, type);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, type);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, type);
        if (m_shaderUses2ndUV)
        {
            if (dualTexCoords)
            {
                gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, type);
            }
            else
            {
                m_shaderUses2ndUV = false;
            }
        }
    }

    if (weights && !pCallDL)
    {
        gNGCRenderStateCache.Apply(true);
        WeightedBlend(GX_TRIANGLESTRIP, nVerts, pos, normals, texcoords, colors, weights, dualTexCoords);
    }
    else if (!pCallDL)
    {
        if (m_hasReflection && normals && texcoords)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
            gNGCRenderStateCache.Apply(false);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT7, nVerts);

            const float* pPos = pos;
            const signed char* pNormals = normals;
            const unsigned char* pColors = colors;
            const float* pTexcoords = texcoords;
            for (int i = 0; i < nVerts; i++)
            {
                Vec tc;
                Vec p;
                Vec n;
                GXPosition3f32(pPos[0], pPos[1], pPos[2]);
                GXNormal3s8(pNormals[0], pNormals[1], pNormals[2]);

                p.x = pPos[0];
                p.y = pPos[1];
                p.z = pPos[2];
                n.x = pNormals[0];
                n.y = pNormals[1];
                n.z = pNormals[2];
                ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);

                if (pColors)
                {
                    GXColor4u8(pColors[0], pColors[1], pColors[2], pColors[3]);
                    pColors += 4;
                }
                pPos += 4;
                pNormals += 4;
                if (pTexcoords)
                {
                    GXTexCoord2f32(pTexcoords[0], pTexcoords[1]);
                    pTexcoords += 2;
                    if (dualTexCoords)
                    {
                        pTexcoords += 2;
                    }
                }

                GXTexCoord2f32(tc.x, tc.y);
            }
        }
        else
        {
            gNGCRenderStateCache.Apply(false);
            GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT7, nVerts);

            const float* pPos = pos;
            const signed char* pNormals = normals;
            const unsigned char* pColors = colors;
            const float* pTexcoords = texcoords;
            for (int i = 0; i < nVerts; i++)
            {
                GXPosition3f32(pPos[0], pPos[1], pPos[2]);
                pPos += 4;
                if (pNormals)
                {
                    GXNormal3s8(pNormals[0], pNormals[1], pNormals[2]);
                    pNormals += 4;
                }
                if (pColors)
                {
                    GXColor4u8(pColors[0], pColors[1], pColors[2], pColors[3]);
                    pColors += 4;
                }
                if (pTexcoords)
                {
                    GXTexCoord2f32(pTexcoords[0], pTexcoords[1]);
                    if (m_shaderUses2ndUV)
                    {
                        GXTexCoord2f32(pTexcoords[2], pTexcoords[3]);
                    }
                    pTexcoords += dualTexCoords ? 4 : 2;
                }
            }
        }
    }
    else
    {
        GXSetArray(GX_VA_POS, pos, 16);
        if (normals)
        {
            GXSetArray(GX_VA_NRM, normals, 4);
        }
        if (colors)
        {
            GXSetArray(GX_VA_CLR0, colors, 4);
        }
        if (texcoords)
        {
            GXSetArray(GX_VA_TEX0, texcoords, (dualTexCoords ? 2 : 1) * 8);
        }

        if (m_hasReflection && normals && texcoords)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
            gNGCRenderStateCache.Apply(false);

            if (nVerts > kMinIndex16Verts - 1)
            {
                unsigned short* baseptr = (unsigned short*)(pCallDL + kDrawCommandSize);
                GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT7, nVerts);
                for (int i = 0; i < nVerts; i++)
                {
                    Vec tc;
                    Vec p;
                    Vec n;
                    int c0;

                    int p0 = baseptr[0];
                    GXPosition1x16(p0);
                    int n0 = baseptr[1];
                    baseptr += 2;
                    GXNormal1x16(n0);
                    if (colors)
                    {
                        c0 = baseptr[0];
                        baseptr++;
                        GXColor1x16(c0);
                    }
                    if (texcoords)
                    {
                        int t0 = baseptr[0];
                        baseptr++;
                        GXTexCoord1x16(t0);
                        if (dualTexCoords)
                        {
                            baseptr++;
                        }
                    }

                    p.x = pos[p0 * 4 + 0];
                    p.y = pos[p0 * 4 + 1];
                    p.z = pos[p0 * 4 + 2];
                    n.x = normals[n0 * 4 + 0];
                    n.y = normals[n0 * 4 + 1];
                    n.z = normals[n0 * 4 + 2];
                    ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);
                    GXTexCoord2f32(tc.x, tc.y);
                }
            }
            else
            {
                unsigned char* baseptr = (unsigned char*)(pCallDL + kDrawCommandSize);
                GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT7, nVerts);
                for (int i = 0; i < nVerts; i++)
                {
                    Vec tc;
                    Vec p;
                    Vec n;

                    int p0 = baseptr[0];
                    GXPosition1x8(p0);
                    int n0 = baseptr[1];
                    baseptr += 2;
                    GXNormal1x8(n0);
                    if (colors)
                    {
                        int c0 = *baseptr++;
                        GXColor1x8(c0);
                    }
                    if (texcoords)
                    {
                        int t0 = *baseptr++;
                        GXTexCoord1x8(t0);
                        if (dualTexCoords)
                        {
                            baseptr++;
                        }
                    }

                    p.x = pos[p0 * 4 + 0];
                    p.y = pos[p0 * 4 + 1];
                    p.z = pos[p0 * 4 + 2];
                    n.x = normals[n0 * 4 + 0];
                    n.y = normals[n0 * 4 + 1];
                    n.z = normals[n0 * 4 + 2];
                    ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);
                    GXTexCoord2f32(tc.x, tc.y);
                }
            }
        }
        else
        {
            if (dualTexCoords)
            {
                GXSetArray(GX_VA_TEX1, texcoords + 2, 16);
                gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, type);
            }
            gNGCRenderStateCache.Apply(false);
            GXCallDisplayList((void*)pCallDL, (unsigned int)weights);
        }
    }

    m_pc += 3;
}

void ENgcRenderer::TriStripPackedInt(EDLEntry* pe)
{
    UpdateDrawState();
    int nVerts = ((EDLEntryCommandU16andU32*)pe)->dn[0];
    unsigned int dlSize = ((EDLEntryCommandU16andU32*)pe)->dw[0];
    unsigned char flags = ((EDLEntryCommandU16andU32*)pe)->db[0];
    bool dualTexCoords = (flags & E_DL_DUAL_TEXCOORDS) != 0;
    bool skinned = (flags & E_DL_SKINNED) != 0;
    int tcStride = dualTexCoords ? 4 : 2;

    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    signed short* pos = (signed short*)*p32++;
    signed short* texcoords = (signed short*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* weights = (unsigned char*)*p32++;
    unsigned char numWeightMatrices = *p32++;
    unsigned char* pCallDL = (unsigned char*)*p32++;

    bool cpuSkin = numWeightMatrices > 1 && _globals.Cheats.m_UseCPUSmoothSkins;
    _GXAttrType type = nVerts < kMinIndex16Verts ? GX_INDEX8 : GX_INDEX16;
    if (!pCallDL || (weights && cpuSkin))
    {
        type = GX_DIRECT;
    }

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, type);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, type);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, type);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, type);
    }

    if (weights && (!pCallDL || cpuSkin))
    {
        WeightedBlendInt(GX_TRIANGLESTRIP, nVerts, pos, normals, texcoords, colors, weights, dualTexCoords);
    }
    else if (pCallDL)
    {
        GXSetArray(GX_VA_POS, pos, 8);
        if (normals)
        {
            GXSetArray(GX_VA_NRM, normals, 4);
        }
        if (colors)
        {
            GXSetArray(GX_VA_CLR0, colors, 4);
        }
        if (texcoords)
        {
            GXSetArray(GX_VA_TEX0, texcoords, (dualTexCoords ? 2 : 1) * 4);
        }

        if (m_hasReflection && normals && texcoords && !skinned)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
            gNGCRenderStateCache.Apply(false);

            if (nVerts > kMinIndex16Verts - 1)
            {
                unsigned short* baseptr = (unsigned short*)(pCallDL + kDrawCommandSize);
                GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, nVerts);
                for (int i = 0; i < nVerts; i++)
                {
                    int p0 = *baseptr++;
                    GXPosition1x16(p0);
                    int n0 = *baseptr++;
                    GXNormal1x16(n0);
                    if (colors)
                    {
                        int c0 = baseptr[0];
                        baseptr++;
                        GXColor1x16(c0);
                    }
                    if (texcoords)
                    {
                        int t0 = baseptr[0];
                        baseptr++;
                        GXTexCoord1x16(t0);
                        if (dualTexCoords)
                        {
                            baseptr++;
                        }
                    }

                    Vec p;
                    Vec n;
                    Vec tc;
                    p0 *= 4;
                    n0 *= 4;
                    OSs16tof32(&pos[p0 + 0], &p.x);
                    OSs16tof32(&pos[p0 + 1], &p.y);
                    OSs16tof32(&pos[p0 + 2], &p.z);
                    OSs8tof32(&normals[n0 + 0], &n.x);
                    OSs8tof32(&normals[n0 + 1], &n.y);
                    OSs8tof32(&normals[n0 + 2], &n.z);
                    ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);

                    tc.x *= (float)(1 << kTexCoordFracBits);
                    tc.x += tc.x < 0.0f ? -0.5f : 0.5f;
                    tc.y *= (float)(1 << kTexCoordFracBits);
                    tc.y += tc.y < 0.0f ? -0.5f : 0.5f;
                    signed short u;
                    signed short v;
                    OSf32tos16(&tc.x, &u);
                    OSf32tos16(&tc.y, &v);
                    GXTexCoord2s16(u, v);
                }
            }
            else
            {
                unsigned char* baseptr = pCallDL + kDrawCommandSize;
                GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, nVerts);
                for (int i = 0; i < nVerts; i++)
                {
                    int p0 = *baseptr++;
                    GXPosition1x8(p0);
                    int n0 = *baseptr++;
                    GXNormal1x8(n0);
                    if (colors)
                    {
                        int c0 = baseptr[0];
                        baseptr++;
                        GXColor1x8(c0);
                    }
                    if (texcoords)
                    {
                        int t0 = baseptr[0];
                        baseptr++;
                        GXTexCoord1x8(t0);
                        if (dualTexCoords)
                        {
                            baseptr++;
                        }
                    }

                    Vec p;
                    Vec n;
                    Vec tc;
                    p0 *= 4;
                    n0 *= 4;
                    OSs16tof32(&pos[p0 + 0], &p.x);
                    OSs16tof32(&pos[p0 + 1], &p.y);
                    OSs16tof32(&pos[p0 + 2], &p.z);
                    OSs8tof32(&normals[n0 + 0], &n.x);
                    OSs8tof32(&normals[n0 + 1], &n.y);
                    OSs8tof32(&normals[n0 + 2], &n.z);
                    ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);

                    tc.x *= (float)(1 << kTexCoordFracBits);
                    tc.x += tc.x < 0.0f ? -0.5f : 0.5f;
                    tc.y *= (float)(1 << kTexCoordFracBits);
                    tc.y += tc.y < 0.0f ? -0.5f : 0.5f;
                    signed short u;
                    signed short v;
                    OSf32tos16(&tc.x, &u);
                    OSf32tos16(&tc.y, &v);
                    GXTexCoord2s16(u, v);
                }
            }
        }
        else
        {
            if (dualTexCoords)
            {
                GXSetArray(GX_VA_TEX1, texcoords + 2, 8);
                gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, type);
            }
            if (skinned)
            {
                gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_DIRECT);
            }
            gNGCRenderStateCache.Apply(skinned);
            GXCallDisplayList(pCallDL, dlSize);
        }

        m_pc += 4;
        return;
    }
    else if (m_hasReflection && normals && texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
        gNGCRenderStateCache.Apply(false);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, nVerts);

        signed short* pPos = pos;
        signed char* pNormals = normals;
        unsigned int* pColors = (unsigned int*)colors;
        signed short* pTexcoords = texcoords;
        for (int i = 0; i < nVerts; i++)
        {
            Vec p;
            Vec n;
            Vec tc;
            GXPosition3s16(pPos[0], pPos[1], pPos[2]);
            GXNormal3s8(pNormals[0], pNormals[1], pNormals[2]);
            if (pColors)
            {
                GXColor1u32(pColors[0]);
                pColors++;
            }
            GXTexCoord2s16(pTexcoords[0], pTexcoords[1]);
            pTexcoords += tcStride;

            OSs16tof32(&pPos[0], &p.x);
            OSs16tof32(&pPos[1], &p.y);
            OSs16tof32(&pPos[2], &p.z);
            OSs8tof32(&pNormals[0], &n.x);
            OSs8tof32(&pNormals[1], &n.y);
            OSs8tof32(&pNormals[2], &n.z);
            ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);

            tc.x *= (float)(1 << kTexCoordFracBits);
            tc.x += tc.x < 0.0f ? -0.5f : 0.5f;
            tc.y *= (float)(1 << kTexCoordFracBits);
            tc.y += tc.y < 0.0f ? -0.5f : 0.5f;
            signed short u;
            signed short v;
            OSf32tos16(&tc.x, &u);
            OSf32tos16(&tc.y, &v);
            GXTexCoord2s16(u, v);

            pPos += 4;
            pNormals += 4;
        }
    }
    else
    {
        signed short* pPos = pos;
        signed char* pNormals = normals;
        unsigned int* pColors = (unsigned int*)colors;
        signed short* pTexcoords = texcoords;

        if (m_shaderUses2ndUV)
        {
            if (dualTexCoords)
            {
                gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
            }
            else
            {
                m_shaderUses2ndUV = false;
            }
        }

        gNGCRenderStateCache.Apply(false);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            GXPosition3s16(pPos[0], pPos[1], pPos[2]);
            pPos += 4;
            if (pNormals)
            {
                GXNormal3s8(pNormals[0], pNormals[1], pNormals[2]);
                pNormals += 4;
            }
            if (pColors)
            {
                GXColor1u32(pColors[0]);
                pColors++;
            }
            if (pTexcoords)
            {
                GXTexCoord2s16(pTexcoords[0], pTexcoords[1]);
                if (m_shaderUses2ndUV)
                {
                    GXTexCoord2s16(pTexcoords[2], pTexcoords[3]);
                }
                pTexcoords += tcStride;
            }
        }
    }

    m_pc += 4;
}

void ENgcRenderer::LineList(EDLEntry* pe)
{
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)pe;
    LineList((const EGEVert*)p->dw[0], p->dn[0]);
}

void ENgcRenderer::LineList(const EGEVert* verts, int nVerts)
{
    UpdateDrawState();
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.Apply(false);

    GXBegin(GX_LINES, GX_VTXFMT2, nVerts);
    for (int i = 0; i < nVerts; i++)
    {
        GXPosition3f32(verts[i].vModel[0], verts[i].vModel[1], verts[i].vModel[2]);
        GXColor4u8(verts[i].color[0], verts[i].color[1], verts[i].color[2], verts[i].color[3]);
    }
}

void ENgcRenderer::DisplayList(EDLEntry* pe)
{
    m_callStack[m_callStackPos++] = m_pc;
    m_currentDL = (EDL*)((EDLEntryCommandU32*)pe)->dw[0];
    m_pc = m_currentDL->m_pStart;
}

void ENgcRenderer::Goto(EDLEntry* pe) { m_pc = (EDLEntry*)((EDLEntryCommandU32*)pe)->dw[0]; }

void ENgcRenderer::End(EDLEntry*)
{
    if (m_callStackPos)
    {
        m_pc = m_callStack[--m_callStackPos];
    }
    else
    {
        m_done = true;
    }
}

void ENgcRenderer::SaveState(EDLEntry*) { gNGCRenderStateCache.SaveState(); }

void ENgcRenderer::RestoreState(EDLEntry*) { gNGCRenderStateCache.RestoreState(); }

void ENgcRenderer::Viewport(EDLEntry* pe)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }

    EViewport* pVp = (EViewport*)((EDLEntryCommandU32*)pe)->dw[0];
    float left = -1.0f * pVp->vScale.x + pVp->vOffset.x;
    float top = pVp->vScale.y + pVp->vOffset.y;
    float right = pVp->vScale.x + pVp->vOffset.x;
    float bottom = -1.0f * pVp->vScale.y + pVp->vOffset.y;
    float w = right - left;
    float h = bottom - top;
    SetViewport(left, top, w, h);
}

void ENgcRenderer::SetViewport(float left, float top, float width, float height)
{
    gNGCRenderStateCache.viewport.left = left;
    gNGCRenderStateCache.viewport.top = top;
    gNGCRenderStateCache.viewport.width = width;
    gNGCRenderStateCache.viewport.height = height;
    gNGCRenderStateCache.viewport.nearz = 0.0f;
    gNGCRenderStateCache.viewport.farz = 1.0f;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT;
}

void ENgcRenderer::ClipRect(EDLEntry*)
{
    static bool singleOutput = true;
    m_pc += 2;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::Scissor(EDLEntry* pEntry)
{
    TRect<float>* frect = (TRect<float>*)((EDLEntryCommandU32*)pEntry)->dw[0];
    float w = frect->Width() + 2.0f;
    float h = frect->Height() + 2.0f;
    gNGCRenderStateCache.scissor.left = frect->left;
    gNGCRenderStateCache.scissor.top = frect->top;
    gNGCRenderStateCache.scissor.width = w < 0.0f ? 0 : (unsigned int)w;
    gNGCRenderStateCache.scissor.height = h < 0.0f ? 0 : (unsigned int)h;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_SCISSOR;
}

void ENgcRenderer::ModelMatrices(EDLEntry* pe)
{
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)pe;
    ModelMatrices((const EMat4*)p->dw[0], p->db[0]);
}

void ENgcRenderer::ModelMatrices(const EMat4* pMatrices, int count)
{
    m_modelMatrixCount = count;
    int numIt = count * sizeof(EMat4) / sizeof(unsigned long long);
    const unsigned long long* src = (const unsigned long long*)pMatrices;
    unsigned long long* dst = (unsigned long long*)m_modelMatrixList;
    if (src && dst)
    {
        for (int i = 0; i < numIt; i++)
        {
            *dst++ = *src++;
        }
    }
}

void ENgcRenderer::ModelMatrixIndex(int slot, int index)
{
    switch (index)
    {
        case E_MODELMATRIX_IDENTITY:
        case E_MODELMATRIX_UNSET:
            PSMTXIdentity(gNGCRenderStateCache.modelMatrix[slot]);
            gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_MODELMATRIX;
            break;

        default:
        {
            gNGCRenderStateCache.modelMatrix[slot][0][0] = m_modelMatrixList[index].d[0][0];
            gNGCRenderStateCache.modelMatrix[slot][0][1] = m_modelMatrixList[index].d[1][0];
            gNGCRenderStateCache.modelMatrix[slot][0][2] = m_modelMatrixList[index].d[2][0];
            gNGCRenderStateCache.modelMatrix[slot][0][3] = m_modelMatrixList[index].d[3][0];
            gNGCRenderStateCache.modelMatrix[slot][1][0] = m_modelMatrixList[index].d[0][1];
            gNGCRenderStateCache.modelMatrix[slot][1][1] = m_modelMatrixList[index].d[1][1];
            gNGCRenderStateCache.modelMatrix[slot][1][2] = m_modelMatrixList[index].d[2][1];
            gNGCRenderStateCache.modelMatrix[slot][1][3] = m_modelMatrixList[index].d[3][1];
            gNGCRenderStateCache.modelMatrix[slot][2][0] = m_modelMatrixList[index].d[0][2];
            gNGCRenderStateCache.modelMatrix[slot][2][1] = m_modelMatrixList[index].d[1][2];
            gNGCRenderStateCache.modelMatrix[slot][2][2] = m_modelMatrixList[index].d[2][2];
            gNGCRenderStateCache.modelMatrix[slot][2][3] = m_modelMatrixList[index].d[3][2];
            gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_MODELMATRIX;
            break;
        }
    }
}

void ENgcRenderer::ModelMatrixIndices(EDLEntry* pe)
{
    EDLEntryCommandU8* p = (EDLEntryCommandU8*)pe;
    for (int i = 0; i < E_NGCRS_NUM_MODEL_MATRICES; i++)
    {
        int index = p->db2[i];
        switch (index)
        {
            case E_MODELMATRIX_IDENTITY:
            case E_MODELMATRIX_UNSET:
                PSMTXIdentity(gNGCRenderStateCache.modelMatrix[i]);
                gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_MODELMATRIX;
                break;

            default:
                gNGCRenderStateCache.modelMatrix[i][0][0] = m_modelMatrixList[index].d[0][0];
                gNGCRenderStateCache.modelMatrix[i][0][1] = m_modelMatrixList[index].d[1][0];
                gNGCRenderStateCache.modelMatrix[i][0][2] = m_modelMatrixList[index].d[2][0];
                gNGCRenderStateCache.modelMatrix[i][0][3] = m_modelMatrixList[index].d[3][0];
                gNGCRenderStateCache.modelMatrix[i][1][0] = m_modelMatrixList[index].d[0][1];
                gNGCRenderStateCache.modelMatrix[i][1][1] = m_modelMatrixList[index].d[1][1];
                gNGCRenderStateCache.modelMatrix[i][1][2] = m_modelMatrixList[index].d[2][1];
                gNGCRenderStateCache.modelMatrix[i][1][3] = m_modelMatrixList[index].d[3][1];
                gNGCRenderStateCache.modelMatrix[i][2][0] = m_modelMatrixList[index].d[0][2];
                gNGCRenderStateCache.modelMatrix[i][2][1] = m_modelMatrixList[index].d[1][2];
                gNGCRenderStateCache.modelMatrix[i][2][2] = m_modelMatrixList[index].d[2][2];
                gNGCRenderStateCache.modelMatrix[i][2][3] = m_modelMatrixList[index].d[3][2];
                gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_MODELMATRIX;
                break;
        }
    }
}

void ENgcRenderer::ViewMatrix(EDLEntry* pe)
{
    EMat4* pmView = (EMat4*)((EDLEntryCommandU32*)pe)->dw[0];
    gNGCRenderStateCache.viewMatrix[0][0] = pmView->d[0][0];
    gNGCRenderStateCache.viewMatrix[0][1] = pmView->d[1][0];
    gNGCRenderStateCache.viewMatrix[0][2] = pmView->d[2][0];
    gNGCRenderStateCache.viewMatrix[0][3] = pmView->d[3][0];
    gNGCRenderStateCache.viewMatrix[1][0] = pmView->d[0][1];
    gNGCRenderStateCache.viewMatrix[1][1] = pmView->d[1][1];
    gNGCRenderStateCache.viewMatrix[1][2] = pmView->d[2][1];
    gNGCRenderStateCache.viewMatrix[1][3] = pmView->d[3][1];
    gNGCRenderStateCache.viewMatrix[2][0] = pmView->d[0][2];
    gNGCRenderStateCache.viewMatrix[2][1] = pmView->d[1][2];
    gNGCRenderStateCache.viewMatrix[2][2] = pmView->d[2][2];
    gNGCRenderStateCache.viewMatrix[2][3] = pmView->d[3][2];

    PSMTXInvXpose(gNGCRenderStateCache.viewMatrix, m_ViewInvXpose);
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWMATRIX;
    m_isLightSetupNeeded = true;
}

void ENgcRenderer::ProjectionMatrix(EDLEntry* pe)
{
    EMat4* pmProjection = (EMat4*)((EDLEntryCommandU32*)pe)->dw[0];
    ENgcRenderStateCache::projMtx[0][0] = pmProjection->d[0][0];
    ENgcRenderStateCache::projMtx[0][1] = pmProjection->d[1][0];
    ENgcRenderStateCache::projMtx[0][2] = pmProjection->d[2][0];
    ENgcRenderStateCache::projMtx[0][3] = pmProjection->d[3][0];
    ENgcRenderStateCache::projMtx[1][0] = pmProjection->d[0][1];
    ENgcRenderStateCache::projMtx[1][1] = pmProjection->d[1][1];
    ENgcRenderStateCache::projMtx[1][2] = pmProjection->d[2][1];
    ENgcRenderStateCache::projMtx[1][3] = pmProjection->d[3][1];
    ENgcRenderStateCache::projMtx[2][0] = pmProjection->d[0][2];
    ENgcRenderStateCache::projMtx[2][1] = pmProjection->d[1][2];
    ENgcRenderStateCache::projMtx[2][2] = pmProjection->d[2][2];
    ENgcRenderStateCache::projMtx[2][3] = pmProjection->d[3][2];
    ENgcRenderStateCache::projMtx[3][0] = pmProjection->d[0][3];
    ENgcRenderStateCache::projMtx[3][1] = pmProjection->d[1][3];
    ENgcRenderStateCache::projMtx[3][2] = pmProjection->d[2][3];
    ENgcRenderStateCache::projMtx[3][3] = pmProjection->d[3][3];

    float a = pmProjection->d[2][2];
    float b = pmProjection->d[3][2];
    float nearPlane = b / (a - 1.0f);
    float farPlane = b / a;
    m_fogImpl.SetProjNearFarValues(nearPlane, farPlane);

    gNGCRenderStateCache.projType = E_NGCRS_PROJNORMAL;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PROJECTION;
}

void ENgcRenderer::WindowMatrix(EDLEntry* pEntry)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
    EMat4* pmWindow = (EMat4*)((EDLEntryCommandU32*)pEntry)->dw[0];
    m_mWindow = *pmWindow;
}

void ENgcRenderer::TextureMatrix(EDLEntry* pe)
{
    EMat4* pTextureMatrix = (EMat4*)((EDLEntryCommandU32*)pe)->dw[0];
    gNGCRenderStateCache.textureMatrix[0][0][0] = pTextureMatrix->d[0][0];
    gNGCRenderStateCache.textureMatrix[0][0][1] = pTextureMatrix->d[1][0];
    gNGCRenderStateCache.textureMatrix[0][0][2] = pTextureMatrix->d[2][0];
    gNGCRenderStateCache.textureMatrix[0][0][3] = pTextureMatrix->d[3][0];
    gNGCRenderStateCache.textureMatrix[0][1][0] = pTextureMatrix->d[0][1];
    gNGCRenderStateCache.textureMatrix[0][1][1] = pTextureMatrix->d[1][1];
    gNGCRenderStateCache.textureMatrix[0][1][2] = pTextureMatrix->d[2][1];
    gNGCRenderStateCache.textureMatrix[0][1][3] = pTextureMatrix->d[3][1];
    gNGCRenderStateCache.textureMatrix[0][2][0] = pTextureMatrix->d[0][2];
    gNGCRenderStateCache.textureMatrix[0][2][1] = pTextureMatrix->d[1][2];
    gNGCRenderStateCache.textureMatrix[0][2][2] = pTextureMatrix->d[2][2];
    gNGCRenderStateCache.textureMatrix[0][2][3] = pTextureMatrix->d[3][2];

    if (m_isUsingShadowTexture)
    {
        PSMTXConcat(gNGCRenderStateCache.textureMatrix[0], gNGCRenderStateCache.modelMatrix[0],
                    gNGCRenderStateCache.textureMatrix[0]);
    }
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_TEXTUREMATRIX;
}

void ENgcRenderer::Texture(EDLEntry* pe)
{
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)pe;
    if (SetTexture((ENgcTexture*)p->dw[0], p->db[0]))
    {
        m_tevStagesSetupNeeded = true;
    }
}

bool ENgcRenderer::SetTexture(ENgcTexture* pNewTexture, int renderPass)
{
    ETexture* pOldTexture = m_pCurrentTextures[renderPass];
    if (pOldTexture)
    {
        pOldTexture->Unlock();
    }

    m_tevStagesSetupNeeded = true;
    if (pNewTexture && !m_pCurrentTextures[renderPass])
    {
        m_activeTextures++;
    }
    else if (!pNewTexture && m_pCurrentTextures[renderPass] && m_activeTextures)
    {
        m_activeTextures--;
    }
    m_pCurrentTextures[renderPass] = pNewTexture;

    if (pNewTexture)
    {
        int texcount = 0;
        for (int i = 0; i < renderPass; i++)
        {
            if (m_pCurrentTextures[i])
            {
                texcount += m_pCurrentTextures[i]->GetTEXCount();
            }
        }

        pNewTexture->Lock();
        pNewTexture->Select(renderPass, texcount);
    }

    return true;
}

void ENgcRenderer::EnableGeometryModes(EDLEntry* pe)
{
    unsigned int modes = ((EDLEntryCommandU32*)pe)->dw[0];
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    if ((gNGCRenderStateCache.geometryModes & (E_GEOMETRY_SHADOW | E_GEOMETRY_LIGHTING)) !=
        (modes & (E_GEOMETRY_SHADOW | E_GEOMETRY_LIGHTING)))
    {
        m_isLightSetupNeeded = true;
    }

    gNGCRenderStateCache.geometryModes |= modes;
    if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_CULLFRONT)
    {
        gNGCRenderStateCache.cullMode = GX_CULL_FRONT;
    }
    else if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_CULLBACK)
    {
        gNGCRenderStateCache.cullMode = GX_CULL_BACK;
    }
    else
    {
        gNGCRenderStateCache.cullMode = GX_CULL_NONE;
    }

    m_tevStagesSetupNeeded = true;
}

void ENgcRenderer::DisableGeometryModes(EDLEntry* pe)
{
    unsigned int modes = ((EDLEntryCommandU32*)pe)->dw[0];
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    if ((gNGCRenderStateCache.geometryModes & (E_GEOMETRY_SHADOW | E_GEOMETRY_LIGHTING)) !=
        (modes & (E_GEOMETRY_SHADOW | E_GEOMETRY_LIGHTING)))
    {
        m_isLightSetupNeeded = true;
    }

    gNGCRenderStateCache.geometryModes &= modes;
    if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_CULLFRONT)
    {
        gNGCRenderStateCache.cullMode = GX_CULL_BACK;
    }
    else if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_CULLBACK)
    {
        gNGCRenderStateCache.cullMode = GX_CULL_FRONT;
    }
    else
    {
        gNGCRenderStateCache.cullMode = GX_CULL_NONE;
    }

    m_tevStagesSetupNeeded = true;
}

void ENgcRenderer::SetGeometryModes(EDLEntry* pe)
{
    unsigned int modes = ((EDLEntryCommandU32*)pe)->dw[0];
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    gNGCRenderStateCache.geometryModes = modes; // POTENTIAL RETAIL BUG: set before the test
    if ((gNGCRenderStateCache.geometryModes & (E_GEOMETRY_SHADOW | E_GEOMETRY_LIGHTING)) !=
        (modes & (E_GEOMETRY_SHADOW | E_GEOMETRY_LIGHTING)))
    {
        m_isLightSetupNeeded = true;
    }

    if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_CULLFRONT)
    {
        gNGCRenderStateCache.cullMode = GX_CULL_BACK;
    }
    else if (gNGCRenderStateCache.geometryModes & E_GEOMETRY_CULLBACK)
    {
        gNGCRenderStateCache.cullMode = GX_CULL_FRONT;
    }
    else
    {
        gNGCRenderStateCache.cullMode = GX_CULL_NONE;
    }

    m_tevStagesSetupNeeded = true;
}

void ENgcRenderer::EnableRasterModes(EDLEntry* pe)
{ gNGCRenderStateCache.SetRasterModes(gNGCRenderStateCache.rasterModes | ((EDLEntryCommandU32*)pe)->dw[0]); }

void ENgcRenderer::DisableRasterModes(EDLEntry* pe)
{ gNGCRenderStateCache.SetRasterModes(gNGCRenderStateCache.rasterModes & ((EDLEntryCommandU32*)pe)->dw[0]); }

void ENgcRenderer::SetRasterModes(EDLEntry* pe)
{ gNGCRenderStateCache.SetRasterModes(((EDLEntryCommandU32*)pe)->dw[0]); }

void ENgcRenderer::SetAlpha(float alpha)
{
    m_fixedAlpha = alpha;
    m_tevStagesSetupNeeded = true;
}

void ENgcRenderer::SetFogValues(float intensity, const EVec4& color)
{
    _GXColor gxColor;
    color.ToU8s((unsigned char*)&gxColor);
    m_fogImpl.SetFogValues(intensity, gxColor);
}

void ENgcRenderer::Lights(EDLEntry* pe)
{
    EDLEntryCommandU32* p = (EDLEntryCommandU32*)pe;
    m_dirLights = p->db[0];
    m_pointLights = p->db[1];

    ELights* pLights = (ELights*)p->dw[0];
    if (pLights)
    {
        m_lights = *pLights;
        int i;
        for (i = 0; i < m_dirLights; i++)
        {
            m_lights.dir[i].vColor *= _gxDiffuseLightMultiplier;
        }
        for (i = 0; i < m_pointLights; i++)
        {
            m_lights.point[i].vColor *= _gxDiffuseLightMultiplier;
        }
        m_lights.amb.vColor *= _gxAmbientLightMultiplier;
    }
    else
    {
        m_lights.amb.vColor = EVec3(0.0f);
    }

    m_isLightSetupNeeded = true;
}

void ENgcRenderer::Rect(EDLEntry* pEntry)
{
    if (_ngcSkip2D)
    {
        return;
    }

    float* pf = (float*)&((EDLEntryCommandU16andU32*)pEntry)->dw[1];
    EVec2 vUpperLeft = *((EVec2*)pf)++;
    EVec2 vLowerRight = *((EVec2*)pf)++;
    EVec2 vUpperLeftTC = *((EVec2*)pf)++;
    EVec2 vLowerRightTC = *((EVec2*)pf)++;
    EVec2 vUpperRight(vLowerRight.x, vUpperLeft.y);
    EVec2 vLowerLeft(vUpperLeft.x, vLowerRight.y);
    EVec2 vUpperRightTC(vLowerRightTC.x, vUpperLeftTC.y);
    EVec2 vLowerLeftTC(vUpperLeftTC.x, vLowerRightTC.y);

    EVec4 vColor = *((EVec4*)pf)++;
    unsigned char color[4];
    vColor.ToU8s(color);
    float z = *pf++;

    gNGCRenderStateCache.SaveState();
    SetLightingOff();
    gNGCRenderStateCache.SaveViewportState();
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT;
    UpdateDrawState();
    gNGCRenderStateCache.SetProjection(E_NGCRS_PROJRECT, GX_PNMTX5);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
    gNGCRenderStateCache.Apply(false);

    GXBegin(GX_QUADS, GX_VTXFMT2, 4);
    GXPosition3f32(vUpperLeft.x, vUpperLeft.y, z);
    GXNormal3s8(0, 0, -1);
    GXColor4u8(color[0], color[1], color[2], color[3]);
    GXTexCoord2f32(vUpperLeftTC.x, vUpperLeftTC.y);
    GXPosition3f32(vLowerLeft.x, vLowerLeft.y, z);
    GXNormal3s8(0, 0, -1);
    GXColor4u8(color[0], color[1], color[2], color[3]);
    GXTexCoord2f32(vLowerLeftTC.x, vLowerLeftTC.y);
    GXPosition3f32(vLowerRight.x, vLowerRight.y, z);
    GXNormal3s8(0, 0, -1);
    GXColor4u8(color[0], color[1], color[2], color[3]);
    GXTexCoord2f32(vLowerRightTC.x, vLowerRightTC.y);
    GXPosition3f32(vUpperRight.x, vUpperRight.y, z);
    GXNormal3s8(0, 0, -1);
    GXColor4u8(color[0], color[1], color[2], color[3]);
    GXTexCoord2f32(vUpperRightTC.x, vUpperRightTC.y);

    gNGCRenderStateCache.RestoreViewportState();
    gNGCRenderStateCache.RestoreState();
    gNGCRenderStateCache.RestoreProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
    m_pc += 7;
}

void ENgcRenderer::DirectRect(EDLEntry* pe)
{
    if (_ngcSkip2D)
    {
        return;
    }

    ENgcTexture* pTexture = m_pCurrentTextures[0];
    if (pTexture)
    {
        float* pf = (float*)&((EDLEntryCommandU16andU32*)pe)->dw[1];
        EVec2 vUpperLeft;
        EVec2 vScale;
        EVec4 vColor;
        vUpperLeft.x = *pf++;
        vUpperLeft.y = *pf++;
        vScale.x = *pf++;
        vScale.y = *pf++;
        vColor = *((EVec4*)pf)++;
        unsigned char color[4];
        vColor.ToU8s(color);

        float z = 0.0f;
        float tex_x = pTexture->m_textureDef.xsize;
        float tex_y = pTexture->m_textureDef.ysize;
        EVec2 vLowerRight;
        vLowerRight.x = vUpperLeft.x + tex_x * fabsf(vScale.x) / m_renderMode.viWidth;
        vLowerRight.y = vUpperLeft.y + tex_y * fabsf(vScale.y) / m_renderMode.viHeight;

        if (vScale.x < 0.0f)
        {
            float temp = vLowerRight.x;
            vLowerRight.x = vUpperLeft.x;
            vUpperLeft.x = temp;
        }
        if (vScale.y < 0.0f)
        {
            float temp = vLowerRight.y;
            vLowerRight.y = vUpperLeft.y;
            vUpperLeft.y = temp;
        }

        gNGCRenderStateCache.SaveState();
        SetLightingOff();
        gNGCRenderStateCache.SaveViewportState();
        gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT;
        UpdateDrawState();
        gNGCRenderStateCache.SetProjection(E_NGCRS_PROJRECT, GX_PNMTX5);

        gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, GX_DIRECT);
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
        gNGCRenderStateCache.Apply(false);

        GXBegin(GX_QUADS, GX_VTXFMT2, 4);
        GXPosition3f32(vUpperLeft.x, vUpperLeft.y, z);
        GXNormal3s8(0, 0, -1);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(0.0f, 1.0f);
        GXPosition3f32(vUpperLeft.x, vLowerRight.y, z);
        GXNormal3s8(0, 0, -1);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(vLowerRight.x, vLowerRight.y, z);
        GXNormal3s8(0, 0, -1);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(vLowerRight.x, vUpperLeft.y, z);
        GXNormal3s8(0, 0, -1);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(1.0f, 1.0f);

        gNGCRenderStateCache.RestoreViewportState();
        gNGCRenderStateCache.RestoreState();
        gNGCRenderStateCache.SetProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
    }

    m_pc += 5;
}

void ENgcRenderer::Material(EDLEntry* pe)
{
    EMaterial* pm = (EMaterial*)((EDLEntryCommandU32*)pe)->dw[0];
    m_material = *pm;
    m_isLightSetupNeeded = true;
}

void ENgcRenderer::MipMapSetup(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::Debug(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::GeometrySetup(EDLEntry*)
{
    UpdateLightingEquation();
    m_tevImpl.UpdateTEVStages(m_passCount, m_fixedAlpha, m_overrideColor, m_isUsingShadowTexture);
    m_isLightSetupNeeded = false;
    m_tevStagesSetupNeeded = false;
}

void ENgcRenderer::ZTest(EDLEntry* pe)
{
    static const _GXCompare _gxZCompareMap[7] = { GX_NEVER, GX_ALWAYS, GX_LEQUAL, GX_LESS,
                                                  GX_EQUAL, GX_GEQUAL, GX_GREATER };

    EDLEntryCommandU8andU32* p = (EDLEntryCommandU8andU32*)pe;
    unsigned char zbTest = p->db[0];
    unsigned char zbMethod = p->db[1];
    unsigned char zbWrite = p->db[2];
    m_zTest = zbTest;
    m_zMethod = zbMethod;
    m_zWrite = zbWrite;

    GXBool compare;
    GXBool update;
    if (zbTest)
    {
        compare = GX_TRUE;
    }
    else
    {
        compare = GX_FALSE;
    }
    if (zbWrite)
    {
        update = GX_FALSE;
    }
    else
    {
        update = GX_TRUE;
    }

    gNGCRenderStateCache.SetZMode(compare, _gxZCompareMap[zbMethod], update);
}

void ENgcRenderer::AlphaTest(EDLEntry* pe)
{
    static const _GXCompare _gxAlphaCompareMap[8] = { GX_NEVER, GX_ALWAYS, GX_LESS,    GX_LEQUAL,
                                                      GX_EQUAL, GX_GEQUAL, GX_GREATER, GX_NEQUAL };

    EDLEntryCommandU8andU32* p = (EDLEntryCommandU8andU32*)pe;
    int alphaMethod = p->db[1];
    unsigned char alphaThreshold = p->db[2];
    ENgcRenderStateCache* rsCache = &gNGCRenderStateCache;

    if (p->db[0])
    {
        rsCache->SetAlphaCompare(_gxAlphaCompareMap[alphaMethod], alphaThreshold, GX_AOP_AND, GX_ALWAYS, 0);
        rsCache->SetZCompBeforeTex(0);
    }
    else
    {
        rsCache->SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        rsCache->SetZCompBeforeTex(1);
    }
}

void ENgcRenderer::RenderSurface(EDLEntry* pEntry)
{
    static ENgcRenderSurface* s_pRSurface;
    ENgcRenderSurface* pSurface = (ENgcRenderSurface*)((EDLEntryCommandU32*)pEntry)->dw[0];
    if (s_pRSurface)
    {
        s_pRSurface->Deselect();
        s_pRSurface = NULL;
        gNGCRenderStateCache.RestoreState();
    }

    if (pSurface)
    {
        s_pRSurface = pSurface;
        pSurface->Select();
        gNGCRenderStateCache.SaveState();
        gNGCRenderStateCache.SetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        if (s_pRSurface->m_rsd.flags & E_RSD_CLEAR)
        {
            EVec4 rect(0.0f, 0.0f, s_pRSurface->m_rsd.xsize, s_pRSurface->m_rsd.ysize);
            EVec4 color(s_pRSurface->m_rsd.bgColor);
            ClearRect(rect, color);
        }
    }
    else
    {
        GXSetCopyFilter(m_renderMode.aa, m_renderMode.sample_pattern, GX_TRUE, m_renderMode.vfilter);
    }
}

void ENgcRenderer::TriIndexed(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::SaveImageData(EDLEntry*)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }
}

void ENgcRenderer::SpriteListPacked(EDLEntry* pe)
{
    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    float* xyzs = (float*)*p32++;
    float* texcoords = (float*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* weights = (unsigned char*)*p32++;
    SpriteListPacked(((EDLEntryCommandU16andU32*)pe)->dw[0], xyzs, texcoords, colors, normals, weights);
}

void ENgcRenderer::SpriteListPacked(int nVerts,
                                    const float* xyzs,
                                    const float* texcoords,
                                    const unsigned char* colors,
                                    const signed char*,
                                    const unsigned char*)
{
    UpdateDrawState();
    gNGCRenderStateCache.currentMtx = GX_PNMTX5;
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
    gNGCRenderStateCache.Apply(false);

    GXBegin(GX_QUADS, GX_VTXFMT7, nVerts * 2);
    Vec p1;
    Vec p2;
    for (int i = 0; i < nVerts; i += 2)
    {
        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, (const Vec*)&xyzs[0], &p1);
        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, (const Vec*)&xyzs[4], &p2);

        GXPosition3f32(p1.x, p1.y, p1.z);
        GXColor4u8(colors[0], colors[1], colors[2], colors[3]);
        GXTexCoord2f32(texcoords[0], texcoords[1]);
        GXPosition3f32(p1.x, p2.y, p1.z);
        GXColor4u8(colors[0], colors[1], colors[2], colors[3]);
        GXTexCoord2f32(texcoords[0], texcoords[3]);
        GXPosition3f32(p2.x, p2.y, p2.z);
        GXColor4u8(colors[4], colors[5], colors[6], colors[7]);
        GXTexCoord2f32(texcoords[2], texcoords[3]);
        GXPosition3f32(p2.x, p1.y, p2.z);
        GXColor4u8(colors[4], colors[5], colors[6], colors[7]);
        GXTexCoord2f32(texcoords[2], texcoords[1]);

        colors += 8;
        texcoords += 4;
        xyzs += 8;
    }

    gNGCRenderStateCache.currentMtx = GX_PNMTX4;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    m_pc += 3;
}

void ENgcRenderer::QuadList(EDLEntry* pe)
{
    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    float* xyzs = (float*)*p32++;
    float* texcoords = (float*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* weights = (unsigned char*)*p32++;
    unsigned char* pCallDL = (unsigned char*)*p32++;
    QuadList(((EDLEntryCommandU16andU32*)pe)->dw[0], xyzs, texcoords, colors, normals, weights, pCallDL,
             ((EDLEntryCommandU16andU32*)pe)->db[0]);
}

void ENgcRenderer::QuadList(int nVerts,
                            const float* xyzs,
                            const float* texcoords,
                            const unsigned char* colors,
                            const signed char* normals,
                            const unsigned char* weights,
                            const unsigned char* pCallDL,
                            bool dualTexcoords)
{
    UpdateDrawState();
    _GXAttrType type = nVerts < kMinIndex16Verts ? GX_INDEX8 : GX_INDEX16;
    if (!pCallDL)
    {
        type = GX_DIRECT;
    }

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, type);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, type);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, type);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, type);
        if (m_shaderUses2ndUV)
        {
            if (dualTexcoords)
            {
                gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, type);
            }
            else
            {
                m_shaderUses2ndUV = false;
            }
        }
    }

    if (!pCallDL)
    {
        if (m_hasReflection && normals && texcoords)
        {
            const float* pPos = xyzs;
            const signed char* pNormals = normals;
            const unsigned char* pColors = colors;
            const float* pTexcoords = texcoords;

            gNGCRenderStateCache.Apply(false);
            GXBegin(GX_QUADS, GX_VTXFMT7, nVerts);
            for (int i = 0; i < nVerts; i++)
            {
                Vec tc;
                Vec p;
                Vec n;
                GXPosition3f32(pPos[0], pPos[1], pPos[2]);
                GXNormal3s8(pNormals[0], pNormals[1], pNormals[2]);

                p.x = pPos[0];
                p.y = pPos[1];
                p.z = pPos[2];
                n.x = pNormals[0];
                n.y = pNormals[1];
                n.z = pNormals[2];
                ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);

                if (pColors)
                {
                    GXColor4u8(pColors[0], pColors[1], pColors[2], pColors[3]);
                    pColors += 4;
                }
                pPos += 4;
                pNormals += 4;
                if (pTexcoords)
                {
                    GXTexCoord2f32(pTexcoords[0], pTexcoords[1]);
                    pTexcoords += 2;
                    if (dualTexcoords)
                    {
                        pTexcoords += 2;
                    }
                }

                GXTexCoord2f32(tc.x, tc.y);
            }
        }
        else
        {
            gNGCRenderStateCache.Apply(false);
            GXBegin(GX_QUADS, GX_VTXFMT7, nVerts);

            const float* pPos = xyzs;
            const signed char* pNormals = normals;
            const unsigned char* pColors = colors;
            const float* pTexcoords = texcoords;
            for (int i = 0; i < nVerts; i++)
            {
                GXPosition3f32(pPos[0], pPos[1], pPos[2]);
                pPos += 4;
                if (pNormals)
                {
                    GXNormal3s8(pNormals[0], pNormals[1], pNormals[2]);
                    pNormals += 4;
                }
                if (pColors)
                {
                    GXColor4u8(pColors[0], pColors[1], pColors[2], pColors[3]);
                    pColors += 4;
                }
                if (pTexcoords)
                {
                    GXTexCoord2f32(pTexcoords[0], pTexcoords[1]);
                    if (m_shaderUses2ndUV)
                    {
                        GXTexCoord2f32(pTexcoords[2], pTexcoords[3]);
                    }
                    pTexcoords += dualTexcoords ? 4 : 2;
                }
            }
        }
    }
    else
    {
        GXSetArray(GX_VA_POS, xyzs, 16);
        if (normals)
        {
            GXSetArray(GX_VA_NRM, normals, 4);
        }
        if (colors)
        {
            GXSetArray(GX_VA_CLR0, colors, 4);
        }
        if (texcoords)
        {
            GXSetArray(GX_VA_TEX0, texcoords, (dualTexcoords ? 2 : 1) * 8);
        }

        if (m_hasReflection && normals && texcoords)
        {
            gNGCRenderStateCache.Apply(false);
            if (nVerts > kMinIndex16Verts - 1)
            {
                unsigned short* baseptr = (unsigned short*)(pCallDL + kDrawCommandSize);
                GXBegin(GX_QUADS, GX_VTXFMT7, nVerts);
                for (int i = 0; i < nVerts; i++)
                {
                    Vec tc;
                    Vec p;
                    Vec n;
                    int c0;

                    int p0 = baseptr[0];
                    GXPosition1x16(p0);
                    int n0 = baseptr[1];
                    baseptr += 2;
                    GXNormal1x16(n0);
                    if (colors)
                    {
                        c0 = baseptr[0];
                        baseptr++;
                        GXColor1x16(c0);
                    }
                    if (texcoords)
                    {
                        int t0 = baseptr[0];
                        baseptr++;
                        GXTexCoord1x16(t0);
                        if (dualTexcoords)
                        {
                            baseptr++;
                        }
                    }

                    p.x = xyzs[p0 * 4 + 0];
                    p.y = xyzs[p0 * 4 + 1];
                    p.z = xyzs[p0 * 4 + 2];
                    n.x = normals[n0 * 4 + 0];
                    n.y = normals[n0 * 4 + 1];
                    n.z = normals[n0 * 4 + 2];
                    ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);
                    GXTexCoord2f32(tc.x, tc.y);
                }
            }
            else
            {
                unsigned char* baseptr = (unsigned char*)(pCallDL + kDrawCommandSize);
                GXBegin(GX_QUADS, GX_VTXFMT7, nVerts);
                for (int i = 0; i < nVerts; i++)
                {
                    Vec tc;
                    Vec p;
                    Vec n;

                    int p0 = baseptr[0];
                    GXPosition1x8(p0);
                    int n0 = baseptr[1];
                    baseptr += 2;
                    GXNormal1x8(n0);
                    if (colors)
                    {
                        int c0 = *baseptr++;
                        GXColor1x8(c0);
                    }
                    if (texcoords)
                    {
                        int t0 = *baseptr++;
                        GXTexCoord1x8(t0);
                        if (dualTexcoords)
                        {
                            baseptr++;
                        }
                    }

                    p.x = xyzs[p0 * 4 + 0];
                    p.y = xyzs[p0 * 4 + 1];
                    p.z = xyzs[p0 * 4 + 2];
                    n.x = normals[n0 * 4 + 0];
                    n.y = normals[n0 * 4 + 1];
                    n.z = normals[n0 * 4 + 2];
                    ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);
                    GXTexCoord2f32(tc.x, tc.y);
                }
            }
        }
        else
        {
            if (dualTexcoords)
            {
                GXSetArray(GX_VA_TEX1, texcoords + 2, 16);
            }
            gNGCRenderStateCache.Apply(false);
            GXCallDisplayList((void*)pCallDL, (unsigned int)weights);
        }
    }

    m_pc += 3;
}

void ENgcRenderer::SetCombineMode(EDLEntry* pe)
{
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)pe;
    unsigned int mode = p->dw[0];
    if (mode != m_renderPassDefs[p->dn[0]].combine)
    {
        m_renderPassDefs[p->dn[0]].combine = mode;
        m_tevStagesSetupNeeded = true;
    }
}

void ENgcRenderer::SetBlendMode(EDLEntry* pe)
{
    unsigned int mask = ((EDLEntryCommandU16andU32*)pe)->dw[0];
    m_renderPassDefs[0].blendSettings = mask;
    m_renderPassDefs[0].blendFix = mask >> E_BLEND_FIX_SHIFT;
    m_tevStagesSetupNeeded = true;
}

void ENgcRenderer::MovieFrame(EDLEntry* pe)
{
    static bool bPausedDueToDiskError;
    ENgcMovie* pMovie = (ENgcMovie*)((EDLEntryCommandU16andU32*)pe)->dw[0];

    int status = DVDGetDriveStatus();
    switch (status)
    {
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            bPausedDueToDiskError = true;
            break;
        case DVD_STATE_END:
        case DVD_STATE_PAUSING:
            break;
        default:
            bPausedDueToDiskError = false;
            break;
    }
    if (bPausedDueToDiskError)
    {
        return;
    }

    for (int i = 0; i < E_NGCRS_MAX_RENDER_PASSES; i++)
    {
        if (m_pCurrentTextures[i])
        {
            // RETAIL BUG: slot 0 for slot i; latent, both slots are empty when a movie frame is drawn.
            m_pCurrentTextures[0]->Unlock();
        }
    }

    GXSetTevKColorSel(GX_TEVSTAGE0, GX_TEV_KCSEL_K0);
    GXSetTevKAlphaSel(GX_TEVSTAGE0, GX_TEV_KASEL_K0_A);
    GXSetTevKColorSel(GX_TEVSTAGE1, GX_TEV_KCSEL_K1);
    GXSetTevKAlphaSel(GX_TEVSTAGE1, GX_TEV_KASEL_K1_A);
    GXSetTevKColorSel(GX_TEVSTAGE3, GX_TEV_KCSEL_K2);

    GXColorS10 s10 = { -90, 0, -114, 135 };
    GXSetTevColorS10(GX_TEVREG2, s10);
    GXColor k0 = { 0x00, 0x00, 0xE2, 0x58 };
    GXSetTevKColor(GX_KCOLOR0, k0);
    GXColor k1 = { 0xB3, 0x00, 0x00, 0xB6 };
    GXSetTevKColor(GX_KCOLOR1, k1);
    GXColor k2 = { 0xFF, 0x00, 0xFF, 0x80 };
    GXSetTevKColor(GX_KCOLOR2, k2);
    GXInvalidateTexAll();

    gNGCRenderStateCache.projType = E_NGCRS_PROJSCREEN;
    gNGCRenderStateCache.currentMtx = GX_PNMTX5;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    SetOrthoProjectionMode(true);

    gNGCRenderStateCache.SaveState();
    gNGCRenderStateCache.SaveViewportState();
    gNGCRenderStateCache.modified |=
        E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PIXELMODE | E_NGCRS_MODIFIED_VIEWPORT | E_NGCRS_MODIFIED_SCISSOR;
    gNGCRenderStateCache.geometryModes = E_GEOMETRY_TEXTUREMATRIX0 | E_GEOMETRY_TEXTUREMATRIX1;
    gNGCRenderStateCache.rasterModes = E_RASTER_UNKNOWN4;

    gNGCRenderStateCache.viewport.left = 0.0f;
    gNGCRenderStateCache.viewport.top = 0.0f;
    gNGCRenderStateCache.viewport.width = m_renderMode.fbWidth;
    gNGCRenderStateCache.viewport.height = m_renderMode.efbHeight;
    gNGCRenderStateCache.viewport.nearz = 0.0f;
    gNGCRenderStateCache.viewport.farz = 1.0f;
    gNGCRenderStateCache.SetScissor(0, 0, m_renderMode.fbWidth, m_renderMode.efbHeight);

    gNGCRenderStateCache.SetZMode(1, GX_ALWAYS, 0);
    gNGCRenderStateCache.SetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    gNGCRenderStateCache.SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
    gNGCRenderStateCache.SetZCompBeforeTex(GX_TRUE);
    gNGCRenderStateCache.SetChanCtrl(GX_COLOR0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    gNGCRenderStateCache.SetChanCtrl(GX_ALPHA0, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    gNGCRenderStateCache.SetChanCtrl(GX_COLOR1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    gNGCRenderStateCache.SetChanCtrl(GX_ALPHA1, 0, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);

    gNGCRenderStateCache.texGens = 2;
    gNGCRenderStateCache.SetNumTevStages(4);
    gNGCRenderStateCache.SetTexCoordGenNoSide(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                              GX_PTIDENTITY);
    gNGCRenderStateCache.SetTexCoordGenNoSide(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE,
                                              GX_PTIDENTITY);

    gNGCRenderStateCache.SetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD1, GX_TEXMAP1, GX_COLOR_NULL);
    gNGCRenderStateCache.SetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_C2);
    gNGCRenderStateCache.SetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_A2);
    gNGCRenderStateCache.SetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 0, GX_TEVPREV);
    gNGCRenderStateCache.SetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, 0, GX_TEVPREV);
    gNGCRenderStateCache.SetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);

    gNGCRenderStateCache.SetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR_NULL);
    gNGCRenderStateCache.SetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_KONST, GX_CC_CPREV);
    gNGCRenderStateCache.SetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_TEXA, GX_CA_KONST, GX_CA_APREV);
    gNGCRenderStateCache.SetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_2, 0, GX_TEVPREV);
    gNGCRenderStateCache.SetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_SUB, GX_TB_ZERO, GX_CS_SCALE_1, 0, GX_TEVPREV);
    gNGCRenderStateCache.SetTevSwapMode(GX_TEVSTAGE1, GX_TEV_SWAP0, GX_TEV_SWAP0);

    gNGCRenderStateCache.SetTevOrder(GX_TEVSTAGE2, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR_NULL);
    gNGCRenderStateCache.SetTevColorIn(GX_TEVSTAGE2, GX_CC_ZERO, GX_CC_TEXC, GX_CC_ONE, GX_CC_CPREV);
    gNGCRenderStateCache.SetTevAlphaIn(GX_TEVSTAGE2, GX_CA_TEXA, GX_CA_ZERO, GX_CA_ZERO, GX_CA_APREV);
    gNGCRenderStateCache.SetTevColorOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    gNGCRenderStateCache.SetTevAlphaOp(GX_TEVSTAGE2, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    gNGCRenderStateCache.SetTevSwapMode(GX_TEVSTAGE2, GX_TEV_SWAP0, GX_TEV_SWAP0);

    gNGCRenderStateCache.SetTevOrder(GX_TEVSTAGE3, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR_NULL);
    gNGCRenderStateCache.SetTevColorIn(GX_TEVSTAGE3, GX_CC_APREV, GX_CC_CPREV, GX_CC_KONST, GX_CC_ZERO);
    gNGCRenderStateCache.SetTevAlphaIn(GX_TEVSTAGE3, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    gNGCRenderStateCache.SetTevColorOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    gNGCRenderStateCache.SetTevAlphaOp(GX_TEVSTAGE3, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, 1, GX_TEVPREV);
    gNGCRenderStateCache.SetTevSwapMode(GX_TEVSTAGE3, GX_TEV_SWAP0, GX_TEV_SWAP0);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);

    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_PROJECTION;
    gNGCRenderStateCache.Apply(false);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetNumChans(0);
    pMovie->GetNextFrame();

    gNGCRenderStateCache.texGens = 1;
    gNGCRenderStateCache.RestoreViewportState();
    gNGCRenderStateCache.RestoreState();
    gNGCRenderStateCache.Invalidate();
    gNGCRenderStateCache.SetProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetNumChans(1);

    for (int i = 0; i < E_NGCRS_MAX_RENDER_PASSES; i++)
    {
        if (m_pCurrentTextures[i])
        {
            // RETAIL BUG: slot 0 for slot i, as in the loop above.
            m_pCurrentTextures[0]->Select(0, 0);
            m_pCurrentTextures[0]->Lock();
        }
    }

    SetOrthoProjectionMode(false);
}

static inline void EMat4ToMtx(const EMat4& m, float (*mtx)[4])
{
    mtx[0][0] = (m[0])[0];
    mtx[0][1] = (m[1])[0];
    mtx[0][2] = (m[2])[0];
    mtx[0][3] = (m[3])[0];
    mtx[1][0] = (m[0])[1];
    mtx[1][1] = (m[1])[1];
    mtx[1][2] = (m[2])[1];
    mtx[1][3] = (m[3])[1];
    mtx[2][0] = (m[0])[2];
    mtx[2][1] = (m[1])[2];
    mtx[2][2] = (m[2])[2];
    mtx[2][3] = (m[3])[2];
}

void ENgcRenderer::RectListRot(EDLEntry* pe)
{
    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)pe;
    EVec4 vColor;
    unsigned char color[4];
    float* pf = (float*)&p->dw[1];
    vColor = *((EVec4*)pf)++;
    vColor.ToU8s(color);
    float z = *pf++;
    int nRects = p->dn[0];
    float* args = (float*)p->dw[0];

    gNGCRenderStateCache.SaveState();
    SetLightingOff();
    UpdateDrawState();
    gNGCRenderStateCache.SaveViewportState();
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT;
    gNGCRenderStateCache.SetProjection(E_NGCRS_PROJRECT, GX_PNMTX3);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
    gNGCRenderStateCache.Apply(false);

    float* verts = args;
    for (int i = 0; i < nRects; i++)
    {
        EVec2 vCenter;
        vCenter.y = 0.5f * (verts[1] + verts[3]);
        vCenter.x = 0.5f * (verts[0] + verts[2]);

        EMat4 m;
        m.Id();
        m[0][0] = verts[8];
        m[0][1] = verts[9];
        m[3][0] = verts[10];
        m[1][0] = verts[12];
        m[1][1] = verts[13];
        m[3][1] = verts[14];
        m.PreTranslate(EVec3(-vCenter.x, -vCenter.y, 0.0f));
        m.PostTranslate(EVec3(vCenter.x, vCenter.y, 0.0f));
        float ngcMatrix[3][4];
        EMat4ToMtx(m, ngcMatrix);
        GXLoadPosMtxImm(ngcMatrix, GX_PNMTX3);

        GXBegin(GX_QUADS, GX_VTXFMT2, 4);
        GXPosition3f32(verts[0], verts[1], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[4], verts[5]);
        GXPosition3f32(verts[0], verts[3], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[4], verts[7]);
        GXPosition3f32(verts[2], verts[3], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[6], verts[7]);
        GXPosition3f32(verts[2], verts[1], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[6], verts[5]);

        verts += 16;
    }

    gNGCRenderStateCache.RestoreViewportState();
    gNGCRenderStateCache.RestoreState();
    gNGCRenderStateCache.RestoreProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
    m_pc += 3;
}

void ENgcRenderer::RectList(EDLEntry* pe)
{
    static bool singleOutput = true;
    if (singleOutput)
    {
        singleOutput = false;
    }

    EDLEntryCommandU16andU32* p = (EDLEntryCommandU16andU32*)pe;
    EVec4 vColor;
    unsigned char color[4];
    float* pf = (float*)&p->dw[1];
    vColor = *(EVec4*)pf;
    vColor.ToU8s(color);
    float z = pf[4];
    int nRects = p->dn[0];
    float* args = (float*)p->dw[0];

    gNGCRenderStateCache.SaveState();
    SetLightingOff();
    UpdateDrawState();
    gNGCRenderStateCache.SaveViewportState();
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY | E_NGCRS_MODIFIED_VIEWPORT;
    gNGCRenderStateCache.SetProjection(E_NGCRS_PROJRECT, GX_PNMTX5);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
    gNGCRenderStateCache.Apply(false);

    GXBegin(GX_QUADS, GX_VTXFMT2, nRects * 4);
    float* verts = args;
    for (int i = 0; i < nRects; i++)
    {
        GXPosition3f32(verts[0], verts[1], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[4], verts[5]);
        GXPosition3f32(verts[0], verts[3], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[4], verts[7]);
        GXPosition3f32(verts[2], verts[3], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[6], verts[7]);
        GXPosition3f32(verts[2], verts[1], z);
        GXColor4u8(color[0], color[1], color[2], color[3]);
        GXTexCoord2f32(verts[6], verts[5]);

        verts += 8;
    }

    gNGCRenderStateCache.RestoreViewportState();
    gNGCRenderStateCache.RestoreState();
    gNGCRenderStateCache.RestoreProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
    m_pc += 3;
}

void ENgcRenderer::Stencil(EDLEntry* pe)
{
    UpdateDrawState();
    EDLEntryCommandU8andU32* p = (EDLEntryCommandU8andU32*)pe;
    int write = p->db[0];
    int test = p->db[1];

    int alphaValue = 0;
    switch (p->db[2])
    {
        case 0:
            alphaValue = 0;
            break;
        case 1:
            alphaValue = 0x40;
            break;
    }

    switch (write)
    {
        case E_STENCILWRITE_COLOR_ALPHA:
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetDstAlpha(GX_TRUE, alphaValue);
            break;
        case E_STENCILWRITE_ALPHA:
            GXSetColorUpdate(GX_FALSE);
            GXSetAlphaUpdate(GX_TRUE);
            GXSetDstAlpha(GX_TRUE, alphaValue);
            break;
        case E_STENCILWRITE_COLOR:
            GXSetColorUpdate(GX_TRUE);
            GXSetAlphaUpdate(GX_FALSE);
            GXSetDstAlpha(GX_TRUE, alphaValue);
            break;
    }

    if (test == E_STENCILTEST_NONE)
    {
        gNGCRenderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    }
    else if (test == E_STENCILTEST_DSTALPHA)
    {
        gNGCRenderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_DSTALPHA, GX_BL_INVDSTALPHA, GX_LO_CLEAR);
    }
    else if (test == E_STENCILTEST_INVDSTALPHA)
    {
        gNGCRenderStateCache.SetBlendMode(GX_BM_BLEND, GX_BL_INVDSTALPHA, GX_BL_DSTALPHA, GX_LO_CLEAR);
    }
}

void ENgcRenderer::NgcTexInvalidateAll(EDLEntry*) { GXInvalidateTexAll(); }

void ENgcRenderer::NgcGXDisplayListApplyAndCall(unsigned char* pCallDL, unsigned int size)
{
    unsigned char inShadowGeometryMode = (gNGCRenderStateCache.geometryModes & E_GEOMETRY_SHADOW) != 0;
    unsigned char useMultiPassShaders = _globals.Cheats.m_UseMultiPassShaders;
    if (!(E_BLEND_GET_C(m_renderPassDefs[1].blendSettings) & E_BLENDALPHA_DST) && useMultiPassShaders &&
        !m_isUsingShadowTexture && !inShadowGeometryMode && m_passCount > 1)
    {
        for (int iPass = 0; iPass < m_passCount; iPass++)
        {
            SetShaderPass(iPass);
            m_tevImpl.UpdateTEVStagesSimple(m_passCount, iPass, m_fixedAlpha, m_isUsingShadowTexture);
            gNGCRenderStateCache.Apply(false);
            GXCallDisplayList(pCallDL, size);
        }
        return;
    }

    if (!inShadowGeometryMode)
    {
        gNGCRenderStateCache.Apply(false);
    }
    GXCallDisplayList(pCallDL, size);
}

void ENgcRenderer::NgcGXDisplayListInt(EDLEntry* pe)
{
    bool dualTexCoords = ((EDLEntryCommandU16andU32*)pe)->db[0] & E_DL_DUAL_TEXCOORDS;
    m_usesVertexIntensity = (((EDLEntryCommandU16andU32*)pe)->db[0] & E_DL_VERTEX_INTENSITY) != 0;
    UpdateDrawState();

    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    signed short* pos = (signed short*)*p32++;
    signed short* texcoords = (signed short*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* pCallDL = (unsigned char*)*p32++;
    unsigned int size = *p32++;

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_INDEX16);
    GXSetArray(GX_VA_POS, pos, 8);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, GX_INDEX16);
        GXSetArray(GX_VA_NRM, normals, 4);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_INDEX16);
        GXSetArray(GX_VA_CLR0, colors, 4);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_INDEX16);
        GXSetArray(GX_VA_TEX0, texcoords, (dualTexCoords ? 2 : 1) * 4);
    }

    if (m_hasReflection && normals && texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
        gNGCRenderStateCache.Apply(false);

        unsigned short nVerts = *(unsigned short*)(pCallDL + 1);
        unsigned short* baseptr = (unsigned short*)(pCallDL + kDrawCommandSize);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT6, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            int p0 = *baseptr++;
            GXPosition1x16(p0);
            int n0 = *baseptr++;
            GXNormal1x16(n0);
            if (colors)
            {
                int c0 = baseptr[0];
                baseptr++;
                GXColor1x16(c0);
            }
            if (texcoords)
            {
                int t0 = baseptr[0];
                baseptr++;
                GXTexCoord1x16(t0);
                if (dualTexCoords)
                {
                    baseptr++;
                }
            }

            Vec p;
            Vec n;
            Vec tc;
            p0 *= 4;
            n0 *= 4;
            OSs16tof32(&pos[p0 + 0], &p.x);
            OSs16tof32(&pos[p0 + 1], &p.y);
            OSs16tof32(&pos[p0 + 2], &p.z);
            OSs8tof32(&normals[n0 + 0], &n.x);
            OSs8tof32(&normals[n0 + 1], &n.y);
            OSs8tof32(&normals[n0 + 2], &n.z);
            ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);

            tc.x *= (float)(1 << kTexCoordFracBits);
            tc.x += tc.x < 0.0f ? -0.5f : 0.5f;
            tc.y *= (float)(1 << kTexCoordFracBits);
            tc.y += tc.y < 0.0f ? -0.5f : 0.5f;
            signed short u;
            signed short v;
            OSf32tos16(&tc.x, &u);
            OSf32tos16(&tc.y, &v);
            GXTexCoord2s16(u, v);
        }
    }
    else
    {
        if (dualTexCoords)
        {
            GXSetArray(GX_VA_TEX1, texcoords + 2, 8);
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_INDEX16);
        }
        NgcGXDisplayListApplyAndCall(pCallDL, size);
    }

    m_usesVertexIntensity = false;
    m_pc += 3;
}

void ENgcRenderer::NgcGXDisplayList(EDLEntry* pe)
{
    int c0;
    UpdateDrawState();
    bool dualTexCoords = ((EDLEntryCommandU16andU32*)pe)->db[0];

    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    float* pos = (float*)*p32++;
    float* texcoords = (float*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* pCallDL = (unsigned char*)*p32++;
    unsigned int size = *p32++;

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_POS, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    GXSetArray(GX_VA_POS, pos, 16);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_INDEX16);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, GX_INDEX16);
        GXSetArray(GX_VA_NRM, normals, 4);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_INDEX16);
        GXSetArray(GX_VA_CLR0, colors, 4);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_INDEX16);
        GXSetArray(GX_VA_TEX0, texcoords, (dualTexCoords ? 2 : 1) * 8);
    }

    if (m_hasReflection && normals && texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
        gNGCRenderStateCache.Apply(false);

        unsigned short nVerts = *(unsigned short*)(pCallDL + 1);
        unsigned short* baseptr = (unsigned short*)(pCallDL + kDrawCommandSize);
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT2, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            Vec tc;
            Vec p;
            Vec n;

            int p0 = baseptr[0];
            GXPosition1x16(p0);
            int n0 = baseptr[1];
            baseptr += 2;
            GXNormal1x16(n0);
            if (colors)
            {
                c0 = baseptr[0];
                baseptr++;
                GXColor1x16(c0);
            }
            if (texcoords)
            {
                int t0 = baseptr[0];
                baseptr++;
                GXTexCoord1x16(t0);
                if (dualTexCoords)
                {
                    baseptr++;
                }
            }

            p.x = pos[p0 * 4 + 0];
            p.y = pos[p0 * 4 + 1];
            p.z = pos[p0 * 4 + 2];
            n.x = normals[n0 * 4 + 0];
            n.y = normals[n0 * 4 + 1];
            n.z = normals[n0 * 4 + 2];
            ReflectionCoord(p, n, gNGCRenderStateCache.modelViewMatrix, tc);
            GXTexCoord2f32(tc.x, tc.y);
        }
    }
    else
    {
        if (dualTexCoords)
        {
            GXSetArray(GX_VA_TEX1, texcoords + 2, 16);
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_INDEX16);
        }
        gNGCRenderStateCache.Apply(false);
        GXCallDisplayList(pCallDL, size);
    }

    m_pc += 3;
}

void ENgcRenderer::NgcTriListInt(EDLEntry* pe)
{
    UpdateDrawState();
    int nVerts = ((EDLEntryCommandU16andU32*)pe)->dw[0];
    bool dualTexCoords = ((EDLEntryCommandU16andU32*)pe)->db[0];

    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    signed short* pos = (signed short*)*p32++;
    signed short* texcoords = (signed short*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* weights = (unsigned char*)*p32++;
    void* pCallDL = (void*)*p32++;

    _GXAttrType type = nVerts < kMinIndex16Verts ? GX_INDEX8 : GX_INDEX16;
    if (!pCallDL)
    {
        type = GX_DIRECT;
    }

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, type);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, type);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, type);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, type);
    }

    if (weights && !pCallDL)
    {
        WeightedBlendInt(GX_TRIANGLES, nVerts, pos, normals, texcoords, colors, weights, dualTexCoords);
    }
    else if (!pCallDL)
    {
        if (dualTexCoords)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, type);
        }

        gNGCRenderStateCache.Apply(false);
        GXBegin(GX_TRIANGLES, GX_VTXFMT6, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            GXPosition3s16(pos[0], pos[1], pos[2]);
            pos += 4;
            if (normals)
            {
                GXNormal3s8(normals[0], normals[1], normals[2]);
                normals += 4;
            }
            if (colors)
            {
                GXColor4u8(colors[0], colors[1], colors[2], colors[3]);
                colors += 4;
            }
            if (texcoords)
            {
                GXTexCoord2s16(texcoords[0], texcoords[1]);
                if (dualTexCoords)
                {
                    texcoords += 2;
                    GXTexCoord2s16(texcoords[0], texcoords[0]); // POTENTIAL RETAIL BUG: should be texcoords[1]
                }
                texcoords += 2;
            }
        }
    }
    else
    {
        GXSetArray(GX_VA_POS, pos, 8);
        if (normals)
        {
            GXSetArray(GX_VA_NRM, normals, 4);
        }
        if (colors)
        {
            GXSetArray(GX_VA_CLR0, colors, 4);
        }
        if (texcoords)
        {
            GXSetArray(GX_VA_TEX0, texcoords, (dualTexCoords ? 2 : 1) * 4);
            if (dualTexCoords)
            {
                GXSetArray(GX_VA_TEX1, texcoords + 2, 8);
            }
        }

        if (dualTexCoords)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, type);
        }
        gNGCRenderStateCache.Apply(false);
        GXCallDisplayList(pCallDL, (unsigned int)weights);
    }

    m_pc += 3;
}

void ENgcRenderer::NgcTriList(EDLEntry* pe)
{
    UpdateDrawState();
    int nVerts = ((EDLEntryCommandU16andU32*)pe)->dw[0];
    bool dualTexCoords = ((EDLEntryCommandU16andU32*)pe)->db[0];

    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    float* pos = (float*)*p32++;
    float* texcoords = (float*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;
    signed char* normals = (signed char*)*p32++;
    unsigned char* weights = (unsigned char*)*p32++;
    void* pCallDL = (void*)*p32++;

    _GXAttrType type = nVerts < kMinIndex16Verts ? GX_INDEX8 : GX_INDEX16;
    if (!pCallDL)
    {
        type = GX_DIRECT;
    }

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, type);
    if (normals)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, type);
    }
    if (colors)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, type);
    }
    if (texcoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, type);
    }
    gNGCRenderStateCache.Apply(false);

    if (weights && !pCallDL)
    {
        WeightedBlend(GX_TRIANGLES, nVerts, pos, normals, texcoords, colors, weights, dualTexCoords);
    }
    else if (!pCallDL)
    {
        GXBegin(GX_TRIANGLES, GX_VTXFMT7, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            GXPosition3f32(pos[0], pos[1], pos[2]);
            pos += 4;
            if (normals)
            {
                GXNormal3s8(normals[0], normals[1], normals[2]);
                normals += 4;
            }
            if (colors)
            {
                GXColor4u8(colors[0], colors[1], colors[2], colors[3]);
                colors += 4;
            }
            if (texcoords)
            {
                GXTexCoord2f32(texcoords[0], texcoords[1]);
                texcoords += dualTexCoords ? 4 : 2;
            }
        }
    }
    else
    {
        GXSetArray(GX_VA_POS, pos, 16);
        if (normals)
        {
            GXSetArray(GX_VA_NRM, normals, 4);
        }
        if (colors)
        {
            GXSetArray(GX_VA_CLR0, colors, 4);
        }
        if (texcoords)
        {
            GXSetArray(GX_VA_TEX0, texcoords, (dualTexCoords ? 2 : 1) * 8);
            if (dualTexCoords)
            {
                GXSetArray(GX_VA_TEX1, texcoords + 2, 16);
            }
        }

        GXCallDisplayList(pCallDL, (unsigned int)weights);
    }

    m_pc += 3;
}

void ENgcRenderer::NgcScreenTriList(EDLEntry* pe)
{
    int nVerts = ((EDLEntryCommandU16andU32*)pe)->dw[0];
    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    float* pos = (float*)*p32++;
    float* texcoords = (float*)*p32++;
    unsigned char* colors = (unsigned char*)*p32++;

    if (m_pCurrentTextures[0])
    {
        gNGCRenderStateCache.SaveState();
        SetLightingOff();
        gNGCRenderStateCache.SaveViewportState();
        gNGCRenderStateCache.SetViewportAndScissor(m_renderMode.viWidth, m_renderMode.viHeight);
        UpdateDrawState();
        gNGCRenderStateCache.SetProjection(E_NGCRS_PROJRECT, GX_PNMTX5);

        gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_NRM, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX1, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX2, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
        gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);

        gNGCRenderStateCache.SetVtxAttrType(GX_VA_POS, GX_DIRECT);
        if (colors)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_CLR0, GX_DIRECT);
        }
        if (texcoords)
        {
            gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX0, GX_DIRECT);
        }
        gNGCRenderStateCache.Apply(false);

        GXBegin(GX_TRIANGLES, GX_VTXFMT2, nVerts);
        for (int i = 0; i < nVerts; i++)
        {
            GXPosition3f32(pos[i * 3 + 0], pos[i * 3 + 1], pos[i * 3 + 2]);
            if (colors)
            {
                GXColor4u8(colors[i * 4 + 0], colors[i * 4 + 1], colors[i * 4 + 2], colors[i * 4 + 3]);
            }
            if (texcoords)
            {
                GXTexCoord2f32(texcoords[i * 2 + 0], texcoords[i * 2 + 1]);
            }
        }

        gNGCRenderStateCache.RestoreViewportState();
        gNGCRenderStateCache.RestoreState();
        gNGCRenderStateCache.SetProjection(E_NGCRS_PROJNORMAL, GX_PNMTX4);
    }

    m_pc += 2;
}

void ENgcRenderer::ReadMetrics(EDLEntry*) {}

void ENgcRenderer::Shader(EDLEntry* pe) { SetShader((ENgcShader*)((EDLEntryCommandU32*)pe)->dw[0], kNoOverrideColor); }

#pragma push
#pragma auto_inline off
static inline void SetPassZMode(ENgcRenderStateCache& cache, const EShaderRenderPassDef& rp)
{
    GXBool zTest = (rp.passFlags & E_PASS_ZTEST) ? GX_TRUE : GX_FALSE;
    GXBool zWrite = (rp.passFlags & E_PASS_ZWRITE) ? GX_TRUE : GX_FALSE;
    cache.SetZMode(zTest, GX_LEQUAL, zWrite);
}

void ENgcRenderer::SetShaderPass(int pass)
{
    gNGCRenderStateCache.SetRasterModes(m_renderPassDefs[pass].rasterModes);
    SetPassZMode(gNGCRenderStateCache, m_renderPassDefs[pass]);

    if (m_renderPassDefs[pass].passFlags & E_PASS_ALPHATEST)
    {
        unsigned char threshold = _ngcAlphaTestThresholdMultiplier * m_renderPassDefs[pass].alphaTestThreshold;
        if (m_renderPassDefs[pass].alphaTestThreshold > 0.0f && threshold == 0)
        {
            threshold = 1;
        }
        gNGCRenderStateCache.SetAlphaCompare(GX_GEQUAL, threshold, GX_AOP_AND, GX_ALWAYS, 0);
        gNGCRenderStateCache.SetZCompBeforeTex(GX_FALSE);
    }
    else
    {
        gNGCRenderStateCache.SetAlphaCompare(GX_ALWAYS, 0, GX_AOP_AND, GX_ALWAYS, 0);
        gNGCRenderStateCache.SetZCompBeforeTex(GX_TRUE);
    }
}
#pragma pop

static inline bool Vec4Differs(const EVec4& a, const EVec4& b)
{ return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w; }

void ENgcRenderer::SetShader(ENgcShader* shd, unsigned int)
{
    if (shd->m_validsig != kLiveObjectSig)
    {
        return;
    }

    m_pShader = shd;
    const EShaderDef* def = shd->GetShaderDef();
    const EShaderRenderPassDef* rp = &def->rp[0];

    if (def->geometryModes & E_GEOMETRY_LIGHTING)
    {
        if (Vec4Differs(m_material.vAmbientColor, def->mat.vAmbientColor) ||
            Vec4Differs(m_material.vDiffuseColor, def->mat.vDiffuseColor))
        {
            m_isLightSetupNeeded = true;
            m_material = def->mat;
        }
        if (!(gNGCRenderStateCache.geometryModes & E_GEOMETRY_LIGHTING))
        {
            m_isLightSetupNeeded = true;
            gNGCRenderStateCache.geometryModes |= E_GEOMETRY_LIGHTING;
        }
    }
    else
    {
        SetLightingOff();
    }

    m_passCount = def->nRenderPasses;
    for (int i = 0; i < m_passCount; i++)
    {
        m_renderPassDefs[i] = rp[i];
    }
    SetShaderPass(0);

    for (int pass = 0; pass < m_passCount; pass++)
    {
        if (rp[pass].passFlags & E_PASS_SCROLL)
        {
            m_texturePtMatrix[pass].Translate(
                EVec3(shd->m_pUpdate->vScrollPos[pass][0], shd->m_pUpdate->vScrollPos[pass][1], 0.0f));
        }
        else
        {
            m_texturePtMatrix[pass].Id();
        }
        m_texturePtMatrix[pass].PreTranslate(EVec3(def->rp[pass].vUVOffset[0], def->rp[pass].vUVOffset[1], 0.0f));
        m_texturePtMatrix[pass].PreScale(EVec3(def->rp[pass].vUVScale[0], def->rp[pass].vUVScale[1], 1.0f));
    }

    m_tevStagesSetupNeeded = true;
}

void ENgcRenderer::ScrambleRect(EDLEntry* pe)
{
    EDLEntryCommandF32* p = (EDLEntryCommandF32*)pe;
    float z = p->df[0];
    float* pp = &p->df[1];
    EVec2 ul = *(EVec2*)&pp[0];
    EVec2 lr = *(EVec2*)&pp[2];
    ScrambleRect(ul, lr, z);
}

void ENgcRenderer::ScrambleRect(const EVec2& ul, const EVec2& lr, float z)
{
    GXPokeBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXPokeAlphaMode(GX_ALWAYS, 0);
    GXDrawDone();

    float width = lr.x - ul.x;
    float height = lr.y - ul.y;
    float maxDim = width > height ? width : height;
    if (maxDim > 0.08f)
    {
        _ngcScrambleRectPixels = 16;
    }
    else if (maxDim > 0.026666665f)
    {
        _ngcScrambleRectPixels = 9;
    }
    else
    {
        _ngcScrambleRectPixels = 4;
    }

    int tx0 = (int)(ul.x * m_renderMode.fbWidth) - _ngcScrambleRectPixels;
    int ty0 = (int)(ul.y * m_renderMode.xfbHeight) - _ngcScrambleRectPixels;
    int tx1 = _ngcScrambleRectPixels + (int)(lr.x * m_renderMode.fbWidth);
    int ty1 = _ngcScrambleRectPixels + (int)(lr.y * m_renderMode.xfbHeight);
    if (tx0 < 0)
    {
        tx0 = 0;
    }
    if (ty0 < 0)
    {
        ty0 = 0;
    }
    if (tx1 < 0)
    {
        tx1 = 0;
    }
    if (ty1 < 0)
    {
        ty1 = 0;
    }

    unsigned int x0 = tx0;
    unsigned int y0 = ty0;
    unsigned int x1 = tx1;
    unsigned int y1 = ty1;
    x0 = x0 < gNGCRenderStateCache.scissor.left ?
             gNGCRenderStateCache.scissor.left :
             (x0 > gNGCRenderStateCache.scissor.width + gNGCRenderStateCache.scissor.left ?
                  gNGCRenderStateCache.scissor.width + gNGCRenderStateCache.scissor.left :
                  x0);
    y0 = y0 < gNGCRenderStateCache.scissor.top ?
             gNGCRenderStateCache.scissor.top :
             (y0 > gNGCRenderStateCache.scissor.height + gNGCRenderStateCache.scissor.top ?
                  gNGCRenderStateCache.scissor.height + gNGCRenderStateCache.scissor.top :
                  y0);
    x1 = x1 < gNGCRenderStateCache.scissor.left ?
             gNGCRenderStateCache.scissor.left :
             (x1 > gNGCRenderStateCache.scissor.width + gNGCRenderStateCache.scissor.left ?
                  gNGCRenderStateCache.scissor.width + gNGCRenderStateCache.scissor.left :
                  x1);
    y1 = y1 < gNGCRenderStateCache.scissor.top ?
             gNGCRenderStateCache.scissor.top :
             (y1 > gNGCRenderStateCache.scissor.height + gNGCRenderStateCache.scissor.top ?
                  gNGCRenderStateCache.scissor.height + gNGCRenderStateCache.scissor.top :
                  y1);

    float time = 6.0f * _pClockMan->GetSec(&_sysclock);
    unsigned long rSeed = time;
    float zNorm = 1.0f + z;
    x1 = x0 + (((_ngcScrambleRectPixels - 1) + (x1 - x0)) & ~(_ngcScrambleRectPixels - 1));
    y1 = y0 + (((_ngcScrambleRectPixels - 1) + (y1 - y0)) & ~(_ngcScrambleRectPixels - 1));
    float zFarIntVal = kMaxZ24;

    for (unsigned int x = x0; x < x1; x += _ngcScrambleRectPixels)
    {
        for (unsigned int y = y0; y < y1; y += _ngcScrambleRectPixels)
        {
            rSeed = rSeed * 1103515245 + 12345;
            int offset = rSeed % _ngcScrambleRectPixels;
            unsigned long oldValue;
            GXPeekARGB(x + offset, y + offset, &oldValue);
            oldValue |= 0xFF000000;

            unsigned long zEFB;
            GXPeekZ(x, y, &zEFB);
            float zVal = zEFB / zFarIntVal;
            if (zNorm < zVal)
            {
                for (int i = 0; i < _ngcScrambleRectPixels; i++)
                {
                    for (int j = 0; j < _ngcScrambleRectPixels; j++)
                    {
                        GXPokeARGB(x + i, y + j, oldValue);
                        unsigned long zIntVal = zNorm * zFarIntVal;
                        GXPokeZ(x + i, y + j, zIntVal);
                    }
                }
            }
        }
    }

    m_pc += 2;
}

void ENgcRenderer::VertexMorph(EDLEntry* pe)
{
    if (!m_vertexMorphingOnOff)
    {
        m_pc += 3;
        return;
    }

    int nVerts = ((EDLEntryCommandU16andU32*)pe)->dn[0];
    unsigned int* p32 = &((EDLEntryCommandU16andU32*)pe)->dw[1];
    signed short* morphDeltasArray[ESMSStrip::kNumMorphTargets];
    morphDeltasArray[0] = (signed short*)p32[1];
    morphDeltasArray[1] = (signed short*)p32[2];
    morphDeltasArray[2] = (signed short*)p32[3];
    morphDeltasArray[3] = (signed short*)p32[4];

    int morphDeltaIndex;
    signed short* pos = (signed short*)p32[0];
    Vec vecPos;
    Vec vecDelta;
    for (int i = 0; i < nVerts; i++)
    {
        OSs16tof32(&morphDeltasArray[3][i * 4 + 0], &vecPos.x);
        OSs16tof32(&morphDeltasArray[3][i * 4 + 1], &vecPos.y);
        OSs16tof32(&morphDeltasArray[3][i * 4 + 2], &vecPos.z);

        for (morphDeltaIndex = 0; morphDeltaIndex < ESMSStrip::kNumMorphTargets - 1; morphDeltaIndex++)
        {
            signed short* morphDeltas = morphDeltasArray[morphDeltaIndex];
            if (((const short*)morphDeltas)[i * 4 + 0] == 0 && ((const short*)morphDeltas)[i * 4 + 1] == 0 &&
                ((const short*)morphDeltas)[i * 4 + 2] == 0)
            {
                continue;
            }

            signed short* morphDeltas3 = &morphDeltas[i * 4];
            float morphTargetWeight = m_vertexMorphWeightsArray[morphDeltas[i * 4 + 3]];
            OSs16tof32(morphDeltas3, &vecDelta.x);
            OSs16tof32(&morphDeltas[i * 4 + 1], &vecDelta.y);
            OSs16tof32(&morphDeltas[i * 4 + 2], &vecDelta.z);
            PSVECScale(&vecDelta, &vecDelta, morphTargetWeight);
            PSVECAdd(&vecPos, &vecDelta, &vecPos);
        }

        OSf32tos16(&vecPos.x, &pos[i * 4 + 0]);
        OSf32tos16(&vecPos.y, &pos[i * 4 + 1]);
        OSf32tos16(&vecPos.z, &pos[i * 4 + 2]);
        DCStoreRangeNoSync(pos, nVerts * 8);
    }

    m_pc += 3;
}

void ENgcRenderer::VertexMorphEnd(EDLEntry*)
{
    if (m_vertexMorphingOnOff)
    {
        PPCSync();
    }
}

void ENgcRenderer::WeightedBlendInt(_GXPrimitive prim,
                                    int nVerts,
                                    short* pos,
                                    signed char* normals,
                                    short* tcs,
                                    unsigned char* colors,
                                    unsigned char* weights,
                                    bool dualTexCoords)
{
    float savedMatrices[E_NGCRS_NUM_MODEL_MATRICES][3][4];
    Vec v;
    Vec outPos;
    Vec outNorm;

    if (dualTexCoords)
    {
        gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_DIRECT);
    }

    memcpy(savedMatrices, gNGCRenderStateCache.modelMatrix, sizeof(savedMatrices));
    PSMTXIdentity(gNGCRenderStateCache.modelMatrix[0]);
    PSMTXIdentity(gNGCRenderStateCache.modelMatrix[1]);
    PSMTXIdentity(gNGCRenderStateCache.modelMatrix[2]);
    PSMTXIdentity(gNGCRenderStateCache.modelMatrix[3]);
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_MODELMATRIX;
    gNGCRenderStateCache.Apply(false);

    GXBegin(prim, GX_VTXFMT3, nVerts);
    for (int i = 0; i < nVerts; i++)
    {
        OSs16tof32(&pos[0], &v.x);
        OSs16tof32(&pos[1], &v.y);
        OSs16tof32(&pos[2], &v.z);

        int maxWeight = 0;
        int maxWeightIx = 0;
        outPos.x = outPos.y = outPos.z = 0.0f;
        for (int cm = 0; cm < E_NGCRS_NUM_MODEL_MATRICES; cm++)
        {
            unsigned char weight = weights[cm];
            if (!weight)
            {
                continue;
            }

            float fWeight;
            Vec vecWeight;
            OSu8tof32(&weight, &fWeight);
            fWeight *= 1.0f / 255.0f;
            PSMTXMultVec(savedMatrices[cm], &v, &vecWeight);
            PSVECScale(&vecWeight, &vecWeight, fWeight);
            PSVECAdd(&outPos, &vecWeight, &outPos);

            if (weight > maxWeight)
            {
                maxWeight = weight;
                maxWeightIx = cm;
            }
        }

        weights += 4;
        pos += 4;
        GXPosition3f32(outPos.x, outPos.y, outPos.z);

        if (normals)
        {
            OSs8tof32(&normals[0], &outNorm.x);
            OSs8tof32(&normals[1], &outNorm.y);
            OSs8tof32(&normals[2], &outNorm.z);
            PSMTXMultVecSR(savedMatrices[maxWeightIx], &outNorm, &outNorm);
            PSVECNormalize(&outNorm, &outNorm);
            PSVECScale(&outNorm, &outNorm, 127.0f);

            signed char nx;
            signed char ny;
            signed char nz;
            OSf32tos8(&outNorm.x, &nx);
            OSf32tos8(&outNorm.y, &ny);
            OSf32tos8(&outNorm.z, &nz);
            normals += 4;
            GXNormal3s8(nx, ny, nz);
        }

        if (colors)
        {
            GXColor4u8(colors[0], colors[1], colors[2], colors[3]);
            colors += 4;
        }
        if (tcs)
        {
            GXTexCoord2s16(tcs[0], tcs[1]);
            if (dualTexCoords)
            {
                GXTexCoord2s16(tcs[2], tcs[3]);
            }
            tcs += dualTexCoords ? 4 : 2;
        }
    }
}

ENgcRenderStateCache* ENgcRenderer::GetRenderStateCache() { return &gNGCRenderStateCache; }

void* ENgcRenderer::GetPreviousFrameBuffer(int* pWidth, int* pHeight)
{ return m_aaImpl.GetPreviousFrameBuffer(pWidth, pHeight); }

_GXRenderModeObj ENgcRenderer::GetCurrentRenderMode() { return m_renderMode; }

void* ENgcRenderer::ParticleListBegin(unsigned int iParticles, unsigned int iParticleType)
{
    m_particles = ResourceHeap()->MallocWrapper(iParticles * sizeof(EGEPackedParticle), 0);
    m_numParticles = iParticles;
    m_particleType = iParticleType;
    return m_particles;
}

void ENgcRenderer::ParticleListEnd(unsigned int iParticles)
{
    if (iParticles == 0)
    {
        ResourceHeap()->Free(m_particles);
        m_particles = NULL;
        return;
    }

    UpdateDrawState();
    EGEPackedParticle* p = (EGEPackedParticle*)m_particles;
    float m[3][4];

    gNGCRenderStateCache.SetVtxAttrType(GX_VA_PNMTXIDX, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_NRM, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX1, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrType(GX_VA_TEX2, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX3, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX4, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX5, GX_NONE);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_POS, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_CLR0, GX_DIRECT);
    gNGCRenderStateCache.SetVtxAttrTypeNoFlag(GX_VA_TEX0, GX_DIRECT);

    gNGCRenderStateCache.currentMtx = GX_PNMTX5;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;
    PSMTXTranspose(gNGCRenderStateCache.modelMatrix[0], m);
    gNGCRenderStateCache.Apply(false);

    GXBegin(GX_QUADS, GX_VTXFMT7, iParticles * 4);
    for (int i = 0; i < (int)iParticles; i++)
    {
        Vec pos;
        pos.x = p->x;
        pos.y = p->y;
        pos.z = p->z;

        Vec widthVec = { 0 };
        widthVec.x = p->width;
        Vec heightVec = { 0 };
        heightVec.y = p->height;
        Vec pos0;
        PSMTXMultVecSR(m, &widthVec, &widthVec);
        PSMTXMultVecSR(m, &heightVec, &heightVec);
        unsigned char alpha = p->a * 2;

        PSVECSubtract(&pos, &widthVec, &pos0);
        PSVECSubtract(&pos0, &heightVec, &pos0);
        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, &pos0, &pos0);
        GXPosition3f32(pos0.x, pos0.y, pos0.z);
        GXColor4u8(p->r, p->g, p->b, alpha);
        GXTexCoord2f32(p->u1, p->v1);

        PSVECAdd(&pos, &widthVec, &pos0);
        PSVECSubtract(&pos0, &heightVec, &pos0);
        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, &pos0, &pos0);
        GXPosition3f32(pos0.x, pos0.y, pos0.z);
        GXColor4u8(p->r, p->g, p->b, alpha);
        GXTexCoord2f32(p->u1, p->v2);

        PSVECAdd(&pos, &widthVec, &pos0);
        PSVECAdd(&pos0, &heightVec, &pos0);
        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, &pos0, &pos0);
        GXPosition3f32(pos0.x, pos0.y, pos0.z);
        GXColor4u8(p->r, p->g, p->b, alpha);
        GXTexCoord2f32(p->u2, p->v2);

        PSVECSubtract(&pos, &widthVec, &pos0);
        PSVECAdd(&pos0, &heightVec, &pos0);
        PSMTXMultVec(gNGCRenderStateCache.viewMatrix, &pos0, &pos0);
        GXPosition3f32(pos0.x, pos0.y, pos0.z);
        GXColor4u8(p->r, p->g, p->b, alpha);
        GXTexCoord2f32(p->u2, p->v1);

        p++;
    }

    gNGCRenderStateCache.currentMtx = GX_PNMTX4;
    gNGCRenderStateCache.modified |= E_NGCRS_MODIFIED_ANY;

    ResourceHeap()->Free(m_particles);
    m_particles = NULL;
}

void ENgcRenderer::VertexMorphWeightsList(float* weights)
{
    if (m_vertexMorphingOnOff)
    {
        memcpy(m_vertexMorphWeightsArray, weights, sizeof(m_vertexMorphWeightsArray));
    }
}

bool ENgcRenderer::EnablePrevFrameCopy(bool enable) { return m_aaImpl.EnablePrevFrameCopy(enable); }

bool ENgcRenderer::ForceDisableFullSceneAA(bool disable) { return m_aaImpl.ForceDisableAA(disable); }

void ENgcRenderer::ForceDisableFog(bool forceDisabled) { m_fogImpl.ForceDisable(forceDisabled); }

void CheckRenderFIFOError()
{
    static int count;
    if ((ENgcRenderer::s_frameAvailable ? 0 : ENgcRenderer::s_missedVBlanks) > kMaxMissedVBlanks)
    {
        count++;
        ENgcRenderer::s_frameAvailable = true;
    }
}

void SyncPerEntity(bool b)
{
    if (b)
    {
        _ngcRenderer.m_nSyncPerEntity++;
    }
    else
    {
        _ngcRenderer.m_nSyncPerEntity--;
    }
}
