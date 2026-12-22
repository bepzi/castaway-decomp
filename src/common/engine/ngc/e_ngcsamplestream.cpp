#include <revolution/MIX.h>
#include "common/engine/ngc/e_ngcsamplestream.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "common/engine/ngc/evoice.h"
#include "common/engine/ngc/e_ngcscheduler.h"
#include "common/engine/ngc/e_ngcraudiosample.h"
#include "common/engine/ngc/sdspadpcm.h"
#include <string.h>
#include <math.h>

struct Voice
{
    _AXVPB* voice;
    sDSPADPCM* current_sample;
    unsigned int aram_start;
    unsigned int length;
    unsigned char vol;
    unsigned char pan;
    Voice* parent;
    Voice* child;
    Voice* queuenext;

    union
    {
        struct
        {
            unsigned char play_under_way : 1;
            unsigned char paused : 1;
            unsigned char looped : 1;
            volatile unsigned char on_queue : 1;
        };
        unsigned char flags;
    };
};

static const unsigned int kNumVoices = 62;
static const int kPanLeft = 0;
static const int kPanCentre = 64;
static const int kPanRight = 127;
static const int kMaxVoiceVolume = 127;
static const unsigned int kVoiceStateStopped = 8;
static sDSPADPCM* const kSampleReserved = (sDSPADPCM*)1;

static Voice ENgcSFXStreamer_voices[kNumVoices];
static unsigned char ENgcSFXStreamer_old_irq_state;
static unsigned int ENgcSFXStreamer_irq_counter;

static void ENgcSFXStreamer_ax_drop_voice_callback(void* p);
static int ENgcSFXStreamer_GetDB(unsigned char vol);

ENgcSFXStreamer::ENgcSFXStreamer()
{
    for (unsigned int i = 0; i < kNumVoices; i++)
    {
        ENgcSFXStreamer_voices[i].current_sample = NULL;
        ENgcSFXStreamer_voices[i].voice = AXAcquireVoice(15, ENgcSFXStreamer_ax_drop_voice_callback, 0);
        MIXInitChannel(ENgcSFXStreamer_voices[i].voice, 0, 0, kMixSilence, kMixSilence, 0, kPanCentre, 127, 0);
        MIXMute(ENgcSFXStreamer_voices[i].voice);
        ENgcSFXStreamer_voices[i].parent = NULL;
        ENgcSFXStreamer_voices[i].child = NULL;
    }
    ENgcSFXStreamer_irq_counter = 0;
}

static void ENgcSFXStreamer_enable_IRQ();
static void ENgcSFXStreamer_disable_IRQ();

void ENgcSFXStreamer::Update()
{
    ENgcSFXStreamer_disable_IRQ();
    for (unsigned int i = 0; i < kNumVoices; i++)
    {
        Voice& v = ENgcSFXStreamer_voices[i];
        if (!v.current_sample || !v.voice || v.looped || !v.play_under_way || v.paused)
        {
            continue;
        }

        unsigned int currentPosition = *(unsigned int*)&v.voice->pb.addr.currentAddressHi;
        unsigned int loopPosition = *(unsigned int*)&v.voice->pb.addr.loopAddressHi;
        if (currentPosition >= loopPosition &&
            currentPosition < loopPosition + ENgcAudioSampleManager::kZeroBufferSize * 2)
        {
            AXSetVoiceState(v.voice, kVoiceStateStopped);
            v.play_under_way = 0;
            MIXMute(v.voice);
        }
    }
    ENgcSFXStreamer_enable_IRQ();
}

bool ENgcSFXStreamer::IsPlaying(unsigned int voice_handle)
{
    ENgcSFXStreamer_disable_IRQ();
    bool playing = ENgcSFXStreamer_voices[voice_handle].play_under_way != 0;
    ENgcSFXStreamer_enable_IRQ();
    return playing;
}

static unsigned int ENgcSFXStreamer_GetVoiceHandle();

