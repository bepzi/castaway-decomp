#include "target/game/simulator/core/rooms.h"
#include "target/game/simulator/core/goalunlock.h"
#include "target/game/global.h"
#include "globs.h"
#include "neighborhood.h"
#include "neighbor.h"
#include "person.h"
#include "family.h"
#include "planmanager.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/eorhouse.h"
#include "inventory.h"
#include "inventory_tokens.h"
#include "rooms.h"
#include "target/game/assets/samples.h"

signed short GoalUnlock::CheckBook1()
{
    bool bookCompleted = true;
    bool pageCompleted;
    short goalID;
    int goalIndex;
    short pageID = kPageBasicSurvival;
    int pageIndex = GetUnlockIndex(kUnlockTypePage, pageID);
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
        if (GetNeighborhood()->GetNumberOfPeopleOnIslands() > 1)
        {
            m_goalAndUnlockVars[pageIndex + 1] = kUnlockStatusOpen;
        }
        m_goalAndUnlockVars[pageIndex + 2] = kUnlockStatusOpen;
        if (_globals._pCurHouse->GetLotNum() <= kLotFirstBeach)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_book_open);
            return kDialogBeGoalOriented;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        pageCompleted = true;
        goalID = kGoalBuildWorkbench;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildWorkbenchDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogCookFishDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotDeepJungle)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogExploreJungleDone;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogMakeShelterDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogBasicSurvivalDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalGreetCrewmate;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pSelectedSim)
            {
                Neighbor* n = _globals._pSelectedSim->GetNeighbor();
                int simFriends = n->CountRelationshipsOfType(Rel_All, true);
                if (simFriends > 0)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogGreetCrewmateDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pSelectedSim)
            {
                Neighbor* n = _globals._pSelectedSim->GetNeighbor();
                int simFriends = n->CountRelationshipsOfType(Rel_Friend, true);
                if (simFriends > 0)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBefriendCrewmateDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pSelectedSim)
            {
                Neighbor* n = _globals._pSelectedSim->GetNeighbor();
                if (n->GetFamily()->CountMembers() > 1)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogInviteSimIntoTribeDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pSelectedSim)
            {
                Neighbor* n = _globals._pSelectedSim->GetNeighbor();
                int simFriends = n->CountRelationshipsOfType(Rel_All, true);
                if (simFriends == GetNeighborhood()->GetNumberOfPeopleOnIslands() - 1)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindAllCrewmatesDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogFindYourCrewDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalAssembleRadioTransmitter;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogAssembleRadioTransmitterDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogSendSOSFromHighGroundDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildSeaWorthyBoatDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogFindAWayHomeDone;
        }
    }
    if (bookCompleted)
    {
        int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookSurvival);
        m_goalAndUnlockVars[bookIndex] = kUnlockStatusCompleted;
    }
    return kDialogNone;
}

signed short GoalUnlock::CheckBook2()
{
    bool bookCompleted = true;
    bool pageCompleted;
    short goalID;
    int goalIndex;
    short pageID = kPageChimpsAreOutToGetMe;
    int pageIndex = GetUnlockIndex(kUnlockTypePage, pageID);
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
        if (_globals._pCurHouse->GetLotNum() <= kLotPierBeach)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_book_open);
            return kDialogNewBookShipwrecked;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        pageCompleted = true;
        goalID = kGoalBefriendChimp;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pSelectedSim)
            {
                Neighbor* n = _globals._pSelectedSim->GetNeighbor();
                int friends = n->CountRelationshipsOfType(Rel_Friend, false);
                int simFriends = n->CountRelationshipsOfType(Rel_Friend, true);
                if (friends - simFriends > 0)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBefriendChimpDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogUseChimpToGatherDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            int homeLifePageIndex = GetUnlockIndex(kUnlockTypePage, kPageFindYourCrew);
            if (m_goalAndUnlockVars[homeLifePageIndex] == kUnlockStatusUnused)
            {
                PlanManager::GetInstance()->UnlockGroupPlan(kGoalGreetCrewmate, false);
                PlanManager::GetInstance()->UnlockGroupPlan(kGoalBefriendCrewmate, false);
                PlanManager::GetInstance()->UnlockGroupPlan(kGoalInviteSimIntoTribe, false);
                PlanManager::GetInstance()->UnlockGroupPlan(kGoalFindAllCrewmates, false);
                PlanManager::GetInstance()->UnlockGroupPlan(kPageFindYourCrew, false);
            }
            return kDialogChimpsAreOutToGetMeDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        int hutGoalIndex = GetUnlockIndex(kUnlockTypeGoal, kGoalMakeShelter);
        if (m_goalAndUnlockVars[hutGoalIndex] == kUnlockStatusCompleted)
        {
            PlanManager::GetInstance()->UnlockGroupPlan(pageID + kPagePlanGroupBase, false);
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
            return kDialogNewGoalsHomeLife;
        }
        pageCompleted = false;
        bookCompleted = false;
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalLightHomeTorch;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogLightHomeTorchDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildBedDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildTableDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogCraftShirtDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogHomeLifeDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        if (IsCompleted(kUnlockTypeTutorial, kTutorialUnlockPage23))
        {
            PlanManager::GetInstance()->UnlockGroupPlan(pageID + kPagePlanGroupBase, false);
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
            return kDialogNewGoalsReachOtherIsland;
        }
        pageCompleted = false;
        bookCompleted = false;
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalBuildRaft;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildRaftDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotWestBeach)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            PlanManager::GetInstance()->UnlockGroupPlan(goalID, false);
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogReachOtherIslandDone;
        }
    }
    if (bookCompleted)
    {
        int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookShipwrecked);
        m_goalAndUnlockVars[bookIndex] = kUnlockStatusCompleted;
    }
    return kDialogNone;
}

