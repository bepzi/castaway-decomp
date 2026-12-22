#include "common/engine/utility/textureutils.h"
#include "common/engine/graphics/e_texture.h"
#include "common/engine/graphics/e_texturedef.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/base/core/e_rtquantize4d.h"
#include "common/base/core/allocpoolmanager.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/ngc/e_ngctexturebase_enums.h"
#include <string.h>

const unsigned char TextureUtils::s_fullAlphaValue = 255;

bool TextureUtils::LoadTexture(unsigned int nResID, ETexture* pDest, float* pTintColor)
{
    if (nResID == 0)
    {
        return false;
    }
    if (pDest == NULL)
    {
        return false;
    }

    bool bRet = false;
    ERTexture* pRes = _textureman.AddRef(nResID, NULL, 0);
    if (pRes == NULL)
    {
        return false;
    }

    ETexture* pSrc = pRes->m_pTexture;
    if (pSrc == NULL)
    {
        // POTENTIAL RETAIL BUG: missing DelRef
        return false;
    }
    if (pSrc == pDest)
    {
        pRes->DelRef();
        return false;
    }

    if (pSrc->m_textureDef.bitsPerImagePixel == 32 && pDest->m_textureDef.bitsPerImagePixel == 32)
    {
        bRet = CopyTexture32To32(pSrc, pDest, pTintColor);
    }
    else if (pSrc->m_textureDef.bitsPerImagePixel == 8 && pDest->m_textureDef.bitsPerImagePixel == 32)
    {
        bRet = CopyTexture8To32(pSrc, pDest, pTintColor);
    }
    else if (pSrc->m_textureDef.bitsPerImagePixel == 32 && pDest->m_textureDef.bitsPerImagePixel == 8)
    {
        bRet = CopyTexture32To8(pSrc, pDest);
    }
    else if (pSrc->m_textureDef.bitsPerImagePixel == 8 && pDest->m_textureDef.bitsPerImagePixel == 8)
    {
        bRet = CopyTexture8To8(pSrc, pDest);
    }

    pRes->DelRef();
    return bRet;
}

ETexture* TextureUtils::CreateTexture8(char* name,
                                       unsigned short ysize,
                                       unsigned short xsize,
                                       const unsigned int* srcPalette)
{
    ETextureDef td;
    td.ysize = ysize;
    td.name = name;
    td.mipMapLevels = 0;
    td.xsize = xsize;
    td.bitsPerImagePixel = 8;
    td.paletteSize = 256;
    td.paletteFormat = E_TEX_PALETTE_RGBA32;
    td.bitsPerPaletteEntry = 32;
    td.imageFormat = E_TEX_NGC_C8_32;
    td.flags |= E_TEXDEF_KEEP_COPY | E_TEXDEF_SWIZZLED;
    ETexture* pTexture = _pGfx->CreateTexture(td);

    if (srcPalette != NULL)
    {
        bool bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pTexture);
        int pitchX;
        int pitchY;
        unsigned int* destPalette;
        pTexture->UpdateBegin(E_TEXUPDATE_READWRITE);
        pTexture->UpdateMipLevel(0, pitchX, pitchY);

        if (pTexture->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
        {
            destPalette = (unsigned int*)pTexture->UpdatePaletteDeswizzled();
        }
        else
        {
            destPalette = (unsigned int*)pTexture->UpdatePalette();
        }

        memcpy(destPalette, srcPalette,
               pTexture->m_textureDef.paletteSize * ((unsigned int)pTexture->m_textureDef.bitsPerPaletteEntry >> 3));
        pTexture->UpdateEnd();
        PostUpdateEnd(pTexture, bSrcTextureSwizzled);
    }

    return pTexture;
}

