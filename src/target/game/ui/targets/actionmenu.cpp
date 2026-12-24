#include "target/game/ui/targets/actionmenu.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/isiminstance.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/resource/e_rfont.h"
#include "target/game/boneparticle.h"
#include "target/game/flashpimenu.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/interactor/interactor.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/base/core/e_locstring.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/directinteractor.h"
#include "target/game/interactor/objectmanipulator.h"
#include "target/game/gamedata.h"
#include "target/game/aptviewer.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uisupport.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/global.h"
#include "common/engine/resource/e_rtexture.h"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "common/engine/core/e_app.h"
#include "target/game/simulator/core/object.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uiqd.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/objselector.h"
#include "common/engine/core/e_engine.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

#if defined(EA_PLATFORM_REVOLUTION)
float ActionMenu::m_ActionMenuPosition_BottomX = 0.834f;
float ActionMenu::m_ActionMenuPreviousObjectIcon_X = 0.6f;
float ActionMenu::m_ActionMenuNextObjectIcon_X = 0.805f;
const float ActionMenu::m_ActionMenuPosition_BottomY = 0.68f;
const float ActionMenu::m_ActionMenuPosition_ItemWidth = 0.65f;
const float ActionMenu::m_ActionMenuPosition_ItemHeight = 0.12f;
const float ActionMenu::m_ActionMenuScroll_Width = 0.08f;
const float ActionMenu::m_ActionMenuScroll_Fraction = 0.2f;
const float ActionMenu::m_ActionMenuPNObjectIcon_Y = 0.745f;
const float ActionMenu::m_ActionMenuPNObjectIcon_Width = 0.1f;
const float ActionMenu::m_ActionMenuPNObjectIcon_Height = 0.1f;
const float ActionMenu::m_sfTiltChangeThreshold = 0.1f;
#endif

static const char* const IMU_exists = "IMU_exists";
static const char* const IMU_DirectControl = "IMU_DirectControl";
static const char* const IMU_draw_one = "IMU_draw_one";
static const char* const IMU_show_arrow_right = "IMU_show_arrow_right";
static const char* const IMU_show_arrow_left = "IMU_show_arrow_left";
static const char* const IMU_IsWideScreen = "IMU_IsWideScreen";
static const char* const IMU_Choice = "IMU_Choice";
static const char* const IMU_Highlight = "IMU_Highlight";
static const char* const IMU_ShowCallback = "IMU_ShowCallback";
static const char* const IMU_RefreshCallback = "IMU_RefreshCallback";
static const char* const IMU_HideCallback = "IMU_HideCallback";
static const char* const IMU_loaded = "IMU_loaded";
static const char* const IMU_Scroll = "IMU_Scroll";
static const char* const IMU_icon = "IMU_icon";
static const char* const IMU_title = "IMU_title";
static const char* const IMU_MoreText = "IMU_MoreText";
static const char* const IMU_count = "IMU_count";

static const int kIMUItemNameSize = 8;
static const float kHarvestCountDisplayTime = 4.0f;

ActionMenu::ActionMenu()
    : m_nMenuItemCount(0)
    , m_nMenuSelect(0)
    , m_nMenuDepth(0)
    , m_bShaderInstalled(false)
    , m_framingIndex(0)
    , m_filterId(0)
    , m_IMUVisible(false)
    , m_IMUUsable(false)
    , m_markForClose(false)
    , m_ghostFlag(false)
    , m_ownsCursor(false)
    , m_pSelectedObject(NULL)
    , m_2LineMore(false)
    , m_inDirectControl(false)
    , m_IsFlashVisible(false)
    , m_flashReady(false)
    , m_bRightArrow(false)
    , m_bLeftArrow(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_bRightArrow_LastSentToApt(false)
    , m_bLeftArrow_LastSentToApt(false)
    , m_bDPDOverMenu(false)
#endif
    , m_inAnInteraction(false)
    , m_refreshToZero(false)
    , m_harvestCount(0)
    , m_lastHarvestCount(0)
    , m_harvestCountTimer(0.0f)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_iScrollOffset(0)
    , m_ScrollButtonEnable(SCROLL_ARROW_ENABLE_NEITHER)
    , m_ObjectButtonEnable(OBJECT_ENABLE_NEITHER)
#endif
{
    UI_OBJECT_BASE_INIT(ActionMenu, "ActionMenu");
    InitMenuStack();

    InstallGetVariableCommand(IMU_exists);
    InstallGetVariableCommand(IMU_DirectControl);
    InstallGetVariableCommand(IMU_draw_one);
    InstallGetVariableCommand(IMU_show_arrow_right);
    InstallGetVariableCommand(IMU_show_arrow_left);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallGetVariableCommand(IMU_IsWideScreen);
#endif

    InstallSetVariableCommand(IMU_Choice);
    InstallSetVariableCommand(IMU_Highlight);
    InstallSetVariableCommand(IMU_ShowCallback);
    InstallSetVariableCommand(IMU_RefreshCallback);
    InstallSetVariableCommand(IMU_HideCallback);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand(IMU_Scroll);
#endif

    InstallGetLocalizableCommand(IMU_title);
    InstallGetLocalizableCommand(IMU_MoreText);
    InstallGetLocalizableCommand(IMU_count);

    for (int i = 0; i < kNumIMUItems; i++)
    {
        m_IMUItemsTable[i] = (char*)SimsAptMalloc(kIMUItemNameSize);
    }
    InstallGetLocalizationItems();

    Install2DObject(IMU_icon, kShader_empty, 0);
    InstallAudio("IMU_SndOpen", kSample_ui_open);
    InstallAudio("IMU_SndClose", kSample_ui_close);
    InstallAudio("IMU_SndSelect", kSample_ui_select);
    InstallAudio("IMU_SndNavigate", kSample_ui_browse);
    InstallAudio("IMU_SndBounds", kSample_ui_error);
    InstallAudio("IMU_SndCancel", kSample_ui_cancel);
    InstallAudio("IMU_SndRefresh", kSample_ui_select);
    InstallUpdate(UIUpdateTable::eHighPriority);

#if defined(EA_PLATFORM_REVOLUTION)
    if (_pGfx->GetWiiWideScreen())
    {
        m_ActionMenuPosition_BottomX = 1.2f;
        m_ActionMenuPreviousObjectIcon_X = 0.97f;
        m_ActionMenuNextObjectIcon_X = 1.18f;
    }
#endif

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_InteractionMenu);
}

