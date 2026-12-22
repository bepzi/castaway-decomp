#include "common/engine/ngc/stream.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "common/engine/ngc/e_ngcstream.h"
#include "common/base/e_standard_heap.h"
#include <revolution/OS.h>
#include "common/base/ngc/dvd_fileinfo.h"
#include "common/engine/ngc/ngcstreaminfo.h"
#include <string.h>
#include <math.h>

static const size_t kNumStreams = 2;
static const unsigned int kStreamBufferSize = 82304;
static const unsigned int kAdpcmFrameSize = 8;
static const unsigned int kAdpcmFrameSamples = 14;
static const int kStreamReadPriority = 1;
Stream ENGCAudioStreamer_streams[kNumStreams];
unsigned int next_stream_handle;
bool ENGCAudioStreamer_old_irq_state;
unsigned int ENGCAudioStreamer_irq_counter;

static void ENGCAudioStreamer_enable_IRQ();
static void ENGCAudioStreamer_disable_IRQ();
static unsigned int get_private_index(unsigned int sh);
static void ENGCAudioStreamer_stream_free(Stream* stream);

#include <revolution/MIX.h>

static void ENGCAudioStreamer_ax_drop_voice_callback(void* p);
static unsigned int get_free(Stream*& stream);
static unsigned int init_stream(Stream* stream, NGCStreamInfo* info, unsigned char vol, unsigned char pan);
static void dvd_callback(long, DVDFileInfo* fileInfo);
static int ENGCAudioStreamer_GetDB(unsigned char vol);

ENGCAudioStreamer::ENGCAudioStreamer()
{
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        ENGCAudioStreamer_streams[i].state = SS_FREE;
        ENGCAudioStreamer_streams[i].buffer = MainHeap()->MallocAlignedWrapper(kStreamBufferSize, 32, 0, 0);
        ENGCAudioStreamer_streams[i].buffer_length = kStreamBufferSize;
        ENGCAudioStreamer_streams[i].buffer_samples = (kStreamBufferSize / kAdpcmFrameSize) * kAdpcmFrameSamples;
        ENGCAudioStreamer_streams[i].aram_start =
            (unsigned int)AudioHeap()->MallocAlignedWrapper(ENGCAudioStreamer_streams[i].buffer_length, 32, 0, 0);
        ENGCAudioStreamer_streams[i].voice = AXAcquireVoice(31, ENGCAudioStreamer_ax_drop_voice_callback, 0);
        MIXInitChannel(ENGCAudioStreamer_streams[i].voice, 0, kMixSilence, kMixSilence, kMixSilence,
                       ENGCAudioStreamer_streams[i].pan, 127, 0, 0);
    }

    next_stream_handle = 0;
    ENGCAudioStreamer_irq_counter = 0;
}

ENGCAudioStreamer::~ENGCAudioStreamer()
{
    for (int i = kNumStreams - 1; i >= 0; i--)
    {
        MIXReleaseChannel(ENGCAudioStreamer_streams[i].voice);
        AXFreeVoice(ENGCAudioStreamer_streams[i].voice);
        Free(ENGCAudioStreamer_streams[i].handle);
        if (!s_bShuttingDown)
        {
            MainHeap()->Free(ENGCAudioStreamer_streams[i].buffer);
        }
    }
}

static unsigned int stream_update_handler(void*, unsigned int len1, void*, unsigned int len2, unsigned int user);

void ENGCAudioStreamer::Update()
{
    Stream* stream = ENGCAudioStreamer_streams;
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        if (stream->start_shutdown || (stream->state == SS_ACTIVE && !stream->paused && !stream->dvd_pending))
        {
            unsigned int len1 = 0;
            unsigned int len2 = 0;
            if (stream->voice)
            {
                unsigned int currentPosition = *(unsigned int*)&stream->voice->pb.addr.currentAddressHi;
                if (currentPosition < stream->last_position)
                {
                    len2 = stream->buffer_samples >> 1;
                }

                unsigned int blah = stream->buffer_length + stream->aram_start * 2;
                if (currentPosition >= blah && stream->last_position < blah)
                {
                    len1 = stream->buffer_samples >> 1;
                }
                stream->last_position = currentPosition;
            }

            stream_update_handler(NULL, len1, NULL, len2, (unsigned int)stream);
        }

        stream++;
    }
}

