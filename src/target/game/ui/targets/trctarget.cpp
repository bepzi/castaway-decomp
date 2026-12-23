#include "target/game/ui/targets/trctarget.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "target/game/ui/targets/endgamecreditsmanager.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/camera.h"
#include "target/game/aptstring.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/caftarget.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/e_vec4.h"
#include "common/base/stdio/ea_printf.h"

#include <string.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

static const char* const TRC_loaded = "TRC_loaded";
char* TRC_buttonN_Table[TRCTarget::kNumButtons] = { "TRC_button0", "TRC_button1", "TRC_button2" };

TRCTarget::TRCTarget() : m_aptFilterId(0), m_ignoreFilterId(0)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &TRCTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &TRCTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &TRCTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &TRCTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "TRCTarget";
    UIObjectBaseInit();

    m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &TRCTarget::SelectionCallback);
    m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &TRCTarget::ZeroInputCallback);
    m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::DialogClosedCallback);

    m_dialogName = "TRCTarget";
    timeoutEnabled = 0;
    smallDialogFlag = 0;
    positioning = 3;
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand("TRC_exists");
    InstallGetVariableCommand("TRC_swf_boxWidth");
    InstallGetVariableCommand("TRC_swf_Type");
    InstallGetVariableCommand("TRC_swf_boxHeight1");
    InstallGetVariableCommand("TRC_swf_boxHeight2");
    InstallGetVariableCommand("TRC_swf_boxHeight3");

    InstallSetVariableCommand("TRC_ready");
    InstallSetVariableCommand("TRC_show_callback");
    InstallSetVariableCommand("TRC_hide_callback");
    InstallSetVariableCommand("TRC_DPAD_UP");
    InstallSetVariableCommand("TRC_DPAD_DOWN");
    InstallSetVariableCommand("TRC_X_BUTTON");
    InstallSetVariableCommand("TRC_SELECT_BUTTON");
    InstallSetVariableCommand("TRC_CANCEL_BUTTON");
    InstallSetVariableCommand(TRC_loaded);

    InstallGetLocalizableCommand("TRC_title_text");
    InstallGetLocalizableCommand("TRC_body_text");
    InstallGetLocalizableCommand("TRC_sel0");
    InstallGetLocalizableCommand("TRC_sel1");
    InstallGetLocalizableCommand("TRC_sel2");

    Install2DObject("TRC_icon", kShader_empty, 0);
    Install2DObject("TRC_icon_background", kShader_empty, 0);
    Install2DObject("TRC_picture", kShader_empty, 0);
    Install2DObject("TRC_background", kShader_waf_popup_bg_white2, 0);
}

TRCTarget::~TRCTarget()
{
    HideDialog();
    UIObjectBaseClean();
}

void TRCTarget::SelectionCallback(int) {}

void TRCTarget::ZeroInputCallback() {}

void TRCTarget::Update() {}

void TRCTarget::HideDialog()
{
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    m_dialogState = eTRCState_Unloading;
    if (pUISM->IsUIScreenUnloaded(UIScreenID_TRC))
    {
        return;
    }

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    pCtrl->RemoveFilter(m_ignoreFilterId);
    m_ignoreFilterId = 0;
    popAptButtonFilter(m_aptFilterId);
    m_aptFilterId = 0;

    pUISM->UnloadUIScreen(UIScreenID_TRC);
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "TRCTarget::HideDialog");

    if (_gd.m_pH2DTarget)
    {
        H2DTarget::ReleasePause(false);
    }
    if (_gd.m_pCAFTarget)
    {
        _gd.m_pCAFTarget->UnpauseClosingSequence();
    }
    SequenceManager::GetSingleton()->UnpauseSequence();

    if (_globals.m_pCameraDirector)
    {
        _globals.m_pCameraDirector->ForceDisableHud(false);
    }
    _pCtrlMan->ToggleDPD(true);
}