ActionMenu::~ActionMenu()
{
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_InteractionMenu);
    PopControllerButtonFilter();
    UIObjectBaseClean();

    for (int i = 0; i < kNumIMUItems; i++)
    {
        if (m_IMUItemsTable[i])
        {
            SimsAptFreeFunc(m_IMUItemsTable[i]);
            m_IMUItemsTable[i] = NULL;
        }
    }
}

bool ActionMenu::IsObjectInMenu(cXObject* pObj) { return m_menu.IsObjectInMenu(pObj); }

cXObject* ActionMenu::GetSelectedObject() { return m_pSelectedObject; }

void ActionMenu::UpdateIcon()
{
    int iconIndex = GetSelectedItemIndex();
    MenuItem* pIconItem = GetCurrentSubMenu()->GetNthItem(iconIndex);
    m_pSelectedObject = pIconItem->m_pObj;

    if (pIconItem->m_shaderID)
    {
        Install2DObject(IMU_icon, pIconItem->m_shaderID, 0);
        m_bShaderInstalled = true;
    }
    else if (pIconItem->m_pShader)
    {
        Install2DObject(IMU_icon, pIconItem->m_pShader, 0);
        m_bShaderInstalled = true;
    }
    else if (m_bShaderInstalled)
    {
        Install2DObject(IMU_icon, kShader_empty, 0);
        m_bShaderInstalled = false;
    }
}

bool ActionMenu::FillInMenu()
{
    MenuItem* currentMenu = GetCurrentSubMenu();
    if (!currentMenu)
    {
        return false;
    }

    m_nMenuItemCount = currentMenu->GetMenuItemCount();
    if (m_nMenuItemCount == 0)
    {
        return false;
    }

    int selectedItem = GetSelectedItemIndex();
    MenuItem* pSelectedMenuItem = currentMenu->GetNthItem(selectedItem);
    bool terminateFlag = true;
    if (pSelectedMenuItem && pSelectedMenuItem->m_pObj)
    {
        ObjectModule* pObjectModule = GetObjectModule();
        bool valid = pObjectModule->IsValidObject(pSelectedMenuItem->m_pObj);
        if (valid)
        {
            UpdateIcon();
            terminateFlag = false;
        }
    }

    if (terminateFlag)
    {
        TerminateMenu(false);
        return false;
    }

    return true;
}

void ActionMenu::AddMenu(cXObject* pObj, const BString2& strLabel, unsigned int shaderID, ERShader* pShader)
{
    MenuItem* newMenu;
    for (newMenu = GetCurrentSubMenu(); newMenu; newMenu = newMenu->GetNext())
    {
        if (newMenu->IsNamed(strLabel) && newMenu->m_pObj == pObj)
        {
            break;
        }
    }

    if (!newMenu)
    {
        newMenu = new MenuItem();
        newMenu->Setup(pObj, NULL, strLabel, shaderID, pShader, false);
        m_pMenuStack[m_nMenuDepth]->AddSubItem(newMenu);
    }

    m_nMenuDepth++;
    m_pMenuStack[m_nMenuDepth] = newMenu;
}

void ActionMenu::AddMenuItem(cXObject* pObj,
                             Interaction* pAction,
                             const BString2& strLabel,
                             unsigned int shaderID,
                             ERShader* pShader,
                             bool bDisabled) const
{
    MenuItem* newItem = new MenuItem();
    newItem->Setup(pObj, pAction, strLabel, shaderID, pShader, bDisabled);
    m_pMenuStack[m_nMenuDepth]->AddSubItem(newItem);
}

void ActionMenu::CompleteMenu() { m_nMenuDepth--; }

bool ActionMenu::ShowMenu(bool dcObjectChange)
{
    if (!GetCurrentSubMenu())
    {
        return false;
    }

    m_nMenuItemCount = GetCurrentSubMenu()->GetMenuItemCount();
    m_nMenuSelect = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    m_WiiMoteToMenuInteractor.SetSelectedItem(0);
    m_WiiMoteToMenuInteractor.SetBoundingBox(
        m_ActionMenuPosition_BottomX - m_ActionMenuPosition_ItemWidth,
        m_ActionMenuPosition_BottomY -
            m_ActionMenuPosition_ItemHeight *
                (m_2LineMore ? kNum2LineMoreItems :
                               (m_nMenuItemCount < kMaxVisibleItems ? (int)m_nMenuItemCount : kMaxVisibleItems)),
        m_ActionMenuPosition_BottomX, m_ActionMenuPosition_BottomY);
    m_iScrollOffset = 0;
    m_ScrollButtonEnable = SCROLL_ARROW_ENABLE_NEITHER;
    m_ObjectButtonEnable = OBJECT_ENABLE_NEITHER;
#endif

    SortSelectedSimToBottom(&m_menu, NULL);
    if (!FillInMenu())
    {
        return false;
    }

    int launchX = 320;
    int launchY = 254;
    bool usingClassicMode = false;

    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    bool interactorInitialized = interactorManager->IsInitialized();
    m_inDirectControl = false;
    if (interactorInitialized)
    {
        InteractorModule::DirectInteractor* dc_interactor =
            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (!dc_interactor)
        {
            CURTarget::Instance()->GetPosition(launchX, launchY);
            usingClassicMode = true;
        }
        else
        {
            m_inDirectControl = true;
        }
    }

    VisibilityCallfunction(true, m_nMenuItemCount, launchX, launchY, dcObjectChange);
    m_IMUVisible = true;
    m_IMUUsable = false;
    PushControllerButtonFilter(usingClassicMode);
    UpdateGetLocalizationItems(0);

    return true;
}

