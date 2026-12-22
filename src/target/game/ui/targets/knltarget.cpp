#include "target/game/ui/targets/knltarget.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/wstringutil.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/object.h"
#include "common/base/core/wcharutil.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

int KNLTarget::m_sMaximumKennelDays = 14;
int KNLTarget::m_sCostPerKennelDay = 50;
int KNLTarget::m_sUserEnteredDays;

KNLTarget::KNLTarget()
    : m_KNLLoaded(false)
    , m_KNLActive(false)
    , m_KNLActiveNext(false)
    , m_tweenActive(false)
    , m_ControllerFilterID(0)
    , m_DaysToDitchPet(0)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)0, *this, &KNLTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)0, *this, &KNLTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)0, *this, &KNLTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)0, *this, &KNLTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)0, *this, &UIObjectBase::Draw);
    m_className = "KNLTarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand("KNL_exists");
    InstallGetVariableCommand("KNL_swf_boxWidth");
    InstallGetVariableCommand("KNL_swf_Type");
    InstallGetVariableCommand("KNL_swf_boxHeight1");
    InstallGetVariableCommand("KNL_swf_boxHeight2");
    InstallGetVariableCommand("KNL_swf_boxHeight3");

    InstallSetVariableCommand("KNL_ready");
    InstallSetVariableCommand("KNL_loaded");
    InstallSetVariableCommand("show_callback_KNL");
    InstallSetVariableCommand("hide_callback_KNL");
    InstallSetVariableCommand("KNL_DPAD_UP");
    InstallSetVariableCommand("KNL_DPAD_DOWN");
    InstallSetVariableCommand("KNL_DPAD_RIGHT");
    InstallSetVariableCommand("KNL_DPAD_LEFT");
    InstallSetVariableCommand("KNL_X");
    InstallSetVariableCommand("KNL_CANCEL");

    InstallGetLocalizableCommand("KNL_DitchDays");
    InstallGetLocalizableCommand("KNL_Simoleons");

    Install2DObject("KNL_Icon", kShader_store_kennel, 0);
    Install2DObject("KNL_SimoleonsIcon", kShader_pet_points, 0);
    Install2DObject("KNL_DitchDaysIcon", kShader_icon_date, 0);

    InstallAudio("KNL_SELECT_SOUND", kSample_ui_select);
    InstallAudio("KNL_DOWN_SOUND", kSample_ui_open);
    InstallAudio("KNL_UP_SOUND", kSample_ui_browse);
    InstallAudio("KNL_ERROR_SOUND", kSample_ui_error);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_PetKennelDialog);
    ShowKNLMenu();
    UpdateSelectionState(KNL_ADJUSTING);
    m_sUserEnteredDays = 0;
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "Pet Kennel Init (KNLTarget::KNLTarget)");
}

KNLTarget::~KNLTarget()
{
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_PetKennelDialog);
    UIObjectBaseClean();
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "Pet Kennel Exit (KNLTarget::~KNLTarget)");
}

void KNLTarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp("KNL_ready", szCommand) == 0)
    {
        UpdateSwfArrowState(KNL_ARROW_READY, KNL_ARROW_READY, true);
    }
    else if (strcmp("KNL_loaded", szCommand) == 0)
    {
        m_KNLLoaded = true;
    }
    else if (strcmp("show_callback_KNL", szCommand) == 0)
    {
        m_tweenActive = false;
    }
    else if (strcmp("hide_callback_KNL", szCommand) == 0)
    {
        m_tweenActive = false;
        m_reflow.ResetVisibility("KNL", false);
        if (m_sUserEnteredDays > 0)
        {
            cXObject::SetOverrideDialogReturnCode(kTrueComplete);
        }
        else
        {
            cXObject::SetOverrideDialogReturnCode(kFalseComplete);
        }
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_HUD);
    }
    else if (strcmp(szCommand, "KNL_DPAD_UP") == 0)
    {
        OnDpadUp();
    }
    else if (strcmp(szCommand, "KNL_DPAD_DOWN") == 0)
    {
        OnDpadDown();
    }
    else if (strcmp(szCommand, "KNL_DPAD_LEFT") == 0)
    {
        OnDpadLeft();
    }
    else if (strcmp(szCommand, "KNL_DPAD_RIGHT") == 0)
    {
        OnDpadRight();
    }
    else if (strcmp(szCommand, "KNL_X") == 0)
    {
        OnSelect();
    }
    else if (strcmp(szCommand, "KNL_CANCEL") == 0)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
        HideKNLMenu();
    }
}

char* KNLTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    retStr[0] = 0;

    if (strcmp("KNL_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }
    else if (UIObjectBase::varcmp("KNL_swf_Type", szVar))
    {
        Sprintf(retStr, "%i", 2);
    }
    else if (UIObjectBase::varcmp("KNL_swf_boxWidth", szVar))
    {
        Sprintf(retStr, "%i", 448);
    }
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight1", szVar))
    {
        Sprintf(retStr, "%i", 384);
    }
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight2", szVar))
    {
        Sprintf(retStr, "%i", 40);
    }
    else if (UIObjectBase::varcmp("KNL_swf_boxHeight3", szVar))
    {
        Sprintf(retStr, "%i", 128);
    }

    strlen(retStr);
    return retStr;
}

unsigned short* KNLTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;

    if (UIObjectBase::varcmp("KNL_Simoleons", szVar))
    {
        UIObjectBase::makeMoneyString(PetPointsToSpend(), wideStr, false);
    }
    else if (UIObjectBase::varcmp("KNL_DitchDays", szVar))
    {
        UIObjectBase::makeMoneyString(m_DaysToDitchPet, wideStr, false);
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void KNLTarget::Update()
{
    if (!m_tweenActive && m_KNLLoaded)
    {
        if (m_KNLActiveNext && !m_KNLActive)
        {
            ShowKNLMenu_Begin();
        }
        else if (!m_KNLActiveNext && m_KNLActive)
        {
            HideKNLMenu_Begin();
        }
    }

    m_InputSpinner.Update(m_ControllerFilterID);
    if (m_SelectionState == KNL_ADJUSTING && m_InputSpinner.GetFramesPressed() == 0)
    {
        UpdateSwfArrowState(KNL_ARROW_READY, KNL_ARROW_READY, true);
    }
}

bool KNLTarget::OnDpadUp()
{
    if (!m_KNLActive)
    {
        return false;
    }

    if (m_SelectionState > KNL_ADJUSTING)
    {
        UpdateSelectionState(m_SelectionState - 1);
    }
    return true;
}

bool KNLTarget::OnDpadDown()
{
    if (!m_KNLActive)
    {
        return false;
    }

    if (m_SelectionState < KNL_DONE)
    {
        UpdateSelectionState(m_SelectionState + 1);
    }
    return true;
}

bool KNLTarget::OnDpadLeft()
{
    if (!m_KNLActive)
    {
        return false;
    }

    if (m_SelectionState == KNL_ADJUSTING)
    {
        UpdateSwfArrowState(KNL_ARROW_HIT, KNL_ARROW_READY, true);
        m_DaysToDitchPet -= m_InputSpinner.GetFramesPressed() / 2 + 1;
        if (m_DaysToDitchPet < 0)
        {
            m_DaysToDitchPet = 0;
        }
        m_InputSpinner.NotifyInputHappened();
        CapDitchAmount();
        RefreshLocalizables();
    }
    return true;
}

bool KNLTarget::OnDpadRight()
{
    if (!m_KNLActive)
    {
        return false;
    }

    if (m_SelectionState == KNL_ADJUSTING)
    {
        UpdateSwfArrowState(KNL_ARROW_READY, KNL_ARROW_HIT, true);
        m_DaysToDitchPet += m_InputSpinner.GetFramesPressed() / 2 + 1;
        m_InputSpinner.NotifyInputHappened();
        CapDitchAmount();
        RefreshLocalizables();
    }
    return false;
}

void KNLTarget::RefreshLocalizables()
{
    StackString2<256> strMoney;
    GetMoneyString(GetSimPetPoints(), strMoney, kMoneyStringWithSymbol);
    UIDB::UIDBSetString("simoleons", strMoney.c_str());

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("KNL_Simoleons");
    m_reflow.Reflow_FontSizeOverride(kFontSize);
    m_reflow.Reflow_Id("KNL_DitchDaysResultText");
    m_reflow.Reflow_FontSizeOverride(kFontSize);
    m_reflow.SubmitReflowBlock();
}

void KNLTarget::CapDitchAmount()
{
    int days = m_DaysToDitchPet;
    if (days < 0)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
        m_DaysToDitchPet = 0;
    }
    else if (days * m_sCostPerKennelDay > GetSimPetPoints())
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
        m_DaysToDitchPet = GetSimPetPoints() / m_sCostPerKennelDay;
    }
    else if (days > m_sMaximumKennelDays)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
        m_DaysToDitchPet = m_sMaximumKennelDays;
    }
    else
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
    }
}

