#include "common/engine/ps2/e_ps2texture.h"
#include <eekernel.h>
#include <eestruct.h>
#include <math.h>
#include <string.h>
#include "common/base/core/e_vec4.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2rc.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/ps2/e_ps2swizzle.h"
#include "common/engine/utility/e_misc.h"

static const int kMaxTextureSize = 0x40000;
static const int kMinTextureSize = 256;
static const int kLargeImageSize = 2048;
static const int kDataAlignment = 16;
static const int kLargeImageAlignment = 128;
static const int kMinMipMapSize = 8;
static const int kLargestMipMapSize = 256;
static const int kPaletteHalfRow = 8;
static const int kMagFilterShift = 5;
static const int kMinFilterShift = 6;
static const int kClampTShift = 2;

EPs2Texture* EPs2Texture::s_pPending;

static inline int BitsToBytes(int bits) { return (bits + 7) / 8; }

static inline int BytesToQuadwords(int bytes) { return bytes >> 4; }

static inline int GetBufferWidth(int width) { return (width + kPixelsPerBufferWidth - 1) / kPixelsPerBufferWidth; }

EPs2Texture::EPs2Texture()
{
    m_pNextPending = (EPs2Texture*)kLiveObjectSig;
    m_pImageData = NULL;
    m_pPaletteData = NULL;
    m_uploadSize = 0;
    m_totalSize = 0;
    m_imageBlock = 0;
    m_paletteBlock = 0;
    m_tex0 = 0;
    m_pNextToSend = NULL;
    m_textureBatch = 0;
}

EPs2Texture::~EPs2Texture() { FreeData(); }

void EPs2Texture::FreeData()
{
    if (m_textureDef.pfnFree)
    {
        m_textureDef.pfnFree(m_pPaletteData);
        m_textureDef.pfnFree(m_pImageData);
    }
    else
    {
        _textureman.Free(m_pPaletteData);
        _textureman.Free(m_pImageData);
    }
    m_pPaletteData = NULL;
    m_pImageData = NULL;
    m_totalSize = 0;
    m_uploadSize = 0;
}

void EPs2Texture::SetDepthAlpha(bool enable)
{
    int bufferWidth = _ps2Gfx.GetScreenXSize() / kPixelsPerBufferWidth;
    m_needsUpload = enable;
    m_hasPalette = enable;
    if (enable)
    {
        m_tex0 = SCE_GS_SET_TEX0(0, bufferWidth, SCE_GS_PSMT8H, kFrameBufferTextureLog2Size,
                                 kFrameBufferTextureLog2Size, 1, SCE_GS_DECAL, 0, SCE_GS_PSMCT32, 0, 0, 0);
    }
    else
    {
        m_tex0 = SCE_GS_SET_TEX0(0, bufferWidth, SCE_GS_PSMCT32, kFrameBufferTextureLog2Size,
                                 kFrameBufferTextureLog2Size, 1, SCE_GS_MODULATE, 0, SCE_GS_PSMCT32, 0, 0, 0);
    }
}

static inline bool FitToPage(int& width, int& height, int bitsPerPixel)
{
    int oldWidth = width;
    int oldHeight = height;
    if (oldWidth == oldHeight)
    {
        return true;
    }
    if (oldWidth == oldHeight * 2)
    {
        return true;
    }

    int pageWidth;
    int pageHeight;
    switch (bitsPerPixel)
    {
        case 4:
            pageWidth = kPageWidth4Bit;
            pageHeight = kPageHeight4Bit;
            break;
        case 8:
            pageWidth = kPageWidth8Bit;
            pageHeight = kPageHeight8Bit;
            break;
        case 16:
            pageWidth = 64;
            pageHeight = 64;
            break;
        case 24:
        case 32:
            pageWidth = 64;
            pageHeight = 32;
            break;
        default:
            return true;
    }

    if (oldWidth >= pageWidth && oldHeight >= pageHeight)
    {
        return true;
    }

    int square = oldWidth > oldHeight ? oldWidth : oldHeight;
    int newWidth = oldWidth > pageWidth ? oldWidth : pageWidth;
    int newHeight = oldHeight > pageHeight ? oldHeight : pageHeight;
    if (square * square < newWidth * newHeight)
    {
        width = square;
        height = square;
    }
    else
    {
        width = newWidth;
        height = newHeight;
    }
    return false;
}

static inline void RaiseTo(int& value, int minimum)
{
    if (value < minimum)
    {
        value = minimum;
    }
}

