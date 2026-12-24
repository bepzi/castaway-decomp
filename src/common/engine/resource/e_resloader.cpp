#include "common/base/core/e_automutex.h"
#include "common/base/core/e_debug.h"
#include <string.h>
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_semaphore.h"
#include "common/base/core/e_linkedlist.h"
#include "common/base/core/e_event.h"
#include "common/base/core/e_thread.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_resloader.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/engine/core/e_app.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/resource/eresloadcmd.h"
#include "common/engine/resource/eresloadcmdresult.h"
#include "common/engine/resource/queuelist.h"
#include "common/base/stdio/ea_printf.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/ps2discfileman.h"
#endif

class EResIndexHeader
{
public:
    EResIndexHeader(void* pData) { SetData(pData); }
    int GetNumOffsets() { return m_pWords[0]; }
    unsigned int GetHeaderSize() { return (m_pWords[0] + 1) * sizeof(EResIndexWord) + sizeof(EResIndexWord); }
    unsigned int GetTotalSize() { return m_pWords[m_pWords[0] + 1]; }
    const char* GetDataType(int i) { return m_pData + GetOffset(i); }
    EResIndexWord* GetIndex(int i) { return (EResIndexWord*)(m_pData + GetOffset(i + 1)); }
    void SetData(void* pData)
    {
        m_pData = (char*)pData;
        m_pWords = (EResIndexWord*)pData;
    }
    unsigned int GetOffset(int i) { return m_pWords[i + 1]; }

private:
    EResIndexWord* m_pWords;
    char* m_pData;
};

EResourceLoader::EResourceLoader() {}

EResourceLoader::~EResourceLoader() {}

EResLoadCmdResult::EResLoadCmdResult() : bFinished(false), id(0), uLength(0) {}

EResLoadCmd::EResLoadCmd()
{
    cmd = kResLoadCmdNone;
    pManager = NULL;
    id = 0;
    pSourceFile = NULL;
    uStartOffset = 0;
    uLength = 0;
    pResult = NULL;
    bWait = true;
    nInitialCount = 1;
    LSN = -1;
}

class EResLoaderMsgPriQueue
{
public:
    EResLoaderMsgPriQueue();
    ~EResLoaderMsgPriQueue();
    int GetCount() { return m_count; }
    bool Create(int size);
    void Destroy();
    bool IsEmpty();
    void GetStats(int& count, int& maxSent, int& totalSent, int& size);
    int GetNumLoads(EResourceManager* pManager);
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

EResLoaderMsgPriQueue::EResLoaderMsgPriQueue()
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

EResLoaderMsgPriQueue::~EResLoaderMsgPriQueue()
{
    if (m_size)
    {
        Destroy();
    }
}

bool EResLoaderMsgPriQueue::IsEmpty()
{
    m_mutex.Lock();
    bool isEmpty = m_QueueHead == NULL;
    m_mutex.Unlock();
    return isEmpty;
}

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
            QueueList* pNode = &m_CmdPool[i];
            pNode->Msg() = 0;
            pNode->Prev() = NULL;
            pNode->Next() = &m_CmdPool[i] + 1;

