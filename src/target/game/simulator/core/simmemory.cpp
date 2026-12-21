#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/person.h"
#include "relmatrix.h"
#include "neighborhood.h"
#include "neighbor.h"
#include "globs.h"
#include "target/game/simulator/core/simmemory.h"

int GetIndividualMemory(int a, int b) { return (a >> (b * 3)) & 7; }

static void SetupMatrixAndKey(int neighborId, int neighbor2Id, RelMatrix*& matrix, int& key)
{
    Neighborhood* ngh = GetNeighborhood();
    Neighbor* neighbor = ngh->FindNeighborByID(neighborId);
    ngh->FindNeighborByID(neighbor2Id);
    matrix = &neighbor->GetRelations();
    key = neighbor2Id;
    if (matrix->GetArraySize(key) <= 2)
    {
        matrix->SetArraySize(key, 3);
        matrix->GetArraySize(key);
    }
}

int cXPerson::GetSimMemory(cXPerson* person2, int memID)
{
    int neighborId = GetNeighborID();
    int neighbor2Id = person2->GetNeighborID();
    return GetObjectModule()->GetSimMemory(neighborId, neighbor2Id, memID);
}

void cXPerson::SetSimMemory(cXPerson* person2, int memID, int memValue)
{
    int neighborId = GetNeighborID();
    int neighbor2Id = person2->GetNeighborID();
    GetObjectModule()->SetSimMemory(neighborId, neighbor2Id, memID, memValue);
}

int cXPerson::GetDominantMemory(cXPerson* person2, int threshold)
{
    int neighborId = GetNeighborID();
    int neighbor2Id = person2->GetNeighborID();
    return GetObjectModule()->GetDominantMemory(neighborId, neighbor2Id, threshold);
}

int ObjectModule::GetSimMemory(int a, int b, int memID)
{
    RelMatrix* matrix = NULL;
    int key = 0;
    SetupMatrixAndKey(a, b, matrix, key);
    int relationship = matrix->GetValue(key, 0);
    switch (memID)
    {
        case kSimMemoryPissedOff:
            if (relationship < Neighbor::sRelationshipLevelMin[2])
                return kMaxSimMemoryValue;
            break;
        case kSimMemoryFriendship:
            if (relationship >= Neighbor::sRelationshipLevelMin[6])
                return kMaxSimMemoryValue;
            break;
    }
    return 0;
}

void ObjectModule::SetSimMemory(int, int, int, int) {}

int ObjectModule::GetDominantMemory(int a, int b, int c)
{
    RelMatrix* matrix = NULL;
    int key;
    SetupMatrixAndKey(a, b, matrix, key);
    int relationship = matrix->GetValue(key, 0);
    if (relationship >= Neighbor::sRelationshipLevelMin[Rel_Friend])
        return kMaxSimMemoryValue;
    return relationship < Neighbor::sRelationshipLevelMin[Rel_Enemy] ? 3 : -1;
}