signed short GoalUnlock::CheckBook3()
{
    bool bookCompleted = true;
    short goalID;
    int goalIndex;
    int pageIndex = GetUnlockIndex(kUnlockTypePage, kPageExploreNewIsland);
    bool pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
        if (_globals._pCurHouse->GetLotNum() <= kLotWestBeach)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_book_open);
            return kDialogNewBookBeardBeardLog;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalFindJungle;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotAirplaneJungle)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindJungleDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotDarkCave)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindCaveDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotWestRiverPlains)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            bool status = PlanManager::GetInstance()->UnlockGroupPlan(goalID, false);
            status &= PlanManager::GetInstance()->UnlockPlan(30, false, false);
            status &= PlanManager::GetInstance()->UnlockPlan(27, false, false);
            if (!status)
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindRiverPlainsDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotEastBeach)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindSecondIslandOtherBeachDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(kPageExploreNewIsland, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogExploreNewIslandDone;
        }
    }
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalCatchChicken;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogCatchChickenDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogHuntBoarDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFishSharkDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(kPageLiveOffTheLand, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogLiveOffTheLandDone;
        }
    }
    if (bookCompleted)
    {
        int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookBeardBeardLog);
        m_goalAndUnlockVars[bookIndex] = kUnlockStatusCompleted;
    }
    return kDialogNone;
}

signed short GoalUnlock::CheckBook4()
{
    bool bookCompleted = true;
    short goalID;
    int goalIndex;
    int pageIndex = GetUnlockIndex(kUnlockTypePage, kPageFarm);
    bool pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
        if (_globals._pCurHouse->GetLotNum() <= kLotWestRiverPlains)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_book_open);
            return kDialogNewBookSurvival2;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalPlantCrop;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogPlantCropDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogHarvestCropDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogHarvestEggDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            if (!PlanManager::GetInstance()->UnlockGroupPlan(kPageFarm, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            return kDialogFarmDone;
        }
    }
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        if (IsCompleted(kUnlockTypeTutorial, kTutorialUnlockPage42))
        {
            PlanManager::GetInstance()->UnlockGroupPlan(kPageReachLastIsland + kPagePlanGroupBase, false);
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
            return kDialogNewGoalsReachLastIsland;
        }
        pageCompleted = false;
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalBuildCanoe;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildCanoeDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotSouthVolcanoBeach)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogReachThirdIslandDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(kPageReachLastIsland, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogReachLastIslandDone;
        }
    }
    if (bookCompleted)
    {
        int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookSurvival2);
        m_goalAndUnlockVars[bookIndex] = kUnlockStatusCompleted;
    }
    return kDialogNone;
}

