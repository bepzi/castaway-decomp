#ifndef COMMON_ENGINE_NGC_E_THP_H
#define COMMON_ENGINE_NGC_E_THP_H

#include <revolution/DVD.h>
#include "common/engine/ngc/e_ngcmovie.h"

struct THPHeader
{
    char magic[4];
    unsigned long version;
    unsigned long bufSize;
    unsigned long audioMaxSamples;
    float frameRate;
    unsigned long numFrames;
    unsigned long firstFrameSize;
    unsigned long movieDataSize;
    unsigned long compInfoDataOffsets;
    unsigned long offsetDataOffsets;
    unsigned long movieDataOffsets;
    unsigned long finalFrameDataOffsets;
};

struct THPFrameCompInfo
{
    unsigned long numComponents;
    unsigned char frameComp[16];
};

struct THPReadBuffer
{
    unsigned char* ptr;
    int frameNumber;
    bool isValid;
};

struct THPTextureSet
{
    unsigned char* ytexture;
    unsigned char* utexture;
    unsigned char* vtexture;
    int frameNumber;
};

struct THPAudioBuffer
{
    signed short* buffer;
    signed short* curPtr;
    volatile unsigned int validSample;
};

enum MoviePlayFlag
{
    kMoviePlayLoop = 1 << 0,
};

enum MoviePlayerState
{
    kMoviePlayerStopped,
    kMoviePlayerPrepared,
    kMoviePlayerPlaying,
    kMoviePlayerEnded,
    kMoviePlayerPaused,
    kMoviePlayerError,
};

enum THPFrameComponent
{
    kTHPComponentVideo,
    kTHPComponentAudio,
};

enum MovieVideoField
{
    kMovieVideoField0,
    kMovieVideoField1,
};

enum MovieAudioSystem
{
    kMovieAudioAlone,
    kMovieAudioMixDelayed,
};

enum THPVideoTypeFlag
{
    kTHPVideoStartsOnField0 = 1 << 0,
    kTHPVideoStartsOnField1 = 1 << 1,
};

struct THPPlayer
{
    static const int kNumReadBuffers = 10;
    static const int kNumTextureSets = 3;
    static const int kNumAudioBuffers = 3;

    DVDFileInfo fileInfo;
    THPHeader header;
    THPFrameCompInfo compInfo;
    THPVideoInfo videoInfo;
    THPAudioInfo audioInfo;
    void* thpWork;
    bool open;
    unsigned char state;
    unsigned char internalState;
    unsigned char playFlag;
    bool audioExist;
    int dvdError;
    int videoError;
    bool onMemory;
    unsigned char* movieData;
    int initOffset;
    int initReadSize;
    int initReadFrame;
    long long retraceCount;
    int prevCount;
    int curCount;
    int videoAhead;
    float curVolume;
    float targetVolume;
    float deltaVolume;
    int rampCount;
    int curAudioTrack;
    int curVideoNumber;
    int curAudioNumber;
    THPTextureSet* dispTextureSet;
    THPAudioBuffer* playAudioBuffer;
    THPReadBuffer readBuffer[kNumReadBuffers];
    THPTextureSet textureSet[kNumTextureSets];
    THPAudioBuffer audioBuffer[kNumAudioBuffers];
};

#endif