bool EPs2Texture::GetUploadSize(int& width, int& height, int bitsPerPixel)
{
    switch (bitsPerPixel)
    {
        case 4:
            RaiseTo(width, 16);
            break;
        case 8:
            RaiseTo(width, 8);
            break;
        case 16:
            RaiseTo(width, 8);
            break;
        case 24:
        case 32:
            RaiseTo(width, 4);
            break;
    }
    return FitToPage(width, height, bitsPerPixel);
}

bool EPs2Texture::GetVramSize(int& width, int& height, int bitsPerPixel)
{
    switch (bitsPerPixel)
    {
        case 4:
            RaiseTo(width, 32);
            break;
        case 8:
            RaiseTo(width, 16);
            break;
        case 16:
            RaiseTo(width, 64);
            break;
        case 24:
        case 32:
            RaiseTo(width, 8);
            break;
    }
    return FitToPage(width, height, bitsPerPixel);
}

static inline void SetPaletteColor(unsigned char* pEntry, const EVec4& color)
{
    pEntry[0] = (int)(color.x * EPs2Texture::kFullColor);
    pEntry[1] = (int)(color.y * EPs2Texture::kFullColor);
    pEntry[2] = (int)(color.z * EPs2Texture::kFullColor);
}

void EPs2Texture::CreateAlphaRamp(const EVec4& color, float opacity, float depth)
{
    unsigned char* pPalette = (unsigned char*)UpdatePalette();
    if (!pPalette)
    {
        AllocPalette(8, 32, kPaletteSize8Bit);
        pPalette = (unsigned char*)UpdatePalette();
    }

    int numRampEntries = (int)((1.0f - depth) * kMaxAlpha);
    int i;
    for (i = 0; i < numRampEntries; i++)
    {
        unsigned char* pEntry = pPalette + i * 4;
        SetPaletteColor(pEntry, color);
        float falloff = 1.0f - (float)i / numRampEntries;
        falloff = 1.0f - powf(2.0f, falloff * -8.0f);
        float maxAlpha = opacity * kMaxAlpha;
        int alpha = kMaxAlpha - (int)(falloff * maxAlpha);
        pEntry[3] = alpha;
    }
    for (i = numRampEntries; i < kPaletteSize8Bit; i++)
    {
        unsigned char* pEntry = pPalette + i * 4;
        SetPaletteColor(pEntry, color);
        pEntry[3] = kMaxAlpha;
    }

    SwizzlePalette((unsigned int*)m_pPaletteData);
}

int EPs2Texture::AllocPalette(int bitsPerImagePixel, int bitsPerEntry, int numEntries)
{
    int size = numEntries * bitsPerEntry / 8;
    m_pPaletteData = NULL;
    if (size)
    {
        m_pPaletteData = (unsigned char*)_textureman.Alloc(size, kDataAlignment);
        if (!m_pPaletteData)
        {
            return 0;
        }
        memset(m_pPaletteData, 0, size);
    }

    int width;
    int height;
    if (bitsPerImagePixel == 8)
    {
        width = 16;
        height = 16;
    }
    else
    {
        width = 8;
        height = 2;
    }

    m_paletteTransfer.width = width;
    m_paletteTransfer.height = height;
    m_paletteTransfer.bufferWidth = GetBufferWidth(width);
    m_paletteTransfer.numQuadwords = BytesToQuadwords(width * height * (bitsPerEntry / 8));
    m_paletteTransfer.pixelFormat = SCE_GS_PSMCT32;
    m_pPaletteTransferData = m_pPaletteData;
    m_totalSize += size;
    m_numBlocks += kPaletteBlocks;
    return size;
}

bool EPs2Texture::InitClass() { return true; }

inline void EPs2Texture::SetupImageTransfer(int width, int height, int size)
{
    int psm = GetImagePsm();
    int bitsPerPixel = m_textureDef.bitsPerImagePixel;
    if (m_uploadAs32Bit && (bitsPerPixel == 4 || bitsPerPixel == 8))
    {
        width /= 2;
        if (bitsPerPixel == 4)
        {
            height /= 2;
        }
        psm = SCE_GS_PSMCT32;
        bitsPerPixel = 32;
    }

    int bufferWidth = GetBufferWidth(width);
    if (bitsPerPixel == 8 && bufferWidth < 2)
    {
        bufferWidth = 2;
    }
    m_imageTransfer.width = width;
    m_imageTransfer.height = height;
    m_imageTransfer.bufferWidth = bufferWidth;
    m_imageTransfer.numQuadwords = BytesToQuadwords(size);
    m_imageTransfer.pixelFormat = psm;
}

static inline void LimitTextureSize(int& size)
{
    if (size > kMaxTextureSize)
    {
        size = kMaxTextureSize;
    }
}

