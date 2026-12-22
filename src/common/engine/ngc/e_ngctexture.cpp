#include "common/engine/ngc/e_ngctexturergba8.h"
#include "common/engine/ngc/e_ngctexturec8.h"
#include "common/engine/ngc/e_ngctexturec4.h"
#include "common/engine/ngc/e_ngctexturecmpr.h"
#include "common/engine/ngc/e_ngctexturergb5a3.h"
#include "common/engine/ngc/e_ngctexturec8_32.h"
#include "common/engine/ngc/e_ngctexturec4_32.h"
#include "common/engine/manager/e_textureman.h"
#include <new>
#include "common/engine/ngc/e_ngctexture.h"
#include <revolution/GX.h>

#include "common/engine/ngc/gx_missing.h"
#include "common/engine/ngc/e_ngctexturebase.h"

#include "common/engine/ngc/e_ngctexturebase_enums.h"
#include "common/engine/graphics/e_texture.h"
#include "common/base/e_standard_macros.h"

ENgcTexture::ENgcTexture() { m_textureImp = NULL; }

ENgcTexture::~ENgcTexture()
{
    if (m_textureImp)
    {
        SAFE_DELETE(m_textureImp);
    }
}

bool ENgcTexture::Lock() { return m_textureImp->Lock(); }

void ENgcTexture::Unlock() { m_textureImp->Unlock(); }

void ENgcTexture::Invalidate() { m_textureImp->Invalidate(); }

bool ENgcTexture::UpdateBegin(ETextureUpdateType type) { return m_textureImp->UpdateBegin(type); }

void* ENgcTexture::UpdateMipLevel(int mipLevel, int& pitchX, int& pitchY)
{ return m_textureImp->UpdateMipLevel(mipLevel, pitchX, pitchY); }

void* ENgcTexture::UpdatePalette() { return m_textureImp->UpdatePalette(); }

void* ENgcTexture::UpdatePaletteDeswizzled() { return m_textureImp->UpdatePaletteDeswizzled(); }

void ENgcTexture::UpdateEnd() { m_textureImp->UpdateEnd(); }

bool ENgcTexture::Create(const ETextureDef& td)
{
    ETexture::Create(td);
    switch (td.imageFormat)
    {
        case E_TEX_IMAGE_RGBA:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureRGBA8), 8)) ENgcTextureRGBA8;
            break;
        case E_TEX_IMAGE_PAL:
            if (td.bitsPerImagePixel == 8 && td.bitsPerPaletteEntry == 32)
            {
                m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureC8_32), 8)) ENgcTextureC8_32;
            }
            else if (td.bitsPerImagePixel == 4 && td.bitsPerPaletteEntry == 32)
            {
                m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureC4_32), 8)) ENgcTextureC4_32;
            }
            break;
        case E_TEX_NGC_C8_32:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureC8_32), 8)) ENgcTextureC8_32;
            break;
        case E_TEX_NGC_C4_32:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureC4_32), 8)) ENgcTextureC4_32;
            break;
        case E_TEX_NGC_CMPR:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureCMPR), 8)) ENgcTextureCMPR;
            break;
        case E_TEX_NGC_RGB5A3:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureRGB5A3), 8)) ENgcTextureRGB5A3;
            break;
        case E_TEX_NGC_C8:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureC8), 8)) ENgcTextureC8;
            break;
        case E_TEX_NGC_C4:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureC4), 8)) ENgcTextureC4;
            break;
        case E_TEX_NGC_RGBA8:
            m_textureImp = new (_textureman.Alloc(sizeof(ENgcTextureRGBA8), 8)) ENgcTextureRGBA8;
            break;
    }

    if (m_textureImp)
    {
        return m_textureImp->Create(td);
    }
    return false;
}

void ENgcTexture::Select(int stage, int texMap) { m_textureImp->Select(stage, texMap); }

unsigned int ENgcTexture::GetGXTexFmt() { return m_textureImp->m_texFormat; }

void ENgcTexture::FlushImageMemoryRange(bool sync) { m_textureImp->FlushImageMemoryRange(sync); }

int ENgcTexture::GetTEVStageCount() { return m_textureImp->GetTEVStageCount(); }

int ENgcTexture::GetTEXCount() { return m_textureImp->GetTEXCount(); }

void ENgcTexture::ClearTileFlags()
{
    m_textureDef.flags &= ~E_TEXDEF_TILE_MASK;
    m_textureImp->ClearTileFlags();
}

void ENgcTexture::ClearSwizzleFlag()
{
    m_textureDef.flags &= ~E_TEXDEF_SWIZZLED;
    m_textureImp->ClearSwizzleFlag();
}

void ENgcTexture::SetSwizzleFlag()
{
    m_textureDef.flags |= E_TEXDEF_SWIZZLED;
    m_textureImp->SetSwizzleFlag();
}

void ENgcTexture::CopyFrameBufferIntoTexture()
{
    GXSetTexCopySrc(0, 0, m_textureDef.xsize, m_textureDef.ysize);
    GXSetTexCopyDst(m_textureDef.xsize, m_textureDef.ysize, (GXTexFmt)m_textureImp->m_texFormat, GX_FALSE);
    GXCopyTex(m_textureImp->m_pImage, GX_TRUE);
    GXPixModeSync();
}
