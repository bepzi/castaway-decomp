#include "target/game/ui/targets/cas_personal_target.h"
#include "target/game/cas/casmediator.h"
#include "target/game/cas/cassimrenderer.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "target/game/global.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/core/e_string.h"
#include "target/game/aptviewer.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/shaders.h"


CASPersonalTarget::CASPersonalTarget(CasMediator& mediator, bool bLoadPersonality)
    : m_bLoadPersonality(bLoadPersonality)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(68, "CAS_cprSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &CASPersonalTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &CASPersonalTarget::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &CASPersonalTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &CASPersonalTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &CASPersonalTarget::Draw);
    m_className = "CASPersonalTarget";
    UIObjectBaseInit();
    InstallSetVariableCommand("CAS_subnav");
    InstallGetLocalizableCommand("CAS_ScreenTitle");
    InstallGetLocalizableCommand("CAS_SubselectName");
    InstallGetLocalizableCommand("CAS_done");
    InstallGetVariableCommand("CAS_cpr_neatVal");
    InstallGetVariableCommand("CAS_cpr_outgoingVal");
    InstallGetVariableCommand("CAS_cpr_activeVal");
    InstallGetVariableCommand("CAS_cpr_playfulVal");
    InstallGetVariableCommand("CAS_cpr_niceVal");
    InstallGetVariableCommand("CAS_cap_aspVal");
    InstallGetVariableCommand("CAS_cpr_exportDone");
    InstallSetVariableCommand("CAS_cpr_neatVal");
    InstallSetVariableCommand("CAS_cpr_outgoingVal");
    InstallSetVariableCommand("CAS_cpr_activeVal");
    InstallSetVariableCommand("CAS_cpr_playfulVal");
    InstallSetVariableCommand("CAS_cpr_niceVal");
    InstallSetVariableCommand("CAS_cpr_exportDone");
    InstallSetVariableCommand("CAS_cpr_animate");
    InstallSetVariableCommand("CAS_cap_aspVal");
    InstallSetVariableCommand("CAS_cpr_rgKey");
    InstallSetVariableCommand("CAS_cpr_rgOffSetX");
    InstallSetVariableCommand("CAS_cpr_rgOffSetY");
    InstallSetVariableCommand("CAS_cpr_rgSizeX");
    InstallSetVariableCommand("CAS_cpr_rgSizeY");
    InstallSetVariableCommand("CAS_cpr_Rollover");
    InstallGetLocalizableCommand("CAS_cpr_signName0");
    InstallGetLocalizableCommand("CAS_cpr_signName1");
    InstallGetLocalizableCommand("CAS_cpr_signName2");
    InstallGetLocalizableCommand("CAS_cpr_signName3");
    InstallGetLocalizableCommand("CAS_cpr_signName4");
    InstallGetLocalizableCommand("CAS_cpr_signName5");
    InstallGetLocalizableCommand("CAS_cpr_signName6");
    InstallGetLocalizableCommand("CAS_cpr_signName7");
    InstallGetLocalizableCommand("CAS_cpr_signName8");
    InstallGetLocalizableCommand("CAS_cpr_signName9");
    InstallGetLocalizableCommand("CAS_cpr_signName10");
    InstallGetLocalizableCommand("CAS_cpr_signName11");
    InstallGetLocalizableCommand("CAS_cpr_textSloppy");
    InstallGetLocalizableCommand("CAS_cpr_textNeat");
    InstallGetLocalizableCommand("CAS_cpr_textShy");
    InstallGetLocalizableCommand("CAS_cpr_textOutgoing");
    InstallGetLocalizableCommand("CAS_cpr_textLazy");
    InstallGetLocalizableCommand("CAS_cpr_textActive");
    InstallGetLocalizableCommand("CAS_cpr_textSerious");
    InstallGetLocalizableCommand("CAS_cpr_textPlayful");
    InstallGetLocalizableCommand("CAS_cpr_textGrouchy");
    InstallGetLocalizableCommand("CAS_cpr_textNice");
    InstallGetLocalizableCommand("CAS_cap_highScore");
    InstallGetLocalizableCommand("CAS_cap_description0");
    InstallGetLocalizableCommand("CAS_cap_description1");
    InstallGetLocalizableCommand("CAS_cap_description2");
    InstallGetLocalizableCommand("CAS_cap_description3");
    InstallGetLocalizableCommand("CAS_cap_description4");
    Install2DObject("CAS_cap_itemShader0", kShader_empty, 0);
    Install2DObject("CAS_cap_itemShader1", kShader_empty, 0);
    Install2DObject("CAS_cap_itemShader2", kShader_empty, 0);
    Install2DObject("CAS_cap_itemShader3", kShader_empty, 0);
    Install2DObject("CAS_cap_itemShader4", kShader_empty, 0);
    InstallUpdate(UIUpdateTable::eHighPriority);

    memset(m_nSavedPersVal, 0, sizeof(m_nSavedPersVal));
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (m_bLoadPersonality)
    {
        Install2DObject("PER_titleIcon", kShader_personality, 0);
        pUISM->LoadUIScreen(UIScreenID_CAS_CPR);
    }
    else
    {
        Install2DObject("ASP_titleIcon", kShader_aspiration, 0);
        pUISM->LoadUIScreen(UIScreenID_CAS_CAP);
    }
    mediator.AddListener(this);
}

