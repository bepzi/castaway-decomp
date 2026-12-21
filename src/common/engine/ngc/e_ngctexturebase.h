#ifndef COMMON_ENGINE_NGC_E_NGCTEXTUREBASE_H
#define COMMON_ENGINE_NGC_E_NGCTEXTUREBASE_H

#include <revolution/GX/GXTexture.h>
#include <revolution/GX/GXTypes.h>
#include "common/engine/ngc/e_ngctexturebase_enums.h"
#include "common/base/core/e_mutex.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/ngc/_gxtlutobj.h"

struct ETextureDef;

class ENgcTexture;
class ENgcTextureBase : public ETexture
{
public:
    ENgcTextureBase(unsigned int texFormat, unsigned char pixelsPerTileRow, unsigned char pixelsPerTileCol)
        : m_lockCount(0)
        , m_sWrap(GX_CLAMP)
        , m_tWrap(GX_CLAMP)
        , m_texFormat(texFormat)
        , m_pImage(NULL)
        , m_pCopyData(NULL)
        , m_pixelsPerTileRow(pixelsPerTileRow)
        , m_pixelsPerTileCol(pixelsPerTileCol)
        , m_init(false)
        , m_pPalette(NULL)
    {
    }
    virtual ~ENgcTextureBase();
    virtual bool Lock();
    virtual void Unlock();
    virtual void Invalidate();
    virtual bool UpdateBegin(ETextureUpdateType type);
    virtual void* UpdateMipLevel(int mipLevel, int& pitchX, int& pitchY);
    virtual void* UpdatePalette();
    virtual void* UpdatePaletteDeswizzled() { return UpdatePalette(); }
    virtual void ClearTileFlags();
    virtual void ClearSwizzleFlag();
    virtual void SetSwizzleFlag() { m_textureDef.flags |= E_TEXDEF_SWIZZLED; }
    virtual void UpdateEnd();
    virtual bool Create(const ETextureDef& td);
    virtual int GetTEVStageCount();
    virtual int GetTEXCount();
    virtual void Select(int, int texturecount);
    virtual void SwizzleImage(unsigned char*, int, int, unsigned char*) = 0;
    virtual void UnswizzleImage(unsigned char*, int, int, unsigned char*) {}
    void FlushImageMemoryRange(bool sync);
    int ComputeMipLevelOffset(int mipLevel, int& pitchX, int& pitchY);

protected:
    EMutex m_Mutex;
    int m_lockCount;
    _GXTexObj m_texObj;
    _GXTexWrapMode m_sWrap;
    _GXTexWrapMode m_tWrap;
    unsigned int m_texFormat;
    unsigned char* m_pImage;
    unsigned char* m_pCopyData;
    unsigned char m_pixelsPerTileRow;
    unsigned char m_pixelsPerTileCol;
    bool m_init;
    _GXTlutObj m_tlutObj;
    unsigned char* m_pPalette;
    _GXTlut m_tlutName;
    ETextureUpdateType m_updateType;

private:
    friend class ENgcTexture;
    friend class ENgcRenderSurface;
};

extern int _ngcTexCount;
extern int _ngcTexMem;

#endif
