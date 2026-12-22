#include "common/engine/utility/qtimer.h"
#include <revolution/PAD.h>
#include "common/engine/ngc/e_ngcctrlmanager.h"
#include "common/engine/ngc/e_ngcclock.h"
#include "common/base/ngc/dvd_fileinfo.h"

static const int kPadChannel = 3;
static const int kTriggerThreshold = 10;
static const float kStickRange = 40.0f;
static const float kSubstickRange = 28.0f;
static const float kStickDeadZoneMin = -(12.0f / 127.0f);
static const float kStickDeadZoneMax = 0.09375f;

class ENgcController : public EController
{
public:
    virtual bool HasVibration() const;
    virtual bool VibrateMotorOne(float intensity);
    virtual bool VibrateMotorTwo(float intensity);
    virtual bool StopMotorOne();
    virtual bool StopMotorTwo();
    virtual bool IsMotorOneActive() const;
    virtual bool IsMotorTwoActive() const;
    float GetStick(const PADStatus& status, int stick, int axis);
    unsigned int GetButtons(const PADStatus& s);
    void UpdateMotors();

    int m_channel;
};

ENgcControllerManager _ngcctrlman;
EClockMan* _pClockMan = &_ngcClockMan;
ENgcController** _ngcCtrlPads;

ENgcControllerManager::~ENgcControllerManager() {}

bool ENgcControllerManager::Init()
{
    PADInit();
    PADRecalibrate(PAD_CHAN0_BIT);
    PADRecalibrate(PAD_CHAN1_BIT);
    PADRecalibrate(PAD_CHAN2_BIT);
    PADRecalibrate(PAD_CHAN3_BIT);

    _ngcCtrlPads = (ENgcController**)_ctrlPads;
    _ngcCtrlPads[kPadChannel] = new ENgcController;
    _ngcCtrlPads[kPadChannel]->m_channel = kPadChannel;
    _ctrlLastActivetime[kPadChannel].Reset();
    return true;
}

void ENgcControllerManager::Shutdown() {}

void ENgcControllerManager::Update()
{
    unsigned int resetMask = 0;
    PADRead(m_Pads);
    PADClampCircle(m_Pads);

    if (m_Pads[kPadChannel].err == PAD_ERR_NO_CONTROLLER)
    {
        resetMask |= PAD_CHAN3_BIT;
    }
    if (resetMask)
    {
        PADReset(resetMask);
    }

    PADStatus status = m_Pads[kPadChannel];
    ENgcController* pPad = _ngcCtrlPads[kPadChannel];
    pPad->UpdateVibration();

    if (status.err == PAD_ERR_NONE)
    {
        pPad->m_status |= EController::kStatusAllMask;
        pPad->ResetControllerData(true);
        pPad->UpdateButtonData(pPad->m_bIsControlFaked ? pPad->m_fakeButtons : pPad->GetButtons(status));
        pPad->UpdateStickData(E_STICK_LEFT, E_STICK_AXIS_X, pPad->GetStick(status, E_STICK_LEFT, E_STICK_AXIS_X));
        pPad->UpdateStickData(E_STICK_LEFT, E_STICK_AXIS_Y, pPad->GetStick(status, E_STICK_LEFT, E_STICK_AXIS_Y));
        pPad->UpdateStickData(E_STICK_RIGHT, E_STICK_AXIS_X, pPad->GetStick(status, E_STICK_RIGHT, E_STICK_AXIS_X));
        pPad->UpdateStickData(E_STICK_RIGHT, E_STICK_AXIS_Y, pPad->GetStick(status, E_STICK_RIGHT, E_STICK_AXIS_Y));
    }
    else if (status.err == -3 || status.err == -2)
    {
        pPad->m_status &= ~EController::kStatusFlagStable;
    }
    else if (status.err == PAD_ERR_NO_CONTROLLER)
    {
        pPad->m_status &= ~EController::kStatusAllMask;
        pPad->ClearAllData();
    }
    else
    {
        // RETAIL BUG: = for &=, which sets every other bit of the status.
        pPad->m_status = ~EController::kStatusAllMask;
        pPad->ClearAllData();
    }

    EControllerManager::Update();
}

static inline float ClampStick(float value, float lo, float hi)
{
    if (value < lo)
    {
        return lo;
    }
    if (value > hi)
    {
        return hi;
    }
    return value;
}

float ENgcController::GetStick(const PADStatus& status, int stick, int axis)
{
    float value = 0.0f;
    if (stick == E_STICK_LEFT)
    {
        if (axis == E_STICK_AXIS_X)
        {
            value = status.stickX;
        }
        else if (axis == E_STICK_AXIS_Y)
        {
            value = status.stickY;
        }
        value = ClampStick(value / kStickRange, -1.0f, 1.0f);
    }
    else if (stick == E_STICK_RIGHT)
    {
        if (axis == E_STICK_AXIS_X)
        {
            value = status.substickX;
        }
        else if (axis == E_STICK_AXIS_Y)
        {
            value = status.substickY;
        }
        value = ClampStick(value / kSubstickRange, -1.0f, 1.0f);
    }

    return value;
}

