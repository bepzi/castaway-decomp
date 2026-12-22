#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/csptarget.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/ezodiac.h"

static const unsigned int CSP_TabIconIds[CSPTarget::kNumTabs] = { kShader_cat_career, kShader_cat_skills,
                                                                  kShader_cat_personality };

static const unsigned int CSP_TabSelectedIconIds[CSPTarget::kNumTabs] = { kShader_cat_career_hi, kShader_cat_skills_hi,
                                                                          kShader_cat_personality_hi };

static const unsigned int CSP_ZodiacIconIds[CSPTarget::kNumZodiacIcons] = {
    kShader_empty,           kShader_cas_cba_aries,       kShader_cas_cba_taurus,    kShader_cas_cba_gemini,
    kShader_cas_cba_cancer,  kShader_cas_cba_leo,         kShader_cas_cba_virgo,     kShader_cas_cba_libra,
    kShader_cas_cba_scorpio, kShader_cas_cba_sagittarius, kShader_cas_cba_capricorn, kShader_cas_cba_aquarius,
    kShader_cas_cba_pisces
};

static const unsigned int CSP_JobIconIds[CSPTarget::kNumJobs] = { kShader_cat_job_collecting, kShader_cat_job_cooking,
                                                                  kShader_cat_job_fishing, kShader_cat_job_gathering };

static const unsigned int CSP_SkillIconIds[CSPTarget::kNumSkillIcons] = {
    kShader_cat_skill_cooking, kShader_cat_skill_mech,  kShader_cat_skill_charisma,
    kShader_cat_skill_body,    kShader_cat_skill_logic, kShader_cat_skill_creativity
};

static const char* const CSP_Cancel = "CSP_Cancel";
static const char* const CSP_CurrTab = "CSP_CurrTab";
static const char* const CSP_ShowHelp = "CSP_ShowHelp";
static const char* const CSP_exists = "CSP_exists";
static const char* const CSP_CancelEnabled = "CSP_CancelEnabled";
static const char* const CSP_HasJob = "CSP_HasJob";
static const char* const CSP_SkillValue0 = "CSP_SkillValue0";
static const char* const CSP_SkillValue1 = "CSP_SkillValue1";
static const char* const CSP_SkillValue2 = "CSP_SkillValue2";
static const char* const CSP_SkillValue3 = "CSP_SkillValue3";
static const char* const CSP_SkillValue4 = "CSP_SkillValue4";
static const char* const CSP_SkillValue5 = "CSP_SkillValue5";
static const char* const CSP_SkillValue6 = "CSP_SkillValue6";
static const char* const CSP_IsMale = "CSP_IsMale";
static const char* const CSP_TraitVal0 = "CSP_TraitVal0";
static const char* const CSP_TraitVal1 = "CSP_TraitVal1";
static const char* const CSP_TraitVal2 = "CSP_TraitVal2";
static const char* const CSP_TraitVal3 = "CSP_TraitVal3";
static const char* const CSP_TraitVal4 = "CSP_TraitVal4";
static const char* const CSP_JobName = "CSP_JobName";
static const char* const CSP_JobTime = "CSP_JobTime";
static const char* const CSP_JobDescription = "CSP_JobDescription";
static const char* const CSP_SkillName0 = "CSP_SkillName0";
static const char* const CSP_SkillName1 = "CSP_SkillName1";
static const char* const CSP_SkillName2 = "CSP_SkillName2";
static const char* const CSP_SkillName3 = "CSP_SkillName3";
static const char* const CSP_SkillName4 = "CSP_SkillName4";
static const char* const CSP_SkillName5 = "CSP_SkillName5";
static const char* const CSP_SkillName6 = "CSP_SkillName6";
static const char* const CSP_SkillValueText0 = "CSP_SkillValueText0";
static const char* const CSP_SkillValueText1 = "CSP_SkillValueText1";
static const char* const CSP_SkillValueText2 = "CSP_SkillValueText2";
static const char* const CSP_SkillValueText3 = "CSP_SkillValueText3";
static const char* const CSP_SkillValueText4 = "CSP_SkillValueText4";
static const char* const CSP_SkillValueText5 = "CSP_SkillValueText5";
static const char* const CSP_SkillValueText6 = "CSP_SkillValueText6";
static const char* const CSP_ZodiacSignName = "CSP_ZodiacSignName";
static const char* const CSP_GenCode = "CSP_GenCode";
static const char* const CSP_JobIcon = "CSP_JobIcon";
static const char* const CSP_ZodiacIcon = "CSP_ZodiacIcon";
static const char* const CSP_TabIcon0 = "CSP_TabIcon0";
static const char* const CSP_TabIcon1 = "CSP_TabIcon1";
static const char* const CSP_TabIcon2 = "CSP_TabIcon2";
static const char* const CSP_SkillIcon0 = "CSP_SkillIcon0";
static const char* const CSP_SkillIcon1 = "CSP_SkillIcon1";
static const char* const CSP_SkillIcon2 = "CSP_SkillIcon2";
static const char* const CSP_SkillIcon3 = "CSP_SkillIcon3";
static const char* const CSP_SkillIcon4 = "CSP_SkillIcon4";
static const char* const CSP_SkillIcon5 = "CSP_SkillIcon5";

