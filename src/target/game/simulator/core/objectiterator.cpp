#include "target/game/simulator/core/objectiterator.h"

void ObjectIterator::init(const CTilePt& location, ObjectIterator::IterateType type)
{
    short objectID = GetObjectModule()->GetTileObjectID(location);
    fCurrent = fRoot = GetObjectModule()->GetObjectFromID(objectID);
    fType = type;
}

ObjectIterator::ObjectIterator(cXObject* root, ObjectIterator::IterateType type)
{
    fRoot = root;
    fCurrent = root;
    fType = type;
}

bool ObjectIterator::matches(cXObject* obj) const
{
    switch (fType)
    {
        case kAll:
            return obj != NULL;
        default:
            return false;
    }
}

ObjectIterator& ObjectIterator::operator++()
{
    if (fCurrent == NULL)
    {
        return *this;
    }

    cXObject* examineObj = fCurrent;
    int examineSlot = 0;
    do
    {
        int slotCount = examineObj->HierCountSlots();
        if (examineSlot < slotCount)
        {
            do
            {
                fCurrent = examineObj->HierGetChild(examineSlot);
                examineSlot++;
            } while (fCurrent == NULL && examineSlot < slotCount);
        }

        if (fCurrent == NULL)
        {
            if (examineObj == fRoot)
            {
                return *this;
            }

            HierarchySite hs(examineObj);
            examineObj = hs.container;
            examineSlot = hs.slotNum + 1;
        }
    } while (fCurrent == NULL);

    return *this;
}
