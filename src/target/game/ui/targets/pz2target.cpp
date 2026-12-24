#include "target/game/ui/targets/pz2target.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/paziteminfo.h"

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/plntarget.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/esim.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/uiqd.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/gamedata.h"
#include "target/game/eorhouse.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/timeofday.h"
#include <string.h>
#include "common/base/core/e_locstring.h"
#include "target/game/simulator/core/object.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "target/game/cas/casmediator.h"

static size_t sInitialSelectedItem_Root = 0;
static const char* const PAZ_exists = "PAZ_exists";
static const char* const PAZ_GetTabCount = "PAZ_GetTabCount";
static const char* const PAZ_GetTabIndex = "PAZ_GetTabIndex";
static const char* const PAZ_GetBuildBuyStatus = "PAZ_GetBuildBuyStatus";
static const char* const PAZ_GetProgressStatus = "PAZ_GetProgressStatus";
static const char* const PAZ_GetGameStatus = "PAZ_GetGameStatus";
static const char* const PAZ_BuildOnLotMode = "PAZ_BuildOnLotMode";
static const char* const PAZ_iconState = "PAZ_iconState";
static const char* const PAZ_On_Plaza = "PAZ_On_Plaza";
static const char* const PAZ_LaunchFromLiveMode = "PAZ_LaunchFromLiveMode";
static const char* const PAZ_HideOnCancel = "PAZ_HideOnCancel";
static const char* const PAZ_TabsReady = "PAZ_TabsReady";
static const char* const PAZ_SetCurrTab = "PAZ_SetCurrTab";
static const char* const PAZ_TabSelected = "PAZ_TabSelected";
static const char* const PAZ_Cancel = "PAZ_Cancel";
static const char* const PAZ_rgKey = "PAZ_rgKey";
static const char* const PAZ_TabName = "PAZ_TabName";
static const char* const PAZ_sim_name = "PAZ_sim_name";
static const char* const PAZ_money = "PAZ_money";
static const char* const PAZ_pet_points = "PAZ_pet_points";
static const int kNumRootItems = 9;
static const PAZItemInfo sRootItems[kNumRootItems] = {
    { 0, "PAZ_Shad_0", kShader_main_plans, "header_plans", PAZItemInfo::kActionPlans, PAZItemInfo::kActionReturnToHUD },
    { 1, "PAZ_Shad_1", kShader_main_inventory_hi, "header_family_inventory", PAZItemInfo::kActionInventory,
      PAZItemInfo::kActionReturnToHUD },
    { 2, "PAZ_Shad_2", kShader_main_personal_hi, "header_personal_info", PAZItemInfo::kActionPersonalInfo,
      PAZItemInfo::kActionReturnToHUD },
    { 3, "PAZ_Shad_3", kShader_main_neightborhood_hi, "main_neighborhood", PAZItemInfo::kActionNeighborhood,
      PAZItemInfo::kActionReturnToHUD },
    { 4, "PAZ_Shad_4", kShader_main_game_hi, "main_game_options", PAZItemInfo::kActionOptions,
      PAZItemInfo::kActionReturnToHUD },
    { 5, "PAZ_Shad_5", kShader_main_goals, "goals", PAZItemInfo::kActionGoals, PAZItemInfo::kActionReturnToHUD },
    { 6, "PAZ_Shad_6", kShader_main_collectibles, "header_collectibles", PAZItemInfo::kActionCollectibles,
      PAZItemInfo::kActionReturnToHUD },
    { 7, "PAZ_Shad_7", kShader_main_cas, "header_fashion", PAZItemInfo::kActionWardrobe,
      PAZItemInfo::kActionReturnToHUD },
    { 8, "PAZ_Shad_8", kShader_main_savequit_hi, "main_save_quit", PAZItemInfo::kActionSaveQuit,
      PAZItemInfo::kActionReturnToHUD },
};

