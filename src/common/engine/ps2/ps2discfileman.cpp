#include "common/engine/ps2/ps2discfileman.h"
#include "common/base/core/e_thread.h"
#include "common/base/e_standard_heap.h"
#include "common/base/e_standard_trace.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include <ctype.h>
#include <eekernel.h>
#include <libcdvd.h>
#include <string.h>

struct EPs2DiscStream
{
    EPs2DiscFile* m_pFile;
    EPs2DiscStreamBuffer* m_pBuffer;
    EMutex* m_pMutex;
};

struct EPs2DiscStreamConfig
{
    int spuBufferSize;
    int iopBufferSize;
    int eeBufferSize;
};

struct EPs2ArchiveStream
{
    const char* pszName;
    int stream;
    int priority;
};

static const int kDiscBufferAlignment = 64;
static const int kDumpBufferSize = 65536 + kDiscBufferAlignment;
static const int kSkipBufferSize = 1024;
static const int kFastLoadThreadPriority = 92;
static const int kFastLoadStackSize = 16384;
static const int kReadThreadPriority = 94;
static const int kReadStackSize = 4096;
static const int kClearedStackSize = 2048;
static const int kMonitorThreadPriority = 93;
static const int kMonitorStackSize = 4096;
static const int kVBlanksAfterDiscError = 15;
static const int kFirstStreamSpuAddress = 0x5010;
static const int kNoSpuBuffer = 1;
static const unsigned int kMaxFastLoadRetries = 7;
static const int kStreamPollMicroseconds = 33333;
static const int kMaxStreamPolls = 30;
static const int kStopPollMicroseconds = 1000;
static const int kMusicChannel = 46;
static const int kMusicChildChannel = 47;
static const int kMusicHeaderSize = 4096;
static const int kMihSize = 64;
static const int kLowestPriority = 256;
static char* const kNoWaitAddress = (char*)0xFFFFFFFF;

extern unsigned char _gp[];

EPs2DiscFileManager _discFileMan;

static EA_ALIGNED(char, s_readStack[kReadStackSize], 64);
static EPs2DiscStream s_streams[EPs2DiscFileManager::kNumStreams];
static EA_ALIGNED(char, s_dumpBuffer[kDumpBufferSize], 64);

static EPs2DiscStreamConfig s_streamConfigs[EPs2DiscFileManager::kNumStreams] = { { 0, 65536, 131072 },
                                                                                  { 0, 65536, 0 },
                                                                                  { 65536, 65536, 0 },
                                                                                  { 65536, 0, 0 },
                                                                                  { 0, 32768, 0 } };

static int s_monitorThreadId = -1;

static EPs2ArchiveStream s_archiveStreams[] = { { "MOVIES.ARC", EPs2DiscFileManager::kStreamMovie, 20 },
                                                { "AUDIOSTR.ARC", EPs2DiscFileManager::kStreamMusic, 30 },
                                                { "SAMPLES.ARC", EPs2DiscFileManager::kStreamSamples, 40 },
                                                { "", EPs2DiscFileManager::kStreamDefault, kLowestPriority } };

inline void EPs2DiscFile::SetReadTarget(const EPs2DiscReadRequest& request)
{
    m_request.m_handle = request.m_handle;
    m_request.m_pBuffer = request.m_pBuffer;
    m_request.m_size = request.m_size;
}

inline void EPs2DiscFile::WaitForData()
{
    UnlockStream();
    m_mutex.Release();
    m_dataEvent.Wait();
    m_mutex.Acquire(ESyncObject::kWaitForever);
    LockStream();
}

inline void EPs2DiscFileManager::RestartOtherFiles(EPs2DiscFile* pFile)
{
    int stream = pFile->m_stream;
    for (int i = 0; i < m_numFiles; i++)
    {
        if (&m_pFiles[i] == pFile)
        {
            continue;
        }

        m_pFiles[i].m_mutex.Acquire(ESyncObject::kWaitForever);
        if (m_pFiles[i].m_stream == stream)
        {
            m_pFiles[i].m_bRestart = true;
        }
        m_pFiles[i].m_mutex.Release();
    }
}

inline void EPs2DiscFile::EndStreaming()
{
    m_bStreaming = false;
    m_bRestart = true;
    m_bFastLoad = false;
    _discFileMan.RestartOtherFiles(this);

    if (m_pRingBuffer)
    {
        SAFE_DELETE(m_pRingBuffer);
    }
    if (m_pStreamingEvent)
    {
        SAFE_DELETE(m_pStreamingEvent);
    }
}

static inline int ContinueFastLoadAt(char* pAddress) { return (int)pAddress | SOUND_FASTLOAD_CONTINUE; }

int EPs2DiscFileManager::FastLoadCallback()
{
    SOUND_FastLoadInfo info;
    SOUND_GetFastLoadInfo(&info);

    EPs2DiscFile* pFile = _discFileMan.GetFileByIndex(info.fileHandle);
    if (!pFile)
    {
        return SOUND_FASTLOAD_STOP;
    }
    if (info.status > SOUND_FASTLOAD_FINISHED)
    {
        return SOUND_FASTLOAD_IGNORE;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_bStreaming)
    {
        int result;
        int loadedSize = info.loadedSize;
        pFile->m_pRingBuffer->AdvanceWrite(loadedSize);

        if (info.status != SOUND_FASTLOAD_LOADING)
        {
            pFile->m_bStreamingDone = true;
            result = SOUND_FASTLOAD_STOP;
        }
        else if (pFile->m_pRingBuffer->GetNumFreeBlocks())
        {
            result = ContinueFastLoadAt(pFile->m_pRingBuffer->GetWritePointer());
        }
        else
        {
            result = SOUND_FASTLOAD_STOP;
            pFile->m_bStreamingStalled = true;
        }

        pFile->m_pStreamingEvent->Signal();
        pFile->m_mutex.Release();
        return result;
    }

    if (pFile->m_bFastLoad && pFile != s_streams[pFile->m_stream].m_pFile)
    {
        pFile->m_bEndReached = info.status == SOUND_FASTLOAD_FINISHED;
        pFile->m_mutex.Release();
        return ContinueFastLoadAt(s_dumpBuffer);
    }

    if (!pFile->m_bFastLoad || !pFile->m_pStreamBuffer)
    {
        pFile->m_bEndReached = info.status == SOUND_FASTLOAD_FINISHED;
        pFile->m_mutex.Release();
        return SOUND_FASTLOAD_CONTINUE;
    }

    pFile->LockStream();
    if (pFile->m_pStreamBuffer->m_pWrite != info.address)
    {
        if (pFile->m_bRestart)
        {
            if (info.status == SOUND_FASTLOAD_FINISHED && pFile->m_retryCount < kMaxFastLoadRetries - 1)
            {
                pFile->m_retryCount = kMaxFastLoadRetries - 1;
            }
            if (++pFile->m_retryCount == kMaxFastLoadRetries)
            {
                pFile->m_dataEvent.Signal();
            }
        }

        pFile->UnlockStream();
        pFile->m_mutex.Release();
        return ContinueFastLoadAt(s_dumpBuffer);
    }

    bool bSignal = false;
    char* pWrite = pFile->m_pStreamBuffer->m_pWrite + info.loadedSize;
    char* pRead = pFile->m_pStreamBuffer->m_pRead;
    if (pFile->m_bWaitingForData == true)
    {
        int available = pWrite - pRead;
        if (available >= pFile->m_request.m_size || info.status == SOUND_FASTLOAD_FINISHED)
        {
            if (available > pFile->m_request.m_size)
            {
                available = pFile->m_request.m_size;
            }

            memcpy(pFile->m_request.m_pBuffer, pRead, available);
            pRead += available;
            pFile->m_bytesRead += available;
            pFile->m_bWaitingForData = false;
            bSignal = true;
        }
        else
        {
            if (available > 0)
            {
                memcpy(pFile->m_request.m_pBuffer, pRead, available);
                pFile->m_bytesRead += available;
                pFile->m_request.m_pBuffer += available;
                pFile->m_request.m_size -= available;
            }

            pRead += available;
            if (pRead >= pFile->m_pStreamBuffer->m_pBase + s_streamConfigs[pFile->m_stream].eeBufferSize)
            {
                pWrite = pFile->m_pStreamBuffer->m_pBase;
                pRead = pWrite;
                pFile->m_pStreamBuffer->m_pWrite = pWrite;
                pFile->m_pStreamBuffer->m_pRead = pRead;
                pFile->m_bEndReached = info.status == SOUND_FASTLOAD_FINISHED;
                pFile->UnlockStream();
                pFile->m_mutex.Release();
                return ContinueFastLoadAt(pFile->m_pStreamBuffer->m_pBase);
            }

            pFile->m_pStreamBuffer->m_pWrite = pWrite;
            pFile->m_pStreamBuffer->m_pRead = pRead;
            pFile->m_bEndReached = info.status == SOUND_FASTLOAD_FINISHED;
            pFile->UnlockStream();
            pFile->m_mutex.Release();
            return ContinueFastLoadAt(pWrite);
        }
    }

    pFile->m_pStreamBuffer->m_pWrite = pWrite;
    pFile->m_pStreamBuffer->m_pRead = pRead;
    pFile->m_bEndReached = info.status == SOUND_FASTLOAD_FINISHED;
    if (pFile->m_bWaitingForAddress && pFile->m_pStreamBuffer->m_pWrite >= pFile->m_pWaitAddress)
    {
        pFile->m_bWaitingForAddress = false;
        bSignal = true;
    }
    if (bSignal)
    {
        pFile->m_dataEvent.Signal();
    }

    if (pWrite >= pFile->m_pStreamBuffer->m_pBase + s_streamConfigs[pFile->m_stream].eeBufferSize)
    {
        pFile->UnlockStream();
        pFile->m_mutex.Release();
        return SOUND_FASTLOAD_STOP;
    }

    pFile->UnlockStream();
    pFile->m_mutex.Release();
    return ContinueFastLoadAt(pWrite);
}

