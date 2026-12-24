#ifndef TARGET_GAME_SIMULATOR_CORE_NEIGHBORHOOD_H
#define TARGET_GAME_SIMULATOR_CORE_NEIGHBORHOOD_H

#include "target/game/simulator/utility/stringbuffer2.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/bitflags.h"
#include "target/game/simulator/core/timeofday.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/goalunlock.h"
#include "target/game/simulator/core/lothelper.h"
#include "target/game/simcache.h"

class Family;
class FamilyImpl;
class FamilyInfo;
class GameTime;
class HouseInfo;
class IGoalUnlock;
class Neighbor;
class ObjSelector;
class ReconBuffer;
class SimCache;
class cSimulator;
class cXPerson;

class FamilyInfo
{
public:
    StackString2<128> mName;
    int mNetWorth;
    int mFriendCount;
    int mLotNumber;
};

class HouseInfo
{
public:
    HouseInfo() : mMoveInAllowed(false), mIsTutorial(false), mHasHouse(false), mPrice(0), mOccupants(-1) {}

    bool mMoveInAllowed;
    bool mIsTutorial;
    bool mHasHouse;
    int mPrice;
    int mOccupants;
    FamilyInfo mOccupantInfo;
    int mHouseNumber;
};

typedef eastl::vector<FamilyImpl*, eastl::allocator> FamilyList;

class NeighborList : public eastl::vector<Neighbor*, eastl::allocator>
{
public:
    ~NeighborList() { DeleteAll(); }
    void DeleteAll();
};

typedef eastl::vector<ObjSelector*, eastl::allocator> ObjSelectorList;

class Neighborhood
{
public:
    static const int kNumEventFlags1 = 1;
    static const int kNumEventFlags = 2;
    static const int kFirstIslandFamily = 1;
    static const int kLastIslandFamily = 7;

    enum EventFlag
    {
        kEventFlagDyeTutorialShown = 0
    };

    enum NeighborhoodVar
    {
        kNeighborhoodVarTutorialStage = 1,
        kNeighborhoodVarTutorialHouse = 2,
        kNeighborhoodVarPlayer1NeighborID = 4,
        kNeighborhoodVarTransitioningNeighborID = 5,
        kNeighborhoodVarStoryFlags = 6,
        kNeighborhoodVarMoveIntoHouseNum = 7,
        kNeighborhoodVarResidentHouseNum = 8,
        kNeighborhoodVarAspirationPointsLow = 12,
        kNeighborhoodVarAspirationPointsHigh = 13,
        kNeighborhoodVarUnknown14 = 14,
        kNeighborhoodVarUnknown15 = 15,
        kNeighborhoodVarUnknown16 = 16,
        kNeighborhoodVarUnknown17 = 17,
        kNeighborhoodVarUnknown18 = 18,
        kNeighborhoodVarPlayer2NeighborID = 19,
        kNeighborhoodVarTownGrowthLevel = 20,
        kNeighborhoodVarLastTransitionHour = 21,
        kNeighborhoodVarLastTransitionDay = 22,
        kNeighborhoodVarLastTransitionMinute = 23,
        kNeighborhoodVarLastTransitionMonth = 24,
        kNeighborhoodVarLastTransitionYear = 25,
        kNeighborhoodVarVehicleType = 34,
        kNeighborhoodVarTransitionType = 35,

