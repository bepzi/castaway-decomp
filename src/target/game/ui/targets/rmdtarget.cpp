#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include <EASTL/functional.h>

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/ui/core/uibase.h"

#include "target/game/ui/targets/rmdtarget.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/aptstring.h"
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec4.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/gamedata.h"
#include "target/game/aptauxpceorgl.h"
#include <string.h>
#include "target/game/assets/models.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "target/game/assets/characters.h"
#include "target/game/assets/animations.h"

static const char* const RMD_exists = "RMD_exists";
static const char* const RMD_SELECT_BUTTON = "RMD_SELECT_BUTTON";
static const char* const show_tween_RMD = "show_tween_RMD";
static const char* const hide_tween_RMD = "hide_tween_RMD";
static const char* const RMD_title = "RMD_title";
static const char* const RMD_btn_text = "RMD_btn_text";
static const char* const RMD_model = "RMD_model";
static const char* const RMD_bg = "RMD_bg";
static const char* const RMD_title_A1 = "RMD_title_A1";
static const char* const RMD_title_A2 = "RMD_title_A2";
static const char* const RMD_title_A3 = "RMD_title_A3";
static const char* const RMD_btn_A1 = "RMD_btn_A1";
static const char* const RMD_btn_A2 = "RMD_btn_A2";
static const char* const RMD_btn_A3 = "RMD_btn_A3";
static char* const RMD_Title_Strings[6] = { "reward_reciple_title", "reward_fashion_title", "reward_location_title",
                                            "reward_congrats_1",    "reward_congrats_1",    "reward_object_title" };
static char* const RMD_Button_Strings[6] = { "reward_recipe",     "reward_fashion",    "reward_location",
                                             "reward_congrats_1", "reward_congrats_1", "reward_object" };
static unsigned int RMD_Audio_Samples[6] = { kSample_sting_unlock_gold,  kSample_sting_unlock_catalog,
                                             kSample_sting_unlock_plat,  kSample_sting_unlock_job,
                                             kSample_sting_large_reward, kSample_sting_unlock_catalog };
struct rmdModelInfo_s
{
    unsigned int modelId;
    unsigned int charId;
    unsigned int animId;
};
static rmdModelInfo_s RMD_Model_Ids[6] = { { kModel_unlock_social, kCharacter_unlock_social, kAnimation_unlock_social },
                                           { kModel_unlock_skin_upperbody, kCharacter_unlock_skin_upperbody,
                                             kAnimation_unlock_skin_upperbody },
                                           { kModel_unlock_lot, kCharacter_unlock_lot, kAnimation_unlock_lot },
                                           { kModel_unlock_lot, kCharacter_unlock_lot, kAnimation_unlock_lot },
                                           { kModel_unlock_lot, kCharacter_unlock_lot, kAnimation_unlock_lot },
                                           { kModel_unlock_money, kCharacter_unlock_money, kAnimation_unlock_money } };

