#include "target/game/ui/targets/pertarget.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/targets/r2ltarget.h"
#include "target/game/ui/targets/prgtarget.h"
#include "target/game/ui/targets/csptarget.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/uisimulatorsupport.h"

#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex PERTarget::m_HelpIndex =
    UISimulatorSupport::TutorialGUIManager::kTutorial_WantsFears;
unsigned int PERTarget::m_lastTab;
unsigned int PERTarget::m_HelpSubIndex;
static const char* const PER_exists = "PER_exists";
static const char* const PER_titleIcon = "PER_titleIcon";
static const char* const PER_set_tab = "PER_set_tab";
static const char* const PER_pet_test = "PER_pet_test";

enum PersonalTab
{
    kPersonalTabWantsFears = 0,
    kPersonalTabRelationships = 1,
    kPersonalTabCareer = 2,
    kPersonalTabSkills = 3,
    kPersonalTabUnknown4 = 4,
    kPersonalTabPersonality = 5,
    kPersonalTabProgress = 6,
    kPersonalTabUnknown7 = 7
};

static const int kNumPersonalFlashTabs = 7;

PERTarget::PERTarget()
{
    m_bPERLoaded = false;
    m_ControllerFilterID = 0;
    m_pR2LTarget = NULL;
    m_pCSPTarget = NULL;
    m_pPRGTarget = NULL;

    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &PERTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &PERTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &PERTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &PERTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "PERTarget";
    UIObjectBaseInit();

    InstallSetVariableCommand(PER_set_tab);
    InstallSetVariableCommand("PER_Rollover");
    InstallSetVariableCommand("PER_HoverTab");
    InstallGetVariableCommand(PER_exists);
    InstallGetVariableCommand(PER_pet_test);

    Install2DObject(PER_titleIcon, kShader_main_personal_hi, 0);
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_PER);

    m_pR2LTarget = new R2LTarget();
    m_pPRGTarget = new PRGTarget(false);
    m_pCSPTarget = new CSPTarget(CSPTarget::eTabs_Career, false);
#if defined(EA_PLATFORM_PS2)
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PERTarget::PERTarget");
#endif
}

PERTarget::~PERTarget()
{
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }

    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_PER);
    SAFE_DELETE(m_pCSPTarget);
    SAFE_DELETE(m_pPRGTarget);
    SAFE_DELETE(m_pR2LTarget);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
    UIObjectBaseClean();
#if defined(EA_PLATFORM_PS2)
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PERTarget::~PERTarget");
#endif
}

void PERTarget::Update() {}

void PERTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(PER_set_tab, szCommand) == 0)
    {
        unsigned int index = AtoI(szParams);
        const unsigned int MapSimIndex[kNumPersonalFlashTabs] = { kPersonalTabWantsFears,  kPersonalTabRelationships,
                                                                  kPersonalTabCareer,      kPersonalTabSkills,
                                                                  kPersonalTabPersonality, kPersonalTabProgress,
                                                                  kPersonalTabWantsFears };
        SelectTab(MapSimIndex[index]);
    }
    else if (varcmp("PER_HoverTab", szCommand))
    {
        unsigned int index = AtoI(szParams);
        const unsigned int MapSimIndex[kNumPersonalFlashTabs] = { kPersonalTabWantsFears,  kPersonalTabRelationships,
                                                                  kPersonalTabCareer,      kPersonalTabSkills,
                                                                  kPersonalTabPersonality, kPersonalTabProgress,
                                                                  kPersonalTabWantsFears };
        SelectTab(MapSimIndex[index]);
    }
    else if (strcmp("PER_Rollover", szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
}

char* PERTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    *retStr = 0;

    if (strcmp(PER_exists, szVar) == 0)
    {
        m_bPERLoaded = true;
        strcpy(retStr, "loaded");
    }
    else if (strcmp(PER_pet_test, szVar) == 0)
    {
        strcpy(retStr, "0");
    }

    strlen(retStr);
    return retStr;
}

unsigned short* PERTarget::GetLocalizable(const char*)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    unsigned short* outString;
    *wideStr = 0;

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

