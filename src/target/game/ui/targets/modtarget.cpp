#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/modtarget.h"
#include "target/game/ui/targets/mottarget.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/esim.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simhead.h"
#include "target/game/simulator/core/passiveinfluencemap.h"
#include "common/engine/resource/e_rfont.h"
#include "uisimulatorsupport.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/aptviewer.h"
#include "common/engine/manager/e_fontman.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/aptstring.h"
#include "target/game/eorhouse.h"
#include "target/game/simulator/core/treesim.h"
#include "target/game/simulator/core/timeofday.h"
#include "target/game/simulator/core/globs.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/uiuserdrawcb.h"
#include "target/game/assets/samples.h"

static const char* const MOD_money = "MOD_money";
static const char* const HUD_exists = "HUD_exists";
static const char* const HUD_meter = "HUD_meter";
static const char* const HUD_tod = "HUD_tod";
static const char* const HUD_cloudy = "HUD_cloudy";
static const char* const HUD_moon = "HUD_moon";
static const char* const HUD_warning_text = "HUD_warning_text";
static const char* const HUD_warning_icon = "HUD_warning_icon";
static const char* const HUD_icon = "HUD_icon";

static const int kNumMoodMeterSteps = 16;
static const int kMoodSoundLockFrames = 10;
static const int kMinutesPerTimeOfDayStep = 5;
static const int kNumTimeOfDaySteps = 24 * 60 / kMinutesPerTimeOfDayStep;

MODTarget::MODTarget()
{
    m_MODActive = false;
    m_MODFLashLoaded = false;
    m_dpadState = eSidePanelIcon_None;
    m_firstMoodUpdate = true;
    m_updateMoodOnce = false;
    m_meterValue = kNumMoodMeterSteps / 2;
    m_warningMotive = -1;
    m_lastWarningMotive = -1;

    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &MODTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &MODTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &MODTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &MODTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "MODTarget";
    UIObjectBaseInit();
    m_soundLockTimer = 0;
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand(HUD_exists);
    InstallGetVariableCommand(HUD_meter);
    InstallGetVariableCommand(HUD_tod);
    InstallGetVariableCommand(HUD_cloudy);
    InstallGetVariableCommand(HUD_moon);
    InstallGetLocalizableCommand(HUD_warning_text);
    Install2DObject(HUD_warning_icon, get_blank_shader_id(), 0);

    if (m_initialized)
    {
        m_userDrawCBFtor = new CBFunctor2<ERC*, structDrawCBparams*>();
        *m_userDrawCBFtor =
            makeFunctor((CBFunctor2<ERC*, structDrawCBparams*>*)NULL, *this, &MODTarget::DrawMoodHeadCallback);
        m_pUserDrawCBTable->InstallEntry(HUD_icon, m_userDrawCBFtor, m_className);
    }

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_HUD);
}

MODTarget::~MODTarget()
{
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_HUD);
    UIObjectBaseClean();
}

void MODTarget::SetVariable(const char*, const char*) {}

char* MODTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    retStr[0] = 0;

    if (UIObjectBase::varcmp(HUD_meter, szVar))
    {
        int value = GetMeterDisplayValue();
        Sprintf(retStr, "%d", value);
    }
    else if (UIObjectBase::varcmp(HUD_tod, szVar))
    {
        int value = GetTimeOfDayDisplayValue();
        Sprintf(retStr, "%d", value);
    }
    else if (UIObjectBase::varcmp(HUD_cloudy, szVar))
    {
        bool cloudy = GetIsCloudy();
        // RETAIL BUG: "%d" is given the address of the string "1" or "0", so HUD_cloudy reads as a large number either way
        Sprintf(retStr, "%d", cloudy ? "1" : "0");
    }
    else if (UIObjectBase::varcmp(HUD_moon, szVar))
    {
        int value = GetMoonDisplayValue();
        Sprintf(retStr, "%d", value);
    }
    else if (strcmp(HUD_exists, szVar) == 0)
    {
        m_MODLoaded = true;
        strcpy(retStr, "loaded");
        SetDpadIcons(eSidePanelIcon_None);
    }

    strlen(retStr);
    return retStr;
}

