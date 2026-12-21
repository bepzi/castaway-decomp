#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/core/objectplacement.h"
#include "target/game/simulator/core/object.h"

unsigned char PlacementSpec::sLookingForRoof;

PlacementSpec::PlacementSpec(cXObject* obj) { obj->GetPlacementSpec(this); }

PlacementSpec::PlacementSpec(bool) { inWorld = false; }

PlacementSpec::PlacementSpec(const FTilePt& loc, int inLevel, cXObject* inContainer, int inSlotNum)
{
    inWorld = true;
    location = loc;
    if (inContainer)
    {
        ObjectSlot* objslot = inContainer->GetObjectSlot(inSlotNum);
        if (objslot && !objslot->IsTS2ObjectSlot())
        {
            location = inContainer->GetLocation();
        }
    }
    container = inContainer;
    slotNum = inContainer ? inSlotNum : -1;
    level = inLevel;
}

HierarchySite::HierarchySite(const PlacementSpec* ps)
{
    slotNum = ps->slotNum;
    inWorld = ps->inWorld;
    if (slotNum != -1)
    {
        slotNum += 1;
    }
    location = ps->location;
    level = ps->level;
    container = ps->container;
}

HierarchySite::HierarchySite(cXObject* obj) { obj->HierGetSite(this); }

HierarchySite::HierarchySite(cXObject* inContainer, const FTilePt& loc, int inSlotNum)
{
    container = inContainer;
    slotNum = inSlotNum;
    location = loc;
    level = container->GetLevel();
    inWorld = true;
}
