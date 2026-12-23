#include "target/game/simulator/core/goalunlock.h"
#include "target/game/simulator/objectdata/behaviorconstants.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/recon.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/namespaceselector.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "target/game/simulator/core/motive.h"
#include "target/game/cas/casutils.h"
#include <string.h>
#include "target/game/simulator/objectdata/resourceids.h"

GoalUnlock::GoalUnlock() : Tuning_210_MoodLevel(0) { ClearGoalsAndUnlocks(); }

GoalUnlock::~GoalUnlock() {}

static const int kNumOldUnlockVariables = 78;

void GoalUnlock::DoStream(ReconBuffer* rb, int version)
{
    if (version <= 16)
    {
        rb->Recon8(m_goalAndUnlockVars, kNumOldUnlockVariables);
        ClearGoalsAndUnlocks();
    }
    else if (version <= 122)
    {
        rb->Recon8(m_goalAndUnlockVars, sizeof(m_goalAndUnlockVars));
        ClearGoalsAndUnlocks();
    }
    else
    {
        if (rb->IsWriting())
        {
            m_goalAndUnlockVars[kSaveValidVar] = 1;
        }
        rb->Recon8(m_goalAndUnlockVars, sizeof(m_goalAndUnlockVars));
        if (rb->IsReading() && m_goalAndUnlockVars[kSaveValidVar] != 1)
        {
            ClearGoalsAndUnlocks();
        }
    }
}

void GoalUnlock::ClearGoalsAndUnlocks()
{
    memset(m_goalAndUnlockVars, 0, sizeof(m_goalAndUnlockVars));

    signed char initialStatus = kUnlockStatusOpen;
    for (int i = kGoalVars; i < kTutorialVars; i++)
    {
        m_goalAndUnlockVars[i] = initialStatus;
    }
    for (int i = kMiscGoalVars; i < kSaveValidVar; i++)
    {
        m_goalAndUnlockVars[i] = initialStatus;
    }

    SetStatus(kUnlockTypePage, kPageFindYourCrew, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused134, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused213, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused214, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused233, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused234, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused324, kUnlockStatusUnused);
    SetStatus(kUnlockTypePage, kPageUnused33, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused414, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused423, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused424, kUnlockStatusUnused);
    SetStatus(kUnlockTypePage, kPageUnused43, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalGetMarriedAtPalace, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused533, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused534, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused613, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused614, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused632, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused633, kUnlockStatusUnused);
    SetStatus(kUnlockTypeGoal, kGoalUnused634, kUnlockStatusUnused);

    unsigned int fileID = GetObjectFolder()->GetGlobNamespaceID();
    NamespaceSelector* ns = GetObjectFolder()->GetNamespaceSelector(fileID);
    if (ns)
    {
        ConsoleAutoRefCount<ObjectDataBehaviorConstants> goalTuningValues(
            ns->GetBehaviorConstants(kGoalTuningValuesID));
        if (goalTuningValues)
        {
            // RETAIL BUG: the disc's table 316 holds job IDs, so this reads the ID of Cook
            Tuning_210_MoodLevel = goalTuningValues->GetValue(2);
        }
        else
        {
            Tuning_210_MoodLevel = 30;
        }
    }
}

int GoalUnlock::GetUnlockCount(IGoalUnlock::UnlockType type)
{
    switch (type)
    {
        case kUnlockTypeBook:
            return kNumBooks;
        case kUnlockTypePage:
            return kNumPages;
        case kUnlockTypeGoal:
            return kNumGoals;
    }
    return 0;
}

int GoalUnlock::GetUnlockIndex(IGoalUnlock::UnlockType type, short id)
{
    int ID = id;
    switch (type)
    {
        case kUnlockTypeBook:
            if (ID < 1 || ID > kNumBooks)
            {
                return -1;
            }

            return ID - 1;

        case kUnlockTypePage:
        {
            int bookID = ID / kPageIDsPerBook;
            int pageID = ID % kPageIDsPerBook;
            if (bookID < 1 || bookID > kNumBooks)
            {
                return -1;
            }
            if (pageID < 1 || pageID > kNumPagesPerBook)
            {
                return -1;
            }

            return (bookID - 1) * kNumPagesPerBook + (kPageVars - 1) + pageID;
        }

        case kUnlockTypeGoal:
        {
            if (ID >= kFirstMiscGoalID)
            {
                return ID - (kFirstMiscGoalID - kMiscGoalVars);
            }

            int bookID = ID / kGoalIDsPerBook;
            int pageID = (ID % kGoalIDsPerBook) / kGoalIDsPerPage;
            int goalID = ID % kGoalIDsPerPage;
            if (bookID < 1 || bookID > kNumBooks)
            {
                return -1;
            }
            if (pageID < 1 || pageID > kNumPagesPerBook)
            {
                return -1;
            }
            if (goalID < 1 || goalID > kNumGoalsPerPage)
            {
                return -1;
            }

            int book = bookID - 1;
            int page = pageID - 1;
            int goal = goalID - 1;

            return kGoalVars + book * (kNumPagesPerBook * kNumGoalsPerPage) + page * kNumGoalsPerPage + goal;
        }

        case kUnlockTypeTutorial:
            return ID / kTutorialsPerVar + kTutorialVars;
    }

    return -1;
}

