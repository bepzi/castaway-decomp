#include "target/game/ui/targets/mmstarget.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "target/game/ui/targets/crdtarget.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/platformtextids.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/mm5target.h"
#include "target/game/ui/core/uiambient.h"
#include "target/game/gamedata.h"
#include "target/game/appmain.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/manager/e_fontman.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include <stdlib.h>
#include <string.h>
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/eorhouse.h"
#include "target/game/interactor/interactor.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/wcharutil.h"
#include "target/game/optionsrecon.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/cas/casmediator.h"

static const char* const MMU_CANCEL_BUTTON = "MMU_CANCEL_BUTTON";
static const char* const MMU_SET_DEVMENU_STATE = "MMU_SET_DEVMENU_STATE";
static const char* const MMU_NGH_INDEX = "MMU_NGH_INDEX";
static const char* const MMU_LOT_INDEX = "MMU_LOT_INDEX";
static const int kNumNghFiles = 16;
static const int kNghFileNameLength = 16;
char NghFileNames[kNumNghFiles][kNghFileNameLength] = {
    "DEFAULT.NGH",     "author.ngh",      "HutRecipe1.ngh", "HutRecipe2.ngh", "HutRecipe3.ngh", "HutRecipe4.ngh",
    "HutRecipe5.ngh",  "HutRecipe6.ngh",  "HutRecipe7.ngh", "HutRecipe8.ngh", "HutRecipe9.ngh", "HutRecipe10.ngh",
    "HutRecipe11.ngh", "HutRecipe12.ngh", "Island02.ngh",   "Island03.ngh",
};
static bool g_ShowFreePlayLots = true;

#if defined(EA_PLATFORM_REVOLUTION)
void MMUTarget::ClearButtonIcons()
{
    UIDB::UIDBSetInt("MMU_bIcon00", 0);
    UIDB::UIDBSetInt("MMU_bIcon01", 0);
    UIDB::UIDBSetInt("MMU_bIcon02", 0);
}
#endif

