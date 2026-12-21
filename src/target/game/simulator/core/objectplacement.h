#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTPLACEMENT_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTPLACEMENT_H

#include "target/game/simulator/core/tiles.h"

class cXObject;

class PlacementSpec
{
public:
    PlacementSpec(cXObject* obj);
    PlacementSpec(bool);
    PlacementSpec(const FTilePt& loc, int inLevel, cXObject* inContainer, int inSlotNum);

    bool inWorld;
    FTilePt location;
    cXObject* container;
    int slotNum;
    int level;

    static unsigned char sLookingForRoof;
};

class HierarchySite
{
public:
    HierarchySite(const PlacementSpec* ps);
    HierarchySite(cXObject* obj);
    HierarchySite(cXObject* inContainer, const FTilePt& loc, int inSlotNum);

    bool inWorld;
    FTilePt location;
    cXObject* container;
    int slotNum;
    int level;
};

#endif