void ActionMenu::VisibilityCallfunction(bool show, int menuItemCount, int launchX, int launchY, bool dcObjectChange)
{
    char countStr[8];
    char xStr[8];
    char yStr[8];

    if (show)
    {
        Sprintf(countStr, "%d", menuItemCount);
        Sprintf(xStr, "%d", launchX);
        Sprintf(yStr, "%d", launchY);

        if (dcObjectChange)
        {
            _gpAptViewer->NewCallFunction("imuRefresh", NULL, NULL, 3, countStr, "0", "0");
        }
        else
        {
            _gpAptViewer->NewCallFunction("imuShow", NULL, NULL, 3, xStr, yStr, countStr);
            if (menuItemCount > 2)
            {
                m_nMenuSelect = 1;
                UpdateGetLocalizationItems(1);
                UpdateIcon();
                _gpAptViewer->NewCallFunction("imuRefresh", NULL, NULL, 3, countStr, "1", "0");
            }
        }
    }
    else
    {
        _gpAptViewer->NewCallFunction("imuHide", NULL, NULL, 0);
    }

    SetBackdrop(false);
}

void ActionMenu::BackOutMenu()
{
    if (!GetCurrentSubMenu())
    {
        return;
    }

    m_nMenuItemCount = GetCurrentSubMenu()->GetMenuItemCount();

    if (m_nMenuDepth == 0)
    {
        FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
        if (pPiMenu)
        {
            pPiMenu->BackedOutOfMenu();
        }

        m_nMenuSelect = 0;
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToMenuInteractor.SetSelectedItem(0);
#endif
        TerminateMenu(false);
        GetSimulator()->NotifySimOfCancel();
    }
    else
    {
        int framingIndex = m_nMenuFramingStack[m_nMenuDepth];
        m_nMenuDepth--;
        // POTENTIAL RETAIL BUG: AcceptMenu saved the selection one level deeper
        m_nMenuSelect = m_nMenuSelectStack[m_nMenuDepth];
#if defined(EA_PLATFORM_REVOLUTION)
        m_nMenuSelect = 0;
        framingIndex = 0;
#endif

        FillInMenu();
        DoRefresh(m_nMenuSelect, framingIndex);
        UpdateGetLocalizationItems(m_nMenuSelect);
        UpdateIcon();

#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToMenuInteractor.SetSelectedItem(0);
        m_WiiMoteToMenuInteractor.SetBoundingBox(
            m_ActionMenuPosition_BottomX - m_ActionMenuPosition_ItemWidth,
            m_ActionMenuPosition_BottomY -
                m_ActionMenuPosition_ItemHeight *
                    (m_2LineMore ? kNum2LineMoreItems :
                                   (m_nMenuItemCount < kMaxVisibleItems ? (int)m_nMenuItemCount : kMaxVisibleItems)),
            m_ActionMenuPosition_BottomX, m_ActionMenuPosition_BottomY);
        m_iScrollOffset = 0;
        m_ScrollButtonEnable = SCROLL_ARROW_ENABLE_NEITHER;
        m_ObjectButtonEnable = OBJECT_ENABLE_NEITHER;
#endif
    }
}

void ActionMenu::AcceptMenu()
{
    MenuItem* currentSubMenu = GetCurrentSubMenu();
    if (!currentSubMenu)
    {
        return;
    }

    int selectedItem = GetSelectedItemIndex();
    MenuItem* currentMenu = currentSubMenu->GetNthItem(selectedItem);
    if (!currentMenu)
    {
        return;
    }
    if (currentMenu->IsDisabled())
    {
        return;
    }

    if (!currentMenu->m_pSubmenu)
    {
        InteractorModule::GrabManipulator* pInteractor =
            (InteractorModule::GrabManipulator*)InteractorModule::InteractorManager::GetSingleton()
                ->GetPlayerInteractor(0, InteractorModule::GRAB_MANIPULATOR);
        if (pInteractor)
        {
            pInteractor->TryGrabbingWorldObjectFromId(currentMenu->m_pObj->GetID());
        }
        else
        {
            FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
            if (pPiMenu)
            {
                pPiMenu->ChooseAction(currentMenu->m_pObj, &currentMenu->m_action, true);
            }
        }

        _gpAptViewer->NewCallFunction("imuRefresh", NULL, NULL, 3, "1", "0", "0");
        TerminateMenu(false);
    }
    else
    {
        m_nMenuDepth++;
        m_pMenuStack[m_nMenuDepth] = currentMenu;
        m_nMenuSelectStack[m_nMenuDepth] = m_nMenuSelect;
        m_nMenuFramingStack[m_nMenuDepth] = m_framingIndex;
        m_nMenuItemCount = GetCurrentSubMenu()->GetMenuItemCount();
        m_nMenuSelect = 0;

#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToMenuInteractor.SetSelectedItem(0);
        m_WiiMoteToMenuInteractor.SetBoundingBox(
            m_ActionMenuPosition_BottomX - m_ActionMenuPosition_ItemWidth,
            m_ActionMenuPosition_BottomY -
                m_ActionMenuPosition_ItemHeight *
                    (m_2LineMore ? kNum2LineMoreItems :
                                   (m_nMenuItemCount < kMaxVisibleItems ? (int)m_nMenuItemCount : kMaxVisibleItems)),
            m_ActionMenuPosition_BottomX, m_ActionMenuPosition_BottomY);
        m_iScrollOffset = 0;
        m_ScrollButtonEnable = SCROLL_ARROW_ENABLE_NEITHER;
        m_ObjectButtonEnable = OBJECT_ENABLE_NEITHER;
#endif

        FillInMenu();
        DoRefresh(0, 0);
        UpdateGetLocalizationItems(m_nMenuSelect);
        UpdateIcon();
    }
}

