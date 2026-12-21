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
    virtual void SetPosY(float y) { m_textBlock.SetPosY(y); }
    virtual float GetPosX() { return m_textBlock.GetPos().x; }
    virtual float GetPosY() { return m_textBlock.GetPos().y; }
    void SetText(const unsigned short* pText);
    void SetStyle(ItemStyle itemStyle);
    TextBaseItem(ItemType type) : PaneItem(type), m_itemStyle(kWhite)
    {
        Startup();
        Reset();
    }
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
    ItemStyle GetStyle() const { return m_itemStyle; }

private:
    TextBlock m_textBlock;
    ItemStyle m_itemStyle;
};

class TextItem : public TextBaseItem
{
public:
    virtual ~TextItem() {}
    virtual void Startup();
    TextItem() : TextBaseItem(kText)
    {
        Startup();
        Reset();
    }
};

class MenuItem : public TextBaseItem
{
public:
    virtual ~MenuItem() {}
    virtual void Startup();
    MenuItem() : TextBaseItem(kMenu)
    {
        Startup();
        Reset();
    }
};

class ButtonItem : public TextBaseItem
{
public:
    virtual ~ButtonItem() {}
    virtual void Startup();
    ButtonItem() : TextBaseItem(kButton)
    {
        Startup();
        Reset();
    }
};

class IconItem : public PaneItem
{
public:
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
    IconItem() : PaneItem(kIcon), m_vColor(1.0f, 1.0f, 1.0f), m_alpha(1.0f), m_pShader(NULL)
    {
        Startup();
        Reset();
    }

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

public:
    static const char* GetCreateButtonName();
    virtual ~WrapperPaneBase() { Shutdown(); }
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset() {}
    virtual void DrawBackground(ERC* prc);
    virtual void DrawItems(ERC* prc, bool bDrawBeforeApt);
    void SetSelected(ItemType type, int enabledItemIndex);
    PaneItem* GetSelectedItem(ItemType type);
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
    void EnableDraw()
    {
        m_flags |= kPaneFlagDrawEnabled;
        ShowEnabledButtons();
    }
    bool IsDrawEnabled() { return (m_flags & kPaneFlagDrawEnabled) != 0; }
    void SetAlpha(float fAlpha) { m_fAlpha = fAlpha; }
    float GetAlpha() { return m_fAlpha; }
    PaneItem* AddItem(PaneItem* pItem)
    {
        m_itemList.push_back(pItem);
        return pItem;
    }
    void DisableDraw()
    {
        m_flags &= ~kPaneFlagDrawEnabled;
        HideEnabledButtons();
    }
    IconItem* GetIconItem(int index) { return (IconItem*)GetItem(kIcon, index); }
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
    eastl::vector<PaneItem*, eastl::allocator>& GetItemList() { return m_itemList; }
    void SetTextItemText(int index, const unsigned short* pText) { SetItemText(kText, index, pText); }

    void SetTextItemFontSize(int index, float fSize) { SetItemFontSize(kText, index, fSize); }

    void SetTextItemStyle(int index, ItemStyle style) { SetItemStyle(kText, index, style); }

    void SetTextItemPos(int index, EVec2& vPos) { SetItemPos(kText, index, vPos); }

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

class DialogPaneBase : public WrapperPaneBase
{
public:
    virtual ~DialogPaneBase() {}
    virtual void Startup();
    virtual void Shutdown();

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