int EPs2DiscFileManager::CommandDoneCallback(int, int, int, int) { return 0; }

void EPs2DiscFileManager::ReadThreadMain(void* pParam)
{
    EPs2DiscReadRequest* pRequest = (EPs2DiscReadRequest*)pParam;
    if (pRequest)
    {
        _discFileMan.Read(*pRequest);
        delete pRequest;
    }
    ExitDeleteThread();
}

bool EPs2DiscFileManager::StartReadThread(EPs2DiscReadRequest* pRequest)
{
    ThreadParam param;
    param.initPriority = kReadThreadPriority;
    param.entry = ReadThreadMain;
    param.stack = s_readStack;
    param.stackSize = sizeof(s_readStack);
    param.gpReg = _gp;

    int threadId = CreateThread(&param);
    if (threadId < 0)
    {
        return false;
    }
    return StartThread(threadId, pRequest) >= 0;
}

void EPs2DiscFileManager::MonitorThreadMain(void*)
{
    SOUND_EnableTickCounter();
    SOUND_StartTickCheck();
    while (true)
    {
        if (SOUND_HasTickChanged() == 1)
        {
            if (_discFileMan.Update())
            {
                for (int i = 0; i < kVBlanksAfterDiscError; i++)
                {
                    _ps2Renderer.WaitForVBlank();
                }
            }
            SOUND_StartTickCheck();
        }
        _ps2Renderer.WaitForVBlank();
    }
}

bool EPs2DiscFileManager::StartMonitorThread()
{
    void* pStack = MainHeap()->MallocAlignedWrapper(kMonitorStackSize, kDiscBufferAlignment, 0, 0);

    ThreadParam param;
    param.initPriority = kMonitorThreadPriority;
    param.entry = MonitorThreadMain;
    param.stack = pStack;
    param.stackSize = kMonitorStackSize;
    param.gpReg = _gp;

    s_monitorThreadId = CreateThread(&param);
    if (s_monitorThreadId < 0)
    {
        return false;
    }
    StartThread(s_monitorThreadId, NULL);
    return true;
}

void EPs2DiscFileManager::StopMonitorThread()
{
    if (TerminateThread(s_monitorThreadId) != -1)
    {
        DeleteThread(s_monitorThreadId);
    }
}

bool EPs2DiscFileManager::Update()
{
    if (m_bInitialized)
    {
        if (!SOUND_IsRPCBusy())
        {
            SOUND_RequestStatus(-1, 0);
            SOUND_FlushIOPCommand(SOUND_FLUSH_NOWAIT);
        }
        if (SOUND_HandleDiscError())
        {
            return true;
        }
    }
    return false;
}

void EPs2DiscFileManager::InitFiles(int maxFiles)
{
    void* pStack = MainHeap()->MallocAlignedWrapper(kFastLoadStackSize, kDiscBufferAlignment, 0, 0);
    SOUND_InitINTERNALFastLoad(kFastLoadThreadPriority, pStack, kFastLoadStackSize);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);

    m_bFastLoadEnabled = true;
    SOUND_SetINTERNALFastLoad(SOUND_INTERNALFASTLOAD_UNKNOWN1);
    SOUND_SetFastLoadCallback(FastLoadCallback);
    SOUND_SetCommandDoneCallback(CommandDoneCallback);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    SOUND_SetINTERNALFastLoad(SOUND_INTERNALFASTLOAD_UNKNOWN4);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    SOUND_SetINTERNALFastLoad(SOUND_INTERNALFASTLOAD_UNKNOWN7);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);

    m_pFiles = new EPs2DiscFile[maxFiles];
    for (int i = 0; i < maxFiles; i++)
    {
        m_pFiles[i].m_size = 0;
        m_pFiles[i].m_stream = kInvalidIndex;
        m_pFiles[i].m_childStream = kInvalidIndex;
        m_pFiles[i].m_channel = kInvalidIndex;
        m_pFiles[i].m_childChannel = kInvalidIndex;

        memset(&m_pFiles[i].m_request, 0, sizeof(m_pFiles[i].m_request));
        m_pFiles[i].m_bOpen = false;
        m_pFiles[i].m_volumeLeft = kVolumeNotSet;
        m_pFiles[i].m_volumeRight = kVolumeNotSet;
        m_pFiles[i].m_bWaitingForData = false;
        m_pFiles[i].m_bRestart = true;
        m_pFiles[i].m_bytesRead = 0;
        m_pFiles[i].m_bEndReached = false;
        m_pFiles[i].m_pStreamBuffer = NULL;

        memset(m_pFiles[i].m_name, 0, sizeof(m_pFiles[i].m_name));
        m_pFiles[i].m_priority = 0;
        m_pFiles[i].m_bWaitingForAddress = false;
        m_pFiles[i].m_pWaitAddress = NULL;
        m_pFiles[i].m_retryCount = 0;

        m_pFiles[i].m_bFastLoad = true;
        m_pFiles[i].m_bStreaming = false;
        m_pFiles[i].m_bStreamingDone = false;
        m_pFiles[i].m_bStreamingStalled = false;
        m_pFiles[i].m_pRingBuffer = NULL;
        m_pFiles[i].m_pStreamingEvent = NULL;
        m_pFiles[i].m_bStopping = false;
    }

    m_numFiles = maxFiles;
}

