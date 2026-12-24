#include "target/game/ui/targets/svqtarget.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/base/core/e_locstring.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include <string.h>
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/assets/shaders.h"
#include "target/game/ui/targets/m2mtarget.h"

SVQTarget::SVQTarget(SVQTarget::SVQMode mode)
    : m_bSVQLoaded(false), m_Mode(mode), m_BackoutState(SVQState_End), m_ControllerFilterID(0)
{
    UI_OBJECT_BASE_INIT(SVQTarget, "SVQTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand("SVQ_exists");

    m_ControllerFilterID = pushAptButtonFilterALL("SVQTarget");
    SpawnDialogsBegin();
}

SVQTarget::~SVQTarget()
{
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }
    UIObjectBaseClean();
}

void SVQTarget::SetVariable(const char*, const char*) {}

unsigned short* SVQTarget::GetLocalizable(const char* szVar)
{
    char text_item[255];
    unsigned short* wideStr;
    unsigned short* outString;
    strncpy(text_item, szVar, 8);
    text_item[8] = 0;

    wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

char* SVQTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;
    if (strcmp("SVQ_exists", szVar) == 0)
    {
        m_bSVQLoaded = true;
        strcpy(retStr, "loaded");
    }
    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

void SVQTarget::Shutdown() { StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU); }

void SVQTarget::Update() {}

void SVQTarget::SpawnDialogsBegin()
{
    switch (m_Mode)
    {
        case SVQ_QuitToMainMenu:
        default:
            m_DialogIconID = kShader_main_savequit_hi;
            SpawnSaveQuitDialogBox(SVQState_NonPlazaRoot);
            break;

        case SVQ_QuitToNeighborhoodScreen:
            m_DialogIconID = kShader_main_neightborhood_hi;
            SpawnSaveQuitDialogBox(SVQState_NeighborhoodRoot);
            break;
    }
}

void SVQTarget::SpawnSaveQuitDialogBox(SVQTarget::SQVDialogState state)
{
    m_QuitDialog.continueType = 0;
    m_QuitDialog.timeoutEnabled = 0;
    m_QuitDialog.backoutEnabled = 1;
    m_QuitDialog.title = (const unsigned short*)L"";
    m_QuitDialog.closeCallbackEnabled = 0;
    m_QuitDialog.m_iconShaderId = m_DialogIconID;
    m_QuitDialog.m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &SVQTarget::OnCancelDialog);
    m_QuitDialog.m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, m_QuitDialog, &UIDialog::DialogClosedCallback);

    switch (state)
    {
        case SVQState_NonPlazaRoot:
        default:
            if (UISimulatorSupport::IsDeathImminentOrNoSim() || _globals.m_pauseMenuLockout)
            {
                Setup_DeathQuitConfirmDialog();
            }
            else
            {
                Setup_MainMenuStandardLotDialog();
            }
            break;

        case SVQState_PlazaRoot:
            Setup_MainMenuPetPlazaDialog();
            break;
        case SVQState_NeighborhoodRoot:
            Setup_NeighborhoodDialog();
            break;
        case SVQState_QuitConfirm:
            Setup_QuitConfirmDialog();
            break;
    }

    m_QuitDialog.SpawnDialog();
    AptViewer_CallFunction("O2T_GameSaveStart", NULL, NULL, 0, NULL);
}

ELocString SVQTarget::GetQuitWithoutSavingString()
{
#if defined(EA_PLATFORM_REVOLUTION)
    return _globals.GetMemCardString("ngc_yesno_nosavebeforequit_body");
#else
    // POTENTIAL RETAIL BUG: the PS2 asks for the text of the Xbox version
    return _globals.GetMemCardString("xbox_yesno_nosavebeforequit_body");
#endif
}

ELocString SVQTarget::GetMemCardQuitWithoutSavingString()
{ return _globals.GetMemCardString(MEMCARD_TEXT_ID("yesno_nosavebeforequit")); }

ELocString SVQTarget::GetWantToSaveString() { return _globals.GetNewUIString("pause_save_quit_body", NULL); }

void SVQTarget::Setup_MainMenuPetPlazaDialog()
{
    m_QuitDialog.title = (const unsigned short*)_globals.GetNewUIString("pause_quit", NULL);
    m_QuitDialog.body = (const unsigned short*)GetQuitWithoutSavingString();
    m_QuitDialog.number_of_selections = 2;
    m_QuitDialog.selection0 = (const unsigned short*)_globals.GetNewUIString("no", NULL);
    m_QuitDialog.selection1 = (const unsigned short*)_globals.GetNewUIString("yes", NULL);
    m_QuitDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &SVQTarget::OnPetPlazaQuitDialogClose);
}

