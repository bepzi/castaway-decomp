#ifndef COMMON_ENGINE_NGC_E_NGCSAMPLESTREAM_H
#define COMMON_ENGINE_NGC_E_NGCSAMPLESTREAM_H

#include "common/engine/ngc/e_ngcscheduler.h"

class ERSampledata;
struct _AXVPB;
struct sDSPADPCM;

class ENgcSFXStreamer
{
public:
    ENgcSFXStreamer();
    void Update();
    bool IsPlaying(unsigned int voice_handle);
    unsigned int Allocate(ERSampledata* sample, unsigned char vol);
    void Play(unsigned int voice_handle, ERSampledata* sample);
    void Pause(unsigned int voice_handle);
    void Free(unsigned int voice_handle);
    void SetPitchBend(unsigned int voice_handle, float pitch_multiplier);
    void SetVolume(unsigned int voice_handle, float volume);
    void SetPan(unsigned int voice_handle, float pan);
};

#endif
