#include "common/engine/ngc/e_ngctextureutil.h"
#include "common/engine/ngc/e_ngctexturec4.h"
#include "common/engine/ngc/e_ngctexturec8.h"
#include "common/engine/ngc/e_ngctexturergb5a3.h"
#include "common/engine/ngc/e_ngctexturergba8.h"

static const int kTileSize = 32;

void ENgcTextureUtil::SwizzleToRGB5A3(unsigned char* image, int width, int height, unsigned char* dest)
{
    int columns = width / ENgcTextureRGB5A3::kPixelsPerTileRow;
    int rows = height / ENgcTextureRGB5A3::kPixelsPerTileCol;
    int twidth = columns * 8;

    int r;
    for (r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            unsigned char* src = image;
            memcpy(dest, src, 8);
            src += twidth;
            memcpy(dest + 8, src, 8);
            src += twidth;
            memcpy(dest + 16, src, 8);
            src += twidth;
            memcpy(dest + 24, src, 8);

            image += 8;
            dest += kTileSize;
        }

        image += columns * 24;
    }
}

void ENgcTextureUtil::SwizzleToC4(unsigned char* image, int width, int height, unsigned char* dest)
{
    int kTilesInX = width / ENgcTextureC4::kPixelsPerTileRow;
    int kTilesInY = height / ENgcTextureC4::kPixelsPerTileCol;
    int kPitch = kTilesInX * 4;

    unsigned char* source;
    int y;
    int x;
    for (y = 0; y < kTilesInY; y++)
    {
        source = image + y * kTilesInX * kTileSize;
        for (x = 0; x < kTilesInX; x++)
        {
            unsigned char* dst = dest;
            for (int row = 0; row < ENgcTextureC4::kPixelsPerTileCol; row++)
            {
                memcpy(dst, source + row * kPitch, 4);
                dst += 4;
            }

            source += 4;
            dest += kTileSize;
        }
    }
}

void ENgcTextureUtil::SwizzleToC8(unsigned char* image, int width, int height, unsigned char* dest)
{
    int kTilesInX = width / ENgcTextureC8::kPixelsPerTileRow;
    int kTilesInY = height / ENgcTextureC8::kPixelsPerTileCol;
    int kPitch = kTilesInX * 8;

    unsigned char* source;
    int y;
    int x;
    for (y = 0; y < kTilesInY; y++)
    {
        source = image + y * kTilesInX * kTileSize;
        for (x = 0; x < kTilesInX; x++)
        {
            unsigned char* dst = dest;
            for (int row = 0; row < ENgcTextureC8::kPixelsPerTileCol; row++)
            {
                memcpy(dst, source + row * kPitch, 8);
                dst += 8;
            }

            source += 8;
            dest += kTileSize;
        }
    }
}

void ENgcTextureUtil::SwizzleToRGBA8(unsigned char* image, int width, int height, unsigned char* dst)
{
    int columns = width / ENgcTextureRGBA8::kPixelsPerTileRow;
    int rows = height / ENgcTextureRGBA8::kPixelsPerTileCol;

    unsigned char* src;
    int r;
    int c;
    for (r = 0; r < rows; r++)
    {
        int i = r * columns;
        src = image + (i << 6);
        c = 0;
        if (columns <= 0)
        {
            continue;
        }

        for (; c < columns; c++)
        {
            unsigned char* pDst = dst;
            unsigned char* pSrc = src;
            for (int k = 0; k < 2; k++)
            {
                pDst[0x1] = pSrc[0x0];
                pDst[0x20] = pSrc[0x1];
                pDst[0x21] = pSrc[0x2];
                pDst[0x0] = pSrc[0x3];
                pDst[0x3] = pSrc[0x4];
                pDst[0x22] = pSrc[0x5];
                pDst[0x23] = pSrc[0x6];
                pDst[0x2] = pSrc[0x7];
                pDst[0x5] = pSrc[0x8];
                pDst[0x24] = pSrc[0x9];
                pDst[0x25] = pSrc[0xa];
                pDst[0x4] = pSrc[0xb];
                pDst[0x7] = pSrc[0xc];
                pDst[0x26] = pSrc[0xd];
                pDst[0x27] = pSrc[0xe];
                pDst[0x6] = pSrc[0xf];
                pSrc += width * 4;

                pDst[0x9] = pSrc[0x0];
                pDst[0x28] = pSrc[0x1];
                pDst[0x29] = pSrc[0x2];
                pDst[0x8] = pSrc[0x3];
                pDst[0xb] = pSrc[0x4];
                pDst[0x2a] = pSrc[0x5];
                pDst[0x2b] = pSrc[0x6];
                pDst[0xa] = pSrc[0x7];
                pDst[0xd] = pSrc[0x8];
                pDst[0x2c] = pSrc[0x9];
                pDst[0x2d] = pSrc[0xa];
                pDst[0xc] = pSrc[0xb];
                pDst[0xf] = pSrc[0xc];
                pDst[0x2e] = pSrc[0xd];
                pDst[0x2f] = pSrc[0xe];
                pDst[0xe] = pSrc[0xf];
                pSrc += width * 4;
                pDst += 0x10;
            }

            src += 0x10;
            dst += 0x40;
        }
    }
}

