#ifndef COMMON_ENGINE_UTILITY_TEXTUREUTILS_H
#define COMMON_ENGINE_UTILITY_TEXTUREUTILS_H

#include "common/engine/graphics/e_texture.h"

// In memory the bytes of a 32-bit pixel are in the order R, G, B, A
enum EPixelChannel
{
#if defined(EA_SYSTEM_BIG_ENDIAN)
    kPixelRedShift = 24,
    kPixelGreenShift = 16,
    kPixelBlueShift = 8,
    kPixelAlphaShift = 0,
#else
    kPixelRedShift = 0,
    kPixelGreenShift = 8,
    kPixelBlueShift = 16,
    kPixelAlphaShift = 24,
#endif

#if defined(EA_PLATFORM_PS2)
    kPixelRedShift1555 = 0,
    kPixelBlueShift1555 = 10,
#else
    kPixelRedShift1555 = 10,
    kPixelBlueShift1555 = 0,
#endif
    kPixelGreenShift1555 = 5,
    kPixelAlphaShift1555 = 15,

    kPixelRedShift16 = kPixelRedShift / 2,
    kPixelGreenShift16 = kPixelGreenShift / 2,
    kPixelBlueShift16 = kPixelBlueShift / 2,
    kPixelAlphaShift16 = kPixelAlphaShift / 2,

    kPixelRedShift8 = kPixelRedShift / 4,
    kPixelGreenShift8 = kPixelGreenShift / 4,
    kPixelBlueShift8 = kPixelBlueShift / 4,
    kPixelAlphaShift8 = kPixelAlphaShift / 4
};

#if defined(EA_SYSTEM_BIG_ENDIAN)
#define PIXEL_RGBA(r, g, b, a) (((r) << 24) | ((g) << 16) | ((b) << 8) | (a))
#else
#define PIXEL_RGBA(r, g, b, a) (((a) << 24) | ((b) << 16) | ((g) << 8) | (r))
#endif

#if defined(EA_PLATFORM_PS2)
#define PIXEL_RGBA_1555(r, g, b, a) (((b) << 10) | ((g) << 5) | (r) | ((a) << 15))
#else
#define PIXEL_RGBA_1555(r, g, b, a) (((r) << 10) | ((g) << 5) | (b) | ((a) << 15))
#endif

#define PIXEL_BYTE(pixel, shift) (((pixel) & (0xFFu << (shift))) >> (shift))
#define PIXEL_RED(pixel) PIXEL_BYTE(pixel, kPixelRedShift)
#define PIXEL_GREEN(pixel) PIXEL_BYTE(pixel, kPixelGreenShift)
#define PIXEL_BLUE(pixel) PIXEL_BYTE(pixel, kPixelBlueShift)
#define PIXEL_ALPHA(pixel) PIXEL_BYTE(pixel, kPixelAlphaShift)

#define PIXEL_5BITS(pixel, shift) ((((pixel) & (0x1F << (shift))) >> (shift)) << 3)
#define PIXEL_RED_1555(pixel) PIXEL_5BITS(pixel, kPixelRedShift1555)
#define PIXEL_GREEN_1555(pixel) PIXEL_5BITS(pixel, kPixelGreenShift1555)
#define PIXEL_BLUE_1555(pixel) PIXEL_5BITS(pixel, kPixelBlueShift1555)

class TextureUtils
{
public:
    static const unsigned char s_fullAlphaValue;

public:
    static unsigned char GetAlpha(unsigned int c) { return PIXEL_ALPHA(c); }

    static void ColorToArray32(unsigned int color, unsigned char* a)
    {
        a[0] = (unsigned char)PIXEL_RED(color);
        a[1] = (unsigned char)PIXEL_GREEN(color);
        a[2] = (unsigned char)PIXEL_BLUE(color);
        a[3] = (unsigned char)PIXEL_ALPHA(color);
    }

    static void ArrayToColor32(const unsigned char* a, unsigned int* out) { *out = PIXEL_RGBA(a[0], a[1], a[2], a[3]); }

    static void ArrayToColor8(const unsigned char* a, unsigned char* out)
    {
        *out = (a[0] << kPixelRedShift8) | (a[1] << kPixelGreenShift8) | (a[2] << kPixelBlueShift8) |
               (a[3] << kPixelAlphaShift8);
    }

