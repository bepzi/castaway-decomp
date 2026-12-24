#include "common/engine/graphics/e_texture.h"
#include "common/base/core/e_debug.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_rect.h"
#include "target/game/cas/textureblendinfo.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/simmodel.h"
#include "target/game/cas/simtexturepart.h"
#include "common/engine/utility/textureutils.h"
#include <common/Eastl/1.03.00/include/EASTL/algorithm.h>

#include "target/game/cas/skincompositor.h"
#include "common/base/e_standard_macros.h"

static const unsigned short kDefaultDestSize = 256;

SkinCompositor::SkinCompositor()
{
    m_pBaseTexture = NULL;
    m_pBaseTexturePixels = NULL;
    m_pReflectionMask = NULL;
    m_pFinalTexture = NULL;
    m_nSkinTextureID = 0;
    m_destSize = kDefaultDestSize;
    m_quadrant = 0;
    m_isDestPalettized = false;
    m_bInGame = false;
    Reset(0);
}

SkinCompositor::~SkinCompositor() { Reset(0); }

void SkinCompositor::Reset(unsigned short nDestSize)
{
    if (m_pBaseTexture &&
        (nDestSize == 0 || m_pBaseTexture->GetXSize() != nDestSize || m_pBaseTexture->GetYSize() != nDestSize))
    {
        GFX_SAFE_DESTROY(m_pBaseTexture);
    }

    if (m_pReflectionMask &&
        (nDestSize == 0 ||
         nDestSize * nDestSize != sizeof(m_pReflectionMask))) // POTENTIAL RETAIL BUG: size of the pointer
    {
        SAFE_DELETE_ARR(m_pReflectionMask);
    }
}

void SkinCompositor::CreateSkinQuadrantHiRes(ERTexture* pSimPartsTexture,
                                             unsigned char nQuadrant,
                                             CasSimDescription& simDesc)
{ CreateSkin(pSimPartsTexture, nQuadrant, simDesc, false); }

void SkinCompositor::CreateSkinQuadrantLoRes(ERTexture* pSimPartsTexture,
                                             unsigned char nQuadrant,
                                             CasSimDescription& simDesc)
{ CreateSkin(pSimPartsTexture, nQuadrant, simDesc, true); }

bool SkinCompositor::CreateSkinQuadrantPrecomposited(ERTexture* pSimPartsTexture, unsigned int nResID, bool bHighRes)
{
    if (!pSimPartsTexture || !pSimPartsTexture->m_pTexture || nResID == 0)
    {
        return false;
    }

    if (nResID == pSimPartsTexture->GetResId())
    {
        return true;
    }

    ERTexture* pRTexture = _textureman.AddRef(nResID, NULL, 0);
    if (!pRTexture || !pRTexture->m_pTexture)
    {
        return false; // POTENTIAL RETAIL BUG: missing DelRef
    }

    ETextureDef td;
    SimTexturePart::GetSkinTextureDef(td, bHighRes);
    if (pRTexture->m_pTexture->GetXSize() != td.xsize || pRTexture->m_pTexture->GetYSize() != td.ysize)
    {
        pRTexture->DelRef();
        return false;
    }

    bool bRet = TextureUtils::LoadTexture(nResID, pSimPartsTexture->m_pTexture, NULL);
    pRTexture->DelRef();
    return bRet;
}

void SkinCompositor::CreateSkin(ERTexture* pSimPartsTexture,
                                unsigned char nQuadrant,
                                CasSimDescription& simDesc,
                                bool bInGame)
{
    m_bInGame = bInGame;
    m_pFinalTexture = pSimPartsTexture;
    m_quadrant = nQuadrant;
    InitScratchpadTextures((bInGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS) *
                           SimModelTSC6::kSimPartsMapSize);
    InitSkinTexture();
    LoadAllTextureLayers(simDesc);
    FinalizeSkinTexture();
}

void SkinCompositor::InitScratchpadTextures(unsigned short destSize)
{
    Reset(destSize);

    ETextureDef td;
    td.name = "*skincompositor*";
    td.ysize = destSize;
    td.xsize = destSize;
#if defined(EA_PLATFORM_REVOLUTION)
    td.flags |= E_TEXDEF_SWIZZLED;
#endif
    td.bitsPerImagePixel = 32;
    td.imageFormat = E_TEX_IMAGE_RGBA;

    if (m_pBaseTexture == NULL)
    {
        m_pBaseTexture = _pGfx->CreateTexture(td);
    }

    if (m_pReflectionMask == NULL)
    {
        m_pReflectionMask = new unsigned char[destSize * destSize];
    }
}

