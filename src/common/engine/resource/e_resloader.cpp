#include "common/base/core/e_automutex.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_linkedlist.h"

#include <string.h>
#include "common/base/core/e_mutex.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsemaphore.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2semaphore.h"
#endif
#include "common/base/core/e_linkedlist.h"
#include "common/base/core/e_event.h"
#include "common/base/core/e_thread.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_resloader.h"
#include "common/base/core/e_file.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcfilesystem.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2filesystem.h"
#endif
#include "common/engine/core/e_app.h"
#include "common/engine/resource/eresloadcmd.h"
#include "common/engine/resource/eresloadcmdresult.h"
#include "common/engine/resource/queuelist.h"
#include "common/base/stdio/ea_printf.h"

class EResLoaderMsgPriQueue
{
public:
    EResLoaderMsgPriQueue()
    {
        m_size = 0;
        m_autoAllocated = false;
        m_totalSent = 0;
        m_maxSent = 0;
        m_QueueHead = NULL;
        m_QueueCurPos = NULL;
        m_FreeList = NULL;
        m_CmdPool = NULL;
        m_count = 0;
    }
    void Destroy()
    {
        m_size = 0;
        m_inSema.Destroy();
        m_outSema.Destroy();
        if (m_autoAllocated)
        {
            MainHeap()->Free(m_CmdPool);
            m_CmdPool = NULL;
            m_autoAllocated = false;
        }
    }
    ~EResLoaderMsgPriQueue()
    {
        if (m_size)
        {
            Destroy();
        }
    }
    bool Create(int size);
    bool IsInQueue(EResourceManager* pManager, unsigned int id);
    bool CollapseDelRef(EResourceManager* pManager, unsigned int id);
    bool Send(unsigned int msg, bool bWait);
    bool Receive(unsigned int* pMsgOut, bool bWait);

protected:
    EMutex m_mutex;
    ESemaphore m_inSema;
    ESemaphore m_outSema;
    int m_size;
    int m_count;
    bool m_autoAllocated;
    unsigned int m_totalSent;
    unsigned int m_maxSent;
    QueueList* m_QueueHead;
    QueueList* m_QueueCurPos;
    QueueList* m_FreeList;
    QueueList* m_CmdPool;

private:
    friend class EResourceLoaderImpl;
};

static const int kLoaderThreadPriority = 17;
static const int kLoaderStackSize = 32768;
static const int kSectorShift = 11; // 2048 byte sectors

