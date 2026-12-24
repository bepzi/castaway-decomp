#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "common/engine/graphics/e_graphics.h"
#include "target/game/aptviewer.h"
#include <cstring>
#include "common/engine/utility/interestfade.h"
#include "target/game/global.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/camera.h"
#include "target/game/gamedata.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "common/engine/core/e_engine.h"
#include <EASTL/algorithm.h>
#include "target/game/interactor/interactortypes.h"
#include "target/game/cameramanager.h"
#include "target/game/iobjectman.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "common/engine/utility/e_debugmenu.h"
#include "common/base/stdio/ea_printf.h"
#include "common/base/e_standard_macros.h"

InteractorModule::CursorMovementTracker::CursorMovementTracker(int left, int right, int top, int bottom)
    : m_MaxCursorSpeed(400.0f)
    , m_CurrentCursorSpeed(0.0f)
    , m_FuzzyEdgeWidth(20)
    , m_ScreenLeftCursorCutoff(left)
    , m_ScreenRightCursorCutoff(right)
    , m_ScreenTopCursorCutoff(top)
    , m_ScreenBottomCursorCutoff(bottom)
    , m_CurrentPixelX(0)
    , m_CurrentPixelY(0)
    , m_ForcingEdge(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_LastControllerCursorPosition(0.0f)
    , m_ControllerCursorSameSpotCount(0)
#endif
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_ScreenLeftCursorCutoff -= GetWidescreenOffset();
    m_ScreenRightCursorCutoff += GetWidescreenOffset();

    m_MiddleScreenWidth = m_ScreenLeftCursorCutoff + 0.5f * (m_ScreenRightCursorCutoff - m_ScreenLeftCursorCutoff);
    m_MiddleScreenHeight = m_ScreenTopCursorCutoff + 0.5f * (m_ScreenBottomCursorCutoff - m_ScreenTopCursorCutoff);
#endif

    CURTarget::Instance()->SetPosition(m_CurrentPixelX, m_CurrentPixelY);
}

void InteractorModule::CursorMovementTracker::SetEdgeFuzziness(int fuzzyEdgeWidth)
{ m_FuzzyEdgeWidth = fuzzyEdgeWidth; }

void InteractorModule::CursorMovementTracker::SetCursor(int xpos, int ypos)
{
    m_CurrentPixelX = xpos;
    m_CurrentPixelY = ypos;
    CURTarget::Instance()->SetPosition(xpos, ypos);
}

void InteractorModule::CursorMovementTracker::Reset()
{
    m_CurrentCursorSpeed = 0.0f;
    CURTarget::Instance()->SetPosition(m_CurrentPixelX, m_CurrentPixelY);
}

float InteractorModule::CursorMovementTracker::GetTotalBorderInfluence(int xpos, int ypos, EVec2* outVec)
{
    float leftInf = GetEdgeInfluence(m_ScreenLeftCursorCutoff + m_FuzzyEdgeWidth, m_ScreenLeftCursorCutoff, xpos);
    float rightInf = GetEdgeInfluence(m_ScreenRightCursorCutoff - m_FuzzyEdgeWidth, m_ScreenRightCursorCutoff, xpos);
    float topInf = GetEdgeInfluence(m_ScreenTopCursorCutoff + m_FuzzyEdgeWidth, m_ScreenTopCursorCutoff, ypos);
    float bottomInf = GetEdgeInfluence(m_ScreenBottomCursorCutoff - m_FuzzyEdgeWidth, m_ScreenBottomCursorCutoff, ypos);
    float maxInfluence = eastl::max(eastl::max(leftInf, rightInf), eastl::max(topInf, bottomInf));

    if (outVec)
    {
        EVec2 leftVec(-leftInf, 0.0f);
        EVec2 rightVec(rightInf, 0.0f);
        EVec2 topVec(0.0f, -topInf);
        EVec2 bottomVec(0.0f, bottomInf);
        *outVec = leftVec + rightVec + topVec + bottomVec;
        outVec->Normalize();
    }

    return maxInfluence;
}

