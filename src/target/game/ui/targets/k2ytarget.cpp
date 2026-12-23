#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/k2ytarget.h"
#include "target/game/cas/caslistener.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "common/engine/manager/e_quickdataman.h"
#include "target/game/ui/core/uirouter.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"

unsigned short* EmptyString = (unsigned short*)L" ";
unsigned short* K2YTarget::m_currentEntryPtr;

static const int kMaxKeyboardWorkItems = 10;
static const int kKeyboardScratchStringSize = 20;
static const int kNumKeyboardKeysPerRow = 12;
static const int kKeyboardKeyNameSize = 32;
static const int kKeyboardReturnStringSize = 64;

K2YTarget::KeyboardWorkOrder::KeyboardWorkOrder()
{
    m_TitleLookup = NULL;
    m_DefaultText = NULL;
    m_DestinationString = NULL;
}

void K2YTarget::KeyboardWorkOrder::Initialize(char* titleLookup,
                                              const unsigned short* defaultText,
                                              unsigned short* destinationString)
{
    m_TitleLookup = titleLookup;
    m_DefaultText = defaultText;
    m_DestinationString = destinationString;
}

K2YTarget::KeyboardInputItem::KeyboardInputItem()
{
    m_TitleLookup = NULL;
    m_ScratchSpaceString = NULL;
    m_DestinationString = NULL;
}

K2YTarget::KeyboardInputItem::~KeyboardInputItem() {}

K2YTarget::K2YTarget()
    : m_screenLoaded(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(52, "k2ySel", 0, 0)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &K2YTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &K2YTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &K2YTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &K2YTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);

    m_className = "K2YTarget";
    UIObjectBaseInit();

    m_Mode = eK2yboardMode_EnteringText;
    m_workItems = NULL;
    m_numWorkItems = 1;
    m_currentEntryPtr = NULL;
    m_RouterSetVariable = NULL;
    m_Initialized = false;

    InstallCommandsAndTests();
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorTracker.SetEdgeFuzziness(8);
#endif
    _gpAptViewer->AnalogOnlyNavigation(true);
}

void K2YTarget::InstallCommandsAndTests()
{
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand("K2Y_exists");
    InstallGetVariableCommand("K2Y_name_length");
    InstallGetVariableCommand("K2Y_get_max_length");
    InstallGetVariableCommand("K2Y_player_num");
    InstallGetVariableCommand("K2Y_mode");
    InstallGetVariableCommand("K2Y_kb0_row0");
    InstallGetVariableCommand("K2Y_kb0_row1");
    InstallGetVariableCommand("K2Y_kb0_row2");
    InstallGetVariableCommand("K2Y_kb0_row3");
    InstallGetVariableCommand("K2Y_kb1_row0");
    InstallGetVariableCommand("K2Y_kb1_row1");
    InstallGetVariableCommand("K2Y_kb1_row2");
    InstallGetVariableCommand("K2Y_kb1_row3");
    InstallGetVariableCommand("K2Y_kb2_row0");
    InstallGetVariableCommand("K2Y_kb2_row1");
    InstallGetVariableCommand("K2Y_kb2_row2");
    InstallGetVariableCommand("K2Y_kb2_row3");

    InstallGetLocalizableCommand("K2Y_title");
    InstallGetLocalizableCommand("K2Y_first_name");
    InstallGetLocalizableCommand("K2Y_last_name");

    InstallSetVariableCommand("K2Y_rgKey");
    InstallSetVariableCommand("K2Y_back");
    InstallSetVariableCommand("K2Y_add");
    InstallSetVariableCommand("K2Y_space");
    InstallSetVariableCommand("K2Y_enter");
    InstallSetVariableCommand("K2Y_exit");
    InstallSetVariableCommand("K2Y_rgOffSetX");
    InstallSetVariableCommand("K2Y_rgOffSetY");
    InstallSetVariableCommand("K2Y_Rollover");

    InstallAudio("K2Y_UI_BROWSE_KBD_SAMPLE", kSample_ui_browse_kbd);
    InstallAudio("K2Y_UI_BACK_SAMPLE", kSample_ui_back);
    InstallAudio("K2Y_UI_SELECT_SAMPLE", kSample_ui_select);
    InstallAudio("K2Y_UI_OUT_OF_BOUNDS_SAMPLE", kSample_ui_out_of_bounds);
    InstallAudio("K2Y_UI_CANCEL_SAMPLE", kSample_ui_cancel);
    InstallAudio("K2Y_UI_ROLLOVER_SAMPLE", kSample_ui_rollover);
    InstallAudio("K2Y_UI_OPEN_SAMPLE", kSample_ui_open);
}