void SkinCompositor::InitSkinTexture()
{
    m_destSize =
        (m_bInGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS) * SimModelTSC6::kSimPartsMapSize;
    ETexture* skinTexture = m_pFinalTexture->m_pTexture;
    if (m_destSize == skinTexture->GetXSize())
    {
        E_ASSERT(skinTexture->GetYSize());
    }

    m_isDestPalettized = false;
    if (skinTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE)
    {
        m_isDestPalettized = true;
    }
}

void SkinCompositor::FinalizeSkinTexture()
{
    if (m_isDestPalettized)
    {
        TextureUtils::CopyTexture32To8(m_pBaseTexture, m_pFinalTexture->m_pTexture);
    }
    else
    {
        TextureUtils::CopyTexture32To32(m_pBaseTexture, m_pFinalTexture->m_pTexture, NULL);
    }
}

void SkinCompositor::LoadAllTextureLayers(const CasSimDescription& simDesc)
{
    m_nSkinTextureID = simDesc.GetSkinTextureID((Sim::eSimPartsMapLocation)m_quadrant, m_bInGame);
    int pitchX = 0;
    int pitchY = 0;
    if (m_nSkinTextureID == 0)
    {
        bool bSwizzled = TextureUtils::PrepareTextureForUpdateBegin(m_pBaseTexture);
        m_pBaseTexture->UpdateBegin(E_TEXUPDATE_DISCARD);
        unsigned int* destPixels = (unsigned int*)m_pBaseTexture->UpdateMipLevel(0, pitchX, pitchY);
        memset(destPixels, 0, m_destSize * m_destSize * sizeof(*destPixels));
        m_pBaseTexture->UpdateEnd();
        TextureUtils::PostUpdateEnd(m_pBaseTexture, bSwizzled);
    }
    else
    {
        TextureUtils::LoadTexture(m_nSkinTextureID, m_pBaseTexture, NULL);
    }

    bool bBaseTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(m_pBaseTexture);
    m_pBaseTexture->UpdateBegin(E_TEXUPDATE_READWRITE);
    m_pBaseTexturePixels = (unsigned int*)m_pBaseTexture->UpdateMipLevel(0, pitchX, pitchY);
    memset(m_pReflectionMask, TextureUtils::s_fullAlphaValue, m_destSize * m_destSize);

    TextureBlendInfo textureBlendInfo[Character::kSIM_NUM_MAX_BODY_PARTS_IN_QUADRANT];
    unsigned int nNumTattoos =
        simDesc.GetTattooTextureInfo((Sim::eSimPartsMapLocation)m_quadrant, textureBlendInfo, m_bInGame);
    for (unsigned int i = 0; i < nNumTattoos; i++)
    {
        if (textureBlendInfo[i].nTextureID != 0)
        {
            BlendTexture(textureBlendInfo[i]);
        }
    }

    unsigned int numParts =
        simDesc.GetClothingTextureInfo((Sim::eSimPartsMapLocation)m_quadrant, textureBlendInfo, m_bInGame);
    for (unsigned int i = 0; i < numParts; i++)
    {
        if (textureBlendInfo[i].nTextureID != 0 &&
            textureBlendInfo[i].nTextureID != textureBlendInfo[i].nReflectionMaskID)
        {
            BlendTexture(textureBlendInfo[i]);
        }
    }

    GetFinalReflectionMask();
    m_pBaseTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(m_pBaseTexture, bBaseTextureSwizzled);
    m_pBaseTexturePixels = NULL;
}