void ActionMenu::CloseMenu(bool dcObjectChange)
{
    if (!m_IMUVisible && !m_ghostFlag)
    {
        return;
    }

    if (m_IMUUsable)
    {
        TerminateMenu(dcObjectChange);
    }
    else
    {
        m_markForClose = true;
    }

    InteractorModule::InteractorManager* interactorManager = InteractorModule::InteractorManager::GetSingleton();
    bool interactorInitialized = interactorManager->IsInitialized();
    if (interactorInitialized)
    {
        InteractorModule::DirectInteractor* dc_interactor =
            (InteractorModule::DirectInteractor*)interactorManager->GetPlayerInteractor(
                0, InteractorModule::DIRECT_INTERACTOR);
        if (dc_interactor)
        {
            dc_interactor->ClearUsingEdithMenu();
        }
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
bool ActionMenu::CheckCursorOnNextPreviousIcons(EController* pCtrl, bool bPrevious)
{
    bool bRetVal = false;
    EVec2 controllerCursorPosition;
    pCtrl->GetControllerCursorPosition(&controllerCursorPosition);

    if (bPrevious)
    {
        if (controllerCursorPosition.x >= m_ActionMenuPreviousObjectIcon_X &&
            controllerCursorPosition.x <= m_ActionMenuPNObjectIcon_Width + m_ActionMenuPreviousObjectIcon_X &&
            controllerCursorPosition.y >= m_ActionMenuPNObjectIcon_Y &&
            controllerCursorPosition.y <= m_ActionMenuPNObjectIcon_Y + m_ActionMenuPNObjectIcon_Height)
        {
            bRetVal = true;
        }
    }
    else if (controllerCursorPosition.x >= m_ActionMenuNextObjectIcon_X &&
             controllerCursorPosition.x <= m_ActionMenuPNObjectIcon_Width + m_ActionMenuNextObjectIcon_X &&
             controllerCursorPosition.y >= m_ActionMenuPNObjectIcon_Y &&
             controllerCursorPosition.y <= m_ActionMenuPNObjectIcon_Y + m_ActionMenuPNObjectIcon_Height)
    {
        bRetVal = true;
    }

    return bRetVal;
}
#endif

void ActionMenu::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    static bool bLastChangeByWiimote;
    static float fLastNunchukChange_TiltPosition;

    m_bDPDOverMenu = false;
#endif
    if (_globals.m_pG2DTarget->IsG2DSpawned())
    {
        return;
    }

    if (m_markForClose)
    {
        if (!m_IMUVisible)
        {
            m_markForClose = false;
        }
        else if (m_IMUUsable)
        {
            TerminateMenu(false);
            m_markForClose = false;
        }
    }

    if (m_IMUUsable)
    {
        EController* pCtrl = _gpAptViewer->GetPlayersController();
        if (pCtrl)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            unsigned int selectedItem;
            bool bChangeHighlight = false;
            bool bCursorInBoundingBox = false;
            bool bUpScroll = false;
            ScrollArrowEnableSetting scrollButtonEnable = SCROLL_ARROW_ENABLE_NEITHER;
            ObjectArrowEnableSetting objectButtonEnable = OBJECT_ENABLE_NEITHER;
            int numVisibleItems = m_2LineMore ? kNum2LineMoreItems : EMIN(m_nMenuItemCount, kMaxVisibleItems);

            if (m_WiiMoteToMenuInteractor.IsCursorInBoundingBox(pCtrl))
            {
                bCursorInBoundingBox = true;
                m_bDPDOverMenu = true;
                if (m_WiiMoteToMenuInteractor.CheckForWiiMoteDpadEmulation(pCtrl, numVisibleItems, &selectedItem, true,
                                                                           false))
                {
                    bChangeHighlight = true;
                    bLastChangeByWiimote = true;
                }
            }
            else if (m_nMenuItemCount > kMaxVisibleItems &&
                     m_WiiMoteToMenuInteractor.IsCursorInScrollBar(pCtrl, m_ActionMenuScroll_Width,
                                                                   m_ActionMenuScroll_Fraction, bUpScroll))
            {
                m_bDPDOverMenu = true;
                if (pCtrl->GetCmdPressed(ECTRL_CMD_SELECT, m_filterId))
                {
                    if (bUpScroll)
                    {
                        _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "up");
                        scrollButtonEnable = SCROLL_ARROW_ENABLE_TOP;
                    }
                    else
                    {
                        _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "down");
                        scrollButtonEnable = SCROLL_ARROW_ENABLE_BOTTOM;
                    }
                }
                else if (bUpScroll)
                {
                    scrollButtonEnable = SCROLL_ARROW_ENABLE_TOP;
                }
                else
                {
                    scrollButtonEnable = SCROLL_ARROW_ENABLE_BOTTOM;
                }
            }
            else if (m_bLeftArrow_LastSentToApt && CheckCursorOnNextPreviousIcons(pCtrl, true))
            {
                m_bDPDOverMenu = true;
                objectButtonEnable = OBJECT_ENABLE_PREVIOUS;
                if (pCtrl->GetCmdPressed(ECTRL_CMD_SELECT, m_filterId) && m_inDirectControl)
                {
                    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
                    pPiMenu->SwitchToPreviousObject();
                    m_2LineMore = false;
                }
            }
            else if (m_bRightArrow_LastSentToApt && CheckCursorOnNextPreviousIcons(pCtrl, false))
            {
                m_bDPDOverMenu = true;
                objectButtonEnable = OBJECT_ENABLE_NEXT;
                if (pCtrl->GetCmdPressed(ECTRL_CMD_SELECT, m_filterId) && m_inDirectControl)
                {
                    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
                    pPiMenu->SwitchToNextObject();
                    m_2LineMore = false;
                }
            }
            else
            {
                float fCurrentNunchukTilt;
                pCtrl->GetNunchukTilt(&fCurrentNunchukTilt);
                if (bLastChangeByWiimote)
                {
                    float fTiltDelta = fabsf(fCurrentNunchukTilt - fLastNunchukChange_TiltPosition);
                    if (fTiltDelta > m_sfTiltChangeThreshold && m_WiiMoteToMenuInteractor.CheckForNunchukDpadEmulation(
                                                                    pCtrl, numVisibleItems, &selectedItem, true))
                    {
                        bLastChangeByWiimote = false;
                        bChangeHighlight = true;
                        fLastNunchukChange_TiltPosition = fCurrentNunchukTilt;
                    }
                }
                else if (m_WiiMoteToMenuInteractor.CheckForNunchukDpadEmulation(pCtrl, numVisibleItems, &selectedItem,
                                                                                true))
                {
                    bChangeHighlight = true;
                    fLastNunchukChange_TiltPosition = fCurrentNunchukTilt;
                }
            }

            if (scrollButtonEnable != m_ScrollButtonEnable)
            {
                m_ScrollButtonEnable = scrollButtonEnable;
                char scrollString[8];
                Sprintf(scrollString, "%d", scrollButtonEnable);
                _gpAptViewer->NewCallFunction("imuScrollArrowEnable", NULL, NULL, 1, scrollString);
            }
            if (objectButtonEnable != m_ObjectButtonEnable)
            {
                m_ObjectButtonEnable = objectButtonEnable;
                char objectString[8];
                Sprintf(objectString, "%d", objectButtonEnable);
                _gpAptViewer->NewCallFunction("imuObjectButtonEnable", NULL, NULL, 1, objectString);
            }

            if (bChangeHighlight)
            {
                selectedItem += m_iScrollOffset;
                if (selectedItem < m_nMenuSelect)
                {
                    for (int i = m_nMenuSelect - selectedItem; i > 0; i--)
                    {
                        _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "down");
                    }
                }
                else if (selectedItem > m_nMenuSelect)
                {
                    if (m_2LineMore && m_inDirectControl)
                    {
                        FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
                        pPiMenu->SwitchToExpandedMenu();
                        m_2LineMore = false;
                    }
                    else
                    {
                        for (int i = selectedItem - m_nMenuSelect; i > 0; i--)
                        {
                            _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "up");
                        }
                    }
                }
            }
