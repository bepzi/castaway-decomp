#include "target/game/ui/targets/clptarget.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/callback.hpp"

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/plntarget.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/gamedata.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/object.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/core/wcharutil.h"
#include "target/game/appmain.h"
#include "common/base/stdio/ea_printf.h"
#include <stdlib.h>
#include <string.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/graphics/e_graphics.h"

int CLPTarget::CLPLastIndex;
static const char* const tsc5_catalog_sections_ready = "tsc5_catalog_sections_ready";
static const char* const BBS_Hilite = "BBS_Hilite";
static const char* const BBS_Hit = "BBS_Hit";
static const char* const BBS_Cancel = "BBS_Cancel";
static const char* const BBS_exists = "BBS_exists";
static const char* const BBS_config = "BBS_config";
static const char* const BBS_iniSelect = "BBS_iniSelect";
static const char* const BBS_horiz = "BBS_horiz";
static const char* const BBS_noTitle = "BBS_noTitle";
static const char* const BBS_OpenAsChild = "BBS_OpenAsChild";
static const char* const BBS_title = "BBS_title";
static const char* const BBS_item = "BBS_item";
static const char* const BBS_section0 = "BBS_section0";
static const char* const BBS_section1 = "BBS_section1";
static const char* const BBS_section = "BBS_section";
static const char* const BBS_icn_0_00 = "BBS_icn_0_00";
static const char* const BBS_icn_0_01 = "BBS_icn_0_01";
static const char* const BBS_icn_0_02 = "BBS_icn_0_02";
static const char* const BBS_icn_0_03 = "BBS_icn_0_03";
static const char* const BBS_icn_0_04 = "BBS_icn_0_04";
static const char* const BBS_icn_0_05 = "BBS_icn_0_05";
static const char* const BBS_icn_0_06 = "BBS_icn_0_06";
static const char* const BBS_icn_0_07 = "BBS_icn_0_07";
static const char* const BBS_icn_0_08 = "BBS_icn_0_08";
static const char* const BBS_icn_0_09 = "BBS_icn_0_09";
static const char* const BBS_icn_0_10 = "BBS_icn_0_10";
static const char* const BBS_icn_0_11 = "BBS_icn_0_11";
static const char* const BBS_icn_1_00 = "BBS_icn_1_00";
static const char* const BBS_icn_1_01 = "BBS_icn_1_01";
static const char* const BBS_icn_1_02 = "BBS_icn_1_02";
static const char* const BBS_icn_1_03 = "BBS_icn_1_03";
static const char* const BBS_icn_1_04 = "BBS_icn_1_04";
static const char* const BBS_icn_1_05 = "BBS_icn_1_05";
static const char* const BBS_icn_1_06 = "BBS_icn_1_06";
static const char* const BBS_icn_1_07 = "BBS_icn_1_07";
static const char* const BBS_usable_0_00 = "BBS_usable_0_00";
static const char* const BBS_usable_0_01 = "BBS_usable_0_01";
static const char* const BBS_usable_0_02 = "BBS_usable_0_02";
static const char* const BBS_usable_0_03 = "BBS_usable_0_03";
static const char* const BBS_usable_0_04 = "BBS_usable_0_04";
static const char* const BBS_usable_0_05 = "BBS_usable_0_05";
static const char* const BBS_usable_0_06 = "BBS_usable_0_06";
static const char* const BBS_usable_0_07 = "BBS_usable_0_07";
static const char* const BBS_usable_0_08 = "BBS_usable_0_08";
static const char* const BBS_usable_0_09 = "BBS_usable_0_09";
static const char* const BBS_usable_1_00 = "BBS_usable_1_00";
static const char* const BBS_usable_1_01 = "BBS_usable_1_01";
static const char* const BBS_usable_1_02 = "BBS_usable_1_02";
static const char* const BBS_usable_1_03 = "BBS_usable_1_03";
static const char* const BBS_usable_1_04 = "BBS_usable_1_04";
static const char* const BBS_usable_1_05 = "BBS_usable_1_05";
static const char* const BBS_usable_1_06 = "BBS_usable_1_06";
static const char* const BBS_usable_1_07 = "BBS_usable_1_07";

const CLPTarget::PLNIconData CLPTarget::CLPIconDataTable[kNumIcons] = {
    { kShader_hats, "header_hats", BBS_icn_0_00, eCLPLaunch_hats },
    { kShader_undershirts, "header_shirts", BBS_icn_0_01, eCLPLaunch_shirts },
    { kShader_pants_skirts, "header_pants", BBS_icn_0_02, eCLPLaunch_pants },
    { kShader_shoes, "header_shoes", BBS_icn_0_03, eCLPLaunch_shoes },
    { kShader_arm_accessories, "header_arm_acc", BBS_icn_0_04, eCLPLaunch_arm },
    { kShader_waist_accessories, "header_waist_acc", BBS_icn_0_05, eCLPLaunch_waist },
    { kShader_jewerly, "header_jewelry", BBS_icn_0_06, eCLPLaunch_jewelry },
};