void SkinCompositor::BlendTexture(const TextureBlendInfo& textureBlendInfo)
{
    TRect<unsigned short> quadrantRect(textureBlendInfo.destRect);
    ERTexture* blendTexture;
    ERTexture* reflectionMaskTexture;
    unsigned char* reflectionMaskNewPixels;
    unsigned int* reflectionMaskPalette;
    unsigned int baseWidth;
    int pitchX;
    int pitchY;
    unsigned int copyWidth;
    unsigned int copyHeight;
    unsigned int blendWidth;
    unsigned int blendHeight;
    unsigned int x;
    unsigned int baseOffset;
    unsigned char pixelAlphaValue;
    bool bBlendMapIsPalettized;
    bool bReflectionMaskIsPalettized;
    unsigned int blendPixelValue;
    unsigned int basePixelValue;

    quadrantRect.left =
        quadrantRect.left * (m_bInGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS);
    quadrantRect.right =
        quadrantRect.right * (m_bInGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS);
    quadrantRect.top =
        quadrantRect.top * (m_bInGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS);
    quadrantRect.bottom =
        quadrantRect.bottom * (m_bInGame ? gSimPartsMapSizeMultiplier_Game : gSimPartsMapSizeMultiplier_CAS);

    reflectionMaskTexture = NULL;
    reflectionMaskNewPixels = NULL;
    reflectionMaskPalette = NULL;
    baseWidth = m_pBaseTexture->GetXSize();
    copyWidth = quadrantRect.Width();
    copyHeight = quadrantRect.Height();
    blendWidth = 0;
    bBlendMapIsPalettized = false;
    bReflectionMaskIsPalettized = false;
    bool bReflectionMaskTextureSwizzled = false;
    bool bBlendTextureSwizzled = false;
    blendHeight = 0;
    unsigned int reflectionWidth = 0;
    unsigned int reflectionHeight = 0;

    blendTexture = _textureman.AddRef(textureBlendInfo.nTextureID, NULL, 0);
    if (!blendTexture || !blendTexture->m_pTexture)
    {
        return; // POTENTIAL RETAIL BUG: missing DelRef
    }

    if (blendTexture->m_pTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE)
    {
        bBlendMapIsPalettized = true;
    }

    if (blendTexture->m_pTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE)
    {
        bBlendTextureSwizzled = blendTexture->m_pTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE ?
                                    blendTexture->m_pTexture->GetBitsPerImagePixel() == 8 :
                                    false;
    }

    blendWidth = blendTexture->m_pTexture->GetXSize();
    blendHeight = blendTexture->m_pTexture->GetYSize();
    if (copyWidth != blendWidth || copyHeight != blendHeight)
    {
        copyWidth = eastl::min<unsigned int>(quadrantRect.Width(), blendWidth);
        copyHeight = eastl::min<unsigned int>(quadrantRect.Height(), blendHeight);
    }

    if (textureBlendInfo.nReflectionMaskID != 0)
    {
        reflectionMaskTexture = _textureman.AddRef(textureBlendInfo.nReflectionMaskID, NULL, 0);
        if (!reflectionMaskTexture || !reflectionMaskTexture->m_pTexture)
        {
            blendTexture->DelRef();
            return; // POTENTIAL RETAIL BUG: missing DelRef
        }

        if (reflectionMaskTexture->m_pTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE)
        {
            bReflectionMaskIsPalettized = true;
        }

        if (reflectionMaskTexture->m_pTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE)
        {
            bReflectionMaskTextureSwizzled =
                reflectionMaskTexture->m_pTexture->GetPaletteFormat() != E_TEX_PALETTE_NONE ?
                    reflectionMaskTexture->m_pTexture->GetBitsPerImagePixel() == 8 :
                    false;
        }

        reflectionWidth = reflectionMaskTexture->m_pTexture->GetXSize();
        reflectionHeight = reflectionMaskTexture->m_pTexture->GetYSize();
        if (reflectionWidth != blendWidth || reflectionHeight != blendHeight)
        {
            blendTexture->DelRef();
            reflectionMaskTexture->DelRef();
            return;
        }

        if (copyWidth != reflectionWidth || copyHeight != reflectionHeight)
        {
            copyWidth = eastl::min<unsigned int>(copyWidth, reflectionWidth);
            copyHeight = eastl::min<unsigned int>(copyHeight, reflectionHeight);
        }

        bReflectionMaskTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(reflectionMaskTexture->m_pTexture);
        reflectionMaskTexture->m_pTexture->UpdateBegin(E_TEXUPDATE_READONLY);
        reflectionMaskNewPixels = (unsigned char*)reflectionMaskTexture->m_pTexture->UpdateMipLevel(0, pitchX, pitchY);
#if defined(EA_PLATFORM_REVOLUTION)
        if (reflectionMaskTexture->m_pTexture->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
        {
            reflectionMaskPalette = (unsigned int*)reflectionMaskTexture->m_pTexture->UpdatePaletteDeswizzled();
        }
        else
        {
            reflectionMaskPalette = (unsigned int*)reflectionMaskTexture->m_pTexture->UpdatePalette();
        }
#else
        reflectionMaskPalette = (unsigned int*)reflectionMaskTexture->m_pTexture->UpdatePalette();
#endif
    }
    else
    {
        reflectionWidth = eastl::min<unsigned int>(blendWidth, m_destSize);
        reflectionHeight = eastl::min<unsigned int>(blendHeight, m_destSize);
    }

    bBlendTextureSwizzled = TextureUtils::PrepareTextureForUpdateBegin(blendTexture->m_pTexture);
    blendTexture->m_pTexture->UpdateBegin(E_TEXUPDATE_READONLY);
    void* blendPixels = blendTexture->m_pTexture->UpdateMipLevel(0, pitchX, pitchY);

    unsigned int* blendPalette = NULL;
    if (bBlendMapIsPalettized)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (blendTexture->m_pTexture->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
        {
            blendPalette = (unsigned int*)blendTexture->m_pTexture->UpdatePaletteDeswizzled();
        }
        else
        {
            blendPalette = (unsigned int*)blendTexture->m_pTexture->UpdatePalette();
        }
#else
        blendPalette = (unsigned int*)blendTexture->m_pTexture->UpdatePalette();
#endif
    }

    for (unsigned int y = 0; y < copyHeight; y++)
    {
        baseOffset = (y + quadrantRect.top) * baseWidth + quadrantRect.left;
        unsigned int blendOffset = y * blendWidth;
        unsigned int reflectionOffset = y * reflectionWidth;
        for (x = 0; x < copyWidth; x++)
        {
            if (bBlendMapIsPalettized)
            {
                blendPixelValue = blendPalette[((unsigned char*)blendPixels)[blendOffset + x]];
                basePixelValue = m_pBaseTexturePixels[baseOffset + x];
                pixelAlphaValue = TextureUtils::GetAlpha(blendPixelValue);
            }
            else
            {
                blendPixelValue = ((unsigned int*)blendPixels)[blendOffset + x];
                basePixelValue = m_pBaseTexturePixels[baseOffset + x];
                pixelAlphaValue = TextureUtils::GetAlpha(blendPixelValue);
            }

            if (pixelAlphaValue != 0)
            {
                if (m_nSkinTextureID == 0)
                {
                    m_pBaseTexturePixels[baseOffset + x] = blendPixelValue;
                }
                else
                {
                    m_pBaseTexturePixels[baseOffset + x] =
                        TextureUtils::BlendPixels32(basePixelValue, blendPixelValue, false);
                }
            }

            if (textureBlendInfo.nReflectionMaskID != 0)
            {
                if (bReflectionMaskIsPalettized)
                {
                    pixelAlphaValue =
                        TextureUtils::GetAlpha(reflectionMaskPalette[reflectionMaskNewPixels[reflectionOffset + x]]);
                }
                else
                {
                    pixelAlphaValue = TextureUtils::GetAlpha(reflectionMaskNewPixels[reflectionOffset + x]);
                }

                m_pReflectionMask[baseOffset + x] = pixelAlphaValue;
            }
            else if (textureBlendInfo.bIsLayered)
            {
                m_pReflectionMask[baseOffset + x] = TextureUtils::s_fullAlphaValue;
            }
            else
            {
                m_pReflectionMask[baseOffset + x] = pixelAlphaValue;
            }
        }
    }

    if (textureBlendInfo.nReflectionMaskID != 0)
    {
        reflectionMaskTexture->m_pTexture->UpdateEnd();
        TextureUtils::PostUpdateEnd(reflectionMaskTexture->m_pTexture, bReflectionMaskTextureSwizzled);
        reflectionMaskTexture->DelRef();
    }

    blendTexture->m_pTexture->UpdateEnd();
    TextureUtils::PostUpdateEnd(blendTexture->m_pTexture, bBlendTextureSwizzled);
    blendTexture->DelRef();
}

static const unsigned char kReflectionAlphaMask = 0xE0;

void SkinCompositor::GetFinalReflectionMask()
{
    unsigned short x;
    unsigned char colorArray[4];
    for (unsigned short y = 0; y < m_destSize; y++)
    {
        unsigned int offset = y * m_destSize;
        for (x = 0; x < m_destSize; x++)
        {
            TextureUtils::ColorToArray32(m_pBaseTexturePixels[offset + x], colorArray);
            colorArray[3] = m_pReflectionMask[offset + x] & kReflectionAlphaMask;
            TextureUtils::ArrayToColor32(colorArray, &m_pBaseTexturePixels[offset + x]);
        }
    }
}
