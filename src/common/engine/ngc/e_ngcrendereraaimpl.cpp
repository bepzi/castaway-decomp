#include "common/engine/ngc/e_ngcrendereraaimpl.h"
#include <EABase/eabase.h>
#include <string.h>
#include <revolution/GX.h>
#include "common/base/e_standard_heap.h"

#include "common/engine/ngc/gx_missing.h"

EA_ALIGNED(unsigned char, NGCRendererAAImpl::garbageBuffer[2560], 32);
const unsigned char NGCRendererAAImpl::kVerticalFilterOn[7] = { 7, 10, 10, 10, 10, 10, 7 };
const unsigned char NGCRendererAAImpl::kAASamplePatternOn[12][2] = {
    { 3, 3 }, { 10, 5 }, { 5, 10 }, { 7, 2 }, { 2, 7 },  { 9, 9 },
    { 7, 2 }, { 2, 7 },  { 9, 9 },  { 3, 3 }, { 10, 5 }, { 5, 10 },
};

NGCRendererAAImpl::NGCRendererAAImpl(_GXRenderModeObj& renderMode, unsigned char*& xFrameBuffer)
    : m_bCopyPrevFrame(false)
    , m_forceDisabled(false)
    , m_renderMode(renderMode)
    , m_xFrameBuffer(xFrameBuffer)
    , m_prevFrameTexMem(NULL)
{
}

NGCRendererAAImpl::~NGCRendererAAImpl() { MainHeap()->Free(m_prevFrameTexMem); }

void NGCRendererAAImpl::Init()
{
    memcpy(m_renderMode.vfilter, kVerticalFilterOn, sizeof(kVerticalFilterOn));
    m_renderMode.aa = FALSE;
    memcpy(m_renderMode.sample_pattern, kAASamplePatternOn, sizeof(kAASamplePatternOn));
    m_prevFrameTexMem = MainHeap()->MallocAlignedWrapper(
        GXGetTexBufferSize(m_renderMode.fbWidth >> 1, m_renderMode.efbHeight >> 1, GX_TF_RGB565, FALSE, 0), 32, 0, 0);
}

void* NGCRendererAAImpl::GetPreviousFrameBuffer(int* pWidth, int* pHeight)
{
    *pWidth = m_renderMode.fbWidth >> 1;
    *pHeight = m_renderMode.efbHeight >> 1;
    return m_prevFrameTexMem;
}

bool NGCRendererAAImpl::EnablePrevFrameCopy(bool enable)
{
    bool prev = m_bCopyPrevFrame;
    m_bCopyPrevFrame = enable;
    return prev;
}

bool NGCRendererAAImpl::ForceDisableAA(bool disable)
{
    bool retVal = m_forceDisabled;
    m_forceDisabled = disable;
    return retVal;
}

int NGCRendererAAImpl::GetNumberOfFullScenePasses() { return 1; }

void NGCRendererAAImpl::BeginFullScenePass(int)
{
    GXSetDither(TRUE);
    GXSetPixelFmt(GX_PF_RGBA6_Z24, GX_ZC_LINEAR);
    GXSetCopyFilter(FALSE, m_renderMode.sample_pattern, TRUE, m_renderMode.vfilter);
    GXSetScissor(0, 0, m_renderMode.fbWidth, m_renderMode.xfbHeight);
    GXSetScissorBoxOffset(0, 0);
}

void NGCRendererAAImpl::EndFullScenePass(int) {}

void NGCRendererAAImpl::EndFrame()
{
    if (m_bCopyPrevFrame)
    {
        GXSetTexCopySrc(0, 0, m_renderMode.fbWidth, m_renderMode.efbHeight);
        GXSetTexCopyDst(m_renderMode.fbWidth >> 1, m_renderMode.efbHeight >> 1, GX_TF_RGB565, GX_TRUE);
        GXCopyTex(m_prevFrameTexMem, GX_FALSE);
    }
    GXSetDispCopySrc(0, 0, m_renderMode.fbWidth, m_renderMode.efbHeight);
    GXCopyDisp(m_xFrameBuffer, GX_TRUE);
}
