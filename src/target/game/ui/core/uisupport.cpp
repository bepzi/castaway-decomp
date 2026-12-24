#include "target/game/ui/core/uisupport.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/global.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

UIButtonImages* UIButtonImages::instance = NULL;
CURTarget* CURTarget::s_SingletonCURTarget = NULL;

UIAUDIOTarget::UIAUDIOTarget()
{
    UI_OBJECT_BASE_INIT(UIAUDIOTarget, "UIAUDIOTarget");

    InstallSetVariableCommand("audio:");
    InstallGetVariableCommand("ALP_async_pending");
}

UIAUDIOTarget::~UIAUDIOTarget() { UIObjectBaseClean(); }

void UIAUDIOTarget::SetVariable(const char* szVar, const char* szValue)
{
    // POTENTIAL RETAIL BUG: null check after use
    int len = strlen(szVar);
    if (!len || !szVar || !szValue)
    {
        return;
    }

    char name[128];
    name[0] = 0;
    int colons = 0;
    int n = 0;
    for (int i = 0; i < len; i++)
    {
        if (szVar[i] == ':')
        {
            colons++;
        }
        else if (colons == 1)
        {
            name[n++] = szVar[i];
            name[n] = 0;
        }
    }

    int sample = m_pAudio->GetSound(name);
    if (sample)
    {
        m_pAudio->PlaySound(sample);
    }
}

char* UIAUDIOTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;
    if (strcmp("ALP_async_pending", szVar) == 0)
    {
        strcpy(retStr, GetAptAuxAsyncFlashLoadQueueEmpty() ? "0" : "1");
    }
    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

UIAnalog::UIAnalog()
{
    UI_OBJECT_BASE_INIT(UIAnalog, "UIAnalog");

    InstallGetVariableCommand("UIAnalog_exists");
    InstallGetVariableCommand("LeftAnalog_X");
    InstallGetVariableCommand("LeftAnalog_Y");
    InstallGetVariableCommand("RightAnalog_X");
    InstallGetVariableCommand("RightAnalog_Y");
}

UIAnalog::~UIAnalog() { UIObjectBaseClean(); }

