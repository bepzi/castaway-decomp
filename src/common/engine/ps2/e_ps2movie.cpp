#include <eekernel.h>
#include <eeregs.h>
#include <eestruct.h>
#include <libgifpk.h>
#include <libipu.h>
#include "common/engine/ps2/e_ps2movie.h"
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/ps2/ps2discfileman.h"
#include "common/engine/core/e_app.h"
#include "common/base/core/e_file.h"

EPs2Movie* _pCurrentMovie = NULL;
static bool s_librariesUninitialized = true;
static const float kUnknownSizeFactor = 0.000151f;
static const int kMovieBufferAlignment = 64;

static inline void ReleaseBus() { __asm__ __volatile__("nop; nop; nop; nop; nop; nop"); }

static inline void* AllocBuffer(unsigned int size)
{ return _pApp->GetMovieHeap()->MallocAlignedWrapper(size, kMovieBufferAlignment, 0, 0); }

static inline void FreeBuffer(void*& pBuffer)
{
    if (pBuffer)
    {
        _pApp->GetMovieHeap()->Free(pBuffer);
        pBuffer = NULL;
    }
}

EPs2Movie::~EPs2Movie()
{
    _pCurrentMovie = NULL;
    Stop();
}

void EPs2Movie::Stop()
{
    if (!m_pFile)
    {
        return;
    }

    if (m_bTransferringAudio)
    {
        while (_discFileMan.IsTransferring())
        {
            ReleaseBus();
        }
    }

    if (m_bStreaming)
    {
        int interruptsEnabled = DIntr();
        unsigned int dmaEnable = *D_ENABLER;
        *D_ENABLEW = dmaEnable | D_ENABLE_CPND_M;
        *D3_CHCR;
        *D_CTRL;

        *D3_CHCR = 0;
        *D3_QWC = 0;
        *D4_CHCR = 0;
        *D4_QWC = 0;

        *D_ENABLEW = dmaEnable;
        __asm__ __volatile__("sync.l");
        if (interruptsEnabled)
        {
            EIntr();
        }

        sceMpegReset(&m_mpeg);
        sceMpegDelete(&m_mpeg);
        _discFileMan.StopStreaming((unsigned int)m_pFile->GetSystemHandle());
        _discFileMan.StopPcm();
    }

    FreeBuffer(m_pMpegWork);
    FreeBuffer(m_pImage);
    FreeBuffer(m_pFramePackets[0]);
    FreeBuffer(m_pFramePackets[1]);

    m_pFile = NULL;
    m_bStopped = true;
}

bool EPs2Movie::Load(EFile* pFile, unsigned int start, unsigned int size, unsigned int)
{
    if (s_librariesUninitialized)
    {
        sceIpuInit();
        sceMpegInit();
        s_librariesUninitialized = false;
    }

    m_fileSize = size;
    m_pFile = pFile;
    m_fileStart = start;
    m_bytesRead = 0;
    m_audioBytesReceived = 0;
    m_pCurrentFramePacket = NULL;
    m_bStopped = false;
    m_bStreaming = false;
    m_unknown356 = 0;
    m_unknown360 = 0;

    m_pMpegWork = AllocBuffer(kMpegWorkSize);
    m_pImage = AllocBuffer(kImageSize);
    if (!m_pMpegWork || !m_pImage)
    {
        return false;
    }

    if (!_discFileMan.StartStreaming((unsigned int)m_pFile->GetSystemHandle(), m_fileStart, m_fileSize,
                                     kNumStreamingBlocks, false))
    {
        return false;
    }

    m_videoTransferSize = 0;
    m_bStreaming = true;
    m_videoBuffer.Init(_pApp->GetMovieHeap(), kVideoBufferSize);
    m_readBuffer.Init(_pApp->GetMovieHeap(), kReadBufferSize);

    _discFileMan.InitPcm(kPcmBufferSize, 0);
    _discFileMan.SetPcmMode(0, 1);
    _discFileMan.SetPcmVolume(0, 0);

    m_unknown288 = 0;
    m_audioBytesHandled = 0;
    m_audioBuffer.Init(_pApp->GetMovieHeap(), kAudioBufferSize);
    m_iopWriteAddress = 0;
    m_bTransferringAudio = false;
    m_audioTransferSize = 0;
    m_bAudioNotStarted = true;

    sceMpegCreate(&m_mpeg, (unsigned char*)m_pMpegWork, kMpegWorkSize);
    sceMpegAddStrCallback(&m_mpeg, sceMpegStrM2V, 0, VideoStreamCallback, this);
    sceMpegAddStrCallback(&m_mpeg, sceMpegStrPCM, 0, AudioStreamCallback, this);
    sceMpegAddCallback(&m_mpeg, sceMpegCbNodata, NoDataCallback, this);
    sceMpegAddCallback(&m_mpeg, sceMpegCbBackground, BackgroundCallback, this);
    sceMpegAddCallback(&m_mpeg, sceMpegCbError, ErrorCallback, this);

    m_unknown324 = 0;
    m_pFramePackets[0] = AllocBuffer(kFramePacketSize);
    m_pFramePackets[1] = AllocBuffer(kFramePacketSize);
    if (!m_pFramePackets[0] || !m_pFramePackets[1])
    {
        return false;
    }

    FillReadBuffer(kReadUntilFull);
    _pCurrentMovie = this;
    return true;
}

