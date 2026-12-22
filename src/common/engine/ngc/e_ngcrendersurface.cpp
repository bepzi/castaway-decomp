#include "common/engine/ngc/e_ngcrendersurface.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_rendersurface.h"
#include "common/engine/ngc/e_ngctextureutil.h"
#include "common/engine/ngc/e_ngctexture.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/graphics/e_texturedef.h"

ENgcRenderSurface::ENgcRenderSurface()
{
    m_isSelected = false;
    m_pTexture = NULL;
}

ENgcRenderSurface::~ENgcRenderSurface() {}

void ENgcRenderSurface::DestroySubtextures() { _pGfx->Destroy(m_pTexture); }

ETexture* ENgcRenderSurface::GetTexture() { return m_pTexture; }

bool ENgcRenderSurface::Create(const ERenderSurfaceDef& rsd)
{
    ETextureDef td;
    td.xsize = rsd.xsize;
    td.ysize = rsd.ysize;
    td.flags |= E_TEXDEF_SWIZZLED;
    m_pTexture = (ENgcTexture*)_pGfx->CreateTexture(td);
    m_pTexture->FlushImageMemoryRange(true);
    return ERenderSurface::Create(rsd);
}

void ENgcRenderSurface::GetOutputRect(TRect<float>& r) { ERenderSurface::GetOutputRect(r); }

void ENgcRenderSurface::SetBackgroundColor(const EVec3& c) { m_rsd.bgColor = c; }

void ENgcRenderSurface::GetImageData(void* p)
{ ENgcTextureUtil::SwizzleFromRGBA8(m_pTexture->m_textureImp->m_pImage, m_rsd.xsize, m_rsd.ysize, (unsigned char*)p); }

bool ENgcRenderSurface::CopyToTexture(ETexture* destTexture)
{
    int px;
    int py;
    int dx;
    int dy;
    bool success = true;

    if (destTexture->m_textureDef.bitsPerImagePixel == m_pTexture->m_textureDef.bitsPerImagePixel)
    {
        destTexture->UpdateBegin(E_TEXUPDATE_DISCARD);
        unsigned char* pDest = (unsigned char*)destTexture->UpdateMipLevel(0, px, py);
        memcpy(pDest, m_pTexture->m_textureImp->m_pImage, m_pTexture->m_textureImp->ComputeMipLevelOffset(1, dx, dy));
        destTexture->UpdateEnd();
    }
    else if (destTexture->m_textureDef.bitsPerImagePixel == 16 && m_pTexture->m_textureDef.bitsPerImagePixel == 32)
    {
        destTexture->ClearSwizzleFlag();
        destTexture->UpdateBegin(E_TEXUPDATE_DISCARD);
        unsigned int srcWidth = m_pTexture->m_textureDef.xsize;
        unsigned int srcHeight = m_pTexture->m_textureDef.ysize;
        unsigned short colorDst;
        unsigned short* pDest = (unsigned short*)destTexture->UpdateMipLevel(0, px, py);

        m_pTexture->ClearSwizzleFlag();
        m_pTexture->UpdateBegin(E_TEXUPDATE_READONLY);
        unsigned long* pSrc = (unsigned long*)m_pTexture->UpdateMipLevel(0, px, py);

        for (unsigned int y = 0; y < srcHeight; y++)
        {
            for (unsigned int x = 0; x < srcWidth; x++)
            {
                unsigned int colorSrc = pSrc[y * srcWidth + x];
                if (colorSrc & 0xFF)
                {
                    colorDst = 0x8000;
                }
                else
                {
                    colorDst = 0;
                }

                colorDst += (colorSrc >> 17) & 0x7C00;
                colorDst += (colorSrc >> 14) & 0x3E0;
                colorDst += (colorSrc >> 11) & 0x1F;
                pDest[y * srcWidth + x] = colorDst;
            }
        }

        m_pTexture->UpdateEnd();
        m_pTexture->SetSwizzleFlag();
        destTexture->UpdateEnd();
        destTexture->SetSwizzleFlag();
    }
    else
    {
        success = false;
    }

    return success;
}

void ENgcRenderSurface::Select() { m_isSelected = true; }

void ENgcRenderSurface::Deselect()
{
    GXSetCopyFilter(GX_FALSE, 0, GX_FALSE, 0);
    GXSetTexCopySrc(0, 0, m_rsd.xsize, m_rsd.ysize);
    unsigned short h = m_pTexture->m_textureDef.ysize;
    unsigned short w = m_pTexture->m_textureDef.xsize;
    GXSetTexCopyDst(w, h, (GXTexFmt)m_pTexture->GetGXTexFmt(), GX_FALSE);
    GXCopyTex(m_pTexture->m_textureImp->m_pImage, GX_TRUE);
    GXPixModeSync();
    GXInvalidateTexAll();
    GXDrawDone();
    m_isSelected = false;
}
