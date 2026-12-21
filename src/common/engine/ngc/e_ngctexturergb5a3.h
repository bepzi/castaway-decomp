#ifndef COMMON_ENGINE_NGC_E_NGCTEXTURERGB5A3_H
#define COMMON_ENGINE_NGC_E_NGCTEXTURERGB5A3_H

#include "common/engine/ngc/e_ngctexturebase.h"

class ENgcTextureRGB5A3 : public ENgcTextureBase
{
public:
    static const int kPixelsPerTileRow = 4;
    static const int kPixelsPerTileCol = 4;

public:
    virtual ~ENgcTextureRGB5A3();
    virtual void SwizzleImage(unsigned char* image, int width, int height, unsigned char* dest);
    virtual void UnswizzleImage(unsigned char* dest, int width, int height, unsigned char* image);
    ENgcTextureRGB5A3();
};

#endif
