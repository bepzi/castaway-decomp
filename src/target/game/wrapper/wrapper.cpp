#include "target/game/wrapper/wrapper.h"
#include "common/base/core/e_debug.h"
#include <EASTL/vector.h>
#include <EASTL/algorithm.h>
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "target/game/global.h"
#include "target/game/aptviewer.h"
#include "common/engine/graphics/e_rc.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/base/e_standard_macros.h"


struct Style
{
    EVec4 color;
    bool dropShadow;
};

static char* s_pButtonName[WrapperPaneBase::kNumButtons] = { "accept",   "decline",  "alt1", "alt2",
                                                             "flipper1", "flipper2", "walls" };
static Style s_style[10] = {
    { _WHITE, 0 }, { _BLUEBLACK, 0 }, { _BLUE, 0 }, { _DK_GREAY, 0 }, { _LT_GREAY, 0 },
    { _WHITE, 1 }, { _YELLOW, 1 },    { _BLUE, 0 }, { _WHITE, 0 },    { _ORANGE, 0 },
};
static bool s_bStyleInited;
ERFont* Wrapper::s_pDefaultFont;
float Wrapper::s_fDefaultTextFontSize;
float Wrapper::s_fDefaultMenuFontSize;
float Wrapper::s_fDefaultButtonFontSize;
ItemStyle Wrapper::s_defaultTextStyle;
ItemStyle Wrapper::s_defaultButtonStyle;
ItemStyle Wrapper::s_defaultMenuStyle;

static void DrawIcon(ERC* prc, EVec2& rPos, EVec2& rSize, EVec4& vColor, ERShader* pShader)
{
    EVec2 vPos(rPos);
    vPos.x -= 0.5f * rSize.x;
    vPos.y -= 0.5f * rSize.y;
    pShader->Select(prc, 0);
    if (vColor[3] != 1.0f)
    {
        prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
    }
    prc->Rect(vPos, EVec2(vPos.x + rSize.x, vPos.y + rSize.y), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), vColor, 0.0f);
    if (vColor[3] != 1.0f)
    {
        prc->DisableRasterModes(E_RASTER_ALPHABLEND, 0);
    }
}

void TextBaseItem::Startup()
{
    PaneItem::Startup();
    m_textBlock.SetFont(Wrapper::GetDefaultFont());
    m_textBlock.SetXPosCentered(true);
    m_textBlock.SetYPosCentered(true);
    m_textBlock.SetCenterJustify();
    m_textBlock.SetVerticalCenter(true);
    m_textBlock.SetLineGap(0.00223f);
}

void TextBaseItem::Draw(ERC* prc, float fAlpha)
{
    if (IsEnabled())
    {
        ItemStyle oldStyle = GetStyle();
        float oldSize = GetFontSize();
        if (IsSelected())
        {
            SetFontSize(1.178f * oldSize);
            if (oldStyle != kNotSelectable)
            {
                SetStyle(kSelectedMenuText);
            }
        }
        m_textBlock.DrawText(prc, fAlpha);
        if (IsSelected())
        {
            SetFontSize(oldSize);
            SetStyle(oldStyle);
        }
    }
}

void TextBaseItem::SetText(const unsigned short* pText)
{
    if (pText != NULL)
    {
        m_textBlock.SetText(pText);
        SetDirtySize(true);
    }
}

void TextBaseItem::SetStyle(ItemStyle itemStyle)
{
    m_itemStyle = itemStyle;
    if (!s_bStyleInited)
    {
        s_style[kWhite].color = _WHITE;
        s_style[kDarkBlue].color = _BLUEBLACK;
        s_style[kLightBlue].color = _BLUE;
        s_style[kDarkGrey].color = _DK_GREAY;
        s_style[kLightGrey].color = _LT_GREAY;
        s_style[kWhiteWithDropShadow].color = _WHITE;
        s_style[kYellowWithDropShadow].color = _YELLOW;
        s_style[kNotSelectable].color = _BLUE;
        s_style[kNormalMenuText].color = _WHITE;
        s_style[kSelectedMenuText].color = _ORANGE;
        s_bStyleInited = true;
    }
    m_textBlock.SetColor(s_style[itemStyle].color);
    m_textBlock.SetDropShadow(s_style[itemStyle].dropShadow);
}

