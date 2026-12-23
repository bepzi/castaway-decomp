#ifndef COMMON_ENGINE_PS2_E_PS2MOVIE_H
#define COMMON_ENGINE_PS2_E_PS2MOVIE_H

#include <libmpeg.h>
#include <string.h>
#include "common/base/ps2/e_ps2memory.h"
#include "common/base/ps2/e_ps2ringbuffer.h"
#include "common/engine/graphics/e_movie.h"
#include "common/engine/resource/eresloadcmdresult.h"

struct EPs2MovieAudioHeader
{ char m_data[40]; };

class EPs2Movie : public EMovie
{
public:
    static const int kCenter = -1;
    static const int kObjectAlignment = 16;

    void* operator new(size_t size)
    {
        void* p = MainHeap()->MallocAlignedWrapper(size, kObjectAlignment, 0, 0);
        memset(p, 0, size);
        return p;
    }

    void operator delete(void* p) { MainHeap()->Free(p); }

    EPs2Movie() : m_unknown332(0), m_unknown336(0) {}
    virtual bool Load(EFile* pFile, unsigned int start, unsigned int size, unsigned int);
    virtual void Stop();
    virtual bool IsFinished();
    virtual void Update();
    virtual ~EPs2Movie();
    virtual void ShowNextFrame();
    int GetWidth() const { return m_mpeg.width; }
    int GetHeight() const { return m_mpeg.height; }

private:
    enum ReadMode
    {
        kReadUntilBlockFree = 0,
        kReadUntilHalfBlockFree = 1,
        kReadUntilFull = 2
    };

    static const int kNumFrameBuffers = 2;
    static const int kFrameBufferHeight = 512;
    static const int kFrameBufferWidthUnit = 64;
    static const int kPixelsPerBlock = 64;
    static const int kMacroblockSize = 16;
    static const int kMacroblockBytes = kMacroblockSize * kMacroblockSize * 4;
    static const int kMaxMacroblocks = 1280;
    static const int kMpegWorkSize = 1484800;
    static const int kImageSize = kMaxMacroblocks * kMacroblockBytes;
    static const int kFramePacketSize = 152320;
    static const int kBufferAlignment = 64;
    static const int kNumStreamingBlocks = 2;
    static const int kReadBufferSize = 262144;
    static const int kVideoBufferSize = 262144;
    static const int kAudioBufferSize = 131072;
    static const int kPcmBufferSize = 131072;
    static const unsigned int kIopTransferSize = 64;
    static const int kMacroblockQuadwords = kMacroblockBytes / kQuadwordSize;
    static const unsigned int kMaxVideoTransferSize = 4096;
    static const int kMaxReadTries = 1000;
    static const int kAudioPacketHeaderSize = 4;

    static int ErrorCallback(sceMpeg* pMpeg, sceMpegCbData* pData, void* pUser);
    static int NoDataCallback(sceMpeg* pMpeg, sceMpegCbData* pData, void* pUser);
    static int BackgroundCallback(sceMpeg* pMpeg, sceMpegCbData* pData, void* pUser);
    static int VideoStreamCallback(sceMpeg* pMpeg, sceMpegCbData* pData, void* pUser);
    static int AudioStreamCallback(sceMpeg* pMpeg, sceMpegCbData* pData, void* pUser);

    static unsigned int RoundToIopTransfer(unsigned int size) { return size & ~(kIopTransferSize - 1); }
    static void* AllocBuffer(unsigned int size);
    static void FreeBuffer(void*& pBuffer);

    void UpdateAudio();
    void SendAudio(char* pData, unsigned int size, unsigned int iopBuffer, unsigned int iopBufferSize, bool bWait);

    void SendAvailableAudio(char* pData, unsigned int size, unsigned int iopBuffer, unsigned int iopBufferSize)
    {
        if (size)
        {
            SendAudio(pData, size, iopBuffer, iopBufferSize, false);
        }
    }

    void BuildFramePackets();
    int FillReadBuffer(ReadMode mode);
    int Demux();

    sceMpeg m_mpeg;
    void* m_pFramePackets[kNumFrameBuffers];
    void* m_pCurrentFramePacket;
    EFile* m_pFile;
    EPs2RingBuffer m_readBuffer;
    void* m_pMpegWork;
    void* m_pImage;
    EPs2RingBuffer m_videoBuffer;
    unsigned int m_videoTransferSize;
    EPs2MovieAudioHeader m_audioHeader;
    EPs2RingBuffer m_audioBuffer;
    int m_unknown288;
    int m_audioBytesHandled;
    unsigned int m_audioBytesReceived;
    unsigned int m_iopWriteAddress;
    bool m_bAudioNotStarted;
    bool m_bTransferringAudio;
    unsigned int m_audioTransferSize;
    unsigned int m_fileSize;
    unsigned int m_bytesRead;
    int m_unknown324;
    bool m_bStopped;
    int m_unknown332;
    int m_unknown336;
    EResLoadCmdResult m_loadResult;
    unsigned int m_fileStart;
    int m_unknown356;
    int m_unknown360;
    bool m_bStreaming;
};

extern EPs2Movie* _pCurrentMovie;

#endif