void EPs2DiscFileManager::InitStreams()
{
    int spuAddress = kFirstStreamSpuAddress;
    for (int i = 0; i < kNumStreams; i++)
    {
        int streamSpuAddress;
        if (s_streamConfigs[i].spuBufferSize)
        {
            streamSpuAddress = spuAddress;
            spuAddress += s_streamConfigs[i].spuBufferSize;
        }
        else
        {
            streamSpuAddress = kNoSpuBuffer;
        }

        SOUND_AllocateStreamBuffer(i, streamSpuAddress, s_streamConfigs[i].iopBufferSize);
    }

    m_pStreamUsed = new bool[kNumStreams];
    for (int i = 0; i < kNumStreams; i++)
    {
        m_pStreamUsed[i] = false;
        if (s_streamConfigs[i].eeBufferSize)
        {
            s_streams[i].m_pBuffer = new EPs2DiscStreamBuffer;
            s_streams[i].m_pBuffer->m_pBase =
                (char*)MainHeap()->MallocAlignedWrapper(s_streamConfigs[i].eeBufferSize, kDiscBufferAlignment, 0, 0);
            s_streams[i].m_pBuffer->m_pRead = s_streams[i].m_pBuffer->m_pWrite = s_streams[i].m_pBuffer->m_pBase;
            // POTENTIAL RETAIL BUG: clears four bytes, the size of the pointer
            memset(s_streams[i].m_pBuffer->m_pBase, 0, sizeof(s_streams[i].m_pBuffer->m_pBase));
            s_streams[i].m_pMutex = new EMutex;
        }
    }

    m_numStreams = kNumStreams;
    SOUND_SetTransferBuffer(spuAddress);
    SOUND_SetMaxStreamLimit(kNumStreams);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
}

bool EPs2DiscFileManager::Init(int maxFiles, int maxRequests)
{
    // POTENTIAL RETAIL BUG: clears only half of the stack
    memset(s_readStack, 0, kClearedStackSize);
    if (SOUND_InitCommands() < 0)
    {
        return false;
    }

    SOUND_Reset();
    SOUND_SetCDMode(SOUND_CDMODE_INIT);

    bool bDvd;
    int diskType = sceCdGetDiskType();
    if (diskType == SCECdPS2DVD)
    {
        EORDbgTrace("detected media: DVD\n");
        bDvd = true;
    }
    else if (diskType == SCECdPS2CD || diskType == SCECdPS2CDDA)
    {
        EORDbgTrace("detected media: CD\n");
        bDvd = false;
    }
    else
    {
        EORDbgTrace("detected media: unknown format\n");
        bDvd = false;
    }

    SOUND_SetCDMode(bDvd ? SOUND_CDMODE_DVD : SOUND_CDMODE_CD);

    SOUND_InitFileSystem(0, maxFiles, maxRequests);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    InitStreams();
    InitFiles(maxFiles);

    for (int i = 0; i < SOUND_NUM_CHANNELS; i++)
    {
        m_channelUsed[i] = false;
    }

    SOUND_UnknownCDMode6();
    StartMonitorThread();

    m_bInitialized = true;
    return true;
}

static inline int GetArchiveStream(const char* pszName, int& priority)
{
    char upperName[EPs2DiscOpenParams::kMaxNameLength];
    for (int i = 0;; i++)
    {
        if (i < EPs2DiscOpenParams::kMaxNameLength)
        {
            upperName[i] = toupper(pszName[i]);
            if (pszName[i])
            {
                continue;
            }
            upperName[i] = '\0';
        }
        break;
    }

    priority = kLowestPriority;
    for (int i = 0; *s_archiveStreams[i].pszName; i++)
    {
        if (strstr(upperName, s_archiveStreams[i].pszName))
        {
            priority = s_archiveStreams[i].priority;
            return s_archiveStreams[i].stream;
        }
    }
    return EPs2DiscFileManager::kStreamDefault;
}

unsigned int EPs2DiscFileManager::Open(const EPs2DiscOpenParams& params)
{
    int handle = kInvalidIndex;
    m_mutex.Acquire(ESyncObject::kWaitForever);
    for (int i = 1; i < m_numFiles; i++)
    {
        if (!m_pFiles[i].m_bOpen)
        {
            handle = i;
            break;
        }
    }

    SOUND_FileInfo info;
    if (handle > 0)
    {
        SOUND_FindFile(params.m_name);
        SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
        SOUND_GetFoundFile(&info);
    }
    if (handle <= 0 || !info.size)
    {
        m_mutex.Release();
        return 0;
    }

    SOUND_AddFile(handle, info.lsn, info.size, info.location, 0);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    if (!info.location)
    {
        SOUND_SetFileName(handle, params.m_name);
    }
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);

    memset(&m_pFiles[handle].m_request, 0, sizeof(m_pFiles[handle].m_request));
    m_pFiles[handle].m_lsn = info.lsn;
    m_pFiles[handle].m_bytesRead = 0;
    m_pFiles[handle].m_bEndReached = false;
    m_pFiles[handle].m_size = info.size;
    m_pFiles[handle].m_bOpen = true;
    m_pFiles[handle].m_stream = kInvalidIndex;
    m_pFiles[handle].m_childStream = kInvalidIndex;
    m_pFiles[handle].m_channel = kInvalidIndex;
    m_pFiles[handle].m_childChannel = kInvalidIndex;

    m_pFiles[handle].m_volumeLeft = kVolumeNotSet;
    m_pFiles[handle].m_volumeRight = kVolumeNotSet;
    m_pFiles[handle].m_bRestart = true;
    m_pFiles[handle].m_bWaitingForData = false;
    m_pFiles[handle].m_bWaitingForAddress = false;
    m_pFiles[handle].m_pWaitAddress = kNoWaitAddress;
    m_pFiles[handle].m_retryCount = 0;

    m_pFiles[handle].m_bFastLoad = true;
    m_pFiles[handle].m_bStreaming = false;
    m_pFiles[handle].m_bStreamingDone = false;
    m_pFiles[handle].m_bStreamingStalled = false;
    m_pFiles[handle].m_pRingBuffer = NULL;
    m_pFiles[handle].m_pStreamingEvent = NULL;
    m_pFiles[handle].m_bStopping = false;

    strncpy(m_pFiles[handle].m_name, params.m_name, EPs2DiscFile::kMaxNameLength - 1);
    m_pFiles[handle].m_name[EPs2DiscFile::kMaxNameLength - 1] = '\0';

    int priority;
    m_pFiles[handle].m_stream = GetArchiveStream(m_pFiles[handle].m_name, priority);
    m_pFiles[handle].m_priority = priority;
    m_pFiles[handle].m_pStreamBuffer = s_streams[m_pFiles[handle].m_stream].m_pBuffer;
    m_pFiles[handle].m_pStreamMutex = s_streams[m_pFiles[handle].m_stream].m_pMutex;

    m_mutex.Release();
    return handle;
}

bool EPs2DiscFileManager::Close(unsigned int handle)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (s_streams[pFile->m_stream].m_pFile == pFile)
    {
        m_pStreamUsed[pFile->m_stream] = false;
        s_streams[pFile->m_stream].m_pFile = NULL;
    }
    if (pFile->m_childStream != kInvalidIndex)
    {
        if (s_streams[pFile->m_childStream].m_pFile == pFile)
        {
            m_pStreamUsed[pFile->m_childStream] = false;
            s_streams[pFile->m_childStream].m_pFile = NULL;
        }
        pFile->m_childStream = kInvalidIndex;
    }

    if (pFile->m_channel != kInvalidIndex)
    {
        m_channelUsed[pFile->m_channel] = false;
        pFile->m_channel = kInvalidIndex;
    }
    if (pFile->m_childChannel != kInvalidIndex)
    {
        m_channelUsed[pFile->m_childChannel] = false;
        pFile->m_childChannel = kInvalidIndex;
    }

    pFile->m_pStreamBuffer = NULL;
    pFile->m_bOpen = false;
    pFile->m_name[0] = '\0';
    pFile->m_mutex.Release();

    SOUND_RemoveFile(handle);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    m_mutex.Release();
    return true;
}

