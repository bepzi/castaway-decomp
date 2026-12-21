#ifndef TARGET_GAME_CAS_TEXTUREBLENDINFO_H
#define TARGET_GAME_CAS_TEXTUREBLENDINFO_H

#include "common/base/core/e_rect.h"
#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"

struct TextureBlendInfo
{
    unsigned int nTextureID;
    unsigned int nReflectionMaskID;
    TRect<unsigned short> destRect;
    Character::eBodyPart bodyPart;
    Sim::eSimPartsMapLocation nQuadrantNumber;
    bool bIsLayered;
};

#endif
