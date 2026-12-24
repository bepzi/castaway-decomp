#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/utility/e_ctrl.h"

#include <stdlib.h>
#include "common/base/e_standard_macros.h"

int EController::_nCtrlPads;

EController::EController() : m_id(_nCtrlPads++), m_status(0), m_filterStackTop(-1)
{
    m_pButtonToCommand = NULL;
    m_numCommands = 0;
    m_bIsControlFaked = false;
    m_fakeButtons = 0;
    m_autoRepeatState = 0;
    m_autoRepeatDelay = 10;
    m_autoRepeatRate = 3;
    m_pControllerThreadData = NULL;
    m_pControllerAppData = NULL;
    m_bEnableVibration = true;

    m_pControllerThreadData = new EControllerData;
    m_pControllerAppData = new EControllerData;

    int i;
    for (i = 0; i < kNumSticks; i++)
    {
        m_bAxesSwapped[i] = false;
        m_axisDirection[i][E_STICK_AXIS_Y] = 1;
        m_axisDirection[i][E_STICK_AXIS_X] = 1;
    }

    for (i = 0; i < kNumAutoRepeatButtons; i++)
    {
        m_autoRepeat[i] = m_autoRepeatDelay;
    }
}

EController::~EController()
{
    if (m_pControllerThreadData)
    {
        SAFE_DELETE(m_pControllerThreadData);
    }
    if (m_pControllerAppData)
    {
        SAFE_DELETE(m_pControllerAppData);
    }
}

void EController::Update()
{
    if (m_id == 0)
    {
        _lastCtrlUpdate = _retracecount;
    }

    m_pControllerAppData->Reset(false);
    *m_pControllerAppData = *m_pControllerThreadData;
    UpdateAutoRepeat();
}

void EController::UpdateAutoRepeat()
{
    m_autoRepeatState = m_pControllerAppData->pressed;
    for (int cur = 0; cur < kNumAutoRepeatButtons; cur++)
    {
        if (m_pControllerAppData->pressed & (1 << cur))
        {
            m_autoRepeat[cur] = m_autoRepeatDelay;
        }
        else if (m_pControllerAppData->wasDown & (1 << cur))
        {
            m_autoRepeat[cur]--;
            if (m_autoRepeat[cur] == 0)
            {
                m_autoRepeatState |= 1 << cur;
                m_autoRepeat[cur] = m_autoRepeatRate;
            }
        }
        else
        {
            m_autoRepeat[cur] = m_autoRepeatDelay;
        }
    }
}

void EController::ClearAllData() { m_pControllerThreadData->Clear((m_status & kStatusFlagStable) != 0); }

void EController::ClearAppData(bool bClearWasUp) { m_pControllerAppData->Clear(bClearWasUp); }

int EBtnToCmdAssoc::CompareControllerCommands(const void* pA, const void* pB)
{
    if (((const EBtnToCmdAssoc*)pA)->nCommandId < ((const EBtnToCmdAssoc*)pB)->nCommandId)
    {
        return -1;
    }

    return ((const EBtnToCmdAssoc*)pA)->nCommandId > ((const EBtnToCmdAssoc*)pB)->nCommandId;
}

void EController::SetCommandMap(EBtnToCmdAssoc* commands, int numCommands)
{
    m_pButtonToCommand = commands;
    m_numCommands = numCommands;
    qsort(commands, numCommands, sizeof(EBtnToCmdAssoc), EBtnToCmdAssoc::CompareControllerCommands);
}

void EController::InvertHorizontalAxis(int stick)
{ m_axisDirection[stick][E_STICK_AXIS_X] = -m_axisDirection[stick][E_STICK_AXIS_X]; }

void EController::InvertVerticalAxis(int stick)
{ m_axisDirection[stick][E_STICK_AXIS_Y] = -m_axisDirection[stick][E_STICK_AXIS_Y]; }