#else
            if (pCtrl->GetCmdRepeat(ECTRL_CMD_ACTIONMENU_PREVIOUS_ACTION, m_filterId))
            {
                if (m_2LineMore && m_inDirectControl)
                {
                    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
                    pPiMenu->SwitchToExpandedMenu();
                    m_2LineMore = false;
                }
                else
                {
                    _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "up");
                }
            }
            else if (pCtrl->GetCmdRepeat(ECTRL_CMD_ACTIONMENU_NEXT_ACTION, m_filterId))
            {
                _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "down");
            }
#endif
            else if (pCtrl->GetCmdRepeat(ECTRL_CMD_ACTIONMENU_PREVIOUS_OBJECT, m_filterId))
            {
                if (m_inDirectControl)
                {
                    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
                    pPiMenu->SwitchToPreviousObject();
                    m_2LineMore = false;
                }
            }
            else if (pCtrl->GetCmdRepeat(ECTRL_CMD_ACTIONMENU_NEXT_OBJECT, m_filterId))
            {
                if (m_inDirectControl)
                {
                    FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
                    pPiMenu->SwitchToNextObject();
                    m_2LineMore = false;
                }
            }

#if defined(EA_PLATFORM_REVOLUTION)
            if (pCtrl->GetCmdPressed(ECTRL_CMD_SELECT_ACTION, m_filterId) ||
                (bCursorInBoundingBox && pCtrl->GetCmdPressed(ECTRL_CMD_SELECT, m_filterId)))
#else
            if (pCtrl->GetCmdPressed(ECTRL_CMD_SELECT, m_filterId))
#endif
            {
                _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "select");
            }
            else if (pCtrl->GetCmdPressed(ECTRL_CMD_CANCEL, m_filterId))
            {
                _gpAptViewer->NewCallFunction("imuInput", NULL, NULL, 1, "cancel");
            }
        }
    }

    if (m_inDirectControl && _globals._pSelectedSim)
    {
        bool m_inAnInteraction = _globals._pSelectedSim->CountActions(true) > 0;
        bool bCarryFlag = false;

        cXPerson* pPlayer = _globals._pSelectedSim;
        if ((pPlayer && pPlayer->IsCarrying()) || pPlayer->IsCarryingDCObject())
        {
            signed short m_carryObjectID = pPlayer->GetObjectSlot(0)->GetObjectID();
            if (m_carryObjectID)
            {
                cXObject* pObj = GetObjectModule()->GetObjectFromID(m_carryObjectID);
                ISimInstance* instance = pObj->GetISimInstance();
                if (instance && instance->HasInteractions())
                {
                    bCarryFlag = true;
                }
            }
        }

        if (m_refreshToZero && !m_inAnInteraction && !bCarryFlag)
        {
            _gpAptViewer->NewCallFunction("imuBlank", NULL, NULL, 0);
            Install2DObject(IMU_icon, kShader_empty, 0);
            m_refreshToZero = false;
        }
    }

    if (m_harvestCount != 0 && m_harvestCount != m_lastHarvestCount)
    {
        _gpAptViewer->NewCallFunction("imuShowCount", NULL, NULL, 0);
        m_harvestCountTimer = kHarvestCountDisplayTime;
        m_lastHarvestCount = m_harvestCount;
        UIAUDIO::Instance()->PlaySound(kSample_ui_harvest_increment);
    }

    if (m_harvestCountTimer > 0.0f)
    {
        m_harvestCountTimer -= _dt;
        if (m_harvestCountTimer <= 0.0f || (m_harvestCountTimer > 0.0f && !m_IMUUsable && !m_IMUVisible))
        {
            _gpAptViewer->NewCallFunction("imuHideCount", NULL, NULL, 0);
            m_lastHarvestCount = 0;
            m_harvestCount = 0;
            m_harvestCountTimer = 0.0f;
        }
    }
}