class EResourceLoaderImpl : public EResourceLoader, private EThread
{
public:
    static const int kNumGlobalIndices = 2;
    static const int kMaxQueuedCommands = 1500;
    static const int kMaxCommandsBeforeWait = 243;

public:
    virtual void Init();
    virtual void Shutdown();
    virtual void TerminateThread();
    virtual bool IsCallingThread();
    virtual void Update();
    virtual void FlushCommandQueue();
    virtual EResIndexWord* AddManager(EResourceManager* pManager);
    virtual void RemoveManager(EResourceManager* pManager);
    virtual EResource* Load(EResourceManager* pManager,
                            unsigned int id,
                            EFile* pSourceFile,
                            unsigned int uStartOffset,
                            unsigned int uLength,
                            bool bWait);
    virtual bool CollapseDelRef(EResourceManager* pManager, unsigned int id);
    virtual void Unload(EResourceManager* pManager, unsigned int id);
    virtual bool IsInQueue(EResourceManager* pManager, unsigned int id);
    virtual unsigned int ReadData(EFile* pSourceFile,
                                  void* pBuffer,
                                  unsigned int uStartOffset,
                                  unsigned int uLength,
                                  bool bWait,
                                  EResLoadCmdResult* pResult);
    virtual unsigned int ReadData(EResourceManager* manager,
                                  void* pBuffer,
                                  unsigned int uStartOffset,
                                  unsigned int uLength,
                                  bool bWait,
                                  EResLoadCmdResult* pResult);
    virtual unsigned int WriteData(EFile* pDestFile,
                                   void* pBuffer,
                                   unsigned int uStartOffset,
                                   unsigned int uLength,
                                   bool bWait,
                                   EResLoadCmdResult* pResult);
    virtual void GetQueueStats(int& count, int& maxSent, int& totalSent, int& size);
    virtual int GetQueuedCommandCount();
    virtual bool IsBusy();
    virtual EResourceManager* FindResourceManager(const char* szDataType);
    virtual void OpenFiles();
    virtual void CloseArchiveFile(EResourceManager* manager);
    virtual void AddRefDelRefAllResources();
    virtual bool FreeUnreferencedResources();
    virtual bool FreeOverFlowUnreferencedResources();
    virtual bool FreeUnreferencedResources(const char* resourceType);
    virtual int GetUnreferencedResourceCount();
    virtual int GetUnreferencedResourceCount(const char* resourceType);
    virtual void EnableReloads(bool allowReloads);
    virtual void PauseLoads();
    virtual void UnPauseLoads();
    virtual bool AreLoadsPaused();
    virtual ~EResourceLoaderImpl();
    virtual void Main();
    EResourceLoaderImpl();
    void sendCommand(EResLoadCmd* pCmd);
    EResourceManager* FindResourceManagerInternal(const char* szDataType);
    void freeGlobalIndex();
    void allocateGlobalIndex();
    EResIndexWord* getIndexPointer(const EString& dataType);
    bool ProcessMessage(unsigned int msg);
    EResource* DoLoadResource(EResourceManager* pManager,
                              unsigned int id,
                              EFile* pSourceFile,
                              unsigned int uStartOffset,
                              unsigned int uLength);

private:
    TLinkedList<EResourceManager, offsetof(EResourceManager, m_pLast), offsetof(EResourceManager, m_pNext)>
        m_resManList;
    bool m_bInitialized;
    void* m_pGlobalIndex[kNumGlobalIndices];
    EMutex m_dataMutex;
    EResLoaderMsgPriQueue m_commandQueue;
    bool m_allowReloads;
    volatile bool m_isbusy;
    bool m_pauseLoads;
    EEvent m_pauseLoadingNow;
};

EResourceLoaderImpl _resLoader;
EResourceLoader* _pResLoader;

EResourceLoader::~EResourceLoader() {}

bool EResLoaderMsgPriQueue::Create(int size)
{
    m_CmdPool = (QueueList*)MainHeap()->MallocWrapper(size * sizeof(*m_CmdPool), 0);
    m_autoAllocated = true;
    bool inRet = m_inSema.Create(size, size);
    bool outRet = m_outSema.Create(size, 0);
    if (m_CmdPool && inRet && outRet)
    {
        m_FreeList = m_CmdPool;
        for (int i = 0; i < size; i++)
        {
            QueueList* temp = &m_CmdPool[i];
            temp->m_pMsgs = 0;
            temp->m_prev = NULL;
            temp->m_next = &m_CmdPool[i] + 1;

            if (i == size - 1)
            {
                temp->m_next = NULL;
            }
            if (i != 0)
            {
                temp->m_prev = &m_CmdPool[i] - 1;
            }
        }

        m_size = size;
        return true;
    }

    if (m_autoAllocated)
    {
        MainHeap()->Free(m_CmdPool);
        m_CmdPool = NULL;
        m_autoAllocated = false;
    }
    if (inRet)
    {
        m_inSema.Destroy();
    }
    if (outRet)
    {
        m_outSema.Destroy();
    }

    return false;
}