MMUTarget::MMUTarget()
    : m_bInitialized(false)
    , m_currentMode(MAIN_SCREEN)
    , m_previousMode(MAIN_SCREEN)
    , m_lotSelected(0)
    , m_nghSelected(0)
    , m_CurrentTopLevelChoice(MMU_CONTINUE_EXISTING_NEIGHBORHOOD)
    , m_PreviousTopLevelChoice(MMU_CONTINUE_EXISTING_NEIGHBORHOOD)
    , m_pCRDTarget(NULL)
    , m_MainMenuMode(MMU_TOP_LEVEL)
    , m_pK2YTarget(NULL)
    , m_pMMSTarget(NULL)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(kNumIcons, "mmuSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif
    _globals.SetTransitionType(Globs::kTTUninitialized);
    UI_OBJECT_BASE_INIT(MMUTarget, "MMUTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallDraw(UIDrawTable::eLowPriority);

    InstallGetVariableCommand("MMU_exists");
    InstallGetVariableCommand("MMU_Is_Dev_Menu_Enabled");
    InstallGetVariableCommand("MMU_Shorten_Lot_List");

    InstallSetVariableCommand(MMU_CANCEL_BUTTON);
    InstallSetVariableCommand("MMU_SQUARE_BUTTON");
    InstallSetVariableCommand("MMU_RefreshCallback");
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("MMU_rgKey");
    InstallSetVariableCommand("MMU_rgOffSetX");
    InstallSetVariableCommand("MMU_rgOffSetY");
    InstallSetVariableCommand("MMU_Rollover");
#endif

    InstallGetLocalizableCommand("MMU_Author_Mode");
    InstallGetLocalizableCommand("MMU_List_0");
    InstallGetLocalizableCommand("MMU_List_1");
    InstallGetLocalizableCommand("MMU_List_2");
    InstallGetLocalizableCommand("MMU_List_3");
    InstallGetLocalizableCommand("MMU_List_4");
    InstallGetLocalizableCommand("MMU_List_5");
    InstallGetLocalizableCommand("MMU_List_6");
    InstallGetLocalizableCommand("MMU_List_7");
    InstallGetLocalizableCommand("MMU_List_8");
    InstallGetLocalizableCommand("MMU_List_9");
    InstallGetLocalizableCommand("MMU_List_10");
    InstallGetLocalizableCommand("MMU_List_11");
    InstallGetLocalizableCommand("MMU_List_12");
    InstallGetLocalizableCommand("MMU_List_13");
    InstallGetLocalizableCommand("MMU_List_14");
    InstallGetLocalizableCommand("MMU_List_15");
    InstallGetLocalizableCommand("MMU_List_16");
    InstallGetLocalizableCommand("MMU_List_17");
    InstallGetLocalizableCommand("MMU_List_18");
    InstallGetLocalizableCommand("MMU_List_19");
    InstallGetLocalizableCommand("MMU_List_20");
    InstallGetLocalizableCommand("MMU_List_21");
    InstallGetLocalizableCommand("MMU_List_22");
    InstallGetLocalizableCommand("MMU_List_23");
    InstallGetLocalizableCommand("MMU_List_24");
    InstallGetLocalizableCommand("MMU_List_25");
    InstallGetLocalizableCommand("MMU_List_26");
    InstallGetLocalizableCommand("MMU_List_27");

    InstallSetVariableCommand("K2Y_done");
    InstallSetVariableCommand(MMU_SET_DEVMENU_STATE);
    InstallSetVariableCommand(MMU_NGH_INDEX);
    InstallSetVariableCommand(MMU_LOT_INDEX);

    InstallGetLocalizableCommand("MMU_button_00");
    InstallGetLocalizableCommand("MMU_button_01");
    InstallGetLocalizableCommand("MMU_button_02");
    InstallGetLocalizableCommand("MMU_button_03");

    InstallSetVariableCommand("MMU_Choice");
    InstallSetVariableCommand("MMU_Highlight");

    InstallGetVariableCommand("MMU_init_choices");
    InstallGetVariableCommand("MMU_widescreen_offset");

    Install2DObject("MMU_simsLogo", _gd.GetLocalizedSims2Logo(), 0);
    for (size_t index = 0; index < kNumIcons; index++)
    {
        m_UseAlternateIcon[index] = (rand() & 1) ? true : false;
    }
    update_icons();

    InstallAudio("MMU_SndShow", kSample_ui_high);
    InstallAudio("MMU_SndHide", kSample_ui_close_sub);
    InstallAudio("MMU_SndBoxEnter", kSample_ui_shimmer);
    InstallAudio("MMU_SndBrowse", kSample_ui_browse);
    InstallAudio("MMU_SndHit", kSample_ui_select);
    InstallAudio("EEE_birdPeck", kSample_bird_peck);
    InstallAudio("EEE_birdFlap", kSample_bird_wings);
    InstallAudio("EEE_gnomeStep", kSample_gnome_step);
    InstallAudio("EEE_gnomeGiggle", kSample_gnome_giggle);
    InstallAudio("EEE_gnomeBlink", kSample_gnome_blink);

    if (GetSoundPlayer())
    {
        GetSoundPlayer()->ResumeSounds();
    }

    if (!_globals.m_bKeepCurrentNGHLoaded)
    {
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_MMUTarget);
    }
    if (!_globals.m_bKeepCurrentNGHLoaded)
    {
        _app.SetNghName("DEFAULT.NGH");
    }

    _gd.SetGameState(GameData::kGameState_FreePlay);
    _globals.m_bStoryModeStart = false;
    _app.m_bOkayToMapController1 = true;

#if defined(EA_PLATFORM_REVOLUTION)
    _pCtrlMan->UnmapPlayer();
    _globals._pAptViewer->SetUnmappedControllerRead(0);
    _globals._pAptViewer->SetUseButtonFilters(false);
    _gpAptViewer->AllowControllerReading(true);
#endif

    if (_fontman.IsValid(_globals.GetGameFontID()))
    {
        m_pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    }
    else
    {
        m_pFont = NULL;
    }

    m_pMMSTarget = new MMSTarget;
    UIAMBIENT::Instance()->InitAmbientSounds(UIAMBIENT::eUIAMBIENT_screen_frontend);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "MMUTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#endif
}

MMUTarget::~MMUTarget()
{
    if (m_pCRDTarget)
    {
        m_pCRDTarget->HideCredits();
        SAFE_DELETE(m_pCRDTarget);
    }

    SAFE_DELETE(m_pMMSTarget);
    SAFE_DELETE(m_pK2YTarget);

    if (!_globals.m_bKeepCurrentNGHLoaded)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_MMUTarget);
    }
    UIObjectBaseClean();

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "MMUTarget::~MMUTarget");
    }
