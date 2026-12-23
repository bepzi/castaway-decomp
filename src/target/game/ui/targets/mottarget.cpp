#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"

#include "target/game/ui/targets/mottarget.h"
#include "h2dtarget.h"
#include "uisimulatorsupport.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/globs.h"
#include "common/base/core/wcharutil.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/core/e_locstring.h"
#include "target/game/assets/shaders.h"

static const char* const MOT_exists = "MOT_exists";
static const char* const MOT_icon_alarm = "MOT_icon_alarm";
static const char* const MOT_text_show_callback = "MOT_text_show_callback";
static const char* const MOT_text_hide_callback = "MOT_text_hide_callback";
static const char* const MOT_show_callback = "MOT_show_callback";
static const char* const MOT_hide_callback = "MOT_hide_callback";
static const char* const MOT_loaded = "MOT_loaded";
static const char* const MOT_icon_text7 = "MOT_icon_text7";
static const char* const MOT_textBG0 = "MOT_textBG0";
static const char* const MOT_divider0a = "MOT_divider0a";
static const char* const MOT_divider0b = "MOT_divider0b";
static const char* const MOT_textBG1 = "MOT_textBG1";
static const char* const MOT_divider1a = "MOT_divider1a";
static const char* const MOT_divider1b = "MOT_divider1b";
static const char* const MOT_textBG2 = "MOT_textBG2";
static const char* const MOT_divider2a = "MOT_divider2a";
static const char* const MOT_divider2b = "MOT_divider2b";
static const char* const MOT_textBG3 = "MOT_textBG3";
static const char* const MOT_divider3a = "MOT_divider3a";
static const char* const MOT_divider3b = "MOT_divider3b";
static const char* const MOT_textBG4 = "MOT_textBG4";
static const char* const MOT_divider4a = "MOT_divider4a";
static const char* const MOT_divider4b = "MOT_divider4b";
static const char* const MOT_textBG5 = "MOT_textBG5";
static const char* const MOT_divider5a = "MOT_divider5a";
static const char* const MOT_divider5b = "MOT_divider5b";
static const char* const MOT_textBG6 = "MOT_textBG6";
static const char* const MOT_divider6a = "MOT_divider6a";
static const char* const MOT_divider6b = "MOT_divider6b";
static const char* const MOT_textBG7 = "MOT_textBG7";
static const char* const MOT_divider7a = "MOT_divider7a";
static const char* const MOT_divider7b = "MOT_divider7b";
static const char* const MOT_short_text_container = "MOT_short_text_container";

#if defined(EA_PLATFORM_REVOLUTION)
static const int kSidePanelHeight = 335;
static const int kSidePanelWidth = 87;
static const int kMotiveSpacing = 36;
static const int kMotivesBottomY = 288;
static const int kMinBackgroundHeight = 72;
static const int kBackgroundOffsetY = -36;
#else
static const int kSidePanelHeight = 390;
static const int kSidePanelWidth = 0;
static const int kMotiveSpacing = 38;
static const int kMotivesBottomY = 304;
static const int kMinBackgroundHeight = 114;
static const int kBackgroundOffsetY = -25;
#endif
static const int kBarOffsetY = -15;
static const int kOffscreenX = 900;
static const int kFadeDurationMS = 250;

