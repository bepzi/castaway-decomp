#ifndef COMMON_ENGINE_NGC_E_NGCTEXTUREC8_H
#define COMMON_ENGINE_NGC_E_NGCTEXTUREC8_H

#include "common/engine/ngc/e_ngctexturebase.h"

class ENgcTextureC8 : public ENgcTextureBase
{
public:
    static const int kPixelsPerTileRow = 8;
    static const int kPixelsPerTileCol = 4;

public:
    virtual ~ENgcTextureC8();
    virtual void SwizzleImage(unsigned char* src, int width, int height, unsigned char* dst);
    virtual void UnswizzleImage(unsigned char* src, int width, int height, unsigned char* dst);
    ENgcTextureC8();
};

#endif
