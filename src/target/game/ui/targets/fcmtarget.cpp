#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/fcmtarget.h"
#include "target/game/assets/shaders.h"

FCMTarget::FCMTarget()
    : m_FCMLoaded(false)
    , m_FCMActive(false)
    , m_tweenActive(false)
    , m_displayState(false)
    , m_tweenZenith(false)
    , m_newZenith(0)
    , m_currentZenith(0)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &FCMTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &FCMTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &FCMTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &FCMTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "FCMTarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand("FCM_exists");
    InstallSetVariableCommand("show_callback_FCM");
    InstallSetVariableCommand("hide_callback_FCM");
    InstallSetVariableCommand("tween_zenith_FCM");
    InstallSetVariableCommand("show_fire_tween_FCM");
    InstallSetVariableCommand("hide_fire_tween_FCM");
    Install2DObject("FCM_overlay", kShader_bbhud_fire_meter_cover, 0);
    Install2DObject("FCM_fullbar", kShader_bbhud_fire_fill_mid, 0);
    Install2DObject("FCM_cap", kShader_bbhud_fire_fill_cap, 0);
    Install2DObject("FCM_bottom", kShader_bbhud_fire_fill_base, 0);
    Install2DObject("FCM_fire", kShader_fcm_flame_on, 0);
    m_tweenFire = false;
    m_fireActive = false;
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_FireCodeMeter);
}

FCMTarget::~FCMTarget()
{
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_FireCodeMeter);
    UIObjectBaseClean();
}

void FCMTarget::SetVariable(const char* szCommand, const char*)
{
    if (strcmp("show_callback_FCM", szCommand) == 0)
    {
        m_tweenActive = false;
    }
    else if (strcmp("hide_callback_FCM", szCommand) == 0)
    {
        m_tweenActive = false;
        m_reflow.ResetVisibility("FCM", false);
        m_FCMActive = false;
    }
    else if (strcmp("tween_zenith_FCM", szCommand) == 0)
    {
        m_tweenZenith = false;
    }
    else if (UIObjectBase::varcmp("show_fire_tween_FCM", szCommand))
    {
        m_tweenFire = false;
        m_fireActive = true;
    }
    else if (UIObjectBase::varcmp("hide_fire_tween_FCM", szCommand))
    {
        m_tweenFire = false;
        m_fireActive = false;
    }
}

char* FCMTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    *retStr = 0;
    if (strcmp("FCM_exists", szVar) == 0)
    {
        m_FCMLoaded = true;
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* FCMTarget::GetLocalizable(const char*)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    unsigned short* outString;
    *wideStr = 0;
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void FCMTarget::Update()
{
    if (m_FCMLoaded)
    {
        if (!m_tweenActive)
        {
            if (m_displayState && !m_FCMActive)
            {
                m_reflow.OpenTweenBlock("FCM", 100, 0, "show_callback_FCM");
                m_reflow.Tween_Alpha(255);
                m_reflow.SubmitTweenBlock();
                m_tweenActive = true;
                m_FCMActive = true;
            }
            else if (!m_displayState && m_FCMActive)
            {
                m_reflow.OpenTweenBlock("FCM", 100, 0, "hide_callback_FCM");
                m_reflow.Tween_Alpha(0);
                m_reflow.SubmitTweenBlock();
                m_tweenActive = true;
            }
        }
    }
}

void FCMTarget::ShowFireCodeMeter()
{
    int level = GetFireCodeMeterLevel();
    m_currentZenith = level;
    float percent = level / 100.0f;
    unsigned int height = 53.0f * percent;
    height += (height + 1) & 1;
    int ypos = 0x68 - (height >> 1);
    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("FCM");
    m_reflow.Reflow_Visibility(true);
    m_reflow.Reflow_X(-_pGfx->GetWiiWideScreenXOffset());
    m_reflow.Reflow_Id("FCM_fullbar");
    m_reflow.Reflow_H(height);
    m_reflow.Reflow_Y(ypos);
    m_reflow.Reflow_Id("FCM_cap");
    m_reflow.Reflow_Y(ypos - (height >> 1) - 11);
    m_reflow.Reflow_Id("FCM_fire");
    if (m_currentZenith > 0x60)
    {
        m_reflow.Reflow_Alpha(255);
        m_fireActive = true;
    }
    else
    {
        m_reflow.Reflow_Alpha(0);
        m_fireActive = false;
    }
    m_reflow.SubmitReflowBlock();
    m_displayState = true;
}

void FCMTarget::HideFireCodeMeter() { m_displayState = false; }

void FCMTarget::UpdateFireCodeMeter()
{
    if (m_FCMActive)
    {
        if (m_displayState)
        {
            int meterLevel = GetFireCodeMeterLevel();
            SetMeterHeight(meterLevel);
        }
        if (m_newZenith != m_currentZenith && !m_tweenZenith)
        {
            float percent = m_newZenith / 100.0f;
            unsigned int height = 53.0f * percent;
            height += (height + 1) & 1;
            int ypos = 0x68 - (height >> 1);
            int tweenTime =
                (m_currentZenith - m_newZenith < 0 ? -(m_currentZenith - m_newZenith) : m_currentZenith - m_newZenith) *
                    600 / 100 +
                33;
            m_reflow.OpenTweenBlock("FCM_fullbar", tweenTime, 0, "tween_zenith_FCM");
            m_reflow.Tween_H(height);
            m_reflow.Tween_Y(ypos);
            m_reflow.SubmitTweenBlock();
            m_reflow.OpenTweenBlock("FCM_cap", tweenTime, 0, "NO_CALLBACK");
            m_reflow.Tween_Y(ypos - (height >> 1) - 11);
            m_reflow.SubmitTweenBlock();
            m_tweenZenith = true;
            m_currentZenith = m_newZenith;
        }
        if (m_currentZenith > 0x60)
        {
            if (!m_fireActive && !m_tweenFire)
            {
                m_reflow.OpenTweenBlock("FCM_fire", 250, 0, "show_fire_tween_FCM");
                m_reflow.Tween_Alpha(255);
                m_reflow.SubmitTweenBlock();
                m_tweenFire = true;
            }
        }
        else if (m_fireActive && !m_tweenFire)
        {
            m_reflow.OpenTweenBlock("FCM_fire", 250, 0, "hide_fire_tween_FCM");
            m_reflow.Tween_Alpha(0);
            m_reflow.SubmitTweenBlock();
            m_tweenFire = true;
        }
    }
}

int FCMTarget::GetFireCodeMeterLevel()
{
    float firevalue = 100.0f * UISimulatorSupport::FireMarshall::GetCompositeFireValue(false);
    return firevalue;
}

void FCMTarget::SetMeterHeight(int h)
{
    if (h < 0)
    {
        m_newZenith = 0;
    }
    else if (h > 100)
    {
        m_newZenith = 100;
    }
    else
    {
        m_newZenith = h;
    }
}