CLPTarget::CLPTarget()
    : m_filterId(0)
    , m_pKFTTarget(NULL)
    , m_notifyCompleted(PLNTarget::kNotifyNone)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(kNumIcons, "bbsSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_currentCell = CLPLastIndex;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &CLPTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &CLPTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &CLPTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &CLPTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "CLPTarget";
    UIObjectBaseInit();

    InstallGetVariableCommand("CLP_ItemCount");
    InstallGetVariableCommand("CLP_SelectedCell");

    InstallSetVariableCommand(tsc5_catalog_sections_ready);
    InstallSetVariableCommand(BBS_Hilite);
    InstallSetVariableCommand(BBS_Hit);
    InstallSetVariableCommand(BBS_Cancel);
    InstallSetVariableCommand("BBS_rgKey");
    InstallSetVariableCommand("BBS_rgOffSetX");
    InstallSetVariableCommand("BBS_rgOffSetY");
    InstallSetVariableCommand("BBS_Rollover");

    InstallGetVariableCommand(BBS_exists);
    InstallGetVariableCommand(BBS_iniSelect);
    InstallGetVariableCommand(BBS_config);
    InstallGetVariableCommand(BBS_horiz);
    InstallGetVariableCommand(BBS_noTitle);

    InstallGetLocalizableCommand(BBS_title);
    InstallGetLocalizableCommand(BBS_section0);
    InstallGetLocalizableCommand(BBS_item);

    Install2DObject("BBS_titleIcn", kShader_cat_career_fashion, 0);
    InstallAudio("BBS_SndShow", kSample_ui_sub_open);
    InstallAudio("BBS_SndHide", kSample_ui_close_sub);
    InstallAudio("BBS_SndBrowse", kSample_ui_browse);
    InstallAudio("BBS_SndHit", kSample_ui_select);
    InstallAudio("BBS_SndCancel", kSample_ui_cancel);

    InstallUpdate(UIUpdateTable::eHighPriority);
    m_filterId = pushAptButtonFilterALL("CLPTarget");

    for (int i = 0; i < kNumIcons; i++)
    {
        Install2DObject(CLPIconDataTable[i].interfaceShaderName, CLPIconDataTable[i].shaderId, 0);
    }

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_BuildBuySections);
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "CLPTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#else
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "CLPTarget::CLPTarget");
#endif

    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }
}

CLPTarget::~CLPTarget()
{
    UIObjectBaseClean();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_BuildBuySections);
    popAptButtonFilter(m_filterId);
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "CLPTarget::~CLPTarget");
    }
#else
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "CLPTarget::~CLPTarget");
#endif
}

void CLPTarget::SetVariable(const char* szVar, const char* zValue)
{
    if (varcmp("BBS_Hit", szVar))
    {
        if (m_pKFTTarget)
        {
            return;
        }

        CLPLastIndex = m_currentCell;
        m_notifyCompleted = PLNTarget::kNotifyNone;
        switch (CLPIconDataTable[m_currentCell].launch)
        {
            case eCLPLaunch_hats:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_hats, this);
                break;
            case eCLPLaunch_shirts:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_shirts, this);
                break;
            case eCLPLaunch_pants:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_pants, this);
                break;
            case eCLPLaunch_shoes:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_shoes, this);
                break;
            case eCLPLaunch_arm:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_arm, this);
                break;
            case eCLPLaunch_waist:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_waist, this);
                break;
            case eCLPLaunch_jewelry:
                m_pKFTTarget = new KFTTarget(KFTTarget::eKFTType_jewelry, this);
                break;
            case eCLPLaunch_cardinal:
            default:
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                break;
        }
    }
    else if (varcmp("BBS_Cancel", szVar))
    {
        if (_gd.m_CraftingMode == GameData::kCraftingModeNone || _gd.m_CraftingMode == GameData::kCraftingModePlans)
        {
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_PLANS);
        }
        else
        {
            cXObject::SetOverrideDialogReturnCode(kFalseComplete);
            H2DTarget::ReleasePause(false);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
        }
    }
    else if (!varcmp("tsc5_catalog_sections_ready", szVar))
    {
        if (varcmp("BBS_Hilite", szVar))
        {
            int group = 0;
            int item = 0;
            Sscanf(zValue, "%d_%d", &group, &item);
            m_currentCell = item;
            CLPLastIndex = m_currentCell;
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

char* CLPTarget::GetVariable(const char* szVar)
{
    char* pResultString = (char*)SimsAptMalloc(kReturnStringSize);
    memset(pResultString, 0, kReturnStringSize);

    if (varcmp(BBS_exists, szVar))
    {
        strcpy(pResultString, "loaded");
    }
    else if (varcmp(BBS_config, szVar))
    {
        Sprintf(pResultString, "%d", kNumIcons);
    }
    else if (varcmp(BBS_iniSelect, szVar))
    {
        Sprintf(pResultString, "%d_%02d", 0, m_currentCell);
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (varcmp(BBS_horiz, szVar))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp(BBS_noTitle, szVar))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp(BBS_OpenAsChild, szVar))
    {
        strcpy(pResultString, "0");
    }

    strlen(pResultString);
    return pResultString;
}

unsigned short* CLPTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[4096] = { 0 };
    unsigned short* pResultString;

    if (varcmp("BBS_title", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_clothing_plan"));
    }
    else if (varcmp("BBS_item", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString(CLPIconDataTable[m_currentCell].dbStringName));
    }
    else if (varcmp("BBS_section0", szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_clothing_plan"));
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

void CLPTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif

    if (m_notifyCompleted == PLNTarget::kNotifyNone)
    {
        return;
    }

    SAFE_DELETE(m_pKFTTarget);
    if ((_gd.m_CraftingMode == GameData::kCraftingModePlans ||
         _gd.m_CraftingMode == GameData::kCraftingModeClothingPlans) &&
        m_notifyCompleted == PLNTarget::kNotifyAccepted)
    {
        cXObject::SetOverrideDialogReturnCode(kTrueComplete);
        H2DTarget::ReleasePause(false);
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
    }
    m_notifyCompleted = PLNTarget::kNotifyNone;
}

bool CLPTarget::FlashScreenReady()
{ return !_globals.m_pUIScreenManager->IsScreenManaged(UIScreenID_BuildBuySections); }