void EPs2Movie::UpdateAudio()
{
    if (m_bTransferringAudio)
    {
        if (_discFileMan.IsTransferring())
        {
            return;
        }

        m_audioBuffer.AdvanceRead(m_audioTransferSize);
        m_bTransferringAudio = false;
        m_audioTransferSize = 0;

        if (m_bAudioNotStarted)
        {
            _discFileMan.StartPcm();
            _discFileMan.SetPcmVolume(SOUND_MAX_PCM_VOLUME, SOUND_MAX_PCM_VOLUME);
            m_bAudioNotStarted = false;
        }
    }

    if (!m_audioBuffer.GetNumUsed())
    {
        return;
    }

    SOUND_PCMStatus status;
    _discFileMan.GetPcmStatus(&status);

    char* pData;
    unsigned int size;
    unsigned int wrappedSize;
    m_audioBuffer.GetReadRegion(pData, size, wrappedSize);

    unsigned int transferSize;
    if (m_bAudioNotStarted)
    {
        m_iopWriteAddress = status.buffer;
        transferSize = RoundToIopTransfer(size);
        if (transferSize > status.bufferSize)
        {
            transferSize = status.bufferSize;
        }
        SendAvailableAudio(pData, transferSize, status.buffer, status.bufferSize);
    }
    else if ((int)(RoundToIopTransfer(size) + RoundToIopTransfer(wrappedSize)) > 0)
    {
        unsigned int available;
        if (status.playAddress >= m_iopWriteAddress)
        {
            available = status.playAddress - m_iopWriteAddress;
            SendAvailableAudio(pData, available < RoundToIopTransfer(size) ? available : RoundToIopTransfer(size),
                               status.buffer, status.bufferSize);
        }
        else
        {
            available = status.buffer + status.bufferSize - m_iopWriteAddress;
            SendAvailableAudio(pData, available < RoundToIopTransfer(size) ? available : RoundToIopTransfer(size),
                               status.buffer, status.bufferSize);
        }
    }
    else
    {
        transferSize = 0;
    }
}

