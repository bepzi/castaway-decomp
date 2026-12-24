#ifndef TARGET_GAME_WRAPPER_WRAPPER_H
#define TARGET_GAME_WRAPPER_WRAPPER_H

#include "common/base/core/e_vec2.h"
#include "target/game/wrapper/textblock.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_vec4.h"
#include "target/game/ui/core/uibase.h"

class ButtonItem;
class ERC;
class ERFont;
class ERShader;
class EVec2;
class EVec4;
class PaneItem;
class TextItem;
class UIObjectBase;
class WrapperPaneBase;

enum ItemStyle
{
    kWhite = 0,
    kDarkBlue = 1,
    kLightBlue = 2,
    kDarkGrey = 3,
    kLightGrey = 4,
    kWhiteWithDropShadow = 5,
    kYellowWithDropShadow = 6,
    kNotSelectable = 7,
    kNormalMenuText = 8,
    kSelectedMenuText = 9,

    kItemStyleMax
};

enum ItemType
{
    kText = 0,
    kMenu = 1,
    kButton = 2,
    kIcon = 3,

    kItemTypeMax
};

enum PaneState
{
    kRunning = 0,
    kAccepted = 1,
    kDeclined = 2,
    kAlt1 = 3,

    kMax
};

class PaneItem
{
public:
    enum Flag
    {
        kFlagEnabled = 1 << 0,
        kFlagDirtySize = 1 << 1,
        kFlagSelected = 1 << 2,
        kFlagDrawBeforeApt = 1 << 3,
        kFlagWaitingToReset = 1 << 23,
        kFlagGotAptPosX = 1 << 24,
        kFlagGotAptPosY = 1 << 25
    };

public:
    virtual ~PaneItem()
    {
        Startup();
        Reset();
    }
    virtual void Startup() {}
    virtual void Shutdown() {}
    virtual void Reset() { m_flags = kFlagEnabled; }
    virtual void CalculateSize() {}
    virtual void Draw(ERC*, float) {}
    virtual void SetPos(EVec2& vPos) { m_vPos = vPos; }
    virtual EVec2& GetPos() { return m_vPos; }
    virtual void SetPosX(float x) { m_vPos.x = x; }
    virtual float GetPosX() const { return m_vPos.x; }
    virtual void SetPosY(float y) { m_vPos.y = y; }
    virtual float GetPosY() const { return m_vPos.y; }
    virtual void SetSize(EVec2& vSize)
    {
        m_vSize = vSize;
        m_flags &= ~kFlagDirtySize;
    }
    virtual EVec2& GetSize()
    {
        CalculateSize();
        return m_vSize;
    }
    virtual void SetSizeX(float x)
    {
        m_vSize.x = x;
        m_flags &= ~kFlagDirtySize;
    }
    virtual float GetSizeX()
    {
        CalculateSize();
        return m_vSize.x;
    }
    virtual void SetSizeY(float y)
    {
        m_vSize.y = y;
        m_flags &= ~kFlagDirtySize;
    }
    virtual float GetSizeY()
    {
        CalculateSize();
        return m_vSize.y;
    }
    void Enable(bool b)
    {
        if (b)
        {
            m_flags |= kFlagEnabled;
        }
        else
        {
            m_flags &= ~kFlagEnabled;
        }
    }
    void SetValue(int iValue) { m_iValue = iValue; }
    int GetValue() const { return m_iValue; }
    PaneItem(ItemType type)
        : m_itemType(type), m_flags(kFlagEnabled), m_iValue(0), m_vPos(0.0f, 0.0f), m_vSize(0.0f, 0.0f)
    {
    }
    bool IsEnabled() const { return (m_flags & kFlagEnabled) != 0; }
    bool IsSelected() const { return (m_flags & kFlagSelected) != 0; }
    bool IsDrawBeforeApt() { return (m_flags & kFlagDrawBeforeApt) != 0; }
    void SetDirtySize(bool b)
    {
        if (b)
        {
            m_flags |= kFlagDirtySize;
        }
        else
        {
            m_flags &= ~kFlagDirtySize;
        }
    }
    void Select() { m_flags |= kFlagSelected; }
    void Deselect() { m_flags &= ~kFlagSelected; }
    void SetDrawBeforeApt(bool b)
    {
        if (b)
        {
            m_flags |= kFlagDrawBeforeApt;
        }
        else
        {
            m_flags &= ~kFlagDrawBeforeApt;
        }
    }
    void SetWaitingToReset(bool b)
    {
        if (b)
        {
            m_flags |= kFlagWaitingToReset;
        }
        else
        {
            m_flags &= ~kFlagWaitingToReset;
        }
    }
    bool IsWaitingToReset() { return (m_flags & kFlagWaitingToReset) != 0; }
    void SetGotAptPosX(bool b)
    {
        if (b)
        {
            m_flags |= kFlagGotAptPosX;
        }
        else
        {
            m_flags &= ~kFlagGotAptPosX;
        }
    }
    void SetGotAptPosY(bool b)
    {
        if (b)
        {
            m_flags |= kFlagGotAptPosY;
        }
        else
        {
            m_flags &= ~kFlagGotAptPosY;
        }
    }
    bool IsGotAptPosX() { return (m_flags & kFlagGotAptPosX) != 0; }
    bool IsGotAptPosY() { return (m_flags & kFlagGotAptPosY) != 0; }
    bool IsType(ItemType type) const { return m_itemType == type; }

private:
    ItemType m_itemType;
    unsigned int m_flags;
    int m_iValue;

protected:
    EVec2 m_vPos;
    EVec2 m_vSize;
};