void TextItem::Startup()
{
    TextBaseItem::Startup();
    SetStyle(Wrapper::GetDefaultTextStyle());
    SetFontSize(Wrapper::GetDefaultTextFontSize());
}

void MenuItem::Startup()
{
    TextBaseItem::Startup();
    SetStyle(Wrapper::GetDefaultMenuStyle());
    SetFontSize(Wrapper::GetDefaultMenuFontSize());
}

void ButtonItem::Startup()
{
    TextBaseItem::Startup();
    SetStyle(Wrapper::GetDefaultButtonStyle());
    SetFontSize(Wrapper::GetDefaultButtonFontSize());
}

void IconItem::Startup()
{
    PaneItem::Startup();
    m_pShader = NULL;
}

void IconItem::Shutdown() { ReleaseShader(); }

void IconItem::Draw(ERC* prc, float fAlpha)
{
    if (IsEnabled() && m_pShader != NULL && prc != NULL)
    {
        CalculateSize();
        EVec4 tColor(m_vColor);
        tColor.w = m_alpha * fAlpha;
        if (tColor.w != 0.0f)
        {
            DrawIcon(prc, m_vPos, m_vSize, tColor, m_pShader);
        }
    }
}

void IconItem::SetShader(unsigned int id) { m_pShader = _shaderman.AddRef(id, NULL, 0); }

void IconItem::ReleaseShader() { SAFE_DEL_REF(m_pShader); }

void WrapperPaneBase::Startup()
{
    m_itemList.clear();
    for (int i = 0; i < kNumButtons; i++)
    {
        m_pButton[i] = NULL;
    }
}

void WrapperPaneBase::Shutdown()
{
    SAFE_DEL_REF(m_pBackground);
    DeleteItemList();
    if (m_flags & kPaneButtonMask)
    {
        if (m_pContextName != NULL)
        {
            _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, m_pContextName);
        }
        else
        {
            _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, "");
        }
        for (int i = 0; i < kNumButtons; i++)
        {
            m_pButton[i] = NULL;
            if (m_flags & (kPaneFlagButtonAccept << i))
            {
                _globals._pAptViewer->CallFunction("destroyButton", NULL, NULL, 1, s_pButtonName[i]);
            }
        }
        _globals._pAptViewer->CallFunction("resetButtonContext", NULL, NULL, 0);
    }
}

void WrapperPaneBase::DrawBackground(ERC* prc)
{
    for (int i = 0; i < kNumButtons; i++)
    {
        ButtonItem* pButton = m_pButton[i];
        if (pButton != NULL && (m_flags & (kPaneFlagButtonAccept << i)) && pButton->IsWaitingToReset() &&
            pButton->IsGotAptPosX() && pButton->IsGotAptPosY())
        {
            if (m_pContextName != NULL)
            {
                _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, m_pContextName);
            }
            else
            {
                _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, "");
            }
            _globals._pAptViewer->CallFunction("resetButton", NULL, NULL, 1, s_pButtonName[i]);
            _globals._pAptViewer->CallFunction("resetButtonContext", NULL, NULL, 0);
            pButton->SetWaitingToReset(false);
        }
    }
    if (m_flags & kPaneFlagDrawEnabled)
    {
        if (m_pBackground != NULL)
        {
            m_pBackground->Select(prc, 0);
            float fAlpha = m_fAlpha * m_fBackgroundAlpha;
            if (fAlpha > 0.0f)
            {
                if (fAlpha != 1.0f)
                {
                    prc->EnableRasterModes(E_RASTER_ALPHABLEND, 0);
                }
                prc->Rect(m_vBackgroundTopLeft, m_vBackgroundBottomRight, EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                          EVec4(1.0f, 1.0f, 1.0f, fAlpha), 0.0f);
                if (fAlpha != 1.0f)
                {
                    prc->DisableRasterModes(E_RASTER_ALPHABLEND, 0);
                }
            }
        }
    }
}

