#include "target/game/ui/targets/ppctarget.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/wstringutil.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

PPCTarget::PPCTarget()
    : m_PPCLoaded(false)
    , m_PPCActive(false)
    , m_PPCActiveNext(false)
    , m_tweenActive(false)
    , m_PPCAllowCancel(false)
    , m_ControllerFilterID(0)
    , m_PetPointsToConvert(0)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &PPCTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &PPCTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &PPCTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &PPCTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "PPCTarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand("PPC_exists");
    InstallGetVariableCommand("PPC_swf_boxWidth");
    InstallGetVariableCommand("PPC_swf_Type");
    InstallGetVariableCommand("PPC_swf_boxHeight1");
    InstallGetVariableCommand("PPC_swf_boxHeight2");
    InstallGetVariableCommand("PPC_swf_boxHeight3");

    InstallSetVariableCommand("PPC_ready");
    InstallSetVariableCommand("PPC_loaded");
    InstallSetVariableCommand("show_callback_PPC");
    InstallSetVariableCommand("hide_callback_PPC");
    InstallSetVariableCommand("PPC_DPAD_UP");
    InstallSetVariableCommand("PPC_DPAD_DOWN");
    InstallSetVariableCommand("PPC_DPAD_RIGHT");
    InstallSetVariableCommand("PPC_DPAD_LEFT");
    InstallSetVariableCommand("PPC_X");
    InstallSetVariableCommand("PPC_CANCEL");

    InstallGetLocalizableCommand("PPC_Simoleons");
    InstallGetLocalizableCommand("PPC_Petpoints");

    Install2DObject("PPC_Taxi", kShader_atmpawsimoleon, 0);
    Install2DObject("PPC_SimoleonsIcon", kShader_simoleon_atm, 0);
    Install2DObject("PPC_PetPointsIcon", kShader_pet_points, 0);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_PetPointsConversionDialog);
    ShowPPCMenu();
    UpdateSelectionState(PPC_ADJUSTING);

    StackString2<256> strMoney;
    GetMoneyString(GetSimulatorFunds(), strMoney, kMoneyStringWithSymbol);
    UIDB::UIDBSetString("simoleons", strMoney.c_str());
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "ATM Init (PPCTarget::PPCTarget)");
}

PPCTarget::~PPCTarget()
{
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_PetPointsConversionDialog);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "ATM Exit (PPCTarget::~PPCTarget)");
}

void PPCTarget::SetVariable(const char* szCommand, const char* szValue)
{
    if (!strcmp("PPC_ready", szCommand))
    {
        UpdateSwfArrowState(PPC_ARROW_READY, PPC_ARROW_READY, true);
    }
    else if (!strcmp("PPC_loaded", szCommand))
    {
        m_PPCLoaded = true;
    }
    else if (!strcmp("show_callback_PPC", szCommand))
    {
        m_tweenActive = false;
        m_PPCAllowCancel = true;
    }
    else if (!strcmp("hide_callback_PPC", szCommand))
    {
        m_tweenActive = false;
        m_reflow.ResetVisibility("PPC", false);
        cXObject::SetOverrideDialogReturnCode(kFalseComplete);
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
    }
    else if (!strcmp(szCommand, "PPC_DPAD_UP"))
    {
        OnDpadUp();
    }
    else if (!strcmp(szCommand, "PPC_DPAD_DOWN"))
    {
        OnDpadDown();
    }
    else if (!strcmp(szCommand, "PPC_DPAD_LEFT"))
    {
        OnDpadLeft();
    }
    else if (!strcmp(szCommand, "PPC_DPAD_RIGHT"))
    {
        OnDpadRight();
    }
    else if (!strcmp(szCommand, "PPC_X"))
    {
        OnSelect();
    }
    else if (!strcmp(szCommand, "PPC_CANCEL"))
    {
        if (m_PPCAllowCancel)
        {
            HidePPCMenu();
        }
    }
}

char* PPCTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    retStr[0] = 0;

    if (!strcmp("PPC_exists", szVar))
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp("PPC_swf_Type", szVar))
    {
        Sprintf(retStr, "%i", 2);
    }
    else if (UIObjectBase::varcmp("PPC_swf_boxWidth", szVar))
    {
        Sprintf(retStr, "%i", 448);
    }
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight1", szVar))
    {
        Sprintf(retStr, "%i", 384);
    }
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight2", szVar))
    {
        Sprintf(retStr, "%i", 40);
    }
    else if (UIObjectBase::varcmp("PPC_swf_boxHeight3", szVar))
    {
        Sprintf(retStr, "%i", 128);
    }

    strlen(retStr);
    return retStr;
}

