#ifndef COMMON_ENGINE_NGC_E_NGCTEXTURERGBA8_H
#define COMMON_ENGINE_NGC_E_NGCTEXTURERGBA8_H

#include "common/engine/ngc/e_ngctexturebase.h"

class ENgcTextureRGBA8 : public ENgcTextureBase
{
public:
    static const int kPixelsPerTileRow = 4;
    static const int kPixelsPerTileCol = 4;

public:
    virtual ~ENgcTextureRGBA8();
    virtual void SwizzleImage(unsigned char* image, int width, int height, unsigned char* dst);
    virtual void UnswizzleImage(unsigned char* src, int width, int height, unsigned char* image);
    ENgcTextureRGBA8();
};

#endif
