#include "target/game/simulator/core/objecttypeattributes.h"
#include "target/game/simulator/core/motive_enums.h"

#include "target/game/simulator/core/motivecurvemap.h"

ObjectTypeAttrBlock::ObjectTypeAttrBlock(int guid, int numAttr)
{
    fGUID = guid;
    fNumAttr = numAttr;
    if (numAttr >= 0 && numAttr < 32000)
    {
        fAttr = new signed short[numAttr];
    }
    else
    {
        fNumAttr = 0;
        fAttr = 0;
    }
    Clear();
}

ObjectTypeAttrBlock::~ObjectTypeAttrBlock() { delete[] fAttr; }

void ObjectTypeAttrBlock::Clear()
{
    for (int i = 0; i < fNumAttr; i++)
    {
        fAttr[i] = 0;
    }
}