bool EController::IsInUse()
{
    bool buttons = GetBtnDownAny(E_BTN_ALL_MASK, kIgnoreFilters) || GetBtnPressedAny(E_BTN_ALL_MASK, kIgnoreFilters) ||
                   GetBtnReleasedAny(E_BTN_ALL_MASK, kIgnoreFilters);
    return buttons || GetStick(E_STICK_LEFT, E_STICK_AXIS_X, kIgnoreFilters) != 0.0f ||
           GetStick(E_STICK_LEFT, E_STICK_AXIS_Y, kIgnoreFilters) != 0.0f ||
           GetStick(E_STICK_RIGHT, E_STICK_AXIS_X, kIgnoreFilters) != 0.0f ||
           GetStick(E_STICK_RIGHT, E_STICK_AXIS_Y, kIgnoreFilters) != 0.0f;
}

void EController::Flush()
{
    m_pControllerAppData->released = 0;
    m_pControllerAppData->pressed = 0;
    m_pControllerThreadData->released = 0;
    m_pControllerThreadData->pressed = 0;
}

bool EController::HasVibration() const { return false; }

bool EController::IsMotorOneActive() const { return m_MotorStates.m_IntensityOne > 0.0f; }

bool EController::IsMotorTwoActive() const { return m_MotorStates.m_IntensityTwo > 0.0f; }

bool EController::VibrateMotorOne(float Intensity)
{
    if (!IsStable() || !m_bEnableVibration)
    {
        return false;
    }
    m_MotorStates.m_IntensityOne = Intensity;
    return true;
}

bool EController::VibrateMotorOne(float Intensity, float Delay)
{
    if (!m_bEnableVibration)
    {
        return false;
    }
    m_MotorStates.m_DelayOne = Delay;
    return VibrateMotorOne(Intensity);
}

bool EController::VibrateMotorTwo(float Intensity)
{
    if (!IsStable() || !m_bEnableVibration)
    {
        return false;
    }
    m_MotorStates.m_IntensityTwo = Intensity;
    return true;
}

bool EController::VibrateMotorTwo(float Intensity, float Delay)
{
    if (!m_bEnableVibration)
    {
        return false;
    }
    m_MotorStates.m_DelayTwo = Delay;
    return VibrateMotorTwo(Intensity);
}

bool EController::VibrateAll(float I1, float I2) { return VibrateMotorOne(I1) && VibrateMotorTwo(I2); }

bool EController::VibrateAll(float I1, float I2, float D1, float D2)
{ return VibrateMotorOne(I1, D1) && VibrateMotorTwo(I2, D2); }

bool EController::StopMotorOne()
{
#if defined(EA_PLATFORM_PS2)
    if (!IsStable())
    {
        return false;
    }
#endif

    m_MotorStates.m_DelayOne = 0.0f;
    m_MotorStates.m_IntensityOne = 0.0f;
    return true;
}

bool EController::StopMotorOne(float delayOne)
{
    m_MotorStates.m_DelayOne = delayOne;
    return true;
}

bool EController::StopMotorTwo()
{
#if defined(EA_PLATFORM_PS2)
    if (!IsStable())
    {
        return false;
    }
#endif

    m_MotorStates.m_DelayTwo = 0.0f;
    m_MotorStates.m_IntensityTwo = 0.0f;
    return true;
}

bool EController::StopMotorTwo(float delayTwo)
{
    m_MotorStates.m_DelayTwo = delayTwo;
    return true;
}

bool EController::StopVibration() { return StopMotorOne() && StopMotorTwo(); }

bool EController::UpdateVibration()
{
    if (m_MotorStates.m_DelayOne != 0.0f)
    {
        m_MotorStates.m_DelayOne -= _dt;
        if (m_MotorStates.m_DelayOne <= 0.0f)
        {
            m_MotorStates.m_DelayOne = 0.0f;
            StopMotorOne();
        }
    }

    if (m_MotorStates.m_DelayTwo != 0.0f)
    {
        m_MotorStates.m_DelayTwo -= _dt;
        if (m_MotorStates.m_DelayTwo <= 0.0f)
        {
            m_MotorStates.m_DelayTwo = 0.0f;
            StopMotorTwo();
        }
    }

    return true;
}

void EController::PauseMotors()
{
    m_MotorStatesBackup = m_MotorStates;
    StopVibration();
}

void EController::ResumeMotors()
{
    VibrateAll(m_MotorStatesBackup.m_IntensityOne, m_MotorStatesBackup.m_IntensityTwo, m_MotorStatesBackup.m_DelayOne,
               m_MotorStatesBackup.m_DelayTwo);
}