void WrapperPaneBase::DrawItems(ERC* prc, bool bDrawBeforeApt)
{
    if (!IsDrawEnabled() || m_fAlpha == 0.0f)
    {
        return;
    }
    for (PaneItem** itemIter = m_itemList.begin(); itemIter != m_itemList.end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        if (bDrawBeforeApt == pItem->IsDrawBeforeApt())
        {
            pItem->Draw(prc, m_fAlpha);
        }
    }
}

void WrapperPaneBase::SetSelected(ItemType type, int enabledItemIndex)
{
    PaneItem** itemIter;
    int iEnabledItemIndex = 0;
    for (itemIter = m_itemList.begin(); itemIter != m_itemList.end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        if (pItem->IsType(type))
        {
            pItem->Deselect();
            if (pItem->IsEnabled())
            {
                if (iEnabledItemIndex == enabledItemIndex)
                {
                    pItem->Select();
                }
                iEnabledItemIndex++;
            }
        }
    }
}

PaneItem* WrapperPaneBase::GetSelectedItem(ItemType type)
{
    for (PaneItem** itemIter = m_itemList.begin(); itemIter != m_itemList.end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        if (pItem->IsType(type) && pItem->IsSelected())
        {
            return pItem;
        }
    }
    return NULL;
}

PaneItem* WrapperPaneBase::GetItemByValue(ItemType type, int iValue)
{
    for (PaneItem** itemIter = m_itemList.begin(); itemIter != m_itemList.end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        if (pItem->IsType(type) && pItem->GetValue() == iValue)
        {
            return pItem;
        }
    }
    return NULL;
}

PaneItem* WrapperPaneBase::GetItem(ItemType type, int index)
{
    PaneItem** itemIter;
    int iItemIndex = 0;
    for (itemIter = m_itemList.begin(); itemIter != m_itemList.end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        if (pItem->IsType(type))
        {
            if (iItemIndex == index)
            {
                return pItem;
            }
            iItemIndex++;
        }
    }
    return NULL;
}

void WrapperPaneBase::SetItemText(ItemType type, int index, const unsigned short* text)
{
    PaneItem* pItem = GetItem(type, index);
    ((TextBaseItem*)pItem)->SetText(text);
}

void WrapperPaneBase::SetItemFont(ItemType type, int index, ERFont* pFont)
{
    PaneItem* pItem = GetItem(type, index);
    ((TextBaseItem*)pItem)->SetFont(pFont);
}

void WrapperPaneBase::SetItemFontSize(ItemType type, int index, float fValue)
{
    PaneItem* pItem = GetItem(type, index);
    ((TextBaseItem*)pItem)->SetFontSize(fValue);
}

void WrapperPaneBase::SetItemStyle(ItemType type, int index, ItemStyle itemStyle)
{
    PaneItem* pItem = GetItem(type, index);
    ((TextBaseItem*)pItem)->SetStyle(itemStyle);
}

void WrapperPaneBase::SetItemPos(ItemType type, int index, EVec2& vPos)
{
    PaneItem* pItem = GetItem(type, index);
    pItem->SetPos(vPos);
}

void WrapperPaneBase::SetItemPosX(ItemType type, int index, float fX)
{
    PaneItem* pItem = GetItem(type, index);
    pItem->SetPosX(fX);
}

void WrapperPaneBase::SetItemPosY(ItemType type, int index, float fY)
{
    PaneItem* pItem = GetItem(type, index);
    pItem->SetPosY(fY);
}

void WrapperPaneBase::SetItemSize(ItemType type, int index, EVec2& vSize)
{
    PaneItem* pItem = GetItem(type, index);
    pItem->SetSize(vSize);
}

