#include "common/engine/ngc/e_ngcscheduler.h"
#include "common/engine/graphics/edlentry.h"
#include "common/engine/graphics/e_dl.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "common/engine/ngc/e_ngcgraphics.h"
#include "common/engine/core/e_scheduler.h"
#include <revolution/GX.h>
#include "common/engine/ngc/gx_missing.h"

static const int kCommandQueueSize = 10;
static const int kSchedulerThreadPriority = 3;
static const int kSchedulerStackSize = 16384;

ENgcScheduler _ngcSched;
EScheduler* _pSched;

ENgcScheduler::ENgcScheduler() { _pSched = this; }

ENgcScheduler::~ENgcScheduler() {}

bool ENgcScheduler::Init()
{
    if (!m_commandQueue.Create(kCommandQueueSize))
    {
        return false;
    }

    SetName("Scheduler");
    if (!Create(kSchedulerThreadPriority, kSchedulerStackSize, NULL))
    {
        return false;
    }

    Start();
    return true;
}

void ENgcScheduler::QueueSetupFrameBuffer(int)
{
    _ngcRenderer.m_tevStagesSetupNeeded = true;
    _ngcRenderer.m_isLightSetupNeeded = true;
    _ngcAveClocksPerVert = 0.0f;
    _ngcAveStripLength = 0.0f;
    _ngcStrips = 0;
    _ngcVerts = 0;
    _ngcStateChangesPerFrame = 0;
    _ngcRenderer.m_frameEffectsProcessed = 0;
    _pGfx->m_frameBufferClear = _pGfx->m_frameBufferClearRequest;

    if (_ngcPerfStatsEnabled)
    {
        GXDrawDone();
        currentPerf0Stat = (currentPerf0Stat + 1) % _ngcPerf0StatCount;
        GXSetGPMetric(_ngcPerf0Stats[currentPerf0Stat].statid, GX_PERF1_CLOCKS);
        GXClearGPMetric();
    }
}

inline void ENgcRenderer::ExecuteDisplayList(ENgcRendCommand* pCmd)
{
    bool bFree = pCmd->unk[0] != 0;
    EDL* pdl = (EDL*)pCmd->pData;
    Execute(pdl->m_pStart);
    if (bFree)
    {
        _pGfx->DeallocateDL(pdl, RC_IMMEDIATE);
    }
}

static inline void NgcQueueDisplayList(EDL* pdl, bool bDeallocate)
{
    ENgcRendCommand cmd;
    cmd.pData = pdl;
    cmd.unk[0] = bDeallocate;
    _ngcRenderer.ExecuteDisplayList(&cmd);
}

void ENgcScheduler::QueueDisplayList(EDL* pdl, bool bDeallocate) { NgcQueueDisplayList(pdl, bDeallocate); }

void ENgcScheduler::QueueCompletionEvent(EEvent& event)
{
    ENgcRendCommand cmd;
    cmd.type = 3;
    cmd.pData = &event;
    _ngcRenderer.EndFrame(&cmd);
}

void ENgcScheduler::QueueSwapBuffer(int, int)
{
    _vertsperframe = _ngcVerts;
    _aveclockspervert = _ngcAveClocksPerVert;
    _avestriplength = _ngcAveStripLength;
    _ngcFrameCount++;
}

void ENgcScheduler::Flush() { GXDrawDone(); }

void ENgcScheduler::TextureLoadsComplete(ESchedCommand*) {}

void ENgcScheduler::RenderingComplete(ESchedCommand*) {}

int ENgcScheduler::GetLastRetraceCount() { return 1; }

void ENgcScheduler::Main()
{
    unsigned int msg;
    while (true)
    {
        m_commandQueue.Receive(&msg, true);
        FreeSchedCommand((ESchedCommand*)msg);
    }
}

void ENgcScheduler::FreeSchedCommand(ESchedCommand* p)
{
    m_commandPoolMutex.Acquire(ESyncObject::kWaitForever);
    if (p)
    {
        *(void**)p = m_commandPool.m_pFreeObjHead;
        m_commandPool.m_pFreeObjHead = p;
    }
    m_commandPoolMutex.Release();
}