void ENGCAudioStreamer::Pause(unsigned int sh)
{
    ENGCAudioStreamer_disable_IRQ();
    unsigned int i = get_private_index(sh);
    if (i != -1)
    {
        if (ENGCAudioStreamer_streams[i].voice)
        {
            AXSetVoiceState(ENGCAudioStreamer_streams[i].voice, AX_PB_STATE_STOP);
            MIXSetFader(ENGCAudioStreamer_streams[i].voice, kMixSilence);
        }
        ENGCAudioStreamer_streams[i].paused = 1;
    }
    ENGCAudioStreamer_enable_IRQ();
}

void ENGCAudioStreamer::Resume(unsigned int sh)
{
    ENGCAudioStreamer_disable_IRQ();
    unsigned int i = get_private_index(sh);
    if (i != -1)
    {
        ENGCAudioStreamer_streams[i].paused = 0;
        if (ENGCAudioStreamer_streams[i].voice)
        {
            AXSetVoiceState(ENGCAudioStreamer_streams[i].voice, AX_PB_STATE_RUN);
            MIXSetFader(ENGCAudioStreamer_streams[i].voice, ENGCAudioStreamer_GetDB(ENGCAudioStreamer_streams[i].vol));
        }
    }
    ENGCAudioStreamer_enable_IRQ();
}

unsigned int ENGCAudioStreamer::Allocate(NGCStreamInfo* info, unsigned char vol, unsigned char pan)
{
    Stream* stream;
    ENGCAudioStreamer_disable_IRQ();
    unsigned int handle = get_free(stream);
    if (handle != -1)
    {
        unsigned int len = init_stream(stream, info, vol, pan);
        ENGCAudioStreamer_enable_IRQ();
        DVDOpen("data/audiostr.arc", &stream->file_info);
        DVDReadAsyncPrio(&stream->file_info, stream->buffer, len, stream->info->offset, dvd_callback,
                         kStreamReadPriority);
    }
    else
    {
        ENGCAudioStreamer_enable_IRQ();
    }

    info->handle = handle;
    return handle;
}

unsigned int ENGCAudioStreamer::AllocateStereo(NGCStreamInfo* info_left, NGCStreamInfo* info_right, unsigned char vol)
{
    Stream* stream[2];
    unsigned int sh[2] = { -1, -1 };
    ENGCAudioStreamer_disable_IRQ();

    sh[0] = get_free(stream[0]);
    if (sh[0] != -1)
    {
        sh[1] = get_free(stream[1]);
        if (sh[1] != -1)
        {
            stream[0]->child = stream[1];
            stream[1]->parent = stream[0];

            unsigned int len_left = init_stream(stream[0], info_left, vol, 0);
            unsigned int len_right = init_stream(stream[1], info_right, vol, 127);
            ENGCAudioStreamer_enable_IRQ();

            DVDOpen("audiostr.arc", &stream[0]->file_info);
            DVDReadAsyncPrio(&stream[0]->file_info, stream[0]->buffer, len_left, stream[0]->info->offset, dvd_callback,
                             kStreamReadPriority);
            DVDOpen("audiostr.arc", &stream[1]->file_info);
            DVDReadAsyncPrio(&stream[1]->file_info, stream[1]->buffer, len_right, stream[1]->info->offset, dvd_callback,
                             kStreamReadPriority);
        }
        else
        {
            stream[0]->state = SS_FREE;
            sh[0] = -1;
            ENGCAudioStreamer_enable_IRQ();
        }
    }
    else
    {
        ENGCAudioStreamer_enable_IRQ();
    }

    info_left->handle = sh[0];
    info_right->handle = sh[1];
    return sh[0];
}

bool ENGCAudioStreamer::Free(unsigned int sh)
{
    bool ret = false;
    ENGCAudioStreamer_disable_IRQ();
    unsigned int i = get_private_index(sh);
    if (i != -1)
    {
        ENGCAudioStreamer_stream_free(&ENGCAudioStreamer_streams[i]);
        if (ENGCAudioStreamer_streams[i].child)
        {
            ENGCAudioStreamer_stream_free(ENGCAudioStreamer_streams[i].child);
        }
        if (ENGCAudioStreamer_streams[i].parent)
        {
            ENGCAudioStreamer_stream_free(ENGCAudioStreamer_streams[i].parent);
        }
        ret = true;
    }

    ENGCAudioStreamer_enable_IRQ();
    return ret;
}

