#include "common/engine/graphics/e_texture.h"

ETexture::ETexture() { m_validsig = kLiveObjectSig; }

ETexture::~ETexture() { m_validsig = kDeadObjectSig; }

bool ETexture::Create(const ETextureDef& td)
{
    m_textureDef = td;
    return true;
}

void ETexture::Validate() {}

const char* ETexture::GetImageFormatName()
{
    switch (m_textureDef.imageFormat)
    {
        case E_TEX_IMAGE_PAL:
            return "E_TEX_IMAGE_PAL";
        case E_TEX_IMAGE_RGBA:
            return "E_TEX_IMAGE_RGBA";
        case E_TEX_IMAGE_ZBUFFER:
            return "E_TEX_IMAGE_ZBUFFER";
        case E_TEX_PLATFORM_SPECIFIC:
            return "E_TEX_PLATFORM_SPECIFIC";
        case E_TEX_NGC_CMPR:
            return "E_TEX_NGC_CMPR";
        case E_TEX_NGC_RGB5A3:
            return "E_TEX_NGC_RGB5A3";
        case E_TEX_NGC_C4:
            return "E_TEX_NGC_C4";
        case E_TEX_NGC_C8:
            return "E_TEX_NGC_C8";
        case E_TEX_NGC_RGBA8:
            return "E_TEX_NGC_RGBA8";
        case E_TEX_NGC_C4_32:
            return "E_TEX_NGC_C4_32";
        case E_TEX_NGC_C8_32:
            return "E_TEX_NGC_C8_32";
        case E_TEX_XBOX_RGBA16:
            return "E_TEX_XBOX_RGBA16";
        case E_TEX_XBOX_RGBA32:
            return "E_TEX_XBOX_RGBA32";
        case E_TEX_XBOX_PAL:
            return "E_TEX_XBOX_PAL";
        case E_TEX_XBOX_DXT1:
            return "E_TEX_XBOX_DXT1";
        case E_TEX_XBOX_DXT3:
            return "E_TEX_XBOX_DXT3";
        default:
            return "Unknown";
    }
}

const char* ETexture::GetPaletteFormatName()
{
    switch (m_textureDef.paletteFormat)
    {
        case E_TEX_PALETTE_NONE:
            return "E_TEX_PALETTE_NONE";
        case E_TEX_PALETTE_RGBA:
            return "E_TEX_PALETTE_RGBA";
        case E_TEX_PALLETE_RGB5A3:
            return "E_TEX_PALLETE_RGB5A3";
        default:
            return "Unknown";
    }
}