float InteractorModule::CursorMovementTracker::GetEdgeInfluence(int fuzzyStart, int edge, int pos)
{
    float inf = (pos - fuzzyStart) / (float)(edge - fuzzyStart);
    inf = eastl::min(inf, 1.0f);
    inf = eastl::max(inf, 0.0f);
    return inf;
}

static const int kMaxCursorStep = 50; // in pixels per frame
static const float kCursorAcceleration = 800.0f;

void InteractorModule::CursorMovementTracker::UpdateCursorPositionFromJoystick()
{
    if (m_ForcingEdge)
    {
        return;
    }

    float input_dx = 0.0f;
    float input_dy = 0.0f;
    float delta_t = _dt;
    float acceleration = kCursorAcceleration;

    if (m_CurrentCursorSpeed < 0.0f)
    {
        m_CurrentCursorSpeed = 0.0f;
    }
    if (delta_t < 0.0f)
    {
        delta_t = 0.0f;
    }

    input_dx = m_StickInput.x;
    input_dy = m_StickInput.y;

    EVec2 input_buffer(m_StickInput);
    float stickInputMagnitude = input_buffer.Mag();
    float cursorSpeedFactor = eastl::min(stickInputMagnitude, 1.0f);

    float adjustedMaxCursorSpeed = m_MaxCursorSpeed * cursorSpeedFactor;

    float offset_factor = 0.5f * acceleration * delta_t + m_CurrentCursorSpeed;
    offset_factor = eastl::min(offset_factor, adjustedMaxCursorSpeed);

    m_CurrentCursorSpeed += acceleration * delta_t;
    m_CurrentCursorSpeed = eastl::min(m_CurrentCursorSpeed, adjustedMaxCursorSpeed);

    int screen_dx = eastl::min((int)(offset_factor * delta_t * input_dx), (int)kMaxCursorStep);
    int screen_dy = eastl::min((int)(offset_factor * delta_t * input_dy), (int)kMaxCursorStep);
    UpdateCurrentFuzzyEdgeInfluence(screen_dx, screen_dy);

    screen_dx = (int)(screen_dx * (1.0f - m_CurrentFuzzyEdgeInfluence));
    screen_dy = screen_dy * (1.0f - m_CurrentFuzzyEdgeInfluence);

    m_CurrentPixelX += screen_dx;
    m_CurrentPixelY -= screen_dy;
}

void InteractorModule::CursorMovementTracker::UpdateCurrentFuzzyEdgeInfluence(int screen_dx, int screen_dy)
{
    EVec2 edgeVec;
    float currentFuzzyInfluence = GetTotalBorderInfluence(m_CurrentPixelX, m_CurrentPixelY, &edgeVec);
    EVec2 moveVec(screen_dx, -screen_dy);
    moveVec.Normalize();
    m_CurrentFuzzyEdgeInfluence = currentFuzzyInfluence * eastl::max(0.0f, edgeVec * moveVec);
}

#if defined(EA_PLATFORM_REVOLUTION)
void InteractorModule::CursorMovementTracker::UpdateCursorPositionFromControllerCursor()
{
    float newPixelX = m_MiddleScreenWidth + m_ControllerCursorPosition.x * m_MiddleScreenWidth;
    float newPixelY = m_MiddleScreenHeight + m_ControllerCursorPosition.y * m_MiddleScreenHeight;

    int screen_dx = eastl::min((int)(newPixelX - m_CurrentPixelX), (int)kMaxCursorStep);
    int screen_dy = eastl::min((int)(m_CurrentPixelY - newPixelY), (int)kMaxCursorStep);
    UpdateCurrentFuzzyEdgeInfluence(screen_dx, screen_dy);

    m_CurrentPixelX = (int)newPixelX;
    m_CurrentPixelY = newPixelY;
}

static const int kMaxCursorSameSpotCount = 30;

bool InteractorModule::CursorMovementTracker::UseControllerCursorPosInsteadOfJoystick()
{
    if (_globals.Cheats.m_StopReadingDPD)
    {
        return false;
    }

    if (m_LastControllerCursorPosition == m_ControllerCursorPosition)
    {
        if (m_ControllerCursorSameSpotCount > kMaxCursorSameSpotCount)
        {
            return false;
        }
        m_ControllerCursorSameSpotCount++;
    }
    else
    {
        m_ControllerCursorSameSpotCount = 0;
        m_LastControllerCursorPosition = m_ControllerCursorPosition;
    }

    return m_ControllerCursorPosition != EVec2(0.0f);
}