            if (i == size - 1)
            {
                pNode->Next() = NULL;
            }
            if (i != 0)
            {
                pNode->Prev() = &m_CmdPool[i] - 1;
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

void EResLoaderMsgPriQueue::Destroy()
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

void EResLoaderMsgPriQueue::GetStats(int& count, int& maxSent, int& totalSent, int& size)
{
    count = m_count;
    maxSent = m_maxSent;
    totalSent = m_totalSent;
    size = m_size;
}

int EResLoaderMsgPriQueue::GetNumLoads(EResourceManager* pManager)
{
    int count = 0;
    m_mutex.Lock();
    for (QueueList* pQueue = m_QueueHead; pQueue; pQueue = pQueue->Next())
    {
        EResLoadCmd* cmd = (EResLoadCmd*)pQueue->Msg();
        if (cmd && cmd->cmd == kResLoadCmdLoadResource && cmd->pManager == pManager)
        {
            count++;
        }
    }

    m_mutex.Unlock();
    return count;
}

bool EResLoaderMsgPriQueue::IsInQueue(EResourceManager* pManager, unsigned int id)
{
    if (!pManager)
    {
        return false;
    }

    m_mutex.Lock();
    for (QueueList* pQueue = m_QueueHead; pQueue; pQueue = pQueue->Next())
    {
        EResLoadCmd* cmd = (EResLoadCmd*)pQueue->Msg();
        if (cmd && cmd->cmd == kResLoadCmdLoadResource && cmd->pManager == pManager && cmd->id == id)
        {
            m_mutex.Unlock();
            return true;
        }
    }

    m_mutex.Unlock();
    return false;
}

bool EResLoaderMsgPriQueue::CollapseDelRef(EResourceManager* pManager, unsigned int id)
{
    if (!pManager || id == 0)
    {
        return false;
    }

    m_mutex.Lock();
    for (QueueList* pQueue = m_QueueHead; pQueue; pQueue = pQueue->Next())
    {
        EResLoadCmd* cmd = (EResLoadCmd*)pQueue->Msg();
        if (cmd && cmd->cmd == kResLoadCmdLoadResource && cmd->pManager == pManager && cmd->id == id)
        {
            cmd->cmd = kResLoadCmdNone;
            m_mutex.Unlock();
            return true;
        }
    }

    m_mutex.Unlock();
    return false;
}

#define COUNT_SENT_MESSAGE()                   \
    do                                         \
    {                                          \
        m_totalSent++;                         \
        m_count++;                             \
        if ((unsigned int)m_count > m_maxSent) \
        {                                      \
            m_maxSent = m_count;               \
        }                                      \
    } while (0)

bool EResLoaderMsgPriQueue::Send(unsigned int msg, bool bWait)
{
    bool success = m_inSema.Acquire(bWait ? ESyncObject::kWaitForever : 0);
    if (!success)
    {
        return false;
    }

    m_mutex.Lock();
    QueueList* pNode = m_FreeList;
    m_FreeList = pNode->Next();
    if (m_FreeList)
    {
        m_FreeList->Prev() = NULL;
    }

    pNode->Next() = NULL;
    pNode->Prev() = NULL;
    pNode->Msg() = msg;

    pNode->Next() = m_QueueHead;
    if (m_QueueHead)
    {
        m_QueueHead->Prev() = pNode;
    }
    m_QueueHead = pNode;

    COUNT_SENT_MESSAGE();
    m_mutex.Unlock();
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

    m_mutex.Lock();
    if (pMsgOut)
    {
        QueueList* pNode;
        if (!m_QueueCurPos)
        {
            pNode = m_QueueHead;
            while (pNode && pNode->Next())
            {
                pNode = pNode->Next();
            }
            m_QueueCurPos = pNode;
        }

        *pMsgOut = m_QueueCurPos->Msg();
        if (m_QueueHead == m_QueueCurPos)
        {
            m_QueueHead = NULL;
            if (m_QueueCurPos->Next())
            {
                m_QueueHead = m_QueueCurPos->Next();
            }
        }

        pNode = m_QueueCurPos;
        if (pNode->Prev())
        {
            pNode->Prev()->Next() = pNode->Next();
            if (m_QueueCurPos->Next())
            {
                m_QueueCurPos->Next()->Prev() = m_QueueCurPos->Prev();
            }
        }
        else if (pNode->Next())
        {
            pNode->Next()->Prev() = NULL;
        }

        m_QueueCurPos = m_QueueCurPos->Prev();
        // POTENTIAL RETAIL BUG: m_FreeList can be NULL
        m_FreeList->Prev() = pNode;
        pNode->Next() = m_FreeList;
        pNode->Prev() = NULL;
        m_FreeList = pNode;
        m_count--;
    }

    m_mutex.Unlock();
    m_inSema.Release();
    return true;
}

#if defined(EA_PLATFORM_PS2)
static const int kLoaderThreadPriority = 95;
#elif defined(EA_PLATFORM_REVOLUTION)
static const int kLoaderThreadPriority = 17;
#else
static const int kLoaderThreadPriority = 1;
#endif
static const int kLoaderStackSize = 32768;
static const int kSectorShift = 11; // 2048 byte sectors
static const int kMaxOpenAttempts = 10;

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
    virtual void EnableReloads(bool allowReloads) { m_allowReloads = allowReloads; }
    virtual void PauseLoads() { m_pauseLoads = true; }
    virtual void UnPauseLoads()
    {
        m_pauseLoads = false;
        m_pauseLoadingNow.Signal();
    }
    virtual bool AreLoadsPaused() { return m_pauseLoads; }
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

void EResourceLoaderImpl::GetQueueStats(int& count, int& maxSent, int& totalSent, int& size)
{ m_commandQueue.GetStats(count, maxSent, totalSent, size); }

int EResourceLoaderImpl::GetQueuedCommandCount() { return m_commandQueue.GetCount(); }

bool EResourceLoaderImpl::IsBusy() { return (!m_pauseLoads && m_commandQueue.GetCount() != 0) || m_isbusy; }

EResourceLoaderImpl::EResourceLoaderImpl() : m_pauseLoadingNow(1)
{
    m_bInitialized = false;
    for (int i = 0; i < kNumGlobalIndices; i++)
    {
        m_pGlobalIndex[i] = NULL;
    }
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
#if !defined(EA_PLATFORM_REVOLUTION)
    EThread::Destroy();
#endif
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
    sendCommand(pCmd);
    flushEvent.Wait();
}

EResIndexWord* EResourceLoaderImpl::AddManager(EResourceManager* pManager)
{
    EAutoMutex mutex(m_dataMutex);
    m_resManList.AddTail(pManager);
    return getIndexPointer(pManager->m_dataType);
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
        if (m_commandQueue.GetCount() < kMaxQueuedCommands && m_commandQueue.GetCount() > kMaxCommandsBeforeWait)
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

        sendCommand(pCmd);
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
    sendCommand(pCmd);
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

        sendCommand(pCmd);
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

    sendCommand(pCmd);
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

        sendCommand(pCmd);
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
    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        if (stricmp(pManager->m_dataType, szDataType) == 0)
        {
            return pManager;
        }
    }
    return NULL;
}

void EResourceLoaderImpl::OpenFiles()
{
    FlushCommandQueue();
    EAutoMutex fmutex2(m_dataMutex);
    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        pManager->GetArchiveFile();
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
    sendCommand(pCmd);
    FlushCommandQueue();
}

void EResourceLoaderImpl::AddRefDelRefAllResources()
{
    EAutoMutex mutex(m_dataMutex);
    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        if (pManager->m_nManagerType == EResourceManager::kManagerTypeDatasets)
        {
            pManager->AddDelRefAll();
            pManager->FreeUnreferencedResources();
        }
    }
}