#if defined(EA_PLATFORM_REVOLUTION)
bool EController::GetControllerCursorPosition(EVec2* pPos)
{
    *pPos = m_pControllerAppData->cursorData;
    return true;
}

bool EController::GetNunchukTilt(float* pTilt)
{
    *pTilt = m_pControllerAppData->tilt;
    return true;
}
#endif

void EController::ResetControllerData(bool keepUp) { m_pControllerThreadData->Reset(keepUp); }

void EController::UpdateButtonData(unsigned int buttons)
{
    m_pControllerThreadData->lastButtons = m_pControllerThreadData->buttons;
    m_pControllerThreadData->buttons = buttons;
    unsigned int newReleased = m_pControllerThreadData->lastButtons & ~m_pControllerThreadData->buttons;
    unsigned int newPressed = m_pControllerThreadData->buttons & ~m_pControllerThreadData->lastButtons;

    for (int i = 0; i < kNumButtonBits; i++)
    {
        unsigned int mask = 1 << i;
        if (m_pControllerThreadData->bGotEvent.Get(i))
        {
            continue;
        }

        if ((newPressed & mask) && !(newReleased & mask))
        {
            m_pControllerThreadData->bPressedFirst.Set(i, true);
            m_pControllerThreadData->bGotEvent.Set(i, true);
        }
        else if ((newReleased & mask) && !(newPressed & mask))
        {
            m_pControllerThreadData->bPressedFirst.Set(i, false);
            m_pControllerThreadData->bGotEvent.Set(i, true);
        }
    }

    m_pControllerThreadData->wasDown |= m_pControllerThreadData->buttons;
    m_pControllerThreadData->wasUp |= ~m_pControllerThreadData->buttons;
    m_pControllerThreadData->released |= newReleased;
    m_pControllerThreadData->pressed |= newPressed;
}