bool EResLoaderMsgPriQueue::IsInQueue(EResourceManager* pManager, unsigned int id)
{
    if (!pManager)
    {
        return false;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    QueueList* pQueue = m_QueueHead;
    while (pQueue)
    {
        EResLoadCmd* cmd = (EResLoadCmd*)pQueue->m_pMsgs;
        if (cmd && cmd->cmd == kResLoadCmdLoadResource && cmd->pManager == pManager && cmd->id == id)
        {
            m_mutex.Release();
            return true;
        }
        pQueue = pQueue->m_next;
    }

    m_mutex.Release();
    return false;
}

bool EResLoaderMsgPriQueue::CollapseDelRef(EResourceManager* pManager, unsigned int id)
{
    if (!pManager || id == 0)
    {
        return false;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    QueueList* pQueue = m_QueueHead;
    while (pQueue)
    {
        EResLoadCmd* cmd = (EResLoadCmd*)pQueue->m_pMsgs;
        if (cmd && cmd->cmd == kResLoadCmdLoadResource && cmd->pManager == pManager && cmd->id == id)
        {
            cmd->cmd = kResLoadCmdNone;
            m_mutex.Release();
            return true;
        }
        pQueue = pQueue->m_next;
    }

    m_mutex.Release();
    return false;
}

bool EResLoaderMsgPriQueue::Send(unsigned int msg, bool bWait)
{
    bool success = m_inSema.Acquire(bWait ? ESyncObject::kWaitForever : 0);
    if (!success)
    {
        return false;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    QueueList* pNode = m_FreeList;
    m_FreeList = pNode->m_next;
    if (m_FreeList)
    {
        m_FreeList->m_prev = NULL;
    }

    pNode->m_next = NULL;
    pNode->m_prev = NULL;
    pNode->m_pMsgs = msg;

    pNode->m_next = m_QueueHead;
    if (m_QueueHead)
    {
        m_QueueHead->m_prev = pNode;
    }
    m_QueueHead = pNode;

    m_totalSent++;
    m_count++;
    if ((unsigned int)m_count > m_maxSent)
    {
        m_maxSent = m_count;
    }

    m_mutex.Release();
    m_outSema.Release();
    return true;
}

bool EResLoaderMsgPriQueue::Receive(unsigned int* pMsgOut, bool bWait)
{
    bool success = m_outSema.Acquire(bWait ? ESyncObject::kWaitForever : 0);
    if (!success)
    {
        return false;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pMsgOut)
    {
        if (!m_QueueCurPos)
        {
            QueueList* pQueue = m_QueueHead;
            while (pQueue && pQueue->m_next)
            {
                pQueue = pQueue->m_next;
            }
            m_QueueCurPos = pQueue;
        }

        *pMsgOut = m_QueueCurPos->m_pMsgs;
        if (m_QueueHead == m_QueueCurPos)
        {
            m_QueueHead = NULL;
            if (m_QueueCurPos->m_next)
            {
                m_QueueHead = m_QueueCurPos->m_next;
            }
        }

        QueueList* pNode = m_QueueCurPos;
        if (pNode->m_prev)
        {
            pNode->m_prev->m_next = pNode->m_next;
            if (m_QueueCurPos->m_next)
            {
                m_QueueCurPos->m_next->m_prev = m_QueueCurPos->m_prev;
            }
        }
        else if (pNode->m_next)
        {
            pNode->m_next->m_prev = NULL;
        }

        m_QueueCurPos = m_QueueCurPos->m_prev;
        // POTENTIAL RETAIL BUG: m_FreeList can be NULL
        m_FreeList->m_prev = pNode;
        pNode->m_next = m_FreeList;
        pNode->m_prev = NULL;
        m_FreeList = pNode;
        m_count--;
    }

    m_mutex.Release();
    m_inSema.Release();
    return true;
}

void EResourceLoaderImpl::GetQueueStats(int& count, int& maxSent, int& totalSent, int& size)
{
    count = m_commandQueue.m_count;
    maxSent = m_commandQueue.m_maxSent;
    totalSent = m_commandQueue.m_totalSent;
    size = m_commandQueue.m_size;
}

int EResourceLoaderImpl::GetQueuedCommandCount() { return m_commandQueue.m_count; }

bool EResourceLoaderImpl::IsBusy() { return (!m_pauseLoads && m_commandQueue.m_count != 0) || m_isbusy; }

EResourceLoaderImpl::EResourceLoaderImpl() : m_pauseLoadingNow(1)
{
    m_bInitialized = false;
    m_pGlobalIndex[0] = NULL;
    m_pGlobalIndex[1] = NULL;
    m_allowReloads = false;
    m_pauseLoads = false;
    m_isbusy = false;
    _pResLoader = this;
}

EResourceLoaderImpl::~EResourceLoaderImpl() { _pResLoader = NULL; }

void EResourceLoaderImpl::Shutdown()
{
    FlushCommandQueue();
    TerminateThread();
    m_commandQueue.Destroy();
    for (int i = 0; i < kNumGlobalIndices; i++)
    {
        MainHeap()->Free(m_pGlobalIndex[i]);
        m_pGlobalIndex[i] = NULL;
    }
    m_bInitialized = false;
    m_isbusy = false;
}

void EResourceLoaderImpl::TerminateThread()
{
    EResLoadCmd* pCmd = new EResLoadCmd;
    pCmd->cmd = kResLoadCmdTerminate;
    sendCommand(pCmd);
}

bool EResourceLoaderImpl::IsCallingThread() { return EThread::IsCallingThread(); }

void EResourceLoaderImpl::Init()
{
    m_isbusy = false;
    allocateGlobalIndex();
    m_commandQueue.Create(kMaxQueuedCommands);
    SetName("Resource Loader");
    EThread::Create(kLoaderThreadPriority, kLoaderStackSize, NULL);
    EThread::Start();
    m_pauseLoads = false;
    m_bInitialized = true;
}

void EResourceLoaderImpl::Update() {}

void EResourceLoaderImpl::sendCommand(EResLoadCmd* pCmd) { m_commandQueue.Send((unsigned int)pCmd, true); }

void EResourceLoaderImpl::FlushCommandQueue()
{
    if (IsCallingThread())
    {
        return;
    }

    EEvent flushEvent(1);
    EResLoadCmd* pCmd = new EResLoadCmd;
    pCmd->cmd = kResLoadCmdFlush;
    pCmd->pFlushEvent = &flushEvent;
    m_commandQueue.Send((unsigned int)pCmd, true);
    flushEvent.Wait();
}

EResIndexWord* EResourceLoaderImpl::AddManager(EResourceManager* pManager)
{
    EAutoMutex mutex(m_dataMutex);
    m_resManList.AddTail(pManager);
    return getIndexPointer(EString(pManager->m_dataType));
}

void EResourceLoaderImpl::RemoveManager(EResourceManager* pManager)
{
    if (!m_bInitialized)
    {
        return;
    }
    FlushCommandQueue();
    EAutoMutex mutex(m_dataMutex);
    m_resManList.Remove(pManager);
}

bool EResourceLoaderImpl::CollapseDelRef(EResourceManager* pManager, unsigned int id)
{ return m_commandQueue.CollapseDelRef(pManager, id); }

bool EResourceLoaderImpl::IsInQueue(EResourceManager* pManager, unsigned int id)
{ return m_commandQueue.IsInQueue(pManager, id); }

EResource* EResourceLoaderImpl::Load(EResourceManager* pManager,
                                     unsigned int id,
                                     EFile* pSourceFile,
                                     unsigned int uStartOffset,
                                     unsigned int uLength,
                                     bool bWait)
{
    EResource* result = NULL;
    if (IsCallingThread())
    {
        result = DoLoadResource(pManager, id, pSourceFile, uStartOffset, uLength);
    }
    else
    {
        if (m_commandQueue.m_count < kMaxQueuedCommands && m_commandQueue.m_count > kMaxCommandsBeforeWait)
        {
            bWait = true;
        }

        EResLoadCmd* pCmd = new EResLoadCmd;
        pCmd->cmd = kResLoadCmdLoadResource;
        pCmd->id = id;
        pCmd->pManager = pManager;
        pCmd->pSourceFile = pSourceFile;
        pCmd->uStartOffset = uStartOffset;
        pCmd->uLength = uLength;
        pCmd->bWait = bWait;

        EFile* pfile = pManager->GetArchiveFile();
        if (id == 1 && bWait)
        {
            pfile = NULL;
        }
        if (pfile && !bWait)
        {
            unsigned int LSN = pfile->GetLSN();
            if (LSN)
            {
                unsigned int offset = 0;
                unsigned int length = 0;
                pManager->LookupId(id, offset, length);
                pCmd->LSN = LSN + (offset >> kSectorShift);
            }
        }

        m_commandQueue.Send((unsigned int)pCmd, true);
        if (bWait)
        {
            FlushCommandQueue();
            result = pManager->GetRef(id);
            if (_pApp)
            {
                E_ASSERT(_pApp->IsCallingThread());
            }
        }
    }

    return result;
}

void EResourceLoaderImpl::Unload(EResourceManager* pManager, unsigned int id)
{
    if (!pManager || id == 0)
    {
        return;
    }
    if (IsCallingThread())
    {
        pManager->DelRef(id, EResourceManager::ENABLE_CACHING);
        return;
    }

    EResLoadCmd* pCmd = new EResLoadCmd;
    pCmd->cmd = kResLoadCmdUnloadResource;
    pCmd->id = id;
    pCmd->pManager = pManager;
    pCmd->pSourceFile = NULL;
    pCmd->uStartOffset = 0;
    pCmd->uLength = 0;
    pCmd->bWait = false;
    m_commandQueue.Send((unsigned int)pCmd, true);
}

unsigned int EResourceLoaderImpl::ReadData(EFile* pSourceFile,
                                           void* pBuffer,
                                           unsigned int uStartOffset,
                                           unsigned int uLength,
                                           bool bWait,
                                           EResLoadCmdResult* pResult)
{
    unsigned int result = 0;
    if (IsCallingThread())
    {
        pSourceFile->Seek(uStartOffset, EFile::ST_SET);
        result = pSourceFile->Read(pBuffer, uLength);
        if (pResult)
        {
            pResult->id = 0;
            pResult->uLength = result;
            pResult->bFinished = true;
        }
    }
    else
    {
        EResLoadCmd* pCmd = new EResLoadCmd;
        pCmd->cmd = kResLoadCmdReadData;
        pCmd->id = 0;
        pCmd->pManager = NULL;
        pCmd->pSourceFile = pSourceFile;
        pCmd->uStartOffset = uStartOffset;
        pCmd->uLength = uLength;
        pCmd->bWait = bWait;
        pCmd->pBuffer = pBuffer;
        pCmd->pResult = pResult;

        m_commandQueue.Send((unsigned int)pCmd, true);
        if (bWait)
        {
            FlushCommandQueue();
            result = pCmd->uLength;
            delete pCmd;
        }
    }

    return result;
}

unsigned int EResourceLoaderImpl::ReadData(EResourceManager* manager,
                                           void* pBuffer,
                                           unsigned int uStartOffset,
                                           unsigned int uLength,
                                           bool bWait,
                                           EResLoadCmdResult* pResult)
{
    unsigned int result = 0;
    if (IsCallingThread())
    {
        // POTENTIAL RETAIL BUG: pResult isn't filled
        return ReadData(manager->GetArchiveFile(), pBuffer, uStartOffset, uLength, true, NULL);
    }

    EResLoadCmd* pCmd = new EResLoadCmd;
    pCmd->cmd = kResLoadCmdReadData;
    pCmd->id = 0;
    pCmd->pManager = manager;
    pCmd->pSourceFile = NULL;
    pCmd->uStartOffset = uStartOffset;
    pCmd->uLength = uLength;
    pCmd->bWait = bWait;
    pCmd->pBuffer = pBuffer;
    pCmd->pResult = pResult;

    EFile* pfile = manager->GetArchiveFile();
    if (pfile)
    {
        unsigned int LSN = pfile->GetLSN();
        if (LSN)
        {
            pCmd->LSN = LSN + (uStartOffset >> kSectorShift);
        }
    }

    m_commandQueue.Send((unsigned int)pCmd, true);
    if (bWait)
    {
        FlushCommandQueue();
        result = pCmd->uLength;
        delete pCmd;
    }
    return result;
}

unsigned int EResourceLoaderImpl::WriteData(EFile* pDestFile,
                                            void* pBuffer,
                                            unsigned int uStartOffset,
                                            unsigned int uLength,
                                            bool bWait,
                                            EResLoadCmdResult* pResult)
{
    unsigned int result = 0;
    if (IsCallingThread())
    {
        pDestFile->Seek(uStartOffset, EFile::ST_SET);
        result = pDestFile->Write(pBuffer, uLength);
        if (pResult)
        {
            pResult->id = 0;
            pResult->uLength = result;
            pResult->bFinished = true;
        }
    }
    else
    {
        EResLoadCmd* pCmd = new EResLoadCmd;
        pCmd->cmd = kResLoadCmdWriteData;
        pCmd->id = 0;
        pCmd->pManager = NULL;
        pCmd->pSourceFile = pDestFile;
        pCmd->uStartOffset = uStartOffset;
        pCmd->uLength = uLength;
        pCmd->bWait = bWait;
        pCmd->pBuffer = pBuffer;
        pCmd->pResult = pResult;

        m_commandQueue.Send((unsigned int)pCmd, true);
        if (bWait)
        {
            FlushCommandQueue();
            result = pCmd->uLength;
            delete pCmd;
        }
    }

    return result;
}

EResourceManager* EResourceLoaderImpl::FindResourceManager(const char* szDataType)
{
    EAutoMutex mutex(m_dataMutex);
    return FindResourceManagerInternal(szDataType);
}

inline EResourceManager* EResourceLoaderImpl::FindResourceManagerInternal(const char* szDataType)
{
    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        if (stricmp(pManager->m_dataType, szDataType) == 0)
        {
            return pManager;
        }
        pManager = m_resManList.Next(pManager);
    }
    return NULL;
}

void EResourceLoaderImpl::OpenFiles()
{
    FlushCommandQueue();
    EAutoMutex fmutex2(m_dataMutex);
    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        pManager->GetArchiveFile();
        pManager = m_resManList.Next(pManager);
    }
}

void EResourceLoaderImpl::CloseArchiveFile(EResourceManager* manager)
{
    if (manager->m_bSeqAccess)
    {
        return;
    }

    if (IsCallingThread())
    {
        EAutoMutex fmutex2(m_dataMutex);
        manager->CloseArchiveFile();
        return;
    }

    EResLoadCmd* pCmd = new EResLoadCmd;
    pCmd->cmd = kResLoadCmdCloseArchiveFile;
    pCmd->pManager = manager;
    pCmd->bWait = false;
    m_commandQueue.Send((unsigned int)pCmd, true);
    FlushCommandQueue();
}

void EResourceLoaderImpl::AddRefDelRefAllResources()
{
    EAutoMutex mutex(m_dataMutex);
    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        if (pManager->m_nManagerType == EResourceManager::kManagerTypeDatasets)
        {
            pManager->AddDelRefAll();
            pManager->FreeUnreferencedResources();
        }
        pManager = m_resManList.Next(pManager);
    }
}

