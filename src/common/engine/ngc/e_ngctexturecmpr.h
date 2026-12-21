#ifndef COMMON_ENGINE_NGC_E_NGCTEXTURECMPR_H
#define COMMON_ENGINE_NGC_E_NGCTEXTURECMPR_H

#include "common/engine/ngc/e_ngctexturebase.h"

class ENgcTextureCMPR : public ENgcTextureBase
{
public:
    static const int kPixelsPerTileRow = 8;
    static const int kPixelsPerTileCol = 8;

public:
    virtual ~ENgcTextureCMPR();
    virtual void SwizzleImage(unsigned char*, int, int, unsigned char*);
    ENgcTextureCMPR();
};

#endif