bool EPs2Texture::Create(const ETextureDef& td)
{
    FreeData();
    if (!ETexture::Create(td))
    {
        return false;
    }

    if (m_textureDef.flags & E_TEXDEF_RENDER_TARGET)
    {
        m_vramSize = 0;
        m_uploadSize = 0;
        m_pImageData = NULL;
        m_uploadAs32Bit = false;
    }
    else
    {
        int width = m_textureDef.xsize;
        int height = m_textureDef.ysize;
        GetUploadSize(width, height, m_textureDef.bitsPerImagePixel);

        int bitsPerPixel = m_textureDef.bitsPerImagePixel;
        switch (bitsPerPixel)
        {
            case 4:
            case 8:
            case 16:
            case 24:
            case 32:
                break;
            default:
                return false;
        }

        int originalWidth = m_textureDef.xsize;
        int originalHeight = m_textureDef.ysize;
        int vramWidth = originalWidth;
        int vramHeight = originalHeight;
        GetVramSize(vramWidth, vramHeight, bitsPerPixel);
        int vramBytes = vramHeight * BitsToBytes(vramWidth * bitsPerPixel);
        if (vramBytes < kMinTextureSize)
        {
            vramBytes = kMinTextureSize;
        }

        int uploadWidth = originalWidth;
        int uploadHeight = originalHeight;
        GetUploadSize(uploadWidth, uploadHeight, bitsPerPixel);
        int uploadBytes = uploadHeight * BitsToBytes(uploadWidth * bitsPerPixel);
        if (vramBytes > kMaxTextureSize)
        {
            return false;
        }
        int vramSize = vramBytes;
        LimitTextureSize(vramSize);
        int uploadSize = uploadBytes;
        LimitTextureSize(uploadSize);

        m_uploadAs32Bit = false;
        if (bitsPerPixel == 8 || bitsPerPixel == 4)
        {
            if (!(td.flags & E_TEXDEF_KEEP_COPY))
            {
                if (uploadWidth >= kPageWidth8Bit && uploadHeight >= kPageHeight8Bit)
                {
                    m_uploadAs32Bit = true;
                }
                if (bitsPerPixel == 4)
                {
                    m_uploadAs32Bit = false;
                }
            }
        }

        m_vramSize = vramSize;
        m_textureDef.mipMapLevels = 1;
        if (uploadSize)
        {
            if (m_textureDef.pfnAllocAlign)
            {
                m_pImageData = (unsigned char*)m_textureDef.pfnAllocAlign(uploadSize, kLargeImageAlignment);
            }
            else if (uploadSize > kLargeImageSize)
            {
                m_pImageData = (unsigned char*)_textureman.Alloc(uploadSize, kLargeImageAlignment);
            }
            else
            {
                m_pImageData = (unsigned char*)_textureman.Alloc(uploadSize, kDataAlignment);
            }
            if (!m_pImageData)
            {
                return false;
            }
            if (!m_textureDef.pfnAllocAlign)
            {
                memset(m_pImageData, 0, uploadSize);
            }
        }
        m_uploadSize = uploadSize;

        SetupImageTransfer(uploadWidth, uploadHeight, uploadSize);
    }

    int bufferWidth = GetBufferWidth(m_textureDef.xsize);
    if (bufferWidth < 2 && m_textureDef.bitsPerImagePixel == 8)
    {
        bufferWidth = 2;
    }
    int log2Width = log2down(m_textureDef.xsize);
    int log2Height = log2down(m_textureDef.ysize);
    int imagePsm = GetImagePsm();
    int palettePsm = GetPalettePsm();
    m_tex0 =
        SCE_GS_SET_TEX0(0, bufferWidth, imagePsm, log2Width, log2Height, 1, SCE_GS_MODULATE, 0, palettePsm, 0, 0, 0);
    m_bufferWidth = bufferWidth;
    m_log2Width = log2Width;
    m_log2Height = log2Height;
    m_hasPalette = m_textureDef.paletteFormat != E_TEX_PALETTE_NONE;
    bool linearFilter = !(m_textureDef.flags & E_TEXDEF_POINT_FILTER);
    bool clampS = !(m_textureDef.flags & E_TEXDEF_TILE_S);
    bool clampT = !(m_textureDef.flags & E_TEXDEF_TILE_T);
    m_filter = (linearFilter << kMagFilterShift) | (SCE_GS_LINEAR << kMinFilterShift);
    m_clamp = (clampT << kClampTShift) | clampS;
    m_needsUpload = !(m_textureDef.flags & E_TEXDEF_RENDER_TARGET);
    m_canMipMap = !(m_textureDef.flags & E_TEXDEF_RENDER_TARGET) && m_textureDef.xsize <= kLargestMipMapSize &&
                  m_textureDef.ysize <= kLargestMipMapSize && m_textureDef.xsize > kMinMipMapSize &&
                  m_textureDef.ysize > kMinMipMapSize;
    m_totalSize = m_uploadSize;
    m_numBlocks = (unsigned int)m_vramSize / EPs2VramManager::kBlockSize;
    if (m_hasPalette)
    {
        AllocPalette(m_textureDef.bitsPerImagePixel, m_textureDef.bitsPerPaletteEntry, m_textureDef.paletteSize);
    }
    return true;
}