CASPersonalTarget::~CASPersonalTarget()
{
    GetMediator()->RemoveListener(this);
    UIScreenManager* pUISM = _globals.m_pUIScreenManager;
    if (m_bLoadPersonality)
    {
        pUISM->UnloadUIScreen(UIScreenID_CAS_CPR);
    }
    else
    {
        pUISM->UnloadUIScreen(UIScreenID_CAS_CAP);
    }
    UIObjectBaseClean();
}

void CASPersonalTarget::SetVariable(const char* szCommand, const char* szParams)
{
    signed char curVal = AtoI(szParams);
    if (varcmp("CAS_cpr_neatVal", szCommand))
    {
        m_nSavedPersVal[3] = curVal;
    }
    else if (varcmp("CAS_cpr_outgoingVal", szCommand))
    {
        m_nSavedPersVal[0] = curVal;
    }
    else if (varcmp("CAS_cpr_activeVal", szCommand))
    {
        m_nSavedPersVal[4] = curVal;
    }
    else if (varcmp("CAS_cpr_playfulVal", szCommand))
    {
        m_nSavedPersVal[2] = curVal;
    }
    else if (varcmp("CAS_cpr_niceVal", szCommand))
    {
        m_nSavedPersVal[1] = curVal;
    }
    else if (varcmp("CAS_cpr_animate", szCommand))
    {
        HandlePersonalityAnimation(szParams);
    }
    else if (varcmp("CAS_cpr_exportDone", szCommand))
    {
        unsigned int nZodiacSign = ComputeZodiacSignFromSimDesc(m_nSavedPersVal);
        char szZodiacSignNum[3];
        Snprintf(szZodiacSignNum, 3, "%d", nZodiacSign);
        szZodiacSignNum[2] = 0;
        char* const szParams[1] = { szZodiacSignNum };
        AptViewer_CallFunction("cprSetSign", NULL, NULL, 1, szParams);
    }
    else if (!varcmp("CAS_cap_aspVal", szCommand))
    {
        if (varcmp("CAS_subnav", szCommand))
        {
            if (!m_bLoadPersonality)
            {
                char itemNumStr[3];
                char directionStr[3];
                strncpy(itemNumStr, szParams, 2);
                strncpy(directionStr, szParams + 2, 2);
                itemNumStr[2] = 0;
                directionStr[2] = 0;
                int itemNum = AtoI(itemNumStr);
                int direction = AtoI(directionStr);
                SetVariableSubnav(UIScreenID_CAS_CAP, itemNum, direction);
            }
        }
#if defined(EA_PLATFORM_REVOLUTION)
        else if (strcmp("CAS_cpr_rgKey", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.AddKey(szParams);
        }
        else if (strcmp("CAS_cpr_rgOffSetX", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
        }
        else if (strcmp("CAS_cpr_rgOffSetY", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
        }
        else if (strcmp("CAS_cpr_rgSizeX", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
        }
        else if (strcmp("CAS_cpr_rgSizeY", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
        }
#endif
        else if (strcmp("CAS_cpr_Rollover", szCommand) == 0)
        {
            if (_globals.m_pOptionsRecon->m_bRumble)
            {
                _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
            }
        }
    }
}

void CASPersonalTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

void CASPersonalTarget::HandlePersonalityAnimation(const char* szParams)
{
    CasSimRenderer* animRenderer = GetMediator()->GetSimRenderer();
    if (animRenderer)
    {
        animRenderer->PlayPersonalityAnim(ConvertFromPersonalityTextToEnum(szParams));
    }
}

signed short CASPersonalTarget::ConvertFromPersonalityTextToEnum(const char* personalityStr)
{
    if (varcmp("Sloppy", personalityStr))
        return 0;
    if (varcmp("Neat", personalityStr))
        return 1;
    if (varcmp("Shy", personalityStr))
        return 2;
    if (varcmp("Outgoing", personalityStr))
        return 3;
    if (varcmp("Lazy", personalityStr))
        return 4;
    if (varcmp("Active", personalityStr))
        return 5;
    if (varcmp("Serious", personalityStr))
        return 6;
    if (varcmp("Playful", personalityStr))
        return 7;
    if (varcmp("Grouchy", personalityStr))
        return 8;
    if (varcmp("Nice", personalityStr))
        return 9;
    return 5;
}

char* CASPersonalTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    CasSimDescription* pSimDesc = GetMediator()->GetEditSimDescription();
    if (!pSimDesc)
    {
        return retStr;
    }
    if (varcmp("CAS_cpr_neatVal", szVar))
    {
        Snprintf(retStr, 0x20, "%d", pSimDesc->GetPersonalityValue(kPersonalityNeat));
    }
    else if (varcmp("CAS_cpr_outgoingVal", szVar))
    {
        Snprintf(retStr, 0x20, "%d", pSimDesc->GetPersonalityValue(kPersonalityOutgoing));
    }
    else if (varcmp("CAS_cpr_activeVal", szVar))
    {
        Snprintf(retStr, 0x20, "%d", pSimDesc->GetPersonalityValue(kPersonalityActive));
    }
    else if (varcmp("CAS_cpr_playfulVal", szVar))
    {
        Snprintf(retStr, 0x20, "%d", pSimDesc->GetPersonalityValue(kPersonalityPlayful));
    }
    else if (varcmp("CAS_cpr_niceVal", szVar))
    {
        Snprintf(retStr, 0x20, "%d", pSimDesc->GetPersonalityValue(kPersonalityNice));
    }
    else if (varcmp("CAS_cpr_exportDone", szVar))
    {
        unsigned int nZodiacSign = ComputeZodiacSignFromSimDesc(pSimDesc->GetPersonalityArray());
        char szZodiacSignNum[3];
        Snprintf(szZodiacSignNum, 3, "%d", nZodiacSign);
        szZodiacSignNum[2] = 0;
        char* const szParams[1] = { szZodiacSignNum };
        AptViewer_CallFunction("cprSetSign", NULL, NULL, 1, szParams);
    }
    else if (varcmp("CAS_cap_aspVal", szVar))
    {
        Snprintf(retStr, 0x20, "0");
    }
    retStr[0x1f] = 0;
    strlen(retStr);
    return retStr;
}

unsigned short* CASPersonalTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[4096];
    widestring[0] = 0;
    if (*szVar == '0' || *szVar == '1')
    {
        szVar++;
    }
    if (strncmp("CAS_cpr_signName", szVar, 0x10) == 0)
    {
        short signNum = AtoI(szVar + 0x10);
        ParseSignText(signNum, widestring);
    }
    else if (strncmp("CAS_cpr_text", szVar, 0xc) == 0)
    {
        ParsePersonalityText(szVar, widestring);
    }
    else if (strncmp("CAS_cap_description", szVar, 0x13) == 0)
    {
        short aspNum = AtoI(szVar + 0x13);
        ParseDescriptionText(aspNum, widestring);
    }
    else if (varcmp("CAS_cap_highScore", szVar))
    {
        ewcscpy(widestring, _globals.GetNewUIString("cas_asp_high", NULL));
    }
    else if (varcmp("CAS_ScreenTitle", szVar))
    {
        if (m_bLoadPersonality)
        {
            ewcscpy(widestring, _globals.GetNewUIString("cas_title_personality", NULL));
        }
        else
        {
            ewcscpy(widestring, _globals.GetNewUIString("cas_title_aspirations", NULL));
        }
    }
    else if (varcmp("CAS_SubselectName", szVar))
    {
        int itemNum = AtoI(szVar + 0x11);
        GetLocalizableSubnav(UIScreenID_CAS_CAP, itemNum, widestring);
    }
    else if (varcmp("CAS_done", szVar))
    {
        ewcscpy(widestring, _globals.GetNewUIString("cas_done", NULL));
    }
    else
    {
        return NULL;
    }
    unsigned short* pResultString;
    ewcslen(widestring);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    ewcslen(widestring);
    pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void CASPersonalTarget::ParseSignText(short signNum, unsigned short* outStr)
{
    switch (signNum)
    {
        case 0:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_aries"));
            break;
        case 1:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_taurus"));
            break;
        case 2:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_gemini"));
            break;
        case 3:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_cancer"));
            break;
        case 4:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_leo"));
            break;
        case 5:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_virgo"));
            break;
        case 6:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_libra"));
            break;
        case 7:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_scorpio"));
            break;
        case 8:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_sagittarius"));
            break;
        case 9:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_capricorn"));
            break;
        case 10:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_aquarius"));
            break;
        case 11:
            ewcscpy(outStr, _globals.GetPDAString("zodiac_pisces"));
            break;
        default:
            ewcscpy(outStr, (const unsigned short*)L"");
            break;
    }
}

void CASPersonalTarget::ParseDescriptionText(short, unsigned short* outStr)
{ ewcscpy(outStr, (const unsigned short*)L""); }

void CASPersonalTarget::ParsePersonalityText(const char* personalityText, unsigned short* outStr)
{
    if (varcmp("CAS_cpr_textSloppy", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_1sloppy"));
    }
    else if (varcmp("CAS_cpr_textNeat", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_1neat"));
    }
    else if (varcmp("CAS_cpr_textShy", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_2shy"));
    }
    else if (varcmp("CAS_cpr_textOutgoing", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_2outgoing"));
    }
    else if (varcmp("CAS_cpr_textLazy", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_3lazy"));
    }
    else if (varcmp("CAS_cpr_textActive", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_3active"));
    }
    else if (varcmp("CAS_cpr_textSerious", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_4serious"));
    }
    else if (varcmp("CAS_cpr_textPlayful", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_4playful"));
    }
    else if (varcmp("CAS_cpr_textGrouchy", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_5grouchy"));
    }
    else if (varcmp("CAS_cpr_textNice", personalityText))
    {
        ewcscpy(outStr, _globals.GetPDAString("personality_5nice"));
    }
}

void CASPersonalTarget::SetVariableSubnav(UIScreenID, int, int) {}

void CASPersonalTarget::GetLocalizableSubnav(UIScreenID, int, unsigned short*) {}

signed char CASPersonalTarget::GetSavedPersVal(signed char i) { return m_nSavedPersVal[i]; }
