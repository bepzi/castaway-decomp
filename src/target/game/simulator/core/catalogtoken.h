#ifndef TARGET_GAME_SIMULATOR_CORE_CATALOGTOKEN_H
#define TARGET_GAME_SIMULATOR_CORE_CATALOGTOKEN_H

#include "common/base/core/e_locstring.h"

enum CatalogSort
{
    kCatalogSortNone = 0,
    kCatalogSortTools = 1,
    kCatalogSortResources = 2,
    kCatalogSortOtherPlans = 3,
    kCatalogSortFirepitStove = 4,
    kCatalogSortSeating = 5,
    kCatalogSortBeds = 6,
    kCatalogSortSurfaces = 7,
    kCatalogSortLighting = 8,
    kCatalogSortPlumbing = 9,
    kCatalogSortLeisure = 10,
    kCatalogSortHuts = 11,
    kCatalogSortWalls = 12,
    kCatalogSortDoors = 13,
    kCatalogSortWindows = 14,
    kCatalogSortRoofs = 15,
    kCatalogSortWallSegments = 16,
    kCatalogSortShirts = 17,
    kCatalogSortPants = 18,
    kCatalogSortHats = 19,
    kCatalogSortShoes = 20,
    kCatalogSortWaist = 21,
    kCatalogSortArm = 22,
    kCatalogSortJewelry = 23,
    kCatalogSortGlasses = 24,
    kCatalogSortBerriesAndCitrus = 25,
    kCatalogSortFruit = 26,
    kCatalogSortGrainsAndNuts = 27,
    kCatalogSortMeat = 28,
    kCatalogSortLargeFish = 29,
    kCatalogSortMediumFish = 30,
    kCatalogSortSmallFish = 31,
    kCatalogSortSpice = 32,
    kCatalogSortVegetables = 33
};

struct CatalogToken
{
    int m_ID;
    ELocString m_Name;
    ELocString m_Desc;
    unsigned int m_SmallIconID;
    unsigned int m_LargeIconID;
    int m_Sort;
};

#endif