K2YTarget::~K2YTarget()
{
    if (m_screenLoaded)
    {
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_K2Y);
        UISimulatorSupport::play_sound(kSample_ui_close_sub);
        m_screenLoaded = false;
    }

    UIObjectBaseClean();
    CleanupEntry();
    CleanupRouterString();

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "K2YTarget::~K2YTarget");
    }
#endif

    _gpAptViewer->AnalogOnlyNavigation(false);
}

void K2YTarget::CleanupRouterString()
{
    if (m_RouterSetVariable)
    {
        SimsAptFreeFunc(m_RouterSetVariable);
        m_RouterSetVariable = NULL;
    }
    m_RouterSetVariable = NULL;
}

void K2YTarget::CommitEntry()
{
    for (int i = 0; i < m_numWorkItems; i++)
    {
        ewcscpy(m_workItems[i].m_DestinationString, m_workItems[i].m_ScratchSpaceString);
    }
}

void K2YTarget::CleanupEntry()
{
    if (m_workItems)
    {
        for (int i = 0; i < m_numWorkItems; i++)
        {
            if (m_workItems[i].m_ScratchSpaceString)
            {
                SimsAptFreeFunc(m_workItems[i].m_ScratchSpaceString);
                m_workItems[i].m_ScratchSpaceString = NULL;
                m_workItems[i].m_ScratchSpaceString = NULL;
            }

            if (m_workItems[i].m_TitleLookup)
            {
                SimsAptFreeFunc(m_workItems[i].m_TitleLookup);
                m_workItems[i].m_TitleLookup = NULL;
                m_workItems[i].m_TitleLookup = NULL;
            }
        }
        SAFE_DELETE_ARR(m_workItems);
    }

    m_numWorkItems = 0;
    m_currentEntryPtr = NULL;
}

void K2YTarget::SetRouterCompletionString(char* routerSetVariable)
{
    if (routerSetVariable)
    {
        CleanupRouterString();
        m_RouterSetVariable = (char*)SimsAptMalloc(strlen(routerSetVariable) + 1);
        strcpy(m_RouterSetVariable, routerSetVariable);
    }
}

void K2YTarget::InvokeRouterAcceptCommand()
{
    if (m_RouterSetVariable)
    {
        m_Initialized = false;
        _globals.m_pRouter->SetVariable(m_RouterSetVariable, "next");
    }
}

void K2YTarget::InvokeRouterCancelCommand()
{
    if (m_RouterSetVariable)
    {
        m_Initialized = false;
        _globals.m_pRouter->SetVariable(m_RouterSetVariable, "prev");
    }
}

void K2YTarget::Update()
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