void ENgcTextureUtil::SwizzleFromRGB5A3(unsigned char* dest, int width, int height, unsigned char* image)
{
    int columns = width / ENgcTextureRGB5A3::kPixelsPerTileRow;
    int rows = height / ENgcTextureRGB5A3::kPixelsPerTileCol;
    int twidth = columns * 8;

    int r;
    for (r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            unsigned char* src = image;
            memcpy(src, dest, 8);
            src += twidth;
            memcpy(src, dest + 8, 8);
            src += twidth;
            memcpy(src, dest + 16, 8);
            memcpy(src + twidth, dest + 24, 8);

            image += 8;
            dest += kTileSize;
        }

        image += columns * 24;
    }
}

void ENgcTextureUtil::SwizzleFromC8(unsigned char* dest, int width, int height, unsigned char* image)
{
    int kTilesInX = width / ENgcTextureC8::kPixelsPerTileRow;
    int kTilesInY = height / ENgcTextureC8::kPixelsPerTileCol;
    int kPitch = kTilesInX * 8;

    unsigned char* source;
    int y;
    int x;
    for (y = 0; y < kTilesInY; y++)
    {
        source = image + y * kTilesInX * kTileSize;
        for (x = 0; x < kTilesInX; x++)
        {
            unsigned char* dst = dest;
            for (int row = 0; row < ENgcTextureC8::kPixelsPerTileCol; row++)
            {
                memcpy(source + row * kPitch, dst, 8);
                dst += 8;
            }

            source += 8;
            dest += kTileSize;
        }
    }
}

void ENgcTextureUtil::SwizzleFromRGBA8(unsigned char* src, int width, int height, unsigned char* image)
{
    int columns = width / ENgcTextureRGBA8::kPixelsPerTileRow;
    int rows = height / ENgcTextureRGBA8::kPixelsPerTileCol;

    unsigned char* dst;
    int r;
    int c;
    for (r = 0; r < rows; r++)
    {
        int i = r * columns;
        dst = image + (i << 6);
        c = 0;
        if (columns <= 0)
        {
            continue;
        }

        for (; c < columns; c++)
        {
            unsigned char* pDst = dst;
            unsigned char* pSrc = src;
            for (int k = 0; k < 2; k++)
            {
                pDst[0x0] = pSrc[0x1];
                pDst[0x1] = pSrc[0x20];
                pDst[0x2] = pSrc[0x21];
                pDst[0x3] = pSrc[0x0];
                pDst[0x4] = pSrc[0x3];
                pDst[0x5] = pSrc[0x22];
                pDst[0x6] = pSrc[0x23];
                pDst[0x7] = pSrc[0x2];
                pDst[0x8] = pSrc[0x5];
                pDst[0x9] = pSrc[0x24];
                pDst[0xa] = pSrc[0x25];
                pDst[0xb] = pSrc[0x4];
                pDst[0xc] = pSrc[0x7];
                pDst[0xd] = pSrc[0x26];
                pDst[0xe] = pSrc[0x27];
                pDst[0xf] = pSrc[0x6];
                pDst += width * 4;

                pDst[0x0] = pSrc[0x9];
                pDst[0x1] = pSrc[0x28];
                pDst[0x2] = pSrc[0x29];
                pDst[0x3] = pSrc[0x8];
                pDst[0x4] = pSrc[0xb];
                pDst[0x5] = pSrc[0x2a];
                pDst[0x6] = pSrc[0x2b];
                pDst[0x7] = pSrc[0xa];
                pDst[0x8] = pSrc[0xd];
                pDst[0x9] = pSrc[0x2c];
                pDst[0xa] = pSrc[0x2d];
                pDst[0xb] = pSrc[0xc];
                pDst[0xc] = pSrc[0xf];
                pDst[0xd] = pSrc[0x2e];
                pDst[0xe] = pSrc[0x2f];
                pDst[0xf] = pSrc[0xe];
                pDst += width * 4;
                pSrc += 0x10;
            }

            src += 0x40;
            dst += 0x10;
        }
    }
}
