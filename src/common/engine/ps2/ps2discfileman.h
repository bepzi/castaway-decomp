#ifndef COMMON_ENGINE_PS2_PS2DISCFILEMAN_H
#define COMMON_ENGINE_PS2_PS2DISCFILEMAN_H

#include <EABase/eabase.h>
#include <multistream.h>
#include "common/base/core/e_event.h"
#include "common/base/core/e_mutex.h"
#include "common/base/e_standard_macros.h"

struct EPs2DiscFileInfo
{
    enum Field
    {
        kFieldState = 1 << 0,
        kFieldMode = 1 << 1,
        kFieldPriority = 1 << 2,
        kFieldOffset = 1 << 3,
        kFieldFileSize = 1 << 4,
        kFieldLooping = 1 << 5,
        kFieldLoopStart = 1 << 6,
        kFieldLoopEnd = 1 << 7
    };

    enum State
    {
        kStateInvalidHandle = -4,
        kStateClosed = 0,
        kStateIdle = 1,
        kStatePlaying = 2
    };

    enum Mode
    {
        kModeFastLoad = 0,
        kModeDirect = 1,
        kModeToIop = 2,
        kModeToSpu = 3
    };

    unsigned int m_structSize;
    unsigned int m_handle;
    unsigned char m_fields;
    signed char m_state;
    Mode m_mode : 6;
    unsigned int m_priority : 9;
    unsigned int m_looping : 1;
    unsigned int m_offset;
    unsigned int m_fileSize;
    unsigned int m_loopStart;
    unsigned int m_loopEnd;
};

struct EPs2DiscReadRequest : public EPs2DiscFileInfo
{
    enum Flags
    {
        kFlag_Unknown1 = 1 << 0,
        kFlag_Unknown2 = 1 << 1,
        kFlag_Unknown4 = 1 << 2,
        kFlag_Unknown8 = 1 << 3
    };

    unsigned int m_flags;
    char* m_pBuffer;
    int m_size;
};

struct EPs2DiscOpenParams
{
    static const int kMaxNameLength = 256;

    unsigned int m_structSize;
    int m_unknown4;
    unsigned char m_fields;
    int m_unknown12[4];
    char m_name[kMaxNameLength];
    int m_unknown284;
};

struct EPs2DiscStreamBuffer
{
    char* m_pRead;
    char* m_pWrite;
    char* m_pBase;
};

class EPs2DiscRingBuffer
{
public:
    EPs2DiscRingBuffer(int numBlocks, int blockSize);
    EPs2DiscRingBuffer(int numBlocks, int blockSize, char* pBuffer, int size, EMutex* pBufferMutex);
    ~EPs2DiscRingBuffer();
    bool IsValid() const { return m_pBase != NULL; }
    char* GetWritePointer();
    void AdvanceWrite(int size);
    unsigned int GetNumFreeBlocks();
    unsigned int GetUsedSize();
    unsigned int GetSize() const { return m_size; }
    void Read(void* pDest, int size);

private:
    char* Wrap(char* p);
    void AdvanceRead(int size);

    char* m_pBase;
    char* m_pRead;
    char* m_pWrite;
    unsigned int m_size;
    unsigned int m_blockSize;
    bool m_bFull;
    bool m_bExternalBuffer;
    EMutex* m_pBufferMutex;
    EMutex m_mutex;
    int m_unknown56;
};

class EPs2DiscFile
{
public:
    static const int kMaxNameLength = 64;

    EPs2DiscFile() : m_dataEvent(1) {}
    void LockStream() { m_pStreamMutex->Lock(); }
    void UnlockStream() { m_pStreamMutex->Unlock(); }
    void SetReadTarget(const EPs2DiscReadRequest& request);
    void WaitForData();
    void EndStreaming();

    unsigned int m_size;
    int m_stream;
    int m_childStream;
    int m_channel;
    int m_childChannel;
    EPs2DiscReadRequest m_request;
    bool m_bOpen;
    int m_volumeLeft;
    int m_volumeRight;
    bool m_bWaitingForData;
    bool m_bRestart;
    int m_bytesRead;
    bool m_bEndReached;
    EPs2DiscStreamBuffer* m_pStreamBuffer;
    EMutex* m_pStreamMutex;
    char m_name[kMaxNameLength];
    int m_priority;
    int m_lsn;
    EEvent m_dataEvent;
    EMutex m_mutex;
    bool m_bWaitingForAddress;
    char* m_pWaitAddress;
    int m_unknown220[2];
    bool m_bFastLoad;
    bool m_bStreaming;
    bool m_bStreamingDone;
    bool m_bStreamingStalled;
    EPs2DiscRingBuffer* m_pRingBuffer;
    EEvent* m_pStreamingEvent;
    unsigned int m_retryCount;
    volatile bool m_bStopping;
};

class EPs2DiscFileManager
{
public:
    enum Stream
    {
        kStreamDefault = 0,
        kStreamMovie = 1,
        kStreamMusic = 2,
        kStreamMusicChild = 3,
        kStreamSamples = 4,
        kNumStreams = 5
    };