static bool make_number_string(int number, unsigned short* pDst)
{
    if (!pDst)
    {
        return false;
    }

    char tempbuff[32] = { 0 };
    int len = Sprintf(tempbuff, "%d", number);
    UTF8ToUCS2(tempbuff, len + 1, pDst);
    return true;
}

CSPTarget::CSPTarget(CSPTarget::eTabs currentTab, bool load_flash) : m_CSPLoaded(false)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &CSPTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &CSPTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &CSPTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UIObjectBase::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "CSPTarget";
    UIObjectBaseInit();
    m_ControllerFilterID = pushAptButtonFilterALL("CSPTarget");

    InstallGetVariableCommand(CSP_exists);
    InstallGetVariableCommand(CSP_CancelEnabled);
    InstallGetVariableCommand(CSP_HasJob);
    InstallGetVariableCommand(CSP_SkillValue0);
    InstallGetVariableCommand(CSP_SkillValue1);
    InstallGetVariableCommand(CSP_SkillValue2);
    InstallGetVariableCommand(CSP_SkillValue3);
    InstallGetVariableCommand(CSP_SkillValue4);
    InstallGetVariableCommand(CSP_SkillValue5);
    InstallGetVariableCommand(CSP_SkillValue6);
    InstallGetVariableCommand(CSP_IsMale);
    InstallGetVariableCommand(CSP_TraitVal0);
    InstallGetVariableCommand(CSP_TraitVal1);
    InstallGetVariableCommand(CSP_TraitVal2);
    InstallGetVariableCommand(CSP_TraitVal3);
    InstallGetVariableCommand(CSP_TraitVal4);

    InstallSetVariableCommand(CSP_Cancel);
    InstallSetVariableCommand(CSP_CurrTab);
    InstallSetVariableCommand(CSP_ShowHelp);

    InstallGetLocalizableCommand(CSP_JobName);
    InstallGetLocalizableCommand(CSP_JobTime);
    InstallGetLocalizableCommand(CSP_JobDescription);
    InstallGetLocalizableCommand(CSP_SkillName0);
    InstallGetLocalizableCommand(CSP_SkillName1);
    InstallGetLocalizableCommand(CSP_SkillName2);
    InstallGetLocalizableCommand(CSP_SkillName3);
    InstallGetLocalizableCommand(CSP_SkillName4);
    InstallGetLocalizableCommand(CSP_SkillName5);
    InstallGetLocalizableCommand(CSP_SkillName6);
    InstallGetLocalizableCommand(CSP_SkillValueText0);
    InstallGetLocalizableCommand(CSP_SkillValueText1);
    InstallGetLocalizableCommand(CSP_SkillValueText2);
    InstallGetLocalizableCommand(CSP_SkillValueText3);
    InstallGetLocalizableCommand(CSP_SkillValueText4);
    InstallGetLocalizableCommand(CSP_SkillValueText5);
    InstallGetLocalizableCommand(CSP_SkillValueText6);
    InstallGetLocalizableCommand(CSP_ZodiacSignName);
    InstallGetLocalizableCommand(CSP_GenCode);

    if (UISimulatorSupport::SelectedSimIsPet())
    {
        Install2DObject(CSP_TabIcon0, kShader_cat_personality_pet, 0);
    }
    else
    {
        Install2DObject(CSP_TabIcon0, CSP_TabIconIds[eTabs_Career], 0);
        Install2DObject(CSP_TabIcon1, CSP_TabIconIds[eTabs_Skills], 0);
        Install2DObject(CSP_TabIcon2, CSP_TabIconIds[eTabs_Personality], 0);
    }

    Install2DObject(CSP_SkillIcon0, CSP_SkillIconIds[eSkills_Cooking], 0);
    Install2DObject(CSP_SkillIcon1, CSP_SkillIconIds[eSkills_Mechanical], 0);
    Install2DObject(CSP_SkillIcon2, CSP_SkillIconIds[eSkills_Charisma], 0);
    Install2DObject(CSP_SkillIcon3, CSP_SkillIconIds[eSkills_Body], 0);
    Install2DObject(CSP_SkillIcon4, CSP_SkillIconIds[eSkills_Logic], 0);
    Install2DObject(CSP_SkillIcon5, CSP_SkillIconIds[eSkills_Creativity], 0);

    InstallAudio("CSP_SndTabChanged", kSample_ui_panel_scroll);
    InstallAudio("CSP_SndCancel", kSample_ui_close);
    InstallAudio("CSP_Browse", kSample_ui_browse);

    m_selectedTab = eTabs_None;
    cXPerson* person = _globals._pSelectedSim;
    Neighbor* n = person ? person->GetNeighbor() : NULL;
    if (n)
    {
        SetupSkills(n);
        SetupJob(n);
        SetupPersonality(n);
    }

    if (load_flash)
    {
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_PDACareerSkillsPersonality);
    }

    ChangeSelectedTab(currentTab, false);
}