unsigned int ENgcController::GetButtons(const PADStatus& s)
{
    unsigned int buttons = 0;
    float fr, fl;

    if (s.button & PAD_BUTTON_A)
        buttons |= E_BTN_X;
    if (s.button & PAD_BUTTON_B)
        buttons |= E_BTN_B;
    if (s.button & PAD_BUTTON_Y)
        buttons |= E_BTN_Y;
    if (s.button & PAD_BUTTON_X)
        buttons |= E_BTN_A;
    if (s.button & PAD_BUTTON_START)
        buttons |= E_BTN_START;
    if ((s.button & PAD_TRIGGER_L) || s.triggerLeft > kTriggerThreshold)
        buttons |= E_BTN_L;
    if ((s.button & PAD_TRIGGER_R) || s.triggerRight > kTriggerThreshold)
        buttons |= E_BTN_R;
    if (s.button & PAD_TRIGGER_Z)
        buttons |= E_BTN_Z;
    if (s.button & PAD_BUTTON_LEFT)
        buttons |= E_BTN_DPAD_LEFT;
    if (s.button & PAD_BUTTON_RIGHT)
        buttons |= E_BTN_DPAD_RIGHT;
    if (s.button & PAD_BUTTON_DOWN)
        buttons |= E_BTN_DPAD_DOWN;
    if (s.button & PAD_BUTTON_UP)
        buttons |= E_BTN_DPAD_UP;

    float left_stick_x = s.stickX / kStickRange;
    left_stick_x = left_stick_x < -1.0f ? -1.0f : (left_stick_x > 1.0f ? 1.0f : left_stick_x);
    float left_stick_y = s.stickY / kStickRange;
    left_stick_y = left_stick_y < -1.0f ? -1.0f : (left_stick_y > 1.0f ? 1.0f : left_stick_y);

    fr = left_stick_x > kStickDeadZoneMax ? left_stick_x : 0.0f;
    fl = left_stick_x < kStickDeadZoneMin ? -left_stick_x : 0.0f;
    float fu = left_stick_y > kStickDeadZoneMax ? left_stick_y : 0.0f;
    float fd = left_stick_y < kStickDeadZoneMin ? -left_stick_y : 0.0f;

    if (fu > 2.0f * fr)
        fr = 0.0f;
    if (fu > 2.0f * fl)
        fl = 0.0f;
    if (fd > 2.0f * fr)
        fr = 0.0f;
    if (fd > 2.0f * fl)
        fl = 0.0f;
    if (fr > 2.0f * fu)
        fu = 0.0f;
    if (fr > 2.0f * fd)
        fd = 0.0f;
    if (fl > 2.0f * fu)
        fu = 0.0f;
    if (fl > 2.0f * fd)
        fd = 0.0f;

    if (fu)
        buttons |= E_BTN_LSTICK_UP;
    if (fd)
        buttons |= E_BTN_LSTICK_DOWN;
    if (fr)
        buttons |= E_BTN_LSTICK_RIGHT;
    if (fl)
        buttons |= E_BTN_LSTICK_LEFT;

    fu = s.substickX / kSubstickRange;
    fu = fu < -1.0f ? -1.0f : (fu > 1.0f ? 1.0f : fu);
    if (fu > 0.0f)
        buttons |= E_BTN_RSTICK_RIGHT;
    fu = s.substickX / kSubstickRange;
    fu = fu < -1.0f ? -1.0f : (fu > 1.0f ? 1.0f : fu);
    if (fu < 0.0f)
        buttons |= E_BTN_RSTICK_LEFT;

    fu = s.substickY / kSubstickRange;
    fu = fu < -1.0f ? -1.0f : (fu > 1.0f ? 1.0f : fu);
    if (fu > 0.0f)
        buttons |= E_BTN_RSTICK_UP;
    fu = s.substickY / kSubstickRange;
    fu = fu < -1.0f ? -1.0f : (fu > 1.0f ? 1.0f : fu);
    if (fu < 0.0f)
        buttons |= E_BTN_RSTICK_DOWN;

    return buttons;
}

inline bool ENgcController::HasVibration() const { return true; }

inline void ENgcController::UpdateMotors()
{
    static bool bWasInError;
    switch (DVDGetDriveStatus())
    {
        case DVD_STATE_END:
        case DVD_STATE_WAITING:
        case DVD_STATE_PAUSING:
            break;
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            bWasInError = true;
            break;
        default:
            bWasInError = false;
            break;
    }

    if (!s_bShuttingDown && !bWasInError && m_MotorStates.m_IntensityOne > 0.0f && m_MotorStates.m_IntensityTwo > 0.0f)
    {
        PADControlMotor(m_channel, PAD_MOTOR_RUMBLE);
    }
    else
    {
        PADControlMotor(m_channel, PAD_MOTOR_STOP);
    }
}

inline bool ENgcController::VibrateMotorOne(float intensity)
{
    if (EController::VibrateMotorOne(intensity))
    {
        UpdateMotors();
        return true;
    }
    return false;
}

inline bool ENgcController::VibrateMotorTwo(float intensity)
{
    if (EController::VibrateMotorTwo(intensity))
    {
        UpdateMotors();
        return true;
    }
    return false;
}

inline bool ENgcController::StopMotorOne()
{
    if (EController::StopMotorOne())
    {
        UpdateMotors();
        return true;
    }
    return false;
}

inline bool ENgcController::StopMotorTwo()
{
    if (EController::StopMotorTwo())
    {
        UpdateMotors();
        return true;
    }
    return false;
}

inline bool ENgcController::IsMotorOneActive() const { return EController::IsMotorOneActive(); }

inline bool ENgcController::IsMotorTwoActive() const { return EController::IsMotorTwoActive(); }
