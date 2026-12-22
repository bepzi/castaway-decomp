#ifndef COMMON_ENGINE_UTILITY_TEXTUREUTILS_H
#define COMMON_ENGINE_UTILITY_TEXTUREUTILS_H

class ETexture;

class TextureUtils
{
public:
    static const unsigned char s_fullAlphaValue;

public:
    static void ColorToArray32(unsigned int color, unsigned char* a)
    {
        a[0] = color >> 24;
        a[1] = color >> 16;
        a[2] = color >> 8;
        a[3] = color;
    }

    static void ArrayToColor32(const unsigned char* a, unsigned int* out)
    { *out = (a[0] << 24) | (a[1] << 16) | (a[2] << 8) | a[3]; }

    static void ArrayToColor16(const unsigned char* a, unsigned short* out)
    { *out = (a[0] << 10) | (a[1] << 5) | a[2] | (a[3] << 15); }

    // RETAIL BUG: the masks do not fit an 8-bit texel: a[0] and a[1] are always 0.
    static void ColorToArray8(unsigned int color, unsigned char* a)
    {
        a[0] = (char)((color >> 6) & 0x3C0);
        a[1] = (color >> 4) & 0xF0;
        a[2] = (color >> 2) & 0x3C;
        a[3] = color & 0xF;
    }

    static void ColorToArray16(unsigned int color, unsigned char* a)
    {
        a[0] = (color >> 12) & 0xF;
        a[1] = (color >> 8) & 0xF;
        a[2] = (color >> 4) & 0xF;
        a[3] = color & 0xF;
    }

    static unsigned char GetAlpha(unsigned int c) { return c & 0xFF; }
    static unsigned int SwapRedBlue(unsigned int c)
    {
        unsigned char alpha = GetAlpha(c);
        return (((c >> 8) & 0xFF) << 24) | (((c >> 16) & 0xFF) << 16) | ((c >> 24) << 8) | alpha;
    }

#ifdef FORCE_WII_MATCH
    typedef volatile unsigned int SourcePixel;
#else
    typedef unsigned int SourcePixel;
#endif

    static unsigned int AveragePixels(SourcePixel* row1, SourcePixel* row2, int x)
    {
        unsigned int d;
        unsigned int c;
        unsigned int b;
        unsigned int a;
        c = row2[x];
        a = row1[x];
        d = row2[x + 1];
        b = row1[x + 1];
        return (((a & 0xFF) + (b & 0xFF) + (c & 0xFF) + (d & 0xFF)) >> 2) |
               (((((a >> 8) & 0xFF) + ((b >> 8) & 0xFF) + ((c >> 8) & 0xFF) + ((d >> 8) & 0xFF)) >> 2) << 8) |
               (((((a >> 16) & 0xFF) + ((b >> 16) & 0xFF) + ((c >> 16) & 0xFF) + ((d >> 16) & 0xFF)) >> 2) << 16) |
               ((((a >> 24) + (b >> 24) + (c >> 24) + (d >> 24)) >> 2) << 24);
    }

    static unsigned int* GetRow(unsigned int* pixels, int y, unsigned int pitch) { return pixels + y * pitch; }
    static unsigned int* GetNextRow(unsigned int* pixels, int y, unsigned int pitch)
    { return pixels + (y + 1) * pitch; }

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