PAZTarget::PAZTarget(bool launchMode)
    : m_bPAZLoaded(false)
    , m_ControllerFilterID(0)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(12, "pazSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif

    m_launchFromLiveMode = launchMode;
    UI_OBJECT_BASE_INIT(PAZTarget, "PAZTarget");

    UISimulatorSupport::ClearActionMenu();
    PLNTarget::m_object = KFTTarget::eKFTType_none;
    m_pItemInfoArray = sRootItems;
    m_SelectedItem = sInitialSelectedItem_Root;
#if defined(EA_PLATFORM_REVOLUTION)
    InstallUpdate(UIUpdateTable::eHighPriority);
#endif

    InstallAudio("PAZ_SndOpen", kSample_ui_open_sub);
    InstallAudio("PAZ_SndClose", kSample_ui_close_sub);
    InstallAudio("PAZ_SndBrowse", kSample_ui_browse);
    InstallAudio("PAZ_SndError", kSample_ui_out_of_bounds);
    InstallAudio("PAZ_SndSelect", kSample_ui_select);
    InstallAudio("PAZ_SndCancel", kSample_ui_close);

    InstallGetVariableCommand(PAZ_exists);
    InstallGetVariableCommand(PAZ_GetTabCount);
    InstallGetVariableCommand(PAZ_GetTabIndex);
    InstallGetVariableCommand(PAZ_GetBuildBuyStatus);
    InstallGetVariableCommand(PAZ_GetProgressStatus);
    InstallGetVariableCommand(PAZ_iconState);
    InstallGetVariableCommand(PAZ_GetGameStatus);
    InstallGetVariableCommand(PAZ_BuildOnLotMode);
    InstallGetVariableCommand(PAZ_On_Plaza);
    InstallGetVariableCommand(PAZ_LaunchFromLiveMode);
    InstallGetVariableCommand(PAZ_HideOnCancel);

    InstallSetVariableCommand(PAZ_TabsReady);
    InstallSetVariableCommand(PAZ_SetCurrTab);
    InstallSetVariableCommand(PAZ_TabSelected);
    InstallSetVariableCommand(PAZ_Cancel);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand(PAZ_rgKey);
#endif

    InstallGetLocalizableCommand(PAZ_TabName);
    InstallGetLocalizableCommand(PAZ_sim_name);
    InstallGetLocalizableCommand(PAZ_money);
    InstallGetLocalizableCommand(PAZ_pet_points);

    for (int i = 0; i < kNumRootItems; i++)
    {
        Install2DObject(sRootItems[i].mFlashShaderName, sRootItems[i].mShaderId, 0);
    }

    ERShader* pSimShader = NULL;
    if (_globals._pSelectedSim && _globals._pSelectedSim->GetSelector())
    {
        _globals._pSelectedSim->GetSelector()->GetThumbnail(&pSimShader);
        Install2DObject("PAZ_sim", pSimShader, 0);
        pSimShader->DelRef();
    }
    else
    {
        Install2DObject("PAZ_sim", kShader_empty, 0);
    }

    Install2DObject("PAZ_icon", kShader_pausemenu_icon, 0);
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_PZ5);
    m_ControllerFilterID = pushAptButtonFilterALL("PauseMenu");

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PAZTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#else
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PAZTarget::PAZTarget");
#endif

    AptViewer_CallFunction("showBlackPoly", NULL, NULL, 0, NULL);
#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(true);
    }
#endif
    _gd.m_CraftingMode = GameData::kCraftingModeNone;
}

PAZTarget::~PAZTarget()
{
    sInitialSelectedItem_Root = m_SelectedItem;
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_PZ5);
    UIObjectBaseClean();
    popAptButtonFilter(m_ControllerFilterID);
    m_ControllerFilterID = 0;

#if defined(EA_PLATFORM_REVOLUTION)
    if (_gpAptViewer)
    {
        _gpAptViewer->AnalogOnlyNavigation(false);
    }
#endif
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PAZTarget::~PAZTarget");
    }
#else
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PAZTarget::~PAZTarget");
#endif
}