CSPTarget::~CSPTarget()
{
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }
    if (m_CSPLoaded)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_PDACareerSkillsPersonality);
    }
    UIObjectBaseClean();
}

void CSPTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (varcmp(CSP_Cancel, szCommand))
    {
        if (!m_helpDialog.m_enabled && _globals.m_pRouter)
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
        }
    }
    else if (varcmp(CSP_ShowHelp, szCommand)) {}
    else if (varcmp(CSP_CurrTab, szCommand))
    {
        int currTab = AtoI(szParams);
        ChangeSelectedTab((eTabs)currTab, true);
    }
}

char* CSPTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    *retStr = 0;

    if (varcmp(CSP_HasJob, szVar))
    {
        if (m_jobID == eJobs_None)
        {
            Sprintf(retStr, "0");
        }
        else
        {
            Sprintf(retStr, "1");
        }
    }
    else if (strncmp("CSP_SkillValue", szVar, 14) == 0)
    {
        int skillId = -1;
        Sscanf(szVar, "CSP_SkillValue%i", &skillId);
        int val = m_skillValues[skillId];
        if (val > Neighbor::kMaxSkillLevel)
        {
            val = Neighbor::kMaxSkillLevel;
        }
        Sprintf(retStr, "%i", val);
    }
    else if (strncmp("CSP_TraitVal", szVar, 12) == 0)
    {
        int id = -1;
        Sscanf(szVar, "CSP_TraitVal%i", &id);
        if (UISimulatorSupport::SelectedSimIsPet())
        {
            int val = m_zodiacValues[id];
            strcpy(retStr, "0");
            if (val >= 0 && val <= kMaxPersonalityValue)
            {
                int paws[kMaxPersonalityValue + 1] = { 0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 2 };
                Sprintf(retStr, "%i", paws[val]);
            }
        }
        else
        {
            Sprintf(retStr, "%i", m_zodiacValues[id]);
        }
    }
    else if (varcmp(CSP_IsMale, szVar))
    {
        bool male = _globals._pSelectedSim->IsMale();
        strcpy(retStr, male ? "1" : "0");
    }
    else if (varcmp(CSP_CancelEnabled, szVar))
    {
        Sprintf(retStr, "%d", !m_helpDialog.m_enabled);
    }
    else if (varcmp(CSP_exists, szVar))
    {
        m_CSPLoaded = true;
        strcpy(retStr, "loaded");
    }

    strlen(retStr);
    return retStr;
}

