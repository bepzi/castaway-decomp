#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/kfttarget.h"

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/ui/core/uibase.h"

#include "target/game/ui/targets/plntarget.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

int PLNTarget::PLNLastIndex;
KFTTarget::eKFTType PLNTarget::m_object;

const PLNTarget::PLNIconData PLNTarget::PLNIconDataTable[kNumIcons] = {
    { kShader_cat_tools, "header_tool_plan", BBS_icn_0_00, BBS_usable_0_07, ePLNLaunch_toolsPlans,
      KFTTarget::eKFTType_tools },
    { kShader_cat_fireplaces, "header_firepits_stoves", BBS_icn_0_01, BBS_usable_0_05, ePLNLaunch_firepitPlans,
      KFTTarget::eKFTType_firepit_stove },
    { kShader_cat_seating, "header_seating_plan", BBS_icn_0_02, BBS_usable_0_00, ePLNLaunch_seatingPlans,
      KFTTarget::eKFTType_seating },
    { kShader_cat_beds, "header_bed_plan", BBS_icn_0_03, BBS_usable_0_01, ePLNLaunch_bedPlans,
      KFTTarget::eKFTType_beds },
    { kShader_cat_surfaces, "header_surface_plan", BBS_icn_0_04, BBS_usable_0_02, ePLNLaunch_surfacePlans,
      KFTTarget::eKFTType_surface },
    { kShader_cat_clothing, "header_clothing_plan", BBS_icn_0_05, BBS_usable_0_08, ePLNLaunch_clothingPlans,
      KFTTarget::eKFTType_clothingGroup },
    { kShader_cat_lighting, "header_lighting_plan", BBS_icn_0_06, BBS_usable_0_03, ePLNLaunch_lightingPlans,
      KFTTarget::eKFTType_lighting },
    { kShader_cat_plumbing, "header_plumbing_plan", BBS_icn_0_07, BBS_usable_0_04, ePLNLaunch_plumbingPlans,
      KFTTarget::eKFTType_plumbing },
    { kShader_cat_decorative, "header_leisure", BBS_icn_0_08, BBS_usable_0_06, ePLNLaunch_leisurePlans,
      KFTTarget::eKFTType_leisure },
    { kShader_cat_misc, "header_other_plan", BBS_icn_0_09, BBS_usable_0_09, ePLNLaunch_otherPlans,
      KFTTarget::eKFTType_otherPlans },
    { kShader_cat_shelter, "header_shelter", BBS_icn_1_00, BBS_usable_1_00, ePLNLaunch_shelterPlans,
      KFTTarget::eKFTType_hut },
    { kShader_cat_wallpaper_panel, "header_walls", BBS_icn_1_01, BBS_usable_1_01, ePLNLaunch_wallPlans,
      KFTTarget::eKFTType_wall },
    { kShader_cat_doors, "header_doors", BBS_icn_1_02, BBS_usable_1_02, ePLNLaunch_doorPlans,
      KFTTarget::eKFTType_door },
    { kShader_cat_windows, "header_windows", BBS_icn_1_03, BBS_usable_1_03, ePLNLaunch_windowPlans,
      KFTTarget::eKFTType_window },
    { kShader_cat_roof, "header_roofs", BBS_icn_1_04, BBS_usable_1_04, ePLNLaunch_roofPlans, KFTTarget::eKFTType_roof },
};
PLNTarget::PLNTarget()
    : m_filterId(0)
    , m_pKFTTarget(NULL)
    , m_notifyCompleted(0)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(kNumIcons, "bbsSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_currentCell = PLNLastIndex;
    KFTTarget::m_planCrafted = 0;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &PLNTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &PLNTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &PLNTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &PLNTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "PLNTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("PLN_ItemCount");
    InstallGetVariableCommand("PLN_SelectedCell");
    InstallSetVariableCommand(tsc5_catalog_sections_ready);
    InstallSetVariableCommand(BBS_Hilite);
    InstallSetVariableCommand(BBS_Hit);
    InstallSetVariableCommand(BBS_Cancel);
    InstallSetVariableCommand("BBS_rgKey");
    InstallSetVariableCommand("BBS_rgOffSetX");
    InstallSetVariableCommand("BBS_rgOffSetY");
    InstallSetVariableCommand("BBS_Rollover");
    InstallSetVariableCommand("BBS_rgSizeX");
    InstallSetVariableCommand("BBS_rgSizeY");
    InstallGetVariableCommand(BBS_exists);
    InstallGetVariableCommand(BBS_config);
    InstallGetVariableCommand(BBS_iniSelect);
    InstallGetVariableCommand(BBS_horiz);
    InstallGetVariableCommand(BBS_noTitle);
    InstallGetLocalizableCommand(BBS_title);
    InstallGetLocalizableCommand(BBS_section0);
    InstallGetLocalizableCommand(BBS_section1);
    InstallGetLocalizableCommand(BBS_item);
    Install2DObject("BBS_titleIcn", kShader_main_plans, 0);
    InstallAudio("BBS_SndShow", kSample_ui_sub_open);
    InstallAudio("BBS_SndHide", kSample_ui_close_sub);
    InstallAudio("BBS_SndBrowse", kSample_ui_browse);
    InstallAudio("BBS_SndHit", kSample_ui_select);
    InstallAudio("BBS_SndCancel", kSample_ui_cancel);
    InstallAudio("BBS_SndError", kSample_ui_error);
    InstallUpdate(UIUpdateTable::eHighPriority);
    m_filterId = pushAptButtonFilterALL("PLNTarget");
    for (int i = 0; i < kNumIcons; i++)
    {
        Install2DObject(PLNIconDataTable[i].interfaceShaderName, PLNIconDataTable[i].shaderId, 0);
        InstallGetVariableCommand(PLNIconDataTable[i].interfaceUsableName);
    }
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_BuildBuySections);
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PLNTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#elif defined(EA_PLATFORM_PS2)
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PLNTarget::PLNTarget");
#endif
}

