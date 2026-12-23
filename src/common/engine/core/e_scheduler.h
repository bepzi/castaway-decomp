#ifndef COMMON_ENGINE_CORE_E_SCHEDULER_H
#define COMMON_ENGINE_CORE_E_SCHEDULER_H

#include "common/base/core/e_thread.h"

class EDL;
class EEvent;
struct ESchedCommand;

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

private:
    friend class ENgcRenderer;

    int m_vblankCount;
    int m_frameCount;
};

extern EScheduler* _pSched;

#endif