unsigned short* CSPTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    *wideStr = 0;

    if (varcmp(CSP_JobName, szVar))
    {
        switch (m_jobID)
        {
            case eJobs_Fisherman:
                if (m_isMale)
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_fisherman_m"));
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_fisherman_f"));
                }
                break;

            case eJobs_Collector:
                if (m_isMale)
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_collector_m"));
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_collector_f"));
                }
                break;

            case eJobs_Gatherer:
                if (m_isMale)
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_gatherer_m"));
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_gatherer_f"));
                }
                break;

            case eJobs_Cook:
                if (m_isMale)
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_cook_m"));
                }
                else
                {
                    ewcscpy(wideStr, _globals.GetPDAString("job_cook_f"));
                }
                break;

            default:
                ewcscpy(wideStr, _globals.GetPDAString("job_none"));
                break;
        }
    }
    else if (varcmp(CSP_JobTime, szVar))
    {
        switch (m_jobID)
        {
            case eJobs_Fisherman:
                ewcscpy(wideStr, _globals.GetPDAString("job_time_once"));
                break;
            case eJobs_Collector:
                ewcscpy(wideStr, _globals.GetPDAString("job_time_once"));
                break;
            case eJobs_Gatherer:
                ewcscpy(wideStr, _globals.GetPDAString("job_time_once"));
                break;
            case eJobs_Cook:
                ewcscpy(wideStr, _globals.GetPDAString("job_time_twice"));
                break;
            default:
                ewcscpy(wideStr, (const unsigned short*)L"");
                break;
        }
    }
    else if (varcmp(CSP_JobDescription, szVar))
    {
        switch (m_jobID)
        {
            case eJobs_Fisherman:
                ewcscpy(wideStr, _globals.GetPDAString("job_desc_fisherman"));
                break;
            case eJobs_Collector:
                ewcscpy(wideStr, _globals.GetPDAString("job_desc_collector"));
                break;
            case eJobs_Gatherer:
                ewcscpy(wideStr, _globals.GetPDAString("job_desc_gatherer"));
                break;
            case eJobs_Cook:
                ewcscpy(wideStr, _globals.GetPDAString("job_desc_cook"));
                break;
            default:
                ewcscpy(wideStr, (const unsigned short*)L"");
                break;
        }
    }
    else if (strncmp("CSP_SkillName", szVar, 13) == 0)
    {
        int skillId = -1;
        Sscanf(szVar, "CSP_SkillName%i", &skillId);
        switch (skillId)
        {
            case eSkills_Body:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillBody));
                break;
            case eSkills_Charisma:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillCharisma));
                break;
            case eSkills_Cleaning:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillCleaning));
                break;
            case eSkills_Cooking:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillCooking));
                break;
            case eSkills_Creativity:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillCreativity));
                break;
            case eSkills_Logic:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillLogic));
                break;
            case eSkills_Mechanical:
                ewcscpy(wideStr, _globals.GetWantFearCategoryString(kWantCategorySkill, kPlanSkillMechanical));
                break;
        }
    }
    else if (strncmp("CSP_SkillValueText", szVar, 18) == 0)
    {
        int skillId = -1;
        Sscanf(szVar, "CSP_SkillValueText%i", &skillId);
        int val = m_skillValues[skillId];
        if (val > Neighbor::kMaxSkillLevel)
        {
            val = Neighbor::kMaxSkillLevel;
        }
        make_number_string(val, wideStr);
    }
    else if (varcmp(CSP_ZodiacSignName, szVar))
    {
        m_zodiacSignStr.length();
        ewcscpy(wideStr, m_zodiacSignStr.c_str());
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void CSPTarget::ChangeSelectedTab(CSPTarget::eTabs newTab, bool bHI)
{
    switch (newTab)
    {
        case eTabs_Career:
            if (bHI)
            {
                Install2DObject(CSP_TabIcon0, kShader_cat_career_hi, 0);
            }
            else
            {
                Install2DObject(CSP_TabIcon0, kShader_cat_career, 0);
            }
            break;

        case eTabs_Skills:
            if (bHI)
            {
                Install2DObject(CSP_TabIcon1, kShader_cat_skills_hi, 0);
            }
            else
            {
                Install2DObject(CSP_TabIcon1, kShader_cat_skills, 0);
            }
            break;

        case eTabs_Personality:
            if (UISimulatorSupport::SelectedSimIsPet())
            {
                if (bHI)
                {
                    Install2DObject(CSP_TabIcon0, kShader_cat_personality_pet_hi, 0);
                }
                else
                {
                    Install2DObject(CSP_TabIcon0, kShader_cat_personality_pet, 0);
                }
            }
            else if (bHI)
            {
                Install2DObject(CSP_TabIcon2, kShader_cat_personality_hi, 0);
            }
            else
            {
                Install2DObject(CSP_TabIcon2, kShader_cat_personality, 0);
            }
            break;
    }

    m_selectedTab = newTab;
}

void CSPTarget::SetupJob(Neighbor* n)
{
    m_jobID = n->GetNeighborPersonData(Neighbor::kNeighborDataJobID);
    switch (m_jobID)
    {
        case kJobCollector:
            m_jobID = eJobs_Collector;
            break;
        case kJobCook:
            m_jobID = eJobs_Cook;
            break;
        case kJobFisherman:
            m_jobID = eJobs_Fisherman;
            break;
        case kJobGatherer:
            m_jobID = eJobs_Gatherer;
            break;
        default:
            m_jobID = eJobs_None;
            break;
    }

    if (m_jobID != eJobs_None)
    {
        Install2DObject(CSP_JobIcon, CSP_JobIconIds[m_jobID], 0);
    }

    m_isMale = n->GetPerson()->IsMale();
}

void CSPTarget::SetupSkills(const Neighbor* n)
{
    int skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataPhysicalSkill);
    m_skillValues[eSkills_Body] = skillNum / Neighbor::kSkillPointsPerLevel;
    skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataSocialSkill);
    m_skillValues[eSkills_Charisma] = skillNum / Neighbor::kSkillPointsPerLevel;
    skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataCookingSkill);
    m_skillValues[eSkills_Cooking] = skillNum / Neighbor::kSkillPointsPerLevel;
    skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataCleaningSkill);
    m_skillValues[eSkills_Cleaning] = skillNum / Neighbor::kSkillPointsPerLevel;
    skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataCreativitySkill);
    m_skillValues[eSkills_Creativity] = skillNum / Neighbor::kSkillPointsPerLevel;
    skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataLogicSkill);
    m_skillValues[eSkills_Logic] = skillNum / Neighbor::kSkillPointsPerLevel;
    skillNum = n->GetNeighborPersonData(Neighbor::kNeighborDataRepairSkill);
    m_skillValues[eSkills_Mechanical] = skillNum / Neighbor::kSkillPointsPerLevel;
}