void ActionMenu::TerminateMenu(bool dcObjectChange)
{
    MenuItem* currentMenu = GetCurrentSubMenu();
    if (currentMenu && !currentMenu->m_pSubmenu)
    {
        InteractorModule::GrabManipulator* pInteractor =
            (InteractorModule::GrabManipulator*)InteractorModule::InteractorManager::GetSingleton()
                ->GetPlayerInteractor(0, InteractorModule::GRAB_MANIPULATOR);
        if (!pInteractor)
        {
            FlashPiMenu* pPiMenu = _gd.GetPlayerPiMenu();
            if (pPiMenu)
            {
                pPiMenu->ChooseAction(NULL, &currentMenu->m_action, true);
            }
        }
    }

    m_menu.ClearMenu();
    InitMenuStack();
    m_ghostFlag = false;

    if (dcObjectChange)
    {
        m_2LineMore = false;
        m_pSelectedObject = NULL;
        m_IMUVisible = false;
        m_ghostFlag = true;
    }
    else if (m_inDirectControl)
    {
        _gpAptViewer->NewCallFunction("imuClearList", NULL, NULL, 0);
        m_2LineMore = false;
        m_refreshToZero = true;
        m_pSelectedObject = NULL;
        m_bLeftArrow = false;
        m_bRightArrow = false;
        m_IMUUsable = true;
        m_IMUVisible = false;
        PopControllerButtonFilter();
    }
    else
    {
        DoHide();
    }
}

void ActionMenu::InitMenuStack()
{
    m_pMenuStack[0] = &m_menu;
    m_nMenuSelectStack[0] = 0;
    for (unsigned int i = 1; i < kMenuStackSize; i++)
    {
        m_pMenuStack[i] = NULL;
        m_nMenuSelectStack[i] = 0;
    }

    m_nMenuDepth = 0;
    m_nMenuItemCount = 0;
    m_nMenuSelect = 0;
#if defined(EA_PLATFORM_REVOLUTION)
    m_WiiMoteToMenuInteractor.SetSelectedItem(0);
    m_WiiMoteToMenuInteractor.ResetBoundingBox();
    m_iScrollOffset = 0;
#endif
}