void PAZTarget::SetVariable(const char* szCommand, const char* szValue)
{
    if (varcmp(PAZ_SetCurrTab, szCommand))
    {
        Sscanf(szValue, "%d", &m_SelectedItem);
        m_SelectedItem %= kNumRootItems;
#if defined(EA_PLATFORM_REVOLUTION)
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
#endif
    }
    else if (varcmp(PAZ_TabSelected, szCommand))
    {
        const PAZItemInfo& selectedItem = m_pItemInfoArray[m_SelectedItem];
        switch (selectedItem.mAcceptID)
        {
            case PAZItemInfo::kActionPlans:
                if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_PLANS);
                }
                break;

            case PAZItemInfo::kActionInventory:
                if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_INVENTORY);
                }
                break;

            case PAZItemInfo::kActionPersonalInfo:
                if (UISimulatorSupport::IsDeathImminentOrNoSim())
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_PERSONAL_INFO);
                }
                break;

            case PAZItemInfo::kActionNeighborhood:
                if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    UIDB::UIDBSetInt("INV_LotNumber", _globals._pCurHouse->GetLotNum());
                    int neighborId = 0;
                    if (_globals._pSelectedSim)
                    {
                        neighborId = _globals._pSelectedSim->GetNeighborID();
                    }
                    UIDB::UIDBSetInt("CAS_neighborID", neighborId);
                    _gd.m_SimSwitcherLockout = true;
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_SAVE_QUIT_NGH);
                }
                break;

            case PAZItemInfo::kActionOptions:
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_OPTIONS);
                break;

            case PAZItemInfo::kActionCollectibles:
                if (UISimulatorSupport::IsDeathImminentOrNoSim())
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_COLLECTIBLES);
                }
                break;

            case PAZItemInfo::kActionGoals:
                if (UISimulatorSupport::IsDeathImminentOrNoSim())
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_GOALS);
                }
                break;

            case PAZItemInfo::kActionWardrobe:
                if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                }
                else
                {
                    AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeInGame);
                    UIDB::UIDBSetInt("CAS_lotnumber", _globals._pCurHouse->GetLotNum());
                    UIDB::UIDBSetInt("CAS_CurrentGameTime", GetSimulator()->GetCurrentGameTime());

                    if (_globals._pSelectedSim)
                    {
                        int neighborId = _globals._pSelectedSim->GetNeighborID();
                        UIDB::UIDBSetInt("CAS_neighborID", neighborId);
                        UIDB::UIDBSetInt("PlayerNumber", 1);
                        _gd.SetInitialSimSelection(neighborId);
                        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_WARDROBE);
                    }
                }
                break;

            case PAZItemInfo::kActionSaveQuit:
                AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_SAVE_QUIT);
                break;
            case PAZItemInfo::kActionObjectCatalog:
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_OBJECT_CATALOG);
                break;
            case PAZItemInfo::kActionBuy:
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_BUY);
                break;
        }
    }
    else if (varcmp(PAZ_Cancel, szCommand))
    {
        const PAZItemInfo& selectedItem = m_pItemInfoArray[m_SelectedItem];
        switch (selectedItem.mCancelID)
        {
            case PAZItemInfo::kActionReturnToHUD:
                AptViewer_CallFunction("hideBlackPoly", NULL, NULL, 0, NULL);
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
                break;
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (varcmp(PAZ_rgKey, szCommand))
    {
        m_WiiMoteToGridInteractor.AddKey(szValue);
    }
#endif
    else
    {
        varcmp(PAZ_TabsReady, szCommand);
    }
}

char* PAZTarget::GetVariable(const char* szVar)
{
    char* pResultString = (char*)SimsAptMalloc(kReturnStringSize);
    *pResultString = 0;

    if (varcmp(PAZ_GetTabCount, szVar))
    {
        Sprintf(pResultString, "%d", kNumRootItems);
    }
    else if (varcmp(PAZ_GetTabIndex, szVar))
    {
        Sprintf(pResultString, "%d", m_SelectedItem);
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToGridInteractor.ResetSelectedRowCol();
#endif
    }
    else if (varcmp(PAZ_GetBuildBuyStatus, szVar))
    {
        bool bIsEnabled = true;
        ObjectModule* pObjectModule = GetObjectModule();
        if (pObjectModule && pObjectModule->IsBuyAndBuildDisabled())
        {
            bIsEnabled = false;
        }
        else
        {
            bool bSocial = _globals.IsPlayerInSocialMode(0) || _globals.IsPlayerInSocialMode(1);
            if (bSocial)
            {
                bIsEnabled = false;
            }
        }

        strcpy(pResultString, bIsEnabled ? "1" : "0");
    }
    else if (varcmp(PAZ_GetProgressStatus, szVar))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp(PAZ_GetGameStatus, szVar))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp(PAZ_BuildOnLotMode, szVar))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp(PAZ_HideOnCancel, szVar))
    {
        strcpy(pResultString, "1");
    }
    else if (varcmp(PAZ_On_Plaza, szVar))
    {
        strcpy(pResultString, "0");
    }
    else if (varcmp(PAZ_LaunchFromLiveMode, szVar))
    {
        strcpy(pResultString, m_launchFromLiveMode ? "1" : "0");
    }
    else if (varcmp(PAZ_exists, szVar))
    {
        m_bPAZLoaded = true;
        strcpy(pResultString, "loaded");
    }
    else if (varcmp(PAZ_iconState, szVar))
    {
        strcpy(pResultString, "");
        int numItems = kNumRootItems;
        for (int i = 0; i < numItems; i++)
        {
            bool bAllow = true;
            switch (sRootItems[i].mAcceptID)
            {
                case PAZItemInfo::kActionGoals:
                    bAllow = false;
                    for (int i = 0; i < GoalUnlock::kNumBooks; i++)
                    {
                        if (UISimulatorSupport::IsBookUnlocked(i))
                        {
                            bAllow = true;
                            break;
                        }
                    }
                    break;

                case PAZItemInfo::kActionWardrobe:
                    if (_globals._pSelectedSim)
                    {
                        if (_globals._pSelectedSim->GetPersonData(cXPerson::kPersonDataOutfit) !=
                            SAnimator::kOutfitNormal)
                        {
                            bAllow = false;
                        }
                        else if (_globals._pSelectedSim->GetESimPerson() &&
                                 _globals._pSelectedSim->GetESimPerson()->GetIsChangingOutfit())
                        {
                            bAllow = false;
                        }
                        else if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
                        {
                            bAllow = false;
                        }
                    }
                    else
                    {
                        bAllow = false;
                    }
                    break;

                case PAZItemInfo::kActionPlans:
                case PAZItemInfo::kActionInventory:
                case PAZItemInfo::kActionNeighborhood:
                    if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
                    {
                        bAllow = false;
                    }
                    break;
                case PAZItemInfo::kActionPersonalInfo:
                case PAZItemInfo::kActionCollectibles:
                    if (UISimulatorSupport::IsDeathImminentOrNoSim())
                    {
                        bAllow = false;
                    }
                    break;
                case PAZItemInfo::kActionOptions:
                case PAZItemInfo::kActionSaveQuit:
                    break;
            }

            strcat(pResultString, bAllow ? "1" : "0");
            if (i < numItems - 1)
            {
                strcat(pResultString, ",");
            }
        }
    }

    E_ASSERT(strlen(pResultString) < kReturnStringSize);
    return pResultString;
}

