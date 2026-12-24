#include "target/game/ui/targets/m2mtarget.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/targets/mm5target.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/aptviewer.h"
#include "target/game/simsmemcardwrap.h"
#include "target/game/cas/casutils.h"
#include "target/game/cas/scenes/casscenedefault.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "savegametarget.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/platformtextids.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/aptauxpceorgl.h"
#include <string.h>
#include "common/base/core/e_platformfilesystem.h"
#include "common/base/core/wcharutil.h"
#include "loadgametarget.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/core/e_engine.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/statemachine/trcstate.h"
#include "common/engine/ngc/e_ngcengine.h"
#endif

char* M2M_buttonN_Table[M2MTarget::MAX_SS_ITEMS] = { "M2M_button0", "M2M_button1", "M2M_button2", "M2M_button3",
                                                     "M2M_button4", "M2M_button5", "M2M_button6", "M2M_button7" };
char szItemTextID[15] = "M2M_item_textN";

#if defined(EA_PLATFORM_REVOLUTION)
static const int kSaveFlags = SaveGameTarget::kSaveFlagOfferManageMemCard;
#else
static const int kSaveFlags = 0;
#endif

static inline bool IsHDDAvailable()
{
#if defined(EA_PLATFORM_PS2)
    return _eorFileSys.HDDInitialized() && _eorFileSys.HDDSaveInitialized();
#else
    return false;
#endif
}

M2MTarget::M2MTarget()
    : m_saveLoadTarget(NULL)
    , m_mode(kModeStart)
    , m_M2MLoaded(false)
    , m_optionHeight(0)
    , m_boxHeight(-1)
    , m_widgetState(WIDGETSTATE_INVISIBLE)
    , m_widgetStatePrev(WIDGETSTATE_INVISIBLE)
    , m_bMemCard1Available(false)
    , m_bMemCard2Available(false)
    , m_bSelectionMade(false)
    , m_numberOfItems(0)
    , m_selection(0)
    , m_destState(StateMachineFlow::GAMESTATE_NONE)
{
    UI_OBJECT_BASE_INIT(M2MTarget, "M2MTarget");
    UI_DIALOG_INIT(M2MTarget, "M2MTarget");

    timeoutEnabled = 0;
    positioning = 3;
    smallDialogFlag = 0;

    InstallGetVariableCommand("M2M_exists");
    InstallGetVariableCommand("M2M_swf_Type");
    InstallGetVariableCommand("M2M_swf_boxWidth");
    InstallGetVariableCommand("M2M_swf_boxHeight1");
    InstallGetVariableCommand("M2M_swf_boxHeight2");
    InstallGetVariableCommand("M2M_swf_boxHeight3");
    InstallGetVariableCommand("M2M_body_text");

    InstallSetVariableCommand("M2M_loaded");
    InstallSetVariableCommand("M2M_DPAD_UP");
    InstallSetVariableCommand("M2M_DPAD_DOWN");
    InstallSetVariableCommand("M2M_X_BUTTON");
    InstallSetVariableCommand("M2M_SELECT_BUTTON");
    InstallSetVariableCommand("M2M_CANCEL_BUTTON");

    InstallGetLocalizableCommand("M2M_body_text");
    InstallGetLocalizableCommand("M2M_item_text0");
    InstallGetLocalizableCommand("M2M_item_text1");
    InstallGetLocalizableCommand("M2M_item_text2");
    InstallGetLocalizableCommand("M2M_item_text3");
    InstallGetLocalizableCommand("M2M_item_text4");
    InstallGetLocalizableCommand("M2M_item_text5");
    InstallGetLocalizableCommand("M2M_item_text6");
    InstallGetLocalizableCommand("M2M_item_text7");

    Install2DObject("M2M_icon", kShader_empty, 0);

    for (int i = 0; i < MAX_SS_ITEMS; i++)
    {
        m_selectionMemory[i] = false;
    }

    InstallAudio("M2M_NAVIGATE_SOUND", kSample_ui_browse);
    InstallAudio("M2M_SELECT_SOUND", kSample_ui_select);
    InstallAudio("M2M_BADSELECT_SOUND", kSample_ui_back);

    m_port.Reset();

    int source = UIDB::UIDBGetInt("MEM_source");
    m_bInCreateASim = false;
    m_bInNeightborhood = false;
    if (source == kMemSourceCreateASim)
    {
        m_bInCreateASim = true;
    }
    if (source == kMemSourceNeighborhoodSaveAndQuit || source == kMemSourceNeighborhoodSave)
    {
        m_bInNeightborhood = true;
    }

    PushButtonFilters();
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "M2MTarget::M2MTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);

    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (!pUISM->IsScreenManaged(UIScreenID_M2M))
    {
        pUISM->LoadUIScreen(UIScreenID_M2M);
    }

    switch (source)
    {
        case kMemSourceMainMenu:
            m_mode = kModeStart;
            m_bSelectionMade = true;
            break;
        case kMemSourcePauseSave:
        case kMemSourceNeighborhoodSaveAndQuit:
        case kMemSourcePauseSaveAndQuit:
        case kMemSourceNeighborhoodSave:
            m_mode = kModeSave;
#if defined(EA_PLATFORM_REVOLUTION)
            m_port.device = DEVICE_HDD;
            m_port.savenum = SAVENUM_EXCLUSIVE;
            m_widgetState = WIDGETSTATE_INVISIBLE;
            SetCurrState(M2MTarget::WIDGETSTATE_INVISIBLE);
#else
            m_widgetState = WIDGETSTATE_INITIALIZING;
#endif
            break;
        case kMemSourceCreateASim:
            m_mode = kModeSaveBeforeQuit;
            SpawnSaveBeforeQuitCASDialog();
            break;

        case kMemSourcePauseQuit:
        {
            bool bOk = (_globals.IsPlayerInSocialMode(0) || _globals.IsPlayerInSocialMode(1)) ||
                       (GetSimulator() && GetSimulator()->GetGlobal(cSimulator::kSimGlobalUnknown24));
            if (_globals.IsSaveGameEnabled() && !bOk)
            {
                m_mode = kModeSaveBeforeQuit;
                SpawnSaveBeforeQuitGameDialog();
            }
            else
            {
                m_mode = kModeNoSaveBeforeQuit;
                SpawnNoSaveBeforeQuitDialog();
            }
            break;
        }
    }

    m_entryMode = m_mode;
    UIDB::UIDBSetInt("MEM_result", kMemResultCancelled);

    m_body.assign((const unsigned short*)L"");
    for (int j = 0; j < MAX_SS_ITEMS; j++)
    {
        m_item_text[j] = m_body;
    }
}

