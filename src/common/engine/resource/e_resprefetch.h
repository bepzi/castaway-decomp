#ifndef COMMON_ENGINE_RESOURCE_E_RESPREFETCH_H
#define COMMON_ENGINE_RESOURCE_E_RESPREFETCH_H

#include "common/base/core/e_msgqueue.h"
#include "common/engine/manager/e_scratchbuffman.h"
#include "common/engine/resource/e_resprefetchfile.h"
class EScratchBuffMan;
#include "common/base/core/e_thread.h"

struct EPrefetchMsg;
class EResourceManager;
class EScratchBuffUser;

class EResPrefetch : public EScratchBuffUser, public EThread
{
public:
    EResPrefetch()
    {
        m_blockSize = 0xDEADBEAF;
        m_buffSize = 0xDEADBEAF;
        m_nBlocksInBuffer = 0xDEADBEAF;
        Reset();
        m_initOccured = false;
    }

    virtual void AcquireBuffer(void* pBuff, unsigned int);
    virtual void ReleasedBuffer(EScratchBuffUser*);
    virtual ~EResPrefetch();
    int GetQueuedMsgCount() { return m_msgQueue.GetCount(); }
    bool IsIdle() const { return !m_loading; }
    virtual bool CanReleaseBuffer() { return !m_loading && (m_msgQueue.GetCount() ? true : false); }
    bool IsLoadComplete() const { return m_loadProgress >= 1.0f; }
    virtual void Main();
    virtual void TerminateThread();
    bool Init();
    void Shutdown();
    void DoBegin(EPrefetchMsg* pMsg);
    void LoadAnotherBlock();
    void Flush();
    void Cancel();
    void Begin(EResourceManager* pResMan, EResource* pResource, unsigned int resId);
    float GetLoadProgress() const;
    void Reset()
    {
        m_pResMan = NULL;
        m_resId = 0;
        m_resPos = 0;
        m_resHeadPos = 0;
        m_resSize = 0;
        m_nBlocksInRes = 0;
        m_resFinalBlockSize = 0;
        m_nBlocksRead = 0;
        m_pBuffPos = NULL;
        m_pBuffHead = NULL;
        m_loadProgress = 0.0f;
        m_loading = false;

        if (_scratchBuffMan.IsCurrentOwner(this))
        {
            _scratchBuffMan.ReleaseBuffer(this);
        }
    }

protected:
    EResPrefetchFile m_preFetchFile;
    EMsgQueue m_msgQueue;
    bool m_initOccured;
    EResourceManager* m_pResMan;
    unsigned int m_resId;
    unsigned int m_resPos;
    unsigned int m_resSize;
    unsigned int m_resHeadPos;
    unsigned int m_nBlocksInRes;
    unsigned int m_resFinalBlockSize;
    unsigned int m_blockSize;
    unsigned int m_buffSize;
    unsigned int m_nBlocksInBuffer;
    unsigned int m_nBlocksRead;
    unsigned char* m_pBuffPos;
    unsigned char* m_pBuffHead;
    float m_loadProgress;
    bool m_loading;
};

#endif
