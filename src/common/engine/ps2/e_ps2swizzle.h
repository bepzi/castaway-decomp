#ifndef COMMON_ENGINE_PS2_E_PS2SWIZZLE_H
#define COMMON_ENGINE_PS2_E_PS2SWIZZLE_H

static const int kPageWidth4Bit = 128;
static const int kPageHeight4Bit = 128;
static const int kPageWidth8Bit = 128;
static const int kPageHeight8Bit = 64;

int Swizzle4BitTo32Bit(int width, int height, const unsigned char* pIn, unsigned char* pOut);
int Swizzle8BitTo32Bit(int width, int height, const unsigned char* pIn, unsigned char* pOut);

#endif