M2MTarget::~M2MTarget()
{
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "M2MTarget::~M2MTarget");
    if (m_widgetState != WIDGETSTATE_UNLOADED)
    {
        UnloadDialog();
    }

    UIObjectBaseClean();
    SAFE_DELETE(m_saveLoadTarget);
}

char* M2MTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    if (strcmp("M2M_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp("M2M_swf_boxWidth", szVar))
    {
        Sprintf(retStr, "%i", 432);
    }
    else if (UIObjectBase::varcmp("M2M_swf_Type", szVar))
    {
        Sprintf(retStr, "%i", 2);
    }
    else if (UIObjectBase::varcmp("M2M_swf_boxHeight1", szVar))
    {
        if (m_boxHeight < 0)
        {
            Sprintf(retStr, "%i", -1);
        }
        else
        {
            Sprintf(retStr, "%i", (int)(32.0f + (float)m_boxHeight));
        }
    }
    else if (UIObjectBase::varcmp("M2M_swf_boxHeight2", szVar))
    {
        Sprintf(retStr, "%i", 0);
    }
    else if (UIObjectBase::varcmp("M2M_swf_boxHeight3", szVar))
    {
        Sprintf(retStr, "%i", m_optionHeight);
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* M2MTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    if (m_widgetState == WIDGETSTATE_INVISIBLE)
    {
        ewcscpy(wideStr, (const unsigned short*)L"");
    }
    else if (strcmp("M2M_body_text", szVar) == 0)
    {
        switch (m_mode)
        {
            case kModeSave:
                if (m_port.device == DEVICE_PENDING)
                {
                    m_body = _globals.GetMemCardString(MEMCARD_TEXT_ID("savegame_cardselect"));
                }
                else if (m_port.savenum == SAVENUM_PENDING)
                {
                    m_body = _globals.GetMemCardString(MEMCARD_TEXT_ID("savegame_gameselect"));
                }
                break;
            case kModeLoad:
                if (m_port.device == DEVICE_PENDING)
                {
                    m_body = _globals.GetMemCardString(MEMCARD_TEXT_ID("loadgame_cardselect"));
                }
                else if (m_port.savenum == SAVENUM_PENDING)
                {
                    m_body = _globals.GetMemCardString(MEMCARD_TEXT_ID("loadgame_gameselect"));
                }
                break;
        }

        ewcscpy(wideStr, m_body.c_str());
    }
    else if (strncmp("M2M_item_text", szVar, 13) == 0)
    {
        unsigned int nItem = szVar[13] - '0';
        if (m_port.device == DEVICE_PENDING)
        {
            GetItemTextDeviceSelect(nItem, wideStr);
        }
        else if (m_port.savenum == SAVENUM_PENDING)
        {
            GetItemTextSaveGameSelect(nItem, wideStr);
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

void M2MTarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp("M2M_loaded", szCommand) == 0)
    {
        m_M2MLoaded = true;
    }
    else if (strcmp("M2M_X_BUTTON", szCommand) == 0)
    {
        bool bItemEnabled = IsItemEnabled(m_selection);
        if (bItemEnabled && m_widgetState == WIDGETSTATE_VISIBLE)
        {
            OnSlotSelectItemSelected(m_selection, m_port);
            UIDB::UIDBSetInt("SelectedSaveGame", m_port.device);
            HideWidget();
        }
    }
    else if (strcmp("M2M_DPAD_UP", szCommand) == 0)
    {
        if (m_widgetState != WIDGETSTATE_VISIBLE)
        {
            return;
        }
        UpdateSelection(-1);
    }
    else if (strcmp("M2M_DPAD_DOWN", szCommand) == 0)
    {
        if (m_widgetState != WIDGETSTATE_VISIBLE)
        {
            return;
        }
        UpdateSelection(1);
    }
    else if (strcmp("M2M_SELECT_BUTTON", szCommand) == 0) {}
    else if (strcmp("M2M_CANCEL_BUTTON", szCommand) == 0)
    {
        if (m_widgetState != WIDGETSTATE_VISIBLE)
        {
            return;
        }
        OnCancel();
    }
}

void M2MTarget::ReflowButtonSelection()
{
    reflow.OpenReflowBlock();
    for (int j = 0; j < m_numberOfItems; j++)
    {
        reflow.Reflow_Id(M2M_buttonN_Table[j]);
        if (m_selection == j && IsItemEnabled(j))
        {
            m_selectionMemory[j] = true;
            reflow.Reflow_Action("Select");
        }
        if (m_selection != j)
        {
            m_selectionMemory[j] = false;
            reflow.Reflow_Action("Unselect");
        }
    }

    reflow.SubmitReflowBlock();
}

void M2MTarget::Update()
{
    if (!m_M2MLoaded || m_widgetState == WIDGETSTATE_UNLOADED || _globals.m_pG2DTarget->HasPendingTransition())
    {
        return;
    }

    // POTENTIAL RETAIL BUG: null check after use
    if ((!_globals.m_pG2DTarget || !_globals.m_pG2DTarget->IsG2DSpawned()) &&
        (m_widgetStatePrev != m_widgetState || m_widgetState == WIDGETSTATE_INITIALIZING))
    {
        UpdateWidgetState();
    }

    if (m_widgetState == WIDGETSTATE_UNLOADING)
    {
        if (_globals.m_pUIScreenManager->IsUIScreenUnloaded(UIScreenID_M2M))
        {
            UnloadDialog();
            m_widgetState = WIDGETSTATE_UNLOADED;
        }
        return;
    }

    if (m_bSelectionMade)
    {
        m_bSelectionMade = false;
        switch (m_mode)
        {
            case kModeLoadNoCard:
                m_mode = kModeLoadNoCardDialog;
                SpawnContinueNoMemCardDialog();
                break;
#if defined(EA_PLATFORM_REVOLUTION)
            case kModeSaveNoCard:
                m_mode = kModeSaveNoCardDialog;
                SpawnContinueNoMemCardDialog();
                break;
#endif

            case kModeStart:
                if (_gd.m_pMMUTarget)
                {
                    switch (_gd.m_pMMUTarget->GetCurrentMainScreenChoice())
                    {
                        case MMU_CREATE_NEW_NEIGHBORHOOD:
                            PrepareNewGame();
                            break;
                        case MMU_CONTINUE_EXISTING_NEIGHBORHOOD:
                            PrepareLoadGame();
                            break;
                    }
                }
                else
                {
                    PrepareLoadGame();
                }
                break;

            case kModeNoSpace:
                SpawnNoSpaceDialog(M2MTarget::NOSPACE);
                break;
            case kModeNoFiles:
                SpawnNoSpaceDialog(M2MTarget::NOSPACE_FILES);
                break;
            case kModeConfirmNewGame:
                SpawnConfirmStartNewGameDialog();
                break;
        }
    }

    if (m_mode == kModeLoaded)
    {
        StartLoadedGame();
    }

    if (m_mode == kModeLoadNoCardDialog && m_widgetState != WIDGETSTATE_INITIALIZING && DoesMemoryDeviceExist())
    {
        UIDialog::HideDialog();
        _globals.m_playerFamilyNumber = 0;
        m_mode = kModeLoad;
        m_widgetState = WIDGETSTATE_INITIALIZING;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (m_widgetState == WIDGETSTATE_VISIBLE && _globals.m_pUIScreenManager->ScreenHasFocus(UIScreenID_M2M))
    {
        unsigned int numSel = m_numberOfItems;
        unsigned int currentSel = m_selection;

        EController* pCtrl = _gpAptViewer->GetPlayersController();
        if (pCtrl)
        {
            m_WiiMoteToMenuInteractor.DoWiiMoteDpadEmulation(pCtrl, numSel, currentSel,
                                                             _gpAptViewer->GetPlayersControllerNumber());
        }
    }
#endif

    if (m_widgetState == WIDGETSTATE_VISIBLE && m_port.device == DEVICE_PENDING &&
        (m_mode == kModeLoad || m_mode == kModeSave))
    {
        bool bCardInSlot1 = false;
        SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD1, bCardInSlot1);
        bool bCardInSlot2 = false;
        SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD2, bCardInSlot2);

#if defined(EA_PLATFORM_PS2)
        bool bHDDAvailable = IsHDDAvailable();
#else
        bool bHDDAvailable = false;
#endif

        if (m_mode == kModeLoad && !bCardInSlot1 && !bCardInSlot2 && !bHDDAvailable)
        {
            m_mode = kModeLoadNoCardDialog;
            SpawnContinueNoMemCardDialog();
        }
        else if (bCardInSlot1 != m_bMemCard1Available || bCardInSlot2 != m_bMemCard2Available)
        {
            m_widgetState = WIDGETSTATE_INITIALIZING;
        }
    }

    PollLoadSaveTarget();
}

void M2MTarget::PollLoadSaveTarget()
{
    if (!m_saveLoadTarget)
    {
        return;
    }

    int result = m_saveLoadTarget->GetResult();
    switch (result)
    {
        case MemCardSaveLoad::kResultSaveSkipped:
            if (m_mode == kModeSave || m_mode == kModeBootCheck)
            {
                OnSaveLoadSucceed();
            }
            else
            {
                OnSaveLoadFailed(false);
            }
            break;
        case MemCardSaveLoad::kResultSucceeded:
            OnSaveLoadSucceed();
            break;
        case MemCardSaveLoad::kResultFailed:
        case MemCardSaveLoad::kResultLoadSkipped:
        case MemCardSaveLoad::kResultNoCard:
        case MemCardSaveLoad::kResultNoSpace:
#if defined(EA_PLATFORM_REVOLUTION)
            if (m_mode == kModeBootCheck)
            {
                m_bootcheckresults[0] = m_saveLoadTarget->GetResult();
            }
#endif

            OnSaveLoadFailed(false);
            break;
        case MemCardSaveLoad::kResultFailedRetry:
            OnSaveLoadFailed(true);
            break;
        case MemCardSaveLoad::kResultCancelled:
            ReturnFailureDestination();
            break;

#if defined(EA_PLATFORM_REVOLUTION)
        case MemCardSaveLoad::kResultCardOnOtherSlot:
            SAFE_DELETE(m_saveLoadTarget);
            if (m_mode == kModeLoad)
            {
                m_mode = kModeLoadNoCard;
                HideWidget();
                m_port.Reset();
                m_bSelectionMade = true;
            }
            else if (m_mode == kModeSave)
            {
                m_mode = kModeSaveNoCard;
                HideWidget();
                m_port.Reset();
                m_bSelectionMade = true;
            }
            else
            {
                StartNGCMemoryCardBootChecks();
            }
            break;
#endif
    }
}

void M2MTarget::SelectionCallback(int selected)
{
    m_bSelectionMade = true;
    int source = UIDB::UIDBGetInt("MEM_source");

    switch (m_mode)
    {
        case kModeSaveBeforeQuit:
            switch (selected)
            {
                case kSelection0:
                    m_mode = kModeSave;
                    m_entryMode = kModeSave;
#if defined(EA_PLATFORM_REVOLUTION)
                    m_port.device = DEVICE_HDD;
                    m_port.savenum = SAVENUM_EXCLUSIVE;
                    m_widgetState = WIDGETSTATE_INVISIBLE;
                    SetCurrState(M2MTarget::WIDGETSTATE_INVISIBLE);
#else
                    m_widgetState = WIDGETSTATE_INITIALIZING;
#endif
                    break;

                case kSelection1:
                    UIDB::UIDBSetInt("MEM_result", kMemResultProceed);
                    switch (source)
                    {
                        case kMemSourceCreateASim:
                            if (CasUtils::UseArchetype())
                            {
                                m_destState = StateMachineFlow::GAMESTATE_CAF_ANIMATION;
                            }
                            else
                            {
                                m_destState = StateMachineFlow::GAMESTATE_HUD;
                            }
                            break;
                        case kMemSourcePauseQuit:
                            m_destState = StateMachineFlow::GAMESTATE_MAINMENU;
                            break;
                        case kMemSourceNeighborhoodSaveAndQuit:
                            m_destState = StateMachineFlow::GAMESTATE_CREATEASIM_PLAYER1_BACKOUT;
                            break;
                    }

                    HideWidget();
                    m_widgetState = WIDGETSTATE_RETURN;
                    break;

                case kSelection2:
                case kSelection3:
                    UIDB::UIDBSetInt("MEM_result", kMemResultCancelled);
                    switch (source)
                    {
                        case kMemSourceCreateASim:
                            m_destState = StateMachineFlow::GAMESTATE_HUD;
                            break;
                        case kMemSourcePauseQuit:
                        case kMemSourcePauseSaveAndQuit:
                            m_destState = StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SUBMENU;
                            break;
                        case kMemSourceNeighborhoodSaveAndQuit:
                            _globals.m_bKeepCurrentNGHLoaded = true;
                            m_destState = StateMachineFlow::GAMESTATE_PREGAME;
                            break;
                    }

                    HideWidget();
                    m_widgetState = WIDGETSTATE_RETURN;
                    break;
            }
            break;

        case kModeNoSaveBeforeQuit:
            switch (selected)
            {
                case kSelection0:
                    m_destState = StateMachineFlow::GAMESTATE_MAINMENU;
                    HideWidget();
                    m_widgetState = WIDGETSTATE_RETURN;
                    break;
                case kSelection1:
                case kSelection3:
                    m_destState = StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SUBMENU;
                    HideWidget();
                    m_widgetState = WIDGETSTATE_RETURN;
                    break;
            }
            break;

        case kModeLoadNoCardDialog:
        case kModeLoad:
            switch (selected)
            {
                case kSelection0:
                    if (DoesMemoryDeviceExist())
                    {
                        m_widgetState = WIDGETSTATE_INITIALIZING;
                        m_mode = kModeLoad;
                    }
                    else
                    {
                        m_mode = kModeLoadNoCard;
                        HideWidget();
                    }
                    break;
                case kSelection1:
                case kSelection3:
                    m_mode = kModeCancelled;
                    break;
            }
            break;

#if defined(EA_PLATFORM_REVOLUTION)
        case kModeSaveNoCardDialog:
        case kModeSave:
            switch (selected)
            {
                case kSelection0:
                    if (DoesMemoryDeviceExist())
                    {
                        m_widgetState = WIDGETSTATE_INITIALIZING;
                        m_mode = kModeSave;
                    }
                    else
                    {
                        m_mode = kModeSaveNoCard;
                        HideWidget();
                    }
                    break;
                case kSelection1:
                case kSelection3:
                    m_mode = kModeSave;
                    ReturnFailureDestination();
                    break;
            }
            break;
#endif

        case kModeConfirmNewGame:
            switch (selected)
            {
                case kSelection0:
                    m_mode = kModeBootCheckAccepted;
                    break;
                case kSelection1:
                case kSelection3:
                    m_mode = kModeCancelled;
                    break;
            }
            break;

#if defined(EA_PLATFORM_REVOLUTION)
        case kModeBootCheckFailed:
            switch (selected)
            {
                case kSelection0:
                    StartNGCMemoryCardBootChecks();
                    m_bSelectionMade = false;
                    break;
                case kSelection1:
                    m_port.Reset();
                    m_mode = kModeStart;
                    break;
                case kSelection3:
                    m_mode = kModeCancelled;
                    m_bSelectionMade = false;
                    break;
            }
            break;

        case kModeNoSpace:
        case kModeNoFiles:
            switch (selected)
            {
                case kSelection0:
                    m_mode = kModeBootCheckAccepted;
                    break;
                case kSelection1:
                    RequestReset(RESET_RETURN_TO_MENU);
                    m_bSelectionMade = false;
                    break;
                case kSelection3:
                    m_mode = kModeCancelled;
                    break;
            }
            break;
#else
        case kModeBootCheckFailed:
            break;
#endif
    }
}

void M2MTarget::ZeroInputCallback() {}

void M2MTarget::DialogClosedCallback()
{
    switch (m_mode)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        case kModeBootCheckAccepted:
            m_destState = StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_ACCEPTED;
            HideWidget();
            m_widgetState = WIDGETSTATE_RETURN;
            break;
#endif
        case kModeCancelled:
            ReturnFailureDestination();
            break;
    }
}

void M2MTarget::OnCancel()
{
    switch (m_mode)
    {
        case kModeSaveBeforeQuit:
        case kModeNoSaveBeforeQuit:
        case kModeSave:
            ReturnFailureDestination();
            break;
        default:
            if (m_port.device == DEVICE_PENDING)
            {
                m_mode = kModeCancelled;
                HideWidget();
                m_bSelectionMade = true;
            }
            else if (m_port.savenum == SAVENUM_PENDING)
            {
                m_port.Reset();
                HideWidget();
            }
            break;
    }
}

void M2MTarget::OnSaveLoadSucceed()
{
    SAFE_DELETE(m_saveLoadTarget);

    switch (m_mode)
    {
        case kModeSave:
        {
            UIDB::UIDBSetInt("MEM_result", kMemResultProceed);

            int source = UIDB::UIDBGetInt("MEM_source");
            switch (source)
            {
                case kMemSourceCreateASim:
                    if (CasUtils::UseArchetype())
                    {
                        m_destState = StateMachineFlow::GAMESTATE_CAF_ANIMATION;
                    }
                    else
                    {
                        m_destState = StateMachineFlow::GAMESTATE_HUD;
                    }
                    break;
                case kMemSourcePauseSave:
                    m_destState = StateMachineFlow::GAMESTATE_PAUSE_MENU;
                    break;
                case kMemSourcePauseQuit:
                case kMemSourceNeighborhoodSaveAndQuit:
                case kMemSourcePauseSaveAndQuit:
                    m_destState = StateMachineFlow::GAMESTATE_MAINMENU;
                    break;
                case kMemSourceNeighborhoodSave:
                    m_destState = StateMachineFlow::GAMESTATE_PREGAME;
#if defined(EA_PLATFORM_REVOLUTION)
                    TRCStateMachine::Monitor(true, 0);
#endif
                    break;
            }

            HideWidget();
            m_widgetState = WIDGETSTATE_RETURN;
            break;
        }

        case kModeLoad:
            m_mode = kModeLoaded;
            HideWidget();
            break;
        case kModeBootCheck:
#if defined(EA_PLATFORM_REVOLUTION)
            m_port.Reset();
            m_mode = kModeStart;
            m_bSelectionMade = true;
#endif
            break;
    }
}

void M2MTarget::OnSaveLoadFailed(bool retrySaveLoad)
{
    SAFE_DELETE(m_saveLoadTarget);

    switch (m_mode)
    {
        case kModeSave:
            if (retrySaveLoad)
            {
                m_widgetState = WIDGETSTATE_INITIALIZING;
                m_port.Reset();
                m_mode = m_entryMode;
                m_bSelectionMade = true;
            }
            else
            {
                ReturnFailureDestination();
            }
            break;

        case kModeLoad:
#if defined(EA_PLATFORM_REVOLUTION)
            ReturnFailureDestination();
#else
            m_port.Reset();
            m_mode = m_entryMode;
            m_bSelectionMade = true;
#endif
            break;

        case kModeBootCheck:
#if defined(EA_PLATFORM_REVOLUTION)
            if (m_saveLoadTarget == NULL)
            {
                m_saveLoadTarget =
                    new SaveGameTarget(this, m_port,
                                       SaveGameTarget::kSaveFlagSilent | SaveGameTarget::kSaveFlagOfferManageMemCard |
                                           SaveGameTarget::kSaveFlagReportCancel | SaveGameTarget::kSaveFlagUnknown7 |
                                           SaveGameTarget::kSaveFlagUnknown8);
            }

            UIDB::UIDBSetInt("SelectedSaveGame", m_port.device);
#endif
            break;

        default:
            m_port.Reset();
            if (m_mode == kModeLoaded)
            {
                m_mode = kModeLoad;
            }

            m_widgetState = WIDGETSTATE_INITIALIZING;
            break;
    }
}

void M2MTarget::OnSlotSelectItemSelected(int n, MemoryDevicePort_t& port) const
{
    if (port.device == DEVICE_PENDING)
    {
        port.device = (MemoryDevice_t)n;
        if ((unsigned int)n <= DEVICE_MEMCARD2)
        {
            port.savenum = SAVENUM_EXCLUSIVE;
        }
        else
        {
            port.savenum = SAVENUM_PENDING;
        }
    }
    else if (port.savenum == SAVENUM_PENDING)
    {
        port.savenum = (MemorySaveNum_t)n;
    }
}

int M2MTarget::OnGetNumItems(const MemoryDevicePort_t& port) const
{
    int n_result = 0;
    if (port.device == DEVICE_PENDING)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        n_result = kNumMemCardSlots;
#else
        bool bHDDAvailable = IsHDDAvailable();
        n_result = bHDDAvailable ? DEVICE_MAX : kNumMemCardSlots;
#endif
    }
    else if (port.savenum == SAVENUM_PENDING)
    {
        n_result = SAVENUM_MAX;
    }

    return n_result;
}

