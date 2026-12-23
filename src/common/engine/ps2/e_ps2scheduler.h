#ifndef COMMON_ENGINE_PS2_E_PS2SCHEDULER_H
#define COMMON_ENGINE_PS2_E_PS2SCHEDULER_H

#include "common/engine/core/e_scheduler.h"

class EPs2Scheduler : public EScheduler
{
public:
    EPs2Scheduler() { _pSched = this; }
    virtual ~EPs2Scheduler();
    virtual bool Init();
    virtual void QueueSetupFrameBuffer(int);
    virtual void QueueDisplayList(EDL*, bool);
    virtual void QueueSwapBuffer(int, int);
    virtual void QueueCompletionEvent(EEvent&);
    virtual void Flush();
    virtual void TextureLoadsComplete(ESchedCommand*);
    virtual void RenderingComplete(ESchedCommand*);
    virtual void RendFrameComplete(ESchedCommand*);
    virtual int GetLastRetraceCount();
};

extern EPs2Scheduler _ps2Scheduler;

#endif