unsigned short* PPCTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;

    if (UIObjectBase::varcmp("PPC_Simoleons", szVar))
    {
        UIObjectBase::makeMoneyString(SimoleonsToConvert(), wideStr, false);
    }
    else if (UIObjectBase::varcmp("PPC_Petpoints", szVar))
    {
        UIObjectBase::makeMoneyString(m_PetPointsToConvert, wideStr, false);
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void PPCTarget::Update()
{
    if (!m_tweenActive && m_PPCLoaded)
    {
        if (m_PPCActiveNext && !m_PPCActive)
        {
            ShowPPCMenu_Begin();
        }
        if (!m_PPCActiveNext && m_PPCActive)
        {
            HidePPCMenu_Begin();
        }
    }

    m_InputSpinner.Update(m_ControllerFilterID);
    if (m_SelectionState == PPC_ADJUSTING && m_InputSpinner.GetFramesPressed() == 0)
    {
        UpdateSwfArrowState(PPC_ARROW_READY, PPC_ARROW_READY, true);
    }
}

bool PPCTarget::OnDpadUp()
{
    if (!m_PPCActive)
    {
        return false;
    }
    if (m_SelectionState > PPC_ADJUSTING)
    {
        UpdateSelectionState(m_SelectionState - 1);
    }
    return true;
}

bool PPCTarget::OnDpadDown()
{
    if (!m_PPCActive)
    {
        return false;
    }
    if (m_SelectionState < PPC_DONE)
    {
        UpdateSelectionState(m_SelectionState + 1);
    }
    return true;
}

bool PPCTarget::OnDpadLeft()
{
    if (!m_PPCActive)
    {
        return false;
    }

    if (m_SelectionState == PPC_ADJUSTING)
    {
        UpdateSwfArrowState(PPC_ARROW_HIT, PPC_ARROW_READY, true);
        m_PetPointsToConvert -= m_InputSpinner.GetFramesPressed() / 2 + 1;
        m_InputSpinner.NotifyInputHappened();
        CapConversionAmount();
        RefreshLocalizables();
    }

    return true;
}

bool PPCTarget::OnDpadRight()
{
    if (!m_PPCActive)
    {
        return false;
    }

    if (m_SelectionState == PPC_ADJUSTING)
    {
        UpdateSwfArrowState(PPC_ARROW_READY, PPC_ARROW_HIT, true);
        int numFramesPressed = m_InputSpinner.GetFramesPressed();
        m_PetPointsToConvert += (int)(1.01f + 0.5f * numFramesPressed + 0.1f * numFramesPressed * numFramesPressed);
        m_InputSpinner.NotifyInputHappened();
        CapConversionAmount();
        RefreshLocalizables();
    }

    return false;
}

void PPCTarget::RefreshLocalizables()
{
    StackString2<256> strMoney;
    GetMoneyString(GetSimulatorFunds(), strMoney, kMoneyStringWithSymbol);
    UIDB::UIDBSetString("simoleons", strMoney.c_str());

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("PPC_Simoleons");
    m_reflow.Reflow_FontSizeOverride(12);
    m_reflow.Reflow_Id("PPC_PetpointsResultText");
    m_reflow.Reflow_FontSizeOverride(12);
    m_reflow.Reflow_Id("PPCPlayerMoney");
    m_reflow.Reflow_FontSizeOverride(12);
    m_reflow.SubmitReflowBlock();
}

void PPCTarget::CapConversionAmount()
{
    int funds = GetSimulatorFunds();
    if (SimoleonsToConvert() > funds)
    {
        m_PetPointsToConvert = GetSimulatorFunds() / UISimulatorSupport::GetSimoleonsPerPetPoint();
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
    }
    else if (m_PetPointsToConvert < 0)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
        m_PetPointsToConvert = 0;
    }
    else
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
    }
}

int PPCTarget::SimoleonsToConvert() { return m_PetPointsToConvert * UISimulatorSupport::GetSimoleonsPerPetPoint(); }