class TextBaseItem : public PaneItem
{
public:
    TextBaseItem(ItemType type) : PaneItem(type), m_itemStyle(kWhite)
    {
        Startup();
        Reset();
    }
    virtual ~TextBaseItem() {}
    virtual void Startup();
    virtual void Reset() { PaneItem::Reset(); }
    virtual void CalculateSize() { SetSize(m_textBlock.GetActualSize()); }
    virtual void Draw(ERC* prc, float fAlpha);
    virtual void SetColor(EVec4& vColor) { m_textBlock.SetColor(vColor); }
    virtual EVec4& GetColor() { return m_textBlock.GetColor(); }
    virtual void SetAlpha(float alpha) { m_textBlock.SetAlpha(alpha); }
    virtual float GetAlpha() { return m_textBlock.GetAlpha(); }
    virtual void SetShadowAlpha(float shadowAlpha) { m_textBlock.SetShadowAlpha(shadowAlpha); }
    virtual float GetShadowAlpha() { return m_textBlock.GetShadowAlpha(); }
    virtual void SetShadowSize(float shadowSize) { m_textBlock.SetShadowSize(shadowSize); }
    virtual float GetShadowSize() { return m_textBlock.GetShadowSize(); }
    virtual void SetPos(EVec2& vPos) { m_textBlock.SetPos(vPos); }
    virtual EVec2& GetPos() { return m_textBlock.GetPos(); }
    virtual void SetPosX(float x) { m_textBlock.SetPosX(x); }
    virtual float GetPosX() { return m_textBlock.GetPos().x; }
    virtual void SetPosY(float y) { m_textBlock.SetPosY(y); }
    virtual float GetPosY() { return m_textBlock.GetPos().y; }
    void SetText(const unsigned short* pText);
    const unsigned short* GetText() const { return m_textBlock.GetText(); }
    void SetStyle(ItemStyle itemStyle);
    void SetFontSize(float fFontSize)
    {
        m_textBlock.SetFontSize(fFontSize);
        SetDirtySize(true);
    }
    float GetFontSize() const { return m_textBlock.GetFontSize(); }
    void SetFont(ERFont* pFont)
    {
        m_textBlock.SetFont(pFont);
        SetDirtySize(true);
    }
    ERFont* GetFont() const { return m_textBlock.GetFont(); }
    ItemStyle GetStyle() const { return m_itemStyle; }
    void SetDisplaySize(EVec2& vSize) { m_textBlock.SetDisplaySize(vSize); }
    EVec2& GetDisplaySize() { return m_textBlock.GetDisplaySize(); }
    void SetDisplayPadSize(EVec2& vSize) { m_textBlock.SetDisplayPadSize(vSize); }
    EVec2& GetDisplayPadSize() { return m_textBlock.GetDisplayPadSize(); }

private:
    TextBlock m_textBlock;
    ItemStyle m_itemStyle;
};