int EPs2DiscFileManager::GetStream(unsigned int handle)
{
    if (handle == 0 || handle >= m_numFiles)
    {
        return kInvalidIndex;
    }
    return m_pFiles[handle].m_stream;
}

int EPs2DiscFileManager::GetChildStream(unsigned int handle)
{
    if (handle == 0 || handle >= m_numFiles)
    {
        return kInvalidIndex;
    }
    return m_pFiles[handle].m_childStream;
}

int EPs2DiscFileManager::GetLSN(unsigned int handle)
{
    EPs2DiscFile* pFile = GetFile(handle);
    if (pFile)
    {
        return pFile->m_lsn;
    }
    return 0;
}

unsigned int EPs2DiscFileManager::Open(const char* pszFileName)
{
    EPs2DiscOpenParams params;
    params.m_structSize = sizeof(params);
    params.m_fields = 0;
    params.m_unknown284 = 0;
    strncpy(params.m_name, pszFileName, EPs2DiscOpenParams::kMaxNameLength - 1);
    params.m_name[EPs2DiscOpenParams::kMaxNameLength - 1] = '\0';
    return Open(params);
}

EPs2DiscFile* EPs2DiscFileManager::GetFileByIndex(int index) { return &m_pFiles[index]; }

EPs2DiscFile* EPs2DiscFileManager::GetFile(unsigned int handle)
{
    if (handle == 0 || handle >= m_numFiles)
    {
        return NULL;
    }
    return &m_pFiles[handle];
}

bool EPs2DiscFileManager::SetPriority(unsigned int handle, unsigned int priority)
{
    EPs2DiscFileInfo info = GetFileInfo(handle, true);
    info.m_fields = EPs2DiscFileInfo::kFieldPriority;
    info.m_priority = priority;
    return SetFileInfo(info, false, true);
}

unsigned int EPs2DiscFileManager::Read(unsigned int handle, unsigned int size, void* pBuffer, int64_t offset)
{
    EPs2DiscReadRequest request;
    request.m_structSize = sizeof(request);
    request.m_fields = EPs2DiscFileInfo::kFieldMode;
    request.m_mode = EPs2DiscFileInfo::kModeFastLoad;
    request.m_handle = handle;
    request.m_offset = offset;
    request.m_pBuffer = (char*)pBuffer;
    request.m_size = size;
    request.m_flags = 0;
    if (offset >= 0)
    {
        request.m_fields |= EPs2DiscFileInfo::kFieldOffset;
    }
    return Read(request);
}

unsigned int EPs2DiscFileManager::ReadFastLoad(EPs2DiscFile* pFile)
{
    pFile->LockStream();
    if (pFile != s_streams[pFile->m_stream].m_pFile)
    {
        pFile->m_bRestart = true;
    }

    pFile->m_bFastLoad = true;
    if (pFile->m_bRestart == true)
    {
        do
        {
            s_streams[pFile->m_stream].m_pFile = pFile;
            pFile->m_bWaitingForData = true;
            pFile->m_bytesRead = 0;
            pFile->m_bEndReached = false;
            pFile->m_bWaitingForAddress = false;
            pFile->m_retryCount = 0;
            pFile->m_pStreamBuffer->m_pRead = pFile->m_pStreamBuffer->m_pWrite = pFile->m_pStreamBuffer->m_pBase;

            SOUND_SetFileSection(pFile->m_request.m_handle, pFile->m_request.m_offset,
                                 pFile->m_size - pFile->m_request.m_offset);
            SOUND_LoadFile(SOUND_LOAD_TO_EE, pFile->m_stream, pFile->m_request.m_handle,
                           pFile->m_pStreamBuffer->m_pBase);
            SOUND_SetStreamPriority(pFile->m_stream, pFile->m_priority);
            pFile->WaitForData();

            pFile->m_bRestart = false;
            if (pFile->m_retryCount >= kMaxFastLoadRetries)
            {
                pFile->UnlockStream();
                pFile->m_mutex.Release();
                SOUND_StopStream(pFile->m_stream);
                SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
                pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
                pFile->LockStream();
            }
        } while (pFile->m_retryCount >= kMaxFastLoadRetries);
    }
    else
    {
        pFile->m_bytesRead = 0;

        int available;
        char* pRead = pFile->m_pStreamBuffer->m_pRead;
        if (pFile->m_pStreamBuffer->m_pWrite - pRead >= pFile->m_request.m_size)
        {
            memcpy(pFile->m_request.m_pBuffer, pRead, pFile->m_request.m_size);
            pFile->m_bytesRead = pFile->m_request.m_size;
            pRead += pFile->m_request.m_size;
            pFile->m_pStreamBuffer->m_pRead = pRead;
            pFile->m_bWaitingForData = false;
        }
        else
        {
            available = pFile->m_pStreamBuffer->m_pBase - pRead + s_streamConfigs[pFile->m_stream].eeBufferSize;
            if (available >= pFile->m_request.m_size)
            {
                if (!pFile->m_bEndReached)
                {
                    pFile->m_pWaitAddress = pRead + pFile->m_request.m_size;
                    pFile->m_bWaitingForAddress = true;
                    pFile->WaitForData();
                }

                available = pFile->m_pStreamBuffer->m_pWrite - pRead;
                if (available > 0)
                {
                    if (available >= pFile->m_request.m_size)
                    {
                        available = pFile->m_request.m_size;
                    }
                    memcpy(pFile->m_request.m_pBuffer, pRead, available);
                    pRead += available;
                    pFile->m_bytesRead += available;
                    pFile->m_pStreamBuffer->m_pRead = pRead;
                    pFile->m_bWaitingForData = false;
                }
            }
            else
            {
                if (!pFile->m_bEndReached)
                {
                    char* pEnd = pFile->m_pStreamBuffer->m_pBase + s_streamConfigs[pFile->m_stream].eeBufferSize;
                    if (pFile->m_pStreamBuffer->m_pWrite != pEnd)
                    {
                        pFile->m_pWaitAddress = pEnd;
                        pFile->m_bWaitingForAddress = true;
                        pFile->WaitForData();
                    }
                }

                available = pFile->m_pStreamBuffer->m_pWrite - pRead;
                if (available > 0)
                {
                    memcpy(pFile->m_request.m_pBuffer, pRead, available);
                    pRead += available;
                    pFile->m_bytesRead += available;
                    pFile->m_request.m_pBuffer += available;
                    pFile->m_request.m_size -= available;
                    pFile->m_pStreamBuffer->m_pRead = pRead;
                }

                if (!pFile->m_bEndReached)
                {
                    pFile->m_bWaitingForData = true;
                    pFile->m_pStreamBuffer->m_pRead = pFile->m_pStreamBuffer->m_pWrite =
                        pFile->m_pStreamBuffer->m_pBase;

                    SOUND_StreamInfo streamInfo;
                    SOUND_GetStreamInfo(pFile->m_stream, &streamInfo);
                    SOUND_SetFastLoadAddress(pFile->m_stream, pFile->m_pStreamBuffer->m_pBase);
                    SOUND_SetFastLoadNext(pFile->m_stream);
                    pFile->WaitForData();
                }
            }
        }
    }

    pFile->m_request.m_offset += pFile->m_bytesRead;
    pFile->UnlockStream();
    return pFile->m_bytesRead;
}

