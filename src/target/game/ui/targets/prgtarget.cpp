#include "target/game/ui/targets/prgtarget.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/gamedata.h"
#include "target/game/player.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "target/game/wstringutil.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

static const char* const PRG_exists = "PRG_exists";
static const char* const PRG_Sections = "PRG_Sections";
static const char* const PRG_Section0 = "PRG_Section0";
static const char* const PRG_Section1 = "PRG_Section1";
static const char* const PRG_Section2 = "PRG_Section2";
static const char* const PRG_Stat0 = "PRG_Stat0";
static const char* const PRG_Stat1 = "PRG_Stat1";
static const char* const PRG_Stat2 = "PRG_Stat2";
static const char* const PRG_Stat3 = "PRG_Stat3";
static const char* const PRG_Stat4 = "PRG_Stat4";
static const char* const PRG_Stat5 = "PRG_Stat5";
static const char* const PRG_Stat6 = "PRG_Stat6";
static const char* const PRG_Stat7 = "PRG_Stat7";
static const char* const PRG_Stat8 = "PRG_Stat8";
static const char* const PRG_Stat9 = "PRG_Stat9";
static const char* const PRG_Stat10 = "PRG_Stat10";
static const char* const PRG_Stat11 = "PRG_Stat11";
static const char* const PRG_Stat12 = "PRG_Stat12";
static const char* const PRG_StatVal0 = "PRG_StatVal0";
static const char* const PRG_StatVal1 = "PRG_StatVal1";
static const char* const PRG_StatVal2 = "PRG_StatVal2";
static const char* const PRG_StatVal3 = "PRG_StatVal3";
static const char* const PRG_StatVal4 = "PRG_StatVal4";
static const char* const PRG_StatVal5 = "PRG_StatVal5";
static const char* const PRG_StatVal6 = "PRG_StatVal6";
static const char* const PRG_StatVal7 = "PRG_StatVal7";
static const char* const PRG_StatVal8 = "PRG_StatVal8";
static const char* const PRG_StatVal9 = "PRG_StatVal9";
static const char* const PRG_StatVal10 = "PRG_StatVal10";
static const char* const PRG_StatVal11 = "PRG_StatVal11";
static const char* const PRG_StatVal12 = "PRG_StatVal12";
static const char* const PRG_CANCEL_BUTTON = "PRG_CANCEL_BUTTON";
const char* PRG_CLOSE_MENU = "PRG_Close_Screen";

int GetMaxedCareers()
{
    int numMaxed = 0;
    Family* family = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
    if (!family)
    {
        return -1;
    }

    for (int i = PRGTarget::kFirstCareerStat; i <= PRGTarget::kLastCareerStat; i++)
    {
        if (family->GetStatValue(i) == PRGTarget::kMaxCareerPromotions)
        {
            numMaxed++;
        }
    }

    return numMaxed;
}

int GetFamilyTotalPromotions()
{
    Family* pFamily = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
    int total = 0;
    for (int i = 0; i < PRGTarget::kNumCareers; i++)
    {
        total += pFamily->GetStatValue(i + PRGTarget::kFirstCareerStat);
        if (total > PRGTarget::kMaxTotalPromotions)
        {
            total = PRGTarget::kMaxTotalPromotions;
        }
    }

    return total;
}

int GetIndividualTotalSkillPoints()
{
    Neighbor* n = _gd.GetPlayer()->GetSelectedNeighbor();
    int result = 0;
    if (n)
    {
        result = n->GetNeighborPersonData(Neighbor::kNeighborDataCookingSkill) / Neighbor::kSkillPointsPerLevel +
                 n->GetNeighborPersonData(Neighbor::kNeighborDataRepairSkill) / Neighbor::kSkillPointsPerLevel +
                 n->GetNeighborPersonData(Neighbor::kNeighborDataSocialSkill) / Neighbor::kSkillPointsPerLevel +
                 n->GetNeighborPersonData(Neighbor::kNeighborDataPhysicalSkill) / Neighbor::kSkillPointsPerLevel +
                 n->GetNeighborPersonData(Neighbor::kNeighborDataLogicSkill) / Neighbor::kSkillPointsPerLevel +
                 n->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill) / Neighbor::kSkillPointsPerLevel +
                 n->GetNeighborPersonData(Neighbor::kNeighborDataCleaningSkill) / Neighbor::kSkillPointsPerLevel;
    }

    return result;
}