    enum PlayError
    {
        kPlayErrorInvalidChannel = -1,
        kPlayErrorChannelBusy = -2,
        kPlayErrorFailed = -3
    };

    static const int kInvalidIndex = -1;
    static const int kDefaultVolumeHandle = -1;
    static const int kVolumeNotSet = -1;

    EPs2DiscFileManager()
    {
        m_bInitialized = false;
        m_pFiles = NULL;
        m_pStreamUsed = NULL;
        m_numStreams = 0;
        m_defaultVolumeLeft = SOUND_MAX_VOLUME;
        m_defaultVolumeRight = SOUND_MAX_VOLUME;
    }

    ~EPs2DiscFileManager()
    {
        m_bInitialized = false;
        SAFE_DELETE_ARR(m_pFiles);
        SAFE_DELETE_ARR(m_pStreamUsed);
        SOUND_CloseFastLoad();
        StopMonitorThread();
    }

    bool Init(int maxFiles, int maxRequests);
    bool Update();
    unsigned int Open(const char* pszFileName);
    bool Close(unsigned int handle);
    unsigned int Read(unsigned int handle, unsigned int size, void* pBuffer, int64_t offset);
    bool SetPriority(unsigned int handle, unsigned int priority);
    int Read(const EPs2DiscReadRequest& request);
    EPs2DiscFileInfo GetFileInfo(unsigned int handle, bool bLock);
    bool SetFileInfo(const EPs2DiscFileInfo& info, bool bReplaceFields, bool bLock);
    int GetStream(unsigned int handle);
    int GetChildStream(unsigned int handle);
    int GetLSN(unsigned int handle);

    bool Play(const EPs2DiscReadRequest& request, int adsr1, int adsr2);
    bool Stop(unsigned int handle, bool bStopStream);
    bool Pause(unsigned int handle);
    bool Resume(unsigned int handle);
    bool SetVolume(int volumeLeft, int volumeRight, int handle);

    bool StartStreaming(unsigned int handle, int64_t offset, int64_t size, int numBlocks, bool bUseStreamBuffer);
    bool WaitForStreaming(unsigned int handle, unsigned int size, bool bLock);
    unsigned int ReadStreaming(unsigned int handle, void* pBuffer, unsigned int size, bool* pDone, bool bLock);
    unsigned int ReadStreamingNoWait(unsigned int handle, void* pBuffer, unsigned int size, bool* pDone, bool bLock);
    void StopStreaming(unsigned int handle);
    void StopAllStreaming();
    unsigned int GetStreamingBufferSize(unsigned int handle);

    void SetSampleAddress(int sample, int spuAddress);
    void RemoveSample(int sample);
    int PlaySample(int sample,
                   unsigned int channel,
                   bool bLooping,
                   int volumeLeft,
                   int volumeRight,
                   int pitch,
                   int adsr1,
                   int adsr2);
    int AllocChannel();
    bool StopChannel(unsigned int channel);
    bool IsChannelPlaying(unsigned int channel);
    int SetChannelVolume(unsigned int channel, int volumeLeft, int volumeRight);
    int SetChannelPitch(unsigned int channel, int pitch);

    bool InitPcm(int size, int unknown);
    bool SetPcmMode(int unknown1, int unknown2);
    bool SetPcmVolume(int volumeLeft, int volumeRight);
    bool StartPcm();
    bool StopPcm();
    bool GetPcmStatus(SOUND_PCMStatus* pStatus);
    bool TransferToIop(const void* pData, unsigned int iopAddress, int size, bool bWait);
    int IsTransferring();

    void RestartOtherFiles(EPs2DiscFile* pFile);

private:
    static int FastLoadCallback();
    static int CommandDoneCallback(int, int, int, int);
    static void ReadThreadMain(void* pParam);
    static bool StartReadThread(EPs2DiscReadRequest* pRequest);
    static void MonitorThreadMain(void*);
    static bool StartMonitorThread();
    static void StopMonitorThread();
    static void StopStreaming(EPs2DiscFile* pFile);

    void InitFiles(int maxFiles);
    void InitStreams();
    unsigned int Open(const EPs2DiscOpenParams& params);
    EPs2DiscFile* GetFileByIndex(int index);
    EPs2DiscFile* GetFile(unsigned int handle);
    unsigned int ReadFastLoad(EPs2DiscFile* pFile);
    unsigned int ReadDirect(EPs2DiscFile* pFile, int destination);
    void CancelPlay(EPs2DiscFile* pFile);

    EMutex m_mutex;
    EPs2DiscFile* m_pFiles;
    int m_numFiles;
    int m_numStreams;
    bool* m_pStreamUsed;
    bool m_channelUsed[SOUND_NUM_CHANNELS];
    int m_defaultVolumeLeft;
    int m_defaultVolumeRight;
    bool m_bFastLoadEnabled;
    bool m_bInitialized;
};

extern EPs2DiscFileManager _discFileMan;

#endif