char* ActionMenu::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    if (strcmp(IMU_DirectControl, szVar) == 0)
    {
        strcpy(retStr, m_inDirectControl ? "1" : "0");
    }
    else if (UIObjectBase::varcmp(IMU_draw_one, szVar))
    {
        strcpy(retStr, m_2LineMore ? "1" : "0");
    }
    else if (UIObjectBase::varcmp(IMU_show_arrow_left, szVar))
    {
        strcpy(retStr, (m_bLeftArrow && m_inDirectControl) ? "1" : "0");
#if defined(EA_PLATFORM_REVOLUTION)
        m_bLeftArrow_LastSentToApt = m_bLeftArrow && m_inDirectControl;
#endif
    }
    else if (UIObjectBase::varcmp(IMU_show_arrow_right, szVar))
    {
        strcpy(retStr, (m_bRightArrow && m_inDirectControl) ? "1" : "0");
#if defined(EA_PLATFORM_REVOLUTION)
        m_bRightArrow_LastSentToApt = m_bRightArrow && m_inDirectControl;
#endif
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (UIObjectBase::varcmp(IMU_IsWideScreen, szVar))
    {
        char wsString[8];
        Sprintf(wsString, "%d", _pGfx->GetWiiWideScreen());
        strcpy(retStr, wsString);
    }
#endif
    else if (strcmp(IMU_exists, szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

void ActionMenu::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(IMU_Choice, szCommand) == 0)
    {
        if (_globals.m_pG2DTarget->IsG2DSpawned())
        {
            return;
        }
        if (!m_IMUUsable)
        {
            return;
        }

        int parm = AtoI(szParams);
        if (parm < 0)
        {
            BackOutMenu();
            return;
        }

        m_framingIndex = parm;
        if (m_nMenuItemCount == 0)
        {
            return;
        }

        if (parm >= m_nMenuItemCount)
        {
            m_framingIndex = 0;
        }

        MenuItem* pMenu = GetCurrentSubMenu();
        if (pMenu)
        {
            unsigned int itemCount = pMenu->GetMenuItemCount();
            if (m_nMenuSelect < itemCount)
            {
                pMenu = pMenu->GetNthItem(m_nMenuSelect);
                m_lastSelectionName = pMenu->m_strLabel;
            }
        }

        AcceptMenu();
    }
    else if (strcmp(IMU_Highlight, szCommand) == 0)
    {
        if (_globals.m_pG2DTarget->IsG2DSpawned())
        {
            return;
        }
        if (!m_IMUUsable)
        {
            return;
        }

        unsigned int parm = AtoI(szParams);
        if (parm >= m_nMenuItemCount)
        {
            return;
        }

        m_nMenuSelect = parm;
        MenuItem* pMenu = GetCurrentSubMenu();
        if (pMenu)
        {
            unsigned int itemCount = pMenu->GetMenuItemCount();
            if (m_nMenuSelect < itemCount)
            {
                pMenu = pMenu->GetNthItem(m_nMenuSelect);
                m_lastSelectionName = pMenu->m_strLabel;
            }
        }

        UpdateGetLocalizationItems(m_nMenuSelect);
        UpdateIcon();
#if defined(EA_PLATFORM_REVOLUTION)
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
    else if (strcmp(IMU_Scroll, szCommand) == 0)
    {
        if (!_globals.m_pG2DTarget->IsG2DSpawned())
        {
            unsigned int parm = AtoI(szParams);
            m_iScrollOffset += parm;
        }
#endif
    }
    else if (strcmp(IMU_ShowCallback, szCommand) == 0)
    {
        m_IMUUsable = true;
        m_IsFlashVisible = true;
    }
    else if (strcmp(IMU_HideCallback, szCommand) == 0)
    {
        m_IMUVisible = false;
        m_IsFlashVisible = false;
        m_pSelectedObject = NULL;
    }
    else if (strcmp(IMU_RefreshCallback, szCommand) == 0)
    {
        m_IMUUsable = true;
    }
    else if (UIObjectBase::varcmp(IMU_loaded, szCommand))
    {
        m_flashReady = true;
    }
}

void ActionMenu::InstallGetLocalizationItems()
{
    int firstItem = 0;
    for (int i = 0; i < kNumIMUItems; i++)
    {
        char temp[kIMUItemNameSize];
        char numStr[8];
        strcpy(temp, "IMU_");
        Sprintf(numStr, "%0.2d", firstItem++);
        strcat(temp, numStr);
        strcpy(m_IMUItemsTable[i], temp);
        InstallGetLocalizableCommand(m_IMUItemsTable[i]);
    }
}

void ActionMenu::UpdateGetLocalizationItems(int selected)
{
    selected -= 6;
    int firstItem = selected < 0 ? 0 : selected;
    for (int i = 0; i < kNumIMUItems; i++)
    {
        char temp[kIMUItemNameSize];
        char numStr[8];
        strcpy(temp, "IMU_");
        Sprintf(numStr, "%0.2d", firstItem++);
        strcat(temp, numStr);
        strcpy(m_IMUItemsTable[i], temp);
    }
}

unsigned short* ActionMenu::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    if (strcmp(IMU_title, szVar) == 0)
    {
        BString2 objName;
        MenuItem* pMenu = GetCurrentSubMenu();
        bool bBusy = _globals._pSelectedSim && _globals._pSelectedSim->CountActions(true) > 0;
        if (pMenu && !bBusy)
        {
            pMenu = pMenu->GetNthItem(m_nMenuSelect);
            if (pMenu && pMenu->m_pObj != NULL)
            {
                ObjectModule* pObjectModule = GetObjectModule();
                if (pObjectModule->IsValidObject(pMenu->m_pObj))
                {
                    if (pMenu->m_pObj->GetSelector()->GetIsPerson())
                    {
                        objName = pMenu->m_pObj->GetSelector()->GetUserName();
                    }
                    else
                    {
                        objName = (const unsigned short*)pMenu->m_pObj->GetObjectCatalogShortName();
                    }
                }
                else
                {
                    m_menu.ClearMenu();
                    InitMenuStack();
                    objName = m_lastSelectionName;
                }
            }
        }
        else
        {
            objName = m_lastSelectionName;
        }

        ewcscpy(wideStr, objName.c_str());
        m_lastSelectionName = objName;
    }
    else if (strcmp(IMU_MoreText, szVar) == 0)
    {
        ewcscpy(wideStr, (const unsigned short*)_globals.GetNewUIString("more", NULL));
    }
    else if (strcmp(IMU_count, szVar) == 0)
    {
        char numStr[32];
        Sprintf(numStr, "%d", m_harvestCount);
        BString2 largeStr;
        if (m_harvestCount > 0)
        {
            largeStr.assignDebug(numStr);
            ewcscpy(wideStr, largeStr.c_str());
        }
    }
    else if (strncmp("IMU_", szVar, 4) == 0)
    {
        unsigned int index = AtoI(szVar + 4);
        MenuItem* pMenu = GetCurrentSubMenu();
        if (pMenu)
        {
            unsigned int itemCount = pMenu->GetMenuItemCount();
            if (index < itemCount)
            {
                ewcscpy(wideStr, pMenu->GetNthItem(index)->m_strLabel.c_str());
            }
        }
    }

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void ActionMenu::DoRefresh(int selectedIndex, int framingIndex)
{
    char countStr[8];
    char highlightStr[8];
    char offsetStr[8];
    Sprintf(countStr, "%d", m_nMenuItemCount);
    Sprintf(highlightStr, "%d", selectedIndex);
    Sprintf(offsetStr, "%d", framingIndex);

    _gpAptViewer->NewCallFunction("imuRefresh", NULL, NULL, 3, countStr, highlightStr, offsetStr);
    m_IMUUsable = false;
}

void ActionMenu::DoHide()
{
    if (!m_IMUVisible)
    {
        return;
    }

    VisibilityCallfunction(false, 1, 0, 0, false);
    m_IMUUsable = false;
    PopControllerButtonFilter();
    Install2DObject(IMU_icon, kShader_empty, 0);
}

const char* ActionMenu::GetLocalizationItem(unsigned int index)
{
    if (index < m_nMenuItemCount)
        return m_IMUItemsTable[index];

    return NULL;
}

ActionMenu::MenuItem::MenuItem()
{
    m_pObj = NULL;
    m_strLabelUTF8 = NULL;
    m_shaderID = 0;
    m_pShader = NULL;
    m_bDisabled = false;
    m_pSubmenu = NULL;
    m_pNext = NULL;
}

ActionMenu::MenuItem::~MenuItem() { ClearMenu(); }

void ActionMenu::MenuItem::Setup(cXObject* pObj,
                                 const Interaction* pAction,
                                 const BString2& strLabel,
                                 unsigned int shaderID,
                                 ERShader* pShader,
                                 bool bDisabled)
{
    m_pObj = pObj;
    if (pAction)
    {
        m_action = *pAction;
    }

    m_strLabel = strLabel;
    int length = m_strLabel.length();
    m_strLabelUTF8 = (char*)SimsAptMalloc((length + 1) * 4);
    CUCS2ToUTF8(m_strLabel.c_str(), length + 1, m_strLabelUTF8);

    unsigned short* pSlash = ewcsstr(m_strLabel.c_str(), (const unsigned short*)L"/");
    if (pSlash && ewcslen(pSlash) > 1)
    {
        m_strLabel.assign(pSlash + 1);
    }

    m_shaderID = shaderID;
    if (pShader)
        pShader->AddRef();
    if (m_pShader)
        m_pShader->DelRef();
    m_pShader = pShader;
    m_bDisabled = bDisabled;
}

void ActionMenu::MenuItem::AddItem(ActionMenu::MenuItem* next)
{
    next->m_pNext = m_pNext;
    m_pNext = next;
}

void ActionMenu::MenuItem::AddSubItem(ActionMenu::MenuItem* menuItem)
{
    if (!m_pSubmenu)
    {
        m_pSubmenu = menuItem;
    }
    else
    {
        MenuItem* lastItem = m_pSubmenu;
        while (lastItem->GetNext())
        {
            lastItem = lastItem->GetNext();
        }
        lastItem->AddItem(menuItem);
    }
}

ActionMenu::MenuItem* ActionMenu::MenuItem::GetNthItem(int n)
{
    MenuItem* pItem = this;
    for (; n != 0; n--)
    {
        pItem = pItem->m_pNext;
    }
    return pItem;
}

bool ActionMenu::MenuItem::IsObjectInMenu(cXObject* pObj)
{
    if (m_pObj == pObj)
        return true;
    if (m_pNext && m_pNext->IsObjectInMenu(pObj))
        return true;
    if (m_pSubmenu && m_pSubmenu->IsObjectInMenu(pObj))
        return true;
    return false;
}

void ActionMenu::MenuItem::ClearMenu()
{
    if (m_strLabelUTF8)
    {
        SimsAptFreeFunc(m_strLabelUTF8);
        m_strLabelUTF8 = NULL;
    }
    if (m_pNext)
    {
        SAFE_DELETE(m_pNext);
    }
    if (m_pSubmenu)
    {
        SAFE_DELETE(m_pSubmenu);
    }
    SAFE_DEL_REF(m_pShader);
}

ActionMenu::MenuItem* ActionMenu::MenuItem::GetNext() { return m_pNext; }

ActionMenu::MenuItem* ActionMenu::MenuItem::GetSubMenu() { return m_pSubmenu; }

unsigned int ActionMenu::MenuItem::GetMenuItemCount()
{
    unsigned int count = 1;
    MenuItem* items = GetNext();
    while (items)
    {
        count++;
        items = items->GetNext();
    }
    return count;
}

void ActionMenu::PushControllerButtonFilter(bool usingClassicMode)
{
    if (m_filterId != 0)
    {
        return;
    }

    EController* pCtrl = _gpAptViewer->GetPlayersController();
    if (!pCtrl)
    {
        return;
    }

    m_filterId = pCtrl->AddFilter(0, "ActionMenu", EController::kDefaultFilterPriority);
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_CANCEL);
#if defined(EA_PLATFORM_REVOLUTION)
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_SELECT_ACTION);
#else
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_SELECT);
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP);
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN);
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT);
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT);
#endif
    pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_SWITCH_SIM_RIGHT);
    if (usingClassicMode)
        pCtrl->AddCmdToFilter(m_filterId, ECTRL_CMD_RIGHT_STICK);
}

