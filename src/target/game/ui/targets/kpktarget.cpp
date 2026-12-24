#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/cas/caslistener.h"
#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/structdrawcbparams.h"
#include "common/engine/resource/e_rfont.h"
#include "target/game/ui/core/uirouter.h"

class KPKTarget : public UIObjectBase, public CasListener
{
public:
    static const int kMaxStringLength = 256;
    enum
    {
        kCharsPerDash = 4
    };

public:
    KPKTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
#if defined(EA_PLATFORM_REVOLUTION)
    virtual void Update();
#endif
    virtual ~KPKTarget();
    void DrawUserText(ERC* prc, const structDrawCBparams* params);
    void MakeDisplayString();
    void InvokeRouterAcceptCommand();
    void InvokeRouterCancelCommand();
    void CreateInvalidCodeDialog();

private:
    HelpDialog m_HelpDialog;
    int m_inputLength;
    unsigned short* m_pDest;
    const unsigned short* m_header;
    bool (*m_testFunc)(unsigned short*);
    unsigned short m_userString[kMaxStringLength];
    unsigned short m_displayString[kMaxStringLength];
    unsigned int m_editIndex;
    bool m_Initialized;
    bool m_screenLoaded;
    bool m_allowUptoCount;
    char* m_RouterSetVariable;
    bool m_pollDoneCalled;
    ELocString m_CursorString;
    bool m_suppressDashes;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

static const char* const KPK_exists = "KPK_exists";
static const char* const K2Y_exists = "K2Y_exists";
static const char* const KPK_more = "KPK_more";
static const char* const KPK_valid = "KPK_valid";
static const char* const KPK_left = "KPK_left";
static const char* const KPK_right = "KPK_right";
static const char* const KPK_bs = "KPK_bs";
static const char* const KPK_add = "KPK_add";
static const char* const KPK_quit = "KPK_quit";
static const char* const KPK_exit = "KPK_exit";
static const char* const KPK_done = "KPK_done";
static const char* const KPK_user_text = "KPK_user_text";
static const char* const KPK_header = "KPK_header";

KPKTarget::KPKTarget()
#if defined(EA_PLATFORM_REVOLUTION)
    : m_WiiMoteToGridInteractor(0, NULL, NULL, NULL), m_CursorTracker(0, 0, 0, 0)
#endif
{
    UI_OBJECT_BASE_INIT(KPKTarget, "KPKTarget");
    m_CursorString = _globals.GetNewUIString("k2y_cursor", NULL);

#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("K2Y_rgKey");
    InstallSetVariableCommand("K2Y_rgOffSetX");
    InstallSetVariableCommand("K2Y_rgOffSetY");
#else
    InstallGetVariableCommand(KPK_exists);
    InstallGetVariableCommand(K2Y_exists);
    InstallGetVariableCommand(KPK_more);
    InstallGetVariableCommand(KPK_valid);
    InstallGetVariableCommand(KPK_left);
    InstallGetVariableCommand(KPK_right);
    InstallGetVariableCommand(KPK_bs);

    InstallSetVariableCommand(KPK_add);
    InstallSetVariableCommand(KPK_quit);
    InstallSetVariableCommand(KPK_exit);
    InstallSetVariableCommand(KPK_done);

    InstallGetLocalizableCommand(KPK_user_text);
    InstallGetLocalizableCommand(KPK_header);
#endif

    if (m_initialized)
    {
        m_userDrawCBFtor = new CBFunctor2<ERC*, structDrawCBparams*>();
        *m_userDrawCBFtor = makeFunctor((CBFunctor2<ERC*, structDrawCBparams*>*)NULL, *this, &KPKTarget::DrawUserText);
        m_pUserDrawCBTable->InstallEntry(KPK_user_text, m_userDrawCBFtor, m_className);
    }

    InstallAudio("KPK_Browse", 0);
    InstallAudio("KPK_Bounds", 0);
    InstallAudio("KPK_Select", 0);
    InstallAudio("KPK_Cancel", 0);
    InstallAudio("KPK_Back", 0);
    InstallAudio("KPK_Forward", 0);

    m_header = (const unsigned short*)L"A3AURBABNIIR6JAF6X11I783";
    m_pDest = (unsigned short*)L"111Z111ARRQR1II7B6G";

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "K2YTarget::ShowCursor");
    }
