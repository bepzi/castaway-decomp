#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/person.h"
#include "relmatrix.h"
#include "neighborhood.h"
#include "neighbor.h"
#include "globs.h"
#include "target/game/simulator/core/simmemory.h"

static const int kBitsPerSimMemory = 3;

int GetIndividualMemory(int a, int b) { return (a >> (b * kBitsPerSimMemory)) & ObjectModule::kMaxSimMemoryValue; }

static void SetupMatrixAndKey(int neighborId, int neighbor2Id, RelMatrix*& matrix, int& key)
{
    Neighborhood* ngh = GetNeighborhood();
    Neighbor* neighbor = ngh->FindNeighborByID(neighborId);
    ngh->FindNeighborByID(neighbor2Id);
    matrix = &neighbor->GetRelations();
    key = neighbor2Id;
    if (matrix->GetArraySize(key) <= Neighbor::kRelVarMemory)
    {
        matrix->SetArraySize(key, Neighbor::kRelVarMemory + 1);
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
    int relationship = matrix->GetValue(key, Neighbor::kRelVarValue);

    switch (memID)
    {
        case kSimMemoryPissedOff:
            if (relationship < Neighbor::sRelationshipLevelMin[Rel_Enemy])
                return kMaxSimMemoryValue;
            break;
        case kSimMemoryFriendship:
            if (relationship >= Neighbor::sRelationshipLevelMin[Rel_Friend])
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
    int relationship = matrix->GetValue(key, Neighbor::kRelVarValue);
    if (relationship >= Neighbor::sRelationshipLevelMin[Rel_Friend])
        return kSimMemoryFriendship;
    return relationship < Neighbor::sRelationshipLevelMin[Rel_Enemy] ? kSimMemoryPissedOff : kSimMemoryNone;
}