    static void ArrayToColor4444(const unsigned char* a, unsigned short* out)
    {
        *out = (a[0] << kPixelRedShift16) | (a[1] << kPixelGreenShift16) | (a[2] << kPixelBlueShift16) |
               (a[3] << kPixelAlphaShift16);
    }

    static void ArrayToColor16(const unsigned char* a, unsigned short* out)
    { *out = PIXEL_RGBA_1555(a[0], a[1], a[2], a[3]); }

    // POTENTIAL RETAIL BUG: the masks are those of a 16-bit texel, two of the channels are always 0
    static void ColorToArray8(unsigned char color, unsigned char* a)
    {
        a[0] = (color & (0xF << kPixelRedShift16)) >> kPixelRedShift8;
        a[1] = (color & (0xF << kPixelGreenShift16)) >> kPixelGreenShift8;
        a[2] = (color & (0xF << kPixelBlueShift16)) >> kPixelBlueShift8;
        a[3] = (color & (0xF << kPixelAlphaShift16)) >> kPixelAlphaShift8;
    }

    static void ColorToArray4444(unsigned short color, unsigned char* a)
    {
        a[0] = (color & (0xF << kPixelRedShift16)) >> kPixelRedShift16;
        a[1] = (color & (0xF << kPixelGreenShift16)) >> kPixelGreenShift16;
        a[2] = (color & (0xF << kPixelBlueShift16)) >> kPixelBlueShift16;
        a[3] = (color & (0xF << kPixelAlphaShift16)) >> kPixelAlphaShift16;
    }

    static unsigned int AveragePixels(unsigned int a, unsigned int b, unsigned int c, unsigned int d)
    {
        return ((PIXEL_BYTE(a, 0) + PIXEL_BYTE(b, 0) + PIXEL_BYTE(c, 0) + PIXEL_BYTE(d, 0)) >> 2) |
               (((PIXEL_BYTE(a, 8) + PIXEL_BYTE(b, 8) + PIXEL_BYTE(c, 8) + PIXEL_BYTE(d, 8)) >> 2) << 8) |
               (((PIXEL_BYTE(a, 16) + PIXEL_BYTE(b, 16) + PIXEL_BYTE(c, 16) + PIXEL_BYTE(d, 16)) >> 2) << 16) |
               (((PIXEL_BYTE(a, 24) + PIXEL_BYTE(b, 24) + PIXEL_BYTE(c, 24) + PIXEL_BYTE(d, 24)) >> 2) << 24);
    }

    static unsigned int* GetRow(unsigned int* pixels, int y, unsigned int pitch) { return pixels + y * pitch; }
    static unsigned int* GetNextRow(unsigned int* pixels, int y, unsigned int pitch)
    { return pixels + (y + 1) * pitch; }

    static unsigned int* GetPalette(ETexture* pTexture)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (pTexture->m_textureDef.imageFormat == E_TEX_NGC_C8_32)
        {
            return (unsigned int*)pTexture->UpdatePaletteDeswizzled();
        }
#endif
        return (unsigned int*)pTexture->UpdatePalette();
    }

    static bool LoadTexture(unsigned int nResID, ETexture* pDest, float* pTintColor);
    static ETexture* CreateTexture8(char* name,
                                    unsigned short ysize,
                                    unsigned short xsize,
                                    const unsigned int* srcPalette);
    static bool CopyTexture32To8(ETexture* pSrc, ETexture* pDest);
    static bool CopyTexture8To32(ETexture* pSrc, ETexture* pDest, float* pTintColor);
    static bool CopyTexture32To32(ETexture* pSrc, ETexture* pDest, float* pTintColor);
    static bool CopyTexture8To8(ETexture* pSrc, ETexture* pDest);
    static bool CopyTexture32To32Half(ETexture* pSrc,
                                      ETexture* pDest,
                                      unsigned char nAlphaThreshold,
                                      unsigned int nReplacementColor);
    static void VerticalFlip(ETexture* pSrc);
    static void MakeTextureSepiaTone(ETexture* pSrc);
    static void ConvertColorArrayToSepia(const unsigned char* in, unsigned char* out);
    static bool PrepareTextureForUpdateBegin(ETexture* pTexture);
    static void PostUpdateEnd(ETexture* pTexture, bool bSwizzled);
    static unsigned int BlendPixels32(unsigned int oldPixel, unsigned int newPixel, bool keepAlpha);
};

#endif
