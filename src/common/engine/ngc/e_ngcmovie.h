#ifndef COMMON_ENGINE_NGC_E_NGCMOVIE_H
#define COMMON_ENGINE_NGC_E_NGCMOVIE_H

#include <revolution/GX/GXFrameBuf.h>
#include "common/base/core/e_allocgroup.h"
#include "common/engine/graphics/e_movie.h"

class EAllocGroup;
class EFile;
struct THPAudioInfo;
struct THPReadBuffer;
struct THPVideoInfo;

struct THPAudioInfo
{
    unsigned long sndChannels;
    unsigned long sndFrequency;
    unsigned long sndNumSamples;
    unsigned long sndNumTracks;
};

struct THPVideoInfo
{
    unsigned long xSize;
    unsigned long ySize;
    unsigned long videoType;
};

class ENgcMovie : public EMovie
{
public:
    virtual bool Load(EFile*, unsigned int start, unsigned int, unsigned int);
    virtual void Start(int x, int y);
    virtual void Stop();
    virtual void Reset();
    virtual bool IsFinished();
    virtual ~ENgcMovie();
    ENgcMovie();
    bool GetNextFrame();
    bool PlayerInit(int audioSystem);
    void PlayerQuit();
    bool PlayerOpen(unsigned int start, bool onMemory);
    bool PlayerClose();
    bool PlayerCreateBuffers(EAllocGroup& allocGroup);
    bool PlayerPrepare(int frameNum, int playFlag, int audioTrack);
    bool PlayerPlay();
    void PlayerStop();
    bool PlayerPause();
    int PlayerDrawCurrentFrame(_GXRenderModeObj* rmode,
                               unsigned int x,
                               unsigned int y,
                               unsigned int polygonW,
                               unsigned int polygonH);
    bool PlayerGetVideoInfo(THPVideoInfo* info);
    bool PlayerGetAudioInfo(THPAudioInfo* info);
    int PlayerGetState();
    void PlayerDrawDone();
    static bool PauseSound(bool pause);

private:
    unsigned int m_audioTrack;
    int m_frame;
    unsigned int m_start;
    int m_x;
    int m_y;
    bool m_initialized;
    _GXRenderModeObj* m_rmode;
    THPVideoInfo m_videoInfo;
    THPAudioInfo m_audioInfo;
    EAllocGroup m_allocGroup;
};

#endif
