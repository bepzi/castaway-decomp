#include "common/engine/ps2/e_ps2swizzle.h"
#include <string.h>
#include "common/base/e_standard_heap.h"

static const int kNumBlocksPerPage = 32;
static const int kNumBlockColumns32Bit = 8;
static const int kNumBlockRows32Bit = 4;
static const int kPageSize = 8192;
static const int kBlockSize = 256;
static const unsigned int kNumColumns = 4;
static const unsigned int kNumColumnWords = 16;
static const int kColumnSize = 64;
static const int kNumPixels4Bit = 128;
static const int kNumPixels8Bit = 64;
static const int kPageRowSize4Bit = kPageWidth4Bit / 2;
static const int kPageRowSize8Bit = kPageWidth8Bit;
static const int kPageRowSize32Bit = 256;
static const int kPageHeight32Bit = 32;
static const int kBlockWidth4Bit = 32;
static const int kBlockWidth8Bit = 16;
static const int kBlockRowSize = 16;
static const int kBlockHeight = 16;
static const int kBlockRowSize32Bit = 32;
static const int kBlockHeight32Bit = 8;
static const int kMaxSizeLog2 = 10;

static int s_columnPixels4Bit[2 * kNumPixels4Bit] = {
    0,  68,  8,  76,  16, 84,  24, 92,  1,  69,  9,  77,  17, 85,  25, 93,  2,  70,  10, 78,  18, 86,  26, 94,  3,  71,
    11, 79,  19, 87,  27, 95,  4,  64,  12, 72,  20, 80,  28, 88,  5,  65,  13, 73,  21, 81,  29, 89,  6,  66,  14, 74,
    22, 82,  30, 90,  7,  67,  15, 75,  23, 83,  31, 91,  32, 100, 40, 108, 48, 116, 56, 124, 33, 101, 41, 109, 49, 117,
    57, 125, 34, 102, 42, 110, 50, 118, 58, 126, 35, 103, 43, 111, 51, 119, 59, 127, 36, 96,  44, 104, 52, 112, 60, 120,
    37, 97,  45, 105, 53, 113, 61, 121, 38, 98,  46, 106, 54, 114, 62, 122, 39, 99,  47, 107, 55, 115, 63, 123, 4,  64,
    12, 72,  20, 80,  28, 88,  5,  65,  13, 73,  21, 81,  29, 89,  6,  66,  14, 74,  22, 82,  30, 90,  7,  67,  15, 75,
    23, 83,  31, 91,  0,  68,  8,  76,  16, 84,  24, 92,  1,  69,  9,  77,  17, 85,  25, 93,  2,  70,  10, 78,  18, 86,
    26, 94,  3,  71,  11, 79,  19, 87,  27, 95,  36, 96,  44, 104, 52, 112, 60, 120, 37, 97,  45, 105, 53, 113, 61, 121,
    38, 98,  46, 106, 54, 114, 62, 122, 39, 99,  47, 107, 55, 115, 63, 123, 32, 100, 40, 108, 48, 116, 56, 124, 33, 101,
    41, 109, 49, 117, 57, 125, 34, 102, 42, 110, 50, 118, 58, 126, 35, 103, 43, 111, 51, 119, 59, 127
};

static int s_columnPixels8Bit[2 * kNumPixels8Bit] = {
    0,  36, 8,  44, 1,  37, 9,  45, 2,  38, 10, 46, 3,  39, 11, 47, 4,  32, 12, 40, 5,  33, 13, 41, 6,  34,
    14, 42, 7,  35, 15, 43, 16, 52, 24, 60, 17, 53, 25, 61, 18, 54, 26, 62, 19, 55, 27, 63, 20, 48, 28, 56,
    21, 49, 29, 57, 22, 50, 30, 58, 23, 51, 31, 59, 4,  32, 12, 40, 5,  33, 13, 41, 6,  34, 14, 42, 7,  35,
    15, 43, 0,  36, 8,  44, 1,  37, 9,  45, 2,  38, 10, 46, 3,  39, 11, 47, 20, 48, 28, 56, 21, 49, 29, 57,
    22, 50, 30, 58, 23, 51, 31, 59, 16, 52, 24, 60, 17, 53, 25, 61, 18, 54, 26, 62, 19, 55, 27, 63
};