int M2MTarget::GetDevice() const { return m_port.device; }

#if defined(EA_PLATFORM_REVOLUTION)
void M2MTarget::SetDevice(MemoryDevice_t device)
{
    m_port.device = device;
    UIDB::UIDBSetInt("SelectedSaveGame", device);
}
#endif

void M2MTarget::SpawnNoSpaceDialog(M2MTarget::NoSpaceType dialogType)
{
    HideDialog();

    switch (dialogType)
    {
        case NOSPACE:
            body = _globals.GetMemCardString(HDD_TEXT_ID("ok_nospace"));
            break;
#if defined(EA_PLATFORM_REVOLUTION)
        case NOSPACE_FOLDERS:
            body = _globals.GetMemCardString(NULL);
            break;
        case NOSPACE_FILES:
            body = _globals.GetMemCardString("wii_nospace");
            break;
#else
        case NOSPACE_FOLDERS:
            body = _globals.GetMemCardString("ps2_boot_nofolders_hdd_body");
            break;
        case NOSPACE_FILES:
            body = _globals.GetMemCardString("ps2_boot_nofiles_hdd_body");
            break;
#endif
    }

    selection0 = _globals.GetMemCardString(PLATFORM_TEXT_ID("continue"));
#if defined(EA_PLATFORM_REVOLUTION)
    selection1 = _globals.GetMemCardString("ngc_manage_memcard");
#else
    selection1 = _globals.GetMemCardString(NULL);
#endif
    selection2 = (const unsigned short*)L"";

    number_of_selections = 2;
    backoutEnabled = 1;
    closeCallbackEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void M2MTarget::SpawnConfirmStartNewGameDialog()
{
    body = _globals.GetMemCardString(PLATFORM_TEXT_ID("yesno_loadgame_confirm_newgame_body"));
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";

    number_of_selections = 2;
    backoutEnabled = 1;
    closeCallbackEnabled = 1;
    preselected = kSelection1;
    continueType = 0;
    SpawnDialog();
}

void M2MTarget::SpawnContinueNoMemCardDialog()
{
    HideDialog();
    HideWidget();

    body = _globals.GetMemCardString(PLATFORM_TEXT_ID("yesno_loadgame_continue_nomem_body"));
#if defined(EA_PLATFORM_REVOLUTION)
    selection0 = _globals.GetMemCardString("retry");
    selection1 = _globals.GetMemCardString("cancel");
#else
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
#endif
    selection2 = (const unsigned short*)L"";

    number_of_selections = 2;
    backoutEnabled = 1;
    closeCallbackEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void M2MTarget::SpawnSaveBeforeQuitCASDialog()
{
    body = _globals.GetMemCardString(PLATFORM_TEXT_ID("yesno_savebeforecasexit_body"));
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = _globals.GetMemCardString("cancel");

    backoutEnabled = 1;
    closeCallbackEnabled = 0;
    number_of_selections = 3;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void M2MTarget::SpawnSaveBeforeQuitGameDialog()
{
    body = _globals.GetMemCardString(PLATFORM_TEXT_ID("yesno_savebeforequit_body"));
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = _globals.GetMemCardString("cancel");

    backoutEnabled = 1;
    closeCallbackEnabled = 0;
    number_of_selections = 3;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void M2MTarget::SpawnNoSaveBeforeQuitDialog()
{
    body = _globals.GetMemCardString(PLATFORM_TEXT_ID("yesno_nosavebeforequit_body"));
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";

    backoutEnabled = 1;
    closeCallbackEnabled = 0;
    number_of_selections = 2;
    preselected = kSelection1;
    continueType = 0;
    SpawnDialog();
}

void M2MTarget::GetItemTextDeviceSelect(int device_, unsigned short* retStr)
{
    switch (device_)
    {
        case DEVICE_MEMCARD1:
            m_item_text[device_] = _globals.GetMemCardString(PLATFORM_TEXT_ID("info_cardselect_memcard1"));
            break;
        case DEVICE_MEMCARD2:
            m_item_text[device_] = _globals.GetMemCardString(PLATFORM_TEXT_ID("info_cardselect_memcard2"));
            break;
        case DEVICE_HDD:
#if defined(EA_PLATFORM_REVOLUTION)
            m_item_text[device_] = _globals.GetMemCardString(NULL);
#else
            m_item_text[device_] = _globals.GetMemCardString("ps2_info_cardselect_hdd");
#endif
            break;
        default:
            m_item_text[device_] = (const unsigned short*)L"";
            break;
    }

    ewcscpy(retStr, m_item_text[device_].c_str());
}

void M2MTarget::GetItemTextSaveGameSelect(int save_, unsigned short* retStr)
{
    bool bHasSave = false;
    MemoryDevicePort_t temp_port(m_port.device, (MemorySaveNum_t)save_);
    SimsMemCardWrap::HasSavedGame(temp_port, bHasSave);

    switch (save_)
    {
        case SAVENUM_1:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect1") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave1");
            break;
        case SAVENUM_2:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect2") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave2");
            break;
        case SAVENUM_3:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect3") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave3");
            break;
        case SAVENUM_4:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect4") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave4");
            break;
        case SAVENUM_5:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect5") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave5");
            break;
        case SAVENUM_6:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect6") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave6");
            break;
        case SAVENUM_7:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect7") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave7");
            break;
        case SAVENUM_8:
            m_item_text[save_] = bHasSave ? _globals.GetMemCardString("ps2_info_gameselect8") :
                                            _globals.GetMemCardString("ps2_info_gameselect_nosave8");
            break;
        default:
            m_item_text[save_] = (const unsigned short*)L"";
            break;
    }

    ewcscpy(retStr, m_item_text[save_].c_str());
}

