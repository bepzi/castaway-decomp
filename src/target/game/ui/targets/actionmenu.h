#ifndef TARGET_GAME_UI_TARGETS_ACTIONMENU_H
#define TARGET_GAME_UI_TARGETS_ACTIONMENU_H

#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/interaction.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/interactor/interactor.h"
#endif
#include "target/game/ui/core/uibase.h"

class BString2;
class EController;
class ERShader;
class Interaction;
class MenuItem;
class cXObject;

enum ObjectArrowEnableSetting
{
    OBJECT_ENABLE_NEITHER = 0,
    OBJECT_ENABLE_PREVIOUS = 1,
    OBJECT_ENABLE_NEXT = 2
};

enum ScrollArrowEnableSetting
{
    SCROLL_ARROW_ENABLE_NEITHER = 0,
    SCROLL_ARROW_ENABLE_TOP = 1,
    SCROLL_ARROW_ENABLE_BOTTOM = 2
};

class ActionMenu : public UIObjectBase
{
public:
    static const int kNumIMUItems = 12;
    static const int kMenuStackSize = 8;
    static const int kMaxVisibleItems = 6;
    static const int kNum2LineMoreItems = 2;
#if defined(EA_PLATFORM_REVOLUTION)
    static const float m_ActionMenuPosition_BottomY;
    static const float m_ActionMenuPosition_ItemWidth;
    static const float m_ActionMenuPosition_ItemHeight;
    static const float m_ActionMenuScroll_Width;
    static const float m_ActionMenuScroll_Fraction;
    static const float m_ActionMenuPNObjectIcon_Y;
    static const float m_ActionMenuPNObjectIcon_Width;
    static const float m_ActionMenuPNObjectIcon_Height;
    static const float m_sfTiltChangeThreshold;
    static float m_ActionMenuPosition_BottomX;
    static float m_ActionMenuPreviousObjectIcon_X;
    static float m_ActionMenuNextObjectIcon_X;
#endif

public:
    static int GetControllerStatus(EController* pCtrl);

    class MenuItem;
    class MenuItem
    {
    public:
        MenuItem();
        ~MenuItem();
        void Setup(cXObject* pObj,
                   const Interaction* pAction,
                   const BString2& strLabel,
                   unsigned int shaderID,
                   ERShader* pShader,
                   bool bDisabled);
        void AddItem(ActionMenu::MenuItem* next);
        void AddSubItem(ActionMenu::MenuItem* menuItem);
        ActionMenu::MenuItem* GetNthItem(int n);
        bool IsObjectInMenu(cXObject* pObj);
        void ClearMenu();
        ActionMenu::MenuItem* GetNext();
        ActionMenu::MenuItem* GetSubMenu();
        unsigned int GetMenuItemCount();
        bool IsNamed(const BString2& s) const { return m_strLabel == s; }
        bool IsDisabled() const { return m_bDisabled; }

        cXObject* m_pObj;
        Interaction m_action;
        BString2 m_strLabel;
        char* m_strLabelUTF8;
        unsigned int m_shaderID;
        ERShader* m_pShader;
        bool m_bDisabled;
        ActionMenu::MenuItem* m_pSubmenu;
        ActionMenu::MenuItem* m_pNext;
    };

    virtual ~ActionMenu();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    bool IsMenuAvailable() const { return !m_IMUVisible; }
#if defined(EA_PLATFORM_REVOLUTION)
    bool IsDPDOverMenu() { return m_bDPDOverMenu; }
    bool CheckCursorOnNextPreviousIcons(EController* pCtrl, bool bPrevious);
#endif
    bool IsMenuActive() const
    {
        if (m_IMUVisible && m_IMUUsable && !m_markForClose)
        {
            return true;
        }
        return false;
    }
    void SetSelectedObject(cXObject* o) { m_pSelectedObject = o; }
    void Set2LineMoreEnable(bool b) { m_2LineMore = b; }
    bool IsActionMenuFlashReady() const { return m_flashReady; }
    void SetLeftArrowEnable(bool b) { m_bLeftArrow = b; }
    void SetRightArrowEnable(bool b) { m_bRightArrow = b; }
    bool IsGhostDisplay() { return m_ghostFlag; }
    ActionMenu();
    bool IsObjectInMenu(cXObject* pObj);
    cXObject* GetSelectedObject();
    void UpdateIcon();
    bool FillInMenu();
    void AddMenu(cXObject* pObj, const BString2& strLabel, unsigned int shaderID, ERShader* pShader);
    void AddMenuItem(cXObject* pObj,
                     Interaction* pAction,
                     const BString2& strLabel,
                     unsigned int shaderID,
                     ERShader* pShader,
                     bool bDisabled) const;
    void CompleteMenu();
    bool ShowMenu(bool dcObjectChange);
    void VisibilityCallfunction(bool show, int menuItemCount, int launchX, int launchY, bool dcObjectChange);
    void BackOutMenu();
    void AcceptMenu();
    void CloseMenu(bool dcObjectChange);
    void TerminateMenu(bool dcObjectChange);
    void InitMenuStack();
    void InstallGetLocalizationItems();
    void UpdateGetLocalizationItems(int selected);
    void DoRefresh(int selectedIndex, int framingIndex);
    void DoHide();
    const char* GetLocalizationItem(unsigned int index);
    void PushControllerButtonFilter(bool usingClassicMode);
    void PopControllerButtonFilter();
    void SortSelectedSimToBottom(ActionMenu::MenuItem* in_menu, ActionMenu::MenuItem* parent_menu);
    void SetBackdrop(bool bRed);
    void SetupHarvestCount(int n);
    ActionMenu::MenuItem* GetCurrentSubMenu() const { return m_pMenuStack[m_nMenuDepth]->GetSubMenu(); }
    unsigned int GetSelectedItemIndex() const { return m_nMenuSelect; }

private:
    unsigned int m_nMenuItemCount;
    unsigned int m_nMenuSelect;
    ActionMenu::MenuItem m_menu;
    MenuItem* m_pMenuStack[kMenuStackSize];
    unsigned int m_nMenuSelectStack[kMenuStackSize];
    unsigned int m_nMenuFramingStack[kMenuStackSize];
    unsigned int m_nMenuDepth;
    bool m_bShaderInstalled;
    unsigned int m_framingIndex;
    unsigned int m_filterId;
    bool m_IMUVisible;
    bool m_IMUUsable;
    bool m_markForClose;
    bool m_ghostFlag;
    bool m_ownsCursor;
    char* m_IMUItemsTable[kNumIMUItems];
    cXObject* m_pSelectedObject;
    bool m_2LineMore;
    bool m_inDirectControl;
    bool m_IsFlashVisible;
    bool m_flashReady;
    bool m_bRightArrow;
    bool m_bLeftArrow;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bRightArrow_LastSentToApt;
    bool m_bLeftArrow_LastSentToApt;
    bool m_bDPDOverMenu;
#endif
    bool m_inAnInteraction;
    bool m_refreshToZero;
    BString2 m_lastSelectionName;
    int m_harvestCount;
    int m_lastHarvestCount;
    float m_harvestCountTimer;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToMenuInteractor m_WiiMoteToMenuInteractor;
    int m_iScrollOffset;
    ScrollArrowEnableSetting m_ScrollButtonEnable;
    ObjectArrowEnableSetting m_ObjectButtonEnable;
#endif
};

#endif
