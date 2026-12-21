#ifndef TARGET_GAME_SIMULATOR_CORE_OBJSELECTOR_ENUMS_H
#define TARGET_GAME_SIMULATOR_CORE_OBJSELECTOR_ENUMS_H

namespace PersistentData
{
    enum tSimType
    {
        kAdult = 0,
        kChimp = 1,
        kCat = 2,
        kLargeDog = 3,
        kSmallDog = 4,
        kBoar = 5,

        kNumSimTypes
    };
} // namespace PersistentData

enum CatalogRating
{
    kCatalogRatingHunger = 0,
    kCatalogRatingComfort = 1,
    kCatalogRatingHygiene = 2,
    kCatalogRatingBladder = 3,
    kCatalogRatingEnergy = 4,
    kCatalogRatingFun = 5,
    kCatalogRatingRoom = 6,
    kCatalogRatingSkillCooking = 7,
    kCatalogRatingSkillMechanical = 8,
    kCatalogRatingSkillLogic = 9,
    kCatalogRatingSkillBody = 10,
    kCatalogRatingSkillCreativity = 11,
    kCatalogRatingSkillCharisma = 12,
    kCatalogRatingSkillCleaning = 13,
    kCatalogRatingScratch = 14,
    kCatalogRatingChew = 15,
    kCatalogRatingEnvironment = 16,
    kCatalogRatingSocial = 17,

    kCatalogRatingCount
};

#endif