#endif
}

void MMUTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (!strcmp(MMU_CANCEL_BUTTON, szCommand))
    {
        OnCancelKeyPressed(szCommand, szParams);
    }
    else if (!strcmp("MMU_SQUARE_BUTTON", szCommand))
    {
        OnSquareKeyPressed(szCommand, szParams);
    }
    else if (!strcmp("MMU_Choice", szCommand))
    {
        OnButtonSelect(szParams);
    }
    else if (!strcmp("MMU_Highlight", szCommand))
    {
        OnButtonChange(szParams);
    }
    else if (!strcmp("K2Y_done", szCommand))
    {
        RemoveKeyboard();
        if (!strcmp("next", szParams))
        {
            LaunchNewGame();
        }
        else
        {
            AptViewer_CallFunction("mmuShow", NULL, NULL, 0, NULL);
        }
    }
    else if (!strcmp("MMU_RefreshCallback", szCommand)) {}
#if defined(EA_PLATFORM_REVOLUTION)
    else if (!strcmp("MMU_rgKey", szCommand))
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (!strcmp("MMU_rgOffSetX", szCommand))
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (!strcmp("MMU_rgOffSetY", szCommand))
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
    else if (!strcmp("MMU_Rollover", szCommand))
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
#endif
    else if (varcmp(szCommand, "CRD_Completed"))
    {
        AptViewer_CallFunction("mmuShow", NULL, NULL, 0, NULL);
        SAFE_DELETE(m_pCRDTarget);
        m_pMMSTarget->UnpauseSlideshow();
    }
}

char* MMUTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    if (!strcmp("MMU_exists", szVar))
    {
        m_bInitialized = true;
        strcpy(retStr, "loaded");
    }
    else if (!strcmp("MMU_Is_Dev_Menu_Enabled", szVar))
    {
        strcpy(retStr, "0");
    }
    else if (!strcmp("MMU_Shorten_Lot_List", szVar))
    {
        if (_gd.IsAuthorMode() || g_ShowFreePlayLots)
        {
            strcpy(retStr, "0");
        }
        else
        {
            strcpy(retStr, "1");
        }
    }
    else if (!strcmp("MMU_init_choices", szVar))
    {
        strcpy(retStr, "3");
    }
    else if (!strcmp("MMU_widescreen_offset", szVar))
    {
        Sprintf(retStr, "%d", -GetWidescreenOffset());
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* MMUTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    if (!strcmp("MMU_Development_Menu", szVar))
    {
        ewcscpy(wideStr, (const unsigned short*)L"");
    }
    else if (!strcmp("MMU_Author_Mode", szVar))
    {
        ewcscpy(wideStr, (const unsigned short*)L"");
    }
    else if (!strncmp(szVar, "MMU_List", 8))
    {
        SimsAptFreeFunc(wideStr);
        return GetListItemName(szVar);
    }
    else if (!strcmp("MMU_button_00", szVar))
    {
        const unsigned short* name = _globals.GetNewUIString("front_game_load", NULL);
        ewcscpy(wideStr, name);
    }
    else if (!strcmp("MMU_button_01", szVar))
    {
        const unsigned short* name = _globals.GetNewUIString("front_game_new", NULL);
        ewcscpy(wideStr, name);
    }
    else if (varcmp("MMU_button_02", szVar))
    {
        ewcscpy(wideStr, _globals.GetNewUIString("front_credits", NULL));
    }

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void MMUTarget::OnButtonChange(const char* szParams)
{
    int button_number = AtoI(szParams);
    m_PreviousTopLevelChoice = m_CurrentTopLevelChoice;
    m_CurrentTopLevelChoice = (MMU_MAIN_SCREEN_CHOICE)button_number;
    update_icons();
}

void MMUTarget::OnButtonSelect(const char* szParams)
{
    int button_number = AtoI(szParams);
    MMU_MAIN_SCREEN_CHOICE button_selected = (MMU_MAIN_SCREEN_CHOICE)button_number;
    switch (button_selected)
    {
        case MMU_CREDIT_CHOICE:
            m_pMMSTarget->PauseSlideshow();
            AptViewer_CallFunction("mmuHide", NULL, NULL, 0, NULL);
            m_pCRDTarget = new CRDTarget(this);
            m_pCRDTarget->ShowCredits();
            break;

        case MMU_CONTINUE_EXISTING_NEIGHBORHOOD:
            m_pMMSTarget->PauseSlideshow();
            AptViewer_CallFunction("mmuHide", NULL, NULL, 0, NULL);
            _gd.m_bLoadDefaultNeighborhood = false;
            SetupCAS();
            UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourceMainMenu);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MEMORY_TARGET);
            break;

        case MMU_CREATE_NEW_NEIGHBORHOOD:
            m_pMMSTarget->PauseSlideshow();
            CreateNewGameDialog();
            break;
    }
}