MOTTarget::MOTTarget()
    : m_MOTLoaded(false)
    , m_MOTActive(false)
    , m_MOTFlashLoaded(false)
    , m_tweenActive(false)
    , m_displayState(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_MotiveX(56)
    , m_MotiveY(40)
    , m_MotiveWidth(62)
    , m_Height(310)
#endif
    , m_forceUpdatePending(true)
{
    UI_OBJECT_BASE_INIT(MOTTarget, "MOTTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand(MOT_exists);
    InstallGetVariableCommand("MOT_bkg_sidePanelHeight");
    InstallGetVariableCommand("MOT_bkg_sidePanelWidth");
    InstallGetVariableCommand(MOT_icon_alarm);

    InstallSetVariableCommand(MOT_show_callback);
    InstallSetVariableCommand(MOT_hide_callback);
    InstallSetVariableCommand(MOT_text_show_callback);
    InstallSetVariableCommand(MOT_text_hide_callback);
    InstallSetVariableCommand(MOT_loaded);

    InstallGetLocalizableCommand(MOT_icon_text7);

    Install2DObject(MOT_textBG0, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG1, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG2, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG3, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG4, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG5, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG6, kShader_waf_popup_bg_white2, 0);
    Install2DObject(MOT_textBG7, kShader_waf_popup_bg_white2, 0);

    m_textPanelVisible = false;
    m_textButtonPressed = false;
    m_textTweenActive = false;
    m_selectedPerson = NULL;
    m_selectedPersonChanged = true;

    for (int i = 0; i < kMotiveBarCount; i++)
    {
        m_simulatorSetting[i] = ReadMotiveBar(i);
        m_displaySetting[i] = m_simulatorSetting[i];
        m_animationCounter[i] = 0;
        m_lastDisplayFrame[i] = kFirstSteadyFrame;
        m_motiveState[i] = eMotiveState_None;
        m_previousMotiveValue[i] = 0;
    }

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Motives);

    m_numberUnlocked = CountUnlockedMotives();
    UpdateMotiveBars(true);

#if defined(EA_PLATFORM_REVOLUTION)
    if (_pGfx->GetWiiWideScreen())
    {
        m_reflow.OpenReflowBlock();
        m_reflow.Reflow_Id("MOT");

        int shift = 10;
        m_reflow.Reflow_X(-shift);
        m_MotiveX -= shift + _pGfx->GetWiiWideScreenXOffset();

        m_reflow.SubmitReflowBlock();
    }

    if (_gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->RegisterMotivesForDPD(m_MotiveX, m_MotiveY, m_MotiveWidth, m_Height);
    }
#endif
}

MOTTarget::~MOTTarget()
{
    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("MOT");
    m_reflow.Reflow_X(kOffscreenX);
    m_reflow.SubmitReflowBlock();

    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Motives);
    UIObjectBaseClean();
}

void MOTTarget::SetVariable(const char* szCommand, const char*)
{
    if (!strcmp(MOT_text_show_callback, szCommand))
    {
        m_textTweenActive = false;
        m_textPanelVisible = true;
    }
    else if (!strcmp(MOT_text_hide_callback, szCommand))
    {
        m_reflow.ResetVisibility(MOT_short_text_container, false);
        m_textTweenActive = false;
        m_textPanelVisible = false;
    }
    else if (!strcmp(MOT_show_callback, szCommand))
    {
        m_tweenActive = false;
    }
    else if (!strcmp(MOT_hide_callback, szCommand))
    {
        m_tweenActive = false;
        m_reflow.ResetVisibility("MOT", false);
        m_MOTActive = false;
    }
    else if (varcmp(MOT_loaded, szCommand))
    {
        m_MOTFlashLoaded = true;
    }
}

char* MOTTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    *retStr = 0;

    if (!strcmp(MOT_exists, szVar))
    {
        m_MOTLoaded = true;
        strcpy(retStr, "loaded");
    }
    else if (!strcmp("MOT_bkg_sidePanelHeight", szVar))
    {
        Sprintf(retStr, "%d", kSidePanelHeight);
    }
    else if (!strcmp("MOT_bkg_sidePanelWidth", szVar))
    {
        Sprintf(retStr, "%d", kSidePanelWidth);
    }
    else if (varcmp(MOT_icon_alarm, szVar))
    {
        strcpy(retStr, "0");

        if (m_selectedPerson && m_displaySetting[kMotiveBarRoom] < kWarningBarLevel)
        {
            strcpy(retStr, "1");
        }
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* MOTTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    *wideStr = 0;

    if (!strcmp(MOT_icon_text7, szVar))
    {
        if (_globals._pSelectedSim)
        {
            switch (_globals._pSelectedSim->GetSimType())
            {
                case PersistentData::kCat:
                    ewcscpy(wideStr, _globals.GetNewUIString("scratch", NULL));
                    break;
                case PersistentData::kLargeDog:
                case PersistentData::kSmallDog:
                    ewcscpy(wideStr, _globals.GetNewUIString("chew", NULL));
                    break;
                case PersistentData::kAdult:
                default:
                    ewcscpy(wideStr, _globals.GetNewUIString("room", NULL));
                    break;
            }
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("room", NULL));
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

void MOTTarget::SetAlpha(unsigned int value)
{
    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("MOT");
    m_reflow.Reflow_Alpha(value);
    m_reflow.SubmitReflowBlock();
}

void MOTTarget::Update()
{
    if (!m_MOTLoaded)
    {
        return;
    }
    if (!m_MOTFlashLoaded)
    {
        return;
    }

    if (!m_tweenActive)
    {
        if (m_displayState && !m_MOTActive)
        {
            m_reflow.OpenReflowBlock();
            m_reflow.Reflow_Id("MOT");
            m_reflow.Reflow_Visibility(true);
            m_reflow.SubmitReflowBlock();

            m_reflow.OpenTweenBlock("MOT", kFadeDurationMS, 0, MOT_show_callback);
            m_reflow.Tween_Alpha(255);
            m_reflow.SubmitTweenBlock();

            m_tweenActive = true;
            m_MOTActive = true;
        }
        else if (!m_displayState && m_MOTActive)
        {
            m_reflow.OpenTweenBlock("MOT", kFadeDurationMS, 0, MOT_hide_callback);
            m_reflow.Tween_Alpha(0);
            m_reflow.SubmitTweenBlock();

            m_tweenActive = true;
        }
    }

    if (m_textButtonPressed != m_textPanelVisible && !m_textTweenActive)
    {
        if (m_textButtonPressed)
        {
            m_reflow.ResetVisibility(MOT_short_text_container, true);
            m_reflow.ResetFontSizeOverride("MOT_PopUpText7", 14);

            m_reflow.OpenTweenBlock(MOT_short_text_container, kFadeDurationMS, 0, MOT_text_show_callback);
            m_reflow.Tween_Alpha(255);
            m_reflow.SubmitTweenBlock();
        }
        else
        {
            m_reflow.OpenTweenBlock(MOT_short_text_container, kFadeDurationMS, 0, MOT_text_hide_callback);
            m_reflow.Tween_Alpha(0);
            m_reflow.SubmitTweenBlock();
        }

        m_textTweenActive = true;
    }
}

void MOTTarget::ShowMotives()
{
    int i;
    m_displayState = true;

    int yPosition = kMotivesBottomY;
    int bkgH = kMinBackgroundHeight;
    for (i = 0; i < kMotiveBarCount; i++)
    {
        if (UISimulatorSupport::IsMotiveUnlocked(MapMotiveIDFromBar(i)))
        {
            yPosition -= kMotiveSpacing;
            bkgH += kMotiveSpacing;
        }
    }

    char nameStr[256];
    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("MOT_bkg");
    m_reflow.Reflow_H(bkgH);
#if defined(EA_PLATFORM_REVOLUTION)
    if (yPosition == 0)
    {
        m_reflow.Reflow_Y(yPosition + 2 * kBackgroundOffsetY);
    }
    else
#endif
    {
        m_reflow.Reflow_Y(yPosition + kBackgroundOffsetY);
    }

    m_reflow.SubmitReflowBlock();

    for (int i = 0; i < kMotiveBarCount; i++)
    {
        int motiveID = MapMotiveIDFromBar(i);
        m_reflow.OpenReflowBlock();

        if (UISimulatorSupport::IsMotiveUnlocked(motiveID))
        {
            Sprintf(nameStr, "MOT_icon%d", i);
            m_reflow.Reflow_Id(nameStr);
            m_reflow.Reflow_Y(yPosition);
            m_reflow.Reflow_Visibility(true);

            Sprintf(nameStr, "MOT_bar%d", i);
            m_reflow.Reflow_Id(nameStr);
            m_reflow.Reflow_Y(yPosition + kBarOffsetY);
            m_reflow.Reflow_Visibility(true);

            yPosition += kMotiveSpacing;
        }
        else
        {
            Sprintf(nameStr, "MOT_icon%d", i);
            m_reflow.Reflow_Id(nameStr);
            m_reflow.Reflow_Visibility(false);

            Sprintf(nameStr, "MOT_bar%d", i);
            m_reflow.Reflow_Id(nameStr);
            m_reflow.Reflow_Visibility(false);
        }

        m_reflow.SubmitReflowBlock();
    }
}

bool MOTTarget::HideMotives()
{
    bool ret = m_displayState;
    m_displayState = false;
    m_textButtonPressed = false;
    return ret;
}

void MOTTarget::UpdateMotiveBars(bool skip)
{
    if (skip)
    {
        m_forceUpdatePending = skip;
    }

    if (!m_MOTLoaded)
    {
        return;
    }
    if (!m_MOTActive)
    {
        return;
    }
    if (!GetSimulator())
    {
        return;
    }
    if (GetSimulator()->IsPaused())
    {
        return;
    }

    bool skipAnimation = false;
    cXPerson* person = _globals._pSelectedSim;
    if (!person)
    {
        return;
    }

    if (person != m_selectedPerson || m_selectedPersonChanged || m_forceUpdatePending)
    {
        m_selectedPerson = person;
        skipAnimation = true;
        m_selectedPersonChanged = false;

        for (int k = 0; k < kMotiveBarCount; k++)
        {
            m_animationCounter[k] = 0;
        }

        ResetRealMotiveValues();
        m_reflow.ResetSwfFileName("MOT_icon7", "s2c_comp_room.swf");
    }

    for (int item = 0; item < kMotiveBarCount; item++)
    {
        if (m_animationCounter[item] && !m_forceUpdatePending)
        {
            m_animationCounter[item]--;
            continue;
        }

        m_animationCounter[item] = 4;
        m_simulatorSetting[item] = ReadMotiveBar(item);

        int change = 0;
        int base = kFirstIncreaseFrame;

        if (m_simulatorSetting[item] == m_displaySetting[item])
        {
            change = 0;
            base = kFirstSteadyFrame;
            if (m_motiveState[item] == eMotiveState_None)
            {
                m_animationCounter[item] = 0;
            }
            else if (m_motiveState[item] == eMotiveState_Decrease)
            {
                base = kFirstDecreaseFrame;
            }
            else if (m_motiveState[item] == eMotiveState_Increase)
            {
                base = kFirstIncreaseFrame;
            }
        }
        else if (m_simulatorSetting[item] > m_displaySetting[item])
        {
            change = 1;
        }
        else
        {
            change = -1;
            base = kFirstDecreaseFrame;
        }

        if (skipAnimation || m_simulatorSetting[item] == 0 ||
            EABS(m_simulatorSetting[item] - m_displaySetting[item]) >= 4)
        {
            m_animationCounter[item] = 0;
            base = kFirstSteadyFrame;
            m_displaySetting[item] = m_simulatorSetting[item];
        }
        else
        {
            m_displaySetting[item] += change;
        }

        int frame = base + m_displaySetting[item];
        if (m_MOTActive && (frame != m_lastDisplayFrame[item] || m_forceUpdatePending))
        {
            m_lastDisplayFrame[item] = frame;
            char pBar[64];
            char pAnim[64];
            Sprintf(pBar, "MOT_bar%1d", item);
            Sprintf(pAnim, "a%d", frame);

            m_reflow.OpenReflowBlock();
            m_reflow.Reflow_Id(pBar);
            m_reflow.Reflow_SwfAnimation(pAnim);

            Sprintf(pBar, "MOT_icon%1d", item);
            m_reflow.Reflow_Id(pBar);

            if (m_displaySetting[item] < kWarningBarLevel)
            {
                m_reflow.Reflow_SwfAnimation("a1");
            }
            else
            {
                m_reflow.Reflow_SwfAnimation("a0");
            }

            m_reflow.SubmitReflowBlock();
        }
    }

    m_forceUpdatePending = false;

    if (_gd.m_pH2DTarget)
    {
        int item;
        int minMeter = 99;
        int motiveBar = -1;
        for (item = 0; item < kMotiveBarCount; item++)
        {
            int motiveID = MapMotiveIDFromBar(item);
            if (UISimulatorSupport::IsMotiveUnlocked(motiveID) && m_simulatorSetting[item] < minMeter)
            {
                minMeter = m_simulatorSetting[item];
                motiveBar = item;
            }
        }

        if (minMeter < kWarningBarLevel)
        {
            _gd.m_pH2DTarget->MOTInWarning(motiveBar);
        }
        else
        {
            _gd.m_pH2DTarget->MOTInWarning(-1);
        }
    }

    if (m_numberUnlocked != CountUnlockedMotives())
    {
        ShowMotives();
        m_numberUnlocked = CountUnlockedMotives();
    }
}

int MOTTarget::ReadMotiveBar(int barNumber)
{
    int barLevel = 0;
    cXPerson* pPerson = m_selectedPerson;
    if (pPerson)
    {
        int motiveNumber = MapMotiveIDFromBar(barNumber);
        int motiveValue = pPerson->GetMotive(motiveNumber);
        int motiveChange = motiveValue - m_previousMotiveValue[barNumber];

        if (EABS(motiveChange) > 3)
        {
            if (motiveChange < 0)
            {
                m_motiveState[barNumber] = eMotiveState_Decrease;
            }
            else
            {
                m_motiveState[barNumber] = eMotiveState_Increase;
            }

            m_previousMotiveValue[barNumber] = motiveValue;
        }
        else
        {
            m_motiveState[barNumber] = eMotiveState_None;
        }

        float scaleNumber = (100.0f + motiveValue) / 20.0f;
        float fraction = scaleNumber - floorf(scaleNumber);

        barLevel = scaleNumber;
        if (fraction > 0.5f)
        {
            barLevel++;
        }

        if (barLevel > kMaxBarLevel)
        {
            barLevel = kMaxBarLevel;
        }
        if (barLevel < 0)
        {
            barLevel = 0;
        }
    }

    return barLevel;
}

void MOTTarget::ResetRealMotiveValues()
{
    int barNumber;
    cXPerson* pPerson = m_selectedPerson;
    if (!pPerson)
    {
        return;
    }

    for (barNumber = 0; barNumber < kMotiveBarCount; barNumber++)
    {
        int motiveNumber = MapMotiveIDFromBar(barNumber);
        int motiveValue = pPerson->GetMotive(motiveNumber);
        m_previousMotiveValue[barNumber] = motiveValue;
        m_motiveState[barNumber] = eMotiveState_None;
    }
}

void MOTTarget::SelectedPersonChanged(cXPerson* person) { m_selectedPersonChanged = true; }

void MOTTarget::SetTextButtonPressed(bool textButtonPressed) { m_textButtonPressed = textButtonPressed; }

int MOTTarget::MapMotiveIDFromBar(int bar)
{
    switch (bar)
    {
        case kMotiveBarSocial:
            return kMotiveSocial;
        case kMotiveBarBladder:
            return kMotiveBladder;
        case kMotiveBarHygiene:
            return kMotiveHygiene;
        case kMotiveBarHunger:
            return kMotiveHunger;
        case kMotiveBarFun:
            return kMotiveFun;
        case kMotiveBarEnergy:
            return kMotiveEnergy;
        case kMotiveBarComfort:
            return kMotiveComfort;
        case kMotiveBarRoom:
            return kMotiveRoom;
    }

    return 0;
}

int MOTTarget::CountUnlockedMotives()
{
    int count = 0;
    for (int i = 0; i < kMotiveBarCount; i++)
    {
        int motiveID = MapMotiveIDFromBar(i);
        if (UISimulatorSupport::IsMotiveUnlocked(motiveID))
        {
            count++;
        }
    }

    return count;
}
