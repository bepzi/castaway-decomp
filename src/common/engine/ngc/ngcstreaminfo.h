#ifndef COMMON_ENGINE_NGC_NGCSTREAMINFO_H
#define COMMON_ENGINE_NGC_NGCSTREAMINFO_H


class EFile;

struct NGCStreamInfo
{
    void Reset()
    {
        file_id = -1;
        handle = -1;
        voice_id = -1;
    }

    unsigned int file_id;
    unsigned int voice_id;
    unsigned int offset;
    unsigned int length;
    EFile* pFile;
    unsigned short adpcmcoef[16];
    unsigned short gain;
    unsigned short pred_scale;
    unsigned short yn1;
    unsigned short yn2;
    unsigned short frq;

    union
    {
        struct
        { unsigned short looped : 1; };
        unsigned short flags;
    };

    unsigned int handle;
};

#endif