int GoalUnlock::GetUnlockIndex(int book, int page, int goal)
{
    if (book < 0 || book >= kNumBooks)
    {
        return -1;
    }
    if (page < -1 || page >= kNumPagesPerBook)
    {
        return -1;
    }
    if (goal < -1 || goal >= kNumGoalsPerPage)
    {
        return -1;
    }

    if (goal == -1)
    {
        if (page == -1)
        {
            return book;
        }

        return kPageVars + book * kNumPagesPerBook + page;
    }

    return kGoalVars + book * (kNumPagesPerBook * kNumGoalsPerPage) + page * kNumGoalsPerPage + goal;
}

bool GoalUnlock::IsUsed(IGoalUnlock::UnlockType type, short ID)
{
    int index = GetUnlockIndex(type, ID);
    if (index == -1)
    {
        return false;
    }
    if (type == kUnlockTypeTutorial)
    {
        return true;
    }
    return m_goalAndUnlockVars[index] != kUnlockStatusUnused;
}

bool GoalUnlock::IsUsed(int book, int page, int goal)
{
    int index = GetUnlockIndex(book, page, goal);
    if (index == -1)
    {
        return false;
    }
    return m_goalAndUnlockVars[index] != kUnlockStatusUnused;
}

bool GoalUnlock::IsLocked(IGoalUnlock::UnlockType type, short ID)
{
    int index = GetUnlockIndex(type, ID);
    if (index == -1)
    {
        return false;
    }
    if (type == kUnlockTypeTutorial)
    {
        unsigned char mask = 1 << (ID % kTutorialsPerVar);
        return (m_goalAndUnlockVars[index] & mask) == 0;
    }
    return m_goalAndUnlockVars[index] == kUnlockStatusLocked;
}

bool GoalUnlock::IsUnlocked(IGoalUnlock::UnlockType type, short ID)
{
    int index = GetUnlockIndex(type, ID);
    if (index == -1)
    {
        return false;
    }
    if (type == kUnlockTypeTutorial)
    {
        unsigned char mask = 1 << (ID % kTutorialsPerVar);
        return (m_goalAndUnlockVars[index] & mask) > 0;
    }
    return m_goalAndUnlockVars[index] > kUnlockStatusLocked;
}

bool GoalUnlock::IsUnlocked(int book, int page, int goal)
{
    int index = GetUnlockIndex(book, page, goal);
    if (index == -1)
    {
        return false;
    }
    return m_goalAndUnlockVars[index] > kUnlockStatusLocked;
}

bool GoalUnlock::IsCompleted(IGoalUnlock::UnlockType type, short ID)
{
    int index = GetUnlockIndex(type, ID);
    if (index == -1)
    {
        return false;
    }

    if (type == kUnlockTypeTutorial)
    {
        unsigned char mask = 1 << (ID % kTutorialsPerVar);
        return ((unsigned char)m_goalAndUnlockVars[index] & mask) > 0;
    }

    if (type == kUnlockTypeGoal)
    {
        return m_goalAndUnlockVars[index] == kUnlockStatusCompleted;
    }

    return m_goalAndUnlockVars[index] == kUnlockStatusCompleted;
}

bool GoalUnlock::IsCompleted(int book, int page, int goal)
{
    int index = GetUnlockIndex(book, page, goal);
    if (index == -1)
    {
        return false;
    }
    if (goal >= 0)
    {
        return m_goalAndUnlockVars[index] == kUnlockStatusCompleted;
    }
    return m_goalAndUnlockVars[index] == kUnlockStatusCompleted;
}

signed short GoalUnlock::GetStatus(IGoalUnlock::UnlockType type, short ID)
{
    if (type == kUnlockTypeTutorial)
    {
        if (IsCompleted(type, ID))
        {
            return kUnlockStatusOpen;
        }

        return kUnlockStatusLocked;
    }

    int index = GetUnlockIndex(type, ID);
    if (index == -1)
    {
        return kUnlockStatusUnused;
    }

    return m_goalAndUnlockVars[index];
}

