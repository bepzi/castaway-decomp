#ifndef COMMON_ENGINE_NGC_E_NGCTEXTURE_H
#define COMMON_ENGINE_NGC_E_NGCTEXTURE_H

#include <revolution/GX.h>
#include "common/engine/ngc/e_ngctexturebase_enums.h"
#include "common/engine/graphics/e_texture.h"

class ENgcTextureBase;
struct ETextureDef;

class ENgcTexture : public ETexture
{
public:
    virtual ~ENgcTexture();
    virtual bool Lock();
    virtual void Unlock();
    virtual void Invalidate();
    virtual bool UpdateBegin(ETextureUpdateType type);
    virtual void* UpdateMipLevel(int mipLevel, int& pitchX, int& pitchY);
    virtual void* UpdatePalette();
    virtual void* UpdatePaletteDeswizzled();
    virtual void ClearTileFlags();
    virtual void ClearSwizzleFlag();
    virtual void SetSwizzleFlag();
    virtual void UpdateEnd();
    virtual bool Create(const ETextureDef& td);
    virtual void Select(int stage, int texMap);
    ENgcTexture();
    unsigned int GetGXTexFmt();
    void FlushImageMemoryRange(bool sync);
    int GetTEVStageCount();
    int GetTEXCount();
    void CopyFrameBufferIntoTexture();

protected:
    friend class ENgcRenderSurface;

    ENgcTextureBase* m_textureImp;
};

#endif