bool EResourceLoaderImpl::FreeOverFlowUnreferencedResources()
{
    bool freed = false;
    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        freed = pManager->FreeOverFlowUnreferencedResources() || freed;
        pManager = m_resManList.Next(pManager);
    }
    return freed;
}

bool EResourceLoaderImpl::FreeUnreferencedResources()
{
    bool freed = false;
    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        freed = pManager->FreeUnreferencedResources() || freed;
        pManager = m_resManList.Next(pManager);
    }
    return freed;
}

bool EResourceLoaderImpl::FreeUnreferencedResources(const char* resourceType)
{
    EAutoMutex lock(m_dataMutex);
    EResourceManager* pManager = FindResourceManagerInternal(resourceType);
    if (pManager)
    {
        return pManager->FreeUnreferencedResources();
    }
    return false;
}

int EResourceLoaderImpl::GetUnreferencedResourceCount()
{
    int count = 0;
    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        count += pManager->GetUnreferencedResourceCount();
        pManager = m_resManList.Next(pManager);
    }
    return count;
}

int EResourceLoaderImpl::GetUnreferencedResourceCount(const char* resourceType)
{
    EAutoMutex lock(m_dataMutex);
    int count = 0;
    EResourceManager* pManager = FindResourceManagerInternal(resourceType);
    if (pManager)
    {
        count = pManager->GetUnreferencedResourceCount();
    }
    return count;
}