unsigned int EPs2DiscFileManager::ReadDirect(EPs2DiscFile* pFile, int destination)
{
    s_streams[pFile->m_stream].m_pFile = pFile;
    SOUND_StopStream(pFile->m_stream);
    pFile->m_bFastLoad = false;

    unsigned int size = pFile->m_size - pFile->m_request.m_offset;
    if (!size)
    {
        return 0;
    }
    if (size > pFile->m_request.m_size)
    {
        size = pFile->m_request.m_size;
    }

    void* pAlignedBuffer = NULL;
    SOUND_SetFileSection(pFile->m_request.m_handle, pFile->m_request.m_offset, size);

    pFile->m_bEndReached = false;
    if (destination == SOUND_LOAD_TO_EE)
    {
        unsigned int alignedSize = (size + kDiscBufferAlignment - 1) / kDiscBufferAlignment * kDiscBufferAlignment;
        pAlignedBuffer = MainHeap()->MallocAlignedWrapper(alignedSize, kDiscBufferAlignment, 0, 0);
        SOUND_LoadFile(SOUND_LOAD_TO_EE, pFile->m_stream, pFile->m_request.m_handle, pAlignedBuffer);
    }
    else
    {
        SOUND_LoadFile(destination, pFile->m_stream, pFile->m_request.m_handle, pFile->m_request.m_pBuffer);
    }

    SOUND_SetStreamPriority(pFile->m_stream, pFile->m_priority);

    int numPolls = 0;
    int stream = pFile->m_stream;
    pFile->m_mutex.Release();
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);

    SOUND_StreamInfo streamInfo;
    SOUND_GetStreamInfo(stream, &streamInfo);
    while (streamInfo.status == SOUND_STREAM_ON)
    {
        if (++numPolls >= kMaxStreamPolls)
        {
            SOUND_StopStream(stream);
            SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
            size = 0;
            break;
        }
        DelayThread(kStreamPollMicroseconds);
        SOUND_GetStreamInfo(stream, &streamInfo);
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pAlignedBuffer)
    {
        if (size)
        {
            memcpy(pFile->m_request.m_pBuffer, pAlignedBuffer, size);
        }
        MainHeap()->Free(pAlignedBuffer);
    }

    pFile->m_request.m_offset += size;
    return size;
}

int EPs2DiscFileManager::Read(const EPs2DiscReadRequest& request)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(request.m_handle);
    if (!pFile || !pFile->m_bOpen)
    {
        m_mutex.Release();
        return 0;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFileInfo info = request;
    if (!SetFileInfo(info, false, false))
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
        return 0;
    }

    int bytesRead = 0;
    pFile->SetReadTarget(request);
    if (pFile->m_bStreaming)
    {
        bool bDone = false;
        bytesRead = ReadStreaming(request.m_handle, request.m_pBuffer, request.m_size, &bDone, false);
    }
    else
    {
        switch (request.m_mode)
        {
            case EPs2DiscFileInfo::kModeFastLoad:
                if (m_bFastLoadEnabled)
                {
                    bytesRead = ReadFastLoad(pFile);
                }
                else
                {
                    bytesRead = ReadDirect(pFile, SOUND_LOAD_TO_EE);
                }
                break;
            case EPs2DiscFileInfo::kModeDirect:
                bytesRead = ReadDirect(pFile, SOUND_LOAD_TO_EE);
                break;
            case EPs2DiscFileInfo::kModeToIop:
                bytesRead = ReadDirect(pFile, SOUND_LOAD_TO_IOP);
                break;
            case EPs2DiscFileInfo::kModeToSpu:
                bytesRead = ReadDirect(pFile, SOUND_LOAD_TO_SPU);
                break;
        }
    }

    pFile->m_mutex.Release();
    m_mutex.Release();
    return bytesRead;
}

EPs2DiscFileInfo EPs2DiscFileManager::GetFileInfo(unsigned int handle, bool bLock)
{
    EPs2DiscFileInfo info;
    memset(&info, 0, sizeof(info));
    info.m_structSize = sizeof(info);
    info.m_fields = EPs2DiscFileInfo::kFieldState;
    info.m_handle = handle;

    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile)
    {
        info.m_state = EPs2DiscFileInfo::kStateInvalidHandle;
        return info;
    }

    if (bLock)
    {
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    if (!pFile->m_bOpen)
    {
        info.m_state = EPs2DiscFileInfo::kStateClosed;
    }
    else
    {
        info.m_fields |= EPs2DiscFileInfo::kFieldFileSize;
        info.m_fileSize = pFile->m_size;

        info.m_fields |= EPs2DiscFileInfo::kFieldMode | EPs2DiscFileInfo::kFieldPriority |
                         EPs2DiscFileInfo::kFieldOffset | EPs2DiscFileInfo::kFieldLooping |
                         EPs2DiscFileInfo::kFieldLoopStart | EPs2DiscFileInfo::kFieldLoopEnd;
        info.m_mode = pFile->m_request.m_mode;
        info.m_looping = pFile->m_request.m_looping;
        info.m_priority = pFile->m_request.m_priority;
        info.m_offset = pFile->m_request.m_offset;
        info.m_loopStart = pFile->m_request.m_loopStart;
        info.m_loopEnd = pFile->m_request.m_loopEnd;

        if (pFile->m_stream != kInvalidIndex)
        {
            SOUND_StreamInfo streamInfo;
            SOUND_GetStreamInfo(pFile->m_stream, &streamInfo);
            info.m_state =
                streamInfo.status == SOUND_STREAM_OFF ? EPs2DiscFileInfo::kStateIdle : EPs2DiscFileInfo::kStatePlaying;
        }
    }

    if (bLock)
    {
        pFile->m_mutex.Release();
    }
    return info;
}

