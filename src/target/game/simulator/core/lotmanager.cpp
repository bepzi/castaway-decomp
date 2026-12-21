#include "target/game/simulator/core/lotmanager.h"
#include "target/game/simulator/core/timeofday.h"
#include "target/game/global.h"
#include "target/game/simulator/core/lottolottransition.h"
#include "target/game/eorhouse.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "common/base/core/iconsoleunknown.h"
#include <string.h>
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/igoalunlock.h"
#include "target/game/simulator/qdata/weatherdata.h"
#include "target/game/simulator/objectdata/resourceids.h"
#include "common/base/core/e_debug.h"

LotManager* LotManager::s_LotManager;

LotManager* LotManager::Instance()
{
    if (!s_LotManager)
    {
        s_LotManager = new LotManager;
    }
    return s_LotManager;
}

LotManager::LotManager()
{
    m_homeTikiLot = -1;
    m_lotTransitions = new LotToLotTransition;
    m_lotTransitions->Initialize();
}

void LotManager::Reset()
{
    memset(m_transitionData, 0, sizeof(m_transitionData));
    memset(m_lotData, 0, sizeof(m_lotData));
    ObjectFolder* objFolder = GetObjectFolder();
    ObjSelector* os = objFolder->GetSelectorByGUID(kGUID_portal_basic);
    unsigned int fileID = os->GetSemiNamespaceID();
    NamespaceSelector* ns = objFolder->GetNamespaceSelector(fileID);
    ConsoleAutoRefCount<ObjectDataBehaviorConstants> startingLockedTransitions(
        ns->GetBehaviorConstants(kTransitionDefaultLockedStateID));
    E_ASSERT(startingLockedTransitions != NULL);
    LotEntered(1);
    for (unsigned char transitionID = 1; transitionID < startingLockedTransitions->CountValues(); transitionID++)
    {
        if (startingLockedTransitions->GetValue(transitionID) == 0)
        {
            m_transitionData[transitionID - 1] |= kLotTransitionFlagOpen;
        }
        if (transitionID != kLotTransitionRaftForward && transitionID != kLotTransitionSecretPassageForward &&
            transitionID != kLotTransitionSecretPassageBackward && transitionID != kLotTransitionSkullRockForward &&
            transitionID != kLotTransitionSkullRockBackward && transitionID != kLotTransitionBasicPathLot12To16 &&
            transitionID != kLotTransitionBasicPathLot16To12 && transitionID != kLotTransitionChasmForward &&
            transitionID != kLotTransitionChasmBackward && transitionID != kLotTransitionSteamVentForward &&
            transitionID != kLotTransitionSteamVentBackward && transitionID != kLotTransitionCliffDiveDive &&
            transitionID != kLotTransitionCliffDiveClimbBack && transitionID != kLotTransitionCatamaranIslandEscape &&
            transitionID != kLotTransitionDoNotUse)
        {
            m_transitionData[transitionID - 1] |= kLotTransitionFlagUnlocked;
        }
    }
}

bool LotManager::HasLotBeenVisited(short lotID)
{
    if (lotID <= 0 || lotID > kNumLots)
    {
        return false;
    }
    return (m_lotData[lotID - 1].flags & kLotFlagVisited) > 0;
}

bool LotManager::DoesLotHaveTiki(short lotID)
{
    if (lotID <= 0 || lotID > kNumLots)
    {
        return false;
    }
    return (m_lotData[lotID - 1].flags & kLotFlagHasTiki) > 0;
}

signed short LotManager::WhereIsHomeTiki() { return m_homeTikiLot; }

bool LotManager::IsTransitionOpen(int transitionID, bool checkLocked)
{
    if (transitionID <= 0 || transitionID >= kNumLotTransitions)
    {
        return false;
    }
    int index = transitionID - 1;
    if (checkLocked)
    {
        return (m_transitionData[index] & kLotTransitionFlagOpen) > 0 &&
               (m_transitionData[index] & kLotTransitionFlagUnlocked) > 0;
    }
    return (m_transitionData[index] & kLotTransitionFlagOpen) > 0;
}

bool LotManager::HasTransitionBeenUsed(short transitionID)
{
    if (transitionID <= 0 || transitionID >= kNumLotTransitions)
    {
        return false;
    }
    return (m_transitionData[transitionID - 1] & kLotTransitionFlagUsed) > 0;
}

void LotManager::TransitionUsed(short transitionID)
{
    if (transitionID <= 0 || transitionID >= kNumLotTransitions)
    {
        return;
    }
    m_transitionData[transitionID - 1] |= kLotTransitionFlagUsed;
}