bool M2MTarget::IsItemEnabledDeviceSelect(int device_)
{
    bool b_result = false;
    EMC_OpStatus ops;

    switch (device_)
    {
        case DEVICE_MEMCARD1:
            ops = SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD1, m_bMemCard1Available);
            if (ops != EMC_SUCCESS)
            {
                m_bMemCard1Available = false;
            }
            b_result = m_bMemCard1Available;
            break;
        case DEVICE_MEMCARD2:
            ops = SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD2, m_bMemCard2Available);
            if (ops != EMC_SUCCESS)
            {
                m_bMemCard2Available = false;
            }
            b_result = m_bMemCard2Available;
            break;
        case DEVICE_HDD:
            b_result = true;
            break;
    }

    return b_result;
}

bool M2MTarget::IsItemEnabledSaveGameSelect(int save_) const
{
    bool b_result = true;
    if (m_mode != kModeSave)
    {
        MemoryDevicePort_t port(m_port.device, (MemorySaveNum_t)save_);
        SimsMemCardWrap::HasSavedGame(port, b_result);
    }

    return b_result;
}

bool M2MTarget::DoesMemoryDeviceExist() const
{
    bool b_result = true;
#if !defined(EA_PLATFORM_REVOLUTION)
    bool bCardInSlot1 = false;
    SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD1, bCardInSlot1);
    bool bCardInSlot2 = false;
    SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD2, bCardInSlot2);
    bool bHDDAvailable = IsHDDAvailable();
    return bCardInSlot1 || bCardInSlot2 || bHDDAvailable;
