#ifndef COMMON_ENGINE_NGC_STREAM_H
#define COMMON_ENGINE_NGC_STREAM_H

#include "common/base/ngc/dvd_fileinfo.h"

struct NGCStreamInfo;
struct _AXVPB;

enum StreamState
{
    SS_FREE = 0,
    SS_INACTIVE = 1,
    SS_INITIAL_FILL = 2,
    SS_STEREOSYNCWAIT = 3,
    SS_STEREOACTIVEWAIT = 4,
    SS_ACTIVE = 5
};

struct Stream
{
    StreamState state;
    unsigned int handle;
    Stream* child;
    Stream* parent;
    NGCStreamInfo* info;
    unsigned char vol;
    unsigned char pan;
    unsigned int aram_start;
    _AXVPB* voice;
    unsigned long last_position;
    DVDFileInfo file_info;
    unsigned int play_offset;
    unsigned int total_length;
    void* buffer;
    unsigned int buffer_length;
    unsigned int buffer_samples;
    unsigned char buffer_index;

    union
    {
        struct
        {
            bool active : 1;
            unsigned char paused : 1;
            unsigned char start_shutdown : 1;
            volatile unsigned char dvd_pending : 1;
            volatile unsigned char shutdown_pending : 1;
        };
        unsigned char flags;
    };
};

#endif