inline void EResourceLoaderImpl::freeGlobalIndex()
{
    for (int i = 0; i < kNumGlobalIndices; i++)
    {
        if (m_pGlobalIndex[i])
        {
            MainHeap()->Free(m_pGlobalIndex[i]);
            m_pGlobalIndex[i] = NULL;
        }
    }

    for (EResourceManager* p = m_resManList.Head(); p; p = m_resManList.Next(p))
    {
        p->m_pIndex = NULL;
    }
}

struct EResIndexInfo
{
    EResIndexInfo(unsigned char* pBuffer) : headerSize(0), totalSize(0), pIndex((EResIndexWord*)pBuffer) {}

    unsigned int headerSize;
    unsigned int totalSize;
    EResIndexWord* pIndex;
};

void EResourceLoaderImpl::allocateGlobalIndex()
{
    freeGlobalIndex();
    for (int currentIndexNum = 0; currentIndexNum < kNumGlobalIndices; currentIndexNum++)
    {
        EString indexPath("DATA/INDEX");
        if (currentIndexNum > 0)
        {
            char buffer[16];
            Sprintf(buffer, "%d", currentIndexNum);
            indexPath += buffer;
        }
        indexPath += ".IND";

        EFile* pFile;
        int retriesLeft = 10;
        do
        {
            _eorFileSys.Create(pFile, indexPath, "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
            if (!pFile)
            {
                retriesLeft--;
            }
        } while (!pFile && retriesLeft > 0);

        if (pFile)
        {
            unsigned char indexBuffer[256];
            EResIndexInfo info(indexBuffer);
            pFile->Read(info.pIndex, sizeof(*info.pIndex));
            info.headerSize = (info.pIndex[0] + 1) * sizeof(*info.pIndex) + sizeof(*info.pIndex);
            pFile->Read(indexBuffer + sizeof(*info.pIndex), info.headerSize - sizeof(*info.pIndex));

            info.totalSize = info.pIndex[info.pIndex[0] + 1];
            m_pGlobalIndex[currentIndexNum] = MainHeap()->MallocWrapper(info.totalSize, 0);
            memcpy(m_pGlobalIndex[currentIndexNum], indexBuffer, info.headerSize);
            pFile->Read((char*)m_pGlobalIndex[currentIndexNum] + info.headerSize, info.totalSize - info.headerSize);
            _eorFileSys.Destroy(pFile);
        }
        indexPath.Empty();
    }

    EResourceManager* pManager = m_resManList.Head();
    while (pManager)
    {
        pManager->m_pIndex = getIndexPointer(EString(pManager->m_dataType));
        pManager = m_resManList.Next(pManager);
    }
}

struct EResIndexCount
{
    EResIndexCount(void* index) : count(((EResIndexWord*)index)[0]) {}

    int count;
};

EResIndexWord* EResourceLoaderImpl::getIndexPointer(const EString& dataType)
{
    for (int currentIndexNum = 0; currentIndexNum < kNumGlobalIndices; currentIndexNum++)
    {
        void* index = m_pGlobalIndex[currentIndexNum];
        if (!index)
        {
            continue;
        }

        EResIndexCount header(index);
        for (int i = 0; i < header.count; i += 2)
        {
            if (dataType.CompareNoCase((const char*)index + ((EResIndexWord*)index)[i + 1]) == 0)
            {
                return (EResIndexWord*)((char*)index + ((EResIndexWord*)index)[i + 2]);
            }
        }
    }
    return NULL;
}

void EResourceLoaderImpl::Main()
{
    unsigned int msg;
    while (true)
    {
        m_isbusy = false;
        bool received = m_commandQueue.Receive(&msg, true);

        if (m_pauseLoads)
        {
            m_pauseLoadingNow.Wait();
        }

        m_isbusy = true;
        if (received && !ProcessMessage(msg))
        {
            return;
        }
        EThread::ValidateAllStacks();
    }
}

bool EResourceLoaderImpl::ProcessMessage(unsigned int msg)
{
    EResLoadCmd* pCmd = (EResLoadCmd*)msg;
    if (pCmd)
    {
        switch (pCmd->cmd)
        {
            case kResLoadCmdNone:
                delete pCmd;
                break;
            case kResLoadCmdTerminate:
                delete pCmd;
                return false;
            case kResLoadCmdFlush:
                pCmd->pFlushEvent->Signal();
                delete pCmd;
                ResourceHeap()->Compact();
                break;

            case kResLoadCmdLoadResource:
                ResourceHeap()->Compact();
                ValidateStack();
                EResource* res;
                if (pCmd->pManager && !pCmd->pManager->TryIncrementResource(pCmd->id, &res))
                {
                    res =
                        DoLoadResource(pCmd->pManager, pCmd->id, pCmd->pSourceFile, pCmd->uStartOffset, pCmd->uLength);
                }

                if (pCmd->pResult)
                {
                    pCmd->pResult->id = pCmd->id;
                    pCmd->pResult->uLength = pCmd->uLength;
                    pCmd->pResult->bFinished = true;
                }

                delete pCmd;
                ValidateStack();
                break;

            case kResLoadCmdUnloadResource:
                ValidateStack();
                pCmd->pManager->DelRef(pCmd->id, EResourceManager::ENABLE_CACHING);
                delete pCmd;
                ValidateStack();
                break;

            case kResLoadCmdReadData:
                if (pCmd->pManager)
                {
                    pCmd->pSourceFile = pCmd->pManager->GetArchiveFile();
                }

                if (pCmd->pSourceFile)
                {
                    pCmd->pSourceFile->Seek(pCmd->uStartOffset, EFile::ST_SET);
                    pCmd->uLength = pCmd->pSourceFile->Read(pCmd->pBuffer, pCmd->uLength);
                    if (pCmd->pResult)
                    {
                        pCmd->pResult->id = 0;
                        pCmd->pResult->uLength = pCmd->uLength;
                        pCmd->pResult->bFinished = true;
                    }
                }

                if (!pCmd->bWait)
                {
                    delete pCmd;
                }
                break;

            case kResLoadCmdWriteData:
                if (pCmd->pSourceFile)
                {
                    pCmd->pSourceFile->Seek(pCmd->uStartOffset, EFile::ST_SET);
                    pCmd->uLength = pCmd->pSourceFile->Write(pCmd->pBuffer, pCmd->uLength);
                    if (pCmd->pResult)
                    {
                        pCmd->pResult->id = 0;
                        pCmd->pResult->uLength = pCmd->uLength;
                        pCmd->pResult->bFinished = true;
                    }
                }

                if (!pCmd->bWait)
                {
                    delete pCmd;
                }
                break;

            case kResLoadCmdCloseArchiveFile:
                pCmd->pManager->CloseArchiveFile();
                delete pCmd;
                break;
            case kResLoadCmdReloadResources:
                delete pCmd;
                break;
        }
    }

    return true;
}

EResource* EResourceLoaderImpl::DoLoadResource(EResourceManager* pManager,
                                               unsigned int id,
                                               EFile* pSourceFile,
                                               unsigned int uStartOffset,
                                               unsigned int uLength)
{
    EFile* overrideFile = NULL;
    unsigned int endPos = 0;
    if (pSourceFile)
    {
        if (pManager->m_nManagerType == EResourceManager::kManagerTypeSimDatas)
        {
            pSourceFile->Seek(uStartOffset, EFile::ST_SET);
        }
        else
        {
            endPos = uLength + pSourceFile->Tell();
        }
    }
    else if (!pSourceFile)
    {
        if (!pManager->LookupId(id, uStartOffset, uLength))
        {
            return NULL;
        }

        pSourceFile = pManager->GetArchiveFile();
        if (!pSourceFile)
        {
            return NULL;
        }

        pSourceFile->Seek(uStartOffset, EFile::ST_SET);
    }

    ValidateStack();
    EResource* result = pManager->AllocateAndLoadResource(pSourceFile, uLength, id);
    if (overrideFile)
    {
        _eorFileSys.Destroy(overrideFile);
    }
    ValidateStack();

    if (result)
    {
        if (result->GetResSize() == 0)
        {
            result->SetResSize(uLength);
        }
        pManager->AddResource(result, id, true);
        if (!endPos)
        {
            pManager->LogResourceLoad(result);
        }
    }

    if (endPos && endPos != pSourceFile->Tell())
    {
        pSourceFile->Seek(endPos, EFile::ST_SET);
    }
    return result;
}

void EResourceLoaderImpl::EnableReloads(bool allowReloads) { m_allowReloads = allowReloads; }

void EResourceLoaderImpl::PauseLoads() { m_pauseLoads = true; }

void EResourceLoaderImpl::UnPauseLoads()
{
    m_pauseLoads = false;
    m_pauseLoadingNow.Signal();
}

bool EResourceLoaderImpl::AreLoadsPaused() { return m_pauseLoads; }