bool ENGCAudioStreamer::IsActive(unsigned int sh)
{
    ENGCAudioStreamer_disable_IRQ();
    unsigned int i = get_private_index(sh);
    bool ret = false;
    if (i != -1 && ENGCAudioStreamer_streams[i].state != SS_FREE)
    {
        ret = true;
    }
    ENGCAudioStreamer_enable_IRQ();
    return ret;
}

bool ENGCAudioStreamer::AnyIsActive()
{
    ENGCAudioStreamer_disable_IRQ();
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        if (ENGCAudioStreamer_streams[i].state != SS_FREE)
        {
            ENGCAudioStreamer_enable_IRQ();
            return true;
        }
    }
    ENGCAudioStreamer_enable_IRQ();
    return false;
}

void ENGCAudioStreamer::SetVolume(unsigned int sh, unsigned char vol)
{
    ENGCAudioStreamer_disable_IRQ();
    unsigned int i = get_private_index(sh);
    bool active = ENGCAudioStreamer_streams[i].state == SS_ACTIVE; // POTENTIAL RETAIL BUG: i can be -1 here
    bool initializing = ENGCAudioStreamer_streams[i].state == SS_INITIAL_FILL;

    if (active && ENGCAudioStreamer_streams[i].child)
    {
        active = ENGCAudioStreamer_streams[i].child->state == SS_ACTIVE;
    }
    if (active && ENGCAudioStreamer_streams[i].parent)
    {
        active = ENGCAudioStreamer_streams[i].parent->state == SS_ACTIVE;
    }

    if (i != -1 && initializing && !ENGCAudioStreamer_streams[i].start_shutdown)
    {
        ENGCAudioStreamer_streams[i].vol = vol;
    }
    if (i != -1 && active && !ENGCAudioStreamer_streams[i].start_shutdown)
    {
        ENGCAudioStreamer_streams[i].vol = vol;
        if (ENGCAudioStreamer_streams[i].voice)
        {
            MIXSetFader(ENGCAudioStreamer_streams[i].voice, ENGCAudioStreamer_GetDB(ENGCAudioStreamer_streams[i].vol));
        }
    }

    ENGCAudioStreamer_enable_IRQ();
}

void ENGCAudioStreamer::SetPan(unsigned int sh, unsigned char pan)
{
    ENGCAudioStreamer_disable_IRQ();
    unsigned int i = get_private_index(sh);
    if (i != -1 && ENGCAudioStreamer_streams[i].state != SS_FREE)
    {
        ENGCAudioStreamer_streams[i].pan = pan;
        if (ENGCAudioStreamer_streams[i].voice)
        {
            MIXSetPan(ENGCAudioStreamer_streams[i].voice, pan);
        }
    }
    ENGCAudioStreamer_enable_IRQ();
}

static unsigned int get_free(Stream*& stream)
{
    unsigned int sh = -1;
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        if (ENGCAudioStreamer_streams[i].state != SS_FREE)
        {
            continue;
        }

        unsigned int j = 0;
        do
        {
            sh = next_stream_handle++;
            if (sh == -1)
            {
                sh = next_stream_handle++;
            }

            for (; j < kNumStreams; j++)
            {
                if (ENGCAudioStreamer_streams[j].state != SS_FREE && sh == ENGCAudioStreamer_streams[j].handle)
                {
                    break;
                }
            }
        } while (j != kNumStreams);

        if (ENGCAudioStreamer_streams[i].voice)
        {
            MIXSetInput(ENGCAudioStreamer_streams[i].voice, kMixSilence);
        }
        ENGCAudioStreamer_streams[i].state = SS_INACTIVE;
        ENGCAudioStreamer_streams[i].handle = sh;
        ENGCAudioStreamer_streams[i].child = NULL;
        ENGCAudioStreamer_streams[i].parent = NULL;
        stream = &ENGCAudioStreamer_streams[i];
        break;
    }

    return sh;
}