void InteractorModule::CursorMovementTracker::UpdateCursorAlpha()
{
    if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->GetLetterBox())
    {
        CURTarget::Instance()->SetCursorAlpha(0);
    }
    else if (_gd.m_pH2DTarget && !_gd.m_pH2DTarget->GetPauseMenuActive() && !_gd.m_pH2DTarget->IsCursorOverSuperHud() &&
             !_gd.m_pH2DTarget->IsHudReturnPending() && !_gd.m_SimSwitcherLockout && _gd.m_pH2DTarget->m_pActionMenu &&
             (_gd.m_pH2DTarget->m_pActionMenu->IsMenuAvailable() || !_gd.m_pH2DTarget->m_pActionMenu->IsDPDOverMenu()))
    {
        CURTarget::Instance()->SetCursorAlpha_Low();
    }
    else
    {
        CURTarget::Instance()->SetCursorAlpha_Max();
    }
}

static const int kWidescreenCursorMargin = 120;
static const int kMaxCursorY = 435;
#endif

void InteractorModule::CursorMovementTracker::Update(const EVec2& stickInput,
                                                     EVec2& clearOutput,
                                                     EVec2& edgeOutput,
                                                     bool forceEdge,
                                                     const EVec2& controllerCursorPosition)
{
#if !defined(EA_PLATFORM_REVOLUTION)
    if (UISimulatorSupport::IsG2DSpawned())
    {
        return;
    }
#endif

    m_StickInput = stickInput;
    m_ForcingEdge = forceEdge;
#if defined(EA_PLATFORM_REVOLUTION)
    m_ControllerCursorPosition = controllerCursorPosition;

    if (UseControllerCursorPosInsteadOfJoystick())
    {
        UpdateCursorPositionFromControllerCursor();
    }
    else
#endif
    {
        UpdateCursorPositionFromJoystick();
    }

#if !defined(EA_PLATFORM_REVOLUTION)
    if (m_CurrentPixelX < m_ScreenLeftCursorCutoff || m_CurrentPixelX > m_ScreenRightCursorCutoff ||
        m_CurrentPixelY < m_ScreenTopCursorCutoff || m_CurrentPixelY > m_ScreenBottomCursorCutoff)
    {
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
    }
#endif

    CURTarget::Instance()->SetPosition(m_CurrentPixelX, m_CurrentPixelY);
    clearOutput.x = m_CurrentPixelX;
    clearOutput.y = m_CurrentPixelY;

#if defined(EA_PLATFORM_REVOLUTION)
    UpdateCursorAlpha();

    if (_pGfx->GetWiiWideScreen())
    {
        int x = m_CurrentPixelX < -kWidescreenCursorMargin ? -kWidescreenCursorMargin : m_CurrentPixelX;
        clearOutput.x = x < SCREEN_WIDTH + kWidescreenCursorMargin ? x : SCREEN_WIDTH + kWidescreenCursorMargin;
    }
    else
    {
        int x = m_CurrentPixelX < 0 ? 0 : m_CurrentPixelX;
        clearOutput.x = x < SCREEN_WIDTH ? x : SCREEN_WIDTH;
    }

    int y = m_CurrentPixelY < 0 ? 0 : m_CurrentPixelY;
    clearOutput.y = y < kMaxCursorY ? y : kMaxCursorY;

    bool bUseControllerCursorInsteadOfJoystick = UseControllerCursorPosInsteadOfJoystick();
    if (bUseControllerCursorInsteadOfJoystick)
    {
        static int useStickPanning = 1;
        if (useStickPanning == 1 && !_globals.Cheats.m_UseDpdPanning)
        {
            edgeOutput = stickInput;
        }
        else if (forceEdge)
        {
            edgeOutput.x = controllerCursorPosition.x;
            edgeOutput.y = -controllerCursorPosition.y;
        }
        else
        {
            edgeOutput.x = controllerCursorPosition.x * m_CurrentFuzzyEdgeInfluence;
            edgeOutput.y = -controllerCursorPosition.y * m_CurrentFuzzyEdgeInfluence;
        }
    }
    else
#endif
    {
        if (forceEdge)
        {
            edgeOutput = stickInput;
        }
        else
        {
            edgeOutput = stickInput * m_CurrentFuzzyEdgeInfluence;
        }
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
float InteractorModule::WiiMoteToMenuInteractor::m_BottomCursorLimit;
float InteractorModule::WiiMoteToMenuInteractor::m_TopCursorLimit;

InteractorModule::WiiMoteToMenuInteractor::WiiMoteToMenuInteractor()
    : m_nWiiMoteMenuSelect(0), m_vBoundingBox(0.0f, 0.0f, 0.0f, 0.0f)
{
}

bool InteractorModule::WiiMoteToMenuInteractor::CheckForNunchukDpadEmulation(EController* pCtrl,
                                                                             unsigned int menuItemCount,
                                                                             unsigned int* outNewSelectedItem,
                                                                             bool bReverseOrder)
{
    bool retVal = false;
    float nunchukTilt;
    pCtrl->GetNunchukTilt(&nunchukTilt);

    if (menuItemCount != 0)
    {
        float incrementPerMenuItem = 2.0f / menuItemCount;
        unsigned int selectedItem;
        if (bReverseOrder)
        {
            selectedItem = (menuItemCount - 1 < ((int)((1.0f + nunchukTilt) / incrementPerMenuItem) < 0 ?
                                                     0 :
                                                     (int)((1.0f + nunchukTilt) / incrementPerMenuItem))) ?
                               menuItemCount - 1 :
                               ((int)((1.0f + nunchukTilt) / incrementPerMenuItem) < 0 ?
                                    0 :
                                    (int)((1.0f + nunchukTilt) / incrementPerMenuItem));
            selectedItem = (menuItemCount - 1) - selectedItem;
        }
        else
        {
            selectedItem = (menuItemCount - 1 < ((int)((1.0f + nunchukTilt) / incrementPerMenuItem) < 0 ?
                                                     0 :
                                                     (int)((1.0f + nunchukTilt) / incrementPerMenuItem))) ?
                               menuItemCount - 1 :
                               ((int)((1.0f + nunchukTilt) / incrementPerMenuItem) < 0 ?
                                    0 :
                                    (int)((1.0f + nunchukTilt) / incrementPerMenuItem));
        }

        if (m_nWiiMoteMenuSelect != selectedItem)
        {
            m_nWiiMoteMenuSelect = selectedItem;
            retVal = true;
            *outNewSelectedItem = selectedItem;
        }
    }

    return retVal;
}

bool InteractorModule::WiiMoteToMenuInteractor::IsCursorInBoundingBox(EController* pCtrl)
{
    if (!UsingValidBoundingBox())
    {
        return false;
    }

    EVec2 controllerCursorPosition;
    pCtrl->GetControllerCursorPosition(&controllerCursorPosition);
    return InBoundingBox(controllerCursorPosition);
}

bool InteractorModule::WiiMoteToMenuInteractor::IsCursorInScrollBar(EController* pCtrl,
                                                                    float scrollWidth,
                                                                    float barFraction,
                                                                    bool& bUp)
{
    bool bRetVal = false;
    if (UsingValidBoundingBox())
    {
        EVec2 controllerCursorPosition;
        pCtrl->GetControllerCursorPosition(&controllerCursorPosition);
        if (controllerCursorPosition.x >= m_vBoundingBox.z &&
            controllerCursorPosition.x <= m_vBoundingBox.z + scrollWidth &&
            controllerCursorPosition.y >= m_vBoundingBox.y && controllerCursorPosition.y <= m_vBoundingBox.w)
        {
            float arrowHeight = barFraction * (m_vBoundingBox.w - m_vBoundingBox.y);
            if (controllerCursorPosition.y < m_vBoundingBox.y + arrowHeight)
            {
                bUp = true;
                bRetVal = true;
            }
            else if (controllerCursorPosition.y > m_vBoundingBox.w - arrowHeight)
            {
                bUp = false;
                bRetVal = true;
            }
        }
    }

    return bRetVal;
}

void InteractorModule::WiiMoteToMenuInteractor::SetBoundingBox_Int(InteractorModule::CursorMovementTracker* pTracker,
                                                                   int x1,
                                                                   int y1,
                                                                   int x2,
                                                                   int y2)
{
    int left;
    int right;
    int top;
    int bottom;
    pTracker->GetCutoffs(left, right, top, bottom);

    float fMidPointX = left + 0.5f * (right - left);
    float fMidPointY = top + 0.5f * (bottom - top);

    float cx1 = (x1 - fMidPointX) / fMidPointX;
    float cy1 = (y1 - fMidPointY) / fMidPointY;
    float cx2 = (x2 - fMidPointX) / fMidPointX;
    float cy2 = (y2 - fMidPointY) / fMidPointY;

    SetBoundingBox(cx1, cy1, cx2, cy2);
}

void InteractorModule::WiiMoteToGridInteractor::SetMaxItems(int max)
{
    if (m_KeyPositions)
    {
        delete[] m_KeyPositions;
    }
    m_KeyPositions = NULL;

    m_MAX_NUM_ITEMS = max;
    m_KeyPositions = new MenuItemPosition[max];

    m_keyAddIndex = 0;
    m_selectedRow = 0;
    m_selectedColumn = 0;
    m_xOffset = 0;
    m_yOffset = 0;
    m_SizeX = 0;
    m_SizeY = 0;
}

bool InteractorModule::WiiMoteToMenuInteractor::CheckForWiiMoteDpadEmulation(EController* pCtrl,
                                                                             unsigned int menuItemCount,
                                                                             unsigned int* outNewSelectedItem,
                                                                             bool bReverseOrder,
                                                                             bool bAllowUnselected)
{
    static float controllerPadding = 0.2f;
    bool retVal = false;

    EVec2 controllerCursorPosition;
    pCtrl->GetControllerCursorPosition(&controllerCursorPosition);

    if (menuItemCount != 0 && controllerCursorPosition != EVec2(0.0f) && !_globals.Cheats.m_StopReadingDPD)
    {
        unsigned int selectedItem;
        if (UsingValidBoundingBox())
        {
            if (InBoundingBox(controllerCursorPosition))
            {
                float increment = (m_vBoundingBox.w - m_vBoundingBox.y) / menuItemCount;
                if (bReverseOrder)
                {
                    selectedItem =
                        (menuItemCount - 1 < ((int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment) < 0 ?
                                                  0 :
                                                  (int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment))) ?
                            menuItemCount - 1 :
                            ((int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment) < 0 ?
                                 0 :
                                 (int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment));
                    selectedItem = (menuItemCount - 1) - selectedItem;
                }
                else
                {
                    selectedItem =
                        (menuItemCount - 1 < ((int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment) < 0 ?
                                                  0 :
                                                  (int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment))) ?
                            menuItemCount - 1 :
                            ((int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment) < 0 ?
                                 0 :
                                 (int)((controllerCursorPosition.y - m_vBoundingBox.y) / increment));
                }
            }
            else if (bAllowUnselected)
            {
                bool bChangeOccurred = false;
                if (m_nWiiMoteMenuSelect != menuItemCount)
                {
                    m_nWiiMoteMenuSelect = menuItemCount;
                    bChangeOccurred = true;
                    *outNewSelectedItem = menuItemCount;
                }
                return bChangeOccurred;
            }
            else
            {
                return false;
            }
        }
        else
        {
            float currentYPosition = controllerCursorPosition.y;
            if (currentYPosition + controllerPadding < m_TopCursorLimit)
            {
                m_TopCursorLimit = currentYPosition + controllerPadding;
            }
            else if (currentYPosition - controllerPadding > m_BottomCursorLimit)
            {
                m_BottomCursorLimit = currentYPosition - controllerPadding;
            }

            float increment = (m_BottomCursorLimit - m_TopCursorLimit) / menuItemCount;
            selectedItem = (menuItemCount - 1 < ((int)((currentYPosition - m_TopCursorLimit) / increment) < 0 ?
                                                     0 :
                                                     (int)((currentYPosition - m_TopCursorLimit) / increment))) ?
                               menuItemCount - 1 :
                               ((int)((currentYPosition - m_TopCursorLimit) / increment) < 0 ?
                                    0 :
                                    (int)((currentYPosition - m_TopCursorLimit) / increment));
            selectedItem = (menuItemCount - 1) - selectedItem;
        }

        if (m_nWiiMoteMenuSelect != selectedItem)
        {
            m_nWiiMoteMenuSelect = selectedItem;
            retVal = true;
            *outNewSelectedItem = selectedItem;
        }
    }

    return retVal;
}

bool InteractorModule::WiiMoteToMenuInteractor::DoWiiMoteDpadEmulation(EController* pCtrl,
                                                                       unsigned int menuItemCount,
                                                                       unsigned int currentSelectedItem,
                                                                       unsigned int controllerNum)
{
    bool retVal = false;
    unsigned int selectedItem = currentSelectedItem;

    if (CheckForWiiMoteDpadEmulation(pCtrl, menuItemCount, &selectedItem, false, false))
    {
        if (selectedItem < currentSelectedItem)
        {
            _gpAptViewer->AddUpToQue(controllerNum);
        }
        else if (selectedItem > currentSelectedItem)
        {
            _gpAptViewer->AddDownToQue(controllerNum);
        }

        if (selectedItem != currentSelectedItem)
        {
            if (_globals.m_pOptionsRecon->m_bRumble)
            {
                _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
            }
            retVal = true;
        }
    }

    return retVal;
}

InteractorModule::WiiMoteToGridInteractor::MenuItemPosition::MenuItemPosition()
{
    x = 0;
    y = 0;
    row = 0;
    column = 0;
    bValid = false;
}

InteractorModule::WiiMoteToGridInteractor::MenuItemPosition::~MenuItemPosition() {}

InteractorModule::WiiMoteToGridInteractor::WiiMoteToGridInteractor(
    int maxItems,
    char* selectFunction,
    InteractorModule::GridInteractorResponseHandler* handler,
    char* deselectAllFunction)
{
    m_MAX_NUM_ITEMS = maxItems;
    m_AptFunctionName_Select = selectFunction;
    m_ResponseHandler = handler;
    m_AptFunctionName_DeSelectAll = deselectAllFunction;

    m_KeyPositions = new MenuItemPosition[maxItems];
    m_keyAddIndex = 0;
    m_selectedRow = 0;
    m_selectedColumn = 0;
    m_xOffset = 0;
    m_yOffset = 0;
    m_SizeX = 0;
    m_SizeY = 0;
}

InteractorModule::WiiMoteToGridInteractor::~WiiMoteToGridInteractor()
{
    if (m_KeyPositions)
    {
        SAFE_DELETE_ARR(m_KeyPositions);
    }
}

void InteractorModule::WiiMoteToGridInteractor::ValidateRow(int row, bool bValid)
{
    for (int i = 0; i < m_MAX_NUM_ITEMS; i++)
    {
        MenuItemPosition* currentKey = &m_KeyPositions[i];
        if (row == currentKey->row)
        {
            currentKey->bValid = bValid;
        }
    }
}

static const int kSelectFunctionParamCount = 2;

void InteractorModule::WiiMoteToGridInteractor::FindKeyByCursorIntersection(EVec2& cursor)
{
    MenuItemPosition* selectedKey = NULL;
    for (int i = 0; i < m_MAX_NUM_ITEMS; i++)
    {
        MenuItemPosition* currentKey = &m_KeyPositions[i];
        if (currentKey->bValid && cursor.x > currentKey->x + m_xOffset && cursor.y > currentKey->y + m_yOffset)
        {
            bool bKeyFound = true;
            if (currentKey->width > 0 || currentKey->height > 0)
            {
                if (cursor.x > currentKey->x + m_xOffset + currentKey->width ||
                    cursor.y > currentKey->y + m_yOffset + currentKey->height)
                {
                    bKeyFound = false;
                }
            }
            else if (m_SizeX > 0.0f && m_SizeY > 0.0f)
            {
                if (cursor.x > currentKey->x + m_xOffset + m_SizeX || cursor.y > currentKey->y + m_yOffset + m_SizeY)
                {
                    bKeyFound = false;
                }
            }

            if (bKeyFound &&
                (!selectedKey || currentKey->row > selectedKey->row || currentKey->column > selectedKey->column))
            {
                selectedKey = currentKey;
            }
        }
    }

    if (selectedKey)
    {
        if (selectedKey->bValid && (m_selectedRow != selectedKey->row || m_selectedColumn != selectedKey->column))
        {
            m_selectedRow = selectedKey->row;
            m_selectedColumn = selectedKey->column;

            if (m_AptFunctionName_Select)
            {
                char param1[8];
                char param2[8];
                Sprintf(param1, "%d", m_selectedColumn);
                Sprintf(param2, "%d", m_selectedRow);

                char* const params[kSelectFunctionParamCount] = { param1, param2 };
                _globals._pAptViewer->NewCallFunction2(m_AptFunctionName_Select, NULL, NULL, kSelectFunctionParamCount,
                                                       params);
            }
            else if (m_ResponseHandler)
            {
                m_ResponseHandler->OnSelectionChanged(m_selectedRow, m_selectedColumn);
            }
        }
    }
    else if (m_selectedColumn < m_MAX_NUM_ITEMS && m_AptFunctionName_DeSelectAll)
    {
        _globals._pAptViewer->NewCallFunction(m_AptFunctionName_DeSelectAll, NULL, NULL, 0);
        m_selectedRow = m_MAX_NUM_ITEMS;
        m_selectedColumn = m_MAX_NUM_ITEMS;
    }
}

void InteractorModule::WiiMoteToGridInteractor::AddKey(const char* keyData)
{
    if (m_keyAddIndex < 0 || m_keyAddIndex >= m_MAX_NUM_ITEMS)
    {
        return;
    }

    char* pStr = (char*)keyData;
    int i;
    for (i = 0; pStr && i < MenuItemPosition::kNumKeyData; i++)
    {
        m_KeyPositions[m_keyAddIndex].keyData[i] = AtoI(pStr);
        pStr = std::strstr(pStr, ":");
        if (pStr)
        {
            pStr++;
        }
    }

    for (int count = i; count < MenuItemPosition::kNumKeyData; count++)
    {
        m_KeyPositions[m_keyAddIndex].keyData[count] = 0;
    }

    m_KeyPositions[m_keyAddIndex].bValid = true;
    m_keyAddIndex++;
}
#endif

InteractorModule::UndoRedoCommand::UndoRedoCommand() { Erase(); }

void InteractorModule::UndoRedoCommand::Erase() { memset(this, 0, sizeof(*this)); }

InteractorModule::BluePrintGrid* InteractorModule::Interactor::s_pBPG = NULL;

InteractorModule::Interactor::Interactor()
    : m_playerId(0)
    , m_pCamera(NULL)
    , m_pos(0.0f)
    , m_lastPos(0.0f)
    , m_snapPos(0.0f)
    , m_bSnapTo(false)
    , m_bAction(false)
    , m_DrawState(0)
    , m_extents(0.0f)
    , m_idleTime(0.0f)
    , m_interestFade(PyramidFade::kInterestFade_NoObjects)
    , m_BaseCursorState(CURTarget::kCursorState_Arrow)
    , m_CURRefID(0)
{
    m_StickInputValueRead[kMoveStick] = m_StickInputValueRead[kCameraStick] = EVec2(0.0f);
    m_bStickCentered[kMoveStick] = m_bStickCentered[kCameraStick] = false;
#if defined(EA_PLATFORM_REVOLUTION)
    m_ControllerCursorPosition = EVec2(0.0f);
#endif
}

void InteractorModule::Interactor::Update(float)
{
    m_lastPos = m_pos;
    g_pyramidFade.SetInterestFade(m_interestFade);
}

void InteractorModule::Interactor::AttachCamera(ESimsCam* camera) { m_pCamera = camera; }

ESimsCam* InteractorModule::Interactor::GetAttachedCamera() { return m_pCamera; }

void InteractorModule::Interactor::GetInteractorInfo(InteractorModule::InteractorInfo& info)
{
    info.m_floorPos.x = m_pos.x;
    info.m_floorPos.y = m_pos.y;
    info.m_extents = m_extents;
}

void InteractorModule::Interactor::SetExtents(const EVec2& extents) { m_extents = extents; }

void InteractorModule::Interactor::OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd)
{
    if (cmd == InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_X)
    {
        m_StickInputValueRead[kMoveStick] = EVec2(0.0f);
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y)
    {
        // POTENTIAL RETAIL BUG: writes the camera stick
        m_StickInputValueRead[kCameraStick] = EVec2(0.0f);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X)
    {
        m_ControllerCursorPosition.x = 0.0f;
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y)
    {
        m_ControllerCursorPosition.y = 0.0f;
    }
#endif
}

void InteractorModule::Interactor::OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                   float value)
{
    if (cmd == InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_X)
    {
        m_StickInputValueRead[kMoveStick] = EVec2(value);
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y)
    {
        // POTENTIAL RETAIL BUG: writes the camera stick
        m_StickInputValueRead[kCameraStick] = EVec2(value);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X)
    {
        m_ControllerCursorPosition.x = value;
    }
    else if (cmd == InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y)
    {
        m_ControllerCursorPosition.y = value;
    }
#endif
}

