#include "target/game/ui/targets/hudtarget.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/motivecurve.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/ctilept.h"
#include "common/engine/manager/e_fontman.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/aptviewer.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/camera.h"
#include "target/game/eorhouse.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/e_locstring.h"

#include "target/game/simulator/core/object_enums.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/cas/casmediator.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/person.h"
#include "target/game/statemachine/statemachineflow.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/core/objectsim.h"
#include "target/game/simulator/core/xprimitives.h"

bool StartFire()
{
    ObjSelector* const pFireSel = GetObjectFolder()->GetSelectorByGUID(kGUID_efx_fire);
    if (!pFireSel)
    {
        return false;
    }

    int xsize = GetFixedWorld()->GetXSize();
    int ysize = GetFixedWorld()->GetYSize();
    int attemptcount = 99;
    do
    {
        int x = rand() % xsize;
        int y = rand() % ysize;
        signed short objid = GetObjectModule()->GetTileObjectID(CTilePt(x, y, 1));
        cXObject* pObj = GetObjectModule()->GetObjectFromID(objid);
        if (pObj && pObj->CanBurn())
        {
            StartFireAtObjectLoc(pObj, pFireSel);
            return true;
        }
    } while (attemptcount-- != 0);

    return false;
}

void CUCS2ToUTF8(const unsigned short* pSrc, int nLen, char* pDst) { UCS2ToUTF8((unsigned short*)pSrc, nLen, pDst); }

static const int kNumTutorialLockStages = 8;

unsigned int GetTutorialLocks(int stage)
{
    static const unsigned int tutorialLockTable[kNumTutorialLockStages] = {
        kTutorialLockHUD | kTutorialLockUnknown3 | kTutorialLockUnknown4,
        kTutorialLockHUD | kTutorialLockUnknown3 | kTutorialLockUnknown4,
        kTutorialLockUnknown3 | kTutorialLockUnknown4,
        kTutorialLockUnknown4,
        kTutorialLockUnknown4,
        kTutorialLockUnknown4,
        kTutorialLockUnknown4,
        kTutorialLockUnknown4,
    };

    unsigned int tutorialLocks = 0;
    if (stage + 1 < kNumTutorialLockStages)
    {
        tutorialLocks = tutorialLockTable[stage + 1];
    }
    return tutorialLocks;
}

HUDTarget::HUDTarget() : m_pHudMotiveCurveArray(NULL)
{
    UI_OBJECT_BASE_INIT(HUDTarget, "HUDTarget");

    m_clockFrames = 1;
    m_hudMode = 0;
    m_hudJobLevel = 0;
    m_nModelessDialogCount = 0;
    m_nDialogTimer = 0.0f;
    m_pModelessDialogs = NULL;
    m_pModelessDialogTail = NULL;
    m_dialogState = eDialogState_None;
    m_bInstalledIcon = false;

    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallHUDIcons();
    m_hudCtrlFilterIDs = 0;
    AttachControllers();

    if (_fontman.IsValid(_globals.GetGameFontID()))
    {
        m_pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    }

    m_bHUDInitialized = false;
    m_nHUDState = kHudStateHidden;
    m_nPlayerHUDState = kHudStateHidden;
    m_nPlayerTutorial = 0;
    UpdateClock();
    m_transitionRequested = kHudTransitionNone;
    m_jobActivePlayerNum = 0;

    m_pH2DTarget = new H2DTarget();
    _gd.m_pH2DTarget = m_pH2DTarget;
    m_bHUDInitialized = true;
    m_transitionRequested = kHudTransitionNone;
    UpdateActivePlayer(true);
}

HUDTarget::~HUDTarget()
{
    ReleaseControllers();
    if (m_pHudMotiveCurveArray)
    {
        SAFE_DELETE(m_pHudMotiveCurveArray);
    }
    SAFE_DELETE(m_pH2DTarget);
    _gd.m_pH2DTarget = NULL;
    UIObjectBaseClean();
}

