#include "common/engine/ps2/e_ps2rendersurface.h"
#include <libgraph.h>
#include "common/base/core/e_debug.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2renderer.h"

EPs2RenderSurface::EPs2RenderSurface()
{
    m_pFrameBlock = NULL;
    m_pDepthBlock = NULL;
    m_pTexture = NULL;
}

EPs2RenderSurface::~EPs2RenderSurface() { Release(); }

bool EPs2RenderSurface::Create(const ERenderSurfaceDef& rsd) { return Create(rsd, kNoBasePage); }

bool EPs2RenderSurface::Create(const ERenderSurfaceDef& rsd, int basePage)
{
    if (basePage != kNoBasePage)
    {
        m_fixedBasePage = basePage;
        m_hasFixedAddress = true;
    }
    else
    {
        m_hasFixedAddress = false;
    }

    ERenderSurface::Create(rsd);

    int bytesPerPixel;
    _ps2Gfx.GetFrameFormatInfo(m_rsd.format, m_framePsm, bytesPerPixel);
    _ps2Gfx.GetDepthFormatInfo(m_rsd.zformat, m_depthPsm, bytesPerPixel);

    SetFlags(rsd.flags);
    if (!SetSize(rsd.xsize, rsd.ysize, rsd.format))
    {
        return false;
    }

    SetBackgroundColor(rsd.bgColor);
    return true;
}

void EPs2RenderSurface::SetFlags(unsigned int flags)
{
    unsigned int hadDepth = m_rsd.flags & E_RSD_DEPTH;
    ERenderSurface::SetFlags(flags);
    if (m_pTexture && (flags & E_RSD_DEPTH) != hadDepth)
    {
        SetupVram();
    }
}

inline void EPs2RenderSurface::FreeVram()
{
    _ps2Gfx.LockVram();
    if (m_pFrameBlock)
    {
        _ps2Gfx.FreeVram(m_pFrameBlock, false);
        m_pFrameBlock = NULL;
    }
    if (m_pDepthBlock)
    {
        _ps2Gfx.FreeVram(m_pDepthBlock, false);
        m_pDepthBlock = NULL;
    }
    _ps2Gfx.UnlockVram();
}

void EPs2RenderSurface::Release()
{
    delete m_pTexture;
    m_pTexture = NULL;

    FreeVram();
}

void EPs2RenderSurface::SetupVram()
{
    if (m_hasFixedAddress)
    {
        m_pTexture->SetVramAddress(m_fixedBasePage * EPs2VramManager::kBlocksPerPage, m_rsd.xsize, m_rsd.ysize);
        return;
    }

    FreeVram();

    int bytesPerPixel = m_rsd.format == E_RSD_FORMAT_16BIT ? 2 : 4;
    EPs2VramDef def;
    def.size = bytesPerPixel * m_rsd.xsize * m_rsd.ysize;
    def.wait = true;
    def.alignToPage = true;
    def.name = "SetupVRAM frame";
    m_pFrameBlock = _ps2Gfx.AllocVram(def);

    if (m_rsd.flags & E_RSD_DEPTH)
    {
        int psm;
        int depthBytesPerPixel;
        _ps2Gfx.GetDepthFormatInfo(m_rsd.zformat, psm, depthBytesPerPixel);
        def.size = depthBytesPerPixel * m_rsd.xsize * m_rsd.ysize;
        def.name = "SetupVRAM Z";
        m_pDepthBlock = _ps2Gfx.AllocVram(def);
    }

    m_pTexture->SetVramAddress(m_pFrameBlock->address / EPs2VramManager::kBlockSize, m_rsd.xsize, m_rsd.ysize);
}

bool EPs2RenderSurface::SetSize(int width, int height, int format)
{
    if (!SetSizeAndFormat(width, height, format))
    {
        return false;
    }

    delete m_pTexture;
    m_pTexture = new EPs2Texture;
    if (!m_pTexture)
    {
        return false;
    }

    ETextureDef td;
    td.name = "*SetSize*";
    td.xsize = width;
    td.ysize = height;
    td.bitsPerPaletteEntry = 0;
    td.paletteFormat = E_TEX_PALETTE_NONE;
    td.paletteSize = 0;
    if (format == E_RSD_FORMAT_16BIT)
    {
        td.bitsPerImagePixel = 16;
    }
    else
    {
        td.bitsPerImagePixel = 32;
    }

    if (m_rsd.flags & E_RSD_KEEP_IMAGE)
    {
        td.flags = 0;
    }
    else
    {
        td.flags = E_TEXDEF_RENDER_TARGET;
    }
    if (m_rsd.flags & E_RSD_POINT_FILTER)
    {
        td.flags |= E_TEXDEF_POINT_FILTER;
    }

    if (!m_pTexture->Create(td))
    {
        delete m_pTexture;
        m_pTexture = NULL;
        return false;
    }

    SetupVram();
    return true;
}

void EPs2RenderSurface::SetBackgroundColor(const EVec3& color)
{
    unsigned char* pColor = (unsigned char*)&m_backgroundColor;
    color.ToU8s(pColor);
    pColor[3] = 0;
}

void EPs2RenderSurface::GetOutputRect(TRect<float>& r)
{
    r.left = 2048.0f - m_rsd.xsize * 0.5f;
    r.top = 2048.0f - m_rsd.ysize * 0.5f;
    r.right = m_rsd.xsize * 0.5f + 2048.0f;
    r.bottom = m_rsd.ysize * 0.5f + 2048.0f;
}

void EPs2RenderSurface::GetBufferInfo(int& width, int& height, int& basePage, int& psm, int& zBasePage, int& zPsm)
{
    if (m_hasFixedAddress)
    {
        width = m_rsd.xsize;
        height = m_rsd.ysize;
        psm = m_framePsm;
        zPsm = m_depthPsm;
        basePage = m_fixedBasePage;
        zBasePage = 0;
        return;
    }

    basePage = m_pFrameBlock->address / EPs2VramManager::kPageSize;
    if (m_rsd.flags & E_RSD_DEPTH)
    {
        zBasePage = m_pDepthBlock->address / EPs2VramManager::kPageSize;
    }
    else
    {
        zBasePage = 0;
    }
    width = m_rsd.xsize;
    height = m_rsd.ysize;
    psm = m_framePsm;
    zPsm = m_depthPsm;
}

void EPs2RenderSurface::GetClearInfo(bool& clearColor, unsigned int& color, bool& clearDepth, float& depth)
{
    clearColor = (m_rsd.flags & E_RSD_CLEAR) != 0;
    color = m_backgroundColor;
    clearDepth = (m_rsd.flags & (E_RSD_CLEAR | E_RSD_DEPTH)) == (E_RSD_CLEAR | E_RSD_DEPTH);
    depth = 1.0f;
}

void EPs2RenderSurface::GetImageData(void* pData)
{
    int block = m_hasFixedAddress ? m_fixedBasePage * EPs2VramManager::kBlocksPerPage :
                                    m_pFrameBlock->address / EPs2VramManager::kBlockSize;
    _ps2Gfx.GetVramImage(pData, block, m_rsd.xsize, m_rsd.ysize, m_framePsm);
}

bool EPs2RenderSurface::CopyToTexture(ETexture* pTexture)
{
    pTexture->UpdateBegin(E_TEXUPDATE_DISCARD);

    int width;
    int height;
    GetImageData(pTexture->UpdateMipLevel(0, width, height));

    pTexture->UpdateEnd();
    return true;
}
