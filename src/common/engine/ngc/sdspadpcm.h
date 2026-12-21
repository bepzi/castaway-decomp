#ifndef COMMON_ENGINE_NGC_SDSPADPCM_H
#define COMMON_ENGINE_NGC_SDSPADPCM_H


struct sDSPADPCM
{
    unsigned int num_samples;
    unsigned int num_adpcm_nibbles;
    unsigned int sample_rate;
    unsigned short loop_flag;
    unsigned short format;
    unsigned int sa;
    unsigned int ea;
    unsigned int ca;
    unsigned short coef[16];
    unsigned short gain;
    unsigned short ps;
    unsigned short yn1;
    unsigned short yn2;
    unsigned short lps;
    unsigned short lyn1;
    unsigned short lyn2;
    unsigned short pad[11];
};

#endif
