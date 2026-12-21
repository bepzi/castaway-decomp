#ifndef COMMON_ENGINE_NGC_E_NGCSTREAM_H
#define COMMON_ENGINE_NGC_E_NGCSTREAM_H

struct NGCStreamInfo;

class ENGCAudioStreamer
{
public:
    ENGCAudioStreamer();
    ~ENGCAudioStreamer();
    void Update();
    void Pause(unsigned int sh);
    void Resume(unsigned int sh);
    unsigned int Allocate(NGCStreamInfo* info, unsigned char vol, unsigned char pan);
    unsigned int AllocateStereo(NGCStreamInfo* info_left, NGCStreamInfo* info_right, unsigned char vol);
    bool Free(unsigned int sh);
    bool IsActive(unsigned int sh);
    bool AnyIsActive();
    void SetVolume(unsigned int sh, unsigned char vol);
    void SetPan(unsigned int sh, unsigned char pan);
};

#endif
