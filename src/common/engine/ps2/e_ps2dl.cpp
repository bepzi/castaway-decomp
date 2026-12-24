#include "common/engine/ps2/e_ps2dl.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/ps2/e_ps2retainedrc.h"

EPs2DL* EPs2DL::s_pPending = NULL;

EPs2DL::EPs2DL() : EDL(kSegmentSize)
{
    m_pNextPending = (EPs2DL*)kLiveObjectSig;
    m_pBuffer = NULL;
    m_frame = 0;
    m_pExtraBuffers = NULL;
}

EPs2DL::~EPs2DL()
{
    if (m_pBuffer)
    {
        DMAHeap()->Free(m_pBuffer);
        m_pBuffer = NULL;
    }
    m_numDmaTags = 0;

    EPs2DLBuffer* pBuffer = m_pExtraBuffers;
    while (pBuffer)
    {
        EPs2DLBuffer* pNext = pBuffer->pNext;
        DMAHeap()->Free(pBuffer);
        pBuffer = pNext;
    }
    m_pExtraBuffers = NULL;
}

void EPs2DL::Release()
{
    if (_ps2Renderer.GetRenderedFrame() >= m_frame)
    {
        m_pNextPending = NULL;
        delete this;
    }
    else
    {
        m_pNextPending = s_pPending;
        s_pPending = this;
    }
}

void EPs2DL::DeletePending()
{
    EPs2DL** ppLink = &s_pPending;
    while (*ppLink)
    {
        EPs2DL* pDL = *ppLink;
        if (_ps2Renderer.GetRenderedFrame() >= pDL->m_frame)
        {
            *ppLink = pDL->m_pNextPending;
            delete pDL;
        }
        else
        {
            ppLink = &pDL->m_pNextPending;
        }
    }
}

uint64_t EPs2DL::GetLastPendingFrame()
{
    uint64_t lastFrame = 0;
    for (EPs2DL* pDL = s_pPending; pDL; pDL = pDL->m_pNextPending)
    {
        if (lastFrame < pDL->m_frame)
        {
            lastFrame = pDL->m_frame;
        }
    }
    return lastFrame;
}