void EPs2Movie::BuildFramePackets()
{
    int screenWidth = _ps2Gfx.GetScreenXSize();
    int screenHeight = _ps2Gfx.m_displayHeight;
    int bufferWidth = (screenWidth + kFrameBufferWidthUnit - 1) / kFrameBufferWidthUnit;

    int numColumns = m_mpeg.width / kMacroblockSize;
    int numRows = m_mpeg.height / kMacroblockSize;
    int screenColumns = screenWidth / kMacroblockSize;
    int screenRows = screenHeight / kMacroblockSize;

    int left = m_MovieX == kCenter ? (screenWidth - m_mpeg.width) / 2 : m_MovieX;
    int top = m_MovieY == kCenter ? (screenHeight - m_mpeg.height) / 2 : m_MovieY;

    int frameBufferFormat = SCE_GS_PSMCT32;
    if (numColumns > screenColumns)
    {
        numColumns = screenColumns;
    }
    long frameBufferWidth = bufferWidth;

    for (int i = 0; i < kNumFrameBuffers; i++)
    {
        sceGifPacket packet;
        int frameBufferBlock = i ? screenWidth * (kFrameBufferHeight / kPixelsPerBlock) : 0;
        char* pMacroblock = (char*)m_pImage;

        sceGifPkInit(&packet, (u_long128*)m_pFramePackets[i]);
        sceGifPkReset(&packet);

        sceGifPkCnt(&packet, 0, 0, 0);
        sceGifPkAddGsData(&packet, SCE_GIF_SET_TAG(3, 0, 0, 0, SCE_GIF_PACKED, 1));
        sceGifPkAddGsData(&packet, SCE_GIF_PACKED_AD);
        sceGifPkAddGsData(&packet, 0);
        sceGifPkAddGsData(&packet, SCE_GS_TEXFLUSH);
        sceGifPkAddGsAD(&packet, SCE_GS_BITBLTBUF,
                        SCE_GS_SET_BITBLTBUF(0, 0, 0, frameBufferBlock, frameBufferWidth, frameBufferFormat));
        sceGifPkAddGsAD(&packet, SCE_GS_TRXREG, SCE_GS_SET_TRXREG(kMacroblockSize, kMacroblockSize));

        for (int column = 0; column < numColumns; column++)
        {
            for (int row = 0; row < numRows; row++)
            {
                if (row < screenRows)
                {
                    sceGifPkCnt(&packet, 0, 0, 0);
                    sceGifPkAddGsData(&packet, SCE_GIF_SET_TAG(2, 0, 0, 0, SCE_GIF_PACKED, 1));
                    sceGifPkAddGsData(&packet, SCE_GIF_PACKED_AD);
                    sceGifPkAddGsAD(
                        &packet, SCE_GS_TRXPOS,
                        SCE_GS_SET_TRXPOS(0, 0, left + column * kMacroblockSize, top + row * kMacroblockSize, 0));
                    sceGifPkAddGsAD(&packet, SCE_GS_TRXDIR, SCE_GS_SET_TRXDIR(0));

                    sceGifPkCnt(&packet, 0, 0, 0);
                    sceGifPkAddGsData(&packet, SCE_GIF_SET_TAG(kMacroblockQuadwords, 0, 0, 0, SCE_GIF_IMAGE, 0));
                    sceGifPkRef(&packet, (u_long128*)((unsigned int)pMacroblock & kPhysicalAddressMask),
                                kMacroblockQuadwords, 0, 0, 0);
                }
                pMacroblock += kMacroblockBytes;
            }
        }

        sceGifPkEnd(&packet, 0, 0, 0);
        sceGifPkAddGsData(&packet, SCE_GIF_SET_TAG(2, 1, 0, 0, SCE_GIF_PACKED, 1));
        sceGifPkAddGsData(&packet, SCE_GIF_PACKED_AD);
        sceGifPkAddGsData(&packet, 0);
        sceGifPkAddGsData(&packet, SCE_GS_TEXFLUSH);
        sceGifPkAddGsData(&packet, 0);
        sceGifPkAddGsData(&packet, SCE_GS_LABEL);

        sceGifPkTerminate(&packet);
        FlushCache(WRITEBACK_DCACHE);
    }
}

void EPs2Movie::ShowNextFrame()
{
    if (IsFinished())
    {
        return;
    }

    *T0_MODE = (T_MODE_CLKS_HBLNK << T_MODE_CLKS_O) | T_MODE_CUE_M;
    *T0_COUNT = 0;

    if (sceMpegGetPicture(&m_mpeg, m_pImage, kMaxMacroblocks) < 0)
    {
        Printf("error in sceMpegGetPicture\n");
        Stop();
        return;
    }

    if (m_mpeg.frameCount == 0)
    {
        BuildFramePackets();
    }

    m_pCurrentFramePacket = m_pFramePackets[_ps2Renderer.m_frameBuffer];
    _ps2Renderer.SendMovieFrame(m_pCurrentFramePacket);
    m_unknown324 = (int)((float)GetWidth() * GetHeight() * kUnknownSizeFactor);
    FillReadBuffer(kReadUntilBlockFree);
}