unsigned int ENgcSFXStreamer::Allocate(ERSampledata* sample, unsigned char vol)
{
    ENgcSFXStreamer_disable_IRQ();
    unsigned int ret = ENgcSFXStreamer_GetVoiceHandle();
    if (ret != EVoice::kNoVoice)
    {
        ENgcSFXStreamer_voices[ret].current_sample = kSampleReserved;
        if (sample->m_pHeader2)
        {
            unsigned int ret2 = ENgcSFXStreamer_GetVoiceHandle();
            if (ret2 != EVoice::kNoVoice)
            {
                ENgcSFXStreamer_voices[ret].current_sample = sample->m_pHeader;
                ENgcSFXStreamer_voices[ret].parent = NULL;
                ENgcSFXStreamer_voices[ret].child = &ENgcSFXStreamer_voices[ret2];
                ENgcSFXStreamer_voices[ret].vol = vol;
                ENgcSFXStreamer_voices[ret].pan = kPanLeft;
                ENgcSFXStreamer_voices[ret].looped = sample->bLooping;
                ENgcSFXStreamer_voices[ret].aram_start = sample->aram_location;
                ENgcSFXStreamer_voices[ret].length = ENgcSFXStreamer_voices[ret].current_sample->num_adpcm_nibbles;

                ENgcSFXStreamer_voices[ret2].current_sample = sample->m_pHeader2;
                ENgcSFXStreamer_voices[ret2].parent = &ENgcSFXStreamer_voices[ret];
                ENgcSFXStreamer_voices[ret2].child = NULL;
                ENgcSFXStreamer_voices[ret2].vol = vol;
                ENgcSFXStreamer_voices[ret2].pan = kPanRight;
                ENgcSFXStreamer_voices[ret2].looped = sample->bLooping;
                ENgcSFXStreamer_voices[ret2].aram_start = sample->aram_location2;
                ENgcSFXStreamer_voices[ret2].length = ENgcSFXStreamer_voices[ret2].current_sample->num_adpcm_nibbles;
            }
            else
            {
                ENgcSFXStreamer_voices[ret].current_sample = NULL;
                ret = EVoice::kNoVoice;
            }
        }
        else
        {
            ENgcSFXStreamer_voices[ret].current_sample = sample->m_pHeader;
            ENgcSFXStreamer_voices[ret].parent = NULL;
            ENgcSFXStreamer_voices[ret].child = NULL;
            ENgcSFXStreamer_voices[ret].vol = vol;
            ENgcSFXStreamer_voices[ret].pan = kPanCentre;
            ENgcSFXStreamer_voices[ret].looped = sample->bLooping;
            ENgcSFXStreamer_voices[ret].aram_start = sample->aram_location;
            ENgcSFXStreamer_voices[ret].length = ENgcSFXStreamer_voices[ret].current_sample->num_adpcm_nibbles;
        }
    }

    ENgcSFXStreamer_enable_IRQ();
    return ret;
}

