#ifndef TARGET_GAME_SIMULATOR_CORE_LOTMANAGER_H
#define TARGET_GAME_SIMULATOR_CORE_LOTMANAGER_H

#include "target/game/simulator/core/timeofday.h"
#include "target/game/global.h"
#include "target/game/simulator/core/lottolottransition.h"
#include "target/game/eorhouse.h"

enum LotTransitionID
{
    kLotTransitionBramblesUnclearedForward = 1,
    kLotTransitionBramblesUnclearedBackward = 2,
    kLotTransitionBramblesClearedForward = 3,
    kLotTransitionBramblesClearedBackward = 4,
    kLotTransitionBasicPathLot5To6 = 11,
    kLotTransitionBasicPathLot6To5 = 12,
    kLotTransitionBasicPathLot6To7 = 13,
    kLotTransitionBasicPathLot7To6 = 14,
    kLotTransitionRaftForward = 15,
    kLotTransitionRaftBackward = 16,
    kLotTransitionSecretPassageForward = 21,
    kLotTransitionSecretPassageBackward = 22,
    kLotTransitionSkullRockForward = 25,
    kLotTransitionSkullRockBackward = 26,
    kLotTransitionSecretDoorForward = 29,
    kLotTransitionSecretDoorBackward = 30,
    kLotTransitionBasicPathLot12To16 = 31,
    kLotTransitionBasicPathLot16To12 = 32,
    kLotTransitionRopeBridgeForward = 33,
    kLotTransitionRopeBridgeBackward = 34,
    kLotTransitionChasmForward = 35,
    kLotTransitionChasmBackward = 36,
    kLotTransitionCanoeForward = 43,
    kLotTransitionCanoeBackward = 44,
    kLotTransitionSteamVentForward = 49,
    kLotTransitionSteamVentBackward = 50,
    kLotTransitionBasicPathLot26To27 = 53,
    kLotTransitionBasicPathLot27To26 = 54,
    kLotTransitionCliffDiveDive = 57,
    kLotTransitionCliffDiveClimbBack = 58,
    kLotTransitionAncientStaircaseUpperHalfDownward = 67,
    kLotTransitionAncientStaircaseUpperHalfUpward = 68,
    kLotTransitionAncientStaircaseBottomHalfUpward = 69,
    kLotTransitionAncientStaircaseBottomHalfDownward = 70,
    kLotTransitionCatamaranIslandEscape = 71,
    kLotTransitionDoNotUse = 72
};

enum LotTransitionFlag
{
    kLotTransitionFlagOpen = 1 << 0,
    kLotTransitionFlagUnlocked = 1 << 1,
    kLotTransitionFlagUsed = 1 << 2
};

enum LotFlag
{
    kLotFlagVisited = 1 << 0,
    kLotFlagHasTiki = 1 << 1
};

class LotManager;
class LotToLotTransition;
class ReconBuffer;

struct LotData
{
    signed short flags;
    int epochSecondsAtLastExit;
};

class LotManager
{
public:
    static const int kNumLots = LotToLotTransition::kNumLots;
    static const int kNumLotTransitions = LotToLotTransition::kNumTransitions;

public:
    static LotManager* Instance();
    LotManager();
    void Reset();
    bool HasLotBeenVisited(short lotID);
    bool DoesLotHaveTiki(short lotID);
    signed short WhereIsHomeTiki();
    bool IsTransitionOpen(int transitionID, bool checkLocked);
    bool HasTransitionBeenUsed(short transitionID);
    void TransitionUsed(short transitionID);
    void EventHappened(short event);
    void LotEntered(short lotID);
    void SetLotExitTimeNow();
    void SetTimeSinceLastLotExit();
    int GetEpochSecondsAtLastExit(short lotID);
    bool CanSimGetToLot(short neighborID,
                        signed char sourceLot,
                        signed char destLot,
                        short& energyCost,
                        float& timeCost,
                        unsigned char* pTransitions);
    void DoStream(ReconBuffer* rb, int);
    void UnlockEverything();
    void PerformLotToLotTransition(short nNeighborID,
                                   signed char nSourceLot,
                                   signed char nDestLot,
                                   signed char nTransitionID);
    void ApplyDamageOverTimeOnLotLoad(signed char nDestLot);

private:
    LotData m_lotData[kNumLots];
    signed short m_homeTikiLot;
    signed char m_transitionData[kNumLotTransitions];
    LotToLotTransition* m_lotTransitions;

    static LotManager* s_LotManager;
};

#endif