void LotManager::EventHappened(short event)
{
    switch (event)
    {
        case kPlanEventUnknown0:
        case kPlanEventEarthquake:
        case kPlanEventHurricane:
            break;
        case kPlanEventTikiMade:
        {
            int currentLot = (unsigned short)_globals._pCurHouse->GetLotNum() - 1;
            m_lotData[currentLot].flags |= kLotFlagHasTiki;
            break;
        }
        case kPlanEventHomeTikiLit:
        {
            int currentLot = (unsigned short)_globals._pCurHouse->GetLotNum() - 1;
            if (!(m_lotData[currentLot].flags & kLotFlagHasTiki))
            {
                m_lotData[currentLot].flags |= kLotFlagHasTiki;
            }
            m_homeTikiLot = GetNeighborhood()->GetHouseNumber();
            break;
        }
        case kPlanEventBramblesOpened:
            m_transitionData[kLotTransitionBramblesUnclearedForward - 1] &= ~kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBramblesUnclearedBackward - 1] &= ~kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBramblesClearedForward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBramblesClearedBackward - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventRaftMade:
            m_transitionData[kLotTransitionRaftForward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionRaftBackward - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventRopeBridgeMade:
            m_transitionData[kLotTransitionRopeBridgeForward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionRopeBridgeBackward - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventCanoeMade:
            m_transitionData[kLotTransitionCanoeForward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionCanoeBackward - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventAncientStaircaseOpened:
            m_transitionData[kLotTransitionAncientStaircaseUpperHalfDownward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionAncientStaircaseUpperHalfUpward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionAncientStaircaseBottomHalfUpward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionAncientStaircaseBottomHalfDownward - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventForgeRepaired:
        {
            m_transitionData[kLotTransitionBasicPathLot5To6 - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBasicPathLot7To6 - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBasicPathLot6To5 - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBasicPathLot6To7 - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBasicPathLot26To27 - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionBasicPathLot27To26 - 1] |= kLotTransitionFlagOpen;
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            if (unlocks)
            {
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialBigEarthquake);
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kGoalRepairCeremonialForge);
            }
            break;
        }
        case kPlanEventSteamVentOpened:
            m_transitionData[kLotTransitionSteamVentForward - 1] |= kLotTransitionFlagOpen | kLotTransitionFlagUnlocked;
            m_transitionData[kLotTransitionSteamVentBackward - 1] |=
                kLotTransitionFlagOpen | kLotTransitionFlagUnlocked;
            break;
        case kPlanEventQuicksandOpened:
            m_transitionData[kLotTransitionBasicPathLot12To16 - 1] |= kLotTransitionFlagUnlocked;
            m_transitionData[kLotTransitionBasicPathLot16To12 - 1] |= kLotTransitionFlagUnlocked;
            break;
        case kPlanEventSecretPassageOpened:
            m_transitionData[kLotTransitionSecretPassageForward - 1] |=
                kLotTransitionFlagOpen | kLotTransitionFlagUnlocked;
            m_transitionData[kLotTransitionSecretPassageBackward - 1] |=
                kLotTransitionFlagOpen | kLotTransitionFlagUnlocked;
            break;
        case kPlanEventSkullRockOpened:
            m_transitionData[kLotTransitionSkullRockForward - 1] |= kLotTransitionFlagOpen | kLotTransitionFlagUnlocked;
            m_transitionData[kLotTransitionSkullRockBackward - 1] |=
                kLotTransitionFlagOpen | kLotTransitionFlagUnlocked;
            break;
        case kPlanEventCatamaranMade:
            m_transitionData[kLotTransitionCatamaranIslandEscape - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionDoNotUse - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventSecretDoorOpened:
            m_transitionData[kLotTransitionSecretDoorForward - 1] |= kLotTransitionFlagOpen;
            m_transitionData[kLotTransitionSecretDoorBackward - 1] |= kLotTransitionFlagOpen;
            break;
        case kPlanEventRadioMade:
        {
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            if (unlocks)
            {
                unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialRadioMade);
            }
            break;
        }
    }
}

void LotManager::LotEntered(short lotID)
{
    if (lotID <= 0 || lotID > kNumLots)
    {
        return;
    }
    int index = lotID - 1;
    if (!(m_lotData[index].flags & kLotFlagVisited))
    {
        m_lotData[index].flags |= kLotFlagVisited;
        GameTime lotNowTime;
        lotNowTime.SetToCurrentTime();
        m_lotData[index].epochSecondsAtLastExit = lotNowTime.GetSecondsSinceEpoch();
        if (lotID > kLotFirstBeach)
        {
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockEnergy);
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeTutorial, IGoalUnlock::kTutorialMotiveUnlockHunger);
        }
        if (lotID > kLotWestBeach)
        {
            IGoalUnlock* unlocks = GetNeighborhood()->GetGoalAndUnlockData();
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kMiscUnlockSocialMotive);
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kMiscUnlockComfortMotive);
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kMiscUnlockHygieneMotive);
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kMiscUnlockFunMotive);
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kMiscUnlockRoomMotive);
            unlocks->GrantUnlock(IGoalUnlock::kUnlockTypeGoal, IGoalUnlock::kMiscUnlockBladderMotive);
        }
    }
}