char* UIAnalog::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    float fvalue;
    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    unsigned int filterId = _globals._pAptViewer->GetCurrentAptButtonFilter();

    if (strcmp("RightAnalog_X", szVar) == 0)
    {
        fvalue = pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_X, filterId);
        Sprintf(retStr, "%f", fvalue);
    }
    else if (strcmp("RightAnalog_Y", szVar) == 0)
    {
        fvalue = pCtrl->GetStick(E_STICK_RIGHT, E_STICK_AXIS_Y, filterId);
        Sprintf(retStr, "%f", fvalue);
    }
    else if (strcmp("LeftAnalog_X", szVar) == 0)
    {
        fvalue = pCtrl->GetStick(E_STICK_LEFT, E_STICK_AXIS_X, filterId);
        Sprintf(retStr, "%f", fvalue);
    }
    else if (strcmp("LeftAnalog_Y", szVar) == 0)
    {
        fvalue = pCtrl->GetStick(E_STICK_LEFT, E_STICK_AXIS_Y, filterId);
        Sprintf(retStr, "%f", fvalue);
    }
    else if (strcmp("UIAnalog_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

void UIButtonImages::Startup()
{
    if (!instance)
    {
        instance = new UIButtonImages;
        instance->DefineIDs();
        instance->AddRefAll();
    }
}

void UIButtonImages::Shutdown()
{
    if (instance)
    {
        instance->DelRefAll();
        SAFE_DELETE(instance);
    }
}

UIButtonImages::UIButtonImages()
{
    for (int i = 0; i < kNumButtonImages; i++)
    {
        buttonShaders[i] = NULL;
        buttonMinSizes[i] = 28.0f;
    }

    m_bDoneAddRef = false;
#if defined(EA_PLATFORM_REVOLUTION)
    m_button_platform = kButtonPlatformNintendo;
#else
    m_button_platform = kButtonPlatformPS2;
#endif

    if (m_button_platform == kButtonPlatformPS2 || m_button_platform == kButtonPlatformPS2CircleAccept)
    {
        buttonMinSizes[5] = 48.0f;
        buttonMinSizes[8] = 48.0f;
        buttonMinSizes[13] = 48.0f;
    }
    if (m_button_platform == kButtonPlatformNintendo)
    {
        buttonMinSizes[4] = 50.0f;
        buttonMinSizes[9] = 50.0f;
        buttonMinSizes[11] = 50.0f;
        buttonMinSizes[12] = 50.0f;
        buttonMinSizes[14] = 50.0f;
        buttonMinSizes[16] = 50.0f;
    }
}

UIButtonImages::~UIButtonImages() {}

void UIButtonImages::DefineIDs()
{
    if (m_button_platform == kButtonPlatformNintendo)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        buttonShaderIDs[0] = kShader_button_wii_z;
        buttonShaderIDs[1] = kShader_button_wii_b;
        buttonShaderIDs[2] = kShader_button_wii_analog;
        buttonShaderIDs[3] = kShader_button_wii_dpad;
        buttonShaderIDs[4] = kShader_button_wii_dpad;
        buttonShaderIDs[5] = kShader_button_wii_1;
        buttonShaderIDs[6] = kShader_button_wii_c;
        buttonShaderIDs[7] = kShader_button_wii_1;
        buttonShaderIDs[8] = kShader_button_wii_2;
        buttonShaderIDs[9] = kShader_button_wii_banalog;
        buttonShaderIDs[10] = kShader_button_wii_dpadd;
        buttonShaderIDs[11] = kShader_button_wii_cminus;
        buttonShaderIDs[12] = kShader_button_wii_c;
        buttonShaderIDs[13] = kShader_button_wii_2;
        buttonShaderIDs[14] = kShader_button_wii_ca;
        buttonShaderIDs[15] = kShader_button_wii_dpadu;
        buttonShaderIDs[16] = kShader_button_wii_zdpad;
        buttonShaderIDs[17] = kShader_button_wii_analog;
        buttonShaderIDs[18] = kShader_button_wii_dpadl;
        buttonShaderIDs[19] = kShader_button_wii_b;
        buttonShaderIDs[20] = kShader_button_wii_dpadr;
        buttonShaderIDs[21] = kShader_button_wii_dpadl;
        buttonShaderIDs[22] = kShader_button_wii_dpadr;
        buttonShaderIDs[23] = kShader_button_wii_dpadl;
        buttonShaderIDs[24] = kShader_button_wii_dpadr;
        buttonShaderIDs[25] = kShader_button_wii_dpadu;
        buttonShaderIDs[26] = kShader_button_wii_dpadd;
        buttonShaderIDs[27] = kShader_button_wii_a;
        buttonShaderIDs[28] = kShader_wii_icon_pause;
        buttonShaderIDs[29] = kShader_wii_icon_tools;
        buttonShaderIDs[30] = kShader_wii_icon_inventory;
        buttonShaderIDs[31] = kShader_wii_icon_simswitcher;
        buttonShaderIDs[32] = kShader_wii_icon_relationships;
        buttonShaderIDs[33] = kShader_wii_icon_daytimer;
        buttonShaderIDs[34] = kShader_button_wii_small_c;
#else
        buttonShaderIDs[0] = kShader_button_ngc_a;
        buttonShaderIDs[1] = kShader_button_ngc_b;
        buttonShaderIDs[2] = kShader_cntr_ngc_lanl;
        buttonShaderIDs[3] = kShader_cntr_ngc_dpad;
        buttonShaderIDs[4] = kShader_cntr_ngc_ranl;
        buttonShaderIDs[5] = kShader_cntr_ngc_strt;
        buttonShaderIDs[6] = kShader_button_ngc_x;
        buttonShaderIDs[7] = kShader_button_ngc_y;
        buttonShaderIDs[8] = kShader_button_ngc_z;
        buttonShaderIDs[9] = kShader_button_ngc_y;
        buttonShaderIDs[10] = kShader_button_ngc_y;
        buttonShaderIDs[11] = kShader_button_ngc_l;
        buttonShaderIDs[12] = kShader_button_ngc_r;
        buttonShaderIDs[13] = kShader_button_ngc_z;
        buttonShaderIDs[14] = kShader_button_ngc_z;
        for (int x = 15; x < kNumButtonImages; x++)
        {
            buttonShaderIDs[x] = kShader_empty;
        }
#endif
    }
    else if (m_button_platform == kButtonPlatformXBox)
    {
        buttonShaderIDs[0] = kShader_button_xbx_a;
        buttonShaderIDs[1] = kShader_button_xbx_b;
        buttonShaderIDs[2] = kShader_cntr_xbx_lanl;
        buttonShaderIDs[3] = kShader_cntr_xbx_dpad;
        buttonShaderIDs[4] = kShader_cntr_xbx_ranl;
        buttonShaderIDs[5] = kShader_cntr_xbx_strt;
        buttonShaderIDs[6] = kShader_button_xbx_x;
        buttonShaderIDs[7] = kShader_button_xbx_y;
        buttonShaderIDs[8] = kShader_cntr_xbx_whit;
        buttonShaderIDs[9] = kShader_cntr_xbx_whit;
        buttonShaderIDs[10] = kShader_button_xbx_black;
        buttonShaderIDs[11] = kShader_button_xbx_l;
        buttonShaderIDs[12] = kShader_button_xbx_r;
        buttonShaderIDs[13] = kShader_cntr_xbx_back;
        buttonShaderIDs[14] = kShader_cntr_xbx_back;
        for (int x = 15; x < kNumButtonImages; x++)
        {
            buttonShaderIDs[x] = kShader_empty;
        }
        LocalizeXBoxImages();
    }
    else if (m_button_platform == kButtonPlatformPS2CircleAccept)
    {
        buttonShaderIDs[0] = kShader_os;
        buttonShaderIDs[1] = kShader_xs;
        buttonShaderIDs[2] = kShader_cntr_ps2_lanl;
        buttonShaderIDs[3] = kShader_cntr_ps2_dpad;
        buttonShaderIDs[4] = kShader_cntr_ps2_ranl;
        buttonShaderIDs[5] = kShader_cntr_ps2_strt;
        buttonShaderIDs[6] = kShader_triangles;
        buttonShaderIDs[7] = kShader_squares;
        buttonShaderIDs[8] = kShader_cntr_ps2_slct;
        buttonShaderIDs[9] = kShader_l2;
        buttonShaderIDs[10] = kShader_r2;
        buttonShaderIDs[11] = kShader_l1;
        buttonShaderIDs[12] = kShader_r1;
        buttonShaderIDs[13] = kShader_cntr_ps2_slct;
        buttonShaderIDs[14] = kShader_l2;
        for (int x = 15; x < kNumButtonImages; x++)
        {
            buttonShaderIDs[x] = kShader_empty;
        }
    }
    else
    {
        buttonShaderIDs[0] = kShader_xs;
        buttonShaderIDs[1] = kShader_triangles;
        buttonShaderIDs[2] = kShader_cntr_ps2_lanl;
        buttonShaderIDs[3] = kShader_cntr_ps2_dpad;
        buttonShaderIDs[4] = kShader_cntr_ps2_ranl;
        buttonShaderIDs[5] = kShader_cntr_ps2_strt;
        buttonShaderIDs[6] = kShader_squares;
        buttonShaderIDs[7] = kShader_os;
        buttonShaderIDs[8] = kShader_cntr_ps2_slct;
        buttonShaderIDs[9] = kShader_l2;
        buttonShaderIDs[10] = kShader_r2;
        buttonShaderIDs[11] = kShader_l1;
        buttonShaderIDs[12] = kShader_r1;
        buttonShaderIDs[13] = kShader_cntr_ps2_slct;
        buttonShaderIDs[14] = kShader_l2;
        for (int x = 15; x < kNumButtonImages; x++)
        {
            buttonShaderIDs[x] = kShader_empty;
        }
        LocalizePS2Images();
    }
}

void UIButtonImages::AddRefAll()
{
    for (int i = 0; i < kNumButtonImages; i++)
    {
        _shaderman.AddRefAsync(buttonShaderIDs[i]);
    }
    m_bDoneAddRef = true;
}

void UIButtonImages::DelRefAll()
{
    for (int i = 0; i < kNumButtonImages; i++)
    {
        _shaderman.DelRefAsync(buttonShaderIDs[i], EResourceManager::ENABLE_CACHING);
    }
    m_bDoneAddRef = false;
}

ERShader* UIButtonImages::GetButtonShader(int id)
{
    if (!instance)
    {
        return NULL;
    }
    if (!instance->buttonShaders[id])
    {
        instance->buttonShaders[id] = (ERShader*)_shaderman.GetRef(instance->buttonShaderIDs[id]);
    }
    return instance->buttonShaders[id];
}

float UIButtonImages::GetButtonMinSize(int id)
{
    if (!instance)
    {
        return 0.0f;
    }
    return instance->buttonMinSizes[id];
}

void UIButtonImages::LocalizeXBoxImages()
{
    if (!instance)
    {
        Startup();
    }

    if (instance->m_button_platform != kButtonPlatformXBox)
    {
        return;
    }

    if (instance->m_bDoneAddRef)
    {
        _shaderman.DelRefAsync(instance->buttonShaderIDs[2], EResourceManager::ENABLE_CACHING);
        _shaderman.DelRefAsync(instance->buttonShaderIDs[4], EResourceManager::ENABLE_CACHING);
        _shaderman.DelRefAsync(instance->buttonShaderIDs[11], EResourceManager::ENABLE_CACHING);
        _shaderman.DelRefAsync(instance->buttonShaderIDs[12], EResourceManager::ENABLE_CACHING);
    }

    switch (_quickdataman.GetCurrentLanguage())
    {
        case kLanguageFrench:
            instance->buttonShaderIDs[2] = kShader_cntr_xbx_lanl_g;
            instance->buttonShaderIDs[4] = kShader_cntr_xbx_ranl_d;
            instance->buttonShaderIDs[11] = kShader_button_xbx_l_g;
            instance->buttonShaderIDs[12] = kShader_button_xbx_l_d;
            break;
        case kLanguageItalian:
            instance->buttonShaderIDs[2] = kShader_cntr_xbx_lanl_s;
            instance->buttonShaderIDs[4] = kShader_cntr_xbx_ranl_d;
            instance->buttonShaderIDs[11] = kShader_button_xbx_l_s;
            instance->buttonShaderIDs[12] = kShader_button_xbx_l_d;
            break;
        case kLanguageSpanish:
            instance->buttonShaderIDs[2] = kShader_cntr_xbx_lanl_i;
            instance->buttonShaderIDs[4] = kShader_cntr_xbx_ranl_d;
            instance->buttonShaderIDs[11] = kShader_button_xbx_l_i;
            instance->buttonShaderIDs[12] = kShader_button_xbx_l_d;
            break;
        case kLanguageSwedish:
            instance->buttonShaderIDs[2] = kShader_cntr_xbx_lanl_v;
            instance->buttonShaderIDs[4] = kShader_cntr_xbx_ranl_h;
            instance->buttonShaderIDs[11] = kShader_button_xbx_l_v;
            instance->buttonShaderIDs[12] = kShader_button_xbx_l_h;
            break;
        default:
            instance->buttonShaderIDs[2] = kShader_cntr_xbx_lanl;
            instance->buttonShaderIDs[4] = kShader_cntr_xbx_ranl;
            instance->buttonShaderIDs[11] = kShader_button_xbx_l;
            instance->buttonShaderIDs[12] = kShader_button_xbx_r;
            break;
    }

    if (instance->m_bDoneAddRef)
    {
        _shaderman.AddRefAsync(instance->buttonShaderIDs[2]);
        _shaderman.AddRefAsync(instance->buttonShaderIDs[4]);
        _shaderman.AddRefAsync(instance->buttonShaderIDs[11]);
        _shaderman.AddRefAsync(instance->buttonShaderIDs[12]);
    }
}

void UIButtonImages::LocalizePS2Images()
{
    if (!instance)
    {
        Startup();
    }

    if (instance->m_button_platform != kButtonPlatformPS2)
    {
        return;
    }

    if (instance->m_bDoneAddRef)
    {
        _shaderman.DelRefAsync(instance->buttonShaderIDs[2], EResourceManager::ENABLE_CACHING);
        _shaderman.DelRefAsync(instance->buttonShaderIDs[4], EResourceManager::ENABLE_CACHING);
    }

    switch (_quickdataman.GetCurrentLanguage())
    {
        case kLanguageFrench:
            instance->buttonShaderIDs[2] = kShader_cntr_ps2_lanl_g;
            instance->buttonShaderIDs[4] = kShader_cntr_ps2_ranl_d;
            break;
        default:
            instance->buttonShaderIDs[2] = kShader_cntr_ps2_lanl;
            instance->buttonShaderIDs[4] = kShader_cntr_ps2_ranl;
            break;
    }

    if (instance->m_bDoneAddRef)
    {
        _shaderman.AddRefAsync(instance->buttonShaderIDs[2]);
        _shaderman.AddRefAsync(instance->buttonShaderIDs[4]);
    }
}

CURTarget::CURTarget()
    : m_bIsVisible(false)
    , m_CurrentPixelX(0)
    , m_CurrentPixelY(0)
    , m_PreviousPixelX(0)
    , m_PreviousPixelY(0)
    , m_ScreenLeftCursorCutoff(0)
    , m_ScreenRightCursorCutoff(SCREEN_WIDTH)
    , m_ScreenTopCursorCutoff(0)
    , m_ScreenBottomCursorCutoff(SCREEN_HEIGHT)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_AlphaValue(m_sAlphaValueMax)
#endif
    , m_CursorState(CURTarget::kCursorState_Arrow)
    , m_bUseClamping(false)
    , m_currentCURRefID(0)
{ UI_OBJECT_BASE_INIT(CURTarget, "CURTarget"); }

CURTarget::~CURTarget() {}

CURTarget* CURTarget::Instance()
{
    if (!s_SingletonCURTarget)
    {
        s_SingletonCURTarget = new CURTarget;
    }
    return s_SingletonCURTarget;
}

void CURTarget::Shutdown()
{
    if (s_SingletonCURTarget)
    {
        SAFE_DELETE(s_SingletonCURTarget);
    }
}

bool CURTarget::SetPosition(int x, int y)
{
    if (m_CurrentPixelX == x && m_CurrentPixelY == y)
    {
        return ClampCursor();
    }

    m_CurrentPixelX = x;
    m_CurrentPixelY = y;
    bool clamping_occured = ClampCursor();
    UpdateFlashWithPosition(m_CurrentPixelX, m_CurrentPixelY);
    return clamping_occured;
}

bool CURTarget::ClampCursor()
{
    if (!m_bUseClamping)
    {
        return false;
    }
    if (m_CurrentPixelX == m_PreviousPixelX && m_CurrentPixelY == m_PreviousPixelY)
    {
        return false;
    }

    if (m_CurrentPixelX >= m_ScreenLeftCursorCutoff && m_CurrentPixelX <= m_ScreenRightCursorCutoff &&
        m_CurrentPixelY >= m_ScreenTopCursorCutoff && m_CurrentPixelY <= m_ScreenBottomCursorCutoff)
    {
        m_PreviousPixelX = m_CurrentPixelX;
        m_PreviousPixelY = m_CurrentPixelY;
        return false;
    }

    if (m_CurrentPixelX > m_ScreenRightCursorCutoff)
    {
        m_CurrentPixelX = m_ScreenRightCursorCutoff;
    }
    if (m_CurrentPixelX < m_ScreenLeftCursorCutoff)
    {
        m_CurrentPixelX = m_ScreenLeftCursorCutoff;
    }
    if (m_CurrentPixelY > m_ScreenBottomCursorCutoff)
    {
        m_CurrentPixelY = m_ScreenBottomCursorCutoff;
    }
    if (m_CurrentPixelY < m_ScreenTopCursorCutoff)
    {
        m_CurrentPixelY = m_ScreenTopCursorCutoff;
    }

    m_PreviousPixelX = m_CurrentPixelX;
    m_PreviousPixelY = m_CurrentPixelY;
    return true;
}

void CURTarget::GetPosition(int& x, int& y)
{
    x = m_CurrentPixelX;
    y = m_CurrentPixelY;
}

void CURTarget::SetCursorCutoffs(int left, int right, int top, int bottom)
{
    m_ScreenLeftCursorCutoff = left;
    m_ScreenRightCursorCutoff = right;
    m_ScreenTopCursorCutoff = top;
    m_ScreenBottomCursorCutoff = bottom;
}

void CURTarget::GetCursorCutoffs(int& left, int& right, int& top, int& bottom)
{
    left = m_ScreenLeftCursorCutoff;
    right = m_ScreenRightCursorCutoff;
    top = m_ScreenTopCursorCutoff;
    bottom = m_ScreenBottomCursorCutoff;
}

void CURTarget::UpdateFlashWithPosition(int x, int y)
{
    char param1[8];
    char param2[8];
    Sprintf(param1, "%d", x);
    Sprintf(param2, "%d", y);
    const char* const params[2] = { param1, param2 };
    AptViewer_CallFunction("cursorSetPos", NULL, NULL, 2, params);
}

void CURTarget::AddVisibilityRef(int& refID, const char* action)
{
    refID = DoAddRemoveFromStack(true, refID, action);
    SetVisible(m_cursorStack[m_currentCURRefID].m_bOn);
    SetCursorHighlight(false);
}

void CURTarget::DelVisibilityRef(int& refID, const char* action)
{
    refID = DoAddRemoveFromStack(false, refID, action);
    SetVisible(m_cursorStack[m_currentCURRefID].m_bOn);
    SetCursorHighlight(false);
}

int CURTarget::DoAddRemoveFromStack(bool on, int refID, const char* action)
{
    E_ASSERT(refID >= 0);
    E_ASSERT(refID < kCursorStackSize);

    int retVal = 0;
    if (refID == 0)
    {
        m_currentCURRefID++; // POTENTIAL RETAIL BUG: can pass the last slot
        if (m_currentCURRefID < kCursorStackSize)
        {
            m_cursorStack[m_currentCURRefID].Set(m_currentCURRefID, on, action);
            retVal = m_currentCURRefID;
        }
        else
        {
            retVal = kCursorStackSize - 1;
        }
    }
    else if (refID > 0)
    {
        if (on != m_cursorStack[refID].m_bOn)
        {
            m_cursorStack[refID].Reset();
            if (refID == m_currentCURRefID)
            {
                while (m_currentCURRefID > 0 && m_cursorStack[m_currentCURRefID].m_refId == 0)
                {
                    m_currentCURRefID--;
                }
            }
            retVal = 0;
        }
        else if (refID != m_currentCURRefID)
        {
            m_cursorStack[refID].Reset();
            retVal = DoAddRemoveFromStack(on, 0, action);
        }
        else
        {
            retVal = refID;
        }
    }

    return retVal;
}

void CURTarget::SetVisible(bool visible)
{
    if (m_bIsVisible == visible)
    {
        return;
    }

    m_bIsVisible = visible;
    char c_value[16];
    if (visible)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        _pCtrlMan->ToggleDPD(true);
#endif
        Sprintf(c_value, "%s", "1");
    }
    else
    {
#if defined(EA_PLATFORM_REVOLUTION)
        _pCtrlMan->ToggleDPD(false);
#endif
        Sprintf(c_value, "%s", "0");
    }

    char* const param[1] = { c_value };
    AptViewer_CallFunction("cursorVisible", NULL, NULL, 1, param);
}

