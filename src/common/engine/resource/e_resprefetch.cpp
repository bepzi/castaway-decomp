#include "common/engine/resource/e_resprefetch.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/manager/e_scratchbuffman.h"
#include "common/engine/core/e_app.h"
#include "common/base/core/e_event.h"

enum EPrefetchMsgType
{
    E_PF_CANCEL = 0,
    E_PF_BEGIN = 1,
    E_PF_FLUSH = 2,
    E_PF_TERMINATE = 3
};

struct EPrefetchMsg
{
    EPrefetchMsgType type;
    unsigned int resId;
    EResource* pResource;
    EResourceManager* pResMan;
    EEvent* pReply;
};

EResPrefetch _resPrefetch;

EResPrefetch::~EResPrefetch()
{
    if (m_initOccured)
    {
        m_msgQueue.Destroy();
    }
    EThread::Destroy();
}

void EResPrefetch::TerminateThread()
{
    EPrefetchMsg* pMsg = new EPrefetchMsg;
    pMsg->type = E_PF_TERMINATE;
    m_msgQueue.Send((unsigned int)pMsg, true);
}

static const int kMaxQueuedMsgs = 2048;
#if defined(EA_PLATFORM_PS2)
static const int kPrefetchThreadPriority = 96;
#elif defined(EA_PLATFORM_REVOLUTION)
static const int kPrefetchThreadPriority = 23;
#else
static const int kPrefetchThreadPriority = 2;
#endif
static const int kPrefetchStackSize = 8192;

bool EResPrefetch::Init()
{
    m_buffSize = _scratchBuffMan.m_buffSize;
    m_blockSize = _pApp->GetPrefetchBlockSize();
    m_nBlocksInBuffer = m_blockSize ? m_buffSize / m_blockSize : 0;

    if (!m_msgQueue.Create(kMaxQueuedMsgs))
    {
        return false;
    }

    SetName("Resource Prefetcher");
    if (!EThread::Create(kPrefetchThreadPriority, kPrefetchStackSize, NULL))
    {
        return false;
    }

    EThread::Start();
    m_initOccured = true;
    return true;
}

void EResPrefetch::Shutdown()
{
    Flush();
    TerminateThread();
    m_msgQueue.Destroy();
#if !defined(EA_PLATFORM_REVOLUTION)
    EThread::Destroy();
#endif
    m_initOccured = false;
}

void EResPrefetch::AcquireBuffer(void* pBuff, unsigned int)
{
    m_pBuffHead = (unsigned char*)pBuff;
    m_nBlocksRead = 0;
    m_pBuffPos = (unsigned char*)pBuff;
}

void EResPrefetch::ReleasedBuffer(EScratchBuffUser*) { Reset(); }

#pragma auto_inline off
void EResPrefetch::DoBegin(EPrefetchMsg* pMsg)
{
    if (m_buffSize)
    {
        _scratchBuffMan.TryAcquireBuffer(this, __FILE__, SOURCE_LINE(248));
        m_pResMan = pMsg->pResMan;
        m_resId = pMsg->resId;
        m_resPos = m_resHeadPos = m_pResMan->GetPos(m_resId);
        m_resSize = m_pResMan->GetSize(m_resId);
        m_nBlocksInRes = m_resSize / m_blockSize;
        m_resFinalBlockSize = m_resSize % m_blockSize;
        m_loading = true;
        m_loadProgress = 0.0f;
    }

    delete pMsg;
}
#pragma auto_inline reset

void UseScratchBuff()
{
    EScratchBuffUser user;
    _scratchBuffMan.TryAcquireBuffer(&user, __FILE__, __LINE__);
    _scratchBuffMan.ReleaseBuffer(&user);
}

void EResPrefetch::LoadAnotherBlock()
{
    if (m_resSize > m_buffSize)
    {
        if (m_nBlocksRead < m_nBlocksInBuffer)
        {
            m_pResMan->ReadData(m_pBuffPos, m_resPos, m_blockSize);
            m_pBuffPos += m_blockSize;
            m_resPos += m_blockSize;
            m_nBlocksRead++;
            m_loadProgress = (float)m_nBlocksRead / (float)m_nBlocksInBuffer;
        }

        if (m_nBlocksRead == m_nBlocksInBuffer)
        {
            m_loading = false;
            m_loadProgress = 1.0f;
        }
    }
    else if (m_nBlocksRead < m_nBlocksInRes)
    {
        m_pResMan->ReadData(m_pBuffPos, m_resPos, m_blockSize);
        m_pBuffPos += m_blockSize;
        m_resPos += m_blockSize;
        m_nBlocksRead++;
        m_loadProgress = (float)m_nBlocksRead / m_nBlocksInRes;

        if (m_resFinalBlockSize == 0 && m_nBlocksRead == m_nBlocksInRes)
        {
            m_loading = false;
            m_loadProgress = 1.0f;
        }
    }
    else if (m_resFinalBlockSize)
    {
        m_pResMan->ReadData(m_pBuffPos, m_resPos, m_resFinalBlockSize);
        m_pBuffPos += m_resFinalBlockSize;
        m_resPos += m_resFinalBlockSize;
        m_loading = false;
        m_loadProgress = 1.0f;
    }
}

void EResPrefetch::Main()
{
    for (;;)
    {
        unsigned int msgAddr = 0;
        if (m_msgQueue.Receive(&msgAddr, !m_loading))
        {
            EPrefetchMsg* pMsg = (EPrefetchMsg*)msgAddr;
            switch (pMsg->type)
            {
                case E_PF_TERMINATE:
                    delete pMsg;
                    return;
                case E_PF_CANCEL:
                    EResPrefetch::ReleasedBuffer(NULL);
                    pMsg->pReply->Signal();
                    break;
                case E_PF_BEGIN:
                    DoBegin(pMsg);
                    break;
                case E_PF_FLUSH:
                    while (m_loading)
                    {
                        LoadAnotherBlock();
                    }
                    if (pMsg->pReply)
                    {
                        pMsg->pReply->Signal();
                    }
                    break;
            }
        }
        else
        {
            LoadAnotherBlock();
        }
    }
}

void EResPrefetch::Flush()
{
    if (!m_loading)
    {
        return;
    }

    EEvent ev(1);
    EPrefetchMsg msg;
    msg.pReply = &ev;
    msg.type = E_PF_FLUSH;
    msg.pResMan = NULL;
    msg.pResource = NULL;
    msg.resId = -1;

    m_msgQueue.Send((unsigned int)&msg, true);
    ev.Wait();
}

void EResPrefetch::Cancel()
{
    EEvent ev(1);
    EPrefetchMsg msg;
    msg.pReply = &ev;
    msg.type = E_PF_CANCEL;
    msg.pResMan = NULL;
    msg.pResource = NULL;
    msg.resId = -1;

    m_msgQueue.Send((unsigned int)&msg, true);
    ev.Wait();
}

void EResPrefetch::Begin(EResourceManager* pResMan, EResource* pResource, unsigned int resId)
{
    Cancel();

    EPrefetchMsg* pMsg = new EPrefetchMsg;
    pMsg->type = E_PF_BEGIN;
    pMsg->resId = resId;
    pMsg->pResource = pResource;
    pMsg->pResMan = pResMan;
    m_msgQueue.Send((unsigned int)pMsg, true);
}

float EResPrefetch::GetLoadProgress() const { return m_loading ? m_loadProgress : 1.0f; }