int EPs2Texture::GetImagePsm()
{
    switch (m_textureDef.imageFormat)
    {
        case E_TEX_IMAGE_PAL:
            switch (m_textureDef.bitsPerImagePixel)
            {
                case 4:
                    return SCE_GS_PSMT4;
                case 8:
                    return SCE_GS_PSMT8;
            }
            return SCE_GS_PSMCT32;
        case E_TEX_IMAGE_RGBA:
            switch (m_textureDef.bitsPerImagePixel)
            {
                case 16:
                    return SCE_GS_PSMCT16S;
                case 24:
                    return SCE_GS_PSMCT24;
                case 32:
                    return SCE_GS_PSMCT32;
            }
            return SCE_GS_PSMCT32;
        case E_TEX_IMAGE_ZBUFFER:
            return SCE_GS_PSMZ24;
    }
    return SCE_GS_PSMCT32;
}

int EPs2Texture::GetPalettePsm()
{
    switch (m_textureDef.paletteFormat)
    {
        case E_TEX_PALETTE_NONE:
            return SCE_GS_PSMCT32;
        case E_TEX_PALETTE_RGBA32:
            switch (m_textureDef.bitsPerPaletteEntry)
            {
                case 32:
                    return SCE_GS_PSMCT32;
                case 16:
                    return SCE_GS_PSMCT16;
            }
            return SCE_GS_PSMCT32;
    }
    return SCE_GS_PSMCT32;
}

void EPs2Texture::SetVramAddress(unsigned int block, int width, int height)
{
    m_paletteBlock = 0;
    m_imageBlock = block;

    int log2Width = log2down(width);
    int log2Height = log2down(height);
    int imagePsm = GetImagePsm();
    int palettePsm = GetPalettePsm();
    m_tex0 = SCE_GS_SET_TEX0(0, GetBufferWidth(width), imagePsm, log2Width, log2Height, 1, SCE_GS_MODULATE, 0,
                             palettePsm, 0, 0, 0);
}

void EPs2Texture::SetFrameBufferAddress(unsigned int block, int width, int height)
{
    m_imageBlock = block;
    m_paletteBlock = 0;

    int imagePsm = GetImagePsm();
    int palettePsm = GetPalettePsm();
    m_tex0 = SCE_GS_SET_TEX0(0, GetBufferWidth(width), imagePsm, kFrameBufferTextureLog2Size,
                             kFrameBufferTextureLog2Size, 1, SCE_GS_MODULATE, 0, palettePsm, 0, 0, 0);
}

void EPs2Texture::PrepareImage()
{
    if (m_uploadAs32Bit)
    {
        unsigned char* pCopy;
        if (m_textureDef.pfnAllocAlign)
        {
            pCopy = (unsigned char*)m_textureDef.pfnAllocAlign(m_uploadSize, kDataAlignment);
        }
        else
        {
            pCopy = (unsigned char*)MainHeap()->MallocWrapper(m_uploadSize, 0);
        }

        unsigned char* pImageData = m_pImageData;
        if (m_uploadAs32Bit)
        {
            memcpy(pCopy, pImageData, m_imageTransfer.numQuadwords * 16);
            if (m_textureDef.bitsPerImagePixel == 8)
            {
                Swizzle8BitTo32Bit(m_imageTransfer.width * 2, m_imageTransfer.height, pCopy, pImageData);
            }
            else
            {
                Swizzle4BitTo32Bit(m_imageTransfer.width * 2, m_imageTransfer.height * 2, pCopy, pImageData);
            }
        }

        if (m_textureDef.pfnFree)
        {
            m_textureDef.pfnFree(pCopy);
        }
        else
        {
            MainHeap()->Free(pCopy);
        }
    }

    SyncDCache(m_pImageData, m_pImageData + m_uploadSize - 1);
    if (m_textureDef.imageFormat == E_TEX_IMAGE_PAL && m_textureDef.bitsPerImagePixel == 8 &&
        m_textureDef.bitsPerPaletteEntry == 32)
    {
        SwizzlePalette((unsigned int*)m_pPaletteData);
    }
}