void ENgcSFXStreamer::Play(unsigned int voice_handle, ERSampledata* sample)
{
    if (voice_handle == EVoice::kNoVoice)
    {
        return;
    }

    ENgcSFXStreamer_disable_IRQ();
    Voice* voice = &ENgcSFXStreamer_voices[voice_handle];
    voice->looped = sample->bLooping;

    if (voice->voice && voice->play_under_way)
    {
        AXSetVoiceState(voice->voice, AX_PB_STATE_RUN);
        voice->paused = 0;
        if (voice->child)
        {
            AXSetVoiceState(voice->child->voice, AX_PB_STATE_RUN);
            voice->child->paused = 0;
        }
        if (voice->parent)
        {
            AXSetVoiceState(voice->parent->voice, AX_PB_STATE_RUN);
            voice->parent->paused = 0;
        }
    }
    else
    {
        Voice* voice2 = voice->child;
        if (voice->voice)
        {
            MIXSetFader(voice->voice, ENgcSFXStreamer_GetDB(voice->vol));
            MIXSetPan(voice->voice, voice->pan);

            AXPBADPCM adpcm;
            AXPBADDR addr;
            unsigned int loop;
            AXPBSRC src;

            memcpy(&adpcm, voice->current_sample->coef, sizeof(adpcm.a));
            adpcm.gain = voice->current_sample->gain;
            adpcm.pred_scale = voice->current_sample->ps;
            adpcm.yn1 = voice->current_sample->yn1;
            adpcm.yn2 = voice->current_sample->yn2;

            addr.format = 0;
            unsigned int start = voice->aram_start * 2 + 2;
            unsigned int end = voice->aram_start * 2 + voice->length - 1;
            if (voice->looped)
            {
                addr.loopFlag = 1;
                loop = start;
            }
            else
            {
                loop = ENgcAudioSampleManager::m_pZeroBuffer * 2 + 2;
                addr.loopFlag = 0;
            }

            addr.loopAddressHi = loop >> 16;
            addr.loopAddressLo = loop;
            addr.endAddressHi = end >> 16;
            addr.endAddressLo = end;
            addr.currentAddressHi = start >> 16;
            addr.currentAddressLo = start;

            unsigned int srcBits = 65536.0f * (voice->current_sample->sample_rate / 32000.0f);
            src.ratioHi = srcBits >> 16;
            src.ratioLo = srcBits;
            src.currentAddressFrac = 0;
            src.last_samples[0] = 0;
            src.last_samples[1] = 0;
            src.last_samples[2] = 0;
            src.last_samples[3] = 0;

            AXSetVoiceType(voice->voice, AX_PB_TYPE_NORMAL);
            AXSetVoiceAddr(voice->voice, &addr);
            AXSetVoiceAdpcm(voice->voice, &adpcm);
            AXSetVoiceSrcType(voice->voice, AX_SRC_TYPE_LINEAR);
            AXSetVoiceSrc(voice->voice, &src);

            if (voice2)
            {
                MIXSetFader(voice2->voice, ENgcSFXStreamer_GetDB(voice2->vol));
                MIXSetPan(voice2->voice, voice2->pan);

                AXPBADPCM adpcm;
                AXPBADDR addr;
                unsigned int start;
                unsigned int end;
                unsigned int loop;
                AXPBSRC src;

                memcpy(&adpcm, voice2->current_sample->coef, sizeof(adpcm.a));
                adpcm.gain = voice2->current_sample->gain;
                adpcm.pred_scale = voice2->current_sample->ps;
                adpcm.yn1 = voice2->current_sample->yn1;
                adpcm.yn2 = voice2->current_sample->yn2;

                addr.format = 0;
                start = voice2->aram_start * 2 + 2;
                end = voice2->aram_start * 2 + voice2->length - 1;
                if (voice2->looped)
                {
                    addr.loopFlag = 1;
                    loop = start;
                }
                else
                {
                    loop = ENgcAudioSampleManager::m_pZeroBuffer * 2 + 2;
                    addr.loopFlag = 0;
                }

                addr.loopAddressHi = loop >> 16;
                addr.loopAddressLo = loop;
                addr.endAddressHi = end >> 16;
                addr.endAddressLo = end;
                addr.currentAddressHi = start >> 16;
                addr.currentAddressLo = start;

                unsigned int srcBits = 65536.0f * (voice2->current_sample->sample_rate / 32000.0f);
                src.ratioHi = srcBits >> 16;
                src.ratioLo = srcBits;
                src.currentAddressFrac = 0;
                src.last_samples[0] = 0;
                src.last_samples[1] = 0;
                src.last_samples[2] = 0;
                src.last_samples[3] = 0;

                AXSetVoiceType(voice2->voice, AX_PB_TYPE_NORMAL);
                AXSetVoiceAddr(voice2->voice, &addr);
                AXSetVoiceAdpcm(voice2->voice, &adpcm);
                AXSetVoiceSrcType(voice2->voice, AX_SRC_TYPE_LINEAR);
                AXSetVoiceSrc(voice2->voice, &src);
                AXSetVoiceState(voice2->voice, AX_PB_STATE_RUN);
                MIXUnMute(voice2->voice);
                voice2->play_under_way = 1;
                voice2->paused = 0;
            }

            AXSetVoiceState(voice->voice, AX_PB_STATE_RUN);
            MIXUnMute(voice->voice);
            voice->paused = 0;
        }

        voice->play_under_way = 1;
    }

    ENgcSFXStreamer_enable_IRQ();
}

void ENgcSFXStreamer::Pause(unsigned int voice_handle)
{
    if (voice_handle == EVoice::kNoVoice)
    {
        return;
    }

    ENgcSFXStreamer_disable_IRQ();
    Voice* voice = &ENgcSFXStreamer_voices[voice_handle];
    if (voice->voice && voice->play_under_way)
    {
        AXSetVoiceState(voice->voice, kVoiceStateStopped);
        voice->paused = 1;
        if (voice->child)
        {
            AXSetVoiceState(voice->child->voice, kVoiceStateStopped);
            voice->child->paused = 1;
        }
        if (voice->parent)
        {
            AXSetVoiceState(voice->parent->voice, kVoiceStateStopped);
            voice->parent->paused = 1;
        }
    }
    else
    {
        voice->paused = 1;
        if (voice->child)
        {
            voice->child->paused = 1;
        }
        if (voice->parent)
        {
            voice->parent->paused = 1;
        }
    }

    ENgcSFXStreamer_enable_IRQ();
}