void K2YTarget::SetVariable(const char* szCommand, const char* szParams)
{
    const unsigned short* pChar;
    if (!m_Initialized)
    {
        return;
    }

    if (strcmp("K2Y_back", szCommand) == 0)
    {
        if (m_currentEntryPtr)
        {
            int len = ewcslen(m_currentEntryPtr);
            if (len)
            {
                m_currentEntryPtr[len - 1] = 0;
                UIAUDIO::Instance()->PlaySound(kSample_ui_back);
            }
            else
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            }
        }
    }
    else if (strcmp("K2Y_add", szCommand) == 0)
    {
        pChar = _globals.GetNewUIString(szParams, NULL);
        if (pChar && m_currentEntryPtr)
        {
            unsigned int maxLen = GetCurrentMaxLength();
            if (ewcslen(m_currentEntryPtr) < maxLen)
            {
                ewcscat(m_currentEntryPtr, pChar);
                UIAUDIO::Instance()->PlaySound(kSample_ui_select);
            }
        }
    }
    else if (strcmp("K2Y_space", szCommand) == 0)
    {
        if (m_currentEntryPtr)
        {
            ewcscat(m_currentEntryPtr, (const unsigned short*)L"_");
            UIAUDIO::Instance()->PlaySound(kSample_ui_select);
        }
    }
    else if (strcmp("K2Y_enter", szCommand) == 0)
    {
        int next = m_currentWorkItem + 1;
        if (next < m_numWorkItems)
        {
            m_currentWorkItem = next;
            m_currentEntryPtr = m_workItems[next].m_ScratchSpaceString;
        }
        else
        {
            CommitEntry();
            InvokeRouterAcceptCommand();
        }

        UIAUDIO::Instance()->PlaySound(kSample_ui_select);
    }
    else if (strcmp("K2Y_exit", szCommand) == 0)
    {
        if (m_currentWorkItem > 0)
        {
            int prev = m_currentWorkItem - 1;
            m_currentWorkItem = prev;
            m_currentEntryPtr = m_workItems[prev].m_ScratchSpaceString;
        }
        else
        {
            InvokeRouterCancelCommand();
        }

        UIAUDIO::Instance()->PlaySound(kSample_ui_select);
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
    else if (strcmp("K2Y_Rollover", szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
}

char* K2YTarget::GetVariable(const char* szVar)
{
    char* pStr;
    int keybits;
    char* retStr = (char*)SimsAptMalloc(kKeyboardReturnStringSize);
    int i = 0;
    retStr[0] = 0;

    if (strcmp("K2Y_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }
    else if (!m_Initialized)
    {
        return retStr;
    }
    else if (strcmp("K2Y_player_num", szVar) == 0)
    {
        Snprintf(retStr, kKeyboardReturnStringSize, "%d", 0);
    }
    else if (strcmp("K2Y_name_length", szVar) == 0)
    {
        Snprintf(retStr, kKeyboardReturnStringSize, "%d", ewcslen(m_currentEntryPtr));
    }
    else if (strcmp("K2Y_get_max_length", szVar) == 0)
    {
        Snprintf(retStr, kKeyboardReturnStringSize, "%d", GetCurrentMaxLength());
    }
    else if (strcmp("K2Y_at_maximum_length", szVar) == 0)
    {
        int maxed = 0;
        unsigned int maxLen = GetCurrentMaxLength();
        if (ewcslen(m_currentEntryPtr) + 1 > maxLen)
        {
            maxed = 1;
        }
        Snprintf(retStr, kKeyboardReturnStringSize, "%d", maxed);
    }
    else if (strncmp("K2Y_kb", szVar, 6) == 0)
    {
        int kb = 0;
        int row = 0;
        ((char*)szVar)[7] = 0;
        Sscanf(szVar + 6, "%d", &kb);
        Sscanf(szVar + 11, "%d", &row);

        keybits = GetKeybits(kb, row);
        for (i = 0; i < kNumKeyboardKeysPerRow; i++)
        {
            int bit = keybits & 1;
            keybits >>= 1;
            strcat(retStr, bit == 0 ? "0" : "1");
        }
        retStr[i] = 0;
    }
    else if (strcmp("K2Y_mode", szVar) == 0)
    {
        switch (m_Mode)
        {
            case eK2yboardMode_EnteringText:
                strcpy(retStr, "0");
                break;
            case eK2yboardMode_Accepting:
                strcpy(retStr, "3");
                break;
            case eK2yboardMode_Cancelling:
                strcpy(retStr, "4");
                break;
        }
    }

    int len = strlen(retStr);
    retStr[kKeyboardReturnStringSize - 1] = 0;
    return retStr;
}

unsigned short* K2YTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr;
    unsigned short* outString;
    wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (!m_Initialized)
    {
        return wideStr;
    }

    if (strcmp("K2Y_title", szVar) == 0)
    {
        const char* title = m_workItems[m_currentWorkItem].m_TitleLookup;
        if (title)
        {
            ewcscpy(wideStr, _globals.GetNewUIString(title, NULL));
        }
    }
    else if (strcmp("K2Y_current_entry", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("k2y_current_entry", NULL));
    }
    else if (strcmp("K2Y_first_name", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("k2y_first_name", NULL));
    }
    else if (strcmp("K2Y_last_name", szVar) == 0)
    {
        ewcscpy(wideStr, _globals.GetNewUIString("k2y_last_name", NULL));
    }

    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);

    outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

int K2YTarget::GetKeybits(int kb, int row)
{
    int retVal = 0;
    char psName[kKeyboardKeyNameSize];
    char temp[kKeyboardKeyNameSize];
    char useName[kKeyboardKeyNameSize];

    strcpy(psName, "k2y_");
    Snprintf(temp, kKeyboardKeyNameSize, "%1d", kb);
    temp[kKeyboardKeyNameSize - 1] = 0;
    strcat(psName, temp);

    Snprintf(temp, kKeyboardKeyNameSize, "%1d", row);
    temp[kKeyboardKeyNameSize - 1] = 0;
    strcat(psName, temp);

    BString2 key;
    for (int i = kNumKeyboardKeysPerRow - 1; i >= 0; i--)
    {
        strcpy(useName, psName);
        Snprintf(temp, kKeyboardKeyNameSize, "%2.2d", i);
        temp[kKeyboardKeyNameSize - 1] = 0;
        strcat(useName, temp);
        key = _globals.GetNewUIString(useName, NULL);

        retVal <<= 1;
        if (key.length() == 1 && key.compare((const unsigned short*)L"_", 0) &&
            key.compare((const unsigned short*)L" ", 0) && key.compare((const unsigned short*)L"<", 0) &&
            key.compare((const unsigned short*)L">", 0) && key.compare((const unsigned short*)L"$", 0))
        {
            retVal |= 1;
        }
    }

    return retVal;
}

void K2YTarget::StartUp(K2YTarget::KeyboardWorkOrder* workOrder, int numOrders, K2YTarget::K2Y_INPUT_MAXIMUM input_max)
{
    if (numOrders < 1)
    {
        return;
    }

    if (numOrders > kMaxKeyboardWorkItems)
    {
        numOrders = kMaxKeyboardWorkItems;
    }

    CleanupEntry();
    m_numWorkItems = numOrders;
    m_Mode = eK2yboardMode_EnteringText;
    m_currentWorkItem = 0;
    m_workItems = new KeyboardInputItem[numOrders];

    for (int i = 0; i < numOrders; i++)
    {
        if (i == 0)
        {
            m_workItems[i].m_MaxStringLength = CalculateMaxLengthFromEnum(input_max);
        }
        else
        {
            m_workItems[i].m_MaxStringLength = CalculateMaxLengthFromEnum(K2Y_GENERIC_NAME);
        }

        char* title = workOrder->m_TitleLookup;
        m_workItems[i].m_TitleLookup = (char*)SimsAptMalloc(strlen(title) + 1);
        strcpy(m_workItems[i].m_TitleLookup, title);

        m_workItems[i].m_ScratchSpaceString =
            (unsigned short*)SimsAptMalloc(kKeyboardScratchStringSize * sizeof(*m_workItems[i].m_ScratchSpaceString));
        if (ewcslen(workOrder->m_DefaultText) < kKeyboardScratchStringSize - 1)
        {
            ewcscpy(m_workItems[i].m_ScratchSpaceString, workOrder->m_DefaultText);
        }
        else
        {
            ewcscpy(m_workItems[i].m_ScratchSpaceString, EmptyString);
        }

        m_workItems[i].m_DestinationString = workOrder->m_DestinationString;
        workOrder++;
    }

    m_currentEntryPtr = m_workItems[0].m_ScratchSpaceString;
    if (!m_screenLoaded)
    {
        _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_K2Y);
        UISimulatorSupport::play_sound(kSample_ui_open_sub);
        m_screenLoaded = true;
    }

    m_Initialized = true;
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "K2YTarget::ShowCursor");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#endif
}

unsigned int K2YTarget::CalculateMaxLengthFromEnum(K2YTarget::K2Y_INPUT_MAXIMUM input_max)
{
    if (input_max == K2Y_SIM_NAME)
    {
        switch (_quickdataman.GetCurrentLanguage())
        {
            case kLanguageFrench:
            case kLanguageSpanish:
            case kLanguageDutch:
            case kLanguageDanish:
            case kLanguageNorwegian:
            case kLanguageFinnish:
                return 8;
            default:
                return 15;
        }
    }
    else if (input_max == K2Y_PET_NAME)
    {
        switch (_quickdataman.GetCurrentLanguage())
        {
            case kLanguageFrench:
            case kLanguageGerman:
            case kLanguageItalian:
            case kLanguageSpanish:
            case kLanguageDutch:
            case kLanguageDanish:
            case kLanguageNorwegian:
            case kLanguageFinnish:
                return 10;
            default:
                return 15;
        }
    }
    return 15;
}

unsigned short* K2YTarget::GetCurrentEntry()
{
    if (m_currentEntryPtr)
    {
        return m_currentEntryPtr;
    }
    return EmptyString;
}

unsigned int K2YTarget::GetCurrentMaxLength() { return m_workItems[m_currentWorkItem].m_MaxStringLength; }
