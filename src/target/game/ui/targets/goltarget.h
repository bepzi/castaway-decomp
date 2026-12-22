#ifndef TARGET_GAME_UI_TARGETS_GOLTARGET_H
#define TARGET_GAME_UI_TARGETS_GOLTARGET_H

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/assets/shaders.h"
#include "target/game/simulator/core/igoalunlock.h"
#include "target/game/ui/targets/uisimulatorsupport.h"

class GOLTarget : public UIObjectBase
{
public:
    static const int kNumTabs = IGoalUnlock::kNumBooks;

public:
    struct BookTab;
    struct TabPage;
    struct TabPage
    {
        static const int kNumGoals = IGoalUnlock::kNumGoalsPerPage;

        TabPage()
        {
            unlocked = false;
            goalState[0] = UISimulatorSupport::kGoalStateUnused;
            goalState[1] = UISimulatorSupport::kGoalStateUnused;
            goalState[2] = UISimulatorSupport::kGoalStateUnused;
            goalState[3] = UISimulatorSupport::kGoalStateUnused;
        }

        int goalState[kNumGoals];
        bool unlocked;
    };
    struct BookTab
    {
        static const int kNumPages = IGoalUnlock::kNumPagesPerBook;

        BookTab()
        {
            tabShaderDiId = kShader_empty;
            tabShaderId = kShader_empty;
            tabShaderHiId = kShader_empty;
            totalPagesUnlocked = 0;
            currentPage = 0;
            unlocked = false;
        }

        int tabShaderId;
        int tabShaderHiId;
        int tabShaderDiId;
        TabPage pages[kNumPages];
        int currentPage;
        int totalPagesUnlocked;
        bool unlocked;
    };

    virtual ~GOLTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    GOLTarget();
    void ChangeTab(int tabNum);
    void UpdateGoalShaders();

private:
    UIStringGenerator m_tabIconTable;
    UIStringGenerator m_goalTextTable;
    UIStringGenerator m_checkmarkShaderTable;
    int m_currentTab;
    BookTab* m_tabs[kNumTabs];
    unsigned int m_filterId;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
