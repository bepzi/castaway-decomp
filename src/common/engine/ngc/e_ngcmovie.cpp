#include "common/engine/ngc/e_ngcaudio.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/ngc/e_thp.h"
#include <revolution/OS/OSAddress.h>
#include <revolution/OS/OSMessage.h>
#include <revolution/OS/OSThread.h>
#include <revolution/GX/GXFrameBuf.h>

#include <revolution/GX/GXFrameBuf.h>
#include "common/base/core/e_allocgroup.h"
#include "common/engine/graphics/e_movie.h"

#include "common/engine/ngc/e_ngcmovie.h"
#include "common/base/ngc/dvd_fileinfo.h"
#include "common/engine/ngc/e_ngcctrlmanager.h"
#include "common/engine/core/e_app.h"
#include "common/engine/graphics/e_graphics.h"
#include <revolution/THP.h>
#include <revolution/VI/vi.h>

// the last index of VolumeTable
static const int kMaxVolume = 127;

static unsigned short VolumeTable[kMaxVolume + 1] = {
    0,     2,     8,     18,    32,    50,    73,    99,    130,   164,   203,   245,   292,   343,   398,   457,
    520,   587,   658,   733,   812,   895,   983,   1074,  1170,  1269,  1373,  1481,  1592,  1708,  1828,  1952,
    2080,  2212,  2348,  2488,  2632,  2781,  2933,  3090,  3250,  3415,  3583,  3756,  3933,  4114,  4298,  4487,
    4680,  4877,  5079,  5284,  5493,  5706,  5924,  6145,  6371,  6600,  6834,  7072,  7313,  7559,  7809,  8063,
    8321,  8583,  8849,  9119,  9394,  9672,  9954,  10241, 10531, 10826, 11125, 11427, 11734, 12045, 12360, 12679,
    13002, 13329, 13660, 13995, 14335, 14678, 15025, 15377, 15732, 16092, 16456, 16823, 17195, 17571, 17951, 18335,
    18723, 19115, 19511, 19911, 20316, 20724, 21136, 21553, 21974, 22398, 22827, 23260, 23696, 24137, 24582, 25031,
    25484, 25941, 26402, 26868, 27337, 27810, 28288, 28769, 29255, 29744, 30238, 30736, 31238, 31744, 32254, 32768
};
static const size_t kThreadStackSize = 4096;
static const int kSoundBufferSamples = 160;
static const int kPalFieldRate = 5000;
static const int kNtscFieldRate = 5994;
static const unsigned long kTHPVersion = 0x11000;
static const size_t kTHPWorkSize = 0x1000;
static const size_t kTHPFrameHeaderSize = 8;
static const size_t kSampleSize = 2 * sizeof(short);
static const int kMovieAllocAlign = 64;
static const int kMovieReadPriority = 2;
static const int kMovieReadFatal = -1;
static const int kVideoDecodeThreadPriority = 11;
static const int kAudioDecodeThreadPriority = 12;
static const int kReadThreadPriority = 13;
static const int kMovieCentred = -1;
static const int kBufferAlign = 32;
static const int kVolumeShift = 15;
static const int kSampleMin = -32768;
static const int kSampleMax = 32767;
static THPTextureSet* const kTextureSetUndecided = (THPTextureSet*)-1;
static void* const kPrepareReady = (void*)1;
static void* const kPrepareFailed = NULL;

static OSThread VideoDecodeThread;
static unsigned char VideoDecodeThreadStack[kThreadStackSize];
static OSMessageQueue FreeTextureSetQueue;
static OSMessageQueue DecodedTextureSetQueue;
static void* FreeTextureSetMessage[THPPlayer::kNumTextureSets];
static void* DecodedTextureSetMessage[THPPlayer::kNumTextureSets];
static OSThread AudioDecodeThread;
static unsigned char AudioDecodeThreadStack[kThreadStackSize];
static OSMessageQueue FreeAudioBufferQueue;
static OSMessageQueue DecodedAudioBufferQueue;
static void* FreeAudioBufferMessage[THPPlayer::kNumAudioBuffers];
static void* DecodedAudioBufferMessage[THPPlayer::kNumAudioBuffers];
static THPPlayer ActivePlayer;
static OSMessageQueue FreeReadBufferQueue;
static OSMessageQueue ReadedBufferQueue;
static OSMessageQueue ReadedBufferQueue2;
static void* FreeReadBufferMessage[THPPlayer::kNumReadBuffers];
static void* ReadedBufferMessage[THPPlayer::kNumReadBuffers];
static void* ReadedBufferMessage2[THPPlayer::kNumReadBuffers];
static OSThread ReadThread;
static unsigned char ReadThreadStack[kThreadStackSize];
static int WorkBuffer[16] __attribute__((aligned(kBufferAlign)));
static OSMessageQueue PrepareReadyQueue;
static OSMessageQueue UsedTextureSetQueue;
static void* UsedTextureSetMessage[THPPlayer::kNumTextureSets];
static signed short SoundBuffer[2][kSoundBufferSamples * 2] __attribute__((aligned(kBufferAlign)));
static int VideoDecodeThreadCreated;
static int First;
static int AudioDecodeThreadCreated;
static int ReadThreadCreated;
static void* PrepareReadyMessage;
static void (*OldVIPostCallback)(unsigned long);
static int SoundBufferIndex;
static void (*OldAIDCallback)();
static short* LastAudioBuffer;
static short* CurAudioBuffer;
static int AudioSystem;
static unsigned char gIsSoundPaused;
static unsigned char miniaudioboot;
static bool bPausedDueToDiskError;
static bool bWasPlayingWhenPaused;

static void THPAudioMixCallback();
static void MixAudio(short* destination, short* source, unsigned int sample);
static void* PopDecodedAudioBuffer(int flag);
static void PushDecodedTextureSet(void* msg);
static void* VideoDecoder(void*);
static void* VideoDecoderForOnMemory(void* ptr);
static void* PopFreeTextureSet();
static void VideoDecode(THPReadBuffer* readBuffer);
static void* Reader(void*);
static void* PopFreeReadBuffer();
static void PushReadedBuffer(void* msg);
static void* AudioDecoder(void*);
static void* AudioDecoderForOnMemory(void* ptr);
static void AudioDecode(THPReadBuffer* readBuffer);
static void* PopFreeAudioBuffer();
static void PushDecodedAudioBuffer(void* msg);
static void PlayControl(unsigned long retrace);
static bool CreateVideoDecodeThread(long param, unsigned char* ptr);
static bool CreateAudioDecodeThread(long param, unsigned char* ptr);
static bool CreateReadThread(long param);
static void InitAllMessageQueue();
static void VideoDecodeThreadStart();
static void AudioDecodeThreadStart();
static void ReadThreadStart();
static bool WaitUntilPrepare();
static void ReadThreadCancel();
static void VideoDecodeThreadCancel();
static void AudioDecodeThreadCancel();
static void* PopUsedTextureSet();
static void PushFreeReadBuffer(void* msg);
static void PushFreeTextureSet(void* msg);
static void PushFreeAudioBuffer(void* msg);
static void PushUsedTextureSet(void* msg);
static void* PopDecodedTextureSet(int flag);
static bool ProperTimingForStart();
static bool ProperTimingForGettingNextFrame();
static void THPGXYuv2RgbSetup(_GXRenderModeObj*);
static void THPGXYuv2RgbDraw(unsigned char* y_data,
                             unsigned char* u_data,
                             unsigned char* v_data,
                             short x,
                             short y,
                             short textureWidth,
                             short textureHeight,
                             short polygonWidth,
                             short polygonHeight);

