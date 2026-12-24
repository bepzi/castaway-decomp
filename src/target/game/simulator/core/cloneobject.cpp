#include "target/game/simulator/core/cloneobject.h"
#include "target/game/simulator/core/mtobject.h"
#include "target/game/simulator/core/relmatrix.h"

void CopyRelationships(cXMTObject* source, cXMTObject* dest)
{
    RelMatrix& relations = source->GetFirstMultiTileObject()->GetRelMatrix();
    RelMatrix& destRelations = dest->GetFirstMultiTileObject()->GetRelMatrix();
    if (&relations == &destRelations)
    {
        return;
    }

    for (int i = 0; i < relations.CountKeys(); i++)
    {
        int key = relations.GetNthKey(i);
        destRelations.SetArraySize(key, relations.GetArraySize(key));
        for (int index = 0; index < relations.GetArraySize(key); index++)
        {
            destRelations.SetValue(key, index, relations.GetValue(key, index));
        }
    }
}