void GoalUnlock::SetStatus(IGoalUnlock::UnlockType type, short ID, short status)
{
    if (type == kUnlockTypeTutorial)
    {
        if (status == kUnlockStatusOpen)
        {
            GrantUnlock(type, ID);
        }

        return;
    }

    int index = GetUnlockIndex(type, ID);
    if (index != -1)
    {
        m_goalAndUnlockVars[index] = status;
    }
}

void GoalUnlock::GrantUnlock(IGoalUnlock::UnlockType type, short ID)
{
    int index = GetUnlockIndex(type, ID);
    if (index == -1)
    {
        return;
    }

    if (type == kUnlockTypeTutorial)
    {
        short mask = 1 << (ID % kTutorialsPerVar);
        m_goalAndUnlockVars[index] |= mask;
    }
    else if (type == kUnlockTypeGoal)
    {
        if (m_goalAndUnlockVars[index] == kUnlockStatusOpen)
        {
            m_goalAndUnlockVars[index] = kUnlockStatusSatisfied;
        }
    }
    else if (m_goalAndUnlockVars[index] == kUnlockStatusLocked)
    {
        m_goalAndUnlockVars[index] = kUnlockStatusOpen;
    }
}

bool GoalUnlock::IsRecentlyUnlocked(IGoalUnlock::UnlockType, short) { return false; }

void GoalUnlock::SetRecentlyUnlocked(IGoalUnlock::UnlockType, short, bool) {}

bool GoalUnlock::AreAnyMotivesLocked()
{
    int index = GetUnlockIndex(kUnlockTypeTutorial, kTutorialMotiveUnlockEnergy);
    return (unsigned char)~m_goalAndUnlockVars[index] != 0;
}

bool GoalUnlock::IsMotiveUnlocked(int motive)
{
    signed short motiveID[kMotiveCount] = { -1,
                                            -1,
                                            -1,
                                            -1,
                                            -1,
                                            kTutorialMotiveUnlockEnergy,
                                            kTutorialMotiveUnlockComfort,
                                            kTutorialMotiveUnlockHunger,
                                            kTutorialMotiveUnlockHygiene,
                                            kTutorialMotiveUnlockBladder,
                                            -1,
                                            -1,
                                            -1,
                                            kTutorialMotiveUnlockRoom,
                                            kTutorialMotiveUnlockSocial,
                                            kTutorialMotiveUnlockFun };

    if (motive < 0 || motive >= kMotiveCount)
    {
        return false;
    }
    if (motiveID[motive] == -1)
    {
        return false;
    }

    return IsUnlocked(kUnlockTypeTutorial, motiveID[motive]);
}

signed short GoalUnlock::TryEvaluateGoals(short book)
{
    if (!PlanManager::GetInstance())
    {
        return kDialogNone;
    }

    if (book == IGoalUnlock::kBookNone)
    {
        return CheckMiscGoals();
    }

    int bookIndex = GetUnlockIndex(kUnlockTypeBook, book);
    if (bookIndex == -1)
    {
        return kDialogNone;
    }
    if (m_goalAndUnlockVars[bookIndex] == kUnlockStatusLocked)
    {
        return kDialogNone;
    }
    if (m_goalAndUnlockVars[bookIndex] == kUnlockStatusCompleted)
    {
        return kDialogNone;
    }

    switch (book)
    {
        case kBookSurvival:
            return CheckBook1();
        case kBookShipwrecked:
            return CheckBook2();
        case kBookBeardBeardLog:
            return CheckBook3();
        case kBookSurvival2:
            return CheckBook4();
        case kBookBiscuitIsles:
            return CheckBook5();
        case kBookPirateRetirement:
            return CheckBook6();
    }

    return kDialogNone;
}