static int s_blocks4Bit[kNumBlocksPerPage] = { 0,  2,  8,  10, 1,  3,  9,  11, 4,  6,  12, 14, 5,  7,  13, 15,
                                               16, 18, 24, 26, 17, 19, 25, 27, 20, 22, 28, 30, 21, 23, 29, 31 };

static int s_blocks32BitFor4Bit[kNumBlocksPerPage] = { 0, 1, 4,  5,  16, 17, 20, 21, 2,  3,  6,  7,  18, 19, 22, 23,
                                                       8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31 };

static int s_blocks8Bit[kNumBlocksPerPage] = { 0, 1, 4,  5,  16, 17, 20, 21, 2,  3,  6,  7,  18, 19, 22, 23,
                                               8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31 };

static int s_blocks32BitFor8Bit[kNumBlocksPerPage] = { 0, 1, 4,  5,  16, 17, 20, 21, 2,  3,  6,  7,  18, 19, 22, 23,
                                                       8, 9, 12, 13, 24, 25, 28, 29, 10, 11, 14, 15, 26, 27, 30, 31 };

int SwizzleBlock4Bit(const unsigned char* pIn, unsigned char* pOut)
{
    const unsigned char* pFrom = pIn;
    int out = 0;
    for (unsigned int column = 0; column < kNumColumns; column++)
    {
        int index = (column % 2) * kNumPixels4Bit;
        for (unsigned int word = 0; word < kNumColumnWords; word++)
        {
            for (unsigned int i = 0; i < 4; i++)
            {
                unsigned int pixel = s_columnPixels4Bit[index++];
                unsigned int byte = pixel >> 1;
                int shift = (pixel & 1) * 4;
                unsigned char low = (pFrom[byte] & (0xF << shift)) >> shift;
                pixel = s_columnPixels4Bit[index++];
                byte = pixel >> 1;
                shift = (pixel & 1) * 4;
                unsigned char high = (pFrom[byte] & (0xF << shift)) >> shift;
                pOut[out++] = low | ((high << 4) & 0xF0);
            }
        }
        pFrom += kColumnSize;
    }
    return 0;
}

static inline int SwizzleBlock8Bit(const unsigned char* pIn, unsigned char* pOut)
{
    int out = 0;
    for (unsigned int column = 0; column < kNumColumns; column++)
    {
        int index = (column % 2) * kNumPixels8Bit;
        for (unsigned int word = 0; word < kNumColumnWords; word++)
        {
            for (unsigned int i = 0; i < 4; i++)
            {
                pOut[out++] = pIn[s_columnPixels8Bit[index++]];
            }
        }
        pIn += kColumnSize;
    }
    return 0;
}

int SwizzlePage4Bit(int width, int height, const unsigned char* pIn, unsigned char* pOut)
{
    int x;
    int y;
    unsigned char inBlock[kBlockSize];
    unsigned char outBlock[kBlockSize];

    int* pBlockX = (int*)MainHeap()->MallocWrapper(kNumBlocksPerPage * sizeof(int), 0);
    int* pBlockY = (int*)MainHeap()->MallocWrapper(kNumBlocksPerPage * sizeof(int), 0);
    int index = 0;
    for (y = 0; y < kNumBlockRows32Bit; y++)
    {
        for (x = 0; x < kNumBlockColumns32Bit; x++)
        {
            int block = s_blocks32BitFor4Bit[index];
            pBlockX[block] = x;
            pBlockY[block] = y;
            index++;
        }
    }

    int inRowSize = kPageRowSize4Bit;
    int outRowSize = kPageRowSize32Bit;
    int numBlocksX = width / kBlockWidth4Bit;
    int numBlocksY = height / kBlockHeight;
    memset(inBlock, 0, sizeof(inBlock));
    memset(outBlock, 0, sizeof(outBlock));

    for (y = 0; y < numBlocksY; y++)
    {
        for (x = 0; x < numBlocksX; x++)
        {
            const unsigned char* pFrom = pIn + y * kBlockHeight * inRowSize + x * kBlockRowSize;
            unsigned char* pTo = inBlock;
            int block = s_blocks4Bit[y * numBlocksX + x];
            for (int i = 0; i < kBlockHeight; i++)
            {
                memcpy(pTo, pFrom, kBlockRowSize);
                pTo += kBlockRowSize;
                pFrom += inRowSize;
            }

            SwizzleBlock4Bit(inBlock, outBlock);

            pFrom = outBlock;
            pTo = pOut + pBlockY[block] * kBlockHeight32Bit * outRowSize + pBlockX[block] * kBlockRowSize32Bit;
            for (int i = 0; i < kBlockHeight32Bit; i++)
            {
                memcpy(pTo, pFrom, kBlockRowSize32Bit);
                pFrom += kBlockRowSize32Bit;
                pTo += outRowSize;
            }
        }
    }

    MainHeap()->Free(pBlockX);
    MainHeap()->Free(pBlockY);
    return 0;
}