void EController::UpdateStickData(int stick, int axis, float value)
{
    if (fabsf(m_pControllerThreadData->stick[stick][axis] - m_pControllerThreadData->lastStick[stick][axis]) <
        fabsf(value - m_pControllerThreadData->lastStick[stick][axis]))
    {
        m_pControllerThreadData->stick[stick][axis] = value;
        m_pControllerThreadData->stickDelta[stick][axis] = value - m_pControllerThreadData->lastStick[stick][axis];
    }

    if (m_pControllerThreadData->lastStick[stick][axis] * value <= 0.0f)
    {
        m_pControllerThreadData->bThroughZero[stick][axis] = true;
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
void EController::UpdateCursorData(float x, float y)
{
    m_pControllerThreadData->cursorData.x = x;
    m_pControllerThreadData->cursorData.y = y;
}

void EController::UpdateNunchukTiltData(float tilt) { m_pControllerThreadData->tilt = tilt; }
#endif

void EController::SwapAxes(int stick) { m_bAxesSwapped[stick] = !m_bAxesSwapped[stick]; }

void EController::AddButtons(unsigned int buttons) { m_pControllerThreadData->buttons |= buttons; }

#pragma auto_inline off
float EController::GetStick(int stickIndex, int axisIndexIn, unsigned int filterId)
{
    unsigned int mask = GetFilterMask(filterId);
    if (stickIndex == E_STICK_LEFT)
    {
        if (mask & E_BTN_LSTICK_MASK)
        {
            return 0.0f;
        }
    }
    else if (stickIndex == E_STICK_RIGHT)
    {
        if (mask & E_BTN_RSTICK_MASK)
        {
            return 0.0f;
        }
    }

    int axisIndex = axisIndexIn;
    if (m_bAxesSwapped[stickIndex])
    {
        if (axisIndexIn == E_STICK_AXIS_X)
        {
            axisIndex = E_STICK_AXIS_Y;
        }
        else
        {
            axisIndex = E_STICK_AXIS_X;
        }
    }

    return m_axisDirection[stickIndex][axisIndex] * m_pControllerAppData->stick[stickIndex][axisIndex];
}
#pragma auto_inline reset

bool EController::StickMoved(int index, float minDelta, unsigned int filterId)
{
    float tmp = GetStick(index, E_STICK_AXIS_X, filterId) - GetLastStick(index, E_STICK_AXIS_X, filterId);
    if (fabsf(tmp) >= minDelta)
    {
        return true;
    }

    tmp = GetStick(index, E_STICK_AXIS_Y, filterId) - GetLastStick(index, E_STICK_AXIS_Y, filterId);
    tmp = fabsf(tmp);
    return tmp >= minDelta;
}

float EController::GetLastStick(int stickIndex, int axisIndexIn, unsigned int filterId)
{
    unsigned int mask = GetFilterMask(filterId);
    if (stickIndex == E_STICK_LEFT)
    {
        if (mask & E_BTN_LSTICK_MASK)
        {
            return 0.0f;
        }
    }
    else if (stickIndex == E_STICK_RIGHT)
    {
        if (mask & E_BTN_RSTICK_MASK)
        {
            return 0.0f;
        }
    }

    int axisIndex = axisIndexIn;
    if (m_bAxesSwapped[stickIndex])
    {
        if (axisIndexIn == E_STICK_AXIS_X)
        {
            axisIndex = E_STICK_AXIS_Y;
        }
        else
        {
            axisIndex = E_STICK_AXIS_X;
        }
    }

    return m_axisDirection[stickIndex][axisIndex] * m_pControllerAppData->lastStick[stickIndex][axisIndex];
}

bool EController::GetBtnResult(unsigned int state, bool excl, unsigned int mask)
{
    if ((state & mask) == mask)
    {
        if (!excl)
        {
            return true;
        }
        if (!m_pControllerAppData->bClearExclusive)
        {
            m_pControllerAppData->bClearExclusive = true;
            return true;
        }
    }

    return false;
}

bool EController::GetBtnResultAny(unsigned int state, bool excl, unsigned int mask)
{
    if (state & mask)
    {
        if (!excl)
        {
            return true;
        }
        if (!m_pControllerAppData->bClearExclusive)
        {
            m_pControllerAppData->bClearExclusive = true;
            return true;
        }
    }

    return false;
}

int EBtnToCmdAssoc::CompareControllerCommandToKey(const void* pKey, const void* pElem)
{
    if (*(const unsigned int*)pKey < ((const EBtnToCmdAssoc*)pElem)->nCommandId)
    {
        return -1;
    }

    return *(const unsigned int*)pKey > ((const EBtnToCmdAssoc*)pElem)->nCommandId;
}

inline EBtnToCmdAssoc* EController::FindFirstCommand(unsigned int nCommandId)
{
    unsigned int key = nCommandId;
    if (nCommandId)
    {
        EBtnToCmdAssoc* firstCommand =
            (EBtnToCmdAssoc*)bsearch(&key, m_pButtonToCommand, m_numCommands, sizeof(EBtnToCmdAssoc),
                                     EBtnToCmdAssoc::CompareControllerCommandToKey);
        if (firstCommand)
        {
            while (firstCommand != m_pButtonToCommand && firstCommand[-1].nCommandId == key)
            {
                firstCommand--;
            }
        }

        return firstCommand;
    }

    return NULL;
}

bool EController::GetCmdResult(unsigned int nCommandId, unsigned int state1, unsigned int state2, bool excl)
{
    if (excl && m_pControllerAppData->bClearExclusive)
    {
        return false;
    }

    for (EBtnToCmdAssoc* firstCommand = FindFirstCommand(nCommandId);
         firstCommand && firstCommand->nCommandId == nCommandId; firstCommand++)
    {
        if ((state1 & firstCommand->nBitfield) && (state2 & firstCommand->nBitfield) == firstCommand->nBitfield)
        {
            if (excl)
            {
                m_pControllerAppData->bClearExclusive = true;
            }
            return true;
        }
    }

    return false;
}

unsigned int EController::AddFilter(unsigned int buttonMask, const char*, int priority)
{
    static unsigned int lastfilterId = 1;
    m_pControllerAppData->Clear((m_status & kStatusFlagStable) != 0);

    if (m_filterStackTop < kMaxFilters - 1)
    {
        unsigned int filterId = ++lastfilterId;
        int cur = m_filterStackTop;

        // POTENTIAL RETAIL BUG: reads m_filterStack[-1]
        while (priority < m_filterStack[cur].m_filterPriority && cur >= 0)
        {
            m_filterStack[cur + 1] = m_filterStack[cur];
            cur--;
        }

        m_filterStack[cur + 1].m_filterId = filterId;
        m_filterStack[cur + 1].m_filterMask = buttonMask;
        m_filterStack[cur + 1].m_filterPriority = priority;
        m_filterStackTop++;
        return filterId;
    }

    return 0;
}

void EController::RemoveFilter(unsigned int filterId)
{
    m_pControllerAppData->Clear((m_status & kStatusFlagStable) != 0);

    int index = GetFilterIndex(filterId);
    if (index < 0)
    {
        return;
    }

    for (; index < m_filterStackTop; index++)
    {
        m_filterStack[index] = m_filterStack[index + 1];
    }

    m_filterStack[index].m_filterId = 0;
    m_filterStack[index].m_filterMask = 0;
    m_filterStack[index].m_filterPriority = 0;
    m_filterStackTop--;
}

bool EController::SetFilterMask(unsigned int filterId, unsigned int buttonMask)
{
    int index = GetFilterIndex(filterId);
    if (index < 0)
    {
        return false;
    }

    m_filterStack[index].m_filterMask = buttonMask;
    return true;
}

void EController::AddCmdToFilter(unsigned int filterId, unsigned int nCommandId)
{ AddBtnToFilter(filterId, GetCmdButtonMask(nCommandId)); }

void EController::AddCmdsToFilter(unsigned int filterId, const unsigned int* pCommands, int numCommands)
{
    for (int i = 0; i < numCommands; i++)
    {
        AddBtnToFilter(filterId, GetCmdButtonMask(pCommands[i]));
    }
}

void EController::RemoveCmdFromFilter(unsigned int filterId, unsigned int nCommandId)
{ RemoveBtnFromFilter(filterId, GetCmdButtonMask(nCommandId)); }

void EController::AddBtnToFilter(unsigned int filterId, unsigned int buttons)
{
    int filter = GetFilterIndex(filterId);
    if (filter >= 0)
    {
        m_filterStack[filter].m_filterMask |= buttons;
    }
}

void EController::RemoveBtnFromFilter(unsigned int filterId, unsigned int buttons)
{
    int filter = GetFilterIndex(filterId);
    if (filter >= 0)
    {
        m_filterStack[filter].m_filterMask &= ~buttons;
    }
}

unsigned int EController::GetCmdButtonMask(unsigned int nCommandId)
{
    unsigned int buttonMask = 0;
    EBtnToCmdAssoc* firstCommand = FindFirstCommand(nCommandId);
    while (firstCommand && firstCommand->nCommandId == nCommandId)
    {
        buttonMask |= firstCommand->nBitfield;
        firstCommand++;
    }

    return buttonMask;
}

int EController::GetFilterIndex(unsigned int filterId)
{
    if (filterId)
    {
        for (int top = m_filterStackTop; top >= 0; top--)
        {
            if (m_filterStack[top].m_filterId == filterId)
            {
                return top;
            }
        }
    }

    return -1;
}

unsigned int EController::GetFilterMask(unsigned int filterId)
{
    if (filterId == kIgnoreFilters)
    {
        return 0;
    }

    unsigned int mask = 0;
    int index = GetFilterIndex(filterId);
    for (int start = index + 1; start <= m_filterStackTop; start++)
    {
        mask |= m_filterStack[start].m_filterMask;
    }

    return mask;
}

unsigned int EController::GetBtnDownMask(unsigned int filterId)
{ return m_pControllerAppData->wasDown & ~GetFilterMask(filterId); }

unsigned int EController::GetBtnUpMask(unsigned int filterId)
{ return m_pControllerAppData->wasUp & ~GetFilterMask(filterId); }

unsigned int EController::GetBtnPressedMask(unsigned int filterId)
{ return m_pControllerAppData->pressed & ~GetFilterMask(filterId); }

unsigned int EController::GetBtnReleasedMask(unsigned int filterId)
{ return m_pControllerAppData->released & ~GetFilterMask(filterId); }

unsigned int EController::GetBtnRepeatMask(unsigned int filterId)
{ return m_autoRepeatState & ~GetFilterMask(filterId); }