class TextItem : public TextBaseItem
{
public:
    TextItem() : TextBaseItem(kText)
    {
        Startup();
        Reset();
    }
    virtual ~TextItem() {}
    virtual void Startup();
};

class MenuItem : public TextBaseItem
{
public:
    MenuItem() : TextBaseItem(kMenu)
    {
        Startup();
        Reset();
    }
    virtual ~MenuItem() {}
    virtual void Startup();
};

class ButtonItem : public TextBaseItem
{
public:
    ButtonItem() : TextBaseItem(kButton)
    {
        Startup();
        Reset();
    }
    virtual ~ButtonItem() {}
    virtual void Startup();
};

class IconItem : public PaneItem
{
public:
    IconItem() : PaneItem(kIcon), m_vColor(1.0f, 1.0f, 1.0f), m_alpha(1.0f), m_pShader(NULL)
    {
        Startup();
        Reset();
    }
    virtual ~IconItem() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Draw(ERC* prc, float fAlpha);
    virtual void SetColor(EVec4& vColor)
    {
        m_vColor = (EVec3&)vColor;
        m_alpha = vColor.w;
    }
    virtual EVec4 GetColor()
    {
        EVec4 tcolor(m_vColor);
        tcolor.w = m_alpha;
        return tcolor;
    }
    void SetAlpha(float alpha) { m_alpha = alpha; }
    void SetShader(unsigned int id);
    void ReleaseShader();

private:
    EVec3 m_vColor;
    float m_alpha;
    ERShader* m_pShader;
};

class WrapperPaneBase
{
public:
    static const int kNumButtons = 7;

    enum PaneFlag
    {
        kPaneFlagDrawEnabled = 1 << 0,
        kPaneFlagButtonAccept = 1 << 8,
        kPaneFlagButtonDecline = 1 << 9,
        kPaneFlagButtonAlt1 = 1 << 10,
        kPaneFlagButtonAlt2 = 1 << 11,
        kPaneFlagButtonFlipper1 = 1 << 12,
        kPaneFlagButtonFlipper2 = 1 << 13,
        kPaneFlagButtonWalls = 1 << 14,
    };

    static const int kPaneButtonMask = 0xFF00;
    static const int kButtonPrefixLen = 7;

public:
    virtual ~WrapperPaneBase() { Shutdown(); }
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset() {}
    virtual void DrawBackground(ERC* prc);
    virtual void DrawItems(ERC* prc, bool bDrawBeforeApt);
    void SetSelected(ItemType type, int enabledItemIndex);
    PaneItem* GetSelectedItem(ItemType type);
    int GetSelectedIndex(ItemType type);
    PaneItem* GetItemByValue(ItemType type, int iValue);
    PaneItem* GetItem(ItemType type, int index);
    void SetItemText(ItemType type, int index, const unsigned short* text);
    void SetItemFont(ItemType type, int index, ERFont* pFont);
    void SetItemFontSize(ItemType type, int index, float fValue);
    void SetItemStyle(ItemType type, int index, ItemStyle itemStyle);
    void SetItemPos(ItemType type, int index, EVec2& vPos);
    void SetItemPosX(ItemType type, int index, float fX);
    void SetItemPosY(ItemType type, int index, float fY);
    void SetItemSize(ItemType type, int index, EVec2& vSize);
    void SetItemSizeX(ItemType type, int index, float fX);
    void SetItemSizeY(ItemType type, int index, float fY);
    void SetItemShader(ItemType type, int index, unsigned int id);
    const unsigned short* GetItemText(ItemType type, int index);
    ERFont* GetItemFont(ItemType type, int index);
    float GetItemFontSize(ItemType type, int index);
    ItemStyle GetItemStyle(ItemType type, int index);
    EVec2& GetItemPos(ItemType type, int index);
    float GetItemPosX(ItemType type, int index);
    float GetItemPosY(ItemType type, int index);
    EVec2& GetItemSize(ItemType type, int index);
    float GetItemSizeX(ItemType type, int index);
    float GetItemSizeY(ItemType type, int index);
    int CalculateMenuWidthPixels();
    void SetBackgroundShader(unsigned int id);
    void ReleaseBackgroundShader();
    void DeleteItemList();
    void ShowEnabledButtons();
    void HideEnabledButtons();
    ButtonItem* FindButton(const char* szVar, const char*& szProperty);
    char* GetVariable(const char* szVar);
    bool SetVariable(const char* szCommand, const char* szValue);
    ButtonItem* AddButton(int button, const unsigned short* pText, ItemStyle itemStyle);
    void EnableButton(int button, bool bEnable);
    WrapperPaneBase(int paneId, int iItemCntMax)
        : m_paneId(paneId)
        , m_flags(0)
        , m_itemList(iItemCntMax)
        , m_pBackground(NULL)
        , m_vBackgroundTopLeft(0.0f, 0.0f)
        , m_vBackgroundBottomRight(1.0f, 1.0f)
        , m_fBackgroundAlpha(1.0f)
        , m_fAlpha(1.0f)
        , m_state(kRunning)
        , m_pContextName(NULL)
        , m_iContextNameLen(0)
    { Startup(); }
    int GetPaneId() const { return m_paneId; }
    void EnableDraw()
    {
        m_flags |= kPaneFlagDrawEnabled;
        ShowEnabledButtons();
    }
    void DisableDraw()
    {
        m_flags &= ~kPaneFlagDrawEnabled;
        HideEnabledButtons();
    }
    bool IsDrawEnabled() { return (m_flags & kPaneFlagDrawEnabled) != 0; }
    void SetAlpha(float fAlpha) { m_fAlpha = fAlpha; }
    float GetAlpha() { return m_fAlpha; }
    void SetState(PaneState state) { m_state = state; }
    PaneState GetState() const { return m_state; }
    void Accept() { m_state = kAccepted; }
    void Decline() { m_state = kDeclined; }
    void Alt1() { m_state = kAlt1; }
    bool IsRunning() const { return m_state == kRunning; }
    PaneItem* AddItem(PaneItem* pItem)
    {
        m_itemList.push_back(pItem);
        return pItem;
    }

