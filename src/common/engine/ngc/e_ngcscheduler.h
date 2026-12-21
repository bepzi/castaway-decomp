#ifndef COMMON_ENGINE_NGC_E_NGCSCHEDULER_H
#define COMMON_ENGINE_NGC_E_NGCSCHEDULER_H

#include "common/base/core/e_growpool.h"
#include "common/base/core/e_msgqueue.h"
#include "common/base/core/e_mutex.h"
#include "common/engine/core/e_scheduler.h"

class EDL;
class EEvent;
struct ESchedCommand;

class TGrowPool : public EGrowPool
{
public:
    TGrowPool() { m_blockSize = 24; }
};

class EScheduler;
extern EScheduler* _pSched;

class ENgcScheduler : public EScheduler
{
public:
    ENgcScheduler();
    virtual ~ENgcScheduler();
    virtual void Main();
    virtual bool Init();
    virtual void QueueSetupFrameBuffer(int);
    virtual void QueueDisplayList(EDL* pdl, bool bDeallocate);
    virtual void QueueSwapBuffer(int, int);
    virtual void QueueCompletionEvent(EEvent& event);
    virtual void Flush();
    virtual void TextureLoadsComplete(ESchedCommand*);
    virtual void RenderingComplete(ESchedCommand*);
    virtual void RendFrameComplete(ESchedCommand*) {}
    virtual int GetLastRetraceCount();
    void FreeSchedCommand(ESchedCommand* p);

protected:
    EMsgQueue m_commandQueue;
    TGrowPool m_commandPool;
    EMutex m_commandPoolMutex;
};

extern int _vertsperframe;
extern float _aveclockspervert;
extern float _avestriplength;
extern float _ngcAveClocksPerVert;
extern float _ngcAveStripLength;
extern int _ngcStrips;
extern int _ngcVerts;
extern int _ngcFrameCount;
extern int _ngcStateChangesPerFrame;

#endif