int SwizzlePage8Bit(int width, int height, const unsigned char* pIn, unsigned char* pOut)
{
    int x;
    int y;
    unsigned char inBlock[kBlockSize];
    unsigned char outBlock[kBlockSize];

    int* pBlockX = (int*)MainHeap()->MallocWrapper(kNumBlocksPerPage * sizeof(int), 0);
    int* pBlockY = (int*)MainHeap()->MallocWrapper(kNumBlocksPerPage * sizeof(int), 0);
    int index = 0;
    for (y = 0; y < kNumBlockRows32Bit; y++)
    {
        for (x = 0; x < kNumBlockColumns32Bit; x++)
        {
            int block = s_blocks32BitFor8Bit[index];
            pBlockX[block] = x;
            pBlockY[block] = y;
            index++;
        }
    }

    int inRowSize = kPageRowSize8Bit;
    int outRowSize = kPageRowSize32Bit;
    int numBlocksX = width / kBlockWidth8Bit;
    int numBlocksY = height / kBlockHeight;
    memset(inBlock, 0, sizeof(inBlock));
    memset(outBlock, 0, sizeof(outBlock));

    for (y = 0; y < numBlocksY; y++)
    {
        for (x = 0; x < numBlocksX; x++)
        {
            const unsigned char* pFrom = pIn + y * kBlockHeight * inRowSize + x * kBlockRowSize;
            unsigned char* pTo = inBlock;
            int block = s_blocks8Bit[y * numBlocksX + x];
            for (int i = 0; i < kBlockHeight; i++)
            {
                memcpy(pTo, pFrom, kBlockRowSize);
                pTo += kBlockRowSize;
                pFrom += inRowSize;
            }

            SwizzleBlock8Bit(inBlock, outBlock);

            pFrom = outBlock;
            pTo = pOut + pBlockY[block] * kBlockHeight32Bit * outRowSize + pBlockX[block] * kBlockRowSize32Bit;
            for (int i = 0; i < kBlockHeight32Bit; i++)
            {
                memcpy(pTo, pFrom, kBlockRowSize32Bit);
                pFrom += kBlockRowSize32Bit;
                pTo += outRowSize;
            }
        }
    }

    MainHeap()->Free(pBlockX);
    MainHeap()->Free(pBlockY);
    return 0;
}