int EPs2Movie::AudioStreamCallback(sceMpeg* pMpeg, sceMpegCbData* pCallbackData, void* pUser)
{
    EPs2Movie* pMovie = (EPs2Movie*)pUser;
    sceMpegCbDataStr* pStream = (sceMpegCbDataStr*)pCallbackData;
    int packetSize = pStream->len - kAudioPacketHeaderSize;
    unsigned char* pPacket = pStream->data + kAudioPacketHeaderSize;

    pStream->len = packetSize;
    pStream->data = pPacket;

    int numHandled = pMovie->m_audioBytesHandled;
    if (numHandled > packetSize)
    {
        numHandled = packetSize;
    }
    unsigned char* pData = pPacket + numHandled;
    int size = packetSize - numHandled;
    pMovie->m_audioBytesHandled -= numHandled;
    if (size <= 0)
    {
        return true;
    }

    if (pMovie->m_audioBytesReceived < sizeof(pMovie->m_audioHeader))
    {
        int headerSize = sizeof(pMovie->m_audioHeader) - pMovie->m_audioBytesReceived;
        if (headerSize > size)
        {
            headerSize = size;
        }

        // POTENTIAL RETAIL BUG: the offset counts whole headers instead of bytes
        memcpy(&pMovie->m_audioHeader + pMovie->m_audioBytesReceived, pData, headerSize);

        pData += headerSize;
        size -= headerSize;
        pMovie->m_audioBytesHandled += headerSize;
        pMovie->m_audioBytesReceived += headerSize;
    }

    int numFree = pMovie->m_audioBuffer.GetNumFree();
    int writeSize = EMIN(size, numFree);
    if (writeSize > 0)
    {
        pMovie->m_audioBuffer.Write(pData, writeSize);
        size -= writeSize;
        pMovie->m_audioBytesReceived += writeSize;
        pMovie->m_audioBytesHandled += writeSize;
    }

    if (size > 0)
    {
        return false;
    }

    pMovie->m_audioBytesHandled = 0;
    return true;
}

int EPs2Movie::NoDataCallback(sceMpeg* pMpeg, sceMpegCbData* pCallbackData, void* pUser)
{
    EPs2Movie* pMovie = (EPs2Movie*)pUser;
    int numTries = 0;
    bool bTimeout = false;

    pMovie->m_videoBuffer.AdvanceRead(pMovie->m_videoTransferSize);
    pMovie->m_videoTransferSize = 0;

    while (pMovie->m_videoBuffer.GetNumUsed() < kMaxVideoTransferSize)
    {
        if (numTries > kMaxReadTries)
        {
            bTimeout = true;
        }
        numTries++;

        if (pMovie->m_audioBuffer.GetNumUsed() == kAudioBufferSize)
        {
            pMovie->UpdateAudio();
        }

        if (!pMovie->FillReadBuffer(kReadUntilBlockFree) && pMovie->m_bytesRead >= pMovie->m_fileSize &&
            pMovie->m_readBuffer.GetNumUsed() < kQuadwordSize)
        {
            break;
        }

        if (bTimeout)
        {
            _discFileMan.StopStreaming((unsigned int)pMovie->m_pFile->GetSystemHandle());
            sceMpegGetPictureAbort(pMpeg);
            return true;
        }
    }

    char* pData;
    unsigned int size;
    unsigned int wrappedSize;
    pMovie->m_videoBuffer.GetReadRegion(pData, size, wrappedSize);

    unsigned int transferSize = size;
    if (pMovie->m_bytesRead >= pMovie->m_fileSize)
    {
        unsigned int paddedSize = (transferSize + kQuadwordSize - 1) & ~(kQuadwordSize - 1);
        memset(pData + transferSize, 0, paddedSize - transferSize);
        transferSize = paddedSize;
    }
    else
    {
        transferSize &= ~(kQuadwordSize - 1);
    }
    if (transferSize > kMaxVideoTransferSize)
    {
        transferSize = kMaxVideoTransferSize;
    }

    *D4_QWC = transferSize / kQuadwordSize;
    *D4_MADR = (unsigned int)pData;
    *D4_CHCR = D_CHCR_DIR_M | D_CHCR_STR_M;
    pMovie->m_videoTransferSize = transferSize;
    return true;
}