bool EPs2DiscFileManager::SetFileInfo(const EPs2DiscFileInfo& info, bool bReplaceFields, bool bLock)
{
    if (bLock)
    {
        m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    EPs2DiscFile* pFile = GetFile(info.m_handle);
    if (!pFile)
    {
        if (bLock)
        {
            m_mutex.Release();
        }
        return false;
    }

    if (bLock)
    {
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    if (bReplaceFields)
    {
        pFile->m_request.m_fields = info.m_fields;
    }
    else
    {
        pFile->m_request.m_fields |= info.m_fields;
    }

    if (info.m_fields & EPs2DiscFileInfo::kFieldState)
    {
        pFile->m_request.m_state = info.m_state;
    }
    if (info.m_fields & EPs2DiscFileInfo::kFieldMode)
    {
        pFile->m_request.m_mode = info.m_mode;
    }
    if (info.m_fields & EPs2DiscFileInfo::kFieldPriority)
    {
        pFile->m_request.m_priority = info.m_priority;
    }

    if ((info.m_fields & EPs2DiscFileInfo::kFieldOffset) && pFile->m_request.m_offset != info.m_offset)
    {
        if (pFile->m_bStreaming)
        {
            int distance = info.m_offset - pFile->m_request.m_offset;
            if (distance > 0)
            {
                char skipped[kSkipBufferSize];
                unsigned int remaining = distance;
                bool bDone = false;
                while (remaining && !bDone)
                {
                    unsigned int size = remaining;
                    if (size >= sizeof(skipped))
                    {
                        size = sizeof(skipped);
                    }
                    remaining -= ReadStreaming(pFile->m_request.m_handle, skipped, size, &bDone, false);
                }
            }
        }
        else
        {
            if (info.m_offset >= pFile->m_size)
            {
                if (bLock)
                {
                    pFile->m_mutex.Release();
                    m_mutex.Release();
                }
                return false;
            }

            if (s_streams[pFile->m_stream].m_pFile == pFile && pFile->m_pStreamBuffer &&
                pFile->m_request.m_offset < info.m_offset)
            {
                pFile->LockStream();
                char* pRead = pFile->m_pStreamBuffer->m_pRead;
                char* pWrite = pFile->m_pStreamBuffer->m_pWrite;
                int distance = info.m_offset - pFile->m_request.m_offset;
                if (distance < pWrite - pRead)
                {
                    pRead += distance;
                    pFile->m_pStreamBuffer->m_pRead = pRead;
                }
                else
                {
                    pFile->m_bRestart = true;
                }
                pFile->UnlockStream();
            }
            else
            {
                pFile->m_bRestart = true;
            }
            pFile->m_request.m_offset = info.m_offset;
        }
    }

    if (info.m_fields & EPs2DiscFileInfo::kFieldFileSize)
    {
        pFile->m_request.m_fileSize = info.m_fileSize;
    }
    if (info.m_fields & EPs2DiscFileInfo::kFieldLooping)
    {
        pFile->m_request.m_looping = info.m_looping;
    }
    if (info.m_fields & EPs2DiscFileInfo::kFieldLoopStart)
    {
        pFile->m_request.m_loopStart = info.m_loopStart;
    }
    if (info.m_fields & EPs2DiscFileInfo::kFieldLoopEnd)
    {
        pFile->m_request.m_loopEnd = info.m_loopEnd;
    }

    if (bLock)
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
    }
    return true;
}

inline void EPs2DiscFileManager::CancelPlay(EPs2DiscFile* pFile)
{
    if (pFile->m_pStreamBuffer)
    {
        pFile->UnlockStream();
    }
    pFile->m_bEndReached = true;
    pFile->m_mutex.Release();
    m_mutex.Release();
}

bool EPs2DiscFileManager::Play(const EPs2DiscReadRequest& request, int adsr1, int adsr2)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(request.m_handle);
    if (!pFile)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_pStreamBuffer)
    {
        pFile->LockStream();
    }

    char header[kMusicHeaderSize];
    EPs2DiscReadRequest headerRequest;
    headerRequest.m_structSize = sizeof(headerRequest);
    headerRequest.m_fields = EPs2DiscFileInfo::kFieldMode;
    headerRequest.m_mode = EPs2DiscFileInfo::kModeFastLoad;
    headerRequest.m_offset = request.m_offset;
    headerRequest.m_handle = request.m_handle;
    headerRequest.m_flags = EPs2DiscReadRequest::kFlag_Unknown1;
    headerRequest.m_pBuffer = header;
    headerRequest.m_size = sizeof(header);

    EPs2DiscFileInfo info = headerRequest;
    if (!SetFileInfo(info, false, false))
    {
        CancelPlay(pFile);
        return false;
    }

    pFile->SetReadTarget(headerRequest);
    s_streams[pFile->m_stream].m_pFile = pFile;
    if (ReadDirect(pFile, SOUND_LOAD_TO_EE) != headerRequest.m_size)
    {
        CancelPlay(pFile);
        return false;
    }

    SOUND_MIHInfo musicInfo;
    SOUND_GetMIHInfo(header, &musicInfo, 0);

    if (pFile->m_channel == kInvalidIndex)
    {
        pFile->m_channel = kMusicChannel;
    }
    if (pFile->m_childChannel == kInvalidIndex)
    {
        pFile->m_childChannel = kMusicChildChannel;
    }

    int playMode = SOUND_PLAY_ONCE;
    if (pFile->m_request.m_fields & EPs2DiscFileInfo::kFieldLooping)
    {
        if (pFile->m_request.m_looping)
        {
            playMode = SOUND_PLAY_LOOPING;
        }
    }

    int start = 0;
    int size = 0;
    if (pFile->m_request.m_fields & EPs2DiscFileInfo::kFieldLoopStart)
    {
        start = pFile->m_request.m_loopStart + kMihSize;
    }
    if (pFile->m_request.m_fields & EPs2DiscFileInfo::kFieldLoopEnd)
    {
        size = pFile->m_request.m_loopEnd + 1 - start;
    }
    SOUND_SetFileSection(request.m_handle, start, size);

    s_streams[pFile->m_stream].m_pFile = pFile;
    SOUND_StopStream(pFile->m_stream);

    int volumeLeft = m_defaultVolumeLeft;
    if (pFile->m_volumeLeft != kVolumeNotSet)
    {
        volumeLeft = pFile->m_volumeLeft;
    }
    int volumeRight = m_defaultVolumeRight;
    if (pFile->m_volumeRight != kVolumeNotSet)
    {
        volumeRight = pFile->m_volumeRight;
    }

    pFile->m_bEndReached = false;
    int pitch = SOUND_GetPitch(musicInfo.sampleRate);
    pFile->m_stream = SOUND_PlayStream(request.m_handle, pFile->m_stream, pFile->m_channel, volumeLeft, volumeRight,
                                       pitch, playMode, adsr1, adsr2);
    SOUND_SetStreamPriority(pFile->m_stream, pFile->m_priority);

    if (musicInfo.channels > 1)
    {
        SOUND_SetStreamParent_Int(pFile->m_stream, 0, musicInfo.interleave);
        if (pFile->m_childStream == kInvalidIndex)
        {
            pFile->m_childStream = kStreamMusicChild;
            s_streams[kStreamMusicChild].m_pFile = pFile;
            SOUND_StopStream(pFile->m_childStream);
        }
        SOUND_SetStreamChild_Int(pFile->m_childStream, pFile->m_stream, pFile->m_childChannel, 1, volumeLeft,
                                 volumeRight, 0);

        SOUND_SetMIBEndOffset(pFile->m_stream, musicInfo.endOffset);
    }

    if (pFile->m_pStreamBuffer)
    {
        pFile->UnlockStream();
    }
    pFile->m_mutex.Release();
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::Stop(unsigned int handle, bool bStopStream)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_stream != kInvalidIndex)
    {
        if (!bStopStream && pFile->m_channel != kInvalidIndex)
        {
            SOUND_StopChannel(pFile->m_channel);
        }
        else
        {
            SOUND_StopStream(pFile->m_stream);
        }

        pFile->m_mutex.Release();
        m_mutex.Release();
        return true;
    }

    pFile->m_mutex.Release();
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::Pause(unsigned int handle)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_channel != kInvalidIndex && SOUND_PauseChannels(pFile->m_channel, pFile->m_channel))
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
        return false;
    }
    if (pFile->m_childChannel != kInvalidIndex && SOUND_PauseChannels(pFile->m_childChannel, pFile->m_childChannel))
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Release();
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::Resume(unsigned int handle)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_channel != kInvalidIndex && SOUND_ResumeChannels(pFile->m_channel, pFile->m_channel))
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
        return false;
    }
    if (pFile->m_childChannel != kInvalidIndex && SOUND_ResumeChannels(pFile->m_childChannel, pFile->m_childChannel))
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Release();
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::SetVolume(int volumeLeft, int volumeRight, int handle)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    if (handle == kDefaultVolumeHandle)
    {
        m_defaultVolumeLeft = volumeLeft;
        m_defaultVolumeRight = volumeRight;
        m_mutex.Release();
        return true;
    }

    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_volumeLeft != volumeLeft || pFile->m_volumeRight != volumeRight)
    {
        pFile->m_volumeLeft = volumeLeft;
        pFile->m_volumeRight = volumeRight;
        if (pFile->m_channel != kInvalidIndex)
        {
            SOUND_SetChannelVolumeSmooth(pFile->m_channel, volumeLeft, volumeRight);
        }
        if (pFile->m_childChannel != kInvalidIndex)
        {
            SOUND_SetChannelVolumeSmooth(pFile->m_childChannel, volumeLeft, volumeRight);
        }
    }
    pFile->m_mutex.Release();
    m_mutex.Release();
    return true;
}

void EPs2DiscFileManager::SetSampleAddress(int sample, int spuAddress)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_SetSampleAddress(sample, spuAddress);
    m_mutex.Release();
}

void EPs2DiscFileManager::RemoveSample(int sample)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_RemoveSample(sample);
    m_mutex.Release();
}