void HUDTarget::AttachControllers()
{
    EController* pController0 = _pCtrlMan->GetPlayerController();
    m_hudCtrlFilterIDs =
        pController0->AddFilter(0, "HUDTarget::AttachControllers", EController::kDefaultFilterPriority);
    pController0->AddCmdToFilter(m_hudCtrlFilterIDs, ECTRL_CMD_SLOW_TIME);
    pController0->AddCmdToFilter(m_hudCtrlFilterIDs, ECTRL_CMD_SPEED_TIME);
}

void HUDTarget::ReleaseControllers()
{
    if (m_hudCtrlFilterIDs != 0)
    {
        EController* pController0 = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        pController0->RemoveFilter(m_hudCtrlFilterIDs);
        m_hudCtrlFilterIDs = 0;
    }
}

void HUDTarget::SetVariable(const char* szCommand, const char* szParams) { SetPlayerVariable(szCommand, szParams); }

void HUDTarget::SetPlayerVariable(const char* szCommand, const char* szParams)
{
    if (strcmp("HUD_pause", szCommand) == 0)
    {
        H2DTarget::IncPause(false);
    }
    else if (strcmp("HUD_state", szCommand) == 0)
    {
        switch (m_nHUDState = AtoI(szParams))
        {
            case kHudStateHidden:
                OnHUDHide();
                break;
            case kHudStateHiding:
                OnHUDHideStart();
                break;
            case kHudStateShown:
                OnHUDShow();
                break;
            case kHudStateUnknown3:
                break;
        }
    }
    else if (strcmp("HUD_playerState", szCommand) == 0)
    {
        unsigned int newState = AtoI(szParams);
        switch (newState)
        {
            case kHudStateHidden:
                OnPlayerHUDHide();
                break;
            case kHudStateHiding:
                OnPlayerHUDHideStart();
                break;
            case kHudStateShown:
                OnPlayerHUDShow();
                break;
            case kHudStateUnknown3:
                m_nPlayerHUDState = kHudStateUnknown3;
                break;
        }
    }
    else if (strcmp("HUD_hideImmediate", szCommand) == 0)
    {
        OnHUDHideStart();
        OnPlayerHUDHideStart();
        OnPlayerHUDHide();
        OnHUDHide();
        m_nHUDState = kHudStateHidden;
        m_nPlayerHUDState = kHudStateHidden;
    }
    else if (strcmp("HUD_preload_flash", szCommand) == 0) {}
    else if (strcmp("HUD_gotoXAMFailed", szCommand) == 0)
    {
        m_transitionRequested = kHudTransitionNone;
    }
}

char* HUDTarget::GetVariable(const char* szVar) { return GetPlayerVariable(szVar); }