RMDTarget::RMDTarget(int type, int goalIndex) : m_RMDLoaded(false), m_rmdState(eState_Default)
{
    m_type = type;
    m_goalIndex = goalIndex;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &RMDTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &RMDTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &RMDTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &RMDTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "RMDTarget";
    UIObjectBaseInit();
    m_controllerFilterID = 0;
    m_controllerFilterID = pushAptButtonFilterALL("RMDTarget");
    removeCmdFromAptButtonFilter(m_controllerFilterID, ECTRL_CMD_PAUSE);
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand(RMD_exists);
    InstallSetVariableCommand(RMD_SELECT_BUTTON);
    InstallSetVariableCommand(hide_tween_RMD);
    InstallSetVariableCommand(show_tween_RMD);
    InstallGetLocalizableCommand(RMD_btn_text);
    InstallGetLocalizableCommand(RMD_title);
    Install2DObject(RMD_bg, kShader_rmd_base, 0);
    Install2DObject(RMD_title_A1, kShader_rmd_button_left, 0);
    Install2DObject(RMD_title_A2, kShader_rmd_button_center, 0);
    Install2DObject(RMD_title_A3, kShader_rmd_button_right, 0);
    Install2DObject(RMD_btn_A1, kShader_rmd_button_left, 0);
    Install2DObject(RMD_btn_A2, kShader_rmd_button_center, 0);
    Install2DObject(RMD_btn_A3, kShader_rmd_button_right, 0);
    m_title = (const unsigned short*)_globals.GetNewUIString(RMD_Title_Strings[type], NULL);
    m_buttonText = (const unsigned short*)_globals.GetNewUIString(RMD_Button_Strings[type], NULL);
    unsigned int typeId = type;
    Install3DObject(RMD_model, RMD_Model_Ids[typeId].modelId, RMD_Model_Ids[typeId].charId,
                    RMD_Model_Ids[typeId].animId, 0);
    m_nDialogTimer = 60.0f;
    if (_globals.Cheats.m_debugEnableModalDialogTimeout)
    {
        m_nDialogTimer = 1.0f;
    }
    m_timeoutOccured = false;
    H2DTarget::IncPause(false);
    m_pausedSimulator = true;
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_RewardMomentDialog);
    SetupWidgets();
    StartShowTween();
    UIAUDIO::Instance()->PlaySound(RMD_Audio_Samples[type]);
}

RMDTarget::~RMDTarget()
{
    if (m_controllerFilterID)
    {
        popAptButtonFilter(m_controllerFilterID);
        m_controllerFilterID = 0;
    }
    if (m_pausedSimulator)
    {
        H2DTarget::ReleasePause(false);
        m_pausedSimulator = false;
    }
    if (m_RMDLoaded)
    {
        UnInstall3DObject(RMD_model);
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_RewardMomentDialog);
        m_RMDLoaded = false;
    }
    UIObjectBaseClean();
}

void RMDTarget::SetVariable(const char* szCommand, const char*)
{
    if (varcmp(RMD_SELECT_BUTTON, szCommand))
    {
        if (m_rmdState == eState_Visible)
        {
            StartHideTween();
        }
    }
    else if (varcmp(show_tween_RMD, szCommand))
    {
        m_rmdState = eState_Visible;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_btn_container");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_title_container");
        reflow.Reflow_Visibility(true);
        reflow.SubmitReflowBlock();
    }
    else if (varcmp(hide_tween_RMD, szCommand))
    {
        UIReflow reflow;
        reflow.ResetVisibility("RMD", false);
        UnloadDialog();
    }
}

char* RMDTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    *retStr = 0;
    if (strcmp(RMD_exists, szVar) == 0)
    {
        m_RMDLoaded = true;
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* RMDTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    *wideStr = 0;
    if (varcmp(RMD_title, szVar))
    {
        ewcscpy(wideStr, m_title.c_str());
    }
    else if (varcmp(RMD_btn_text, szVar))
    {
        ewcscpy(wideStr, m_buttonText.c_str());
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void RMDTarget::Update()
{
    if (m_RMDLoaded)
    {
        if (m_rmdState == eState_Visible && !m_timeoutOccured && m_nDialogTimer > 0.0f)
        {
            m_nDialogTimer -= _dt;
            if (m_nDialogTimer <= 0.0f)
            {
                m_timeoutOccured = true;
                StartHideTween();
            }
        }
    }
}

void RMDTarget::SetupWidgets()
{
    EVec2 strSize;
    UIReflow reflow;
    reflow.OpenReflowBlock();
    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    EVec2 vTL(0.0f, 0.0f);
    EVec2 vBodyBox((float)SCREEN_WIDTH, 0.0f);
    paragraph.Build(vTL, vBodyBox, 14.0f, vColor, AptStringAlignment_Left, m_title.c_str());
    strSize[0] = paragraph.GetPrintWidth();
    int tmpWidth = (int)(strSize[0] - 22.0f);
    if (tmpWidth < 0xA0)
    {
        tmpWidth = 0xA0;
    }
    unsigned int titleBgWidth = (unsigned int)(tmpWidth + tmpWidth % 2) + 8;
    reflow.Reflow_Id("RMD_title_container");
    reflow.Reflow_X(0x140 - ((titleBgWidth + 0x26) >> 1));
    reflow.Reflow_Y(0x154);
    reflow.Reflow_Id("RMD_title_A2");
    reflow.Reflow_Rotation(0.0f);
    reflow.Reflow_X((titleBgWidth >> 1) + 0x13);
    reflow.Reflow_H(titleBgWidth);
    reflow.Reflow_Rotation(270.0f);
    reflow.Reflow_Id("RMD_title_A3");
    reflow.Reflow_X(titleBgWidth + 0x1C);
    reflow.Reflow_Id("RMD_title");
    reflow.Reflow_W(titleBgWidth + 0x1E);
    vTL = EVec2(0.0f, 0.0f);
    vBodyBox = EVec2((float)SCREEN_WIDTH, 0.0f);
    paragraph.Build(vTL, vBodyBox, 14.0f, vColor, AptStringAlignment_Left, m_buttonText.c_str());
    strSize[0] = paragraph.GetPrintWidth();
    tmpWidth = (int)((36.0f + strSize[0]) - 28.0f);
    if (tmpWidth < 0x30)
    {
        tmpWidth = 0x30;
    }
    unsigned int btnBgWidth = (unsigned int)(tmpWidth + tmpWidth % 2) + 8;
    reflow.Reflow_Id("RMD_btn_container");
    reflow.Reflow_X(0x140 - ((btnBgWidth + 0x2C) >> 1));
    reflow.Reflow_Y(0x17E);
    reflow.Reflow_Id("RMD_btn_A2");
    reflow.Reflow_Rotation(0.0f);
    reflow.Reflow_X((btnBgWidth >> 1) + 0x16);
    reflow.Reflow_H(btnBgWidth);
    reflow.Reflow_Rotation(270.0f);
    reflow.Reflow_Id("RMD_btn_A3");
    reflow.Reflow_X(btnBgWidth + 0x21);
    reflow.Reflow_Id("RMD_btn_text");
    reflow.Reflow_W(btnBgWidth - 8);
    reflow.SubmitReflowBlock();
}

void RMDTarget::UnloadDialog()
{
    m_rmdState = eState_Unloading;
    if (m_controllerFilterID)
    {
        popAptButtonFilter(m_controllerFilterID);
        m_controllerFilterID = 0;
    }
    if (m_pausedSimulator)
    {
        H2DTarget::ReleasePause(false);
        m_pausedSimulator = false;
    }
    if (m_RMDLoaded)
    {
        UIObjectBaseClean();
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_RewardMomentDialog);
        m_RMDLoaded = false;
        if (_gd.m_pH2DTarget)
        {
            _gd.m_pH2DTarget->RewardMomentDialogClosed();
        }
    }
}

void RMDTarget::StartShowTween()
{
    if (m_rmdState == eState_Default)
    {
        m_rmdState = eState_ShowTween;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD");
        reflow.Reflow_Alpha(0);
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("RMD", 0xFA, 0, "show_tween_RMD");
        reflow.Tween_Alpha(0xFF);
        reflow.SubmitTweenBlock();
    }
}

void RMDTarget::StartHideTween()
{
    if (m_rmdState == eState_Visible)
    {
        m_rmdState = eState_HideTween;
        UIReflow reflow;
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("RMD_model");
        reflow.Reflow_Visibility(false);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("RMD", 0xFA, 0, "hide_tween_RMD");
        reflow.Tween_Alpha(0);
        reflow.SubmitTweenBlock();
    }
}
