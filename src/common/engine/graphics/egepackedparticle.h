#ifndef COMMON_ENGINE_GRAPHICS_EGEPACKEDPARTICLE_H
#define COMMON_ENGINE_GRAPHICS_EGEPACKEDPARTICLE_H

struct EGEPackedParticle
{
    float x;
    float y;
    float z;
    float rot;
    float width;
    float height;
    unsigned int rot180;
    unsigned int pad1;
    unsigned int r;
    unsigned int g;
    unsigned int b;
    unsigned int a;
    float u1;
    float v1;
    float u2;
    float v2;
};

#endif