void EPs2Texture::SwizzlePalette(unsigned int* pPalette)
{
    for (int i = 0; i < kPaletteSize8Bit; i += 4 * kPaletteHalfRow)
    {
        for (int j = 0; j < kPaletteHalfRow; j++)
        {
            unsigned int entry = pPalette[i + j + kPaletteHalfRow];
            pPalette[i + j + kPaletteHalfRow] = pPalette[i + j + 2 * kPaletteHalfRow];
            pPalette[i + j + 2 * kPaletteHalfRow] = entry;
        }
    }
    SyncDCache(pPalette, (unsigned char*)pPalette + kPaletteSize8Bit * sizeof(unsigned int) - 1);
}

bool EPs2Texture::UpdateBegin(ETextureUpdateType type)
{
    m_updateType = type;
    if (m_textureDef.imageFormat == E_TEX_IMAGE_PAL && m_textureDef.bitsPerImagePixel == 8 &&
        m_textureDef.bitsPerPaletteEntry == 32)
    {
        SwizzlePalette((unsigned int*)m_pPaletteData);
    }
    return true;
}

void* EPs2Texture::UpdateMipLevel(int level, int& width, int& height)
{
    unsigned char* pImageData = m_pImageData;
    width = m_textureDef.xsize;
    height = m_textureDef.ysize;
    for (int i = 0; i < level; i++)
    {
        width >>= 1;
        height >>= 1;
    }

    GetUploadSize(width, height, m_textureDef.bitsPerImagePixel);
    width = BitsToBytes(width * m_textureDef.bitsPerImagePixel);
    return pImageData;
}

void* EPs2Texture::UpdatePalette() { return m_pPaletteData; }

static inline void ClampAlpha(unsigned char* pColors, int numColors)
{
    for (; numColors > 0; numColors--)
    {
        if (pColors[3] > EPs2Texture::kMaxAlpha)
        {
            pColors[3] = EPs2Texture::kMaxAlpha;
        }
        pColors += 4;
    }
}

void EPs2Texture::UpdateEnd()
{
    if ((m_textureDef.bitsPerImagePixel == 8 || m_textureDef.bitsPerImagePixel == 4) &&
        m_textureDef.imageFormat == E_TEX_IMAGE_PAL && m_textureDef.bitsPerPaletteEntry == 32)
    {
        if (m_textureDef.bitsPerImagePixel == 8)
        {
            ClampAlpha(m_pPaletteData, kPaletteSize8Bit);
        }
        else if (m_textureDef.bitsPerImagePixel == 4)
        {
            ClampAlpha(m_pPaletteData, kPaletteSize4Bit);
        }

        if (m_updateType == E_TEXUPDATE_PALETTE || m_updateType == E_TEXUPDATE_READONLY)
        {
            if (m_textureDef.bitsPerImagePixel == 8)
            {
                SwizzlePalette((unsigned int*)m_pPaletteData);
            }
        }
        else
        {
            PrepareImage();
        }
    }
    else if (m_updateType != E_TEXUPDATE_READONLY)
    {
        if (m_textureDef.bitsPerImagePixel == 32)
        {
            ClampAlpha(m_pImageData, m_imageTransfer.width * m_imageTransfer.height);
        }
        PrepareImage();
    }
    Invalidate();
}

void EPs2Texture::Release()
{
    if (_ps2Renderer.m_loadedTextureBatch >= m_textureBatch)
    {
        delete this;
    }
    else
    {
        m_pNextPending = s_pPending;
        s_pPending = this;
    }
}

void EPs2Texture::DeletePendingTextures()
{
    EPs2Texture** ppLink = &s_pPending;
    while (*ppLink)
    {
        EPs2Texture* pTexture = *ppLink;
        if (_ps2Renderer.m_loadedTextureBatch >= pTexture->m_textureBatch)
        {
            *ppLink = pTexture->m_pNextPending;
            delete pTexture;
        }
        else
        {
            ppLink = &pTexture->m_pNextPending;
        }
    }
}

uint64_t EPs2Texture::GetLastPendingBatch()
{
    uint64_t lastBatch = 0;
    for (EPs2Texture* pTexture = s_pPending; pTexture; pTexture = pTexture->m_pNextPending)
    {
        if (lastBatch < pTexture->m_textureBatch)
        {
            lastBatch = pTexture->m_textureBatch;
        }
    }
    return lastBatch;
}

int EPs2Texture::GetDataSize()
{
    if (m_textureDef.flags & E_TEXDEF_RENDER_TARGET)
    {
        return 0;
    }
    return m_totalSize;
}