void LotManager::SetLotExitTimeNow()
{
    int lotID = _globals._pCurHouse->GetLotNum();
    GameTime lotExitTime;
    lotExitTime.SetToCurrentTime();
    m_lotData[lotID - 1].epochSecondsAtLastExit = lotExitTime.GetSecondsSinceEpoch();
}

void LotManager::SetTimeSinceLastLotExit()
{
    int lotID = _globals._pCurHouse->GetLotNum();
    int index = lotID - 1;
    if (index < 0 || index >= kNumLots)
    {
        return;
    }
    {
        if (!(m_lotData[index].flags & kLotFlagVisited))
        {
            GameTime lotNowTime;
            lotNowTime.SetToCurrentTime();
            m_lotData[index].epochSecondsAtLastExit = lotNowTime.GetSecondsSinceEpoch();
        }
        GameTime lotNowTime;
        lotNowTime.SetToCurrentTime();
        int seconds = lotNowTime.GetSecondsSinceEpoch() - m_lotData[index].epochSecondsAtLastExit;
        int minutes = seconds / 60;
        int hours = minutes / 60;
        if (minutes >= 0x8000)
        {
            minutes = -1;
        }
        if (hours >= 0x8000)
        {
            hours = -1;
        }
        GetSimulator()->SetTimeLotLastLoaded(minutes, hours);
    }
}

int LotManager::GetEpochSecondsAtLastExit(short lotID)
{
    if (lotID <= 0 || lotID > kNumLots)
    {
        return 0;
    }
    int index = lotID - 1;
    if (!(m_lotData[index].flags & kLotFlagVisited))
    {
        GameTime lotNowTime;
        lotNowTime.SetToCurrentTime();
        m_lotData[index].epochSecondsAtLastExit = lotNowTime.GetSecondsSinceEpoch();
    }
    return m_lotData[index].epochSecondsAtLastExit;
}

bool LotManager::CanSimGetToLot(short neighborID,
                                signed char sourceLot,
                                signed char destLot,
                                short& energyCost,
                                float& timeCost,
                                unsigned char* pTransitions)
{
    if (!m_lotTransitions)
    {
        return false;
    }
    if (!HasLotBeenVisited(destLot))
    {
        return false;
    }
    short hygieneCost = 0;
    return m_lotTransitions->BuildTransitionList(sourceLot, destLot, neighborID, energyCost, timeCost, hygieneCost,
                                                 pTransitions);
}

void LotManager::DoStream(ReconBuffer* rb, int)
{
    short count;
    if (rb->IsReading())
    {
        rb->Recon16(&count, 1);
    }
    else
    {
        count = kNumLots;
        rb->Recon16(&count, 1);
    }
    for (int i = 0; i < count; i++)
    {
        rb->Recon16(&m_lotData[i].flags, 1);
        rb->Recon32(&m_lotData[i].epochSecondsAtLastExit, 1);
    }
    rb->Recon16(&m_homeTikiLot, 1);
    if (rb->IsReading())
    {
        rb->Recon16(&count, 1);
    }
    else
    {
        count = kNumLotTransitions;
        rb->Recon16(&count, 1);
    }
    rb->Recon8(m_transitionData, count);
}

void LotManager::UnlockEverything()
{
    for (int i = 0; i < kNumLots; i++)
    {
        m_lotData[i].flags |= kLotFlagVisited;
    }
    for (int i = 0; i < kNumLotTransitions; i++)
    {
        m_transitionData[i] |= kLotTransitionFlagOpen | kLotTransitionFlagUnlocked | kLotTransitionFlagUsed;
    }
}