        kNeighborhoodVarCount
    };

public:
    virtual ~Neighborhood();
    virtual signed short GetNeighborData(short neighborID, short dataIndex, const short** ref);
    signed short GetNeighborhoodVar(int i) const { return fVars[i]; }
    signed short& GetNeighborhoodVarRef(int i) { return fVars[i]; }
    void SetNeighborhoodVar(int i, short val) { fVars[i] = val; }
    Neighbor* GetPlayer1Neighbor() { return FindNeighborByID(fVars[kNeighborhoodVarPlayer1NeighborID]); }
    Neighbor* GetPlayer2Neighbor() { return FindNeighborByID(fVars[kNeighborhoodVarPlayer2NeighborID]); }
    bool IsTutorialActive() const { return fVars[kNeighborhoodVarTutorialStage] != 0; }
    int GetNumNeighborHouses() { return fNeighborHouses.size(); }
    int GetNeighborHouseByIndex(int iIndex)
    {
        if (iIndex >= fNeighborHouses.size())
        {
            iIndex = fNeighborHouses.size() - 1;
        }
        return fNeighborHouses[iIndex];
    }
    void SetHouseNum(int houseNum) { fHouseNum = houseNum; }
    bool IsNoHouseLoaded() const { return fHouseNum == 0; }
    static bool IsFreeplayLot(int) { return true; }
    bool IsEndSlideShowUp() { return false; }
    IGoalUnlock* GetGoalAndUnlockData() { return &m_goalUnlock; }
    void ResetFlagsForLot(int lot) { m_LotHelper.ResetFlagsForLot(lot); }
    void FlagDatasetForLot(unsigned int id, int lot, bool b) { m_LotHelper.FlagDatasetForLot(id, lot, b); }
    Neighborhood();
    void RelationshipsChanged(Neighbor* n);
    void PostSim();
    void Unload();
    int Load(NghResFile* pFile);
    int GetNumberOfFamiliesOnIslands();
    void UpdateFamilyNumbers();
    int Save(NghResFile* pFile, int version);
    void DoStream(ReconBuffer* r, int version);
    Neighbor* FindNeighborByID(int id);
    Neighbor* FindNeighborByGUID(int guid);
    Neighbor* FindNeighborByType(const ObjSelector* sel);
    Neighbor* AddNewNeighbor(ObjSelector* sel);
    void LoadPersistentData(cXPerson* person);
    void RemoveNeighborRelationships(Neighbor* n);
    void RemoveNeighbor(Neighbor* n);
    void SavePersistentData(cXPerson* person);
    ObjSelector* GetNeighborSelector(int id);
    signed short GetNextNeighborID(short startID);
    Family* GetFamily(int number);
    Family* GetFamilyInHouse(int houseNumber);
    int GetNumFamilies();
    int GetNextUnusedFamilyNum();
    Family* GetFamilyByIndex(int index);
    Family* MakeNewFreePlayFamily(int nFamilyNum);
    Family* BaseMakeNewFamily(bool bFreePlay, int number);
    int RemoveFamily(Family* f);
    int AddToFamily(Neighbor* n, Family* f);
    int RemoveFromFamily(Neighbor* n, bool bSilent);
    int AddNewCharacter(Neighbor** outNewNeighbor, bool bIsPet);
    int DeleteCharacter(Neighbor* n);
    int CountCharacters();
    int GetFamilyFriendsCount(Family* family);
    int GetFamilyNetWorth(Family* family);
    SimCache& GetSimCache();
    int GetTotalAspirationPoints() const;
    void SetTotalAspirationPoints(int points);
    int GetPlayer1AspirationPoints() const;
    void SetPlayer1AspirationPoints(int points);
    int GetPlayer2AspirationPoints() const;
    void SetPlayer2AspirationPoints(int points);
    int MoveIn(Family* f, int houseNum, bool bIsTransition);
    void UpdateFamilyFriendsCount(Family* f);
    int GetNumberOfPeopleOnIslands();
    int GetHousePrice(cSimulator* sim) const;
    bool GetFamilyInfo(Family* f, FamilyInfo* info, bool inNgh) const;
    bool GetFamilyInfo(int number, FamilyInfo* info);
    bool GetHouseInfo(NghResFile* pFile, int houseNumber, HouseInfo* info);
    bool GetHouseInfo(NghResFile* pFile, HouseInfo* info);
    bool GetHouseFileInfo(NghResFile* inFile, int* price, bool* isTutorial, bool* hasHouse, bool* moveInAllowed);
    static bool compareHouses(const int& h1, const int& h2);
    int LoadHouse(NghResFile* pFile, int houseNum, Globs::TransitionType transitionType);
    int SaveHouse(NghResFile* pFile);
    int GetHouseNumber();
    void GetLotPosition(int lot, int* x, int* y);
    void UpdateInstanceVisitorTypes();
    bool GetEventFlag(int flag);
    void SetEventFlag(int flag, bool b);
    void AddRefObjectsInLot(int lot) { m_LotHelper.AddRefObjectsInLot(lot); }
    void DelRefObjectsInLot(int lot) { m_LotHelper.DelRefObjectsInLot(lot); }
    const GameTime& GetLastTransitionSimulatorTime() const { return m_lastTransitionSimulatorTime; }
    void SetLastTransitionSimulatorTime(const GameTime& t) { m_lastTransitionSimulatorTime = t; }

    NeighborList fNeighbors;
    signed short fVars[kNeighborhoodVarCount];

private:
    StackString2<32> fNeighborhoodName;
    eastl::vector<int, eastl::allocator> fNeighborHouses;
    FamilyList fFamilies;
    int fHouseNum;
    GoalUnlock m_goalUnlock;
    BitFlags<unsigned int> m_nEventFlags1;
    BitFlags<unsigned int> m_nEventFlags2;
    signed short m_nOldTransitionType;
    SimCache m_SimCache;
    LotHelper m_LotHelper;
    GameTime m_lastTransitionSimulatorTime;
};

#endif