    TextItem* GetTextItem(int index) { return (TextItem*)GetItem(kText, index); }
    MenuItem* GetMenuItem(int index) { return (MenuItem*)GetItem(kMenu, index); }
    ButtonItem* GetButtonItem(int index) { return (ButtonItem*)GetItem(kButton, index); }
    IconItem* GetIconItem(int index) { return (IconItem*)GetItem(kIcon, index); }

    void SetTextItemText(int index, const unsigned short* pText) { SetItemText(kText, index, pText); }
    void SetTextItemFont(int index, ERFont* pFont) { SetItemFont(kText, index, pFont); }
    void SetTextItemFontSize(int index, float fSize) { SetItemFontSize(kText, index, fSize); }
    void SetTextItemStyle(int index, ItemStyle style) { SetItemStyle(kText, index, style); }
    void SetTextItemPos(int index, EVec2& vPos) { SetItemPos(kText, index, vPos); }
    void SetTextItemPosX(int index, float fX) { SetItemPosX(kText, index, fX); }
    void SetTextItemPosY(int index, float fY) { SetItemPosY(kText, index, fY); }
    void SetTextItemSize(int index, EVec2& vSize) { SetItemSize(kText, index, vSize); }
    void SetTextItemSizeX(int index, float fX) { SetItemSizeX(kText, index, fX); }
    void SetTextItemSizeY(int index, float fY) { SetItemSizeY(kText, index, fY); }

    void SetMenuItemText(int index, const unsigned short* pText) { SetItemText(kMenu, index, pText); }
    void SetMenuItemFont(int index, ERFont* pFont) { SetItemFont(kMenu, index, pFont); }
    void SetMenuItemFontSize(int index, float fSize) { SetItemFontSize(kMenu, index, fSize); }
    void SetMenuItemStyle(int index, ItemStyle style) { SetItemStyle(kMenu, index, style); }
    void SetMenuItemPos(int index, EVec2& vPos) { SetItemPos(kMenu, index, vPos); }
    void SetMenuItemPosX(int index, float fX) { SetItemPosX(kMenu, index, fX); }
    void SetMenuItemPosY(int index, float fY) { SetItemPosY(kMenu, index, fY); }
    void SetMenuItemSize(int index, EVec2& vSize) { SetItemSize(kMenu, index, vSize); }
    void SetMenuItemSizeX(int index, float fX) { SetItemSizeX(kMenu, index, fX); }
    void SetMenuItemSizeY(int index, float fY) { SetItemSizeY(kMenu, index, fY); }

