#include "target/game/cas/caseventchangecharacter.h"

void CasEventChangeCharacter::Log() const {}

Character::eBodyPart CasEventChangeCharacter::GetBodyPart(CasEventChangeCharacter::CharacterPart part)
{
    switch (part)
    {
        case INNER_LAYER_TORSO:
        case INNER_LAYER_TORSO_TEXTURE:
        case INNER_LAYER_TORSO_DEGRADATION:
            return Character::kSIM_TORSO_TSC6;
        case INNER_LAYER_TORSO_SLEEVE_STYLE:
            return Character::kSIM_SLEEVES_TSC6;
        case LOWERBODY:
        case LOWERBODY_LEG_STYLE:
        case LOWERBODY_TEXTURE:
        case LOWERBODY_DEGRADATION:
            return Character::kSIM_LOWERBODY_TSC6;
        case SHOES:
        case SHOES_TEXTURE:
        case SHOES_DEGRADATION:
            return Character::kSIM_SHOES_TSC6;
        case HAIR:
        case HAIR_MODEL_CODE:
        case HAIR_STYLE:
        case HAIR_TEXTURE:
        case HAIR_DEGRADATION:
            return Character::kSIM_HAIR_TSC6;
        case HEAD:
            return Character::kSIM_HEAD_TSC6;
        case FACIAL_FEATURE:
        case FACIAL_FEATURE_STYLE:
        case FACIAL_FEATURE_TEXTURE:
        case FACIAL_FEATURE_DEGRADATION:
            return Character::kSIM_FACIALFEATURE_TSC6;
        case HAT:
        case HAT_STYLE:
        case HAT_TEXTURE:
            return Character::kSIM_HAT_TSC6;
        case GLASSES:
        case GLASSES_TEXTURE:
            return Character::kSIM_GLASSES_TSC6;
        case ARM_ACCESSORY:
        case ARM_ACCESSORY_STYLE:
        case ARM_ACCESSORY_TEXTURE:
            return Character::kSIM_ARM_ACCESSORY_TSC6;
        case NECKLACE_EARRING:
        case NECKLACE_EARRING_TEXTURE:
            return Character::kSIM_NECKLACE_EARRING_TSC6;
        case BELT:
        case BELT_TEXTURE:
            return Character::kSIM_BELT_TSC6;
        default:
            return Character::kSIM_UNUSED_BODY_PART_TSC6;
    }
}

Sim::eTattooLocation CasEventChangeCharacter::GetTattooLocation(CasEventChangeCharacter::CharacterPart part)
{
    switch (part)
    {
        case TATTOO_ARM:
            return Sim::kTATTOO_ARM;
        case TATTOO_TORSO:
            return Sim::kTATTOO_TORSO;
        case TATTOO_LOWER_BODY:
            return Sim::kTATTOO_LOWER_BODY;
        case TATTOO_FACE:
            return Sim::kTATTOO_FACE;
        default:
            return Sim::kTATTOO_ARM;
    }
}

CasEventChangeCharacter::CharacterPart CasEventChangeCharacter::CalculateCharacterPart(
    Character::eBodyPart bodyPart,
    CasEventChangeCharacter::eChangeCategory category)
{
    switch (bodyPart)
    {
        case Character::kSIM_HEAD_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return HEAD;
            }
            break;
        case Character::kSIM_FACIALFEATURE_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return FACIAL_FEATURE;
                case kChangeCategoryStyle:
                    return FACIAL_FEATURE_STYLE;
                case kChangeCategoryTexture:
                    return FACIAL_FEATURE_TEXTURE;
                case kChangeCategoryDegradation:
                    return FACIAL_FEATURE_DEGRADATION;
            }
            break;
        case Character::kSIM_HAIR_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return HAIR;
                case kChangeCategoryModelCode:
                    return HAIR_MODEL_CODE;
                case kChangeCategoryStyle:
                    return HAIR_STYLE;
                case kChangeCategoryTexture:
                    return HAIR_TEXTURE;
                case kChangeCategoryDegradation:
                    return HAIR_DEGRADATION;
            }
            break;
        case Character::kSIM_GLASSES_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return GLASSES;
                case kChangeCategoryTexture:
                    return GLASSES_TEXTURE;
            }
            break;
        case Character::kSIM_TORSO_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return INNER_LAYER_TORSO;
                case kChangeCategoryStyle:
                    return INNER_LAYER_TORSO_TORSO_STYLE;
                case kChangeCategoryTexture:
                    return INNER_LAYER_TORSO_TEXTURE;
                case kChangeCategoryDegradation:
                    return INNER_LAYER_TORSO_DEGRADATION;
            }
            break;
        case Character::kSIM_LOWERBODY_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return LOWERBODY;
                case kChangeCategoryStyle:
                    return LOWERBODY_LEG_STYLE;
                case kChangeCategoryTexture:
                    return LOWERBODY_TEXTURE;
                case kChangeCategoryDegradation:
                    return LOWERBODY_DEGRADATION;
            }
            break;
        case Character::kSIM_SHOES_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return SHOES;
                case kChangeCategoryTexture:
                    return SHOES_TEXTURE;
                case kChangeCategoryDegradation:
                    return SHOES_DEGRADATION;
            }
            break;
        case Character::kSIM_HAT_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return HAT;
                case kChangeCategoryStyle:
                    return HAT_STYLE;
                case kChangeCategoryTexture:
                    return HAT_TEXTURE;
            }
            break;
        case Character::kSIM_NECKLACE_EARRING_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return NECKLACE_EARRING;
                case kChangeCategoryTexture:
                    return NECKLACE_EARRING_TEXTURE;
            }
            break;
        case Character::kSIM_ARM_ACCESSORY_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return ARM_ACCESSORY;
                case kChangeCategoryStyle:
                    return ARM_ACCESSORY_STYLE;
                case kChangeCategoryTexture:
                    return ARM_ACCESSORY_TEXTURE;
            }
            break;
        case Character::kSIM_BELT_TSC6:
            switch (category)
            {
                case kChangeCategoryModel:
                    return BELT;
                case kChangeCategoryTexture:
                    return BELT_TEXTURE;
            }
            break;
        case Character::kSIM_SLEEVES_TSC6:
            switch (category)
            {
                case kChangeCategoryStyle:
                    return INNER_LAYER_TORSO_SLEEVE_STYLE;
                case kChangeCategoryDegradation:
                    return INNER_LAYER_TORSO_SLEEVE_DEGRADATION;
            }
            break;
        default:
            break;
    }

    return INVALID_CHARACTER_PART;
}
