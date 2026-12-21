#ifndef COMMON_ENGINE_RESOURCE_EATTACHMENTVERT_H
#define COMMON_ENGINE_RESOURCE_EATTACHMENTVERT_H

#include "common/base/core/e_vec4.h"

struct EAttachmentVert
{
    unsigned char matrixIdx[4];
    int color;
    signed short subModelIdx;
    signed short subModelShaderIdx;
    signed short stripIdx;
    signed short vertIdx;
    EVec4 weights;
    EVec4 vertex;
    EVec4 normal;
};

#endif