bool PPCTarget::OnSelect()
{
    if (!m_PPCActive)
    {
        return false;
    }

    switch (m_SelectionState)
    {
        case PPC_ADJUSTING:
            break;
        case PPC_CONVERT:
            UIAUDIO::Instance()->PlaySound(kSample_ui_accept);
            HidePPCMenu();
            CommitTransaction();
            break;
        case PPC_DONE:
            m_PetPointsToConvert = 0;
            UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
            HidePPCMenu();
            break;
        case PPC_COUNT:
            break;
    }

    return true;
}

void PPCTarget::CommitTransaction()
{
    if (m_PetPointsToConvert <= 0)
    {
        return;
    }
    UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
    int simFunds = GetSimulatorFunds();
    SetSimulatorFunds(simFunds - SimoleonsToConvert());
    CapConversionAmount();
    RefreshLocalizables();
}

void PPCTarget::ShowPPCMenu() { m_PPCActiveNext = true; }

void PPCTarget::ShowPPCMenu_Begin()
{
    UIAUDIO::Instance()->PlaySound(kSample_ui_warning_dialog);
    m_ControllerFilterID = UIObjectBase::pushAptButtonFilterALL("PPCTarget");

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("PPC");
    m_reflow.Reflow_Visibility(true);
    m_reflow.Reflow_Alpha(0);
    m_reflow.SubmitReflowBlock();

    m_reflow.OpenTweenBlock("PPC", 250, 0, "show_callback_PPC");
    m_reflow.Tween_Alpha(255);
    m_reflow.SubmitTweenBlock();
    m_tweenActive = true;
    m_PPCActive = true;
}

void PPCTarget::HidePPCMenu() { m_PPCActiveNext = false; }

void PPCTarget::HidePPCMenu_Begin()
{
    if (m_ControllerFilterID != 0)
    {
        UIObjectBase::popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("PPC");
    m_reflow.Reflow_Alpha(255);
    m_reflow.SubmitReflowBlock();

    m_reflow.OpenTweenBlock("PPC", 250, 0, "hide_callback_PPC");
    m_reflow.Tween_Alpha(0);
    m_reflow.SubmitTweenBlock();
    m_tweenActive = true;
    m_PPCActive = false;
}

void PPCTarget::UpdateSelectionState(int newState)
{
    UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
    m_SelectionState = (PPCSelectionState)newState;

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("PPC_SimoleonsSelection");
    m_reflow.Reflow_Visibility(m_SelectionState == PPC_ADJUSTING);
    m_reflow.Reflow_Id("PPC_button_OK");
    m_reflow.Reflow_Action(m_SelectionState == PPC_CONVERT ? "Select" : "Unselect");
    m_reflow.Reflow_Id("PPC_button_Cancel");
    m_reflow.Reflow_Action(m_SelectionState == PPC_DONE ? "Select" : "Unselect");

    if (m_SelectionState == PPC_ADJUSTING)
    {
        UpdateSwfArrowState(PPC_ARROW_READY, PPC_ARROW_READY, false);
    }
    else
    {
        UpdateSwfArrowState(PPC_ARROW_DISABLED, PPC_ARROW_DISABLED, false);
    }
    m_reflow.SubmitReflowBlock();
}

void PPCTarget::UpdateSwfArrowState(PPCTarget::PPCArrowState leftState,
                                    PPCTarget::PPCArrowState rightState,
                                    bool openReflow)
{
    if (openReflow)
    {
        m_reflow.OpenReflowBlock();
    }

    m_reflow.Reflow_Id("PPC_Minus");
    switch (leftState)
    {
        case PPC_ARROW_DISABLED:
            m_reflow.Reflow_SwfAnimation("off");
            break;
        case PPC_ARROW_READY:
            m_reflow.Reflow_SwfAnimation("up");
            break;
        case PPC_ARROW_HIT:
            m_reflow.Reflow_SwfAnimation("down");
            break;
    }

    m_reflow.Reflow_Id("PPC_Plus");
    switch (rightState)
    {
        case PPC_ARROW_DISABLED:
            m_reflow.Reflow_SwfAnimation("off");
            break;
        case PPC_ARROW_READY:
            m_reflow.Reflow_SwfAnimation("up");
            break;
        case PPC_ARROW_HIT:
            m_reflow.Reflow_SwfAnimation("down");
            break;
    }

    if (openReflow)
    {
        m_reflow.SubmitReflowBlock();
    }
}