void WrapperPaneBase::SetItemSizeX(ItemType type, int index, float fX)
{
    PaneItem* pItem = GetItem(type, index);
    pItem->SetSizeX(fX);
}

void WrapperPaneBase::SetItemSizeY(ItemType type, int index, float fY)
{
    PaneItem* pItem = GetItem(type, index);
    pItem->SetSizeY(fY);
}

EVec2& WrapperPaneBase::GetItemPos(ItemType type, int index)
{
    PaneItem* pItem = GetItem(type, index);
    return pItem->GetPos();
}

float WrapperPaneBase::GetItemPosX(ItemType type, int index)
{
    PaneItem* pItem = GetItem(type, index);
    return pItem->GetPosX();
}

float WrapperPaneBase::GetItemPosY(ItemType type, int index)
{
    PaneItem* pItem = GetItem(type, index);
    return pItem->GetPosY();
}

EVec2& WrapperPaneBase::GetItemSize(ItemType type, int index)
{
    PaneItem* pItem = GetItem(type, index);
    return pItem->GetSize();
}

float WrapperPaneBase::GetItemSizeX(ItemType type, int index)
{
    PaneItem* pItem = GetItem(type, index);
    return pItem->GetSizeX();
}

float WrapperPaneBase::GetItemSizeY(ItemType type, int index)
{
    PaneItem* pItem = GetItem(type, index);
    return pItem->GetSizeY();
}

int WrapperPaneBase::CalculateMenuWidthPixels()
{
    float fWidestWidthFound = 0.0f;
    for (PaneItem** itemIter = GetItemList().begin(); itemIter != GetItemList().end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        if (pItem->IsType(kMenu))
        {
            EVec2 vSize = pItem->GetSize();
            if (vSize.x > fWidestWidthFound)
            {
                fWidestWidthFound = vSize.x;
            }
        }
    }
    float fScreenX = _pGfx->GetScreenXSize();
    int iWidestPixels = fWidestWidthFound * fScreenX;
    return iWidestPixels;
}

void WrapperPaneBase::SetBackgroundShader(unsigned int id) { m_pBackground = _shaderman.AddRef(id, NULL, 0); }

void WrapperPaneBase::ReleaseBackgroundShader() { SAFE_DEL_REF(m_pBackground); }

void WrapperPaneBase::DeleteItemList()
{
    for (PaneItem** itemIter = m_itemList.begin(); itemIter != m_itemList.end(); ++itemIter)
    {
        PaneItem* pItem = *itemIter;
        pItem->Shutdown();
        delete pItem;
    }
    eastl::vector<PaneItem*, eastl::allocator> temp;
    temp.swap(m_itemList);
}

const char* WrapperPaneBase::GetCreateButtonName() { return "createButton"; }

void AddTextItemAt(WrapperPaneBase* pPane, float x, float y)
{
    TextBaseItem* pItem = new TextBaseItem(kText);
    pItem->Reset();
    delete pItem;
    pItem = new ButtonItem();
    pPane->AddItem(pItem);
    pItem->SetPosX(x);
    pItem->SetPosY(y);
    E_ASSERT(pItem->GetPosX());
    E_ASSERT(pItem->GetPosY());
}

void WrapperPaneBase::ShowEnabledButtons()
{
    if (m_flags & kPaneButtonMask)
    {
        if (m_pContextName != NULL)
        {
            _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, m_pContextName);
        }
        else
        {
            _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, "");
        }
        for (int i = 0; i < kNumButtons; i++)
        {
            ButtonItem* pButton = m_pButton[i];
            if (pButton != NULL && pButton->IsEnabled() && (m_flags & (kPaneFlagButtonAccept << i)))
            {
                _globals._pAptViewer->CallFunction("showButton", NULL, NULL, 1, s_pButtonName[i]);
            }
        }
        _globals._pAptViewer->CallFunction("resetButtonContext", NULL, NULL, 0);
    }
}