bool TextureUtils::CopyTexture32To8(ETexture* pSrc, ETexture* pDest)
{
    ERTQuantize4D* pQuantizer;
    int pitchX;
    int pitchY;
    unsigned int x;
    unsigned int y;
    unsigned char colorArray[4];
    unsigned int color;
    unsigned int* palette;

    if (pSrc == NULL || pDest == NULL)
    {
        return false;
    }
    if (pSrc->m_textureDef.imageFormat == E_TEX_XBOX_DXT3 || pDest->m_textureDef.imageFormat == E_TEX_XBOX_DXT3)
    {
        return false;
    }
    if (pSrc->m_textureDef.bitsPerImagePixel != 32 || pDest->m_textureDef.bitsPerImagePixel != 8)
    {
        return false;
    }

    pQuantizer = new ERTQuantize4D;
    if (!pQuantizer->Init(255, pDest->m_textureDef.xsize << 9, NULL, NULL, true))
    {
        delete pQuantizer;
        return false;
    }

    unsigned int srcWidth = pSrc->GetXSize();
    unsigned int destWidth = pDest->GetXSize();
    unsigned int srcHeight = pSrc->GetYSize();
    unsigned int destHeight = pDest->GetYSize();
    if (srcWidth != destWidth || srcHeight != destHeight)
    {
        delete pQuantizer;
        return false;
    }

    bool bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    pSrc->UpdateBegin(E_TEXUPDATE_READONLY);
    unsigned int* srcPixels = (unsigned int*)pSrc->UpdateMipLevel(0, pitchX, pitchY);
    for (y = 0; y < srcHeight; y++)
    {
        for (x = 0; x < srcWidth; x++)
        {
            color = srcPixels[y * srcWidth + x];
            ColorToArray32(color, colorArray);
            pQuantizer->AddPixel(colorArray);
        }
    }
    pQuantizer->Compute();

    bool bDestTextureSwizzled = PrepareTextureForUpdateBegin(pDest);
    pDest->UpdateBegin(E_TEXUPDATE_DISCARD);
    unsigned char* destPixels = (unsigned char*)pDest->UpdateMipLevel(0, pitchX, pitchY);
    if (pDest->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
    {
        palette = (unsigned int*)pDest->UpdatePaletteDeswizzled();
    }
    else
    {
        palette = (unsigned int*)pDest->UpdatePalette();
    }

    unsigned int paletteSize = pQuantizer->GetPaletteSize();
    for (y = 0; y < paletteSize; y++)
    {
        pQuantizer->GetPaletteEntry(y, colorArray);
        ArrayToColor32(colorArray, &palette[y]);
    }

    for (y = 0; y < destHeight; y++)
    {
        for (x = 0; x < srcWidth; x++)
        {
            color = srcPixels[y * srcWidth + x];
            ColorToArray32(color, colorArray);
            destPixels[y * destWidth + x] = pQuantizer->GetClosestColor(colorArray);
        }
    }

    pDest->UpdateEnd();
    PostUpdateEnd(pDest, bDestTextureSwizzled);
    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
    delete pQuantizer;
    return true;
}

bool TextureUtils::CopyTexture8To32(ETexture* pSrc, ETexture* pDest, float* pTintColor)
{
    bool bSrcTextureSwizzled;
    int pitchX;
    int pitchY;
    unsigned int y;
    unsigned int color;

    if (pSrc == NULL || pDest == NULL)
    {
        return false;
    }
    if (pSrc->m_textureDef.imageFormat == E_TEX_XBOX_DXT3 || pDest->m_textureDef.imageFormat == E_TEX_XBOX_DXT3)
    {
        return false;
    }
    if (pSrc->m_textureDef.bitsPerImagePixel != 8 || pDest->m_textureDef.bitsPerImagePixel != 32)
    {
        return false;
    }

    bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    bool bDestTextureSwizzled = PrepareTextureForUpdateBegin(pDest);
    unsigned int destWidth = pDest->m_textureDef.xsize;

    pSrc->UpdateBegin(E_TEXUPDATE_READONLY);
    unsigned char* srcPixels = (unsigned char*)pSrc->UpdateMipLevel(0, pitchX, pitchY);
    unsigned int* palette;
    if (pSrc->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
    {
        palette = (unsigned int*)pSrc->UpdatePaletteDeswizzled();
    }
    else
    {
        palette = (unsigned int*)pSrc->UpdatePalette();
    }

    pDest->UpdateBegin(E_TEXUPDATE_DISCARD);
    unsigned int* destPixels = (unsigned int*)pDest->UpdateMipLevel(0, pitchX, pitchY);
    unsigned int srcWidth = pSrc->m_textureDef.xsize;
    unsigned int srcHeight = pSrc->m_textureDef.ysize;

    for (y = 0; y < srcHeight; y++)
    {
        for (unsigned int x = 0; x < srcWidth; x++)
        {
            color = palette[srcPixels[y * srcWidth + x]];
            if (pTintColor != NULL)
            {
                unsigned char colorArray[4];
                ColorToArray32(color, colorArray);
                colorArray[0] = colorArray[0] * pTintColor[0];
                colorArray[1] = colorArray[1] * pTintColor[1];
                colorArray[2] = colorArray[2] * pTintColor[2];
                ArrayToColor32(colorArray, &color);
            }
            destPixels[y * destWidth + x] = color;
        }
    }

    pDest->UpdateEnd();
    PostUpdateEnd(pDest, bDestTextureSwizzled);
    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
    return true;
}

bool TextureUtils::CopyTexture32To32(ETexture* pSrc, ETexture* pDest, float* pTintColor)
{
    bool bSrcTextureSwizzled;
    bool bDestTextureSwizzled;
    int pitchX;
    int pitchY;
    unsigned int x;
    unsigned int srcWidth;

    if (pSrc == NULL || pDest == NULL)
    {
        return false;
    }
    if (pSrc->m_textureDef.imageFormat == E_TEX_XBOX_DXT3 || pDest->m_textureDef.imageFormat == E_TEX_XBOX_DXT3)
    {
        return false;
    }
    if (pSrc->m_textureDef.bitsPerImagePixel != 32 || pDest->m_textureDef.bitsPerImagePixel != 32)
    {
        return false;
    }

    bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    bDestTextureSwizzled = PrepareTextureForUpdateBegin(pDest);
    srcWidth = pSrc->m_textureDef.xsize;
    unsigned int srcHeight = pSrc->m_textureDef.ysize;
    unsigned int destWidth = pDest->m_textureDef.xsize;

    pSrc->UpdateBegin(E_TEXUPDATE_READONLY);
    unsigned int* srcPixels = (unsigned int*)pSrc->UpdateMipLevel(0, pitchX, pitchY);
    pDest->UpdateBegin(E_TEXUPDATE_DISCARD);
    unsigned int* destPixels = (unsigned int*)pDest->UpdateMipLevel(0, pitchX, pitchY);

    if (pTintColor != NULL)
    {
        for (unsigned int y = 0; y < srcHeight; y++)
        {
            for (x = 0; x < srcWidth; x++)
            {
                unsigned int color = srcPixels[y * srcWidth + x];
                unsigned char colorArray[4];
                ColorToArray32(color, colorArray);
                colorArray[0] = colorArray[0] * pTintColor[2];
                colorArray[1] = colorArray[1] * pTintColor[1];
                colorArray[2] = colorArray[2] * pTintColor[0];
                ArrayToColor32(colorArray, &color);
                destPixels[y * destWidth + x] = color;
            }
        }
    }
    else
    {
        for (unsigned int y = 0; y < srcHeight; y++)
        {
            x = y * destWidth;
            memcpy(destPixels + x, srcPixels + y * srcWidth, srcWidth * 4);
        }
    }

    pDest->UpdateEnd();
    PostUpdateEnd(pDest, bDestTextureSwizzled);
    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
    return true;
}

bool TextureUtils::CopyTexture8To8(ETexture* pSrc, ETexture* pDest)
{
    bool bSrcTextureSwizzled;
    bool bDestTextureSwizzled;
    int pitchX;
    int pitchY;
    unsigned int y;
    unsigned int srcWidth;

    if (pSrc == NULL || pDest == NULL)
    {
        return false;
    }
    if (pSrc->m_textureDef.imageFormat == E_TEX_XBOX_DXT3 || pDest->m_textureDef.imageFormat == E_TEX_XBOX_DXT3)
    {
        return false;
    }
    if (pSrc->m_textureDef.bitsPerImagePixel != 8 || pDest->m_textureDef.bitsPerImagePixel != 8)
    {
        return false;
    }

    bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    bDestTextureSwizzled = PrepareTextureForUpdateBegin(pDest);
    srcWidth = pSrc->m_textureDef.xsize;
    unsigned int srcHeight = pSrc->m_textureDef.ysize;
    unsigned int destWidth = pDest->m_textureDef.xsize;

    pSrc->UpdateBegin(E_TEXUPDATE_READONLY);
    unsigned int* srcPixels = (unsigned int*)pSrc->UpdateMipLevel(0, pitchX, pitchY);
    pDest->UpdateBegin(E_TEXUPDATE_DISCARD);
    unsigned int* destPixels = (unsigned int*)pDest->UpdateMipLevel(0, pitchX, pitchY);
    for (y = 0; y < srcHeight; y++)
    {
        memcpy((unsigned char*)destPixels + y * destWidth, (unsigned char*)srcPixels + y * srcWidth, srcWidth);
    }

    unsigned int* srcPalette;
    unsigned int* destPalette;
    if (pSrc->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
    {
        srcPalette = (unsigned int*)pSrc->UpdatePaletteDeswizzled();
    }
    else
    {
        srcPalette = (unsigned int*)pSrc->UpdatePalette();
    }
    if (pDest->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
    {
        destPalette = (unsigned int*)pDest->UpdatePaletteDeswizzled();
    }
    else
    {
        destPalette = (unsigned int*)pDest->UpdatePalette();
    }
    memcpy(destPalette, srcPalette,
           pSrc->m_textureDef.paletteSize * ((unsigned int)pSrc->m_textureDef.bitsPerPaletteEntry >> 3));

    pDest->UpdateEnd();
    PostUpdateEnd(pDest, bDestTextureSwizzled);
    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
    return true;
}

bool TextureUtils::CopyTexture32To32Half(ETexture* pSrc,
                                         ETexture* pDest,
                                         unsigned char nAlphaThreshold,
                                         unsigned int nReplacementColor)
{
    bool bSrcTextureSwizzled;
    int pitchX;
    int pitchY;
    unsigned int srcHeight;
    unsigned int destWidth;

    if (pSrc == NULL || pDest == NULL)
    {
        return false;
    }
    if (pSrc->m_textureDef.imageFormat == E_TEX_XBOX_DXT3 || pDest->m_textureDef.imageFormat == E_TEX_XBOX_DXT3)
    {
        return false;
    }
    if (pSrc->m_textureDef.bitsPerImagePixel != 32 || pDest->m_textureDef.bitsPerImagePixel != 32)
    {
        return false;
    }
    if (pSrc->m_textureDef.xsize != (unsigned int)(pDest->m_textureDef.xsize * 2) ||
        pSrc->m_textureDef.ysize != (unsigned int)(pDest->m_textureDef.ysize * 2))
    {
        return false;
    }

    bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    bool bDestTextureSwizzled = PrepareTextureForUpdateBegin(pDest);
    unsigned int index = 0;
    srcHeight = pSrc->m_textureDef.ysize;
    destWidth = pDest->m_textureDef.xsize;
    unsigned int destHeight = pDest->m_textureDef.ysize;

    pSrc->UpdateBegin(E_TEXUPDATE_READONLY);
    pDest->UpdateBegin(E_TEXUPDATE_DISCARD);
    unsigned int* largePixels = (unsigned int*)pSrc->UpdateMipLevel(0, pitchX, pitchY);
    unsigned int* smallPixels = (unsigned int*)pDest->UpdateMipLevel(0, pitchX, pitchY);

    for (unsigned int j = 0; j < destHeight; j++)
    {
        // POTENTIAL RETAIL BUG: uses height as pitch
        unsigned int* row1 = GetRow(largePixels, j * 2, srcHeight);
        unsigned int* row2 = GetNextRow(largePixels, j * 2, srcHeight);
        for (unsigned int i = 0; i < destWidth; i++)
        {
            unsigned int newPixel = AveragePixels(row1, row2, i * 2);
            if ((newPixel & 0xFF) < nAlphaThreshold)
            {
                newPixel = nReplacementColor;
            }
            smallPixels[index++] = newPixel;
        }
    }

    pDest->UpdateEnd();
    PostUpdateEnd(pDest, bDestTextureSwizzled);
    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
    return true;
}

void TextureUtils::VerticalFlip(ETexture* pSrc)
{
    if (pSrc == NULL)
    {
        return;
    }

    bool bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    int pitchX;
    int pitchY;
    pSrc->UpdateBegin(E_TEXUPDATE_READWRITE);
    unsigned char* pixels = (unsigned char*)pSrc->UpdateMipLevel(0, pitchX, pitchY);

    unsigned int rowSize = (unsigned int)(pSrc->m_textureDef.xsize * pSrc->m_textureDef.bitsPerImagePixel) >> 3;
    unsigned char* rowSwap = (unsigned char*)MainHeap()->MallocWrapper(rowSize, 0);
    unsigned char* row1 = pixels;
    unsigned char* row2 = pixels + rowSize * (pSrc->m_textureDef.ysize - 1);
    int rowCount = (unsigned int)pSrc->m_textureDef.ysize >> 1;
    while (rowCount-- != 0)
    {
        memcpy(rowSwap, row1, rowSize);
        memcpy(row1, row2, rowSize);
        memcpy(row2, rowSwap, rowSize);
        row1 += rowSize;
        row2 -= rowSize;
    }

    MainHeap()->Free(rowSwap);
    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
}

void TextureUtils::MakeTextureSepiaTone(ETexture* pSrc)
{
    if (pSrc == NULL)
    {
        return;
    }

    bool bSrcTextureSwizzled = PrepareTextureForUpdateBegin(pSrc);
    int pitchX;
    int pitchY;
    pSrc->UpdateBegin(E_TEXUPDATE_READWRITE);
    void* rawPixels = pSrc->UpdateMipLevel(0, pitchX, pitchY);

    unsigned int* origPixels32 = (unsigned int*)rawPixels;
    unsigned short* origPixels16 = (unsigned short*)rawPixels;
    unsigned char* origPixels8 = (unsigned char*)rawPixels;
    unsigned char origColorArray[4];
    unsigned char sepiaColorArray[4];
    unsigned int nWidth = pSrc->m_textureDef.xsize;
    unsigned int nHeight = pSrc->m_textureDef.ysize;
    unsigned int nDepth = pSrc->m_textureDef.bitsPerImagePixel;

    for (unsigned int y = 0; y < nHeight; y++)
    {
        for (unsigned int x = 0; x < nWidth; x++)
        {
            unsigned int offset = x + y * nWidth;
            if (nDepth == 8)
            {
                ColorToArray8(origPixels8[offset], origColorArray);
                ConvertColorArrayToSepia(origColorArray, sepiaColorArray);
                origPixels8[offset] = (sepiaColorArray[0] << 6) | (sepiaColorArray[1] << 4) |
                                      (sepiaColorArray[2] << 2) | sepiaColorArray[3];
            }
            else if (nDepth == 16)
            {
                ColorToArray16(origPixels16[offset], origColorArray);
                ConvertColorArrayToSepia(origColorArray, sepiaColorArray);
                origPixels16[offset] = (sepiaColorArray[0] << 12) | (sepiaColorArray[1] << 8) |
                                       (sepiaColorArray[2] << 4) | sepiaColorArray[3];
            }
            else if (nDepth == 32)
            {
                ColorToArray32(origPixels32[offset], origColorArray);
                ConvertColorArrayToSepia(origColorArray, sepiaColorArray);
                ArrayToColor32(sepiaColorArray, &origPixels32[offset]);
            }
        }
    }

    pSrc->UpdateEnd();
    PostUpdateEnd(pSrc, bSrcTextureSwizzled);
}

static const int kSepiaRedIncrease = 49;
static const int kSepiaGreenDecrease = 14;
static const int kSepiaBlueDecrease = 56;

void TextureUtils::ConvertColorArrayToSepia(const unsigned char* in, unsigned char* out)
{
    unsigned char tVal = (unsigned char)(0.299 * in[0] + 0.587 * in[1] + 0.114 * in[2]);
    out[0] = tVal > 255 - kSepiaRedIncrease ? 255 : tVal + kSepiaRedIncrease;
    out[1] = tVal < kSepiaGreenDecrease ? 0 : tVal - kSepiaGreenDecrease;
    out[2] = tVal < kSepiaBlueDecrease ? 0 : tVal - kSepiaBlueDecrease;
    out[3] = in[3];
}

bool TextureUtils::PrepareTextureForUpdateBegin(ETexture* pTexture)
{
    if (pTexture == NULL)
    {
        return false;
    }

    bool bSwizzled = false;
    if (pTexture->m_textureDef.flags & E_TEXDEF_SWIZZLED)
    {
        bSwizzled = true;
        pTexture->ClearSwizzleFlag();
    }
    return bSwizzled;
}

void TextureUtils::PostUpdateEnd(ETexture* pTexture, bool bSwizzled)
{
    if (pTexture != NULL && bSwizzled)
    {
        pTexture->SetSwizzleFlag();
    }
}

unsigned int TextureUtils::BlendPixels32(unsigned int oldPixel, unsigned int newPixel, bool keepAlpha)
{
    unsigned char alpha = GetAlpha(newPixel);
    switch (alpha)
    {
        case 0:
            return oldPixel;
        case 255:
            return newPixel;
    }

    unsigned int newTemp = alpha * (newPixel >> 24);
    unsigned int oldTemp = (oldPixel >> 24) * (255 - alpha);
    unsigned int blendTemp = (newTemp + oldTemp) / 255;
    unsigned char red = blendTemp;

    newTemp = alpha * ((newPixel >> 16) & 0xFF);
    oldTemp = ((oldPixel >> 16) & 0xFF) * (255 - alpha);
    blendTemp = (newTemp + oldTemp) / 255;
    unsigned char green = blendTemp;

    newTemp = alpha * ((newPixel >> 8) & 0xFF);
    oldTemp = ((oldPixel >> 8) & 0xFF) * (255 - alpha);
    blendTemp = (newTemp + oldTemp) / 255;
    unsigned char blue = blendTemp;

    if (keepAlpha)
    {
        newTemp = alpha | (blue << 8) | (green << 16) | (red << 24);
    }
    else
    {
        newTemp = (red << 24) | (green << 16) | (blue << 8) | 0xFF;
    }
    return newTemp;
}
