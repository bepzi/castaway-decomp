#ifndef TARGET_GAME_SIMULATOR_CORE_OBJECTMODULE_H
#define TARGET_GAME_SIMULATOR_CORE_OBJECTMODULE_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/game/simulator/core/commander.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/slots.h"
#include "target/game/simulator/qdata/objdefinition_enums.h"

class CTilePt;
class Neighbor;
class ObjSelector;
class ReconBuffer;
class RoutingSlot;
class cXMTObject;
class cXObject;
class cXPerson;
class cXPortal;
class iResFile;

class ObjectModule : public Commander
{
public:
    static const int kObjectMapSize = 64;
    static const int kMaxSimMemoryValue = 7;

    static const int kMaxHighPile = 16;

    enum SimMemory
    {
        kSimMemoryNone = -1,
        kSimMemoryFear = 0,
        kSimMemoryHate = 1,
        kSimMemoryJealousy = 2,
        kSimMemoryPissedOff = 3,
        kSimMemoryDisgust = 4,
        kSimMemoryLove = 5,
        kSimMemoryCrush = 6,
        kSimMemoryFriendship = 7,

        kSimMemoryCount
    };

    enum SimFlag
    {
        kSF_Enabled = 1 << 0,
        kSF_Independent = 1 << 1,
        kSF_HasError = 1 << 2,
        kSF_HasAutonomous = 1 << 3
    };

    enum IdleStatus
    {
        kIdleStatusNone = -1,
        kIdleStatusCleared = -2
    };

public:
    virtual ~ObjectModule() {}
    virtual bool DoCommand(short cmd, int info);
    cXObject* GetDisabler(int i) { return fDisablers[i]; }
    signed short AddObject(cXObject* obj, short newID) { return AddObject(obj, newID, false); }
    bool IsKillingAllObjects() const { return m_KillingAllObjects; }
    cXObject* GetFirst() { return fFirst; }
    cXObject* FindMailbox() { return GetObjectByGUID(kGUID_mailbox); }
    cXPerson* GetPeople(int i) { return fPeople[i]; }
    int GetNumPeople() { return fPeople.size(); }
    cXPortal* GetPortal(int i) const { return fPortals[i]; }
    int GetNumPortals() const { return fPortals.size(); }
    RoutingSlot& GetGlobalRoutingSlot(int i) { return fGlobalRoutingSlots[i]; }
    int GetNumGlobalRoutingSlots() { return fGlobalRoutingSlots.size(); }
    int GetSimMemory(int a, int b, int memID);
    void SetSimMemory(int, int, int, int);
    int GetDominantMemory(int a, int b, int c);
    void SkillAccessed(cXPerson*, int, bool) {}
    void MotiveAccessed(cXPerson*, int, bool) {}
    void PersonalityAccessed(cXPerson*, int, bool) {}
    void RelationshipAccessed(cXObject*, cXObject*, int, bool) {}
    cXObject* GetTutorialObject() { return fTutorialObject; }
    ObjectModule();
    int Save(iResFile* pFile);
    int Load(iResFile* pFile);
    void killDemolishedObjects(iResFile* pFile);
    void PostLoad(iResFile* pFile, int version, Globs::TransitionType transitionType);
    void SelectPlayerSims();
    void DoReconObject(ReconBuffer* r, cXObject** obj);
    void DoReconPerson(ReconBuffer* r, cXPerson** p);
    void DoStream(ReconBuffer* r, int version);
    void Init();
    void LoadGlobalRoutingSlots();
    void Destroy();
    cXObject* GetObjectByGUID(int inGUID);
    cXPerson* GetPersonByGUID(int guid);
    cXObject* ConstructObject(ObjSelector* sel, cXMTObject* mtLead);
    signed short MakeNewOutOfWorldObject(ObjSelector* objSel, short* pIDToUse);
    void KillOutOfWorldObject(short id, bool multiPart);
    void KillObject(short id);
    void KillQueueFlush();
    bool PostSim(bool skipFlush);
    void DayChanged();
    void UpdateRooms(int inLevel);
    void UpdateInteractionInfluences();
    int KillAllObjects();
    int KillObjectsOutsideBounds(int minX, int minY, int maxX, int maxY);
    void UpdateSimObjects();
    void AddToKillQueue(short id, bool cleanup);
    bool IsFamilyMemberAwakeAndVisible();
    signed short AddObject(cXObject* obj, short newID, bool eol);
    void RemoveObject(cXObject* obj);
    void DisableBuyAndBuild(cXObject* disabler);
    void EnableBuyAndBuild(cXObject* enabler);
    bool CheckIntegrity();
    void ClearAwarenessOfObject(cXObject* objToBeCleared);
    void CleanupPeople(cXObject* respect);
    void BroadcastMessage(const char* message, int param);
    void ShowSituationInfo(short personID);
    void UpdateWallAdjacencies();
    void InvalidateAllRoutes();
    void RelationshipAccessed(Neighbor* from, Neighbor* to, int, bool changed);
    void OffsetObjectMap(const CTilePt& inOffset);
    void OffsetWorld(const CTilePt& inOffset);
    bool SetTutorialObject(cXObject* obj);
    cXObject* GetObjectByCategory(short category);
    void ComputeStats(int* familyObjectsValue,
                      int* lotObjectsValue,
                      bool* outHasPhone,
                      bool* outHasBaby,
                      bool* hasUserPlacedObjects);
    bool IsSelectionSwitchingAllowed();
    bool IsValidObject(const cXObject* object);
    void AdvanceSelectedPerson();
    cXPerson* GetSelectedPerson();
    void ClearIdleStatus(int id);
    void SetSimFlag(int id, ObjectModule::SimFlag flag, bool on);
    bool GetSimFlag(int id, ObjectModule::SimFlag flag);
    int GetIdleStatus(int id);
    void SetIdleStatus(int id, int ticks);
    cXObject* GetObjectFromID(int id);
    signed short GetTileObjectID(const CTilePt& in);
    void SetTileObjectID(const CTilePt& in, short objID);
    cXPerson* CreateNeighbor(Neighbor* n);
    cXObject* GetObject(int id);
    int GetNumObjects();
    cXPerson* GetNextPerson(unsigned short personID);
    bool IsBuyAndBuildDisabled() { return fDisablers.size(); }

    void ClearKillQueue() { fKillQueue.clear(); }

    bool fInited;
    bool fPersonRelationshipsChanged;
    eastl::vector<int, eastl::allocator> fIdleMap;
    cXObject* fFirst;
    cXObject* fLast;
    signed short fObjectMap[kObjectMapSize][kObjectMapSize];
    eastl::vector<cXObject*, eastl::allocator> fDisablers;
    eastl::vector<short, eastl::allocator> fKillQueue;
    eastl::vector<cXPerson*, eastl::allocator> fPeople;
    eastl::vector<cXPortal*, eastl::allocator> fPortals;
    eastl::vector<RoutingSlot, eastl::allocator> fGlobalRoutingSlots;
    cXObject* fTutorialObject;
    bool m_clearingWorld;

private:
    eastl::vector<cXObject*, eastl::allocator> fObjectTable;
    cXObject* highPile[kMaxHighPile];
    bool m_KillingAllObjects;
};

#endif
