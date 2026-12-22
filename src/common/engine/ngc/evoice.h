#ifndef COMMON_ENGINE_NGC_EVOICE_H
#define COMMON_ENGINE_NGC_EVOICE_H

class ERSampledata;

struct EVoice
{
    static const unsigned int kNoVoice = 0xFFFFFFFF;

    EVoice()
    {
        voiceHandle = kNoVoice;
        bInUse = false;
        pitch = 1.0f;
        volumeR = 1.0f;
        volumeL = 1.0f;
        bIsPlaying = false;
        bIsSilent = false;
    }

    bool bInUse;
    ERSampledata* pSampleRes;
    unsigned int voiceHandle;
    float volumeL;
    float volumeR;
    float pitch;
    bool bIsPlaying;
    bool bIsSilent;
};

#endif