signed short GoalUnlock::CheckBook5()
{
    bool bookCompleted = true;
    short goalID;
    int goalIndex;
    short pageID = kPageExploreThirdIsland;
    int pageIndex = GetUnlockIndex(kUnlockTypePage, pageID);
    bool pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
        if (_globals._pCurHouse->GetLotNum() <= kLotSouthVolcanoBeach)
        {
            UIAUDIO::Instance()->PlaySound(kSample_sting_book_open);
            return kDialogNewBookBiscuitIsles;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalFindHotSpring;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindHotSpringDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotTempleExterior)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindLlamaTempleDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotVolcanoSummit)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogReachVolcanoSummitDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotNorthVolcanoBeach)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindThirdIslandOtherBeachDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogExploreThirdIslandDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        if (_globals._pSelectedSim)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotVolcanoSummit ||
                _globals._pCurHouse->GetLotNum() == kLotAncientTheater ||
                IsCompleted(kUnlockTypeTutorial, kTutorialKingStatueCollected) ||
                IsCompleted(kUnlockTypeTutorial, kTutorialQueenStatueCollected) ||
                IsCompleted(kUnlockTypeTutorial, kTutorialPrinceStatueCollected) ||
                IsCompleted(kUnlockTypeTutorial, kTutorialPrincessStatueCollected))
            {
                m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
                return kDialogNewGoalsStudyLlamaPeople;
            }
            pageCompleted = false;
            bookCompleted = false;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalFindAllRoyalStatues;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (IsCompleted(kUnlockTypeTutorial, kTutorialKingStatueCollected) &&
                IsCompleted(kUnlockTypeTutorial, kTutorialQueenStatueCollected) &&
                IsCompleted(kUnlockTypeTutorial, kTutorialPrinceStatueCollected) &&
                IsCompleted(kUnlockTypeTutorial, kTutorialPrincessStatueCollected))
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindAllRoyalStatuesDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            GrantUnlock(kUnlockTypeGoal, kMiscRepairCeremonialForge);
            return kDialogRepairCeremonialForgeDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindLlamaKingsCrownDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogPerformCeremonialCliffDiveDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogStudyLlamaPeopleDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() == kLotHiddenLagoon)
        {
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID + kPagePlanGroupBase, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            return kDialogNewGoalsEnjoyPleasurePalace;
        }
        pageCompleted = false;
        bookCompleted = false;
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalEnjoyPalace;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            if (_globals._pCurHouse->GetLotNum() == kLotHiddenLagoon)
            {
                if (_globals._pSelectedSim)
                {
                    if (_globals._pSelectedSim->GetMotive(kMotiveFun) >= 75.0f)
                    {
                        m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                    }
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogEnjoyPalaceDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogEnjoyPleasurePalaceDone;
        }
    }
    if (bookCompleted)
    {
        int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookBiscuitIsles);
        m_goalAndUnlockVars[bookIndex] = kUnlockStatusCompleted;
    }
    return kDialogNone;
}

signed short GoalUnlock::CheckBook6()
{
    bool bookCompleted = true;
    short goalID;
    int goalIndex;
    short pageID = kPageBuildDurableHome;
    int pageIndex = GetUnlockIndex(kUnlockTypePage, pageID);
    bool pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
        UIAUDIO::Instance()->PlaySound(kSample_sting_book_open);
        return kDialogNewBookPirateRetirement;
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalBuildCabin;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            RoomManager* roomMan = GetRoomManager();
            unsigned short roomCount = roomMan->GetMaxRoomId();
            for (unsigned short i = 1; i <= roomCount; i++)
            {
                Room* room = roomMan->GetRoom(i);
                if (room && room && room->m_LowestWallStyle >= kStyleDurable &&
                    room->m_LowestRoofStyle >= kStyleDurable)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                    break;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildCabinDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildTwoCabinChairsDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogBuildDurableHomeDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        InventoryItems* inventory = InventoryItems::GetTribeInventory();
        if (inventory)
        {
            if (inventory->GetTokenItemCount(kTokenMetalAxe) > 0)
            {
                m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
                return kDialogNewGoalsCreateResort;
            }
            pageCompleted = false;
            bookCompleted = false;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalBuildBungalow;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
        {
            RoomManager* roomMan = GetRoomManager();
            unsigned short roomCount = roomMan->GetMaxRoomId();
            for (unsigned short i = 1; i <= roomCount; i++)
            {
                Room* room = roomMan->GetRoom(i);
                if (room && room && room->m_LowestWallStyle >= kStyleStylish &&
                    room->m_LowestRoofStyle >= kStyleDurable)
                {
                    m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
                    break;
                }
            }
        }
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildBungalowDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogBuildLavishShowerDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogCreateShellShirtDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        goalID++;
        goalIndex++;
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogMakeFeastOnBungalowStoveDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
            return kDialogCreateResortDone;
        }
    }
    pageID++;
    pageIndex++;
    pageCompleted = true;
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusLocked)
    {
        InventoryItems* inventory = InventoryItems::GetTribeInventory();
        if (inventory)
        {
            if (IsCompleted(kUnlockTypeGoal, kMiscCollectTreasureMapPieces))
            {
                m_goalAndUnlockVars[pageIndex] = kUnlockStatusOpen;
                return kDialogNewGoalsFindPirateChest;
            }
            pageCompleted = false;
            bookCompleted = false;
        }
    }
    if (m_goalAndUnlockVars[pageIndex] == kUnlockStatusOpen)
    {
        goalID = kGoalFindBeardBeardsChest;
        goalIndex = GetUnlockIndex(kUnlockTypeGoal, goalID);
        if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(goalID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
            return kDialogFindBeardBeardsChestDone;
        }
        if (m_goalAndUnlockVars[goalIndex] != kUnlockStatusCompleted)
        {
            pageCompleted = false;
            bookCompleted = false;
        }
        if (pageCompleted)
        {
            if (!PlanManager::GetInstance()->UnlockGroupPlan(pageID, false))
            {
                UIAUDIO::Instance()->PlaySound(kSample_sting_goal_complete);
            }
            m_goalAndUnlockVars[pageIndex] = kUnlockStatusCompleted;
        }
    }
    if (bookCompleted)
    {
        int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookPirateRetirement);
        m_goalAndUnlockVars[bookIndex] = kUnlockStatusCompleted;
    }
    return kDialogNone;
}