PLNTarget::~PLNTarget()
{
    UIObjectBaseClean();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_BuildBuySections);
    popAptButtonFilter(m_filterId);
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(false);
    }
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PLNTarget::~PLNTarget");
    }
}

void PLNTarget::SetVariable(const char* szVar, const char* zValue)
{
    if (varcmp("BBS_Hit", szVar))
    {
        if (!m_pKFTTarget)
        {
            PLNLastIndex = m_currentCell;
            m_notifyCompleted = 0;
            switch (PLNIconDataTable[m_currentCell].launch)
            {
                case ePLNLaunch_shelterPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_hut, this);
                    break;
                case ePLNLaunch_clothingPlans:
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_CLOTHING_PLANS);
                    break;
                case ePLNLaunch_toolsPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_tools, this);
                    break;
                case ePLNLaunch_wallPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_wall, this);
                    break;
                case ePLNLaunch_doorPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_door, this);
                    break;
                case ePLNLaunch_windowPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_window, this);
                    break;
                case ePLNLaunch_roofPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_roof, this);
                    break;
                case ePLNLaunch_seatingPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_seating, this);
                    break;
                case ePLNLaunch_bedPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_beds, this);
                    break;
                case ePLNLaunch_lightingPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_lighting, this);
                    break;
                case ePLNLaunch_surfacePlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_surface, this);
                    break;
                case ePLNLaunch_plumbingPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_plumbing, this);
                    break;
                case ePLNLaunch_leisurePlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_leisure, this);
                    break;
                case ePLNLaunch_firepitPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_firepit_stove, this);
                    break;
                case ePLNLaunch_otherPlans:
                    m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_otherPlans, this);
                    break;
                case ePLNLaunch_cardinal:
                default:
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    break;
            }
#if defined(EA_PLATFORM_PS2)
            if (m_pKFTTarget)
            {
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PLNTarget::SetVariable");
            }
