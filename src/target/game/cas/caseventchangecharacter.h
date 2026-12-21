#ifndef TARGET_GAME_CAS_CASEVENTCHANGECHARACTER_H
#define TARGET_GAME_CAS_CASEVENTCHANGECHARACTER_H

#include "target/game/cas/simbodypart_enums.h"
#include "target/game/cas/simmodel_enums.h"
#include "target/game/cas/casevent.h"

class CasEventChangeCharacter : public CasEvent
{
public:
    enum ChangeType
    {
        NEXT = 0,
        PREVIOUS = 1,
        SET = 2,
        WEAR_CLOTHING_INSTANCE = 3
    };
    enum CharacterPart
    {
        INNER_LAYER_TORSO = 0,
        INNER_LAYER_TORSO_TORSO_STYLE = 1,
        INNER_LAYER_TORSO_TEXTURE = 2,
        INNER_LAYER_TORSO_DEGRADATION = 3,
        INNER_LAYER_TORSO_SLEEVE_STYLE = 4,
        INNER_LAYER_TORSO_SLEEVE_DEGRADATION = 5,
        LOWERBODY = 6,
        LOWERBODY_LEG_STYLE = 7,
        LOWERBODY_TEXTURE = 8,
        LOWERBODY_DEGRADATION = 9,
        SHOES = 10,
        SHOES_TEXTURE = 11,
        SHOES_DEGRADATION = 12,
        HAIR = 13,
        HAIR_MODEL_CODE = 14,
        HAIR_STYLE = 15,
        HAIR_TEXTURE = 16,
        HAIR_DEGRADATION = 17,
        HEAD = 18,
        FACIAL_FEATURE = 19,
        FACIAL_FEATURE_STYLE = 20,
        FACIAL_FEATURE_TEXTURE = 21,
        FACIAL_FEATURE_DEGRADATION = 22,
        TATTOO_ARM = 23,
        TATTOO_TORSO = 24,
        TATTOO_LOWER_BODY = 25,
        TATTOO_FACE = 26,
        HAT = 27,
        HAT_STYLE = 28,
        HAT_TEXTURE = 29,
        GLASSES = 30,
        GLASSES_TEXTURE = 31,
        ARM_ACCESSORY = 32,
        ARM_ACCESSORY_STYLE = 33,
        ARM_ACCESSORY_TEXTURE = 34,
        NECKLACE_EARRING = 35,
        NECKLACE_EARRING_TEXTURE = 36,
        BELT = 37,
        BELT_TEXTURE = 38,
        BODY_TYPE = 39,
        GENDER_MALE = 40,
        NAME_FIRST = 41,
        NAME_LAST = 42,
        SKIN_COLOR = 43,
        INVALID_CHARACTER_PART = 44
    };
    enum eChangeCategory
    {
        kChangeCategoryModel = 0,
        kChangeCategoryModelCode = 1,
        kChangeCategoryStyle = 2,
        kChangeCategoryTexture = 3,
        kChangeCategoryDegradation = 4
    };

public:
    virtual ~CasEventChangeCharacter() {}
    virtual void Log() const;
    CasEventChangeCharacter(CasEventChangeCharacter::CharacterPart part,
                            CasEventChangeCharacter::ChangeType changeType,
                            unsigned int newIndex,
                            unsigned int oldIndex,
                            bool bBlockOnLoad)
    {
        SetCategory(CATEGORY_CHANGE_CHAR);
        m_part = part;
        m_changeType = changeType;
        m_newIndex = newIndex;
        m_oldIndex = oldIndex;
        m_bBlockOnLoad = bBlockOnLoad;
    }
    CasEventChangeCharacter::CharacterPart GetPart() const { return m_part; }
    CasEventChangeCharacter::ChangeType GetChangeType() const { return m_changeType; }
    unsigned int GetNewIndex() const { return m_newIndex; }
    bool GetBlockOnLoad() const { return m_bBlockOnLoad; }
    static Character::eBodyPart GetBodyPart(CasEventChangeCharacter::CharacterPart part);
    static Sim::eTattooLocation GetTattooLocation(CasEventChangeCharacter::CharacterPart part);
    static CharacterPart CalculateCharacterPart(Character::eBodyPart bodyPart,
                                                CasEventChangeCharacter::eChangeCategory category);

private:
    CasEventChangeCharacter::CharacterPart m_part;
    CasEventChangeCharacter::ChangeType m_changeType;
    unsigned int m_newIndex;
    unsigned int m_oldIndex;
    bool m_bBlockOnLoad;
};

#endif