#endif
}

KPKTarget::~KPKTarget()
{
    if (m_screenLoaded)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_K2Y);
        m_screenLoaded = false;
    }
    UIObjectBaseClean();
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "K2YTarget::~K2YTarget");
    }
#endif
}

void KPKTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (!m_Initialized)
    {
        return;
    }

    if (varcmp(KPK_add, szCommand))
    {
        if ((int)ewcslen(m_userString) >= m_inputLength)
        {
            return;
        }

        unsigned short newChar[2] = { 0, 0 };
        UTF8ToUCS2(szParams, 1, newChar);

        int i = 0;
        unsigned short pTmp[kMaxStringLength] = { 0 };
        for (i = 0; i < kMaxStringLength; i++)
        {
            pTmp[i] = 0;
        }

        unsigned short* pSrc = m_userString;
        unsigned short* pDst = pTmp;
        i = 0;
        int chars = ewcslen(pSrc);

        while (chars && i < chars && i < (int)m_editIndex)
        {
            *pDst++ = *pSrc++;
            i++;
        }

        ewcscat(pDst, newChar);
        if (i < chars)
        {
            ewcscat(pDst, pSrc);
        }

        ewcscpy(m_userString, pTmp);
        m_editIndex++;
        MakeDisplayString();
    }
    else if (varcmp(KPK_quit, szCommand))
    {
        InvokeRouterCancelCommand();
    }
    else if (varcmp(KPK_exit, szCommand))
    {
        if (m_testFunc && m_testFunc(m_userString))
        {
            ewcscpy(m_pDest, m_userString);
            InvokeRouterAcceptCommand();
            m_pollDoneCalled = true;
        }
        else
        {
            CreateInvalidCodeDialog();
        }
    }
    else if (varcmp(KPK_done, szCommand))
    {
        m_pollDoneCalled = true;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("K2Y_rgKey", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (strcmp("K2Y_rgOffSetX", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (strcmp("K2Y_rgOffSetY", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
#endif
}

char* KPKTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;
    if (!m_Initialized)
    {
        return retStr;
    }

    if (varcmp(KPK_more, szVar))
    {
        strcpy(retStr, (int)ewcslen(m_userString) == m_inputLength ? "0" : "1");
    }
    else if (varcmp(KPK_left, szVar))
    {
        bool moved = false;
        if (m_editIndex != 0)
        {
            m_editIndex--;
            moved = true;
            MakeDisplayString();
        }
        strcpy(retStr, moved ? "1" : "0");
    }
    else if (varcmp(KPK_right, szVar))
    {
        bool moved = false;
        if (ewcslen(m_userString) > m_editIndex)
        {
            m_editIndex++;
            moved = true;
            MakeDisplayString();
        }
        strcpy(retStr, moved ? "1" : "0");
    }
    else if (varcmp(KPK_bs, szVar))
    {
        bool moved = false;
        unsigned int size = ewcslen(m_userString);
        if (size != 0)
        {
            int moves = kMaxStringLength - 1 - m_editIndex;
            if (m_editIndex != 0)
            {
                ewcsncpy(&m_userString[m_editIndex - 1], &m_userString[m_editIndex], moves);
            }
            moved = true;
            if (m_editIndex != 0)
            {
                m_editIndex--;
            }
            MakeDisplayString();
        }

        strcpy(retStr, moved ? "1" : "0");
    }
    else if (varcmp(KPK_valid, szVar))
    {
        bool valid = false;
        int useLength = m_inputLength;
        if (m_allowUptoCount)
        {
            useLength = ewcslen(m_userString);
            if (useLength == 0)
            {
                useLength = 8;
            }
        }

        if (useLength == (int)ewcslen(m_userString))
        {
            valid = true;
        }
        strcpy(retStr, valid ? "1" : "0");
    }
    else if (varcmp(KPK_exists, szVar) || varcmp(K2Y_exists, szVar))
    {
        strcpy(retStr, "loaded");
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* KPKTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;
    if (!m_Initialized)
    {
        return wideStr;
    }

    if (varcmp(KPK_user_text, szVar))
    {
        ewcscpy(wideStr, m_displayString);
    }
    else if (varcmp(KPK_header, szVar))
    {
        ewcscpy(wideStr, m_header);
    }

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

#if defined(EA_PLATFORM_REVOLUTION)
void KPKTarget::Update()
{
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
}
#endif

void KPKTarget::DrawUserText(ERC* prc, const structDrawCBparams* params)
{
    AptParagraph paragraph;
    EVec4 vColor(0.20703125f, 0.24609375f, 0.60546875f, 1.0f);
    EVec2 vTL(params->TL->x, params->TL->y);
    EVec2 vBR(params->BR->x, params->BR->y);
    vTL.x = -50.0f;
    vBR.x = 690.0f;

    float ew = 0.2f;
    float drawAreaWidth = params->BR->x - params->TL->x;
    drawAreaWidth *= 1.0f - ew;

    float fontSize = 14.0f;
    paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Center, m_displayString);
    float printWidth = paragraph.GetPrintWidth();
    while (printWidth > drawAreaWidth && fontSize > 9.0f)
    {
        fontSize -= 0.2f;
        paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Center, m_displayString);
        printWidth = paragraph.GetPrintWidth();
    }

    EMat4 mat;
    mat.Id();
    mat.PostScale(1.0f + ew, 1.0f, 1.0f);
    mat.PostTranslate((SCREEN_WIDTH * ew) / -2.0f, 0.0f, 0.0f);

    _globals.m_pFont->SetColor(vColor);
    paragraph.Draw(prc, &mat, params->nColourScale, params->nColourTranslate);
}

void KPKTarget::MakeDisplayString()
{
    int dashCounter = 0;
    unsigned short dashString[8];
    ewcscpy(dashString, (const unsigned short*)L"-");
    int lenDashString = ewcslen(dashString);

    int i;
    for (i = 0; i < kMaxStringLength; i++)
    {
        m_displayString[i] = 0;
    }

    unsigned short* pSrc = m_userString;
    unsigned short* pDst = m_displayString;
    i = 0;
    int chars = ewcslen(pSrc);
    while (chars && i < chars && i < (int)m_editIndex)
    {
        i++;
        *pDst++ = *pSrc++;
        dashCounter++;
        if (i < chars && !m_suppressDashes && dashCounter % kCharsPerDash == 0)
        {
            ewcscpy(pDst, dashString);
            pDst += lenDashString;
        }
    }

    if (i < m_inputLength && m_CursorString.IsValid())
    {
        ewcscat(pDst, (const unsigned short*)m_CursorString);
        pDst += ewcslen((const unsigned short*)m_CursorString);
    }

    if (i >= chars)
    {
        return;
    }

    unsigned short resetFontString[32];
    ewcscpy(resetFontString, (const unsigned short*)L"<COLOR_FF353F9B>");
    ewcscat(pDst, resetFontString);
    pDst += ewcslen(resetFontString);

    while (i < chars)
    {
        i++;
        *pDst++ = *pSrc++;
        dashCounter++;
        if (i < chars && !m_suppressDashes && dashCounter % kCharsPerDash == 0)
        {
            ewcscpy(pDst, dashString);
            pDst += lenDashString;
        }
    }
}

void KPKTarget::InvokeRouterAcceptCommand()
{
    if (m_RouterSetVariable)
    {
        m_Initialized = false;
        _globals.m_pRouter->SetVariable(m_RouterSetVariable, "next");
    }
}

void KPKTarget::InvokeRouterCancelCommand()
{
    if (m_RouterSetVariable)
    {
        m_Initialized = false;
        _globals.m_pRouter->SetVariable(m_RouterSetVariable, "prev");
    }
}

void KPKTarget::CreateInvalidCodeDialog()
{
    m_HelpDialog.m_useWarningIcon = true;
    m_HelpDialog.SpawnHelpDialog("warning", "cap_msg_code_invalid", NULL, true, "ok");
}