#endif
        }
    }
    else if (varcmp("BBS_Cancel", szVar))
    {
        if (_gd.m_CraftingMode == 1)
        {
            cXObject::SetOverrideDialogReturnCode(kFalseComplete);
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
        }
        else
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
        }
    }
    else if (!varcmp("tsc5_catalog_sections_ready", szVar))
    {
        if (varcmp("BBS_Hilite", szVar))
        {
            int group = 0;
            int item = 0;
            Sscanf(zValue, "%d_%d", &group, &item);
            if (group == 0)
            {
                m_currentCell = item;
            }
            else
            {
                m_currentCell = item + 10;
            }
            PLNLastIndex = m_currentCell;
        }
        else if (varcmp("KFTNotifyComplete", szVar))
        {
            Sscanf(zValue, "%d", &m_notifyCompleted);
            m_notifyCompleted++;
        }
#if defined(EA_PLATFORM_REVOLUTION)
        else if (!strcmp("BBS_rgKey", szVar))
        {
            m_WiiMoteToGridInteractor.AddKey(zValue);
        }
        else if (!strcmp("BBS_rgOffSetX", szVar))
        {
            m_WiiMoteToGridInteractor.SetXOffset(AtoI(zValue));
        }
        else if (!strcmp("BBS_rgOffSetY", szVar))
        {
            m_WiiMoteToGridInteractor.SetYOffset(AtoI(zValue));
        }
        else if (!strcmp("BBS_rgSizeX", szVar))
        {
            m_WiiMoteToGridInteractor.SetSizeX(AtoI(zValue));
        }
        else if (!strcmp("BBS_rgSizeY", szVar))
        {
            m_WiiMoteToGridInteractor.SetSizeY(AtoI(zValue));
        }
#endif
        else if (!strcmp("BBS_Rollover", szVar))
        {
            if (_globals.m_pOptionsRecon->m_bRumble)
            {
                _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
            }
        }
    }
}

char* PLNTarget::GetVariable(const char* szVar)
{
    char* pResultString = (char*)SimsAptMalloc(0x80);
    memset(pResultString, 0, 0x80);
    if (varcmp(BBS_exists, szVar))
    {
        strcpy(pResultString, "loaded");
    }
    else if (varcmp(BBS_config, szVar))
    {
        Sprintf(pResultString, "%d,%d", 10, 5);
    }
    else if (varcmp(BBS_iniSelect, szVar))
    {
        if (m_currentCell < 10)
        {
            Sprintf(pResultString, "%d_%02d", 0, m_currentCell);
        }
        else
        {
            Sprintf(pResultString, "%d_%02d", 1, m_currentCell - 10);
        }
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (!strncmp(szVar, "BBS_usable_", 11))
    {
        int grid = 0;
        int item = 0;
        Sscanf(szVar, "BBS_usable_%d_%d", &grid, &item);
        KFTTarget::eKFTType kftType = PLNIconDataTable[item + grid * 10].kftType;
        bool usable;
        if (kftType == KFTTarget::eKFTType_clothingGroup)
        {
            int i = KFTTarget::eKFTType_first_clothing;
            do
            {
                usable = KFTTarget::HasPlanType((KFTTarget::eKFTType)i, m_object);
                i++;
            } while (!usable && i <= KFTTarget::eKFTType_last_clothing);
        }
        else
        {
            usable = KFTTarget::HasPlanType(kftType, m_object);
        }
        if (usable)
        {
            strcpy(pResultString, "1");
        }
        else
        {
            strcpy(pResultString, "0");
        }
    }
    else if (varcmp(BBS_horiz, szVar))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp(BBS_noTitle, szVar))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp(BBS_OpenAsChild, szVar))
    {
        strcpy(pResultString, "1");
    }
    strlen(pResultString);
    return pResultString;
}

unsigned short* PLNTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[4096] = { 0 };
    unsigned short* pResultString;
    if (varcmp("BBS_title", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_plans_and_ideas"));
    }
    else if (varcmp("BBS_item", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString(PLNIconDataTable[m_currentCell].dbStringName));
    }
    else if (varcmp("BBS_section0", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_plans"));
    }
    else if (varcmp("BBS_section1", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_object_plans"));
    }
    else
    {
        return NULL;
    }
    ewcslen(widestring);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    ewcslen(widestring);
    pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void PLNTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
    if (m_notifyCompleted)
    {
        SAFE_DELETE(m_pKFTTarget);
#if defined(EA_PLATFORM_PS2)
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PLNTarget::Update");
#endif
        if (_gd.m_CraftingMode == 1 && m_notifyCompleted == 1)
        {
            cXObject::SetOverrideDialogReturnCode(kTrueComplete);
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
        }
        m_notifyCompleted = 0;
    }
}

bool PLNTarget::FlashScreenReady()
{ return !_globals.m_pUIScreenManager->IsScreenManaged(UIScreenID_BuildBuySections); }