static inline bool show_tutorial(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                 char* titleid,
                                 char* bodyid,
                                 bool bFlag)
{
    if (!_gd.m_pH2DTarget)
    {
        return false;
    }
    _gd.m_pH2DTarget->TryCreateTutorialDialog(index, titleid, bodyid, false, bFlag,
                                              PERTarget::tutorial_dialog_callback);
    return true;
}

void PERTarget::tutorial_dialog_callback(int)
{
    switch (m_HelpIndex)
    {
        case UISimulatorSupport::TutorialGUIManager::kTutorial_WantsFears:
            m_HelpSubIndex++;
            if (m_HelpSubIndex == 1)
            {
                show_tutorial(m_HelpIndex, "wf_help_title", "wf_help_summary2_body", false);
            }
            else if (m_HelpSubIndex == 2)
            {
                show_tutorial(m_HelpIndex, "wf_help_title", "wf_help_body", true);
            }
            break;
        case UISimulatorSupport::TutorialGUIManager::kTutorial_Relationships:
            show_tutorial(m_HelpIndex, "rel_help_title", "rel_help_body", true);
            break;
        default:
            break;
    }
}

void PERTarget::SelectTab(unsigned int whichTab)
{
    switch (m_lastTab)
    {
        case kPersonalTabWantsFears:
            break;
        case kPersonalTabRelationships:
            m_pR2LTarget->SetTabState(false);
            break;
        case kPersonalTabCareer:
            m_pCSPTarget->ChangeSelectedTab(CSPTarget::eTabs_Career, false);
            break;
        case kPersonalTabSkills:
            m_pCSPTarget->ChangeSelectedTab(CSPTarget::eTabs_Skills, false);
            break;
        case kPersonalTabPersonality:
            m_pCSPTarget->ChangeSelectedTab(CSPTarget::eTabs_Personality, false);
            break;
        case kPersonalTabProgress:
            m_pPRGTarget->SetTabState(false);
            break;
        case kPersonalTabUnknown4:
        case kPersonalTabUnknown7:
            break;
    }

    m_lastTab = whichTab;
    switch (whichTab)
    {
        case kPersonalTabWantsFears:
            m_HelpSubIndex = 0;
            m_HelpIndex = UISimulatorSupport::TutorialGUIManager::kTutorial_WantsFears;
            show_tutorial(m_HelpIndex, "wf_help_title", "wf_help_summary_body", false);
            break;
        case kPersonalTabRelationships:
            m_pR2LTarget->SetTabState(true);
            m_HelpSubIndex = 0;
            m_HelpIndex = UISimulatorSupport::TutorialGUIManager::kTutorial_Relationships;
            show_tutorial(m_HelpIndex, "rel_help_title", "rel_help_summary_body", false);
            break;
        case kPersonalTabCareer:
            m_pCSPTarget->ChangeSelectedTab(CSPTarget::eTabs_Career, true);
            m_HelpSubIndex = 0;
            m_HelpIndex = UISimulatorSupport::TutorialGUIManager::kTutorial_Career;
            show_tutorial(m_HelpIndex, "career_help_title", "career_help_body", true);
            break;
        case kPersonalTabSkills:
            m_pCSPTarget->ChangeSelectedTab(CSPTarget::eTabs_Skills, true);
            m_HelpSubIndex = 0;
            m_HelpIndex = UISimulatorSupport::TutorialGUIManager::kTutorial_Skills;
            show_tutorial(m_HelpIndex, "skill_help_title", "skill_help_body", true);
            break;
        case kPersonalTabPersonality:
            m_pCSPTarget->ChangeSelectedTab(CSPTarget::eTabs_Personality, true);
            m_HelpSubIndex = 0;
            m_HelpIndex = UISimulatorSupport::TutorialGUIManager::kTutorial_Personality;
            show_tutorial(m_HelpIndex, "personality_help_title", "personality_help_body", true);
            break;
        case kPersonalTabProgress:
            m_pPRGTarget->SetTabState(true);
            break;
        case kPersonalTabUnknown4:
        case kPersonalTabUnknown7:
            break;
    }
}

bool PERTarget::FlashScreenReady() { return !_globals.m_pUIScreenManager->IsScreenManaged(UIScreenID_PER); }
