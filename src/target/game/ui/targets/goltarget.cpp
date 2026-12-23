#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/goltarget.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/core/uiqd.h"
#include "target/game/gamedata.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/core/wcharutil.h"
#include "target/game/appmain.h"
#include "actionmenu.h"
#include "uisimulatorsupport.h"
#include <string.h>
#include <stdlib.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

static const char* const GOL_exists = "GOL_exists";
static const char* const GOL_initialTab = "GOL_initialTab";
static const char* const GOL_totalTabs = "GOL_totalTabs";
static const char* const GOL_totalUnlockedTabs = "GOL_totalUnlockedTabs";
static const char* const GOL_pageCount = "GOL_pageCount";
static const char* const GOL_currentPage = "GOL_currentPage";
static const char* const GOL_tabChange = "GOL_tabChange";
static const char* const GOL_cancel = "GOL_cancel";
static const char* const GOL_pageChange = "GOL_pageChange";
static const char* const GOL_title = "GOL_title";
static const char* const GOL_tabTitle = "GOL_tabTitle";
static const char* const GOL_desc = "GOL_desc";
static const char* const GOL_pageNum = "GOL_pageNum";
static const char* const GOL_titleIcon = "GOL_titleIcon";
static const char* const GOL_rgKey = "GOL_rgKey";
static const char* const GOL_rgOffSetX = "GOL_rgOffSetX";
static const char* const GOL_rgOffSetY = "GOL_rgOffSetY";
static const char* const GOL_Rollover = "GOL_Rollover";
static const char* const GOL_HoverTab = "GOL_HoverTab";
static const char* const GOL_rgSizeX = "GOL_rgSizeX";
static const char* const GOL_rgSizeY = "GOL_rgSizeY";

GOLTarget::GOLTarget()
    : m_tabIconTable("GOL_tabIcon%s", kNumTabs, 1)
    , m_goalTextTable("GOL_goalText%s", TabPage::kNumGoals, 1)
    , m_checkmarkShaderTable("GOL_shdr%s", TabPage::kNumGoals, 1)
    , m_currentTab(0)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(10, "golSel", NULL, "golDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    int i;
    BookTab* pTab;
    int o;

    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &GOLTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &GOLTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &GOLTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &GOLTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "GOLTarget";
    UIObjectBaseInit();

    InstallGetVariableCommand(GOL_exists);
    InstallGetVariableCommand(GOL_initialTab);
    InstallGetVariableCommand(GOL_totalTabs);
    InstallGetVariableCommand(GOL_totalUnlockedTabs);
    InstallGetVariableCommand(GOL_pageCount);
    InstallGetVariableCommand(GOL_currentPage);

    InstallSetVariableCommand(GOL_tabChange);
    InstallSetVariableCommand(GOL_cancel);
    InstallSetVariableCommand(GOL_pageChange);
    InstallSetVariableCommand(GOL_rgKey);
    InstallSetVariableCommand(GOL_rgOffSetX);
    InstallSetVariableCommand(GOL_rgOffSetY);
    InstallSetVariableCommand(GOL_Rollover);
    InstallSetVariableCommand(GOL_HoverTab);
    InstallSetVariableCommand(GOL_rgSizeX);
    InstallSetVariableCommand(GOL_rgSizeY);

    InstallGetLocalizableCommand(GOL_title);
    InstallGetLocalizableCommand(GOL_tabTitle);
    InstallGetLocalizableCommand(GOL_desc);
    InstallGetLocalizableCommand(GOL_pageNum);

    Install2DObject(GOL_titleIcon, kShader_main_goals, 0);
    InstallAudio("GOL_SND_ENTER", kSample_ui_select);
    InstallAudio("GOL_SND_BROWSE", kSample_ui_out_of_bounds);
    InstallAudio("GOL_SND_CANCEL", kSample_ui_cancel);

    H2DTarget::IncPause(true);
    if (_gd.m_pH2DTarget->m_pActionMenu)
    {
        _gd.m_pH2DTarget->m_pActionMenu->CloseMenu(false);
    }

    for (i = 0; i < kNumTabs; i++)
    {
        m_tabs[i] = new BookTab;
        pTab = m_tabs[i];

        switch (i)
        {
            case IGoalUnlock::kBookSurvival - 1:
                pTab->tabShaderId = kShader_cat_goals_survival1;
                pTab->tabShaderHiId = kShader_cat_goals_survival1_hi;
                break;
            case IGoalUnlock::kBookSurvival2 - 1:
                pTab->tabShaderId = kShader_cat_goals_survival2;
                pTab->tabShaderHiId = kShader_cat_goals_survival2_hi;
                break;
            case IGoalUnlock::kBookShipwrecked - 1:
                pTab->tabShaderId = kShader_cat_goals_kensington1;
                pTab->tabShaderHiId = kShader_cat_goals_kensington1_hi;
                break;
            case IGoalUnlock::kBookBiscuitIsles - 1:
                pTab->tabShaderId = kShader_cat_goals_kensington2;
                pTab->tabShaderHiId = kShader_cat_goals_kensington2_hi;
                break;
            case IGoalUnlock::kBookBeardBeardLog - 1:
                pTab->tabShaderId = kShader_cat_goals_beard1;
                pTab->tabShaderHiId = kShader_cat_goals_beard1_hi;
                break;
            case IGoalUnlock::kBookPirateRetirement - 1:
                pTab->tabShaderId = kShader_cat_goals_beard2;
                pTab->tabShaderHiId = kShader_cat_goals_beard2_hi;
                break;
            default:
                pTab->tabShaderId = kShader_enemy_face;
                pTab->tabShaderHiId = kShader_smiley_face;
                break;
        }
        pTab->tabShaderDiId = kShader_cat_recipe_question_small;

        if (UISimulatorSupport::IsBookUnlocked(i))
        {
            pTab->unlocked = true;
            Install2DObject(m_tabIconTable[i], pTab->tabShaderId, 0);
            for (o = 0; o < BookTab::kNumPages; o++)
            {
                if (!UISimulatorSupport::IsPageUnlocked(i, o))
                {
                    continue;
                }

                pTab->pages[o].unlocked = true;
                for (int p = 0; p < TabPage::kNumGoals; p++)
                {
                    pTab->pages[o].goalState[p] = UISimulatorSupport::GetGoalState(i, o, p);
                }
                pTab->totalPagesUnlocked++;
            }
        }
        else
        {
            Install2DObject(m_tabIconTable[i], pTab->tabShaderDiId, 0);
        }
    }

    for (int i = 0; i < TabPage::kNumGoals; i++)
    {
        InstallGetLocalizableCommand(m_goalTextTable[i]);
    }

    ChangeTab(0);
    InstallUpdate(UIUpdateTable::eHighPriority);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "GOLTarget::GOLTarget");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#endif

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Goals);
    m_filterId = pushAptButtonFilterALL("Goals - GOLTarget");
}

