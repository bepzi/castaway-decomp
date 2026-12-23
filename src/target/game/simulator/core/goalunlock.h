#ifndef TARGET_GAME_SIMULATOR_CORE_GOALUNLOCK_H
#define TARGET_GAME_SIMULATOR_CORE_GOALUNLOCK_H

#include "target/game/simulator/core/igoalunlock.h"

class ReconBuffer;

class GoalUnlock : public IGoalUnlock
{
public:
    static const int kNumPages = kNumBooks * kNumPagesPerBook;
    static const int kNumGoals = kNumPages * kNumGoalsPerPage;
    static const int kBookVars = 0;
    static const int kPageVars = kBookVars + kNumBooks;
    static const int kGoalVars = kPageVars + kNumPages;
    static const int kTutorialVars = kGoalVars + kNumGoals;
    static const int kNumTutorialVars = 8;
    static const int kTutorialsPerVar = 8;
    static const int kMiscGoalVars = kTutorialVars + kNumTutorialVars;
    static const size_t kNumGoalAndUnlockVariables = 128;
    static const int kSaveValidVar = kNumGoalAndUnlockVariables - 1;
    static const int kGoalIDsPerPage = 10;
    static const int kPageIDsPerBook = 10;
    static const int kGoalIDsPerBook = kPageIDsPerBook * kGoalIDsPerPage;
    static const int kFirstMiscGoalID = 1000;
    static const int kPagePlanGroupBase = 800;

public:
    virtual void ClearGoalsAndUnlocks();
    virtual int GetUnlockCount(IGoalUnlock::UnlockType type);
    virtual bool IsUsed(IGoalUnlock::UnlockType type, short ID);
    virtual bool IsLocked(IGoalUnlock::UnlockType type, short ID);
    virtual bool IsUnlocked(IGoalUnlock::UnlockType type, short ID);
    virtual bool IsCompleted(IGoalUnlock::UnlockType type, short ID);
    virtual bool IsUsed(int book, int page, int goal);
    virtual bool IsUnlocked(int book, int page, int goal);
    virtual bool IsCompleted(int book, int page, int goal);
    virtual void GrantUnlock(IGoalUnlock::UnlockType type, short ID);
    virtual signed short GetStatus(IGoalUnlock::UnlockType type, short ID);
    virtual void SetStatus(IGoalUnlock::UnlockType type, short ID, short status);
    virtual bool IsRecentlyUnlocked(IGoalUnlock::UnlockType, short);
    virtual void SetRecentlyUnlocked(IGoalUnlock::UnlockType, short, bool);
    virtual void DoStream(ReconBuffer* rb, int version);
    virtual signed short TryEvaluateGoals(short book);
    virtual void PlanMade(short planID);
    virtual void ResourceHarvested(short id);
    virtual bool AreAnyMotivesLocked();
    virtual bool IsMotiveUnlocked(int motive);
    virtual void OpenAllBooksAndPages();
    virtual ~GoalUnlock();
    GoalUnlock();
    static int GetUnlockIndex(IGoalUnlock::UnlockType type, short id);
    static int GetUnlockIndex(int book, int page, int goal);
    signed short CheckBook1();
    signed short CheckBook2();
    signed short CheckBook3();
    signed short CheckBook4();
    signed short CheckBook5();
    signed short CheckBook6();
    signed short CheckMiscGoals();

private:
    signed char m_goalAndUnlockVars[kNumGoalAndUnlockVariables];
    signed short Tuning_210_MoodLevel;
    signed short Tuning_122_FriendLevel;
};

#endif