unsigned short* MODTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;

    if (strcmp(HUD_warning_text, szVar) == 0)
    {
        if (m_warningMotive == -1)
        {
            ewcscpy(wideStr, (const unsigned short*)L"");
        }
        else
        {
            ewcscpy(wideStr, _globals.GetNewUIString("motive_warning", NULL));
        }
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void MODTarget::Update() {}

int MODTarget::GetMeterDisplayValue()
{
    cXPerson* pPerson = _globals._pSelectedSim;
    if (pPerson)
    {
        float tmpVal = pPerson->GetMotive(kMotiveMood);
        float avg = 100.0f + tmpVal;
        avg *= 0.5f;
        SetMeterValue(avg, false);
    }
    return m_meterValue;
}

void MODTarget::SetMeterValue(float f, bool b)
{
    float scaledMeter = (kNumMoodMeterSteps * f) / 100.0f;
    int value = 0.5f + scaledMeter;
    if (value < 0)
    {
        value = 0;
    }
    else if (value > kNumMoodMeterSteps - 1)
    {
        value = kNumMoodMeterSteps - 1;
    }

    if (value == m_meterValue)
    {
        return;
    }

    if (m_soundLockTimer <= 0 && b)
    {
        if (m_firstMoodUpdate)
        {
            m_firstMoodUpdate = false;
        }
        else if (value < 1)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_mood_low);
        }
        m_soundLockTimer = kMoodSoundLockFrames;
    }
    m_meterValue = value;
}

bool MODTarget::GetIsCloudy()
{
    bool cloudy = false;
    Weather::CloudLevel cloudLevel = GetWeatherManager()->GetCloudLevel();
    if (cloudLevel != Weather::CLOUD_LEVEL_NORMAL && cloudLevel >= 0 && cloudLevel < Weather::NUM_CLOUD_LEVELS)
    {
        cloudy = true;
    }
    return cloudy;
}

int MODTarget::GetMoonDisplayValue()
{
    MoonPhase phase = GetWeatherManager()->GetMoonPhase();
    return phase;
}

int MODTarget::GetTimeOfDayDisplayValue()
{
    WeatherManager* pWeatherManager = GetWeatherManager();
    cSimulator* pSimulator = GetSimulator();
    unsigned int hour = 0;
    unsigned int minutes = 0;

    if (pSimulator && _globals._pCurHouse)
    {
        minutes = pSimulator->GetGlobal(cSimulator::kSimGlobalMinute);
        hour = pSimulator->GetGlobal(cSimulator::kSimGlobalHour);
    }
    else if (pWeatherManager && !pWeatherManager->IsSuspended() && pWeatherManager->IsForceRain())
    {
        hour = pWeatherManager->GetCurrentHour() + GameTime::EpochHour;
        minutes = pWeatherManager->GetCurrentMinute() + GameTime::EpochMinute;
    }

    minutes += hour * 60;
    int value = minutes / kMinutesPerTimeOfDayStep;
    value %= kNumTimeOfDaySteps;
    return value;
}

void MODTarget::DrawMoodHeadCallback(ERC* prc, structDrawCBparams* params)
{
    if (!m_MODActive)
    {
        return;
    }

    ESim* pPerson1 = _globals._pSelectedSim ? _globals._pSelectedSim->GetESimPerson() : NULL;
    ESims3DHead* head = pPerson1 ? pPerson1->GetSimHead() : NULL;
    if (head)
    {
        head->Draw(prc, params);
    }

    int houseNumber = PassiveInfluencePortal::lotToDisplayTextFor;
    if (houseNumber <= 0)
    {
        return;
    }
    if (houseNumber > kLotCount - 1)
    {
        return;
    }

    BString2 houseNameString;
    char* houseName = GetHouseNameText(houseNumber);
    houseNameString.assign(_globals.HouseNameText(houseName));

    AptParagraph paragraph;
    EVec4 vColor(0.99f, 0.99f, 0.51f, 1.0f);
    float fontSize = 20.0f;
    EVec2 vTL(60.0f, 224.0f - fontSize / 2.0f);
    EVec2 vBR(580.0f, 224.0f + fontSize / 2.0f);
    paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Center, houseNameString.c_str());

    EMat4 mat;
    mat.Id();
    _globals.m_pFont->SetColor(vColor);
    EVec4 vColorScale(1.0f);
    EVec4 vColorTranslate(0.0f);

    static ERFont* pFont = NULL;
    if (!pFont)
    {
        pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    }
    pFont->Select(prc);
    paragraph.Draw(prc, &mat, &vColorScale, &vColorTranslate);
}