bool CURTarget::GetCursorHighlight() { return m_bHighlighted; }

void CURTarget::SetCursorState(CURTarget::CursorState state)
{
    if (m_CursorState != state)
    {
        m_CursorState = state;
        UpdateFlashCursor();
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
void CURTarget::SetCursorAlpha(int alpha)
{
    if (m_AlphaValue != alpha)
    {
        m_AlphaValue = alpha;
        UpdateFlashCursor();
    }
}

void CURTarget::SetCursorAlpha_Low() { SetCursorAlpha(m_sAlphaValueLow); }

void CURTarget::SetCursorAlpha_Max() { SetCursorAlpha(m_sAlphaValueMax); }
#endif

void CURTarget::SetCursorHighlight(bool highlight)
{
    if (m_bHighlighted != highlight)
    {
        m_bHighlighted = highlight;
        UpdateFlashCursor();
    }
}

void CURTarget::ToggleCursorHighlight() { SetCursorHighlight(!m_bHighlighted); }

void CURTarget::UpdateFlashCursor()
{
    char c_value[16];
    switch (m_CursorState)
    {
        case kCursorState_Arrow:
            Sprintf(c_value, "%s", m_bHighlighted ? "1" : "0");
            break;
        case kCursorState_Feet:
            Sprintf(c_value, "%s", "2");
            break;
        case kCursorState_Panning:
            Sprintf(c_value, "%s", "21");
            break;
        case kCursorState_Disabled:
            Sprintf(c_value, "%s", "22");
            break;
        default:
        {
            int value = m_CursorState * 2 - 1;
            if (m_bHighlighted)
            {
                value++;
            }
            Sprintf(c_value, "%d", value);
            break;
        }
    }

    char* const param[1] = { c_value };
    AptViewer_CallFunction("cursorHilite", NULL, NULL, 1, param);

#if defined(EA_PLATFORM_REVOLUTION)
    Sprintf(c_value, "%d", m_AlphaValue);
    char* const paramAlpha[1] = { c_value };
    AptViewer_CallFunction("cursorSetAlpha", NULL, NULL, 1, paramAlpha);
#endif
}