void ENgcSFXStreamer::Free(unsigned int voice_handle)
{
    if (voice_handle == EVoice::kNoVoice)
    {
        return;
    }

    ENgcSFXStreamer_disable_IRQ();
    Voice* voice = &ENgcSFXStreamer_voices[voice_handle];
    if (voice->voice && voice->current_sample)
    {
        AXSetVoiceState(voice->voice, kVoiceStateStopped);
        MIXMute(voice->voice);
        voice->play_under_way = 0;
        voice->current_sample = NULL;
        if (voice->child && voice->child->current_sample)
        {
            AXSetVoiceState(voice->child->voice, kVoiceStateStopped);
            MIXMute(voice->child->voice);
            voice->child->play_under_way = 0;
            voice->child->current_sample = NULL;
        }
        if (voice->parent && voice->parent->current_sample)
        {
            AXSetVoiceState(voice->parent->voice, kVoiceStateStopped);
            MIXMute(voice->parent->voice);
            voice->parent->play_under_way = 0;
            voice->parent->current_sample = NULL;
        }
    }

    ENgcSFXStreamer_enable_IRQ();
}

void ENgcSFXStreamer::SetPitchBend(unsigned int voice_handle, float pitch_multiplier)
{
    if (voice_handle == EVoice::kNoVoice || !ENgcSFXStreamer_voices[voice_handle].voice)
    {
        return;
    }

    ENgcSFXStreamer_disable_IRQ();
    AXSetVoiceSrcRatio(
        ENgcSFXStreamer_voices[voice_handle].voice,
        pitch_multiplier * ENgcSFXStreamer_voices[voice_handle].current_sample->sample_rate / kDspSampleRate);
    ENgcSFXStreamer_enable_IRQ();
}

void ENgcSFXStreamer::SetVolume(unsigned int voice_handle, float volume)
{
    if (voice_handle == EVoice::kNoVoice)
    {
        return;
    }

    ENgcSFXStreamer_disable_IRQ();
    Voice* voice = &ENgcSFXStreamer_voices[voice_handle];
    voice->vol = kMaxVoiceVolume * volume;
    if (voice->voice)
    {
        MIXSetFader(voice->voice, ENgcSFXStreamer_GetDB(voice->vol));
    }
    ENgcSFXStreamer_enable_IRQ();
}

void ENgcSFXStreamer::SetPan(unsigned int voice_handle, float pan)
{
    if (voice_handle == EVoice::kNoVoice)
    {
        return;
    }

    ENgcSFXStreamer_disable_IRQ();
    Voice* voice = &ENgcSFXStreamer_voices[voice_handle];
    voice->pan = kPanCentre + (kPanRight - kPanCentre) * pan;
    if (voice->voice)
    {
        MIXSetPan(voice->voice, voice->pan);
    }
    ENgcSFXStreamer_enable_IRQ();
}

static int ENgcSFXStreamer_GetDB(unsigned char vol)
{
    float diff = (kMaxVoiceVolume - vol) / (float)kMaxVoiceVolume;
    float logval = 1.0f - diff;
    if (logval < 0.1f)
    {
        // RETAIL BUG: the clamp gives exactly -904 (silence), not shifted: below 10% volume a sound is cut instead of playing near -22.6 dB
        logval = 0.1f;
    }

    logval = log10(logval);
    int dbVolume = -kMixSilence * logval;
    if (dbVolume > kMixSilence)
    {
        dbVolume >>= 2;
    }
    return dbVolume;
}

static unsigned int ENgcSFXStreamer_GetVoiceHandle()
{
    unsigned int handle;
    for (handle = 0; handle < kNumVoices; handle++)
    {
        if (ENgcSFXStreamer_voices[handle].current_sample)
        {
            continue;
        }

        ENgcSFXStreamer_voices[handle].play_under_way = 0;
        ENgcSFXStreamer_voices[handle].on_queue = 0;
        ENgcSFXStreamer_voices[handle].paused = 0;
        break;
    }

    if (handle == kNumVoices)
    {
        handle = EVoice::kNoVoice;
    }
    return handle;
}

static void ENgcSFXStreamer_enable_IRQ()
{
    if (ENgcSFXStreamer_irq_counter == 0)
    {
        return;
    }

    ENgcSFXStreamer_irq_counter--;
    if (ENgcSFXStreamer_irq_counter == 0)
    {
        OSRestoreInterrupts(ENgcSFXStreamer_old_irq_state);
    }
}

static void ENgcSFXStreamer_disable_IRQ()
{
    ENgcSFXStreamer_irq_counter++;
    if (ENgcSFXStreamer_irq_counter == 1)
    {
        ENgcSFXStreamer_old_irq_state = OSDisableInterrupts() != 0;
    }
}

static void ENgcSFXStreamer_ax_drop_voice_callback(void* p)
{
    _AXVPB* voice = (_AXVPB*)p;
    for (unsigned int i = 0; i < kNumVoices; i++)
    {
        if (ENgcSFXStreamer_voices[i].voice != voice)
        {
            continue;
        }

        MIXReleaseChannel(voice);
        ENgcSFXStreamer_voices[i].voice = NULL;
    }
}
