#include "common/engine/graphics/e_texture.h"

ETexture::ETexture() { m_validsig = kLiveObjectSig; }

ETexture::~ETexture() { m_validsig = kDeadObjectSig; }

bool ETexture::Create(const ETextureDef& td)
{
    m_textureDef = td;
    return true;
}

void ETexture::Validate() {}