void InteractorModule::Interactor::ResetInputState()
{
    m_StickInputValueRead[kMoveStick] = m_StickInputValueRead[kCameraStick] = EVec2(0.0f);
    m_bStickCentered[kCameraStick] = true;
    m_bStickCentered[kMoveStick] = true;
}

static const float kMinSelectionRadius = 0.35f;
static const float kMaxSelectionRadius = 1.0f;

float InteractorModule::Interactor::GetSelectionRadius()
{
    ESimsCam* pCam = CameraManager::GetSingleton()->GetCamera();
    if (pCam)
    {
        float mu = pCam->GetCurZoomRatio();
        return BlendFloat(mu, kMinSelectionRadius, kMaxSelectionRadius);
    }

    return 0.0f;
}

void InteractorModule::Interactor::UpdateObjectHighlights(EIObjectMan* pObjMan)
{ pObjMan->TurnOffAllHighlights(m_playerId); }

EVec3& InteractorModule::Interactor::GetPos() { return m_pos; }

EVec3& InteractorModule::Interactor::GetSnappedPos() { return m_snapPos; }

void InteractorModule::Interactor::SnapToPos(const EVec3& pos)
{
    m_snapPos = pos;
    m_bSnapTo = true;
}

bool InteractorModule::Interactor::EitherStickCentered() const
{ return m_bStickCentered[kMoveStick] || m_bStickCentered[kCameraStick]; }

