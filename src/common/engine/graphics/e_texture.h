#ifndef COMMON_ENGINE_GRAPHICS_E_TEXTURE_H
#define COMMON_ENGINE_GRAPHICS_E_TEXTURE_H

#include "common/engine/graphics/e_texture_enums.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/engine/graphics/e_graphics_enums.h"
#include "common/engine/manager/e_textureman.h"
#include "common/base/stdio/ea_printf.h"

struct ETextureDef;

class ETexture
{
public:
    virtual ~ETexture();
    virtual void Select(int) {}
    void* operator new(size_t size) { return _textureman.Alloc(size, 16); }
    void* operator new(size_t, void* p) { return p; }
    void operator delete(void* p) { _textureman.Free(p); }
    unsigned int GetBitsPerImagePixel() { return m_textureDef.bitsPerImagePixel; }
    unsigned int GetXSize() { return m_textureDef.xsize; }
    unsigned int GetYSize() { return m_textureDef.ysize; }
    unsigned int GetPaletteFormat() { return m_textureDef.paletteFormat; }
    unsigned int GetBitsPerPaletteEntry() { return m_textureDef.bitsPerPaletteEntry; }
    unsigned int GetPaletteSize() { return m_textureDef.paletteSize; }
    virtual bool Lock() { return true; }
    virtual void Unlock() {}
    virtual void Invalidate() {}
    virtual void DisableMipmapping() {}
    virtual bool UpdateBegin(ETextureUpdateType) = 0;
    virtual void* UpdateMipLevel(int, int&, int&) { return NULL; }
    virtual void* UpdatePalette() { return NULL; }
    virtual void* UpdatePaletteDeswizzled() { return UpdatePalette(); }
    virtual void ClearTileFlags() { m_textureDef.flags &= ~E_TEXDEF_TILE_MASK; }
    virtual void ClearSwizzleFlag() { m_textureDef.flags &= ~E_TEXDEF_SWIZZLED; }
    virtual void SetSwizzleFlag() { m_textureDef.flags |= E_TEXDEF_SWIZZLED; }
    virtual void UpdateEnd() = 0;
    virtual bool Create(const ETextureDef& td);
    virtual void Test1(int, int, int, int) { Printf("base test\n"); }
    virtual void Validate();
    const char* GetImageFormatName();
    const char* GetPaletteFormatName();
    ETexture();

    ETextureDef m_textureDef;
    unsigned int m_validsig;
};

#endif