static unsigned int init_stream(Stream* stream, NGCStreamInfo* info, unsigned char vol, unsigned char pan)
{
    stream->info = info;
    stream->vol = vol;
    stream->active = true;
    stream->start_shutdown = 0;
    stream->shutdown_pending = 0;
    stream->pan = pan;
    stream->dvd_pending = 1;
    stream->buffer_index = 1;

    stream->buffer_length = kStreamBufferSize;
    stream->buffer_samples = (stream->buffer_length / kAdpcmFrameSize) * kAdpcmFrameSamples;
    if (stream->buffer_length > kStreamBufferSize)
    {
        stream->buffer_length = kStreamBufferSize;
    }

    unsigned int update_len = stream->buffer_length >> 1;
    stream->play_offset = update_len;
    unsigned int len = stream->info->length;
    stream->total_length = len;
    if (len < update_len)
    {
        memset((char*)stream->buffer + len, 0, update_len - len);
    }
    else
    {
        len = update_len;
    }

    stream->state = SS_INITIAL_FILL;
    return len;
}

static void ENGCAudioStreamer_enable_IRQ()
{
    if (ENGCAudioStreamer_irq_counter && --ENGCAudioStreamer_irq_counter == 0)
    {
        OSRestoreInterrupts(ENGCAudioStreamer_old_irq_state);
    }
}

static void ENGCAudioStreamer_disable_IRQ()
{
    if (++ENGCAudioStreamer_irq_counter == 1)
    {
        ENGCAudioStreamer_old_irq_state = OSDisableInterrupts();
    }
}

static bool activate_stream(Stream* stream);

static void dvd_callback(long, DVDFileInfo* fileInfo)
{
    unsigned int i;
    for (i = 0; i < kNumStreams; i++)
    {
        if (&ENGCAudioStreamer_streams[i].file_info == fileInfo)
        {
            break;
        }
    }

    Stream* stream = &ENGCAudioStreamer_streams[i];
    stream->dvd_pending = 0;
    if (stream->shutdown_pending)
    {
        stream->shutdown_pending = 0;
        DVDClose(&stream->file_info);
        stream->state = SS_FREE;
        return;
    }

    if (DVDGetCommandBlockStatus(&fileInfo->cb) == DVD_STATE_END)
    {
        switch (stream->state)
        {
            case SS_INITIAL_FILL:
                if (stream->child)
                {
                    if (stream->child->state != SS_STEREOSYNCWAIT)
                    {
                        stream->state = SS_STEREOSYNCWAIT;
                        return;
                    }
                    if (!activate_stream(stream->child))
                    {
                        stream->child = NULL;
                    }
                }

                if (stream->parent)
                {
                    if (stream->parent->state != SS_STEREOSYNCWAIT)
                    {
                        stream->state = SS_STEREOSYNCWAIT;
                        return;
                    }
                    if (!activate_stream(stream->parent))
                    {
                        stream->parent = NULL;
                    }
                }

                if (!activate_stream(stream))
                {
                    if (stream->child)
                    {
                        stream->child->parent = NULL;
                    }
                    if (stream->parent)
                    {
                        stream->parent->child = NULL;
                    }
                }
                break;

            case SS_ACTIVE:
            {
                unsigned int offset = stream->buffer_index ? 0 : stream->buffer_length >> 1;
                void* ramstart = (char*)stream->buffer + offset;
                unsigned int datalen = stream->buffer_length >> 1;
                unsigned int aramaddress = stream->aram_start + offset;
                ENGCAudioStreamer_disable_IRQ();
                memcpy((void*)aramaddress, ramstart, datalen);
                DCFlushRange((void*)aramaddress, datalen);
                ENGCAudioStreamer_enable_IRQ();
                break;
            }
        }
    }
    else
    {
        if (stream->state == SS_ACTIVE && stream->voice)
        {
            MIXSetFader(stream->voice, kMixSilence);
            AXSetVoiceState(stream->voice, AX_PB_STATE_STOP);
        }

        DVDClose(&stream->file_info);
        stream->state = SS_FREE;
        if (stream->child)
        {
            stream->child->parent = NULL;
        }
        if (stream->parent)
        {
            stream->parent->child = NULL;
        }
    }
}