void SVQTarget::Setup_MainMenuStandardLotDialog()
{
    m_QuitDialog.title = (const unsigned short*)_globals.GetPDAString("header_options_savequit");
    m_QuitDialog.body = (const unsigned short*)GetWantToSaveString();
    m_QuitDialog.number_of_selections = 3;
    m_QuitDialog.selection0 = (const unsigned short*)_globals.GetNewUIString("pause_save", NULL);
    m_QuitDialog.selection1 = (const unsigned short*)_globals.GetNewUIString("pause_quit", NULL);
    m_QuitDialog.selection2 = (const unsigned short*)_globals.GetNewUIString("pause_save_and_quit", NULL);
    m_QuitDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &SVQTarget::OnSaveQuitDialogClose);
}

void SVQTarget::Setup_NeighborhoodDialog()
{
    m_QuitDialog.title = (const unsigned short*)_globals.GetPDAString("header_neighborhood");
    m_QuitDialog.body = (const unsigned short*)_globals.GetNewUIString("pause_neighborhood_body", NULL);
    m_QuitDialog.number_of_selections = 2;
    m_QuitDialog.selection0 = (const unsigned short*)_globals.GetNewUIString("no", NULL);
    m_QuitDialog.selection1 = (const unsigned short*)_globals.GetNewUIString("yes", NULL);
    m_QuitDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &SVQTarget::OnNeighborhoodDialogClose);
}

void SVQTarget::Setup_QuitConfirmDialog()
{
    m_BackoutState = SVQState_NonPlazaRoot;
    m_QuitDialog.title = (const unsigned short*)_globals.GetNewUIString("pause_quit", NULL);
    m_QuitDialog.body = (const unsigned short*)_globals.GetNewUIString("pause_quit_body", NULL);
    m_QuitDialog.number_of_selections = 2;
    m_QuitDialog.selection0 = (const unsigned short*)_globals.GetNewUIString("no", NULL);
    m_QuitDialog.selection1 = (const unsigned short*)_globals.GetNewUIString("yes", NULL);
    m_QuitDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &SVQTarget::OnQuitConfirmDialogClose);
}

void SVQTarget::Setup_DeathQuitConfirmDialog()
{
    m_BackoutState = SVQState_End;
    m_QuitDialog.title = (const unsigned short*)_globals.GetNewUIString("pause_quit", NULL);
    m_QuitDialog.body = (const unsigned short*)_globals.GetNewUIString("pause_quit_body", NULL);
    m_QuitDialog.number_of_selections = 2;
    m_QuitDialog.selection0 = (const unsigned short*)_globals.GetNewUIString("no", NULL);
    m_QuitDialog.selection1 = (const unsigned short*)_globals.GetNewUIString("yes", NULL);
    m_QuitDialog.m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &SVQTarget::OnDeathQuitConfirmDialogClose);
}

void SVQTarget::OnCancelDialog()
{
    if (m_BackoutState == SVQState_End)
    {
        Shutdown();
    }
    else
    {
        SpawnSaveQuitDialogBox(m_BackoutState);
        m_BackoutState = SVQState_End;
    }
}

void SVQTarget::OnSaveQuitDialogClose(int result)
{
    if (result == UIDialog::kSelection0)
    {
        UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourcePauseSave);
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SAVE);
    }
    else if (result == UIDialog::kSelection1)
    {
        SpawnSaveQuitDialogBox(SVQState_QuitConfirm);
        m_BackoutState = SVQState_NonPlazaRoot;
    }
    else if (result == UIDialog::kSelection2)
    {
        UIDB::UIDBSetInt("MEM_source", M2MTarget::kMemSourcePauseSaveAndQuit);
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_GAME_SAVE);
    }
    else if (result == UIDialog::kSelection3)
    {
        Shutdown();
    }
    else
    {
        AptViewer_CallFunction("O2T_GameSaveDone", NULL, NULL, 0, NULL);
    }
}

void SVQTarget::OnPetPlazaQuitDialogClose(int result)
{
    if (result == UIDialog::kSelection1)
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
        AptViewer_CallFunction("O2T_GameSaveDone", NULL, NULL, 0, NULL);
    }
    else
    {
        Shutdown();
    }
}

void SVQTarget::OnNeighborhoodDialogClose(int result)
{
    if (result == UIDialog::kSelection1)
    {
        H2DTarget::ReleasePause(true);
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_NEIGHBORHOOD);
        AptViewer_CallFunction("O2T_GameSaveDone", NULL, NULL, 0, NULL);
    }
    else
    {
        Shutdown();
    }
}

void SVQTarget::OnQuitConfirmDialogClose(int result)
{
    if (result == UIDialog::kSelection1)
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
    }
    else
    {
        SpawnSaveQuitDialogBox(m_BackoutState);
        m_BackoutState = SVQState_End;
    }
}

void SVQTarget::OnDeathQuitConfirmDialogClose(int result)
{
    if (result == UIDialog::kSelection1)
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_MAINMENU);
    }
    else
    {
        Shutdown();
    }
}

void SVQTarget::OnSaveGameComplete(bool)
{
    AptViewer_CallFunction("O2T_GameSaveDone", NULL, NULL, 0, NULL);
    SpawnDialogsBegin();
}