int EPs2DiscFileManager::SetChannelVolume(unsigned int channel, int volumeLeft, int volumeRight)
{
    if (channel >= SOUND_NUM_CHANNELS)
    {
        return kInvalidIndex;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    int result = SOUND_SetChannelVolume(channel, volumeLeft, volumeRight);
    m_mutex.Release();
    return result < 0 ? kInvalidIndex : channel;
}

int EPs2DiscFileManager::SetChannelPitch(unsigned int channel, int pitch)
{
    if (channel >= SOUND_NUM_CHANNELS)
    {
        return kInvalidIndex;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    int result = SOUND_SetChannelPitch(channel, pitch);
    m_mutex.Release();
    return result < 0 ? kInvalidIndex : channel;
}

int EPs2DiscFileManager::PlaySample(int sample,
                                    unsigned int channel,
                                    bool bLooping,
                                    int volumeLeft,
                                    int volumeRight,
                                    int pitch,
                                    int adsr1,
                                    int adsr2)
{
    if (channel >= SOUND_NUM_CHANNELS)
    {
        return kPlayErrorInvalidChannel;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    if (!SOUND_IsChannelFree(channel))
    {
        m_mutex.Release();
        return kPlayErrorChannelBusy;
    }

    int result;
    if (bLooping)
    {
        result = SOUND_PlaySampleEx(sample, channel, volumeLeft, volumeRight, pitch, adsr1, adsr2, 0);
    }
    else
    {
        result = SOUND_PlaySample(sample, channel, volumeLeft, volumeRight, pitch, adsr1, adsr2);
    }
    m_mutex.Release();
    return result < 0 ? kPlayErrorFailed : channel;
}

bool EPs2DiscFileManager::StopChannel(unsigned int channel)
{
    if (channel >= SOUND_NUM_CHANNELS)
    {
        return false;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    int result = SOUND_StopChannel(channel);
    if (result >= 0)
    {
        m_channelUsed[channel] = false;
    }
    m_mutex.Release();
    return result >= 0;
}

int EPs2DiscFileManager::AllocChannel()
{
    int channel = kInvalidIndex;
    m_mutex.Acquire(ESyncObject::kWaitForever);
    for (int i = 0; i < SOUND_NUM_CHANNELS; i++)
    {
        if (!m_channelUsed[i] && SOUND_IsChannelFree(i))
        {
            m_channelUsed[i] = true;
            channel = i;
            break;
        }
    }
    m_mutex.Release();
    return channel;
}

bool EPs2DiscFileManager::IsChannelPlaying(unsigned int channel)
{
    if (channel >= SOUND_NUM_CHANNELS)
    {
        return false;
    }
    return !SOUND_IsChannelFree(channel);
}

bool EPs2DiscFileManager::StopPcm()
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_StopPCM();
    m_mutex.Release();
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    return true;
}

bool EPs2DiscFileManager::GetPcmStatus(SOUND_PCMStatus* pStatus)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_GetPCMStatus(pStatus);
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::InitPcm(int size, int unknown)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    int result = SOUND_InitPCMPlayBackNoStream(size, unknown);
    m_mutex.Release();
    return result == 0;
}

bool EPs2DiscFileManager::TransferToIop(const void* pData, unsigned int iopAddress, int size, bool bWait)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    int result = SOUND_TransferDataToIOP(pData, iopAddress, size, bWait);
    m_mutex.Release();
    return result == 0;
}

int EPs2DiscFileManager::IsTransferring()
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    int result = SOUND_IsTransferBusy();
    m_mutex.Release();
    return result;
}

bool EPs2DiscFileManager::StartPcm()
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_StartPCM();
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::SetPcmMode(int unknown1, int unknown2)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_SetPCMMode(unknown1, unknown2);
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::SetPcmVolume(int volumeLeft, int volumeRight)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    SOUND_SetPCMVolume(volumeLeft, volumeRight);
    m_mutex.Release();
    return true;
}

bool EPs2DiscFileManager::StartStreaming(unsigned int handle,
                                         int64_t offset,
                                         int64_t size,
                                         int numBlocks,
                                         bool bUseStreamBuffer)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile || !pFile->m_bOpen)
    {
        m_mutex.Release();
        return false;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    int blockSize = s_streamConfigs[pFile->m_stream].iopBufferSize;
    if (bUseStreamBuffer && pFile->m_pStreamBuffer)
    {
        int bufferSize = s_streamConfigs[pFile->m_stream].eeBufferSize;
        char* pBuffer = pFile->m_pStreamBuffer->m_pBase;
        int numBufferBlocks = bufferSize / blockSize;
        pFile->m_pRingBuffer =
            new EPs2DiscRingBuffer(numBufferBlocks, blockSize, pBuffer, bufferSize, pFile->m_pStreamMutex);
    }
    else
    {
        EPs2DiscRingBuffer* pRingBuffer = new EPs2DiscRingBuffer(numBlocks, blockSize);
        if (!pRingBuffer->IsValid())
        {
            delete pRingBuffer;
            pFile->m_mutex.Release();
            m_mutex.Release();
            return false;
        }

        pFile->m_pRingBuffer = pRingBuffer;
    }

    pFile->m_pStreamingEvent = new EEvent(1);
    pFile->m_bStreamingDone = false;
    pFile->m_bytesRead = 0;
    pFile->m_request.m_offset = offset;
    pFile->m_bStreamingStalled = false;

    int sectionSize;
    if (size > 0)
    {
        sectionSize = size;
    }
    else
    {
        sectionSize = pFile->m_size - pFile->m_request.m_offset;
    }

    char* pWrite = pFile->m_pRingBuffer->GetWritePointer();
    SOUND_SetFileSection(handle, offset, sectionSize);
    SOUND_LoadFile(SOUND_LOAD_TO_EE, pFile->m_stream, handle, pWrite);
    SOUND_SetStreamPriority(pFile->m_stream, pFile->m_priority);

    pFile->m_bStreaming = true;
    pFile->m_mutex.Release();
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);
    m_mutex.Release();
    return true;
}

unsigned int EPs2DiscFileManager::ReadStreamingNoWait(unsigned int handle,
                                                      void* pBuffer,
                                                      unsigned int size,
                                                      bool* pDone,
                                                      bool bLock)
{
    if (bLock)
    {
        m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    *pDone = false;
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile || !pFile->m_bOpen)
    {
        if (bLock)
        {
            m_mutex.Release();
        }
        return 0;
    }

    unsigned int bytesRead = 0;
    if (bLock)
    {
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    if (pFile->m_bStreaming)
    {
        bytesRead = size;
        unsigned int usedSize = pFile->m_pRingBuffer->GetUsedSize();
        unsigned int numFreeBlocks = pFile->m_pRingBuffer->GetNumFreeBlocks();
        if (bytesRead >= usedSize)
        {
            bytesRead = usedSize;
            if (bytesRead)
            {
                pFile->m_pRingBuffer->Read(pBuffer, bytesRead);
            }

            if (pFile->m_bStreamingDone)
            {
                pFile->EndStreaming();
                *pDone = true;

                if (bLock)
                {
                    pFile->m_mutex.Release();
                    m_mutex.Release();
                }
                return usedSize;
            }
        }
        else
        {
            pFile->m_pRingBuffer->Read(pBuffer, bytesRead);
        }

        pFile->m_bytesRead = bytesRead;
        pFile->m_request.m_offset += bytesRead;
        if (pFile->m_bStreamingStalled && numFreeBlocks < pFile->m_pRingBuffer->GetNumFreeBlocks())
        {
            pFile->m_bStreamingStalled = false;
            SOUND_SetFastLoadAddress(pFile->m_stream, pFile->m_pRingBuffer->GetWritePointer());
            SOUND_SetFastLoadNext(pFile->m_stream);
        }
    }
    else
    {
        *pDone = true;
    }

    if (bLock)
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
    }
    return bytesRead;
}