static int ENGCAudioStreamer_GetDB(unsigned char vol)
{
    float diff = 1.0f - (127 - vol) / 127.0f;
    if (diff < 0.1f)
    {
        diff = 0.1f;
    }

    float logval = log10(diff);
    int dbVolume = -kMixSilence * logval;
    if (dbVolume > kMixSilence)
    {
        dbVolume >>= 2;
    }
    return dbVolume;
}

static void ENGCAudioStreamer_arq_callback(unsigned int request);

static bool activate_stream(Stream* stream)
{
    void* ramstart;
    if (stream->voice)
    {
        MIXSetFader(stream->voice, kMixSilence);
        MIXSetPan(stream->voice, stream->pan);
    }

    AXPBADDR addr;
    addr.loopFlag = 1;
    addr.format = 0;
    unsigned int start = stream->aram_start * 2 + 2;
    unsigned int end = (stream->aram_start + stream->buffer_length) * 2 - 1;
    addr.loopAddressHi = start >> 16;
    addr.loopAddressLo = start;
    addr.endAddressHi = end >> 16;
    addr.endAddressLo = end;
    addr.currentAddressHi = start >> 16;
    addr.currentAddressLo = start;
    if (stream->voice)
    {
        AXSetVoiceAddr(stream->voice, &addr);
    }

    AXPBADPCM adpcm;
    memcpy(&adpcm, stream->info->adpcmcoef, sizeof(adpcm.a));
    adpcm.gain = stream->info->gain;
    adpcm.pred_scale = stream->info->pred_scale;
    adpcm.yn1 = stream->info->yn1;
    adpcm.yn2 = stream->info->yn2;
    if (stream->voice)
    {
        AXSetVoiceType(stream->voice, AX_PB_TYPE_STREAM);
        AXSetVoiceAdpcm(stream->voice, &adpcm);
        AXSetVoiceSrcType(stream->voice, AX_SRC_TYPE_4TAP_16K);
    }

    AXPBSRC src;
    unsigned int srcBits = 65536.0f * (stream->info->frq / kDspSampleRate);
    src.ratioHi = srcBits >> 16;
    src.ratioLo = srcBits;
    src.currentAddressFrac = 0;
    src.last_samples[0] = 0;
    src.last_samples[1] = 0;
    src.last_samples[2] = 0;
    src.last_samples[3] = 0;
    if (stream->voice)
    {
        AXSetVoiceSrc(stream->voice, &src);
    }

    stream->paused = 0;
    stream->last_position = start + stream->buffer_length;
    unsigned int aramaddress = stream->aram_start;
    ramstart = stream->buffer;
    unsigned int datalen = stream->buffer_length >> 1;
    ENGCAudioStreamer_disable_IRQ();
    memcpy((void*)aramaddress, ramstart, datalen);
    DCFlushRange((void*)aramaddress, datalen);
    if (ENGCAudioStreamer_arq_callback)
    {
        ENGCAudioStreamer_arq_callback((unsigned int)stream);
    }
    ENGCAudioStreamer_enable_IRQ();

    return true;
}

static void shutdown_stream(Stream* stream);

static void stream_data(Stream* stream)
{
    unsigned int update_len = stream->buffer_length >> 1;
    unsigned int total_update = update_len;
    void* buffer = stream->buffer_index ? (char*)stream->buffer + update_len : stream->buffer;

    if (stream->play_offset + update_len > stream->total_length)
    {
        if (stream->total_length > stream->play_offset)
        {
            update_len = stream->total_length - stream->play_offset;
            memset((char*)buffer + update_len, 0, total_update - update_len);
        }
        else
        {
            memset(buffer, 0, update_len);
            unsigned int offset = stream->buffer_index ? stream->buffer_length >> 1 : 0;
            void* ramstart = (char*)stream->buffer + offset;
            unsigned int datalen = stream->buffer_length >> 1;
            unsigned int aramaddress = stream->aram_start + offset;
            ENGCAudioStreamer_disable_IRQ();
            memcpy((void*)aramaddress, ramstart, datalen);
            DCFlushRange((void*)aramaddress, datalen);
            ENGCAudioStreamer_enable_IRQ();
            update_len = 0;
        }
    }

    if (update_len)
    {
        DVDReadAsyncPrio(&stream->file_info, buffer, update_len, stream->info->offset + stream->play_offset,
                         dvd_callback, kStreamReadPriority);
        stream->dvd_pending = 1;
        stream->play_offset += update_len;
    }
    else if (stream->info->looped)
    {
        stream->play_offset = 0;
    }
    else if (stream->active)
    {
        stream->active = false;
    }
    else
    {
        shutdown_stream(stream);
    }

    stream->buffer_index ^= 1;
}

