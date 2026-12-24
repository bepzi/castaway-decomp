#include "common/base/core/e_vec2.h"
#include "common/engine/utility/e_ctrl.h"

class EButtonBits
{
public:
    bool Get(int button) const
    {
        if (m_bits & (1 << button))
        {
            return true;
        }
        return false;
    }
    void Set(int button, bool value)
    {
        if (value)
        {
            m_bits |= 1 << button;
        }
        else
        {
            m_bits &= ~(1 << button);
        }
    }

private:
    unsigned int m_bits;
};

class EControllerData
{
public:
    static const int kNumSticks = EController::kNumSticks;

public:
    EControllerData() { Clear(true); }
    ~EControllerData() {}
    void Clear(bool bClearWasUp);
    void Reset(bool keepUp);
    void SetPressedFirst(int button, bool value);
    void SetGotEvent(int button, bool value);

    void operator=(const EControllerData& d);

protected:
    unsigned int buttons;
    unsigned int lastButtons;
    unsigned int wasDown;
    unsigned int lastWasDown;
    unsigned int wasUp;
    unsigned int lastWasUp;
    unsigned int pressed;
    unsigned int lastPressed;
    unsigned int released;
    unsigned int lastReleased;
    float stick[kNumSticks][EController::kNumStickAxes];
    float lastStick[kNumSticks][EController::kNumStickAxes];
    float stickDelta[kNumSticks][EController::kNumStickAxes];
    float lastStickDelta[kNumSticks][EController::kNumStickAxes];
    bool bThroughZero[kNumSticks][EController::kNumStickAxes];
#if defined(EA_PLATFORM_REVOLUTION)
    EVec2 cursorData;
    float tilt;
#endif
    bool bClearExclusive;

private:
    friend class EController;

    EButtonBits bPressedFirst;
    EButtonBits bGotEvent;
};

void EControllerData::Clear(bool bClearWasUp)
{
    lastWasDown = 0;
    lastPressed = 0;
    lastReleased = 0;
    bClearExclusive = false;
#if defined(EA_PLATFORM_REVOLUTION)
    cursorData = EVec2(0.0f);
#endif

    int i;
    for (i = 0; i < kNumSticks; i++)
    {
        lastStick[i][0] = lastStick[i][1] = 0.0f;
        stick[i][0] = stick[i][1] = 0.0f;
        lastStickDelta[i][0] = lastStickDelta[i][1] = 0.0f;
        stickDelta[i][0] = stickDelta[i][1] = 0.0f;
        bThroughZero[i][0] = bThroughZero[i][1] = false;
    }

    if (!bClearWasUp)
    {
        wasUp = lastWasUp = 0xFFFFFFFF;
    }
    else
    {
        wasUp = lastWasUp = 0;
    }

    buttons = 0;
    lastButtons = 0;
    wasDown = 0;
    pressed = 0;
    released = 0;

    for (i = 0; i < EController::kNumButtonBits; i++)
    {
        bGotEvent.Set(i, false);
        bPressedFirst.Set(i, false);
    }
}

void EControllerData::Reset(bool keepUp)
{
    lastWasDown = wasDown;
    lastWasUp = wasUp;
    lastPressed = pressed;
    lastReleased = released;
    pressed = 0;
    released = 0;
    wasDown = 0;
    bClearExclusive = false;

    for (int j = 0; j < kNumSticks; j++)
    {
        for (int k = 0; k < EController::kNumStickAxes; k++)
        {
            lastStick[j][k] = stick[j][k];
            lastStickDelta[j][k] = stickDelta[j][k];
            stickDelta[j][k] = 0.0f;
            bThroughZero[j][k] = false;
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    cursorData = EVec2(0.0f);
#endif

    if (!keepUp)
    {
        wasUp = 0xFFFFFFFF;
    }
    else
    {
        wasUp = 0;
    }

    for (int i = 0; i < EController::kNumButtonBits; i++)
    {
        bGotEvent.Set(i, false);
        bPressedFirst.Set(i, false);
    }
}

void EControllerData::SetPressedFirst(int button, bool value) { bPressedFirst.Set(button, value); }

void EControllerData::SetGotEvent(int button, bool value) { bGotEvent.Set(button, value); }

void EControllerData::operator=(const EControllerData& d)
{
    buttons = d.buttons;
    lastButtons = d.lastButtons;
    wasDown = d.wasDown;
    lastWasDown = d.lastWasDown;
    wasUp = d.wasUp;
    lastWasUp = d.lastWasUp;
    pressed = d.pressed;
    released = d.released;
    lastPressed = d.lastPressed;
    lastReleased = d.lastReleased;
#if defined(EA_PLATFORM_REVOLUTION)
    cursorData = d.cursorData;
    tilt = d.tilt;
#endif

    for (int i = 0; i < kNumSticks; i++)
    {
        stick[i][0] = d.stick[i][0];
        stick[i][1] = d.stick[i][1];
        lastStick[i][0] = d.lastStick[i][0];
        lastStick[i][1] = d.lastStick[i][1];
        stickDelta[i][0] = d.stickDelta[i][0];
        stickDelta[i][1] = d.stickDelta[i][1];
        lastStickDelta[i][0] = d.lastStickDelta[i][0];
        lastStickDelta[i][1] = d.lastStickDelta[i][1];
        bThroughZero[i][0] = d.bThroughZero[i][0];
        bThroughZero[i][1] = d.bThroughZero[i][1];
    }

    for (int i1 = 0; i1 < EController::kNumButtonBits; i1++)
    {
        bGotEvent.Set(i1, d.bGotEvent.Get(i1));
        bPressedFirst.Set(i1, d.bPressedFirst.Get(i1));
    }
}