void ActionMenu::PopControllerButtonFilter()
{
    if (m_filterId == 0)
    {
        return;
    }

    EController* pCtrl = _gpAptViewer->GetPlayersController();
    if (pCtrl)
    {
        pCtrl->RemoveFilter(m_filterId);
        m_filterId = 0;
    }
}

void ActionMenu::SortSelectedSimToBottom(ActionMenu::MenuItem* in_menu, ActionMenu::MenuItem* parent_menu)
{
    if (!_globals._pSelectedSim)
    {
        return;
    }

    cXObject* ourSim = _globals._pSelectedSim->GetObject();
    MenuItem* submenu = in_menu->GetSubMenu();
    if (submenu)
    {
        SortSelectedSimToBottom(in_menu->GetSubMenu(), in_menu);
    }

    MenuItem* current = in_menu;
    bool found = false;
    MenuItem* prev = NULL;
    while (current->GetNext() && !found)
    {
        if (current->m_pObj == ourSim)
        {
            found = true;
        }
        else
        {
            prev = current;
            current = current->GetNext();
        }
    }
    if (!found)
    {
        return;
    }
    if (!current->GetNext())
    {
        return;
    }

    if (prev)
    {
        prev->m_pNext = current->GetNext();
    }
    else if (parent_menu->GetSubMenu() == current)
    {
        parent_menu->m_pSubmenu = current->GetNext();
    }
    else if (parent_menu->GetNext() == current)
    {
        parent_menu->m_pNext = current->GetNext();
    }

    MenuItem* temp = current;
    while (temp->GetNext())
    {
        temp = temp->GetNext();
    }
    temp->m_pNext = current;
    current->m_pNext = NULL;
}

void ActionMenu::SetBackdrop(bool bRed)
{ _gpAptViewer->NewCallFunction("imuSetBackdrop", NULL, NULL, 1, bRed ? "1" : "0"); }

void ActionMenu::SetupHarvestCount(int n)
{
    if (n > 0 && n < 9999)
        m_harvestCount = n;
}

int ActionMenu::GetControllerStatus(EController* pCtrl) { return pCtrl->GetStatus(); }
