#ifndef COMMON_ENGINE_NGC_E_NGCTEXTUREC8_32_H
#define COMMON_ENGINE_NGC_E_NGCTEXTUREC8_32_H

#include <revolution/GX/GXTexture.h>
#include "common/engine/ngc/e_ngctexturebase_enums.h"
#include "common/engine/ngc/e_ngctexturebase.h"
#include "common/engine/ngc/_gxtlutobj.h"

struct ETextureDef;

class ENgcTextureC8_32 : public ENgcTextureBase
{
public:
    static const int kPixelsPerTileRow = 8;
    static const int kPixelsPerTileCol = 4;

public:
    virtual ~ENgcTextureC8_32();
    virtual void* UpdatePaletteDeswizzled();
    virtual void UpdateEnd();
    virtual bool Create(const ETextureDef& td);
    virtual int GetTEVStageCount();
    virtual int GetTEXCount();
    virtual void Select(int, int texturecount);
    virtual void SwizzleImage(unsigned char* src, int width, int height, unsigned char* dst);
    virtual void UnswizzleImage(unsigned char* src, int width, int height, unsigned char* dst);
    ENgcTextureC8_32();

protected:
    _GXTexObj m_texObj2;
    _GXTlutObj m_tlutObj2;
    _GXTlut m_tlutName2;
    unsigned char* m_pPaletteRG;
    unsigned char* m_pPaletteBA;
    unsigned long* m_pUpdatePalette;
};

#endif