bool EPs2DiscFileManager::WaitForStreaming(unsigned int handle, unsigned int size, bool bLock)
{
    if (bLock)
    {
        m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile || !pFile->m_bOpen)
    {
        if (bLock)
        {
            m_mutex.Release();
        }
        return false;
    }

    if (bLock)
    {
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    unsigned int usedSize = 0;
    while (pFile->m_bStreaming)
    {
        usedSize = pFile->m_pRingBuffer->GetUsedSize();
        if (usedSize >= size || pFile->m_bStreamingDone)
        {
            break;
        }
        pFile->m_mutex.Release();
        pFile->m_pStreamingEvent->Wait();
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    if (bLock)
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
    }
    return usedSize >= size;
}

unsigned int EPs2DiscFileManager::ReadStreaming(unsigned int handle,
                                                void* pBuffer,
                                                unsigned int size,
                                                bool* pDone,
                                                bool bLock)
{
    if (bLock)
    {
        m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    *pDone = false;
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile || !pFile->m_bOpen)
    {
        if (bLock)
        {
            m_mutex.Release();
        }
        return 0;
    }

    if (bLock)
    {
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    }

    unsigned int bytesRead = ReadStreamingNoWait(handle, pBuffer, size, pDone, false);
    while (bytesRead < size && !*pDone)
    {
        pFile->m_mutex.Release();
        pFile->m_pStreamingEvent->Wait();
        pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
        bytesRead += ReadStreamingNoWait(handle, (char*)pBuffer + bytesRead, size - bytesRead, pDone, false);
    }

    if (bLock)
    {
        pFile->m_mutex.Release();
        m_mutex.Release();
    }
    return bytesRead;
}

void EPs2DiscFileManager::StopStreaming(EPs2DiscFile* pFile)
{
    if (!pFile || !pFile->m_bOpen || pFile->m_stream > kStreamMovie || !pFile->m_bStreaming)
    {
        return;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_bStopping || !pFile->m_bStreaming)
    {
        pFile->m_mutex.Release();
        while (pFile->m_bStopping)
        {
            DelayThread(kStopPollMicroseconds);
        }
        return;
    }

    pFile->m_bStopping = true;
    pFile->m_mutex.Release();
    SOUND_StopStream(pFile->m_stream);
    SOUND_FlushIOPCommand(SOUND_FLUSH_WAIT);

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    if (pFile->m_bStreaming)
    {
        pFile->EndStreaming();
        pFile->m_bStopping = false;
    }
    pFile->m_mutex.Release();
}

void EPs2DiscFileManager::StopStreaming(unsigned int handle)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    StopStreaming(GetFile(handle));
    m_mutex.Release();
}

void EPs2DiscFileManager::StopAllStreaming()
{
    for (int i = 0; i < m_numFiles; i++)
    {
        StopStreaming(&m_pFiles[i]);
    }
}

unsigned int EPs2DiscFileManager::GetStreamingBufferSize(unsigned int handle)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
    EPs2DiscFile* pFile = GetFile(handle);
    if (!pFile || !pFile->m_bOpen)
    {
        m_mutex.Release();
        return 0;
    }

    pFile->m_mutex.Acquire(ESyncObject::kWaitForever);
    unsigned int size = 0;
    if (pFile->m_pRingBuffer)
    {
        size = pFile->m_pRingBuffer->GetSize();
    }
    pFile->m_mutex.Release();
    m_mutex.Release();
    return size;
}

EPs2DiscRingBuffer::EPs2DiscRingBuffer(int numBlocks, int blockSize)
{
    m_blockSize = blockSize;
    m_size = numBlocks * blockSize;
    m_pBase = (char*)MainHeap()->MallocAlignedWrapper(m_size, kDiscBufferAlignment, 0, 0);
    m_pRead = m_pBase;
    m_pWrite = m_pBase;
    m_bFull = false;
    m_bExternalBuffer = false;
}

EPs2DiscRingBuffer::EPs2DiscRingBuffer(int numBlocks, int blockSize, char* pBuffer, int size, EMutex* pBufferMutex)
{
    m_pBufferMutex = pBufferMutex;
    m_pBufferMutex->Lock();
    m_blockSize = blockSize;
    m_size = numBlocks * blockSize;
    m_pBase = pBuffer;
    m_pRead = pBuffer;
    m_pWrite = pBuffer;
    m_bFull = false;
    m_bExternalBuffer = true;
}

EPs2DiscRingBuffer::~EPs2DiscRingBuffer()
{
    if (m_bExternalBuffer)
    {
        m_pBufferMutex->Unlock();
        m_bExternalBuffer = false;
        m_pBufferMutex = NULL;
        m_pBase = NULL;
    }
    else if (m_pBase)
    {
        MainHeap()->Free(m_pBase);
        m_pBase = NULL;
    }

    m_pRead = NULL;
    m_pWrite = NULL;
    m_size = 0;
    m_blockSize = 0;
    m_bFull = false;
}

char* EPs2DiscRingBuffer::Wrap(char* p) { return p >= m_pBase + m_size ? p - m_size : p; }

char* EPs2DiscRingBuffer::GetWritePointer() { return m_pWrite; }

void EPs2DiscRingBuffer::AdvanceWrite(int size)
{
    if (!size)
    {
        return;
    }

    char* pWrite = m_pWrite + size;
    if (pWrite == m_pBase + m_size)
    {
        pWrite = m_pBase;
    }
    m_pWrite = pWrite;
    if (pWrite == m_pRead)
    {
        m_bFull = true;
    }
}

unsigned int EPs2DiscRingBuffer::GetNumFreeBlocks()
{
    unsigned int numBlocks = m_size / m_blockSize;
    if (m_pRead == m_pWrite)
    {
        return m_bFull ? 0 : numBlocks;
    }

    unsigned int readOffset = (m_pRead - m_pBase) / m_blockSize * m_blockSize;
    unsigned int writeOffset = (m_pWrite - m_pBase + (m_blockSize - 1)) / m_blockSize * m_blockSize;
    if (readOffset < writeOffset)
    {
        return numBlocks - (writeOffset - readOffset) / m_blockSize;
    }
    return (readOffset - writeOffset) / m_blockSize;
}

unsigned int EPs2DiscRingBuffer::GetUsedSize()
{
    unsigned int usedSize = 0;
    if (m_pRead == m_pWrite)
    {
        if (m_bFull)
        {
            usedSize = m_size;
        }
    }
    else if (m_pRead < m_pWrite)
    {
        usedSize = m_pWrite - m_pRead;
    }
    else
    {
        usedSize = m_size - (m_pRead - m_pWrite);
    }
    return usedSize;
}

inline void EPs2DiscRingBuffer::AdvanceRead(int size)
{
    char* pRead = m_pRead + size;
    if (pRead == m_pBase + m_size)
    {
        pRead = m_pBase;
    }
    m_pRead = pRead;
}

void EPs2DiscRingBuffer::Read(void* pDest, int size)
{
    if (!size)
    {
        return;
    }

    char* pFirst;
    char* pSecond;
    int firstSize;
    if (m_pRead == m_pWrite)
    {
        if (m_bFull)
        {
            pFirst = m_pRead;
            firstSize = m_size - (m_pRead - m_pBase);
            pSecond = m_pBase;
        }
        else
        {
            pFirst = NULL;
            firstSize = 0;
            pSecond = NULL;
        }
    }
    else if (m_pRead < m_pWrite)
    {
        pFirst = m_pRead;
        firstSize = m_pWrite - m_pRead;
        pSecond = NULL;
    }
    else
    {
        pFirst = m_pRead;
        firstSize = m_size - (m_pRead - m_pBase);
        pSecond = m_pBase;
    }

    if (firstSize >= size)
    {
        memcpy(pDest, pFirst, size);
        AdvanceRead(size);
    }
    else
    {
        int secondSize = size - firstSize;
        memcpy(pDest, pFirst, firstSize);
        AdvanceRead(firstSize);
        memcpy((char*)pDest + firstSize, pSecond, secondSize);
        AdvanceRead(secondSize);
    }

    if (m_pWrite == m_pRead)
    {
        m_bFull = false;
    }
}