ENgcMovie::ENgcMovie()
{
    m_initialized = false;
    _ngcAudio.InitAudio();
    if (gAudioEnabled == 0 && miniaudioboot == 0)
    {
        AIInit(NULL);
        AXInit();
        MIXInit();
        AXSetMode(AX_MODE_DPL2);
        unsigned int soundMode = SCGetSoundMode();
        if ((soundMode & 0xff) == 0)
        {
            MIXSetSoundMode(MIX_SOUND_MODE_MONO);
        }
        else
        {
            MIXSetSoundMode(MIX_SOUND_MODE_DPL2);
        }
        miniaudioboot = 1;
    }
    memset(&ActivePlayer, 0, sizeof(ActivePlayer));
    PlayerInit(kMovieAudioMixDelayed);
}

ENgcMovie::~ENgcMovie() { PlayerQuit(); }

bool ENgcMovie::Load(EFile*, unsigned int start, unsigned int, unsigned int)
{
    if (!PlayerOpen(start, false))
    {
        OSPanic(__FILE__, SOURCE_LINE(335), "Fail to open the thp file\n");
    }
    PlayerGetVideoInfo(&m_videoInfo);
    PlayerGetAudioInfo(&m_audioInfo);
    m_rmode = _ngcRenderer.GetRenderMode();
    if (!m_rmode)
    {
        _pGfx->Init();
        m_rmode = _ngcRenderer.GetRenderMode();
    }
    m_x = (m_rmode->fbWidth - m_videoInfo.xSize) >> 1;
    m_y = (m_rmode->efbHeight - m_videoInfo.ySize) >> 1;
    m_allocGroup.SetAllocHeap(_pApp->GetMovieHeap());
    PlayerCreateBuffers(m_allocGroup);
    m_audioTrack = 0;
    if (!PlayerPrepare(0, 0, 0))
    {
        OSPanic(__FILE__, SOURCE_LINE(361), "Fail to prepare\n");
    }
    return true;
}

void ENgcMovie::Start(int x, int y)
{
    if (x == kMovieCentred)
    {
        m_videoInfo.xSize += GetWidescreenOffset() * 2;
        if (m_videoInfo.xSize > m_rmode->fbWidth)
        {
            m_x = -GetWidescreenOffset();
        }
        else
        {
            m_x = ((m_rmode->fbWidth - m_videoInfo.xSize) >> 1) - GetWidescreenOffset();
        }
    }
    else
    {
        m_x = x;
    }
    if (y == kMovieCentred)
    {
        if (m_videoInfo.ySize > m_rmode->efbHeight)
        {
            m_y = 0;
        }
        else
        {
            m_y = (m_rmode->efbHeight - m_videoInfo.ySize) >> 1;
        }
    }
    else
    {
        m_y = y;
    }
    PlayerPlay();
    m_MovieY = m_y;
    m_MovieX = m_x;
}

void ENgcMovie::Stop()
{
    PlayerStop();
    PlayerClose();
    m_allocGroup.DeallocateAll();
}

void ENgcMovie::Reset() {}

bool ENgcMovie::IsFinished()
{
    if (bPausedDueToDiskError || PlayerGetState() == kMoviePlayerPrepared || PlayerGetState() == kMoviePlayerPlaying)
    {
        return false;
    }
    return true;
}

bool ENgcMovie::GetNextFrame()
{
    bool Result = false;
    switch (DVDGetDriveStatus())
    {
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            if (!bPausedDueToDiskError)
            {
                if (ActivePlayer.state == kMoviePlayerPlaying)
                {
                    bWasPlayingWhenPaused = true;
                    PlayerPause();
                }
                else
                {
                    bWasPlayingWhenPaused = false;
                }
                bPausedDueToDiskError = true;
            }
            break;
        case DVD_STATE_END:
        case DVD_STATE_WAITING:
        case DVD_STATE_PAUSING:
            break;
        default:
            if (bPausedDueToDiskError)
            {
                bPausedDueToDiskError = false;
                if (bWasPlayingWhenPaused)
                {
                    PlayerPlay();
                }
            }
            break;
    }
    if (!bPausedDueToDiskError && !s_bShuttingDown)
    {
        m_frame = PlayerDrawCurrentFrame(m_rmode, m_x, m_y, m_videoInfo.xSize, m_videoInfo.ySize);
        if (m_frame >= 0)
        {
            Result = true;
        }
        PlayerDrawDone();
    }
    return Result;
}