GOLTarget::~GOLTarget()
{
    popAptButtonFilter(m_filterId);
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Goals);
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "GOLTarget::~GOLTarget");
    }
#endif
    H2DTarget::ReleasePause(true);
    UIObjectBaseClean();
}

void GOLTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

void GOLTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(GOL_tabChange, szCommand) == 0)
    {
        int tab = 0;
        Sscanf(szParams, "%d", &tab);
        ChangeTab(tab);
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (strcmp(GOL_cancel, szCommand) == 0)
    {
        if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->IsHudReturnPending())
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
            _gd.m_pH2DTarget->SetHudReturnPending(false);
        }
        else
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
        }
    }
    else if (varcmp(szCommand, GOL_pageChange))
    {
        int newPage = 0;
        Sscanf(szParams, "%d", &newPage);

        BookTab* pTab = m_tabs[m_currentTab];
        int testpage = pTab->currentPage;
        testpage += newPage;
        while (testpage >= 0 && testpage < BookTab::kNumPages)
        {
            if (pTab->pages[testpage].unlocked)
            {
                pTab->currentPage = testpage;
                break;
            }
            testpage += newPage;
        }

        UpdateGoalShaders();
    }
    else if (varcmp(GOL_HoverTab, szCommand))
    {
        int tabNum = AtoI(szParams);
        bool highlightIcon = false;
        for (int i = 0; i < kNumTabs; i++)
        {
            if (m_tabs[i] && m_tabs[i]->unlocked)
            {
                if (i == tabNum)
                {
                    Install2DObject(m_tabIconTable[i], m_tabs[i]->tabShaderHiId, 0);
                    highlightIcon = true;
                }
                else
                {
                    Install2DObject(m_tabIconTable[i], m_tabs[i]->tabShaderId, 0);
                }
            }
            else
            {
                // POTENTIAL RETAIL BUG: m_tabs[i] may be NULL
                Install2DObject(m_tabIconTable[i], m_tabs[i]->tabShaderDiId, 0);
            }
        }

        if (!highlightIcon)
        {
            const char* pIcon = m_tabIconTable[m_currentTab];
            Install2DObject(pIcon, m_tabs[m_currentTab]->tabShaderHiId, 0);
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp(GOL_rgKey, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (strcmp(GOL_rgOffSetX, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (strcmp(GOL_rgOffSetY, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
    else if (strcmp(GOL_rgSizeX, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
    }
    else if (strcmp(GOL_rgSizeY, szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
    }
#endif
    else if (strcmp(GOL_Rollover, szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
}

char* GOLTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    retStr[0] = 0;

    if (varcmp(GOL_exists, szVar))
    {
        strcpy(retStr, "loaded");
    }
    else if (varcmp(szVar, GOL_initialTab))
    {
        Sprintf(retStr, "%d", m_currentTab);
    }
    else if (varcmp(szVar, GOL_totalTabs))
    {
        Sprintf(retStr, "%d", kNumTabs);
    }
    else if (varcmp(szVar, GOL_totalUnlockedTabs))
    {
        int total = 0;
        for (int i = 0; i < kNumTabs; i++)
        {
            if (m_tabs[i]->unlocked)
            {
                total++;
            }
        }
        Sprintf(retStr, "%d", total);
    }
    else if (varcmp(szVar, GOL_pageCount))
    {
        Sprintf(retStr, "%d", m_tabs[m_currentTab]->totalPagesUnlocked);
    }
    else if (varcmp(szVar, GOL_currentPage))
    {
        Sprintf(retStr, "%d", m_tabs[m_currentTab]->currentPage);
    }

    strlen(retStr);
    return retStr;
}

unsigned short* GOLTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;

    if (varcmp(GOL_title, szVar))
    {
        ewcscpy(wideStr, _globals.GetPDAString("goals"));
    }
    else if (varcmp(GOL_tabTitle, szVar))
    {
        char dbString[256];
        char numStr[4];
        strcpy(dbString, "goal_tab_");
        Sprintf(numStr, "%d", m_currentTab);
        strcat(dbString, numStr);
        ewcscpy(wideStr, _globals.GetPDAString(dbString));
    }
    else if (varcmp(GOL_desc, szVar))
    {
        char dbString[256];
        Sprintf(dbString, "goal_tab_%d_page_%d_desc", m_currentTab, m_tabs[m_currentTab]->currentPage);
        ewcscpy(wideStr, _globals.GetPDAString(dbString));
    }
    else if (varcmp(GOL_pageNum, szVar))
    {
        char dbString[256];
        Sprintf(dbString, "goal_tab_%d_page_%d", m_currentTab, m_tabs[m_currentTab]->currentPage);
        ewcscpy(wideStr, _globals.GetPDAString(dbString));
    }
    else if (strncmp("GOL_goalText", szVar, 12) == 0)
    {
        BookTab* pTab = m_tabs[m_currentTab];
        int goalNum = AtoI(szVar + 12);
        if (pTab->pages[pTab->currentPage].goalState[goalNum] != UISimulatorSupport::kGoalStateUnused)
        {
            char dbString[256];
            Sprintf(dbString, "goal_tab_%d_page_%d_goal_", m_currentTab, pTab->currentPage);
            strcat(dbString, szVar + 12);
            ewcscpy(wideStr, _globals.GetPDAString(dbString));
        }
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void GOLTarget::ChangeTab(int tabNum)
{
    BookTab* pTab = m_tabs[((const GOLTarget*)this)->m_currentTab];
    if (pTab->unlocked)
    {
        Install2DObject(m_tabIconTable[m_currentTab], pTab->tabShaderId, 0);
    }
    else
    {
        Install2DObject(m_tabIconTable[m_currentTab], pTab->tabShaderDiId, 0);
    }

    m_currentTab = tabNum;
    pTab = m_tabs[tabNum];
    pTab->currentPage = 0;
    // RETAIL BUG: a tab with no unlocked page leaves currentPage at 3, past pages[3]
    while (pTab->currentPage < BookTab::kNumPages)
    {
        if (pTab->pages[pTab->currentPage].unlocked)
        {
            break;
        }
        pTab->currentPage++;
    }

    Install2DObject(m_tabIconTable[m_currentTab], pTab->tabShaderHiId, 0);
    UpdateGoalShaders();
}

void GOLTarget::UpdateGoalShaders()
{
    BookTab* pTab = m_tabs[m_currentTab];
    for (int i = 0; i < TabPage::kNumGoals; i++)
    {
        switch (pTab->pages[pTab->currentPage].goalState[i])
        {
            case UISimulatorSupport::kGoalStateNotCompleted:
                Install2DObject(m_checkmarkShaderTable[i], kShader_checkbox_off, 0);
                break;
            case UISimulatorSupport::kGoalStateCompleted:
                Install2DObject(m_checkmarkShaderTable[i], kShader_checkbox_on, 0);
                break;
            default:
                Install2DObject(m_checkmarkShaderTable[i], kShader_empty, 0);
                break;
        }
    }
}
