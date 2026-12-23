#ifndef TARGET_GAME_CAS_SIMBODYPART_ENUMS_H
#define TARGET_GAME_CAS_SIMBODYPART_ENUMS_H

enum CharacterFlag
{
    kCharacterFlagMale = 0,
    kCharacterFlagPrecompositedSkin = 1,
    kCharacterFlagHairBottomDisplayed = 2
};

namespace Sim
{
    enum BodyPartFlag
    {
        kBodyPartFlagInCatalog = 1 << 0,
        kBodyPartFlagStyle1 = 1 << 1,
        kBodyPartFlagStyle2 = 1 << 2,
        kBodyPartFlagStyle3 = 1 << 3,
        kBodyPartFlagStyle4 = 1 << 4,
        kBodyPartFlagStyle5 = 1 << 5,
        kBodyPartFlagSleeveless = 1 << 6,
        kBodyPartFlagDyeable = 1 << 7,
        kBodyPartFlagNoSleevesStyle0 = 1 << 12,
        kBodyPartFlagNoSleevesStyle1 = 1 << 13,
        kBodyPartFlagUnknown15 = 1 << 15
    };

    static const int kBodyPartFlagRequirementShift = 8;
    static const int kBodyPartFlagRequirementMask = 0xF << kBodyPartFlagRequirementShift;

    enum BodyPartTypeInfoFlag
    {
        kTypeInfoFlagDegradable = 1 << 1
    };

    enum DegRepResultFlag
    {
        kDegRepResultStyleChanged = 0,
        kDegRepResultDegradationStateChanged = 1
    };
} // namespace Sim

namespace Sim
{
    enum eImageModelSetType
    {
        kIMAGE_MODEL_SET_TYPE_PORTRAIT = 0,
        kIMAGE_MODEL_SET_TYPE_SIMHEAD = 1,
        kIMAGE_MODEL_SET_TYPE_HEAD = 2,
        kIMAGE_MODEL_SET_TYPE_FACIALFEATURE = 3,
        kIMAGE_MODEL_SET_TYPE_HAIR = 4,
        kIMAGE_MODEL_SET_TYPE_GLASSES = 5,
        kIMAGE_MODEL_SET_TYPE_TORSO = 6,
        kIMAGE_MODEL_SET_TYPE_LOWERBODY = 7,
        kIMAGE_MODEL_SET_TYPE_SHOES = 8,
        kIMAGE_MODEL_SET_TYPE_HAT = 9,
        kIMAGE_MODEL_SET_TYPE_NECKLACE_EARRING = 10,
        kIMAGE_MODEL_SET_TYPE_ARM_ACCESSORY = 11,
        kIMAGE_MODEL_SET_TYPE_BELT = 12,
        kIMAGE_MODEL_SET_TYPE_ADDON_UPPER_BODY = 13,
        kIMAGE_MODEL_SET_TYPE_ADDON_LOWER_BODY = 14
    };
} // namespace Sim

namespace Sim
{
    enum eSimPartsMapLocation
    {
        kSIMPARTS_MAP_BEGIN = 0,
        kSIMPARTS_MAP_UL = 0,
        kSIMPARTS_MAP_UR = 1,
        kSIMPARTS_MAP_LL = 2,
        kSIMPARTS_MAP_LR = 3,
        kSIMPARTS_MAP_END = 4,
        kSIMPARTS_NUM_MAPS = 4
    };

    static const int kLayoutMapSize = 128;
} // namespace Sim

namespace Sim
{
    enum eTattooLocation
    {
        kTATTOO_BEGIN = 0,
        kTATTOO_ARM = 0,
        kTATTOO_TORSO = 1,
        kTATTOO_LOWER_BODY = 2,
        kTATTOO_FACE = 3,
        kTATTOO_END = 4,
        kTATTOO_INVALID_LOCATION = 4,
        kNUM_TATTOO_LOCATIONS_S2C = 3,

        kNUM_TATTOO_LOCATIONS_TSC6
    };
} // namespace Sim

#endif