int KNLTarget::PetPointsToSpend() { return m_DaysToDitchPet * m_sCostPerKennelDay; }

bool KNLTarget::OnSelect()
{
    if (!m_KNLActive)
    {
        return false;
    }

    switch (m_SelectionState)
    {
        case KNL_ADJUSTING:
            break;
        case KNL_BOARD:
            if (m_DaysToDitchPet == 0)
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            }
            else
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_accept);
                HideKNLMenu();
            }
            break;
        case KNL_DONE:
            UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
            HideKNLMenu();
            break;
        case KNL_COUNT:
            break;
    }
    return true;
}

void KNLTarget::ShowKNLMenu() { m_KNLActiveNext = true; }

void KNLTarget::ShowKNLMenu_Begin()
{
    UIAUDIO::Instance()->PlaySound(kSample_ui_warning_dialog);
    m_ControllerFilterID = pushAptButtonFilterALL("KNLTarget");

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("KNL");
    m_reflow.Reflow_Visibility(true);
    m_reflow.Reflow_Alpha(0);
    m_reflow.SubmitReflowBlock();

    m_reflow.OpenTweenBlock("KNL", kFadeDurationMS, 0, "show_callback_KNL");
    m_reflow.Tween_Alpha(255);
    m_reflow.SubmitTweenBlock();

    m_tweenActive = true;
    m_KNLActive = true;
}

void KNLTarget::HideKNLMenu() { m_KNLActiveNext = false; }

void KNLTarget::HideKNLMenu_Begin()
{
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("KNL");
    m_reflow.Reflow_Alpha(255);
    m_reflow.SubmitReflowBlock();

    m_reflow.OpenTweenBlock("KNL", kFadeDurationMS, 0, "hide_callback_KNL");
    m_reflow.Tween_Alpha(0);
    m_reflow.SubmitTweenBlock();

    m_tweenActive = true;
    m_KNLActive = false;
}

void KNLTarget::UpdateSelectionState(int newState)
{
    UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
    m_SelectionState = (KNLSelectionState)newState;

    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("KNL_SimoleonsSelection");
    m_reflow.Reflow_Visibility(m_SelectionState == KNL_ADJUSTING);
    m_reflow.Reflow_Id("KNL_button_OK");
    m_reflow.Reflow_Action(m_SelectionState == KNL_BOARD ? "Select" : "Unselect");
    m_reflow.Reflow_Id("KNL_button_Cancel");
    m_reflow.Reflow_Action(m_SelectionState == KNL_DONE ? "Select" : "Unselect");

    if (m_SelectionState == KNL_ADJUSTING)
    {
        UpdateSwfArrowState(KNL_ARROW_READY, KNL_ARROW_READY, false);
    }
    else
    {
        UpdateSwfArrowState(KNL_ARROW_DISABLED, KNL_ARROW_DISABLED, false);
    }
    m_reflow.SubmitReflowBlock();
}

void KNLTarget::UpdateSwfArrowState(KNLTarget::KNLArrowState leftState,
                                    KNLTarget::KNLArrowState rightState,
                                    bool openReflow)
{
    if (openReflow)
    {
        m_reflow.OpenReflowBlock();
    }

    m_reflow.Reflow_Id("KNL_Minus");
    switch (leftState)
    {
        case KNL_ARROW_DISABLED:
            m_reflow.Reflow_SwfAnimation("off");
            break;
        case KNL_ARROW_READY:
            m_reflow.Reflow_SwfAnimation("up");
            break;
        case KNL_ARROW_HIT:
            m_reflow.Reflow_SwfAnimation("down");
            break;
    }

    m_reflow.Reflow_Id("KNL_Plus");
    switch (rightState)
    {
        case KNL_ARROW_DISABLED:
            m_reflow.Reflow_SwfAnimation("off");
            break;
        case KNL_ARROW_READY:
            m_reflow.Reflow_SwfAnimation("up");
            break;
        case KNL_ARROW_HIT:
            m_reflow.Reflow_SwfAnimation("down");
            break;
    }

    if (openReflow)
    {
        m_reflow.SubmitReflowBlock();
    }
}

int KNLTarget::GetCostPerDay() { return KNLTarget::m_sCostPerKennelDay; }