int EPs2Movie::FillReadBuffer(ReadMode mode)
{
    if (m_bytesRead >= m_fileSize)
    {
        return Demux();
    }

    bool bDone = false;
    char* pWrite;
    unsigned int size;
    m_readBuffer.GetWriteRegion(pWrite, size);

    unsigned int minFreeSize = 0;
    switch (mode)
    {
        case kReadUntilBlockFree:
        default:
            minFreeSize = _discFileMan.GetStreamingBufferSize((unsigned int)m_pFile->GetSystemHandle());
            break;
        case kReadUntilHalfBlockFree:
            minFreeSize = _discFileMan.GetStreamingBufferSize((unsigned int)m_pFile->GetSystemHandle()) / 2;
            break;
        case kReadUntilFull:
            break;
    }

    int numDemuxed = 0;
    unsigned int freeSize;
    do
    {
        if (size)
        {
            unsigned int readSize =
                _discFileMan.ReadStreamingNoWait((unsigned int)m_pFile->GetSystemHandle(), pWrite, size, &bDone, true);
            m_readBuffer.AdvanceWrite(readSize);
            m_bytesRead += readSize;

            if (readSize == size && !bDone)
            {
                m_readBuffer.GetWriteRegion(pWrite, size);
                if (size)
                {
                    readSize = _discFileMan.ReadStreamingNoWait((unsigned int)m_pFile->GetSystemHandle(), pWrite, size,
                                                                &bDone, true);
                    m_readBuffer.AdvanceWrite(readSize);
                    m_bytesRead += readSize;
                }
            }
        }

        m_readBuffer.GetWriteRegion(pWrite, size);
        freeSize = m_readBuffer.GetNumFree();
        numDemuxed += Demux();
    } while (freeSize > minFreeSize && !bDone);

    return numDemuxed;
}

int EPs2Movie::Demux()
{
    char* pData;
    unsigned int size;
    unsigned int wrappedSize;
    m_readBuffer.GetReadRegion(pData, size, wrappedSize);
    if (!size)
    {
        return 0;
    }

    int numDemuxed = sceMpegDemuxPssRing(&m_mpeg, (unsigned char*)pData, size + wrappedSize,
                                         (unsigned char*)m_readBuffer.GetBuffer(), m_readBuffer.GetSize());
    m_readBuffer.AdvanceRead(numDemuxed);
    return numDemuxed;
}

void EPs2Movie::SendAudio(char* pData,
                          unsigned int size,
                          unsigned int iopBuffer,
                          unsigned int iopBufferSize,
                          bool bWait)
{
    _discFileMan.TransferToIop(pData, m_iopWriteAddress, size, bWait);
    m_iopWriteAddress += size;
    if (m_iopWriteAddress >= iopBuffer + iopBufferSize)
    {
        m_iopWriteAddress = iopBuffer;
    }

    if (bWait == true)
    {
        m_audioBuffer.AdvanceRead(size);
    }
    else
    {
        m_bTransferringAudio = true;
        m_audioTransferSize = size;
    }
}

void EPs2Movie::Update()
{
    if (IsFinished())
    {
        return;
    }

    _ps2Renderer.QueueSetupFrameBuffer();
    _ps2Renderer.SetupFrameBuffer();
    UpdateAudio();
    ShowNextFrame();
    _ps2Renderer.QueueSwapBuffer();
    _ps2Renderer.QueueCompletionEvent(_pEngine->m_frameEvent);
}

bool EPs2Movie::IsFinished()
{
    if (!m_pFile)
    {
        return true;
    }

    int isEnd = sceMpegIsEnd(&m_mpeg);
    return isEnd || m_bStopped;
}

int EPs2Movie::ErrorCallback(sceMpeg*, sceMpegCbData*, void*) { return true; }

int EPs2Movie::VideoStreamCallback(sceMpeg*, sceMpegCbData* pCallbackData, void* pUser)
{
    EPs2Movie* pMovie = (EPs2Movie*)pUser;
    sceMpegCbDataStr* pStream = (sceMpegCbDataStr*)pCallbackData;
    if (pMovie->m_videoBuffer.GetNumFree() < pStream->len)
    {
        return false;
    }

    pMovie->m_videoBuffer.WriteUncached(pStream->data, pStream->len);
    return true;
}

int EPs2Movie::BackgroundCallback(sceMpeg*, sceMpegCbData*, void*) { return true; }

void EPs2Movie::SkipFrames(int numFrames)
{
    for (int i = 0; i < numFrames && !IsFinished(); i++)
    {
        sceMpegGetPicture(&m_mpeg, m_pImage, kMaxMacroblocks);
        FillReadBuffer(kReadUntilBlockFree);
    }
}