void TRCTarget::ShowCoreDialog(long)
{
    body = _globals.GetNewUIString("trc_controller_disconnect", NULL);
    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 0;
    SpawnDialog();
}

#if defined(EA_PLATFORM_REVOLUTION)
void TRCTarget::ShowExtensionDialog(_PADDataType type, long)
{
    if (type != PAD_DATA_TYPE_NUNCHUK)
    {
        return;
    }

    body = _globals.GetNewUIString("trc_nunchuck_disconnect", NULL);
    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 0;
    SpawnDialog();
}
#endif

void TRCTarget::ShowBatteryLowDialog(long)
{
    body = _globals.GetNewUIString("trc_low_battery", NULL);
    selection0 = _globals.GetNewUIString("ok", NULL);
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    SpawnDialog();
}

void TRCTarget::SpawnDialog()
{
    if (body.length() == 0)
    {
        body = (const unsigned short*)L"";
    }
    selection0.length();
    selection1.length();
    selection2.length();

    if (_gd.m_pH2DTarget)
    {
        H2DTarget::IncPause(false);
    }
    if (_gd.m_pCAFTarget)
    {
        _gd.m_pCAFTarget->PauseClosingSequence();
    }
    SequenceManager::GetSingleton()->PauseSequence();

    CalculateBackgroundSize();
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_TRC);
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "TRCTarget::SpawnDialog");
    UIAUDIO::Instance()->PlaySound(kSample_ui_warning_dialog);
    m_dialogState = eTRCState_Loading;

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    m_ignoreFilterId = pCtrl->AddFilter(E_BTN_ALL_MASK, "TRCDialogInputOnly", EController::kDefaultFilterPriority);
    m_aptFilterId = pushAptButtonFilterALL("TRCTarget");

    if (_globals.m_pCameraDirector)
    {
        _globals.m_pCameraDirector->ForceDisableHud(true);
    }
    _pCtrlMan->ToggleDPD(false);
}

char* TRCTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(128);
    retStr[0] = 0;

    if (strcmp("TRC_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
        m_TRCLoaded = true;
    }
    else if (varcmp("TRC_swf_Type", szVar))
    {
        Sprintf(retStr, "%d", 2);
    }
    else if (varcmp("TRC_swf_boxWidth", szVar))
    {
        Sprintf(retStr, "%d", 360);
    }
    else if (varcmp("TRC_swf_boxHeight1", szVar))
    {
        Sprintf(retStr, "%d", m_boxHeight + kBoxFrameHeight);
    }
    else if (varcmp("TRC_swf_boxHeight2", szVar))
    {
        Sprintf(retStr, "%d", m_titleHeight);
    }
    else if (varcmp("TRC_swf_boxHeight3", szVar))
    {
        Sprintf(retStr, "%d", m_bodyHeight);
    }

    strlen(retStr);
    return retStr;
}

unsigned short* TRCTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;

    if (strncmp("TRC_sel", szVar, 7) == 0)
    {
        int num = AtoI(szVar + 7);
        switch (num)
        {
            case kSelection0:
            default:
                ewcscpy(wideStr, selection0.c_str());
                break;
            case kSelection1:
                ewcscpy(wideStr, selection1.c_str());
                break;
            case kSelection2:
                ewcscpy(wideStr, selection2.c_str());
                break;
        }
    }
    else if (strcmp("TRC_body_text", szVar) == 0)
    {
        ewcscpy(wideStr, body.c_str());
    }
    else if (strcmp("TRC_title_text", szVar) == 0)
    {
        ewcscpy(wideStr, title.c_str());
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void TRCTarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp("TRC_X_BUTTON", szCommand) == 0)
    {
        if (m_dialogState == eTRCState_Visible && number_of_selections > 0)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_accept);
            HideDialog();
        }
    }
    else if (strcmp("TRC_SELECT_BUTTON", szCommand) == 0) {}
    else if (strcmp("TRC_CANCEL_BUTTON", szCommand) == 0) {}
    else if (strcmp("TRC_DPAD_UP", szCommand) == 0) {}
    else if (strcmp("TRC_DPAD_DOWN", szCommand) == 0) {}
    else if (strcmp(TRC_loaded, szCommand) == 0)
    {
        m_TRCFlashLoaded = true;
        SetupWidgets();
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("TRC");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Alpha(0);
        reflow.SubmitReflowBlock();

        reflow.OpenTweenBlock("TRC", 175, 0, "TRC_show_callback");
        reflow.Tween_Alpha(255);
        reflow.SubmitTweenBlock();
        m_tweenActive = true;
    }
    else if (varcmp("TRC_ready", szCommand)) {}
    else if (strcmp("TRC_show_callback", szCommand) == 0)
    {
        UIScreenManager* pUISM = _globals.m_pUIScreenManager;
        m_dialogState = eTRCState_None;
        if (!pUISM->IsUIScreenUnloaded(UIScreenID_TRC))
        {
            m_dialogState = eTRCState_Visible;
        }
    }
    else if (strcmp("TRC_hide_callback", szCommand) == 0)
    {
        m_tweenActive = false;
        HideDialog();
    }
}