void LotManager::PerformLotToLotTransition(short nNeighborID,
                                           signed char nSourceLot,
                                           signed char nDestLot,
                                           signed char nTransitionID)
{
    short nEnergyCost = 0;
    float timeCost = 0.0f;
    short nHygieneCost = 0;
    if (nTransitionID > 0)
    {
        m_lotTransitions->GetTransitionCost(nTransitionID, nNeighborID, nEnergyCost, timeCost, nHygieneCost);
    }
    else
    {
        m_lotTransitions->BuildTransitionList(nSourceLot, nDestLot, nNeighborID, nEnergyCost, timeCost, nHygieneCost,
                                              NULL);
    }
    if (timeCost > 0.0f)
    {
        short hours = timeCost;
        short minutes = (short)(int)(60.0f * timeCost) % 60;
        GameTime currentTime(GetSimulator()->GetCurrentGameTime());
        for (int i = 0; i < hours; i++)
        {
            currentTime.AddTime(0, 0, 0, 1, 0, 0);
            GetWeatherManager()->AdvanceTime(currentTime);
        }
        if (minutes > 0)
        {
            currentTime.AddTime(0, 0, 0, 0, minutes, 0);
            GetWeatherManager()->AdvanceTime(currentTime);
        }
        currentTime = GetSimulator()->GetCurrentGameTime();
        currentTime.AddTime(0, 0, 0, hours, minutes, 0);
        GetSimulator()->SetGameTime(currentTime);
        GetWeatherManager()->SetCurrentTime(currentTime);
    }
    ApplyDamageOverTimeOnLotLoad(nDestLot);
    GetEORGlobals()->SetTransitionID(0);
}

void LotManager::ApplyDamageOverTimeOnLotLoad(signed char nDestLot)
{
    if (_globals.Cheats.m_cheatIgnoreDamage)
    {
        return;
    }
    GameTime lastLotTime(Instance()->GetEpochSecondsAtLastExit(nDestLot));
    WeatherManager* pWeatherManager = GetWeatherManager();
    if (!pWeatherManager)
    {
        return;
    }
    eastl::vector<Weather::DamageEvent, eastl::allocator> damageEvents;
    int nNumWeatherEvents = pWeatherManager->GetNumWeatherEvents();
    WeatherManager::WeatherEvent* pPreviousWeatherEvent = NULL;
    GameTime nWeatherEventEndTime(0);
    WeatherManager::WeatherEvent* pCurrentWeatherEvent;
    for (int i = 0; i < nNumWeatherEvents; i++)
    {
        pCurrentWeatherEvent = pWeatherManager->GetWeatherEvent(i);
        if (pCurrentWeatherEvent)
        {
            if (pCurrentWeatherEvent->startTime >= lastLotTime)
            {
                if (pPreviousWeatherEvent && pPreviousWeatherEvent->startTime < lastLotTime)
                {
                    pWeatherManager->GetDamageEvents(pPreviousWeatherEvent, GameTime(lastLotTime),
                                                     GameTime(pCurrentWeatherEvent->startTime), nDestLot, damageEvents);
                }
                if (i < nNumWeatherEvents - 1)
                {
                    WeatherManager::WeatherEvent* pNextWeatherEvent = pWeatherManager->GetWeatherEvent(i + 1);
                    if (!pNextWeatherEvent)
                    {
                        goto next;
                    }
                    pWeatherManager->GetDamageEvents(pCurrentWeatherEvent, GameTime(pCurrentWeatherEvent->startTime),
                                                     GameTime(pNextWeatherEvent->startTime), nDestLot, damageEvents);
                }
                else
                {
                    pWeatherManager->GetDamageEvents(pCurrentWeatherEvent, GameTime(pCurrentWeatherEvent->startTime),
                                                     GameTime(GetSimulator()->GetCurrentGameTime()), nDestLot,
                                                     damageEvents);
                }
            }
            else if (i == nNumWeatherEvents - 1)
            {
                pWeatherManager->GetDamageEvents(pCurrentWeatherEvent, GameTime(lastLotTime),
                                                 GameTime(GetSimulator()->GetCurrentGameTime()), nDestLot,
                                                 damageEvents);
            }
        }
    next:
        pPreviousWeatherEvent = pCurrentWeatherEvent;
    }
    ObjectModule* pObjModule = GetObjectModule();
    if (!pObjModule)
    {
        return;
    }
    Weather::DamageEvent totalDamage;
    short nArmorMultiplier = 0;
    for (Weather::DamageEvent* iter = damageEvents.begin(); iter != damageEvents.end(); iter++)
    {
        nArmorMultiplier++;
        totalDamage.nAmount[0] += iter->nAmount[0];
        totalDamage.nAmount[1] += iter->nAmount[1];
        totalDamage.nAmount[2] += iter->nAmount[2];
        totalDamage.nAmount[3] += iter->nAmount[3];
    }
    if (pObjModule && nArmorMultiplier > 0)
    {
        int nNumObjects = pObjModule->GetNumObjects();
        for (int currId = 0; currId <= nNumObjects; currId++)
        {
            cXObject* pObject = pObjModule->GetObjectFromID(currId);
            if (pObject)
            {
                pObject->ApplyDamage(totalDamage, nArmorMultiplier);
            }
        }
    }
}