int GetIndividualMaxedSkills()
{
    Neighbor* n = _gd.GetPlayer()->GetSelectedNeighbor();
    int result = 0;
    if (n)
    {
        int a = n->GetNeighborPersonData(Neighbor::kNeighborDataRepairSkill) == Neighbor::kMaxSkillPoints;
        int b = n->GetNeighborPersonData(Neighbor::kNeighborDataCookingSkill) == Neighbor::kMaxSkillPoints;
        int c = n->GetNeighborPersonData(Neighbor::kNeighborDataSocialSkill) == Neighbor::kMaxSkillPoints;
        int d = n->GetNeighborPersonData(Neighbor::kNeighborDataPhysicalSkill) == Neighbor::kMaxSkillPoints;
        int e = n->GetNeighborPersonData(Neighbor::kNeighborDataLogicSkill) == Neighbor::kMaxSkillPoints;
        int f = n->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill) == Neighbor::kMaxSkillPoints;
        int g = n->GetNeighborPersonData(Neighbor::kNeighborDataCleaningSkill) == Neighbor::kMaxSkillPoints;
        result = b + a + c + d + e + f + g;
    }

    return result;
}

int GetMaxedCareersPossible() { return PRGTarget::kNumCareers; }

int GetFamilyTotalPromotionsPossible() { return PRGTarget::kMaxTotalPromotions; }

int GetIndividualTotalSkillPointsPossible() { return PRGTarget::kNumSkills * Neighbor::kMaxSkillLevel; }

int GetIndividualMaxedSkillsPossible() { return PRGTarget::kNumSkills; }

struct PersonalInfoStat
{
    int (*calculationFunction)();
    int (*possibleFucntion)();
    char* uiString;
};

PersonalInfoStat m_StatusFetchers[PRGTarget::kNumStats] = {
    { GetIndividualTotalSkillPoints, GetIndividualTotalSkillPointsPossible, "unlock_skill_points" },
    { GetIndividualMaxedSkills, GetIndividualMaxedSkillsPossible, "unlock_skill_maxed" },
    { GetMaxedCareers, GetMaxedCareersPossible, "stats_maxed_careers" },
    { GetFamilyTotalPromotions, GetFamilyTotalPromotionsPossible, "unlock_promotions" },
};

static const char* const PRG_TabIcon0 = "PRG_TabIcon0";

PRGTarget::PRGTarget(bool load_flash)
{
    m_bPRGLoaded = false;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &PRGTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &PRGTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &PRGTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UIObjectBase::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "PRGTarget";
    UIObjectBaseInit();

    InstallGetVariableCommand(PRG_exists);
    InstallGetVariableCommand(PRG_Sections);

    InstallSetVariableCommand(PRG_CANCEL_BUTTON);
    InstallSetVariableCommand(PRG_CLOSE_MENU);
    InstallSetVariableCommand("PRG_Cancel");

    InstallGetLocalizableCommand("PRG_title");
    InstallGetLocalizableCommand("PRG_aspiration_title");
    InstallGetLocalizableCommand("PRG_aspiration_value");
    InstallGetLocalizableCommand("PRG_overall_title");
    InstallGetLocalizableCommand("PRG_overall_value");
    InstallGetLocalizableCommand(PRG_Section0);
    InstallGetLocalizableCommand(PRG_Section1);
    InstallGetLocalizableCommand(PRG_Section2);
    InstallGetLocalizableCommand(PRG_Stat0);
    InstallGetLocalizableCommand(PRG_Stat1);
    InstallGetLocalizableCommand(PRG_Stat2);
    InstallGetLocalizableCommand(PRG_Stat3);
    InstallGetLocalizableCommand(PRG_Stat4);
    InstallGetLocalizableCommand(PRG_Stat5);
    InstallGetLocalizableCommand(PRG_Stat6);
    InstallGetLocalizableCommand(PRG_Stat7);
    InstallGetLocalizableCommand(PRG_Stat8);
    InstallGetLocalizableCommand(PRG_Stat9);
    InstallGetLocalizableCommand(PRG_Stat10);
    InstallGetLocalizableCommand(PRG_Stat11);
    InstallGetLocalizableCommand(PRG_Stat12);
    InstallGetLocalizableCommand(PRG_StatVal0);
    InstallGetLocalizableCommand(PRG_StatVal1);
    InstallGetLocalizableCommand(PRG_StatVal2);
    InstallGetLocalizableCommand(PRG_StatVal3);
    InstallGetLocalizableCommand(PRG_StatVal4);
    InstallGetLocalizableCommand(PRG_StatVal5);
    InstallGetLocalizableCommand(PRG_StatVal6);
    InstallGetLocalizableCommand(PRG_StatVal7);
    InstallGetLocalizableCommand(PRG_StatVal8);
    InstallGetLocalizableCommand(PRG_StatVal9);
    InstallGetLocalizableCommand(PRG_StatVal10);
    InstallGetLocalizableCommand(PRG_StatVal11);
    InstallGetLocalizableCommand(PRG_StatVal12);

    Install2DObject(PRG_TabIcon0, kShader_cat_stats, 0);
    InstallAudio("PRG_SndCancel", kSample_ui_cancel);

    if (load_flash)
    {
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_PRGTarget);
    }

    m_ControllerFilterID = pushAptButtonFilterALL("PRGTarget");
}