signed short GoalUnlock::CheckMiscGoals()
{
    int bookIndex = GetUnlockIndex(kUnlockTypeBook, kBookSurvival);
    if (m_goalAndUnlockVars[bookIndex] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() > kLotFirstBeach)
        {
            m_goalAndUnlockVars[bookIndex] = kUnlockStatusOpen;
        }
    }
    if (m_goalAndUnlockVars[bookIndex + 1] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() >= kLotShipwreckLagoon)
        {
            m_goalAndUnlockVars[bookIndex + 1] = kUnlockStatusOpen;
        }
    }
    if (m_goalAndUnlockVars[bookIndex + 2] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() >= kLotWestBeach)
        {
            m_goalAndUnlockVars[bookIndex + 2] = kUnlockStatusOpen;
        }
    }
    if (m_goalAndUnlockVars[bookIndex + 3] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() >= kLotWestRiverPlains)
        {
            m_goalAndUnlockVars[bookIndex + 3] = kUnlockStatusOpen;
        }
    }
    if (m_goalAndUnlockVars[bookIndex + 4] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() >= kLotSouthVolcanoBeach)
        {
            m_goalAndUnlockVars[bookIndex + 4] = kUnlockStatusOpen;
        }
    }
    if (m_goalAndUnlockVars[bookIndex + 5] == kUnlockStatusLocked)
    {
        if (_globals._pCurHouse->GetLotNum() == kLotVolcanoJungle)
        {
            m_goalAndUnlockVars[bookIndex + 5] = kUnlockStatusOpen;
        }
    }
    int goalIndex = GetUnlockIndex(kUnlockTypeGoal, kMiscUnlockSocialMotive);
    if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusOpen)
    {
        if (_globals._pSelectedSim)
        {
            Neighbor* n = _globals._pSelectedSim->GetNeighbor();
            int simFriends = n->CountRelationshipsOfType(Rel_All, false);
            if (simFriends > 0)
            {
                m_goalAndUnlockVars[goalIndex] = kUnlockStatusSatisfied;
            }
        }
    }
    if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscUnlockSocialMotive, false);
        m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
        GrantUnlock(kUnlockTypeTutorial, kTutorialMotiveUnlockSocial);
        if (_globals._pCurHouse->GetLotNum() <= kLotAirplaneJungle)
        {
            return kDialogSocialMotiveUnlocked;
        }
    }
    if (m_goalAndUnlockVars[goalIndex + 1] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscUnlockComfortMotive, false);
        m_goalAndUnlockVars[goalIndex + 1] = kUnlockStatusCompleted;
        GrantUnlock(kUnlockTypeTutorial, kTutorialMotiveUnlockComfort);
        if (_globals._pCurHouse->GetLotNum() <= kLotAirplaneJungle)
        {
            return kDialogComfortMotiveUnlocked;
        }
    }
    if (m_goalAndUnlockVars[goalIndex + 2] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscUnlockHygieneMotive, false);
        m_goalAndUnlockVars[goalIndex + 2] = kUnlockStatusCompleted;
        GrantUnlock(kUnlockTypeTutorial, kTutorialMotiveUnlockHygiene);
        if (_globals._pCurHouse->GetLotNum() <= kLotAirplaneJungle)
        {
            return kDialogHygieneMotiveUnlocked;
        }
    }
    if (m_goalAndUnlockVars[goalIndex + 3] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscUnlockFunMotive, false);
        m_goalAndUnlockVars[goalIndex + 3] = kUnlockStatusCompleted;
        GrantUnlock(kUnlockTypeTutorial, kTutorialMotiveUnlockFun);
        if (_globals._pCurHouse->GetLotNum() <= kLotAirplaneJungle)
        {
            return kDialogFunMotiveUnlocked;
        }
    }
    if (m_goalAndUnlockVars[goalIndex + 4] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscUnlockRoomMotive, false);
        m_goalAndUnlockVars[goalIndex + 4] = kUnlockStatusCompleted;
        GrantUnlock(kUnlockTypeTutorial, kTutorialMotiveUnlockRoom);
        if (_globals._pCurHouse->GetLotNum() <= kLotAirplaneJungle)
        {
            return kDialogRoomMotiveUnlocked;
        }
    }
    if (m_goalAndUnlockVars[goalIndex + 5] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscUnlockBladderMotive, false);
        m_goalAndUnlockVars[goalIndex + 5] = kUnlockStatusCompleted;
        GrantUnlock(kUnlockTypeTutorial, kTutorialMotiveUnlockBladder);
        if (_globals._pCurHouse->GetLotNum() <= kLotAirplaneJungle)
        {
            return kDialogBladderMotiveUnlocked;
        }
    }
    goalIndex = GetUnlockIndex(kUnlockTypeGoal, kMiscHarvestTiLeaves);
    if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscHarvestTiLeaves, false);
        m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
        return kDialogNewPlansTiLeafClothing;
    }
    if (m_goalAndUnlockVars[goalIndex + 1] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscHarvestSandalwood, false);
        m_goalAndUnlockVars[goalIndex + 1] = kUnlockStatusCompleted;
        return kDialogNewPlansBungalowMaterials;
    }
    if (m_goalAndUnlockVars[goalIndex + 2] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscHarvestRattan, false);
        m_goalAndUnlockVars[goalIndex + 2] = kUnlockStatusCompleted;
        return kDialogNewPlansRattanClothing;
    }
    if (m_goalAndUnlockVars[goalIndex + 3] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscHarvestChickenFeathers, false);
        m_goalAndUnlockVars[goalIndex + 3] = kUnlockStatusCompleted;
        return kDialogNewPlansFeatherClothing;
    }
    if (m_goalAndUnlockVars[goalIndex + 4] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscHarvestHardwood, false);
        m_goalAndUnlockVars[goalIndex + 4] = kUnlockStatusCompleted;
        return kDialogNewPlanHardwoodCraftingBench;
    }
    if (m_goalAndUnlockVars[goalIndex + 5] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscBuildWoodWorkbench, false);
        m_goalAndUnlockVars[goalIndex + 5] = kUnlockStatusCompleted;
        return kDialogNewPlansStylishClothingAndArt;
    }
    if (m_goalAndUnlockVars[goalIndex + 6] == kUnlockStatusSatisfied)
    {
        UIAUDIO::Instance()->PlaySound(kSample_sting_map_complete);
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscCollectHieroglyphPieces, true);
        m_goalAndUnlockVars[goalIndex + 6] = kUnlockStatusCompleted;
        return kDialogNewPlanHieroglyphicStele;
    }
    if (m_goalAndUnlockVars[goalIndex + 7] == kUnlockStatusSatisfied)
    {
        UIAUDIO::Instance()->PlaySound(kSample_sting_map_complete);
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscCollectTreasureMapPieces, true);
        m_goalAndUnlockVars[goalIndex + 7] = kUnlockStatusCompleted;
        return kDialogNewPlanTreasureMapWallArt;
    }
    goalIndex = GetUnlockIndex(kUnlockTypeGoal, kMiscRepairCeremonialForge);
    if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
    {
        UIAUDIO::Instance()->PlaySound(kSample_sting_map_complete);
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscRepairCeremonialForge, true);
        m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
        return kDialogNewPlansGlassSet;
    }
    goalIndex = GetUnlockIndex(kUnlockTypeGoal, kMiscSimDied);
    if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscSimDied, true);
        m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
        return kDialogSimDied;
    }
    goalIndex = GetUnlockIndex(kUnlockTypeGoal, kMiscSkillIncreased);
    if (m_goalAndUnlockVars[goalIndex] == kUnlockStatusSatisfied)
    {
        PlanManager::GetInstance()->UnlockGroupPlan(kMiscSkillIncreased, true);
        m_goalAndUnlockVars[goalIndex] = kUnlockStatusCompleted;
        return kDialogSkillIncreased;
    }
    return kDialogNone;
}
