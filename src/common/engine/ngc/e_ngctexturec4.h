#ifndef COMMON_ENGINE_NGC_E_NGCTEXTUREC4_H
#define COMMON_ENGINE_NGC_E_NGCTEXTUREC4_H

#include "common/engine/ngc/e_ngctexturebase.h"

class ENgcTextureC4 : public ENgcTextureBase
{
public:
    static const int kPixelsPerTileRow = 8;
    static const int kPixelsPerTileCol = 8;

public:
    virtual ~ENgcTextureC4();
    virtual void SwizzleImage(unsigned char* src, int width, int height, unsigned char* dst);
    ENgcTextureC4();
};

#endif