void TRCTarget::CalculateBackgroundSize()
{
    EVec2 vTLdummy(0.0f, 0.0f);
    m_vBackdropPos = EVec2(320, 224);
    m_vBodyBox = EVec2(280.0f, 200.0f);
    m_maxOptionWidth = CalculateMaxOptionWidth();
    m_vBodyPos = EVec2(m_vBackdropPos.x - m_vBodyBox.x / 2.0f, m_vBackdropPos.y - m_vBodyBox.y / 2.0f);
    m_vIconPos = EVec2(m_vBodyPos.x - 32.0f, 32.0f + m_vBodyPos.y);
    m_vPictureSize = EVec2(0.0f, 0.0f);

    EVec2 bodyTextSize = GetOptionTextSize(body.c_str(), vTLdummy, m_vBodyBox);
    float backdropHeight = bodyTextSize.y;
    m_vBodyBox.y = backdropHeight;

    if (title.length() != 0)
    {
        EVec2 titleTextSize = GetOptionTextSize(title.c_str(), vTLdummy, m_vBodyBox);
        m_titleHeight = (int)(24.0f + titleTextSize.y);
        backdropHeight += (float)(int)(4.0f + m_titleHeight);
        m_vBodyPos.y += (float)(int)(4.0f + m_titleHeight);
    }
    else
    {
        m_titleHeight = 0;
    }

    if (number_of_selections > 0)
    {
        backdropHeight += 22.0f + 30.0f * number_of_selections;
    }

    m_boxHeight = (unsigned int)(24.0f + backdropHeight);
    m_bodyHeight = (int)(24.0f + m_vBodyBox.y);
}

float TRCTarget::CalculateMaxOptionWidth()
{
    float optionWidth = 32.0f;
    EVec2 size(0.0f);
    EVec2 vTLdummy(0.0f, 0.0f);
    EVec2 vBRdummy((float)SCREEN_WIDTH, 488.0f);

    size = GetOptionTextSize(selection0.c_str(), vTLdummy, vBRdummy);
    if (size.x > optionWidth)
    {
        optionWidth = size.x;
    }

    size = GetOptionTextSize(selection1.c_str(), vTLdummy, vBRdummy);
    if (size.x > optionWidth)
    {
        optionWidth = size.x;
    }

    size = GetOptionTextSize(selection2.c_str(), vTLdummy, vBRdummy);
    if (size.x > optionWidth)
    {
        optionWidth = size.x;
    }

    optionWidth += 64.0f;
    if (optionWidth > 320.0f)
    {
        optionWidth = 320.0f;
    }
    return optionWidth;
}

EVec2 TRCTarget::GetOptionTextSize(unsigned short* text, EVec2 vTL, EVec2 vBR)
{
    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    paragraph.Build(vTL, vBR, 12.0f, vColor, AptStringAlignment_Left, text);
    EVec2 ret;
    ret.x = paragraph.GetPrintWidth();
    ret.y = paragraph.GetParagraphHeight();
    return ret;
}