    void SetButtonItemText(int index, const unsigned short* pText) { SetItemText(kButton, index, pText); }
    void SetButtonItemFont(int index, ERFont* pFont) { SetItemFont(kButton, index, pFont); }
    void SetButtonItemFontSize(int index, float fSize) { SetItemFontSize(kButton, index, fSize); }
    void SetButtonItemStyle(int index, ItemStyle style) { SetItemStyle(kButton, index, style); }
    void SetButtonItemPos(int index, EVec2& vPos) { SetItemPos(kButton, index, vPos); }
    void SetButtonItemPosX(int index, float fX) { SetItemPosX(kButton, index, fX); }
    void SetButtonItemPosY(int index, float fY) { SetItemPosY(kButton, index, fY); }
    void SetButtonItemSize(int index, EVec2& vSize) { SetItemSize(kButton, index, vSize); }
    void SetButtonItemSizeX(int index, float fX) { SetItemSizeX(kButton, index, fX); }
    void SetButtonItemSizeY(int index, float fY) { SetItemSizeY(kButton, index, fY); }

    const unsigned short* GetButtonText(int button) const { return m_pButton[button]->GetText(); }
    ERFont* GetButtonFont(int button) const { return m_pButton[button]->GetFont(); }
    float GetButtonFontSize(int button) const { return m_pButton[button]->GetFontSize(); }

    void SetIconItemShader(int index, unsigned int id) { SetItemShader(kIcon, index, id); }
    void SetIconItemPos(int index, EVec2& vPos) { SetItemPos(kIcon, index, vPos); }
    void SetIconItemPosX(int index, float fX) { SetItemPosX(kIcon, index, fX); }
    void SetIconItemPosY(int index, float fY) { SetItemPosY(kIcon, index, fY); }
    void SetIconItemSize(int index, EVec2& vSize) { SetItemSize(kIcon, index, vSize); }
    void SetIconItemSizeX(int index, float fX) { SetItemSizeX(kIcon, index, fX); }
    void SetIconItemSizeY(int index, float fY) { SetItemSizeY(kIcon, index, fY); }

    void SetButtonContext(const char* pContextName)
    {
        m_pContextName = pContextName;
        if (pContextName == NULL)
        {
            m_iContextNameLen = 0;
        }
        else
        {
            m_iContextNameLen = strlen(pContextName);
        }
    }

    void SetIconItemColor(int index, const EVec4& vColor)
    {
        IconItem* pItem = GetIconItem(index);
        if (pItem != NULL)
        {
            EVec4 tColor(vColor);
            pItem->SetColor(tColor);
        }
    }
    void SetIconItemAlpha(int index, float alpha)
    {
        IconItem* pItem = GetIconItem(index);
        if (pItem != NULL)
        {
            pItem->SetAlpha(alpha);
        }
    }

    void SetTextItemColor(int index, const EVec4& vColor)
    {
        TextItem* pItem = GetTextItem(index);
        if (pItem != NULL)
        {
            EVec4 tColor(vColor);
            pItem->SetColor(tColor);
        }
    }
    void SetTextItemAlpha(int index, float alpha)
    {
        TextItem* pItem = GetTextItem(index);
        if (pItem != NULL)
        {
            pItem->SetAlpha(alpha);
        }
    }
    void SetTextItemShadowAlpha(int index, float shadowAlpha)
    {
        TextItem* pItem = GetTextItem(index);
        if (pItem != NULL)
        {
            pItem->SetShadowAlpha(shadowAlpha);
        }
    }
    void SetTextItemShadowSize(int index, float shadowSize)
    {
        TextItem* pItem = GetTextItem(index);
        if (pItem != NULL)
        {
            pItem->SetShadowSize(shadowSize);
        }
    }

