#include "common/engine/graphics/e_renderer.h"
#include "common/base/core/e_debug.h"
#include "common/engine/graphics/e_texture.h"
#include "common/base/core/e_dataheader.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/manager/e_textureman.h"
#include "common/base/core/e_typeinfo.h"

E_IMPLEMENT_TYPE(ERTexture, 0);

ERTexture::ERTexture() : m_pTexture(NULL) {}

inline void ERTexture::operator delete(void* p) { _textureman.Free(p); }
ERTexture::~ERTexture() { Deallocate(); }

void ERTexture::Attach(ETexture* pTexture)
{
    Deallocate();
    m_pTexture = pTexture;
}

void ERTexture::Deallocate()
{
    _pGfx->Destroy(m_pTexture);
    m_pTexture = NULL;
}

void ERTexture::Refresh(EFile* pFile)
{
    if (pFile)
    {
        if (!m_pTexture)
        {
            Load(*pFile);
        }
        else
        {
            _pGfx->Flush();
            Load(*pFile);
            _pGfx->Flush();
        }
    }
}

void ERTexture::LoadFromFile(EFile* s)
{
    ETextureDef td;
    s->Read(&td, sizeof(td));
    td.name = GetResName();
    SetResSize((td.paletteSize * td.bitsPerPaletteEntry + td.bitsPerImagePixel * (td.xsize * td.ysize)) / 8);
    if (m_pTexture)
    {
        m_pTexture->Create(td);
    }
    else
    {
        m_pTexture = _pGfx->CreateTexture(td);
    }
    if (m_pTexture)
    {
        m_pTexture->UpdateBegin(E_TEXUPDATE_DISCARD);
        int nImages = td.mipMapLevels > 1 ? td.mipMapLevels : 1;
        int xSize = td.xsize;
        int ySize = td.ysize;
        int pitchX;
        int pitchY;
        for (int i = 0; i < nImages; i++)
        {
            void* pImg = m_pTexture->UpdateMipLevel(i, pitchX, pitchY);
            unsigned int pImage = (unsigned int)pImg;
            int bytesToReadForImageRow = (xSize * td.bitsPerImagePixel + 7) / 8;
            int paddedBytesPerRow = pitchX;
            if (bytesToReadForImageRow == paddedBytesPerRow)
            {
                s->Read((void*)pImage, bytesToReadForImageRow * ySize);
            }
            else
            {
                for (int y = 0; y < ySize; y++)
                {
                    s->Read((void*)pImage, bytesToReadForImageRow);
                    pImage += paddedBytesPerRow;
                }
            }
            xSize >>= 1;
            ySize >>= 1;
        }
        if (td.paletteFormat)
        {
            void* pPalette = m_pTexture->UpdatePalette();
            if (pPalette)
            {
                s->Read(pPalette, (td.paletteSize * td.bitsPerPaletteEntry + 7) / 8);
            }
        }
        m_pTexture->UpdateEnd();
    }
}

void ERTexture::Load(EFile& s)
{
    EDataHeader resourceHeader;
    if (!resourceHeader.Read(s, 'TXFL', 9, 9))
    {
        return;
    }
    E_ASSERT(resourceHeader.GetName());
    SetResSize(resourceHeader.m_nSize);
    LoadFromFile(&s);
}

void ERTexture::Load(unsigned char* pData) { LoadFromMemory(pData + 4); }

void ERTexture::LoadFromMemory(unsigned char* pData)
{
    ETextureDef td;
    td = *(ETextureDef*)pData;
    pData += sizeof(ETextureDef);
    td.name = GetResName();
    SetResSize((td.paletteSize * td.bitsPerPaletteEntry + td.bitsPerImagePixel * (td.xsize * td.ysize)) / 8);
    if (m_pTexture)
    {
        m_pTexture->Create(td);
    }
    else
    {
        m_pTexture = _pGfx->CreateTexture(td);
    }
    if (m_pTexture)
    {
        m_pTexture->UpdateBegin(E_TEXUPDATE_DISCARD);
        int nImages = td.mipMapLevels > 1 ? td.mipMapLevels : 1;
        int paddedBytesPerRow;
        int xSize = td.xsize;
        int ySize = td.ysize;
        int pitchX;
        int pitchY;
        for (int i = 0; i < nImages; i++)
        {
            void* pImg = m_pTexture->UpdateMipLevel(i, pitchX, pitchY);
            unsigned int pImage = (unsigned int)pImg;
            int bytesToReadForImageRow = (xSize * td.bitsPerImagePixel + 7) / 8;
            paddedBytesPerRow = pitchX;
            if (bytesToReadForImageRow == paddedBytesPerRow)
            {
                paddedBytesPerRow = bytesToReadForImageRow * ySize;
                memcpy((void*)pImage, pData, paddedBytesPerRow);
                pData += paddedBytesPerRow;
            }
            else
            {
                for (int y = 0; y < ySize; y++)
                {
                    memcpy((void*)pImage, pData, bytesToReadForImageRow);
                    pData += bytesToReadForImageRow;
                    pImage += paddedBytesPerRow;
                }
            }
            xSize >>= 1;
            ySize >>= 1;
        }
        if (td.paletteFormat)
        {
            void* pPalette = m_pTexture->UpdatePalette();
            if (pPalette)
            {
                memcpy(pPalette, pData, (td.paletteSize * td.bitsPerPaletteEntry + 7) / 8);
            }
        }
        m_pTexture->UpdateEnd();
    }
}

bool ERTexture::IsSafeToDelete()
{
    if (!m_pTexture || !_pRend)
    {
        return true;
    }
    for (int p = 0; p < 2; p++)
    {
        if (_pRend->GetCurrentTexture(p) == m_pTexture)
        {
            return false;
        }
    }
    return true;
}