void MMUTarget::SetupCAS()
{
    UIDB::UIDBSetInt("PlayerNumber", 0);
    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeNewGame);
    UIDB::UIDBSetString("Player1FirstName", _globals.GetNewUIString("default_player1_first_name", NULL));
    UIDB::UIDBSetString("Player1LastName", _globals.GetNewUIString("default_player1_last_name", NULL));
}

void MMUTarget::Update()
{
    UIAMBIENT::Instance()->UpdateAmbientSounds();
    if (_globals.m_bKeepCurrentNGHLoaded == true && !StateMachineFlow::IsFlowRequestPending())
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_NEIGHBORHOOD);
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (_globals.m_pUIScreenManager->ScreenHasFocus(UIScreenID_MMUTarget) && !_globals.Cheats.m_StopReadingDPD &&
        ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

void MMUTarget::Draw(ERC*) {}

void MMUTarget::OnStartGameComplete(bool bSuccess)
{
    if (bSuccess)
    {
        LaunchSavedGame();
    }
    else
    {
        AptViewer_CallFunction("mmuShow", NULL, NULL, 0, NULL);
        m_pMMSTarget->UnpauseSlideshow();
    }
}

void MMUTarget::LaunchNewGame()
{
    _gd.SetAuthorMode(false);
    if (!_globals.m_bKeepCurrentNGHLoaded)
    {
        _gd.m_bLoadDefaultNeighborhood = true;
        SetupCAS();
        _globals.m_playerFamilyNumber = 1;
    }
    else
    {
        _gd.m_bLoadDefaultNeighborhood = false;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    m_CurrentTopLevelChoice = MMU_CREATE_NEW_NEIGHBORHOOD;
    UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourceMainMenu);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MEMORY_TARGET);
#else
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PREGAME);
#endif
}

void MMUTarget::LaunchSavedGame()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (m_CurrentTopLevelChoice == MMU_CREATE_NEW_NEIGHBORHOOD)
    {
        UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourceMainMenu);
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MEMORY_TARGET);
        return;
    }
#endif

    _globals.SetTransitionType(Globs::kTTSavedGame);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PREGAME);
}

void MMUTarget::LaunchSelectedLot()
{
    _gd.SetAuthorMode(true);
    _gd.m_bLoadDefaultNeighborhood = true;
    _app.SetNghName(NghFileNames[m_nghSelected]);
    _app.SetStartLot(m_lotSelected + 1);
    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PREGAME);
}

unsigned short* MMUTarget::GetListItemName(const char* szVar)
{
    if (m_currentMode == NGH_SCREEN)
    {
        return GetNGHListItemName(szVar);
    }
    if (m_currentMode == LOT_SCREEN)
    {
        return GetLotListItemName(szVar);
    }
    return NULL;
}

unsigned short* MMUTarget::GetNGHListItemName(const char* szVar) const
{
    unsigned int index = 0;
    Sscanf(szVar, "MMU_List_%d", &index);
    char item_name[255];
    strcpy(item_name, NghFileNames[index]);

    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    UTF8ToUCS2(item_name, strlen(item_name) + 1, wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

unsigned short* MMUTarget::GetLotListItemName(const char* szVar) const
{
    unsigned int index = 0;
    if (!strncmp("MMU_List_", szVar, 9))
    {
        index = AtoI(szVar + 9);
    }

    if (index < NghResFile::GetNumHouses())
    {
        char* houseName = GetHouseNameText(index + 1);
        const unsigned short* item_name = _globals.HouseNameText(houseName);
        unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(item_name) + 1) * sizeof(*outString));
        ewcscpy(outString, item_name);
        return outString;
    }

    unsigned short* outString = (unsigned short*)SimsAptMalloc(sizeof(*outString));
    outString[0] = 0;
    return outString;
}

