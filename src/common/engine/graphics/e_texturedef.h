#ifndef COMMON_ENGINE_GRAPHICS_E_TEXTUREDEF_H
#define COMMON_ENGINE_GRAPHICS_E_TEXTUREDEF_H

#include <stddef.h>

enum ETextureDefFlags
{
    E_TEXDEF_TILE_S = 1 << 0,
    E_TEXDEF_TILE_T = 1 << 1,
    E_TEXDEF_MIPMAP = 1 << 5,
    E_TEXDEF_UNKNOWN6 = 1 << 6,
    E_TEXDEF_SWIZZLED = 1 << 7,
    E_TEXDEF_RENDER_TARGET = 1 << 8,
    E_TEXDEF_UNKNOWN10 = 1 << 10,
    E_TEXDEF_KEEP_COPY = 1 << 11,
    E_TEXDEF_POINT_FILTER = 1 << 12
};

#define E_TEXDEF_TILE_MASK (E_TEXDEF_TILE_S | E_TEXDEF_TILE_T)

enum ETextureImageFormat
{
    E_TEX_IMAGE_PAL = 0,
    E_TEX_IMAGE_RGBA = 1,
    E_TEX_IMAGE_ZBUFFER = 5,
    E_TEX_PLATFORM_SPECIFIC = 0x80,
    E_TEX_NGC_CMPR = 0x81,
    E_TEX_NGC_RGB5A3 = 0x82,
    E_TEX_NGC_C4 = 0x83,
    E_TEX_NGC_C8 = 0x84,
    E_TEX_NGC_RGBA8 = 0x85,
    E_TEX_NGC_C4_32 = 0x89,
    E_TEX_NGC_C8_32 = 0x8A,
    E_TEX_XBOX_RGBA32 = 0x8C,
    E_TEX_XBOX_PAL = 0x8D,
    E_TEX_XBOX_DXT1 = 0x8E,
    E_TEX_XBOX_DXT3 = 0x8F,
    E_TEX_XBOX_RGBA16 = 0x90
};

enum ETexturePaletteFormat
{
    E_TEX_PALETTE_NONE = 0,
    E_TEX_PALETTE_RGBA = 2,
    E_TEX_PALLETE_RGB5A3 = 3
};

struct ETextureDef
{
    ETextureDef()
    {
        pfnAllocAlign = NULL;
        pfnFree = NULL;

        flags = 0;
        ysize = 64;
        xsize = 64;
        imageFormat = E_TEX_IMAGE_RGBA;
        paletteFormat = E_TEX_PALETTE_NONE;
        bitsPerImagePixel = 32;
        bitsPerPaletteEntry = 0;
        paletteSize = 0;
        mipMapLevels = 0;
        name = NULL;
    }

    void* (*pfnAllocAlign)(unsigned int, unsigned int);
    void (*pfnFree)(void*);
    unsigned int flags;
    float deadMipmapShift;
    unsigned short xsize;
    unsigned short ysize;
    unsigned short paletteSize;
    unsigned short mipMapLevels;
    unsigned char imageFormat;
    unsigned char paletteFormat;
    unsigned char bitsPerImagePixel;
    unsigned char bitsPerPaletteEntry;
    const char* name;
};

#endif
