#include "target/game/simulator/core/objectiterator.h"

void ObjectIterator::init(const CTilePt& location, ObjectIterator::IterateType type)
{
    short objectID = GetObjectModule()->GetTileObjectID(location);
    fCurrent = fRoot = GetObjectModule()->GetObjectFromID(objectID);
    fType = type;
}

ObjectIterator::ObjectIterator(cXObject* p0, ObjectIterator::IterateType p1)
{
    fRoot = p0;
    fCurrent = p0;
    fType = p1;
}

ObjectIterator& ObjectIterator::operator++()
{
    cXObject* examineObj = fCurrent;
    if (examineObj == NULL)
    {
        return *this;
    }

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
                if (fCurrent)
                {
                    break;
                }
            } while (examineSlot < slotCount);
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