void MMUTarget::OnNeighborhoodSelected(const char* szParams)
{
    unsigned int index = AtoI(szParams);
    if (index < kNumNghFiles)
    {
        m_nghSelected = index;
        _app.SetNghName(NghFileNames[index]);
    }
}

void MMUTarget::OnLotSelected(const char* szParams)
{
    unsigned int index = AtoI(szParams);
    if (GetHouseNameText(index + 1))
    {
        m_lotSelected = index;
    }
}

void MMUTarget::SetDevelopmentMenuVariable(const char* szCommand, const char* szParams)
{
    if (!strcmp(MMU_SET_DEVMENU_STATE, szCommand))
    {
        m_previousMode = m_currentMode;
        m_currentMode = (MMU_MODE)AtoI(szParams);
        if (m_currentMode == MAIN_SCREEN)
        {
            AptViewer_CallFunction("mmuShow", NULL, NULL, 0, NULL);
            m_pMMSTarget->UnpauseSlideshow();
        }
        else
        {
            m_pMMSTarget->PauseSlideshow();
            AptViewer_CallFunction("mmuHide", NULL, NULL, 0, NULL);
        }
    }
    else if (!strcmp(MMU_NGH_INDEX, szCommand))
    {
        OnNeighborhoodSelected(szParams);
        m_previousMode = m_currentMode;
        m_currentMode = LOT_SCREEN;
    }
    else if (!strcmp(MMU_LOT_INDEX, szCommand))
    {
        OnLotSelected(szParams);
        LaunchSelectedLot();
    }
}

void MMUTarget::OnCancelKeyPressed(const char*, const char*) {}

void MMUTarget::OnSquareKeyPressed(const char*, const char*) {}

void MMUTarget::LaunchKeyboard()
{
    m_pK2YTarget = new K2YTarget();

    K2YTarget::KeyboardWorkOrder KeyboardWorkorder;
    KeyboardWorkorder.m_TitleLookup = "free_name_neighborhood";
    KeyboardWorkorder.m_DefaultText = _globals.GetNewUIString("default_neighborhood_name", NULL);
    KeyboardWorkorder.m_DestinationString = UIDB::UIDBGetString("Player1LastName");
    m_pK2YTarget->StartUp(&KeyboardWorkorder, 1, K2YTarget::K2Y_GENERIC_NAME);
    m_pK2YTarget->SetRouterCompletionString("K2Y_done");
}

void MMUTarget::RemoveKeyboard() { SAFE_DELETE(m_pK2YTarget); }

void MMUTarget::CreateNewGameDialog()
{
    if (ShouldShowNewGameDialog())
    {
        m_Dialog.continueType = 0;
        m_Dialog.number_of_selections = 2;
        m_Dialog.selection0 = _globals.GetNewUIString("no", NULL);
        m_Dialog.selection1 = _globals.GetNewUIString("yes", NULL);
        m_Dialog.title = _globals.GetNewUIString("front_game_new", NULL);
        m_Dialog.body = _globals.GetMemCardString(PLATFORM_TEXT_ID("newgame_body"));
        m_Dialog.m_iconShaderId = kShader_main_savequit_hi;
        m_Dialog.backoutEnabled = 1;
        m_Dialog.closeCallbackEnabled = 0;
        m_Dialog.timeoutEnabled = 0;

        m_Dialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &MMUTarget::OnNewGameDialogClose);
        m_Dialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, m_Dialog, &UIDialog::DialogClosedCallback);
        m_Dialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_Dialog, &UIDialog::DialogClosedCallback);
        m_Dialog.SpawnDialog();
    }
    else
    {
        LaunchNewGame();
    }
}

void MMUTarget::OnNewGameDialogClose(int selection)
{
    if (selection == UIDialog::kSelection1)
    {
        LaunchNewGame();
    }
    else
    {
        m_pMMSTarget->UnpauseSlideshow();
    }
}

bool MMUTarget::ShouldShowNewGameDialog() { return true; }

bool MMUTarget::update_icons()
{
    if (m_CurrentTopLevelChoice < MMU_CONTINUE_EXISTING_NEIGHBORHOOD)
    {
        return false;
    }
    return m_CurrentTopLevelChoice < MMU_MAIN_SCREEN_CHOICE_CARDINAL;
}