void WrapperPaneBase::HideEnabledButtons()
{
    if (m_flags & kPaneButtonMask)
    {
        if (m_pContextName != NULL)
        {
            _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, m_pContextName);
        }
        else
        {
            _globals._pAptViewer->CallFunction("setButtonContext", NULL, NULL, 1, "");
        }
        for (int i = 0; i < kNumButtons; i++)
        {
            ButtonItem* pButton = m_pButton[i];
            if (pButton != NULL && pButton->IsEnabled() && (m_flags & (kPaneFlagButtonAccept << i)))
            {
                _globals._pAptViewer->CallFunction("hideButton", NULL, NULL, 1, s_pButtonName[i]);
            }
        }
        _globals._pAptViewer->CallFunction("resetButtonContext", NULL, NULL, 0);
    }
}

void WrapperPaneBase::EnableButton(int button, bool bEnable)
{
    ButtonItem* pButton = m_pButton[button];
    if (pButton != NULL)
    {
        pButton->Enable(bEnable);
    }
}

void DialogPaneBase::Startup()
{
    WrapperPaneBase::Startup();
    m_pTitle = new TextItem();
    m_pTitle->SetStyle(kWhiteWithDropShadow);
    AddItem(m_pTitle);
    m_pBody = new TextItem();
    m_pBody->SetStyle(kWhiteWithDropShadow);
    AddItem(m_pBody);
}

void DialogPaneBase::Shutdown() { WrapperPaneBase::Shutdown(); }

int MenuPane::GetSelectedMenuItemValue()
{
    PaneItem* pItem = GetSelectedItem(kMenu);
    if (pItem != NULL)
    {
        return pItem->GetValue();
    }
    return -1;
}

void Wrapper::WrapperStartup(UIObjectBase* msgHandler) { m_pMsgHandler = msgHandler; }

void Wrapper::WrapperShutdown()
{
    for (WrapperPaneBase** paneIter = m_paneList.begin(); paneIter != m_paneList.end(); ++paneIter)
    {
        WrapperPaneBase* pPane = *paneIter;
        pPane->Shutdown();
        delete pPane;
    }
    {
        eastl::vector<WrapperPaneBase*, eastl::allocator> temp;
        temp.swap(m_paneList);
    }
    if (m_pMsgHandler != NULL)
    {
        _globals._pAptViewer->NewRemoveMessageHandler(m_pMsgHandler);
    }
}

void Wrapper::WrapperRestoreMessageHandler() {}

void Wrapper::WrapperRemoveMessageHandler() {}

void Wrapper::WrapperReset() {}

void Wrapper::WrapperUpdate() {}

void Wrapper::WrapperDraw(ERC* prc)
{
    WrapperPaneBase** paneIter;
    bool bAnyVisiblePanes = false;
    prc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
    for (paneIter = m_paneList.begin(); paneIter != m_paneList.end(); ++paneIter)
    {
        WrapperPaneBase* pPane = *paneIter;
        if (pPane->GetAlpha() > 0.0f)
        {
            bAnyVisiblePanes = true;
            pPane->DrawBackground(prc);
            pPane->DrawItems(prc, true);
        }
    }
    if (bAnyVisiblePanes && IsDrawOverApt())
    {
        for (paneIter = m_paneList.begin(); paneIter != m_paneList.end(); ++paneIter)
        {
            WrapperPaneBase* pPane = *paneIter;
            if (pPane->GetAlpha() > 0.0f)
            {
                pPane->DrawItems(prc, false);
            }
        }
    }
}

WrapperPaneBase* Wrapper::AddPane(WrapperPaneBase* pPane)
{
    if (FindPane(pPane) == NULL)
    {
        m_paneList.push_back(pPane);
    }
    return pPane;
}

WrapperPaneBase* Wrapper::FindPane(WrapperPaneBase* pState)
{
    for (WrapperPaneBase** paneIter = m_paneList.begin(); paneIter != m_paneList.end(); ++paneIter)
    {
        WrapperPaneBase* pPane = *paneIter;
        if (pPane == pState)
        {
            return pPane;
        }
    }
    return NULL;
}