bool InteractorModule::Interactor::HasMoved() const { return m_pos != m_lastPos; }

int InteractorModule::Interactor::GetPlayerId() const { return m_playerId; }

void InteractorModule::Interactor::SetDrawState(int drawState) { m_DrawState = drawState; }

int InteractorModule::Interactor::GetDrawState() const { return m_DrawState; }

void InteractorModule::Interactor::SetBaseCursorState(CURTarget::CursorState baseCursorState)
{ m_BaseCursorState = baseCursorState; }

void InteractorModule::Interactor::SetBaseCursorStateAndHighlight(CURTarget::CursorState state, bool highlight)
{
    m_BaseCursorState = state;
    if (!kHasControllerCursor || !BlockInteractorUpdate())
    {
        CURTarget::Instance()->SetCursorHighlight(highlight);
    }
}

bool InteractorModule::Interactor::BlockInteractorUpdate()
{
#if defined(EA_PLATFORM_REVOLUTION)
    bool menuAvail =
        _gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu && _gd.m_pH2DTarget->m_pActionMenu->IsMenuAvailable();
    bool paused = _gd.m_pH2DTarget && _gd.m_pH2DTarget->GetPauseMenuActive();
    return paused || !menuAvail || _gd.m_SimSwitcherLockout;
#else
    return false;
#endif
}