char* HUDTarget::GetPlayerVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    *retStr = 0;

    if (strncmp("HUD_tutorial", szVar, 12) == 0)
    {
        Sprintf(retStr, "%d", m_nPlayerTutorial);
    }
    else if (strncmp("HUD_modeless_has_continue", szVar, 25) == 0)
    {
        if (m_pModelessDialogs && m_pModelessDialogs->m_bDialogHasContinue)
        {
            strcpy(retStr, "1");
        }
        else
        {
            strcpy(retStr, "0");
        }
    }
    else if (strncmp("HUD_quit_requested", szVar, 18) == 0)
    {
        if (m_transitionRequested == kHudTransitionMainMenu)
        {
            strcpy(retStr, "1");
        }
        else
        {
            strcpy(retStr, "0");
        }
    }
    else if (strcmp("HUD_hidden", szVar) == 0)
    {
        if (ShouldHUDBeVisible())
        {
            strcpy(retStr, "0");
        }
        else
        {
            strcpy(retStr, "1");
        }
    }
    else if (strncmp("HUD_exists", szVar, 10) == 0)
    {
        if (!_globals.m_bGotoTransportMode && !_globals.m_bGotoNeighborhoodMode && !_globals.m_bGotoStartMode &&
            m_transitionRequested <= kHudTransitionMainMenu)
        {
            strcpy(retStr, "loaded");
        }
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* HUDTarget::GetLocalizable(const char* szVar) { return GetPlayerLocalizable(szVar); }

unsigned short* HUDTarget::GetPlayerLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    *wideStr = 0;

    if (strcmp("HUD_modeless_dialog_title", szVar) == 0)
    {
        if (m_pModelessDialogs && !m_pModelessDialogs->m_DialogTitle.empty())
        {
            ewcscpy(wideStr, m_pModelessDialogs->m_DialogTitle.c_str());
        }
    }
    else if (strcmp("HUD_modeless_dialog_text", szVar) == 0)
    {
        if (m_pModelessDialogs && !m_pModelessDialogs->m_DialogText.empty())
        {
            ewcscpy(wideStr, m_pModelessDialogs->m_DialogText.c_str());
        }
    }
    else if (strcmp("HUD_modeless_continue_text", szVar) == 0)
    {
        if (m_pModelessDialogs && !m_pModelessDialogs->m_DialogContinueText.empty())
        {
            ewcscpy(wideStr, m_pModelessDialogs->m_DialogContinueText.c_str());
        }
    }
    else if (strcmp("HUD_lot_name", szVar) == 0)
    {
        const char* houseName = NULL;
        if (_globals.IsTransitionLoad())
        {
            houseName = GetHouseNameText(_globals.m_StoryModeMoveIntoHouseNum);
        }
        else if (_globals._pCurHouse)
        {
            houseName = _globals._pCurHouse->GetHouseName();
        }

        if (houseName)
        {
            const unsigned short* name = _globals.HouseNameText(houseName);
            if (name)
            {
                ewcscpy(wideStr, name);
            }
        }
    }

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void HUDTarget::ShowHUD()
{
    if (GetTutorialLocks(m_nPlayerTutorial) & kTutorialLockHUD || !m_bHUDInitialized)
        return;
    UpdateClock();
    if (m_nHUDState == kHudStateHidden)
    {
        _gpAptViewer->NewCallFunction("showHud", NULL, NULL, 0);
    }
}

void HUDTarget::HideHUD() const
{
    if (GetTutorialLocks(m_nPlayerTutorial) & kTutorialLockHUD || !m_bHUDInitialized)
        return;
    if (m_nHUDState == kHudStateShown)
    {
        _gpAptViewer->NewCallFunction("hideHud", NULL, NULL, 0);
    }
}

void HUDTarget::OnPlayerHUDShow()
{
    m_nPlayerHUDState = kHudStateShown;
    UpdateActivePlayer(true);
}

void HUDTarget::OnPlayerHUDHide()
{
    m_nPlayerHUDState = kHudStateHidden;
    InstallHUDIcons();
}

void HUDTarget::OnPlayerHUDHideStart()
{
    if (m_pH2DTarget->m_pActionMenu)
    {
        m_pH2DTarget->m_pActionMenu->CloseMenu(false);
    }
    if (!ShouldHUDBeVisible())
    {
        UpdateActivePlayer(false);
    }
    m_nPlayerHUDState = kHudStateHiding;
}

void HUDTarget::OnHUDShow() const {}

void HUDTarget::OnHUDHideStart() const {}

void HUDTarget::OnHUDHide() {}

static char* s_strMeterIcons[5] = { "mc_mi0", "mc_mi1", "mc_mi2", "mc_mi3", "mc_mi4" };

void HUDTarget::InstallHUDIcons()
{
    Install2DObject(s_strMeterIcons[0], kShader_g_bladder_icon, 0);
    Install2DObject(s_strMeterIcons[1], kShader_g_hygene_icon, 0);
    Install2DObject(s_strMeterIcons[2], kShader_g_hunger_icon, 0);
    Install2DObject(s_strMeterIcons[3], kShader_g_fun_icon, 0);
    Install2DObject(s_strMeterIcons[4], kShader_g_energy_icon, 0);
}

bool HUDTarget::ShouldHUDBeVisible() const
{
    if (!GetSimulator() || !_gd.m_bInGamePlay || !_gd.m_bInLevel ||
        (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl() &&
         _globals.m_pCameraDirector->GetLetterBox()) ||
        (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsForceDisableHud()) ||
        _globals.m_bGotoTransportMode || _globals.m_bGotoStartMode || !m_bHUDInitialized ||
        m_transitionRequested != kHudTransitionNone)
    {
        return false;
    }
    return true;
}

void HUDTarget::UpdateTutorialLocks()
{
    static int tutorialStage = 10;
    bool unlocked = (tutorialStage != m_nPlayerTutorial);
    m_nPlayerTutorial = tutorialStage;
    if (!unlocked)
    {
        return;
    }

    switch (tutorialStage)
    {
        case 1:
            ShowHUD();
            break;
    }
}

ERFont* HUDTarget::m_pFont = NULL;

void HUDTarget::Update()
{
    UpdateTutorialLocks();
    if (--m_clockFrames == 0)
    {
        m_clockFrames = 30;
        UpdateClock();
    }
}

void HUDTarget::UpdateClock() const
{
    cSimulator* simulator = GetSimulator();
    if (!simulator)
    {
        return;
    }

    UIDB::UIDBSetInt("mins", simulator->GetGlobal(cSimulator::kSimGlobalMinute));
    UIDB::UIDBSetInt("secs", simulator->GetGlobal(cSimulator::kSimGlobalSecond));

    unsigned int hour = simulator->GetGlobal(cSimulator::kSimGlobalHour);
    UIDB::UIDBSetInt("hours24", hour);
    if (hour >= 12)
    {
        UIDB::UIDBSetString("meridian", (const unsigned short*)L"pm");
    }
    else
    {
        UIDB::UIDBSetString("meridian", (const unsigned short*)L"am");
    }

    if (hour > 12)
        hour -= 12;
    if (hour == 0)
        hour = 12;
    UIDB::UIDBSetInt("hours", hour);
}

void HUDTarget::UpdateActivePlayer(bool b) const
{
    if (_globals._pSelectedSim)
        _globals._pSelectedSim->AttachToHUD(b);
}

void HUDTarget::AddMenu(cXObject* pObj, const BString2& strName, unsigned int shaderID, ERShader* pShader)
{
    if (m_pH2DTarget->m_pActionMenu)
    {
        E_ASSERT(IsMenuAvailable());
        m_pH2DTarget->m_pActionMenu->AddMenu(pObj, strName, shaderID, pShader);
    }
}

void HUDTarget::AddMenuItem(cXObject* pObj,
                            Interaction* pAction,
                            const BString2& strName,
                            unsigned int shaderID,
                            ERShader* pShader,
                            int,
                            bool bDisabled) const
{
    if (m_pH2DTarget->m_pActionMenu)
    {
        E_ASSERT(IsMenuAvailable());
        m_pH2DTarget->m_pActionMenu->AddMenuItem(pObj, pAction, strName, shaderID, pShader, bDisabled);
    }
}

void HUDTarget::NotifyMenuRemoveObj(cXObject* obj)
{
    if (m_pH2DTarget->m_pActionMenu && m_pH2DTarget->m_pActionMenu->IsObjectInMenu(obj))
    {
        m_pH2DTarget->m_pActionMenu->CloseMenu(false);
    }
}

void HUDTarget::NotifyLotEndOccured()
{
    if (m_pH2DTarget)
        m_pH2DTarget->NotifyLotEndOccured();
}

void HUDTarget::NotifyLotStartOccured()
{
    if (m_pH2DTarget)
        m_pH2DTarget->NotifyLotStartOccured();
}

void HUDTarget::CompleteMenu()
{
    if (m_pH2DTarget->m_pActionMenu)
    {
        E_ASSERT(IsMenuAvailable());
        m_pH2DTarget->m_pActionMenu->CompleteMenu();
    }
}

bool HUDTarget::ShowMenu(bool dcObjectChange)
{
    bool rc = false;
    if (m_pH2DTarget->m_pActionMenu)
    {
        E_ASSERT(IsMenuAvailable());
        rc = m_pH2DTarget->m_pActionMenu->ShowMenu(dcObjectChange);
    }
    return rc;
}

inline bool HUDTarget::IsMenuAvailable() const
{
    bool rc = false;
    if (m_pH2DTarget->m_pActionMenu)
    {
        rc = false;
        if (!(GetTutorialLocks(m_nPlayerTutorial) & kTutorialLockActionMenu) &&
            m_pH2DTarget->m_pActionMenu->IsMenuAvailable() && ShouldHUDBeVisible())
        {
            rc = true;
        }
    }
    return rc;
}

void HUDTarget::CloseMenu(bool b)
{
    if (m_pH2DTarget->m_pActionMenu)
        m_pH2DTarget->m_pActionMenu->CloseMenu(b);
}

bool HUDTarget::RequestHUD(short hudMode, short jobLevel, short playerNum)
{
    char strPlayerNum[8];
    char strHudMode[8];
    if (m_hudMode == hudMode && m_hudJobLevel == jobLevel)
        return true;

    if (hudMode != 0)
        m_jobActivePlayerNum = playerNum;
    else
        m_jobActivePlayerNum = 0;
    m_hudMode = hudMode;
    m_hudJobLevel = m_hudMode ? jobLevel : 0;

    Sprintf(strPlayerNum, "%d", m_jobActivePlayerNum);
    Sprintf(strHudMode, "%d", m_hudMode);
    _gpAptViewer->NewCallFunction("setHUDMode", NULL, NULL, 2, strPlayerNum, strHudMode);
    return true;
}

bool HUDTarget::AddHUDControl(short a, short b, short& c) const
{
    c = a;
    GetJobHUDControlName(a);
    return true;
}

bool HUDTarget::RemoveHUDControl(short a, short b) const
{
    GetJobHUDControlName(b);
    return true;
}

bool HUDTarget::ManageHUD(short a, short b, short c)
{
    switch (b)
    {
        case HUDManageParam::kShowHUD:
            ShowHUD();
            break;
        case HUDManageParam::kHideHUD:
            HideHUD();
            break;
        case HUDManageParam::kResetHUDMode:
            RequestHUD(0, 0, a);
            break;
    }
    return true;
}

bool HUDTarget::ApplyMotiveCurveArray(unsigned int namespaceID, short curveTable)
{
    if (m_hudJobLevel == 0)
    {
        return false;
    }

    if (m_pHudMotiveCurveArray != NULL)
    {
        SAFE_DELETE(m_pHudMotiveCurveArray);
    }

    m_pHudMotiveCurveArray = new MotiveCurveTable(m_hudJobLevel + 2, 8);
    m_pHudMotiveCurveArray->LoadFromFile(namespaceID, curveTable);
    E_ASSERT(m_pHudMotiveCurveArray->size() == m_hudJobLevel + 2);
    return true;
}

void HUDTarget::GotoCAS(int neighborId, int playerNum)
{
    char strPlayerNum[8];
    char strLotNumber[8];
    char strNeighborId[8];
    if (m_transitionRequested != kHudTransitionNone)
        return;

    m_transitionRequested = kHudTransitionCreateASim;
    int lotNumber = _globals._pCurHouse->GetLotNum();
    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeInGame);
    UIDB::UIDBSetInt("CAS_lotnumber", lotNumber);
    UIDB::UIDBSetInt("CAS_neighborID", neighborId);
    UIDB::UIDBSetInt("PlayerNumber", playerNum);

    Sprintf(strPlayerNum, "%d", playerNum);
    Sprintf(strLotNumber, "%d", lotNumber);
    Sprintf(strNeighborId, "%d", neighborId);
    _gpAptViewer->NewCallFunction("gotoCAS", NULL, NULL, 3, strPlayerNum, strLotNumber, strNeighborId);
}

void HUDTarget::GotoMainMenu()
{
    m_transitionRequested = kHudTransitionMainMenu;
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
}

void HUDTarget::RequestTransition(unsigned int transition, int playerNum)
{
    m_transitionRequested = transition;
    m_jobActivePlayerNum = playerNum;
}

int HUDTarget::GetMotiveCurveTableSize() const { return m_hudJobLevel + 2; }
