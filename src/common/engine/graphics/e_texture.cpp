#include "common/engine/graphics/e_texture.h"

ETexture::ETexture() { m_validsig = 0x900DBEEF; }

ETexture::~ETexture() { m_validsig = 0xDEADBEEF; }

bool ETexture::Create(const ETextureDef& td)
{
    m_textureDef = td;
    return true;
}

void ETexture::Validate() {}
