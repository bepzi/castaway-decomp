#ifndef COMMON_ENGINE_CORE_E_SCHEDULER_H
#define COMMON_ENGINE_CORE_E_SCHEDULER_H

#include "common/base/core/e_thread.h"

class EDL;
class EEvent;

struct ESchedCommand
{
    unsigned int command;
    unsigned int data;
    unsigned int data2;
    unsigned int flags;
    ESchedCommand* pLast;
    ESchedCommand* pNext;
};

class EScheduler : public EThread
{
public:
    virtual ~EScheduler() {}
    virtual bool Init() = 0;
    virtual void QueueSetupFrameBuffer(int) = 0;
    virtual void QueueDisplayList(EDL*, bool) = 0;
    virtual void QueueSwapBuffer(int, int) = 0;
    virtual void QueueCompletionEvent(EEvent&) = 0;
    virtual void Flush() = 0;
    virtual void TextureLoadsComplete(ESchedCommand*) = 0;
    virtual void RenderingComplete(ESchedCommand*) = 0;
    virtual void RendFrameComplete(ESchedCommand*) = 0;
    virtual int GetLastRetraceCount() = 0;

protected:
    friend class EEngine;
    friend class ENgcRenderer;
    friend class EPs2Renderer;

    volatile int m_vblankCount;
    volatile int m_frameCount;
};

extern EScheduler* _pSched;

#endif
