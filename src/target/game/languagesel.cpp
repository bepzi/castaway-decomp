#include "target/game/languagesel.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiaudio.h"
#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vector.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_rfont.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/engine/utility/e_ctrl.h"
#include "target/game/assets/quickdatas.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcengine.h"
#endif

struct LanguageNames
{ VECTOR<ELocString> languageName; };

struct LanguageEntry
{
    int m_iLanguageIndex;
    int m_qlangId;
    unsigned int m_shaderId;
    ELocString m_languageLabel;
};

static LanguageEntry s_languageMenu[] = {
    { kLanguageEnglish, 0, kShader_flag_ukgd },     { kLanguageGerman, 2, kShader_flag_germ },
    { kLanguageFrench, 1, kShader_flag_frnc },      { kLanguageItalian, 4, kShader_flag_ital },
    { kLanguageSpanish, 3, kShader_flag_span },     { kLanguageDutch, 5, kShader_flag_dutc },
#if !defined(EA_PLATFORM_REVOLUTION)
    { kLanguageDanish, 8, kShader_flag_dans },      { kLanguageFinnish, 10, kShader_flag_finn },
    { kLanguageNorwegian, 9, kShader_flag_norw },   { kLanguageSwedish, 7, kShader_flag_swed },
    { kLanguagePolish, 6, kShader_flag_poln },
#endif
    { kLanguagePortuguese, 11, kShader_flag_port },
#if !defined(EA_PLATFORM_REVOLUTION)
    { kLanguageGreek, 12, kShader_flag_grce },
#endif
};
static const int kNumLanguages = sizeof(s_languageMenu) / sizeof(s_languageMenu[0]);

#if defined(EA_PLATFORM_REVOLUTION)
static const float kMenuTop = 0.15f;
static const float kIconSize = 38.4f;
#else
static const float kMenuTop = 0.1f;
static const float kIconSize = 32.0f;
#endif

static void SetLanguageEntries()
{
    const ERQTable<LanguageNames>* pTab;
    _globals.m_pUiData->GetTable("LanguageNames", &pTab);
    const VECTOR<ELocString>& languageNames = pTab->pData->languageName;
    if (languageNames.size() >= 1)
    {
        LanguageEntry* pEntry = s_languageMenu;
        for (int i = 0; i < kNumLanguages; i++, pEntry++)
        {
            pEntry->m_languageLabel = languageNames[pEntry->m_qlangId];
        }
    }
}

void LanguageSel::SetupMenuPane()
{
    ERFont* pFont = GetFont();
    float fFontSize = 16.0f;
    EVec2 vPos;
    m_pMenuPane->SetBackgroundShader(kShader_s2c_bg_gradient);
    EVec2 vIconSize(kIconSize / SCREEN_WIDTH, kIconSize / SCREEN_HEIGHT_NTSC);
    EVec2 vOffset(0.25f, kMenuTop);
    float xPadding = 0.15f + vIconSize.x / 2.0f;
    float yPadding = vIconSize.y;
    vPos = vOffset;

    IconItem* pSelIcon = new IconItem();
    pSelIcon->SetDrawBeforeApt(true);
    pSelIcon->SetValue(kNumLanguages);
    pSelIcon->SetShader(kShader_whitelight);
    EVec2 selIconPos(vOffset);
    selIconPos.x += 0.13f;
    pSelIcon->SetPos(selIconPos);
    EVec2 vIconSelSize(vIconSize);
    vIconSelSize.x *= 6.3f;
    pSelIcon->SetSize(vIconSelSize);
    pSelIcon->SetAlpha(0.1f);
    m_pMenuPane->AddItem(pSelIcon);

    for (int i = 0; i < kNumLanguages; i++)
    {
        MenuItem* pMenuItem = new MenuItem();
        pMenuItem->SetValue(i);
        pMenuItem->SetText(s_languageMenu[i].m_languageLabel);
        pMenuItem->SetFont(pFont);
        pMenuItem->SetFontSize(fFontSize);
        EVec2 tPos(vPos);
        tPos.x += xPadding;
        pMenuItem->SetPos(tPos);
        pMenuItem->SetDrawBeforeApt(true);
        pMenuItem->Enable(true);
        m_pMenuPane->AddItem(pMenuItem);

        IconItem* pIcon = new IconItem();
        pIcon->SetValue(i);
        pIcon->SetShader(s_languageMenu[i].m_shaderId);
        pIcon->SetPos(vPos);
        pIcon->SetSize(vIconSize);
        pIcon->SetDrawBeforeApt(true);
        m_pMenuPane->AddItem(pIcon);

        vPos.y += yPadding;
    }
    SetUsesApt(false);
}