bool ENgcMovie::PlayerInit(int audioSystem)
{
    memset(&ActivePlayer, 0, sizeof(ActivePlayer));
    LCEnable();
    OSInitMessageQueue(&UsedTextureSetQueue, UsedTextureSetMessage, THPPlayer::kNumTextureSets);
    if (!THPInit())
    {
        return false;
    }
    unsigned char old = OSDisableInterrupts() != 0;
    AudioSystem = audioSystem;
    SoundBufferIndex = 0;
    LastAudioBuffer = NULL;
    CurAudioBuffer = NULL;
    OldAIDCallback = AIRegisterDMACallback(THPAudioMixCallback);
    if (OldAIDCallback == NULL && AudioSystem != kMovieAudioAlone)
    {
        AIRegisterDMACallback(NULL);
        OSRestoreInterrupts(old);
        return false;
    }
    OSRestoreInterrupts(old);
    if (AudioSystem == kMovieAudioAlone)
    {
        memset(SoundBuffer, 0, sizeof(SoundBuffer));
        DCFlushRange(SoundBuffer, sizeof(SoundBuffer));
        AIInitDMA(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
        AIStartDMA();
    }
    m_initialized = true;
    return true;
}

void ENgcMovie::PlayerQuit()
{
    LCDisable();
    unsigned char old = OSDisableInterrupts() != 0;
    if (OldAIDCallback)
    {
        AIRegisterDMACallback(OldAIDCallback);
    }
    OSRestoreInterrupts(old);
    m_initialized = false;
}

bool ENgcMovie::PlayerOpen(unsigned int start, bool onMemory)
{
    int i;
    const char* fileName = "data/movies.arc";
    if (!m_initialized)
    {
        return false;
    }
    if (ActivePlayer.open)
    {
        return false;
    }
    memset(&ActivePlayer.videoInfo, 0, sizeof(ActivePlayer.videoInfo));
    memset(&ActivePlayer.audioInfo, 0, sizeof(ActivePlayer.audioInfo));
    if (!DVDOpen(fileName, &ActivePlayer.fileInfo))
    {
        return false;
    }
    if (DVDReadPrio(&ActivePlayer.fileInfo, WorkBuffer, sizeof(WorkBuffer), start, kMovieReadPriority) < 0)
    {
        DVDClose(&ActivePlayer.fileInfo);
        return false;
    }
    memcpy(&ActivePlayer.header, WorkBuffer, sizeof(ActivePlayer.header));
    if (strcmp(ActivePlayer.header.magic, "THP") != 0)
    {
        DVDClose(&ActivePlayer.fileInfo);
        return false;
    }
    if (ActivePlayer.header.version != kTHPVersion)
    {
        DVDClose(&ActivePlayer.fileInfo);
        return false;
    }
    ActivePlayer.header.compInfoDataOffsets += start;
    ActivePlayer.header.offsetDataOffsets += start;
    ActivePlayer.header.movieDataOffsets += start;
    ActivePlayer.header.finalFrameDataOffsets += start;
    int offset = ActivePlayer.header.compInfoDataOffsets;
    if (DVDReadPrio(&ActivePlayer.fileInfo, WorkBuffer, ROUND_UP(sizeof(ActivePlayer.compInfo), kBufferAlign), offset,
                    kMovieReadPriority) < 0)
    {
        DVDClose(&ActivePlayer.fileInfo);
        return false;
    }
    memcpy(&ActivePlayer.compInfo, WorkBuffer, sizeof(ActivePlayer.compInfo));
    start = offset + sizeof(THPFrameCompInfo);
    ActivePlayer.audioExist = false;
    for (i = 0; i < (int)ActivePlayer.compInfo.numComponents; i++)
    {
        switch (ActivePlayer.compInfo.frameComp[i])
        {
            case kTHPComponentVideo:
                if (DVDReadPrio(&ActivePlayer.fileInfo, WorkBuffer,
                                ROUND_UP(sizeof(ActivePlayer.videoInfo), kBufferAlign), start, kMovieReadPriority) < 0)
                {
                    DVDClose(&ActivePlayer.fileInfo);
                    return false;
                }
                memcpy(&ActivePlayer.videoInfo, WorkBuffer, sizeof(ActivePlayer.videoInfo));
                start += sizeof(THPVideoInfo);
                break;
            case kTHPComponentAudio:
                if (DVDReadPrio(&ActivePlayer.fileInfo, WorkBuffer,
                                ROUND_UP(sizeof(ActivePlayer.audioInfo), kBufferAlign), start, kMovieReadPriority) < 0)
                {
                    DVDClose(&ActivePlayer.fileInfo);
                    return false;
                }
                memcpy(&ActivePlayer.audioInfo, WorkBuffer, sizeof(ActivePlayer.audioInfo));
                ActivePlayer.audioExist = true;
                start += sizeof(THPAudioInfo);
                break;
            default:
                return false;
        }
    }
    ActivePlayer.internalState = kMoviePlayerStopped;
    ActivePlayer.state = kMoviePlayerStopped;
    ActivePlayer.playFlag = 0;
    ActivePlayer.onMemory = onMemory;
    ActivePlayer.open = true;
    ActivePlayer.curVolume = kMaxVolume;
    ActivePlayer.targetVolume = kMaxVolume;
    ActivePlayer.rampCount = 0;
    return true;
}

bool ENgcMovie::PlayerClose()
{
    if (ActivePlayer.open)
    {
        if (!ActivePlayer.state)
        {
            ActivePlayer.open = false;
            DVDClose(&ActivePlayer.fileInfo);
            return true;
        }
    }
    return false;
}

bool ENgcMovie::PlayerCreateBuffers(EAllocGroup& allocGroup)
{
    unsigned int i;
    if (ActivePlayer.open && !ActivePlayer.state)
    {
        if (ActivePlayer.onMemory)
        {
            ActivePlayer.movieData = (unsigned char*)allocGroup.Alloc(
                ROUND_UP(ActivePlayer.header.movieDataSize, kBufferAlign), kMovieAllocAlign);
        }
        else
        {
            for (i = 0; i < THPPlayer::kNumReadBuffers; i++)
            {
                ActivePlayer.readBuffer[i].ptr = (unsigned char*)allocGroup.Alloc(
                    ROUND_UP(ActivePlayer.header.bufSize, kBufferAlign), kMovieAllocAlign);
            }
        }
        unsigned int ysize = ROUND_UP(ActivePlayer.videoInfo.xSize * ActivePlayer.videoInfo.ySize, kBufferAlign);
        unsigned int uvsize = ROUND_UP(ActivePlayer.videoInfo.xSize * ActivePlayer.videoInfo.ySize / 4, kBufferAlign);
        for (i = 0; i < THPPlayer::kNumTextureSets; i++)
        {
            ActivePlayer.textureSet[i].ytexture = (unsigned char*)allocGroup.Alloc(ysize, kMovieAllocAlign);
            DCInvalidateRange(ActivePlayer.textureSet[i].ytexture, ysize);
            ActivePlayer.textureSet[i].utexture = (unsigned char*)allocGroup.Alloc(uvsize, kMovieAllocAlign);
            DCInvalidateRange(ActivePlayer.textureSet[i].utexture, uvsize);
            ActivePlayer.textureSet[i].vtexture = (unsigned char*)allocGroup.Alloc(uvsize, kMovieAllocAlign);
            DCInvalidateRange(ActivePlayer.textureSet[i].vtexture, uvsize);
        }
        if (ActivePlayer.audioExist)
        {
            int asize = ROUND_UP(ActivePlayer.header.audioMaxSamples * kSampleSize, kBufferAlign);
            for (i = 0; i < THPPlayer::kNumAudioBuffers; i++)
            {
                ActivePlayer.audioBuffer[i].buffer = (short*)allocGroup.Alloc(asize, kMovieAllocAlign);
                ActivePlayer.audioBuffer[i].curPtr = ActivePlayer.audioBuffer[i].buffer;
                ActivePlayer.audioBuffer[i].validSample = 0;
            }
        }
        ActivePlayer.thpWork = allocGroup.Alloc(kTHPWorkSize, kMovieAllocAlign);
        return true;
    }
    return false;
}

bool ENgcMovie::PlayerPrepare(int frameNum, int playFlag, int audioTrack)
{
    if (ActivePlayer.open && !ActivePlayer.state)
    {
        if (frameNum > 0)
        {
            if (ActivePlayer.header.offsetDataOffsets == 0)
            {
                return false;
            }
            if ((int)ActivePlayer.header.numFrames > frameNum)
            {
                int offset = ActivePlayer.header.offsetDataOffsets + (frameNum - 1) * sizeof(WorkBuffer[0]);
                if (DVDReadPrio(&ActivePlayer.fileInfo, WorkBuffer, ROUND_UP(2 * sizeof(WorkBuffer[0]), kBufferAlign),
                                offset, kMovieReadPriority) < 0)
                {
                    return false;
                }
                ActivePlayer.initReadFrame = frameNum;
                ActivePlayer.initOffset = ActivePlayer.header.movieDataOffsets + WorkBuffer[0];
                ActivePlayer.initReadSize = WorkBuffer[1] - WorkBuffer[0];
            }
            else
            {
                return false;
            }
        }
        else
        {
            ActivePlayer.initOffset = ActivePlayer.header.movieDataOffsets;
            ActivePlayer.initReadSize = ActivePlayer.header.firstFrameSize;
            ActivePlayer.initReadFrame = frameNum;
        }
        if (ActivePlayer.audioExist)
        {
            if (audioTrack < 0 || audioTrack >= (int)ActivePlayer.audioInfo.sndNumTracks)
            {
                return false;
            }
            ActivePlayer.curAudioTrack = audioTrack;
        }
        playFlag &= kMoviePlayLoop;
        ActivePlayer.playFlag = playFlag;
        ActivePlayer.videoAhead = 0;
        if (ActivePlayer.onMemory)
        {
            if (DVDReadPrio(&ActivePlayer.fileInfo, ActivePlayer.movieData, ActivePlayer.header.movieDataSize,
                            ActivePlayer.header.movieDataOffsets, kMovieReadPriority) < 0)
            {
                return false;
            }
            unsigned char* ptr =
                ActivePlayer.movieData + ActivePlayer.initOffset - ActivePlayer.header.movieDataOffsets;
            CreateVideoDecodeThread(kVideoDecodeThreadPriority, ptr);
            if (ActivePlayer.audioExist)
            {
                CreateAudioDecodeThread(kAudioDecodeThreadPriority, ptr);
            }
        }
        else
        {
            CreateVideoDecodeThread(kVideoDecodeThreadPriority, NULL);
            if (ActivePlayer.audioExist)
            {
                CreateAudioDecodeThread(kAudioDecodeThreadPriority, NULL);
            }
            CreateReadThread(kReadThreadPriority);
        }
        InitAllMessageQueue();
        VideoDecodeThreadStart();
        if (ActivePlayer.audioExist)
        {
            AudioDecodeThreadStart();
        }
        if (!ActivePlayer.onMemory)
        {
            ReadThreadStart();
        }
        if (!WaitUntilPrepare())
        {
            return false;
        }
        ActivePlayer.state = kMoviePlayerPrepared;
        ActivePlayer.internalState = kMoviePlayerStopped;
        ActivePlayer.dispTextureSet = NULL;
        ActivePlayer.playAudioBuffer = NULL;
        ActivePlayer.curVideoNumber = 0;
        ActivePlayer.curAudioNumber = 0;
        OldVIPostCallback = VISetPostRetraceCallback(PlayControl);
        return true;
    }
    return false;
}

bool ENgcMovie::PlayerPlay()
{
    if (ActivePlayer.open && (ActivePlayer.state == kMoviePlayerPrepared || ActivePlayer.state == kMoviePlayerPaused))
    {
        ActivePlayer.state = kMoviePlayerPlaying;
        ActivePlayer.prevCount = 0;
        ActivePlayer.curCount = 0;
        ActivePlayer.retraceCount = -1;
        return true;
    }
    return false;
}

void ENgcMovie::PlayerStop()
{
    void* texture;
    if (ActivePlayer.open && ActivePlayer.state)
    {
        ActivePlayer.internalState = kMoviePlayerStopped;
        ActivePlayer.state = kMoviePlayerStopped;
        VISetPostRetraceCallback(OldVIPostCallback);
        if (!ActivePlayer.onMemory)
        {
            DVDCancel(&ActivePlayer.fileInfo.cb);
            ReadThreadCancel();
        }
        VideoDecodeThreadCancel();
        if (ActivePlayer.audioExist)
        {
            AudioDecodeThreadCancel();
        }
        do
        {
            texture = PopUsedTextureSet();
        } while (texture);
        ActivePlayer.rampCount = 0;
        ActivePlayer.curVolume = ActivePlayer.targetVolume;
        ActivePlayer.dvdError = 0;
        ActivePlayer.videoError = 0;
    }
}

bool ENgcMovie::PlayerPause()
{
    if (ActivePlayer.open && ActivePlayer.state == kMoviePlayerPlaying)
    {
        ActivePlayer.internalState = kMoviePlayerPaused;
        ActivePlayer.state = kMoviePlayerPaused;
        return true;
    }
    return false;
}

int ENgcMovie::PlayerDrawCurrentFrame(_GXRenderModeObj* rmode,
                                      unsigned int x,
                                      unsigned int y,
                                      unsigned int polygonW,
                                      unsigned int polygonH)
{
    int currentFrameNumber = -1;
    if (ActivePlayer.open && ActivePlayer.state && ActivePlayer.dispTextureSet)
    {
        THPGXYuv2RgbSetup(rmode);
        THPGXYuv2RgbDraw(ActivePlayer.dispTextureSet->ytexture, ActivePlayer.dispTextureSet->utexture,
                         ActivePlayer.dispTextureSet->vtexture, x, y, ActivePlayer.videoInfo.xSize,
                         ActivePlayer.videoInfo.ySize, polygonW, polygonH);
        currentFrameNumber =
            (ActivePlayer.dispTextureSet->frameNumber + ActivePlayer.initReadFrame) % ActivePlayer.header.numFrames;
    }
    return currentFrameNumber;
}

bool ENgcMovie::PlayerGetVideoInfo(THPVideoInfo* info)
{
    if (ActivePlayer.open)
    {
        memcpy(info, &ActivePlayer.videoInfo, sizeof(*info));
        return true;
    }
    return false;
}

bool ENgcMovie::PlayerGetAudioInfo(THPAudioInfo* info)
{
    if (ActivePlayer.open)
    {
        memcpy(info, &ActivePlayer.audioInfo, sizeof(*info));
        return true;
    }
    return false;
}

int ENgcMovie::PlayerGetState() { return ActivePlayer.state; }

void ENgcMovie::PlayerDrawDone()
{
    GXDrawDone();
    if (m_initialized)
    {
        for (;;)
        {
            void* textureSet = PopUsedTextureSet();
            if (!textureSet)
            {
                break;
            }
            PushFreeTextureSet(textureSet);
        }
    }
}

bool ENgcMovie::PauseSound(bool pause)
{
    bool bLastState = gIsSoundPaused;
    gIsSoundPaused = pause;
    return bLastState;
}

static void THPGXYuv2RgbSetup(_GXRenderModeObj*) {}

static void THPGXYuv2RgbDraw(unsigned char* y_data,
                             unsigned char* u_data,
                             unsigned char* v_data,
                             short x,
                             short y,
                             short textureWidth,
                             short textureHeight,
                             short polygonWidth,
                             short polygonHeight)
{
    GXTexObj tobj0;
    GXTexObj tobj1;
    GXTexObj tobj2;
    GXInitTexObj(&tobj0, y_data, textureWidth, textureHeight, GX_TF_I8, GX_CLAMP, GX_CLAMP, false);
    GXInitTexObjLOD(&tobj0, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, false, false, GX_ANISO_1);
    GXLoadTexObj(&tobj0, GX_TEXMAP0);
    GXInitTexObj(&tobj1, u_data, textureWidth >> 1, textureHeight >> 1, GX_TF_I8, GX_CLAMP, GX_CLAMP, false);
    GXInitTexObjLOD(&tobj1, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, false, false, GX_ANISO_1);
    GXLoadTexObj(&tobj1, GX_TEXMAP1);
    GXInitTexObj(&tobj2, v_data, textureWidth >> 1, textureHeight >> 1, GX_TF_I8, GX_CLAMP, GX_CLAMP, false);
    GXInitTexObjLOD(&tobj2, GX_NEAR, GX_NEAR, 0.0f, 0.0f, 0.0f, false, false, GX_ANISO_1);
    GXLoadTexObj(&tobj2, GX_TEXMAP2);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3s16(x, y, 1);
    GXTexCoord2u16(0, 0);
    GXPosition3s16(x + polygonWidth, y, 0);
    GXTexCoord2u16(1, 0);
    GXPosition3s16(x + polygonWidth, y + polygonHeight, 1);
    GXTexCoord2u16(1, 1);
    GXPosition3s16(x, y + polygonHeight, 1);
    GXTexCoord2u16(0, 1);
}

static void InitAllMessageQueue()
{
    if (!ActivePlayer.onMemory)
    {
        for (int i = 0; i < THPPlayer::kNumReadBuffers; i++)
        {
            PushFreeReadBuffer(&ActivePlayer.readBuffer[i]);
        }
    }
    for (int i = 0; i < THPPlayer::kNumTextureSets; i++)
    {
        PushFreeTextureSet(&ActivePlayer.textureSet[i]);
    }
    if (ActivePlayer.audioExist)
    {
        for (int i = 0; i < THPPlayer::kNumAudioBuffers; i++)
        {
            PushFreeAudioBuffer(&ActivePlayer.audioBuffer[i]);
        }
    }
    OSInitMessageQueue(&PrepareReadyQueue, &PrepareReadyMessage, 1);
}

static bool WaitUntilPrepare()
{
    void* msg;
    OSReceiveMessage(&PrepareReadyQueue, &msg, OS_MESSAGE_BLOCK);
    return msg ? true : false;
}

static void PlayControl(unsigned long retrace)
{
    if (OldVIPostCallback)
    {
        OldVIPostCallback(retrace);
    }
    THPTextureSet* textureSet = kTextureSetUndecided;
    if (ActivePlayer.open && ActivePlayer.state == kMoviePlayerPlaying)
    {
        if (ActivePlayer.dvdError || ActivePlayer.videoError)
        {
            ActivePlayer.internalState = kMoviePlayerError;
            ActivePlayer.state = kMoviePlayerError;
            return;
        }
        ActivePlayer.retraceCount++;
        if (ActivePlayer.retraceCount == 0)
        {
            if (ProperTimingForStart())
            {
                if (ActivePlayer.audioExist)
                {
                    if (ActivePlayer.curVideoNumber - ActivePlayer.curAudioNumber <= 1)
                    {
                        textureSet = (THPTextureSet*)PopDecodedTextureSet(0);
                        ActivePlayer.videoAhead--;
                        ActivePlayer.curVideoNumber++;
                    }
                    else
                    {
                        ActivePlayer.internalState = kMoviePlayerPlaying;
                    }
                }
                else
                {
                    textureSet = (THPTextureSet*)PopDecodedTextureSet(0);
                }
            }
            else
            {
                ActivePlayer.retraceCount = -1;
            }
        }
        else
        {
            if (ActivePlayer.retraceCount == 1)
            {
                ActivePlayer.internalState = kMoviePlayerPlaying;
            }
            if (ProperTimingForGettingNextFrame())
            {
                if (ActivePlayer.audioExist)
                {
                    if (ActivePlayer.curVideoNumber - ActivePlayer.curAudioNumber <= 1)
                    {
                        textureSet = (THPTextureSet*)PopDecodedTextureSet(0);
                        ActivePlayer.videoAhead--;
                        ActivePlayer.curVideoNumber++;
                    }
                }
                else
                {
                    textureSet = (THPTextureSet*)PopDecodedTextureSet(0);
                }
            }
        }
        if (textureSet != NULL && textureSet != kTextureSetUndecided)
        {
            if (ActivePlayer.dispTextureSet)
            {
                PushUsedTextureSet(ActivePlayer.dispTextureSet);
            }
            ActivePlayer.dispTextureSet = textureSet;
        }
        if (!(ActivePlayer.playFlag & kMoviePlayLoop))
        {
            if (ActivePlayer.audioExist)
            {
                int curFrame = ActivePlayer.curAudioNumber + ActivePlayer.initReadFrame;
                if (curFrame == (int)ActivePlayer.header.numFrames && ActivePlayer.playAudioBuffer == NULL)
                {
                    ActivePlayer.internalState = kMoviePlayerEnded;
                    ActivePlayer.state = kMoviePlayerEnded;
                }
            }
            else
            {
                int curFrame;
                if (ActivePlayer.dispTextureSet)
                {
                    curFrame = ActivePlayer.dispTextureSet->frameNumber + ActivePlayer.initReadFrame;
                }
                else
                {
                    curFrame = ActivePlayer.initReadFrame - 1;
                }
                if (curFrame == (int)ActivePlayer.header.numFrames - 1 && textureSet == NULL)
                {
                    ActivePlayer.internalState = kMoviePlayerEnded;
                    ActivePlayer.state = kMoviePlayerEnded;
                }
            }
        }
    }
}

static bool ProperTimingForStart()
{
    if (ActivePlayer.videoInfo.videoType & kTHPVideoStartsOnField0)
    {
        if (VIGetNextField() == kMovieVideoField0)
        {
            return true;
        }
    }
    else if (ActivePlayer.videoInfo.videoType & kTHPVideoStartsOnField1)
    {
        if (VIGetNextField() == kMovieVideoField1)
        {
            return true;
        }
    }
    else
    {
        return true;
    }
    return false;
}

static bool ProperTimingForGettingNextFrame()
{
    if (ActivePlayer.videoInfo.videoType & kTHPVideoStartsOnField0)
    {
        if (VIGetNextField() == kMovieVideoField0)
        {
            return true;
        }
    }
    else if (ActivePlayer.videoInfo.videoType & kTHPVideoStartsOnField1)
    {
        if (VIGetNextField() == kMovieVideoField1)
        {
            return true;
        }
    }
    else
    {
        int frameRate = 100.0f * ActivePlayer.header.frameRate;
        if ((unsigned long)VIGetTvFormat() == VI_TV_FMT_PAL)
        {
            ActivePlayer.curCount = ActivePlayer.retraceCount * frameRate / kPalFieldRate;
        }
        else
        {
            ActivePlayer.curCount = ActivePlayer.retraceCount * frameRate / kNtscFieldRate;
        }
        if (ActivePlayer.prevCount != ActivePlayer.curCount)
        {
            ActivePlayer.prevCount = ActivePlayer.curCount;
            return true;
        }
    }
    return false;
}

static void PushUsedTextureSet(void* msg) { OSSendMessage(&UsedTextureSetQueue, msg, OS_MESSAGE_NOBLOCK); }

static void* PopUsedTextureSet()
{
    void* msg;
    if (OSReceiveMessage(&UsedTextureSetQueue, &msg, OS_MESSAGE_NOBLOCK) == TRUE)
    {
        return msg;
    }
    return NULL;
}

static void THPAudioMixCallback()
{
    bool old;
    if (gIsSoundPaused)
    {
        OldAIDCallback();
        return;
    }
    if (AudioSystem == kMovieAudioAlone)
    {
        SoundBufferIndex ^= 1;
        AIInitDMA(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
        old = OSEnableInterrupts();
        MixAudio(SoundBuffer[SoundBufferIndex], NULL, kSoundBufferSamples);
        DCFlushRange(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
        OSRestoreInterrupts(old);
    }
    else
    {
        if (AudioSystem == kMovieAudioMixDelayed)
        {
            if (LastAudioBuffer)
            {
                CurAudioBuffer = LastAudioBuffer;
            }
            OldAIDCallback();
            LastAudioBuffer = (short*)OSPhysicalToCached(AIGetDMAStartAddr());
        }
        else
        {
            OldAIDCallback();
            CurAudioBuffer = (short*)OSPhysicalToCached(AIGetDMAStartAddr());
        }
        SoundBufferIndex ^= 1;
        AIInitDMA(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
        old = OSEnableInterrupts();
        if (CurAudioBuffer)
        {
            DCInvalidateRange(CurAudioBuffer, sizeof(SoundBuffer[0]));
        }
        MixAudio(SoundBuffer[SoundBufferIndex], CurAudioBuffer, kSoundBufferSamples);
        DCFlushRange(SoundBuffer[SoundBufferIndex], sizeof(SoundBuffer[0]));
        OSRestoreInterrupts(old);
    }
}

static void MixAudio(short* destination, short* source, unsigned int sample)
{
    unsigned int sampleNum;
    unsigned int requestSample;
    int mix;
    short* dst;
    short* thpsrc;
    unsigned short attenuation;

    if (source)
    {
        if (ActivePlayer.open && ActivePlayer.internalState == kMoviePlayerPlaying && ActivePlayer.audioExist)
        {
            requestSample = sample;
            dst = destination;
            short* libsrc = source;
            while (true)
            {
                if (ActivePlayer.playAudioBuffer == NULL)
                {
                    ActivePlayer.playAudioBuffer = (THPAudioBuffer*)PopDecodedAudioBuffer(0);
                    if (ActivePlayer.playAudioBuffer == NULL)
                    {
                        memcpy(dst, libsrc, requestSample * kSampleSize);
                        break;
                    }
                    ActivePlayer.curAudioNumber++;
                }
                // RETAIL BUG: a decoded buffer with no samples is never freed, so the loop spins forever
                // in the audio callback (the movie's sound would hang the game); needs THPAudioDecode to return 0.
                if (ActivePlayer.playAudioBuffer->validSample)
                {
                    if (ActivePlayer.playAudioBuffer->validSample >= requestSample)
                    {
                        sampleNum = requestSample;
                    }
                    else
                    {
                        sampleNum = ActivePlayer.playAudioBuffer->validSample;
                    }
                    thpsrc = ActivePlayer.playAudioBuffer->curPtr;
                    for (unsigned int i = 0; i < sampleNum; i++)
                    {
                        if (ActivePlayer.rampCount)
                        {
                            ActivePlayer.rampCount--;
                            ActivePlayer.curVolume += ActivePlayer.deltaVolume;
                        }
                        else
                        {
                            ActivePlayer.curVolume = ActivePlayer.targetVolume;
                        }
                        attenuation = VolumeTable[(int)ActivePlayer.curVolume];
                        mix = libsrc[0] + ((attenuation * thpsrc[0]) >> kVolumeShift);
                        if (mix < kSampleMin)
                            mix = kSampleMin;
                        if (mix > kSampleMax)
                            mix = kSampleMax;
                        dst[0] = mix;
                        mix = libsrc[1] + ((attenuation * thpsrc[1]) >> kVolumeShift);
                        if (mix < kSampleMin)
                            mix = kSampleMin;
                        if (mix > kSampleMax)
                            mix = kSampleMax;
                        dst[1] = mix;
                        dst += 2;
                        libsrc += 2;
                        thpsrc += 2;
                    }
                    requestSample -= sampleNum;
                    ActivePlayer.playAudioBuffer->validSample -= sampleNum;
                    ActivePlayer.playAudioBuffer->curPtr = thpsrc;
                    if (ActivePlayer.playAudioBuffer->validSample == 0)
                    {
                        PushFreeAudioBuffer(ActivePlayer.playAudioBuffer);
                        ActivePlayer.playAudioBuffer = NULL;
                    }
                    if (requestSample == 0)
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            memcpy(destination, source, sample * kSampleSize);
        }
    }
    else
    {
        if (ActivePlayer.open && ActivePlayer.internalState == kMoviePlayerPlaying && ActivePlayer.audioExist)
        {
            requestSample = sample;
            dst = destination;
            while (true)
            {
                if (ActivePlayer.playAudioBuffer == NULL)
                {
                    ActivePlayer.playAudioBuffer = (THPAudioBuffer*)PopDecodedAudioBuffer(0);
                    if (ActivePlayer.playAudioBuffer == NULL)
                    {
                        memset(dst, 0, requestSample * kSampleSize);
                        break;
                    }
                    ActivePlayer.curAudioNumber++;
                }
                // RETAIL BUG: a decoded buffer with no samples is never freed, so the loop spins forever
                // in the audio callback (the movie's sound would hang the game); needs THPAudioDecode to return 0.
                if (ActivePlayer.playAudioBuffer->validSample)
                {
                    if (ActivePlayer.playAudioBuffer->validSample >= requestSample)
                    {
                        sampleNum = requestSample;
                    }
                    else
                    {
                        sampleNum = ActivePlayer.playAudioBuffer->validSample;
                    }
                    thpsrc = ActivePlayer.playAudioBuffer->curPtr;
                    for (unsigned int i = 0; i < sampleNum; i++)
                    {
                        if (ActivePlayer.rampCount)
                        {
                            ActivePlayer.rampCount--;
                            ActivePlayer.curVolume += ActivePlayer.deltaVolume;
                        }
                        else
                        {
                            ActivePlayer.curVolume = ActivePlayer.targetVolume;
                        }
                        attenuation = VolumeTable[(int)ActivePlayer.curVolume];
                        mix = (attenuation * thpsrc[0]) >> kVolumeShift;
                        if (mix < kSampleMin)
                            mix = kSampleMin;
                        if (mix > kSampleMax)
                            mix = kSampleMax;
                        dst[0] = mix;
                        mix = (attenuation * thpsrc[1]) >> kVolumeShift;
                        if (mix < kSampleMin)
                            mix = kSampleMin;
                        if (mix > kSampleMax)
                            mix = kSampleMax;
                        dst[1] = mix;
                        dst += 2;
                        thpsrc += 2;
                    }
                    requestSample -= sampleNum;
                    ActivePlayer.playAudioBuffer->validSample -= sampleNum;
                    ActivePlayer.playAudioBuffer->curPtr = thpsrc;
                    if (ActivePlayer.playAudioBuffer->validSample == 0)
                    {
                        PushFreeAudioBuffer(ActivePlayer.playAudioBuffer);
                        ActivePlayer.playAudioBuffer = NULL;
                    }
                    if (requestSample == 0)
                    {
                        break;
                    }
                }
            }
        }
        else
        {
            memset(destination, 0, sample * kSampleSize);
        }
    }
}

static bool CreateReadThread(long param)
{
    if (!OSCreateThread(&ReadThread, Reader, NULL, ReadThreadStack + sizeof(ReadThreadStack), sizeof(ReadThreadStack),
                        param, OS_THREAD_DETACHED))
    {
        return false;
    }
    OSInitMessageQueue(&FreeReadBufferQueue, FreeReadBufferMessage, THPPlayer::kNumReadBuffers);
    OSInitMessageQueue(&ReadedBufferQueue, ReadedBufferMessage, THPPlayer::kNumReadBuffers);
    OSInitMessageQueue(&ReadedBufferQueue2, ReadedBufferMessage2, THPPlayer::kNumReadBuffers);
    ReadThreadCreated = 1;
    return true;
}

static void ReadThreadStart()
{
    if (ReadThreadCreated)
    {
        OSResumeThread(&ReadThread);
    }
}

static void ReadThreadCancel()
{
    if (ReadThreadCreated)
    {
        OSCancelThread(&ReadThread);
        ReadThreadCreated = 0;
    }
}

static inline void* PopReadedBuffer()
{
    void* msg;
    OSReceiveMessage(&ReadedBufferQueue, &msg, OS_MESSAGE_BLOCK);
    return msg;
}

static inline void* PopReadedBuffer2()
{
    void* msg;
    OSReceiveMessage(&ReadedBufferQueue2, &msg, OS_MESSAGE_BLOCK);
    return msg;
}

static inline bool IsLastFrame(int frame)
{
    int index = (frame + ActivePlayer.initReadFrame) % ActivePlayer.header.numFrames;
    return index == (int)(ActivePlayer.header.numFrames - 1);
}

static void* Reader(void*)
{
    THPReadBuffer* readBuffer;
    int offset;
    int size;

    int readFrame = 0;
    offset = ActivePlayer.initOffset;
    size = ActivePlayer.initReadSize;
    while (true)
    {
        readBuffer = (THPReadBuffer*)PopFreeReadBuffer();
        int result = DVDReadPrio(&ActivePlayer.fileInfo, readBuffer->ptr, size, offset, kMovieReadPriority);
        if (result != size)
        {
            if (result == kMovieReadFatal)
            {
                ActivePlayer.dvdError = kMovieReadFatal;
            }
            if (readFrame == 0)
            {
                OSSendMessage(&PrepareReadyQueue, kPrepareFailed, OS_MESSAGE_BLOCK);
            }
            OSSuspendThread(&ReadThread);
        }
        readBuffer->frameNumber = readFrame;
        PushReadedBuffer(readBuffer);
        offset += size;
        size = ((const int*)readBuffer->ptr)[0];
        if (IsLastFrame(readFrame))
        {
            if (ActivePlayer.playFlag & kMoviePlayLoop)
            {
                offset = ActivePlayer.header.movieDataOffsets;
            }
            else
            {
                OSSuspendThread(&ReadThread);
            }
        }
        readFrame++;
    }
    return NULL;
}

static void PushReadedBuffer(void* msg) { OSSendMessage(&ReadedBufferQueue, msg, OS_MESSAGE_BLOCK); }

static void* PopFreeReadBuffer()
{
    void* msg;
    OSReceiveMessage(&FreeReadBufferQueue, &msg, OS_MESSAGE_BLOCK);
    return msg;
}

static void PushFreeReadBuffer(void* msg) { OSSendMessage(&FreeReadBufferQueue, msg, OS_MESSAGE_BLOCK); }

static bool CreateAudioDecodeThread(long param, unsigned char* ptr)
{
    if (ptr)
    {
        if (!OSCreateThread(&AudioDecodeThread, AudioDecoderForOnMemory, ptr,
                            AudioDecodeThreadStack + sizeof(AudioDecodeThreadStack), sizeof(AudioDecodeThreadStack),
                            param, OS_THREAD_DETACHED))
        {
            return false;
        }
    }
    else
    {
        if (!OSCreateThread(&AudioDecodeThread, AudioDecoder, NULL,
                            AudioDecodeThreadStack + sizeof(AudioDecodeThreadStack), sizeof(AudioDecodeThreadStack),
                            param, OS_THREAD_DETACHED))
        {
            return false;
        }
    }
    OSInitMessageQueue(&FreeAudioBufferQueue, FreeAudioBufferMessage, THPPlayer::kNumAudioBuffers);
    OSInitMessageQueue(&DecodedAudioBufferQueue, DecodedAudioBufferMessage, THPPlayer::kNumAudioBuffers);
    AudioDecodeThreadCreated = 1;
    return true;
}

static void AudioDecodeThreadStart()
{
    if (AudioDecodeThreadCreated)
    {
        OSResumeThread(&AudioDecodeThread);
    }
}

static void AudioDecodeThreadCancel()
{
    if (AudioDecodeThreadCreated)
    {
        OSCancelThread(&AudioDecodeThread);
        AudioDecodeThreadCreated = 0;
    }
}

static void* AudioDecoder(void*)
{
    while (true)
    {
        THPReadBuffer* readBuffer = (THPReadBuffer*)PopReadedBuffer();
        AudioDecode(readBuffer);
        OSSendMessage(&ReadedBufferQueue2, readBuffer, OS_MESSAGE_BLOCK);
    }
    return NULL;
}

static void* AudioDecoderForOnMemory(void* ptr)
{
    THPReadBuffer readBuffer;
    int tmp;
    int size;

    int readFrame = 0;
    size = ActivePlayer.initReadSize;
    readBuffer.ptr = (unsigned char*)ptr;
    while (true)
    {
        readBuffer.frameNumber = readFrame;
        AudioDecode(&readBuffer);
        if (IsLastFrame(readFrame))
        {
            if (ActivePlayer.playFlag & kMoviePlayLoop)
            {
                size = ((const int*)readBuffer.ptr)[0];
                readBuffer.ptr = ActivePlayer.movieData;
            }
            else
            {
                OSSuspendThread(&AudioDecodeThread);
            }
        }
        else
        {
            tmp = ((const int*)readBuffer.ptr)[0];
            readBuffer.ptr += size;
            size = tmp;
        }
        readFrame++;
    }
    return NULL;
}

static void AudioDecode(THPReadBuffer* readBuffer)
{
    THPAudioBuffer* audioBuffer;
    unsigned int sample;
    unsigned int* compSizePtr;

    unsigned char* ptr = readBuffer->ptr + ActivePlayer.compInfo.numComponents * sizeof(*compSizePtr);
    compSizePtr = (unsigned int*)(readBuffer->ptr + kTHPFrameHeaderSize);
    ptr += kTHPFrameHeaderSize;
    audioBuffer = (THPAudioBuffer*)PopFreeAudioBuffer();
    for (unsigned int i = 0; i < ActivePlayer.compInfo.numComponents; i++)
    {
        switch (ActivePlayer.compInfo.frameComp[i])
        {
            case kTHPComponentAudio:
                sample = THPAudioDecode((unsigned char*)audioBuffer->buffer,
                                        ptr + *compSizePtr * ActivePlayer.curAudioTrack, 0);
                audioBuffer->validSample = sample;
                audioBuffer->curPtr = audioBuffer->buffer;
                PushDecodedAudioBuffer(audioBuffer);
                return;
        }
        ptr += *compSizePtr;
        compSizePtr++;
    }
}

static void* PopFreeAudioBuffer()
{
    void* msg;
    OSReceiveMessage(&FreeAudioBufferQueue, &msg, OS_MESSAGE_BLOCK);
    return msg;
}

static void PushFreeAudioBuffer(void* msg) { OSSendMessage(&FreeAudioBufferQueue, msg, OS_MESSAGE_NOBLOCK); }

static void* PopDecodedAudioBuffer(int flag)
{
    void* msg;
    if (OSReceiveMessage(&DecodedAudioBufferQueue, &msg, flag) == TRUE)
    {
        return msg;
    }
    return NULL;
}

static void PushDecodedAudioBuffer(void* msg) { OSSendMessage(&DecodedAudioBufferQueue, msg, OS_MESSAGE_BLOCK); }

static bool CreateVideoDecodeThread(long param, unsigned char* ptr)
{
    if (ptr)
    {
        if (!OSCreateThread(&VideoDecodeThread, VideoDecoderForOnMemory, ptr,
                            VideoDecodeThreadStack + sizeof(VideoDecodeThreadStack), sizeof(VideoDecodeThreadStack),
                            param, OS_THREAD_DETACHED))
        {
            return false;
        }
    }
    else
    {
        if (!OSCreateThread(&VideoDecodeThread, VideoDecoder, NULL,
                            VideoDecodeThreadStack + sizeof(VideoDecodeThreadStack), sizeof(VideoDecodeThreadStack),
                            param, OS_THREAD_DETACHED))
        {
            return false;
        }
    }
    OSInitMessageQueue(&FreeTextureSetQueue, FreeTextureSetMessage, THPPlayer::kNumTextureSets);
    OSInitMessageQueue(&DecodedTextureSetQueue, DecodedTextureSetMessage, THPPlayer::kNumTextureSets);
    VideoDecodeThreadCreated = 1;
    First = 1;
    return true;
}

static void VideoDecodeThreadStart()
{
    if (VideoDecodeThreadCreated)
    {
        OSResumeThread(&VideoDecodeThread);
    }
}

static void VideoDecodeThreadCancel()
{
    if (VideoDecodeThreadCreated)
    {
        OSCancelThread(&VideoDecodeThread);
        VideoDecodeThreadCreated = 0;
    }
}

static void* VideoDecoder(void*)
{
    THPReadBuffer* readBuffer;
    while (true)
    {
        if (ActivePlayer.audioExist)
        {
            while (ActivePlayer.videoAhead < 0)
            {
                readBuffer = (THPReadBuffer*)PopReadedBuffer2();
                if (IsLastFrame(readBuffer->frameNumber))
                {
                    if (!(ActivePlayer.playFlag & kMoviePlayLoop))
                    {
                        VideoDecode(readBuffer);
                    }
                }
                OSSendMessage(&FreeReadBufferQueue, readBuffer, OS_MESSAGE_BLOCK);
                bool old = OSDisableInterrupts();
                ActivePlayer.videoAhead++;
                OSRestoreInterrupts(old);
            }
        }
        if (ActivePlayer.audioExist)
        {
            readBuffer = (THPReadBuffer*)PopReadedBuffer2();
        }
        else
        {
            readBuffer = (THPReadBuffer*)PopReadedBuffer();
        }
        VideoDecode(readBuffer);
        OSSendMessage(&FreeReadBufferQueue, readBuffer, OS_MESSAGE_BLOCK);
    }
    return NULL;
}

static void* VideoDecoderForOnMemory(void* ptr)
{
    THPReadBuffer readBuffer;
    int tmp;
    int size;

    int readFrame = 0;
    size = ActivePlayer.initReadSize;
    readBuffer.ptr = (unsigned char*)ptr;
    while (true)
    {
        if (ActivePlayer.audioExist)
        {
            while (ActivePlayer.videoAhead < 0)
            {
                bool old = OSDisableInterrupts();
                ActivePlayer.videoAhead++;
                OSRestoreInterrupts(old);
                if (IsLastFrame(readFrame))
                {
                    if (ActivePlayer.playFlag & kMoviePlayLoop)
                    {
                        size = ((const int*)readBuffer.ptr)[0];
                        readBuffer.ptr = ActivePlayer.movieData;
                    }
                    else
                    {
                        goto decode;
                    }
                }
                else
                {
                    tmp = ((const int*)readBuffer.ptr)[0];
                    readBuffer.ptr += size;
                    size = tmp;
                }
                readFrame++;
            }
        }
    decode:
        readBuffer.frameNumber = readFrame;
        VideoDecode(&readBuffer);
        if (IsLastFrame(readFrame))
        {
            if (ActivePlayer.playFlag & kMoviePlayLoop)
            {
                size = ((const int*)readBuffer.ptr)[0];
                readBuffer.ptr = ActivePlayer.movieData;
            }
            else
            {
                OSSuspendThread(&VideoDecodeThread);
            }
        }
        else
        {
            tmp = ((const int*)readBuffer.ptr)[0];
            readBuffer.ptr += size;
            size = tmp;
        }
        readFrame++;
    }
    return NULL;
}

static void VideoDecode(THPReadBuffer* readBuffer)
{
    THPTextureSet* textureSet;
    unsigned int i;
    unsigned int* compSizePtr;

    unsigned char* ptr = readBuffer->ptr + ActivePlayer.compInfo.numComponents * sizeof(*compSizePtr);
    compSizePtr = (unsigned int*)(readBuffer->ptr + kTHPFrameHeaderSize);
    ptr += kTHPFrameHeaderSize;
    textureSet = (THPTextureSet*)PopFreeTextureSet();
    for (i = 0; i < ActivePlayer.compInfo.numComponents; i++)
    {
        switch (ActivePlayer.compInfo.frameComp[i])
        {
            case kTHPComponentVideo:
                ActivePlayer.videoError = THPVideoDecode(ptr, textureSet->ytexture, textureSet->utexture,
                                                         textureSet->vtexture, ActivePlayer.thpWork);
                if (ActivePlayer.videoError)
                {
                    if (First)
                    {
                        OSSendMessage(&PrepareReadyQueue, kPrepareFailed, OS_MESSAGE_BLOCK);
                        First = 0;
                    }
                    OSSuspendThread(&VideoDecodeThread);
                }
                textureSet->frameNumber = readBuffer->frameNumber;
                PushDecodedTextureSet(textureSet);
                bool old = OSDisableInterrupts();
                ActivePlayer.videoAhead++;
                OSRestoreInterrupts(old);
                break;
        }
        ptr += *compSizePtr;
        compSizePtr++;
    }
    if (First)
    {
        OSSendMessage(&PrepareReadyQueue, kPrepareReady, OS_MESSAGE_BLOCK);
        First = 0;
    }
}

static void* PopFreeTextureSet()
{
    void* msg;
    OSReceiveMessage(&FreeTextureSetQueue, &msg, OS_MESSAGE_BLOCK);
    return msg;
}

static void PushFreeTextureSet(void* msg) { OSSendMessage(&FreeTextureSetQueue, msg, OS_MESSAGE_NOBLOCK); }

static void* PopDecodedTextureSet(int flag)
{
    void* msg;
    if (OSReceiveMessage(&DecodedTextureSetQueue, &msg, flag) == TRUE)
    {
        return msg;
    }
    return NULL;
}

static void PushDecodedTextureSet(void* msg) { OSSendMessage(&DecodedTextureSetQueue, msg, OS_MESSAGE_BLOCK); }