PRGTarget::~PRGTarget()
{
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }
    if (m_bPRGLoaded)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_PRGTarget);
    }
    UIObjectBaseClean();
}

void PRGTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(PRG_CLOSE_MENU, szCommand) == 0)
    {
        Shutdown();
    }
    else if (strcmp("PRG_Cancel", szCommand) == 0)
    {
        Shutdown();
    }
    else if (strcmp(PRG_CANCEL_BUTTON, szCommand) == 0)
    {
        OnCancelKeyPressed(szCommand, szParams);
    }
}

unsigned short* PRGTarget::GetLocalizable(const char* szVar)
{
    if (isdigit(*szVar))
    {
        szVar++;
    }

    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    *wideStr = 0;

    if (strcmp("PRG_Text", szVar) == 0)
    {
        ewcscpy(wideStr, (const unsigned short*)L"Progress");
    }
    else if (strcmp("PRG_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetPDAString("header_progress"));
    }
    else if (strcmp("PRG_aspiration_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetPDAString("unlock_aspiration"));
    }
    else if (strcmp("PRG_aspiration_value", szVar) == 0)
    {
        int totalScore = GetNeighborhood()->GetTotalAspirationPoints();
        StackString2<256> monStr;
        GetMoneyString(totalScore, monStr, kMoneyStringNoSymbol);
        ewcscpy(wideStr, monStr.c_str());
    }
    else if (strcmp("PRG_overall_title", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetPDAString("unlock_overall"));
    }
    else if (strcmp("PRG_overall_value", szVar) == 0) {}
    else if (strncmp("PRG_Section", szVar, 11) == 0)
    {
        int n = 0;
        Sscanf(szVar, "PRG_Section%d", &n);
        n += m_SkipSections;
        switch (n)
        {
            case kSectionIndividual:
                ewcscpy(wideStr, _globals.GetPDAString("stats_individual"));
                break;
            case kSectionFamily:
                ewcscpy(wideStr, _globals.GetPDAString("stats_family"));
                break;
            case kSectionTown:
                ewcscpy(wideStr, _globals.GetPDAString("stats_town"));
                break;
        }
    }
    else if (strncmp("PRG_StatVal", szVar, 11) == 0)
    {
        int n = 0;
        Sscanf(szVar, "PRG_StatVal%d", &n);
        n += m_SkipStats;

        int statValue = m_StatusFetchers[n].calculationFunction();
        makeNumberString(statValue, wideStr);

        int possible = m_StatusFetchers[n].possibleFucntion();
        if (possible > 0)
        {
            unsigned short possibleStr[64];
            makeNumberString(possible, possibleStr);
            ewcscat(wideStr, (const unsigned short*)L"/");
            ewcscat(wideStr, possibleStr);
        }
        else
        {
            makeMoneyString(statValue, wideStr, false);
        }
    }
    else if (strncmp("PRG_Stat", szVar, 8) == 0)
    {
        int n = 0;
        Sscanf(szVar, "PRG_Stat%d", &n);
        n += m_SkipStats;
        ewcscpy(wideStr, _globals.GetPDAString(m_StatusFetchers[n].uiString));
    }
    else if (strcmp("PRG_HelpButton", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("callout_help", NULL));
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

char* PRGTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    *retStr = 0;

    if (varcmp(PRG_Sections, szVar))
    {
        if (UISimulatorSupport::SelectedSimIsPet())
        {
            strcpy(retStr, "4,6");
            m_SkipStats = 2;
            m_SkipSections = 1;
        }
        else
        {
            strcpy(retStr, "2,4,6");
            m_SkipSections = 0;
            m_SkipStats = 0;
        }
    }
    else if (varcmp(PRG_exists, szVar))
    {
        m_bPRGLoaded = true;
        strcpy(retStr, "loaded");
    }

    strlen(retStr);
    return retStr;
}

void PRGTarget::OnCancelKeyPressed(const char*, const char*)
{ StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU); }

void PRGTarget::SetTabState(bool b)
{
    if (b)
    {
        Install2DObject(PRG_TabIcon0, kShader_cat_stats_hi, 0);
    }
    else
    {
        Install2DObject(PRG_TabIcon0, kShader_cat_stats, 0);
    }
}

void PRGTarget::Shutdown() { StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU); }