void GoalUnlock::PlanMade(short planID)
{
    if (planID >= kPlanFirstRoof && planID <= kPlanLastRoof)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalMakeShelter);
        GrantUnlock(kUnlockTypeGoal, kMiscUnlockComfortMotive);
    }
    else if (planID == kPlanRaft)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalBuildRaft);
    }
    else if (planID >= kPlanFirstBed && planID <= kPlanLastBed)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalBuildBed);
    }
    else if (planID >= kPlanFirstTable && planID <= kPlanLastTable)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalBuildTable);
    }
    else if (planID >= kPlanFirstShellShirt && planID <= kPlanLastShellShirt)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalCreateShellShirt);
    }
    else if (planID == kPlanCraftingWorkbenchBamboo)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalBuildWorkbench);
    }
    else if (planID == kPlanCraftingWorkbenchWood)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalBuildWorkbench);
        GrantUnlock(kUnlockTypeGoal, kMiscBuildWoodWorkbench);
    }
    else if (planID == kPlanShowerHardwood)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalBuildLavishShower);
    }
    else
    {
        if ((planID == kPlanChairDiningDurable || planID == kPlanChairLivingDurable ||
             planID == kPlanSofaLoveseatDurable || planID == kPlanSofaFullDurable) &&
            !IsCompleted(kUnlockTypeGoal, kGoalBuildTwoCabinChairs))
        {
            if (IsCompleted(kUnlockTypeTutorial, kTutorialUnlockGoal612))
            {
                GrantUnlock(kUnlockTypeGoal, kGoalBuildTwoCabinChairs);
            }
            else
            {
                GrantUnlock(kUnlockTypeTutorial, kTutorialUnlockGoal612);
            }
        }

        if (planID >= kPlanFirstClothing && planID <= kPlanLastClothing)
        {
            const Plan* plan = PlanManager::GetInstance()->GetPlanByID(planID);
            if (!plan)
            {
                return;
            }

            signed short tokenID = plan->GetTokenID();
            const ClothingItems* pClothingItemLookup = InventoryItems::GetClothingItemLookupFromID(tokenID);
            if (!pClothingItemLookup)
            {
                return;
            }

            Character::eBodyPart bodyPart = CasUtils::GetBodyPartByName(pClothingItemLookup->bodyPart);
            if (bodyPart == Character::kSIM_TORSO_TSC6)
            {
                GrantUnlock(kUnlockTypeGoal, kGoalCraftShirt);
            }
        }
    }
}

void GoalUnlock::ResourceHarvested(short id)
{
    if (id == kTokenTiLeaves)
    {
        GrantUnlock(kUnlockTypeGoal, kMiscHarvestTiLeaves);
    }
    if (id == kTokenChickenFeathers)
    {
        GrantUnlock(kUnlockTypeGoal, kMiscHarvestChickenFeathers);
    }
    if (id == kTokenSandalwood)
    {
        GrantUnlock(kUnlockTypeGoal, kMiscHarvestSandalwood);
    }
    if (id == kTokenRattan)
    {
        GrantUnlock(kUnlockTypeGoal, kMiscHarvestRattan);
    }
    if (id == kTokenHardwood)
    {
        GrantUnlock(kUnlockTypeGoal, kMiscHarvestHardwood);
    }
    if (id == kTokenEgg)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalHarvestEgg);
    }
    if (id == kTokenChicken)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalCatchChicken);
    }
    if (id == kTokenTigerShark || id == kTokenSandbarShark || id == kTokenToeheadShark || id == kTokenWhitetipShark)
    {
        GrantUnlock(kUnlockTypeGoal, kGoalFishShark);
    }
}

void GoalUnlock::OpenAllBooksAndPages()
{
    GrantUnlock(kUnlockTypeBook, kBookSurvival);
    GrantUnlock(kUnlockTypeBook, kBookShipwrecked);
    GrantUnlock(kUnlockTypePage, kPageChimpsAreOutToGetMe);
    GrantUnlock(kUnlockTypePage, kPageHomeLife);
    GrantUnlock(kUnlockTypePage, kPageReachOtherIsland);
    GrantUnlock(kUnlockTypeBook, kBookBeardBeardLog);
    GrantUnlock(kUnlockTypePage, kPageExploreNewIsland);
    GrantUnlock(kUnlockTypePage, kPageLiveOffTheLand);
    GrantUnlock(kUnlockTypeBook, kBookSurvival2);
    GrantUnlock(kUnlockTypePage, kPageFarm);
    GrantUnlock(kUnlockTypePage, kPageReachLastIsland);
    GrantUnlock(kUnlockTypeBook, kBookBiscuitIsles);
    GrantUnlock(kUnlockTypePage, kPageExploreThirdIsland);
    GrantUnlock(kUnlockTypePage, kPageStudyLlamaPeople);
    GrantUnlock(kUnlockTypePage, kPageEnjoyPleasurePalace);
    GrantUnlock(kUnlockTypeBook, kBookPirateRetirement);
    GrantUnlock(kUnlockTypePage, kPageBuildDurableHome);
    GrantUnlock(kUnlockTypePage, kPageCreateResort);
    GrantUnlock(kUnlockTypePage, kPageFindPirateChest);
}
