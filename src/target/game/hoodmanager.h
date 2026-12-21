#ifndef TARGET_GAME_HOODMANAGER_H
#define TARGET_GAME_HOODMANAGER_H

#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include <EASTL/vector.h>

class EFamilyConstructData;
class Family;
class Neighbor;
class ObjSelector;
class RelMatrix;
class cXPerson;

class EFamilyConstructData
{
public:
    EFamilyConstructData() { m_pFamilyName = NULL; }

    ENeighborhoodCustomChar m_simCustomData[kMaxSimsPerFamily];
    StackString2<256>* m_pFamilyName;
};

class HoodManager
{
public:
    static bool MoveInFamily(int iWhichHouse0, Family* f);
    static void UnmarkFamilyForDeletion(int iWhichHouse0, Family* f);
    static void EvictFamily(int iWhichHouse0, bool bRefundMoney);
    static bool ShouldObjectBeDeletedOnEvict(ObjSelector* sel);
    static bool ResetToPristine();
    static bool ResetNeighbors();
    static bool GetMatrix(Neighbor* n1, Neighbor* n2, RelMatrix** matrix, int* key);
    static void GetRelatedPeople(int player, cXPerson* pSelf, void* pPeople);

    static EFamilyConstructData* s_pFamilyConstructData;
};

class RelationsCmp
{
public:
    bool operator()(Neighbor* n1, Neighbor* n2) const;
    ~RelationsCmp();
    RelationsCmp(int);

    int m_player;
};

bool GuidIsOk(int guid);

#endif