unsigned short* PAZTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[kLocalizableStringSize] = { 0 };

    if (varcmp(PAZ_TabName, szVar))
    {
        const PAZItemInfo& selectedItem = m_pItemInfoArray[m_SelectedItem];
        if (selectedItem.mTabNameID)
        {
            ewcscpy(widestring, _globals.GetPDAString(selectedItem.mTabNameID));
        }
    }
    else if (varcmp(PAZ_sim_name, szVar))
    {
        if (_globals._pSelectedSim && _globals._pSelectedSim->GetSelector())
        {
            BString2 first(_globals._pSelectedSim->GetSelector()->GetUserName());
            BString2 last(_globals._pSelectedSim->GetSelector()->GetUserLastName());
            first += (const unsigned short*)L" ";
            first += last;
            ewcscpy(widestring, first.c_str());
        }
    }
    else if (varcmp(PAZ_money, szVar))
    {
        makeMoneyString(GetSimulatorFunds(), widestring, false);
    }
    else if (varcmp(PAZ_pet_points, szVar))
    {
        makeMoneyString(GetSimPetPoints(), widestring, false);
    }

    E_ASSERT(ewcslen(widestring) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    E_ASSERT(ewcslen(widestring) < kLocalizableStringSize);

    unsigned short* pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    if (pResultString == NULL)
    {
        return NULL;
    }

    ewcscpy(pResultString, widestring);
    return pResultString;
}

#if defined(EA_PLATFORM_REVOLUTION)
void PAZTarget::Update()
{
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
}
#endif

bool PAZTarget::FlashScreenReady()
{
    if (_globals.m_pUIScreenManager->IsScreenManaged(UIScreenID_PZ5))
    {
        return false;
    }
    return true;
}