static void shutdown_stream(Stream* stream)
{
    if (stream->state == SS_FREE || stream->shutdown_pending)
    {
        return;
    }

    if (stream->voice)
    {
        MIXSetFader(stream->voice, kMixSilence);
        AXSetVoiceState(stream->voice, AX_PB_STATE_STOP);
    }

    if (!stream->dvd_pending)
    {
        DVDClose(&stream->file_info);
        stream->state = SS_FREE;
    }
    else
    {
        stream->shutdown_pending = 1;
    }
}

static unsigned int stream_update_handler(void*, unsigned int len1, void*, unsigned int len2, unsigned int user)
{
    Stream* stream = (Stream*)user;
    if (stream->start_shutdown)
    {
        shutdown_stream(stream);
        return 0;
    }

    if (len1 + len2 < stream->buffer_samples >> 1)
    {
        return 0;
    }

    stream_data(stream);
    return stream->buffer_samples >> 1;
}

static unsigned int get_private_index(unsigned int sh)
{
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        if (ENGCAudioStreamer_streams[i].state != SS_FREE && ENGCAudioStreamer_streams[i].handle == sh)
        {
            return i;
        }
    }
    return -1;
}

static void ENGCAudioStreamer_stream_free(Stream* stream)
{
    if (stream->state != SS_FREE && !stream->start_shutdown)
    {
        if (stream->voice)
        {
            MIXSetFader(stream->voice, kMixSilence);
            MIXSetInput(stream->voice, kMixSilence);
        }
        stream->start_shutdown = 1;
    }
}

static void ENGCAudioStreamer_ax_drop_voice_callback(void* p)
{
    _AXVPB* voice = (_AXVPB*)p;
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        if (ENGCAudioStreamer_streams[i].voice == voice)
        {
            MIXReleaseChannel(voice);
            ENGCAudioStreamer_streams[i].voice = NULL;
        }
    }
}

static void ENGCAudioStreamer_arq_callback(unsigned int request)
{
    Stream* p = (Stream*)request;
    for (unsigned int i = 0; i < kNumStreams; i++)
    {
        if (&ENGCAudioStreamer_streams[i] != p)
        {
            continue;
        }

        if (ENGCAudioStreamer_streams[i].child)
        {
            if (ENGCAudioStreamer_streams[i].child->state != SS_STEREOACTIVEWAIT)
            {
                ENGCAudioStreamer_streams[i].state = SS_STEREOACTIVEWAIT;
                return;
            }
            if (!ENGCAudioStreamer_streams[i].paused)
            {
                AXSetVoiceState(ENGCAudioStreamer_streams[i].child->voice, AX_PB_STATE_RUN);
            }
            ENGCAudioStreamer_streams[i].child->state = SS_ACTIVE;
        }

        if (ENGCAudioStreamer_streams[i].parent)
        {
            if (ENGCAudioStreamer_streams[i].parent->state != SS_STEREOACTIVEWAIT)
            {
                ENGCAudioStreamer_streams[i].state = SS_STEREOACTIVEWAIT;
                return;
            }
            if (!ENGCAudioStreamer_streams[i].paused)
            {
                AXSetVoiceState(ENGCAudioStreamer_streams[i].parent->voice, AX_PB_STATE_RUN);
            }
            ENGCAudioStreamer_streams[i].parent->state = SS_ACTIVE;
        }

        if (ENGCAudioStreamer_streams[i].voice)
        {
            if (!ENGCAudioStreamer_streams[i].paused)
            {
                AXSetVoiceState(ENGCAudioStreamer_streams[i].voice, AX_PB_STATE_RUN);
            }
            MIXSetFader(ENGCAudioStreamer_streams[i].voice, ENGCAudioStreamer_GetDB(ENGCAudioStreamer_streams[i].vol));
            MIXSetInput(ENGCAudioStreamer_streams[i].voice, 0);
        }

        ENGCAudioStreamer_streams[i].state = SS_ACTIVE;
        return;
    }
}