int Swizzle4BitTo32Bit(int width, int height, const unsigned char* pIn, unsigned char* pOut)
{
    int numPagesX;
    int numPagesY;
    int inRowSize;
    int numInRows;
    int outRowSize;
    int numOutRows;
    int i;
    int j;

    for (i = 0; i <= kMaxSizeLog2; i++)
    {
        if (width == (1 << kMaxSizeLog2) >> i)
        {
            break;
        }
    }
    if (i == kMaxSizeLog2 + 1)
    {
        return -1;
    }

    for (i = 0; i <= kMaxSizeLog2; i++)
    {
        if (height == (1 << kMaxSizeLog2) >> i)
        {
            break;
        }
    }
    if (i == kMaxSizeLog2 + 1)
    {
        return -1;
    }

    unsigned char* pInPage = (unsigned char*)MainHeap()->MallocWrapper(kPageSize, 0);
    unsigned char* pOutPage = (unsigned char*)MainHeap()->MallocWrapper(kPageSize, 0);
    memset(pInPage, 0, kPageSize);
    memset(pOutPage, 0, kPageSize);

    numPagesX = (width - 1) / kPageWidth4Bit + 1;
    numPagesY = (height - 1) / kPageHeight4Bit + 1;

    if (numPagesX == 1)
    {
        inRowSize = width / 2;
        numOutRows = width / 4;
    }
    else
    {
        inRowSize = kPageRowSize4Bit;
        numOutRows = kPageHeight32Bit;
    }

    if (numPagesY == 1)
    {
        numInRows = height;
        outRowSize = height * 2;
    }
    else
    {
        numInRows = kPageHeight4Bit;
        outRowSize = kPageRowSize32Bit;
    }

    for (i = 0; i < numPagesY; i++)
    {
        for (j = 0; j < numPagesX; j++)
        {
            const unsigned char* pFrom = pIn + (inRowSize * kPageHeight4Bit) * numPagesX * i + inRowSize * j;
            unsigned char* pTo = pInPage;
            for (int row = 0; row < numInRows; row++)
            {
                memcpy(pTo, pFrom, inRowSize);
                pFrom += inRowSize * numPagesX;
                pTo += kPageRowSize4Bit;
            }

            SwizzlePage4Bit(kPageWidth4Bit, kPageHeight4Bit, pInPage, pOutPage);

            unsigned char* pToRow = pOut + (outRowSize * kPageHeight32Bit) * numPagesX * i + outRowSize * j;
            const unsigned char* pFromRow = pOutPage;
            for (int row = 0; row < numOutRows; row++)
            {
                memcpy(pToRow, pFromRow, outRowSize);
                pToRow += outRowSize * numPagesX;
                pFromRow += kPageRowSize32Bit;
            }
        }
    }

    MainHeap()->Free(pInPage);
    MainHeap()->Free(pOutPage);
    return 0;
}

int Swizzle8BitTo32Bit(int width, int height, const unsigned char* pIn, unsigned char* pOut)
{
    int numPagesX;
    int numPagesY;
    int inRowSize;
    int numInRows;
    int outRowSize;
    int numOutRows;
    int i;
    int j;

    for (i = 0; i <= kMaxSizeLog2; i++)
    {
        if (width == (1 << kMaxSizeLog2) >> i)
        {
            break;
        }
    }
    if (i == kMaxSizeLog2 + 1)
    {
        return -1;
    }

    for (i = 0; i <= kMaxSizeLog2; i++)
    {
        if (height == (1 << kMaxSizeLog2) >> i)
        {
            break;
        }
    }
    if (i == kMaxSizeLog2 + 1)
    {
        return -1;
    }

    unsigned char* pInPage = (unsigned char*)MainHeap()->MallocWrapper(kPageSize, 0);
    unsigned char* pOutPage = (unsigned char*)MainHeap()->MallocWrapper(kPageSize, 0);
    memset(pInPage, 0, kPageSize);
    memset(pOutPage, 0, kPageSize);

    numPagesX = (width - 1) / kPageWidth8Bit + 1;
    numPagesY = (height - 1) / kPageHeight8Bit + 1;

    if (numPagesX == 1)
    {
        inRowSize = width;
        outRowSize = width * 2;
    }
    else
    {
        inRowSize = kPageRowSize8Bit;
        outRowSize = kPageRowSize32Bit;
    }

    if (numPagesY == 1)
    {
        numInRows = height;
        numOutRows = height / 2;
    }
    else
    {
        numInRows = kPageHeight8Bit;
        numOutRows = kPageHeight32Bit;
    }

    for (i = 0; i < numPagesY; i++)
    {
        for (j = 0; j < numPagesX; j++)
        {
            const unsigned char* pFrom = pIn + (inRowSize * kPageHeight8Bit) * numPagesX * i + inRowSize * j;
            unsigned char* pTo = pInPage;
            for (int row = 0; row < numInRows; row++)
            {
                memcpy(pTo, pFrom, inRowSize);
                pFrom += inRowSize * numPagesX;
                pTo += kPageRowSize8Bit;
            }

            SwizzlePage8Bit(kPageWidth8Bit, kPageHeight8Bit, pInPage, pOutPage);

            unsigned char* pToRow = pOut + outRowSize * numOutRows * numPagesX * i + outRowSize * j;
            const unsigned char* pFromRow = pOutPage;
            for (int row = 0; row < numOutRows; row++)
            {
                memcpy(pToRow, pFromRow, outRowSize);
                pToRow += outRowSize * numPagesX;
                pFromRow += kPageRowSize32Bit;
            }
        }
    }

    MainHeap()->Free(pInPage);
    MainHeap()->Free(pOutPage);
    return 0;
}