#endif
    return b_result;
}

void M2MTarget::StartLoadedGame()
{
    _globals.m_playerFamilyNumber = 1;
    m_destState = StateMachineFlow::GAMESTATE_MEMORY_TARGET_LOAD_ACCEPTED;
    HideWidget();
    m_widgetState = WIDGETSTATE_RETURN;
}

void M2MTarget::ReturnFailureDestination()
{
    if (m_mode == kModeSave)
    {
        UIDB::UIDBSetInt("MEM_result", kMemResultCancelled);

        int source = UIDB::UIDBGetInt("MEM_source");
        switch (source)
        {
            case kMemSourceCreateASim:
                m_destState = StateMachineFlow::GAMESTATE_HUD;
                break;
            case kMemSourcePauseSave:
            case kMemSourcePauseQuit:
            case kMemSourcePauseSaveAndQuit:
                m_destState = StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SUBMENU;
                break;
            case kMemSourceNeighborhoodSaveAndQuit:
                _globals.m_bKeepCurrentNGHLoaded = true;
                m_destState = StateMachineFlow::GAMESTATE_PREGAME_SAVEMENU;
                break;
            case kMemSourceNeighborhoodSave:
                _globals.m_bKeepCurrentNGHLoaded = true;
                m_destState = StateMachineFlow::GAMESTATE_PREGAME_SAVEMENU;
                break;
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (_gd.m_pMMUTarget && _gd.m_pMMUTarget->GetCurrentMainScreenChoice() == MMU_CREATE_NEW_NEIGHBORHOOD)
    {
        m_destState = StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_CANCELED;
    }
#endif
    else
    {
        m_destState = StateMachineFlow::GAMESTATE_MEMORY_TARGET_LOAD_CANCELED;
    }

    HideWidget();
    m_widgetState = WIDGETSTATE_RETURN;
}

void M2MTarget::StartNGCMemoryCardBootChecks()
{
    m_bootcheckresults[0] = MemCardSaveLoad::kResultPending;
    m_bootcheckresults[1] = MemCardSaveLoad::kResultPending;

    m_mode = kModeBootCheck;
    m_port.device = DEVICE_HDD;
    m_port.savenum = SAVENUM_EXCLUSIVE;
    UIDB::UIDBSetInt("SelectedSaveGame", DEVICE_HDD);

    if (m_saveLoadTarget == NULL)
    {
        m_saveLoadTarget =
            new SaveGameTarget(this, m_port,
                               SaveGameTarget::kSaveFlagSilent | SaveGameTarget::kSaveFlagOfferManageMemCard |
                                   SaveGameTarget::kSaveFlagCheckCardInSlot | SaveGameTarget::kSaveFlagReportCancel |
                                   SaveGameTarget::kSaveFlagFailOnNoSpace | SaveGameTarget::kSaveFlagNoErrorDialogs |
                                   SaveGameTarget::kSaveFlagUnknown7);
    }
}

void M2MTarget::UpdateWidgetState()
{
    switch (m_widgetState)
    {
        case WIDGETSTATE_INVISIBLE:
            break;
        case WIDGETSTATE_INITIALIZING:
            FillWidget();
            break;

        case WIDGETSTATE_VISIBLE:
            HideDialog();

            reflow.OpenReflowBlock();
            reflow.Reflow_Id("M2M");
            reflow.Reflow_Visibility(true);
            reflow.Reflow_Alpha(0);
            reflow.Reflow_Id("M2M_items");
            reflow.Reflow_Visibility(true);
            reflow.Reflow_Id("M2M_body");
            reflow.Reflow_Visibility(true);
            reflow.SubmitReflowBlock();

            reflow.OpenTweenBlock("M2M", 250, 0, "show_callback_M2M");
            reflow.Tween_Alpha(255);
            reflow.SubmitTweenBlock();

            for (int j = 0; j < m_numberOfItems; j++)
            {
                reflow.OpenReflowBlock();
                reflow.Reflow_Id(M2M_buttonN_Table[j]);
                reflow.Reflow_Visibility(true);
                reflow.SubmitReflowBlock();
            }
            for (int j = m_numberOfItems; j < MAX_SS_ITEMS; j++)
            {
                reflow.OpenReflowBlock();
                reflow.Reflow_Id(M2M_buttonN_Table[j]);
                reflow.Reflow_Visibility(false);
                reflow.SubmitReflowBlock();
            }

            ReflowButtonSelection();
            break;

        case WIDGETSTATE_RETURN:
        case WIDGETSTATE_UNLOADING:
        case WIDGETSTATE_UNLOADED:
            break;
    }

    m_widgetStatePrev = m_widgetState;
    SetCurrState(m_widgetState);
}

void M2MTarget::FillWidget()
{
    m_selection = -1;
    CalcNumItems();

    for (int itemIndex = 0; itemIndex < m_numberOfItems; itemIndex++)
    {
        bool bItemEnabled = IsItemEnabled(itemIndex);
        if (bItemEnabled && m_selection == -1)
        {
            m_selection = itemIndex;
        }
    }
    if (m_selection == -1)
    {
        m_selection = 0;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    m_WiiMoteToMenuInteractor.SetSelectedItem(m_selection);
#endif

    SetupWidgetLayout();
    ReflowButtonSelection();

    reflow.OpenReflowBlock();
    reflow.Reflow_Id("M2M_swf");
    reflow.Reflow_SwfAnimation("a0");
    reflow.SubmitReflowBlock();
}

void M2MTarget::HideWidget()
{
    m_widgetState = WIDGETSTATE_INVISIBLE;

    reflow.OpenReflowBlock();
    reflow.Reflow_Id("M2M");
    reflow.Reflow_Visibility(false);
    reflow.Reflow_Id("M2M_items");
    reflow.Reflow_Visibility(false);
    reflow.Reflow_Id("M2M_body");
    reflow.Reflow_Visibility(false);
    reflow.SubmitReflowBlock();
}

static const float kM2MOptionHeight = 34.0f;

void M2MTarget::SetupWidgetLayout()
{
    EVec2 vBackdropPos(SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    EVec2 vBodyBox(368.0f, 200.0f);
    EVec2 vBodyPos(vBackdropPos.x - vBodyBox.x / 2.0f, vBackdropPos.y - vBodyBox.y / 2.0f);

    void* scratch = GetLocalizable("M2M_body_text");
    SimsAptFreeFunc(scratch);

    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    EVec2 vTL(0.0f, 0.0f);
    paragraph.Build(vTL, vBodyBox, 12.0f, vColor, AptStringAlignment_Left, m_body.c_str());

    float backdropHeight = paragraph.GetParagraphHeight();
    vBodyBox.y = paragraph.GetParagraphHeight();

    if (m_numberOfItems > 0)
    {
        backdropHeight += 22.0f + kM2MOptionHeight * m_numberOfItems;
    }

    m_boxHeight = (unsigned int)(24.0f + backdropHeight);
    m_optionHeight = backdropHeight - kM2MOptionHeight * m_numberOfItems;

    reflow.OpenReflowBlock();
    reflow.Reflow_Id("M2M_swf_container");
    reflow.Reflow_X(104);
    reflow.Reflow_Y((unsigned int)(SCREEN_HEIGHT / 2 - (32.0f + m_boxHeight) / 2.0f));

    vBodyPos.y = 12.0f + (SCREEN_HEIGHT / 2 - m_boxHeight / 2);
    reflow.Reflow_Id("M2M_body");
    reflow.Reflow_X((unsigned int)vBodyPos.x + 16);
    reflow.Reflow_Y((unsigned int)vBodyPos.y + 4);
    reflow.Reflow_W(vBodyBox.x);

    if (m_numberOfItems > 0)
    {
        float optionsY = 16.0f + (vBodyPos.y + vBodyBox.y);
        reflow.Reflow_Id("M2M_items");
        reflow.Reflow_X((unsigned int)(28.0f + ((vBackdropPos.x - 200.0f) - 32.0f)));
        reflow.Reflow_Y((unsigned int)optionsY);
    }

    for (int j = 0; j < m_numberOfItems; j++)
    {
        reflow.Reflow_Id(M2M_buttonN_Table[j]);
        if (IsItemEnabled(j))
        {
            reflow.Reflow_Action("Enable");
        }
        else
        {
            reflow.Reflow_Action("DisableWithError");
        }
    }

    reflow.SubmitReflowBlock();
}

void M2MTarget::UpdateSelection(int direction_)
{
    int save = m_selection;

    bool bDone = false;
    while (!bDone)
    {
        if (direction_ < 0)
        {
            if (--m_selection < 0)
            {
                m_selection = m_numberOfItems - 1;
            }
        }
        else if (direction_ > 0)
        {
            if (++m_selection >= m_numberOfItems)
            {
                m_selection = 0;
            }
        }

        if (IsItemEnabledDeviceSelect(m_selection) || m_selection == save)
        {
            bDone = true;
        }

        if (bDone && save != m_selection)
        {
            ReflowButtonSelection();
        }
    }
}

bool M2MTarget::IsItemEnabled(int item)
{
    bool b_result = true;
    if (m_widgetState == WIDGETSTATE_INVISIBLE)
    {
        b_result = false;
    }
    else if (m_port.device == DEVICE_PENDING)
    {
        b_result = IsItemEnabledDeviceSelect(item);
    }
    else if (m_port.savenum == SAVENUM_PENDING)
    {
        b_result = IsItemEnabledSaveGameSelect(item);
    }

    return b_result;
}

void M2MTarget::CalcNumItems()
{
    if (m_widgetState == WIDGETSTATE_INVISIBLE)
    {
        m_numberOfItems = 1;
    }
    else
    {
        m_numberOfItems = OnGetNumItems(m_port);
    }
}

void M2MTarget::SetCurrState(M2MTarget::WidgetState state)
{
    switch (state)
    {
        case WIDGETSTATE_INVISIBLE:
            switch (m_mode)
            {
                case kModeStart:
                case kModeLoadNoCardDialog:
                case kModeLoadNoCard:
                case kModeSaveBeforeQuit:
                case kModeSaveNoCard:
                case kModeSaveNoCardDialog:
                    break;

                case kModeLoad:
                    if (m_port.device == DEVICE_PENDING || m_port.savenum == SAVENUM_PENDING)
                    {
                        m_widgetState = WIDGETSTATE_INITIALIZING;
                    }
                    else if (m_saveLoadTarget == NULL)
                    {
                        m_saveLoadTarget = new LoadGameTarget(this, m_port,
                                                              LoadGameTarget::kLoadFlagOfferRetry |
                                                                  LoadGameTarget::kLoadFlagLoadCacheIfMissing |
                                                                  LoadGameTarget::kLoadFlagReportCancel);
                    }
                    break;

                case kModeSave:
                    if (m_port.device == DEVICE_PENDING || m_port.savenum == SAVENUM_PENDING)
                    {
                        m_widgetState = WIDGETSTATE_INITIALIZING;
                    }
                    else if (m_saveLoadTarget == NULL)
                    {
                        if (m_bInCreateASim || m_bInNeightborhood)
                        {
                            m_saveLoadTarget =
                                new SaveGameTarget(this, m_port, SaveGameTarget::kSaveFlagSkipHouse | kSaveFlags);
                        }
                        else
                        {
                            m_saveLoadTarget = new SaveGameTarget(this, m_port, kSaveFlags);
                        }
                    }
                    break;

                case kModeCancelled:
                    ReturnFailureDestination();
                    break;
            }
            break;

        case WIDGETSTATE_UNLOADING:
            break;
        case WIDGETSTATE_INITIALIZING:
            m_widgetState = WIDGETSTATE_VISIBLE;
            break;
        case WIDGETSTATE_VISIBLE:
            HideDialog();
            break;

        case WIDGETSTATE_RETURN:
            HideWidget();
            HideDialog();

            switch (m_destState)
            {
                case StateMachineFlow::GAMESTATE_NONE:
                    break;
                case StateMachineFlow::GAMESTATE_MAINMENU:
                case StateMachineFlow::GAMESTATE_CREATEASIM_PLAYER1_BACKOUT:
                case StateMachineFlow::GAMESTATE_MEMORY_TARGET_LOAD_CANCELED:
                    GetNghResFile()->FlushAllData();
                case StateMachineFlow::GAMESTATE_CAF_ANIMATION:
                case StateMachineFlow::GAMESTATE_HUD:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU:
                case StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SUBMENU:
                case StateMachineFlow::GAMESTATE_MEMORY_TARGET_LOAD_ACCEPTED:
#if defined(EA_PLATFORM_REVOLUTION)
                case StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_ACCEPTED:
                case StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_CANCELED:
#endif
                case StateMachineFlow::GAMESTATE_PREGAME:
                case StateMachineFlow::GAMESTATE_PREGAME_SAVEMENU:
                    StateMachineFlow::SetFlowRequest(m_destState);
                    break;
            }

            m_widgetState = WIDGETSTATE_UNLOADING;
            break;
    }
}

void M2MTarget::UnloadDialog()
{
    SAFE_DELETE(m_saveLoadTarget);
    PopButtonFilters();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_M2M);

    m_body.erase();
    for (int j = 0; j < MAX_SS_ITEMS; j++)
    {
        m_item_text[j].erase();
    }
}

void M2MTarget::PrepareNewGame()
{
    m_bSelectionMade = true;

#if defined(EA_PLATFORM_REVOLUTION)
    bool bHasSpace = false;
    unsigned int nHDDSpaceStatus = 0;
    bool bHasSave = false;
    MemoryDevicePort_t temp_port(DEVICE_HDD, SAVENUM_1);
    SimsMemCardWrap::HasSavedGame(temp_port, bHasSave);
    SimsMemCardWrap::HasSpaceForSave(DEVICE_HDD, bHasSpace, &nHDDSpaceStatus);

    if (!bHasSpace && !bHasSave)
    {
        switch (nHDDSpaceStatus)
        {
            case SimsMemCardWrap::kSpaceStatusNoFiles:
                m_mode = kModeNoFiles;
                break;
            case SimsMemCardWrap::kSpaceStatusNoSpace:
            case SimsMemCardWrap::kSpaceStatusNoFiles | SimsMemCardWrap::kSpaceStatusNoSpace:
            default:
                m_mode = kModeNoSpace;
                break;
        }
    }
    else
    {
        m_mode = kModeBootCheckAccepted;
        m_destState = StateMachineFlow::GAMESTATE_MEMORY_TARGET_BOOTCHECK_ACCEPTED;
        m_widgetState = WIDGETSTATE_RETURN;
    }
#endif
}

void M2MTarget::PrepareLoadGame()
{
    m_bSelectionMade = true;
    GetNghResFile()->FlushAllData();
    _globals.m_playerFamilyNumber = 0;

    if (DoesMemoryDeviceExist())
    {
        m_mode = kModeLoad;
#if defined(EA_PLATFORM_REVOLUTION)
        m_port.device = DEVICE_HDD;
        m_port.savenum = SAVENUM_EXCLUSIVE;
        m_widgetState = WIDGETSTATE_INVISIBLE;
        SetCurrState(WIDGETSTATE_INVISIBLE);
#else
        m_widgetState = WIDGETSTATE_INITIALIZING;
#endif
    }
    else
    {
        m_mode = kModeLoadNoCard;
        HideWidget();
    }
}

void M2MTarget::PushButtonFilters() { m_filterId = UIObjectBase::pushAptButtonFilterALL(m_className); }

void M2MTarget::PopButtonFilters()
{
    if (m_filterId != 0)
    {
        UIObjectBase::popAptButtonFilter(m_filterId);
        m_filterId = 0;
    }
}