void LanguageSel::Startup()
{
    m_pSimsUIData = _quickdataman.AddRef(kQuickData_simsui, NULL, 0);
    m_pUrbzUIData = _quickdataman.AddRef(kQuickData_urbzui, NULL, 0);
    SetLanguageEntries();
    m_pFont = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    SetDefaultFont(m_pFont);
    SetDefaultTextFontSize(14.0f);
    SetDefaultMenuFontSize(16.0f);
    SetDefaultButtonFontSize(18.0f);
    SetDefaultTextStyle(kWhiteWithDropShadow);
    SetDefaultMenuStyle(kNormalMenuText);
    SetDefaultButtonStyle(kWhiteWithDropShadow);

    m_pMenuPane = new MenuPane(0, kNumLanguages + 2, 0, 0);
    AddPane(m_pMenuPane);
    SetupMenuPane();
    m_pMenuPane->SetButtonContext("lang");
    m_pMenuPane->SetMenuWidth(m_pMenuPane->CalculateMenuWidthPixels());

    m_iCurrentItem = 0;
#if !defined(EA_PLATFORM_REVOLUTION)
    int currentLanguage = _quickdataman.GetCurrentLanguage();
    for (int i = 0; i < kNumLanguages; i++)
    {
        if (s_languageMenu[i].m_iLanguageIndex == currentLanguage)
        {
            m_iCurrentItem = i;
        }
    }
#endif
    m_iDefaultItem = m_iCurrentItem;
    m_pMenuPane->SetSelectedMenuItem(m_iCurrentItem);
    m_pMenuPane->SetSelected(kIcon, m_iCurrentItem + 1);
    IconItem* markerIcon = m_pMenuPane->GetIconItem(0);
    IconItem* selIcon = m_pMenuPane->GetIconItem(m_iCurrentItem + 1);
    if (markerIcon && selIcon)
    {
        float yPos = selIcon->GetPosY();
        markerIcon->SetPosY(yPos);
    }
}

void LanguageSel::Shutdown()
{
    LanguageEntry* pEntry = s_languageMenu;
    for (int i = 0; i < kNumLanguages; i++, pEntry++)
    {
        pEntry->m_languageLabel.SetPtr(NULL);
    }
    SAFE_DEL_REF(m_pFont);
    SAFE_DEL_REF(m_pSimsUIData);
    SAFE_DEL_REF(m_pUrbzUIData);
    WrapperShutdown();
    m_pMenuPane = NULL;
}

void LanguageSel::Reset()
{
    m_iShowMenu = 0;
    WrapperReset();
    MenuPaneShow();
    m_bWaitingForShowMenu = false;
    m_bDone = false;
}

void LanguageSel::MakeMenuSelection(int selValue)
{
    int selectedLanguage = s_languageMenu[selValue].m_iLanguageIndex;
    _quickdataman.SetCurrentLanguage(selectedLanguage);
#if defined(EA_PLATFORM_REVOLUTION)
    NGCSetLanguage(selectedLanguage);
#endif
    if (_quickdataman.GetRef(kQuickData_simsui))
    {
        _quickdataman.Reload(kQuickData_simsui);
    }
    if (_quickdataman.GetRef(kQuickData_urbzui))
    {
        _quickdataman.Reload(kQuickData_urbzui);
    }
    if (_quickdataman.GetRef(kQuickData_createasim))
    {
        _quickdataman.Reload(kQuickData_createasim);
    }
    m_bDone = true;
    MenuPaneHide();
}

void LanguageSel::Update()
{
    if (m_bDone)
    {
        return;
    }
    WrapperUpdate();

    unsigned int button = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    int numControllers = _pCtrlMan->GetControllerCount();
#else
    int numControllers = 1;
#endif
    for (int controllerId = 0; controllerId < numControllers; controllerId++)
    {
        EController* ctrl = _pCtrlMan->GetController(controllerId);
        button |= ctrl->GetBtnPressedMask(EController::kIgnoreFilters);
    }

    int selValue = m_pMenuPane->GetSelectedMenuItemValue();
    int enabledItemIndex = selValue;
    if ((button & E_BTN_DPAD_UP) || (button & E_BTN_DPAD_DOWN))
    {
        if (button & E_BTN_DPAD_UP)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
            enabledItemIndex--;
            if (enabledItemIndex < 0)
            {
                enabledItemIndex = kNumLanguages - 1;
            }
        }
        else
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
            enabledItemIndex++;
            if (enabledItemIndex >= kNumLanguages)
            {
                enabledItemIndex = 0;
            }
        }
        m_pMenuPane->SetSelectedMenuItem(enabledItemIndex);
        m_pMenuPane->SetSelected(kIcon, enabledItemIndex + 1);
        m_iCurrentItem = enabledItemIndex;
        IconItem* markerIcon = m_pMenuPane->GetIconItem(0);
        IconItem* selIcon = m_pMenuPane->GetIconItem(enabledItemIndex + 1);
        if (markerIcon && selIcon)
        {
            float yPos = selIcon->GetPosY();
            markerIcon->SetPosY(yPos);
        }
    }
    else if (button & E_BTN_X)
    {
        if (IsMenuReady())
        {
            int selectItem = m_pMenuPane->GetSelectedMenuItemValue();
            MakeMenuSelection(selectItem);
            UIAUDIO::Instance()->PlaySound(kSample_ui_select);
        }
    }
}

void LanguageSel::Draw(ERC* prc) { WrapperDraw(m_bWaitingForShowMenu ? NULL : prc); }

void LanguageSel::MenuPaneShow()
{
    m_iShowMenu++;
    WrapperRestoreMessageHandler();
    m_bWaitingForShowMenu = true;
    m_pMenuPane->EnableDraw();
}

void LanguageSel::MenuPaneHide()
{
    m_iShowMenu--;
    m_pMenuPane->DisableDraw();
    WrapperRemoveMessageHandler();
}