    void SetMenuItemColor(int index, const EVec4& vColor)
    {
        MenuItem* pItem = GetMenuItem(index);
        if (pItem != NULL)
        {
            EVec4 tColor(vColor);
            pItem->SetColor(tColor);
        }
    }
    void SetMenuItemAlpha(int index, float alpha)
    {
        MenuItem* pItem = GetMenuItem(index);
        if (pItem != NULL)
        {
            pItem->SetAlpha(alpha);
        }
    }
    void SetMenuItemShadowAlpha(int index, float shadowAlpha)
    {
        MenuItem* pItem = GetMenuItem(index);
        if (pItem != NULL)
        {
            pItem->SetShadowAlpha(shadowAlpha);
        }
    }
    void SetMenuItemShadowSize(int index, float shadowSize)
    {
        MenuItem* pItem = GetMenuItem(index);
        if (pItem != NULL)
        {
            pItem->SetShadowSize(shadowSize);
        }
    }

    void SetButtonItemColor(int index, const EVec4& vColor)
    {
        ButtonItem* pItem = GetButtonItem(index);
        if (pItem != NULL)
        {
            EVec4 tColor(vColor);
            pItem->SetColor(tColor);
        }
    }
    void SetButtonItemAlpha(int index, float alpha)
    {
        ButtonItem* pItem = GetButtonItem(index);
        if (pItem != NULL)
        {
            pItem->SetAlpha(alpha);
        }
    }
    void SetButtonItemShadowAlpha(int index, float shadowAlpha)
    {
        ButtonItem* pItem = GetButtonItem(index);
        if (pItem != NULL)
        {
            pItem->SetShadowAlpha(shadowAlpha);
        }
    }

    eastl::vector<PaneItem*, eastl::allocator>& GetItemList() { return m_itemList; }

private:
    int m_paneId;
    unsigned int m_flags;
    eastl::vector<PaneItem*, eastl::allocator> m_itemList;
    ERShader* m_pBackground;
    EVec2 m_vBackgroundTopLeft;
    EVec2 m_vBackgroundBottomRight;
    float m_fBackgroundAlpha;
    float m_fAlpha;
    PaneState m_state;
    const char* m_pContextName;
    int m_iContextNameLen;
    ButtonItem* m_pButton[kNumButtons];
};

class MenuPane : public WrapperPaneBase
{
public:
    MenuPane(int paneId, int iItemCntMax, int iMenuItems, int iButtonItems)
        : WrapperPaneBase(paneId, iItemCntMax), m_fMenuWidth(0.0f)
    {
        WrapperPaneBase::Startup();
        for (int i = 0; i < iButtonItems; i++)
        {
            AddItem(new ButtonItem());
        }
        for (int i = 0; i < iMenuItems; i++)
        {
            AddItem(new MenuItem());
        }
    }
    virtual ~MenuPane() {}
    void SetMenuWidth(float fMenuWidth) { m_fMenuWidth = fMenuWidth; }
    void SetSelectedMenuItem(int index) { SetSelected(kMenu, index); }
    int GetSelectedMenuItemValue();

private:
    float m_fMenuWidth;
};

class DialogPaneBase : public WrapperPaneBase
{
public:
    DialogPaneBase(int paneId, int iItemCntMax) : WrapperPaneBase(paneId, iItemCntMax), m_pTitle(NULL), m_pBody(NULL)
    { Startup(); }
    virtual ~DialogPaneBase() {}
    virtual void Startup();
    virtual void Shutdown();
    void SetTitleText(const unsigned short* pText) { m_pTitle->SetText(pText); }
    void SetTitleFont(ERFont* pFont) { m_pTitle->SetFont(pFont); }
    void SetTitleFontSize(float fFontSize) { m_pTitle->SetFontSize(fFontSize); }
    void SetTitleStyle(ItemStyle itemStyle) { m_pTitle->SetStyle(itemStyle); }
    void SetTitlePos(EVec2& vPos) { m_pTitle->SetPos(vPos); }
    void SetTitleSize(EVec2& vSize) { m_pTitle->SetSize(vSize); }
    void SetBodyText(const unsigned short* pText) { m_pBody->SetText(pText); }
    void SetBodyFont(ERFont* pFont) { m_pBody->SetFont(pFont); }
    void SetBodyFontSize(float fFontSize) { m_pBody->SetFontSize(fFontSize); }
    void SetBodyStyle(ItemStyle itemStyle) { m_pBody->SetStyle(itemStyle); }
    void SetBodyPos(EVec2& vPos) { m_pBody->SetPos(vPos); }
    void SetBodySize(EVec2& vSize) { m_pBody->SetSize(vSize); }
    void SetBodyDisplaySize(EVec2& vSize) { m_pBody->SetDisplaySize(vSize); }
    EVec2& GetBodyDisplaySize() { return m_pBody->GetDisplaySize(); }
    float GetBodyDisplaySizeX() { return m_pBody->GetDisplaySize().x; }
    float GetBodyDisplaySizeY() { return m_pBody->GetDisplaySize().y; }
    void SetBodyDisplayPadSize(EVec2& vSize) { m_pBody->SetDisplayPadSize(vSize); }
    EVec2& GetBodyDisplayPadSize() { return m_pBody->GetDisplayPadSize(); }
    float GetBodyDisplayPadSizeX() { return m_pBody->GetDisplayPadSize().x; }
    float GetBodyDisplayPadSizeY() { return m_pBody->GetDisplayPadSize().y; }

private:
    TextItem* m_pTitle;
    TextItem* m_pBody;
};