void TRCTarget::SetupWidgets()
{
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("TRC_swf_container");
    reflow.Reflow_X(140);
    reflow.Reflow_Y(224 - ((m_boxHeight + kBoxFrameHeight) >> 1));

    for (int i = 0; i < kNumButtons; i++)
    {
        reflow.Reflow_Id(TRC_buttonN_Table[i]);
        if (number_of_selections > i)
        {
            reflow.Reflow_Visibility(true);
        }
        else
        {
            reflow.Reflow_Visibility(false);
        }
    }

    float titleY = 12.0f + (224 - (m_boxHeight >> 1));
    reflow.Reflow_Id("TRC_title");
    reflow.Reflow_X((unsigned int)m_vBodyPos.x + 32);
    reflow.Reflow_Y((unsigned int)titleY);
    reflow.Reflow_W(280);

    if (title.length() != 0)
    {
        m_vBodyPos.y = 4.0f + (titleY + m_titleHeight);
    }
    else
    {
        m_vBodyPos.y = titleY;
    }

    reflow.Reflow_Id("TRC_picture");
    reflow.Reflow_X((unsigned int)(m_vBodyPos.x + m_vPictureSize.x / 2.0));
    reflow.Reflow_Y((unsigned int)(m_vBodyPos.y + m_vPictureSize.y / 2.0));
    reflow.Reflow_W(m_vPictureSize.x);
    reflow.Reflow_H(m_vPictureSize.y);

    reflow.Reflow_Id("TRC_icon");
    reflow.Reflow_X((unsigned int)(m_vBodyPos.x - 4.0f));
    reflow.Reflow_Y((unsigned int)(8.0f + titleY));
    reflow.Reflow_Id("TRC_icon_background");
    reflow.Reflow_X((unsigned int)m_vBodyPos.x);
    reflow.Reflow_Y((unsigned int)(16.0f + titleY));

    reflow.Reflow_Id("TRC_body");
    if (m_vPictureSize.x > 0.0f)
    {
        reflow.Reflow_X((unsigned int)(8.0f + (m_vBodyPos.x + m_vPictureSize.x)));
    }
    else
    {
        reflow.Reflow_X((unsigned int)m_vBodyPos.x);
    }
    reflow.Reflow_Y((unsigned int)m_vBodyPos.y);
    reflow.Reflow_W((unsigned int)m_vBodyBox.x);

    if (number_of_selections > 0)
    {
        float optionsY;
        if (m_vPictureSize.y > m_vBodyBox.y)
        {
            optionsY = 16.0f + (m_vBodyPos.y + m_vPictureSize.y);
        }
        else
        {
            optionsY = 16.0f + (m_vBodyPos.y + m_vBodyBox.y);
        }

        reflow.Reflow_Id("TRC_options");
        reflow.Reflow_X((unsigned int)(28.0f + ((m_vBackdropPos.x - 160.0f) - 32.0f)));
        reflow.Reflow_Y((unsigned int)optionsY);

        for (int i = 0; i < kNumButtons; i++)
        {
            reflow.Reflow_Id(TRC_buttonN_Table[i]);
            if (i == 0 && i < number_of_selections)
            {
                reflow.Reflow_Action("Select");
            }
            else
            {
                reflow.Reflow_Action("Unselect");
            }
        }

        for (int i = 0; i < number_of_selections; i++)
        {
            reflow.Reflow_Id(TRC_buttonN_Table[i]);
            reflow.Reflow_W((unsigned int)m_maxOptionWidth);
            reflow.Reflow_X(164 - (int)m_maxOptionWidth / 2);
        }
    }

    reflow.SubmitReflowBlock();
}

#if defined(EA_PLATFORM_REVOLUTION)
void TRCTarget::HideDialog(_PADDataType, long) { HideDialog(); }
#endif