void CSPTarget::SetupPersonality(Neighbor* n)
{
    m_zodiacSign = ComputeZodiacSign(n->GetNeighborPersonDataArray());
    m_zodiacSignStr = GetZodiacName(m_zodiacSign);

    if (m_zodiacSign >= 0 && m_zodiacSign < kNumZodiacIcons)
    {
        Install2DObject(CSP_ZodiacIcon, CSP_ZodiacIconIds[m_zodiacSign], 0);
    }
    else
    {
        Install2DObject(CSP_ZodiacIcon, get_blank_shader_id(), 0);
    }

    m_zodiacValues[kPersonalityOutgoing] = n->GetNeighborPersonData(Neighbor::kNeighborDataOutgoing);
    m_zodiacValues[kPersonalityNice] = n->GetNeighborPersonData(Neighbor::kNeighborDataNice);
    m_zodiacValues[kPersonalityPlayful] = n->GetNeighborPersonData(Neighbor::kNeighborDataPlayful);
    m_zodiacValues[kPersonalityNeat] = n->GetNeighborPersonData(Neighbor::kNeighborDataNeat);
    m_zodiacValues[kPersonalityActive] = n->GetNeighborPersonData(Neighbor::kNeighborDataActive);

    m_zodiacValues[kPersonalityOutgoing] /= Neighbor::kPersonalityPointsPerLevel;
    m_zodiacValues[kPersonalityNice] /= Neighbor::kPersonalityPointsPerLevel;
    m_zodiacValues[kPersonalityPlayful] /= Neighbor::kPersonalityPointsPerLevel;
    m_zodiacValues[kPersonalityNeat] /= Neighbor::kPersonalityPointsPerLevel;
    m_zodiacValues[kPersonalityActive] /= Neighbor::kPersonalityPointsPerLevel;
}

void CSPTarget::onHelpDialogSelection(int) {}