bool EResourceLoaderImpl::FreeOverFlowUnreferencedResources()
{
    bool freed = false;
    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        freed = pManager->FreeOverFlowUnreferencedResources() || freed;
    }
    return freed;
}

bool EResourceLoaderImpl::FreeUnreferencedResources()
{
    bool freed = false;
    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        freed = pManager->FreeUnreferencedResources() || freed;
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
    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        count += pManager->GetUnreferencedResourceCount();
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

    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        pManager->m_pIndex = NULL;
    }
}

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
        int retriesLeft = kMaxOpenAttempts;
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
            unsigned char* pData = indexBuffer;
            EResIndexHeader header(indexBuffer);
            pFile->Read(pData, sizeof(EResIndexWord));
            pData += sizeof(EResIndexWord);
            unsigned int headerSize = header.GetHeaderSize();
            pFile->Read(pData, headerSize - sizeof(EResIndexWord));

            unsigned int totalSize = header.GetTotalSize();
            m_pGlobalIndex[currentIndexNum] = MainHeap()->MallocWrapper(totalSize, 0);
            memcpy(m_pGlobalIndex[currentIndexNum], indexBuffer, headerSize);
            pFile->Read((char*)m_pGlobalIndex[currentIndexNum] + headerSize, totalSize - headerSize);
            _eorFileSys.Destroy(pFile);
        }

        indexPath.Empty();
    }

    for (EResourceManager* pManager = m_resManList.Head(); pManager; pManager = m_resManList.Next(pManager))
    {
        pManager->m_pIndex = getIndexPointer(pManager->m_dataType);
    }
}

EResIndexWord* EResourceLoaderImpl::getIndexPointer(const EString& dataType)
{
    for (int currentIndexNum = 0; currentIndexNum < kNumGlobalIndices; currentIndexNum++)
    {
        void* index = m_pGlobalIndex[currentIndexNum];
        if (!index)
        {
            continue;
        }

        EResIndexHeader header(index);
        int numOffsets = header.GetNumOffsets();
        for (int i = 0; i < numOffsets; i += 2)
        {
            if (dataType.CompareNoCase(header.GetDataType(i)) == 0)
            {
                return header.GetIndex(i);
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
            endPos = pSourceFile->Tell() + uLength;
        }
    }
    else if (!pSourceFile)
    {
#if defined(EA_PLATFORM_PS2)
        _discFileMan.StopAllStreaming();
#endif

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

    if (endPos && pSourceFile->Tell() != endPos)
    {
        pSourceFile->Seek(endPos, EFile::ST_SET);
    }

    return result;
}