class BackgroundPane : public WrapperPaneBase
{
public:
    virtual ~BackgroundPane() {}
    BackgroundPane(int paneId, int iItemCntMax, int iIconItems, int iTextItems) : WrapperPaneBase(paneId, iItemCntMax)
    {
        WrapperPaneBase::Startup();
        for (int i = 0; i < iIconItems; i++)
        {
            AddItem(new IconItem());
        }
        for (int i = 0; i < iTextItems; i++)
        {
            AddItem(new TextItem());
        }
    }
};

class Wrapper : public UIObjectBase
{
public:
    virtual ~Wrapper() { WrapperShutdown(); }
    void WrapperStartup(UIObjectBase* msgHandler);
    void WrapperShutdown();
    void WrapperRestoreMessageHandler();
    void WrapperRemoveMessageHandler();
    void WrapperReset();
    void WrapperUpdate();
    void WrapperDraw(ERC* prc);
    WrapperPaneBase* AddPane(WrapperPaneBase* pPane);
    WrapperPaneBase* FindPane(int paneId);
    WrapperPaneBase* FindPane(WrapperPaneBase* pState);
    Wrapper(const char* pAssetName)
        : m_pAssetName(pAssetName), m_pMsgHandler(NULL), m_bUsesApt(true), m_bDrawOverApt(true)
    {
    }
    bool IsDrawOverApt() { return m_bDrawOverApt; }
    static void SetDefaultFont(ERFont* pFont) { s_pDefaultFont = pFont; }
    static ERFont* GetDefaultFont() { return s_pDefaultFont; }
    static float GetDefaultTextFontSize() { return s_fDefaultTextFontSize; }
    static float GetDefaultMenuFontSize() { return s_fDefaultMenuFontSize; }
    static float GetDefaultButtonFontSize() { return s_fDefaultButtonFontSize; }
    static ItemStyle GetDefaultTextStyle() { return s_defaultTextStyle; }
    static ItemStyle GetDefaultMenuStyle() { return s_defaultMenuStyle; }
    static ItemStyle GetDefaultButtonStyle() { return s_defaultButtonStyle; }
    void SetUsesApt(bool bUsesApt) { m_bUsesApt = bUsesApt; }
    static void SetDefaultTextFontSize(float fSize) { s_fDefaultTextFontSize = fSize; }
    static void SetDefaultMenuFontSize(float fSize) { s_fDefaultMenuFontSize = fSize; }
    static void SetDefaultButtonFontSize(float fSize) { s_fDefaultButtonFontSize = fSize; }
    static void SetDefaultTextStyle(ItemStyle style) { s_defaultTextStyle = style; }
    static void SetDefaultMenuStyle(ItemStyle style) { s_defaultMenuStyle = style; }
    static void SetDefaultButtonStyle(ItemStyle style) { s_defaultButtonStyle = style; }

private:
    const char* m_pAssetName;
    UIObjectBase* m_pMsgHandler;
    eastl::vector<WrapperPaneBase*, eastl::allocator> m_paneList;
    bool m_bUsesApt;
    bool m_bDrawOverApt;

    static ERFont* s_pDefaultFont;
    static float s_fDefaultTextFontSize;
    static float s_fDefaultMenuFontSize;
    static float s_fDefaultButtonFontSize;
    static ItemStyle s_defaultTextStyle;
    static ItemStyle s_defaultButtonStyle;
    static ItemStyle s_defaultMenuStyle;
};

#endif