void MODTarget::ShowMood()
{
    _globals._pAptViewer->NewCallFunction("hudShow", NULL, NULL, 0);
    m_MODActive = true;
}

void MODTarget::HideMood()
{
    _globals._pAptViewer->NewCallFunction("hudHide", NULL, NULL, 0);
    m_MODActive = false;
}

void MODTarget::UpdateMood()
{
    static int lastTime = 99999;
    static int lastMeter = 99999;
    static int lastMoon = 99999;

    if (!m_MODActive)
    {
        return;
    }

    if (m_soundLockTimer > 0)
    {
        m_soundLockTimer--;
    }

    cSimulator* pSimulator = GetSimulator();
    if (!pSimulator)
    {
        return;
    }

    int currentTime = GetTimeOfDayDisplayValue();
    if (currentTime != lastTime)
    {
        lastTime = currentTime;
        char valStr[8];
        Sprintf(valStr, "%d", currentTime);
        _globals._pAptViewer->NewCallFunction("hudTod", NULL, NULL, 1, valStr);
    }

    int currentMeter = GetMeterDisplayValue();
    if (currentMeter != lastMeter)
    {
        lastMeter = currentMeter;
        char valStr[8];
        Sprintf(valStr, "%d", currentMeter);
        _globals._pAptViewer->NewCallFunction("hudMeter", NULL, NULL, 1, valStr);
        UIDB::UIDBSetInt("MoodMeter", currentMeter);
    }

    int currentMoon = GetMoonDisplayValue();
    if (currentMoon != lastMoon)
    {
        lastMoon = currentMoon;
        char valStr[8];
        Sprintf(valStr, "%d", currentMoon);
        _globals._pAptViewer->NewCallFunction("hudMoon", NULL, NULL, 1, valStr);
    }
}

bool MODTarget::IsMoodActive() { return m_MODActive; }

void MODTarget::SetWarning(int motiveIndex)
{
    if (m_lastWarningMotive == motiveIndex)
    {
        return;
    }

    m_lastWarningMotive = motiveIndex;
    if (motiveIndex >= 0 && motiveIndex < kCatalogRatingCount)
    {
        m_warningMotive = motiveIndex;
        int crMotiveIndex = MapBarToCatalogRating(motiveIndex);
        Install2DObject(HUD_warning_icon, UISimulatorSupport::RedMotiveShaderIDs[crMotiveIndex], 0);
        _globals._pAptViewer->NewCallFunction("hudResetWarning", NULL, NULL, 1, "1");
    }
    else
    {
        m_warningMotive = -1;
        Install2DObject(HUD_warning_icon, get_blank_shader_id(), 0);
        _globals._pAptViewer->NewCallFunction("hudResetWarning", NULL, NULL, 1, "0");
    }
}

int MODTarget::MapBarToCatalogRating(int bar)
{
    switch (bar)
    {
        case MOTTarget::kMotiveBarSocial:
            return kCatalogRatingSocial;
        case MOTTarget::kMotiveBarBladder:
            return kCatalogRatingBladder;
        case MOTTarget::kMotiveBarHygiene:
            return kCatalogRatingHygiene;
        case MOTTarget::kMotiveBarHunger:
            return kCatalogRatingHunger;
        case MOTTarget::kMotiveBarFun:
            return kCatalogRatingFun;
        case MOTTarget::kMotiveBarEnergy:
            return kCatalogRatingEnergy;
        case MOTTarget::kMotiveBarComfort:
            return kCatalogRatingComfort;
        case MOTTarget::kMotiveBarRoom:
            return kCatalogRatingRoom;
    }
    return kCatalogRatingScratch;
}

void MODTarget::RelationshipChangeOccured() { m_updateMoodOnce = true; }

void MODTarget::SetDpadIcons(MODTarget::eSidePanelIcon) {}

void MODTarget::RestoreLastDPadVisualState() {}

void MODTarget::SetTextButtonPressed(bool) {}
