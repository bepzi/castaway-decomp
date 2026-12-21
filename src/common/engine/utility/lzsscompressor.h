#ifndef COMMON_ENGINE_UTILITY_LZSSCOMPRESSOR_H
#define COMMON_ENGINE_UTILITY_LZSSCOMPRESSOR_H

#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"


class LZSSCompressor
{
public:
    static int Encode(unsigned char* inBuffer, int inSize, unsigned char* outBuffer, int outSize);
    static int Decode(unsigned char* inBuffer, int inSize, unsigned char* outBuffer, int outSize);
};

#endif
