#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"

#include "target/game/ui/targets/itbtarget.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/core/uiqd.h"
#include "g2dtarget.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const char* const ITB_message_shdr = "ITB_message_shdr";

ITBTarget::ITBTarget()
{
    m_ITBLoaded = false;
    m_ITBActive = false;
    m_tweenActive = false;
    m_displayState = false;
    m_userReadTime = 15.0f;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &ITBTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &ITBTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &ITBTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &ITBTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "ITBTarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand("ITB_exists");
    InstallSetVariableCommand("ITB_hide_callback");
    InstallSetVariableCommand("ITB_show_bubble_callback");
    InstallSetVariableCommand("ITB_show_big_bubble_callback");
    InstallSetVariableCommand("ITB_show_text_callback");
    InstallSetVariableCommand("ITB_finish_text_callback");
    InstallGetLocalizableCommand("ITB_text");
    Install2DObject("ITB_text_shdr", kShader_tht_bbl_text, 0);
    Install2DObject("ITB_bubble_shdr", kShader_tht_bbl_trail, 0);
    Install2DObject("ITB_bubble_shdr2", kShader_tht_bbl_trail, 0);
    Install2DObject(ITB_message_shdr, kShader_tht_bbl_trail, 0);
    m_text = new BString2;
    m_text->assign((const unsigned short*)L"text");
    m_showState = eITBShowState_None;
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_IntroThoughtBalloon);
}

ITBTarget::~ITBTarget()
{
    if (m_text)
    {
        SAFE_DELETE(m_text);
    }
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_IntroThoughtBalloon);
    UIObjectBaseClean();
}

void ITBTarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp("ITB_finish_text_callback", szCommand) == 0)
    {
        m_tweenActive = false;
    }
    else if (strcmp("ITB_show_text_callback", szCommand) == 0)
    {
        m_showState = eITBShowState_FinishText;
        UIReflow reflow;
        reflow.OpenTweenBlock("ITB_text", 0x7d, 0, "NO_CALLBACK");
        reflow.Tween_Alpha(0xff);
        reflow.SubmitTweenBlock();
    }
    else if (strcmp("ITB_show_bubble_callback", szCommand) == 0)
    {
        m_showState = eITBShowState_BigBubble;
    }
    else if (strcmp("ITB_show_big_bubble_callback", szCommand) == 0)
    {
        m_showState = eITBShowState_Text;
    }
    else if (strcmp("ITB_hide_callback", szCommand) == 0)
    {
        m_tweenActive = false;
        m_ITBActive = false;
    }
}

char* ITBTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    if (strcmp("ITB_exists", szVar) == 0)
    {
        m_ITBLoaded = true;
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* ITBTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (strcmp("ITB_text", szVar) == 0)
    {
        ewcscpy(wideStr, m_text->c_str());
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void ITBTarget::Update()
{
    if (m_ITBLoaded)
    {
        if (m_showState == eITBShowState_SmallBubble)
        {
            UIReflow reflow;
            reflow.OpenReflowBlock();
            reflow.Reflow_Id("ITB");
            reflow.Reflow_Visibility(true);
            reflow.Reflow_Alpha(0xff);
            reflow.Reflow_Id("ITB_text_shdr");
            reflow.Reflow_Alpha(0);
            reflow.Reflow_Id("ITB_text");
            reflow.Reflow_Alpha(0);
            reflow.Reflow_W(0x14a);
            reflow.Reflow_H(0x89);
            reflow.Reflow_Id("ITB_bubble_shdr");
            reflow.Reflow_Alpha(0);
            reflow.Reflow_W(1);
            reflow.Reflow_H(1);
            reflow.Reflow_Id("ITB_bubble_shdr2");
            reflow.Reflow_Alpha(0);
            reflow.Reflow_W(1);
            reflow.Reflow_H(1);
            reflow.SubmitReflowBlock();
            reflow.OpenTweenBlock("ITB_bubble_shdr2", 0x7d, 0, "ITB_show_bubble_callback");
            reflow.Tween_Alpha(0xff);
            reflow.Tween_W(0x24);
            reflow.Tween_H(0x24);
            reflow.SubmitTweenBlock();
            m_showState = eITBShowState_None;
        }
        else if (m_showState == eITBShowState_BigBubble)
        {
            UIReflow reflow;
            reflow.OpenTweenBlock("ITB_bubble_shdr2", 0x7d, 0, "NO_CALLBACK");
            reflow.Tween_W(0x18);
            reflow.Tween_H(0x18);
            reflow.SubmitTweenBlock();
            reflow.OpenTweenBlock("ITB_bubble_shdr", 0x7d, 0, "ITB_show_big_bubble_callback");
            reflow.Tween_Alpha(0xff);
            reflow.Tween_W(0x48);
            reflow.Tween_H(0x48);
            reflow.SubmitTweenBlock();
            m_showState = eITBShowState_None;
        }
        else if (m_showState == eITBShowState_Text)
        {
            UIReflow reflow;
            reflow.OpenTweenBlock("ITB_bubble_shdr", 0x7d, 0, "NO_CALLBACK");
            reflow.Tween_W(0x30);
            reflow.Tween_H(0x30);
            reflow.SubmitTweenBlock();
            reflow.OpenTweenBlock("ITB_text_shdr", 0x7d, 0, "ITB_show_text_callback");
            reflow.Tween_Alpha(0xff);
            reflow.Tween_W(0x1ef);
            reflow.Tween_H(0xcd);
            reflow.SubmitTweenBlock();
            m_showState = eITBShowState_None;
        }
        else if (m_showState == eITBShowState_FinishText)
        {
            UIReflow reflow;
            reflow.OpenTweenBlock("ITB_text_shdr", 0x7d, 0, "ITB_finish_text_callback");
            reflow.Tween_W(0x17a);
            reflow.Tween_H(0x89);
            reflow.SubmitTweenBlock();
            m_showState = eITBShowState_None;
        }
        if (!m_tweenActive)
        {
            if (m_displayState && !m_ITBActive)
            {
                m_showState = eITBShowState_SmallBubble;
                m_tweenActive = true;
                m_ITBActive = true;
            }
            else if (!m_displayState && m_ITBActive)
            {
                UIReflow reflow;
                reflow.OpenTweenBlock("ITB", 0xfa, 0, "ITB_hide_callback");
                reflow.Tween_Alpha(0);
                reflow.SubmitTweenBlock();
                m_tweenActive = true;
            }
        }
    }
}

void ITBTarget::ShowIntroThoughtBalloon() { m_displayState = true; }

void ITBTarget::HideIntroThoughtBalloon() { m_displayState = false; }

void ITBTarget::UpdateIntroThoughtBalloon()
{
    if (m_userReadTime > -60.0f)
    {
        m_userReadTime -= 1.0f / 30.0f;
        if (m_ITBActive && !m_tweenActive && m_userReadTime < 0.0f)
        {
            HideIntroThoughtBalloon();
        }
    }
}

void ITBTarget::SpawnIntroThoughtBalloon(UIDialog* pDialog)
{
    bool hasMessageShader = (pDialog->body == BString2((const unsigned short*)L" ")) ||
                            (pDialog->body == BString2((const unsigned short*)L"_"));
    if (hasMessageShader)
    {
        HideIntroThoughtBalloon();
        m_userReadTime = 0.0f;
    }
    else
    {
        m_text->assign(pDialog->body);
        hasMessageShader = false;
        if (pDialog->m_pIconShader)
        {
            Install2DObject(ITB_message_shdr, pDialog->m_pIconShader, 0);
        }
        else if (pDialog->m_iconShaderId)
        {
            Install2DObject(ITB_message_shdr, pDialog->m_iconShaderId, 0);
            hasMessageShader = true;
        }
        else
        {
            Install2DObject(ITB_message_shdr, kShader_empty, 0);
        }
        UIReflow reflow;
        reflow.ResetFontSizeOverride("ITB_text", 0xc);
        if (hasMessageShader)
        {
            reflow.ResetPosition("ITB_text", 0x68, 0x18);
            reflow.ResetSize("ITB_text", 0xaa, 0x18);
        }
        m_userReadTime = 4.0f + 0.025f * m_text->length();
        ShowIntroThoughtBalloon();
    }
}

float ITBTarget::GetUserReadTime() { return m_userReadTime; }
