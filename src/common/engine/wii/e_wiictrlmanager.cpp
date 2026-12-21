#include <revolution/kpad.h>
#include <revolution/wpad.h>
#include "common/engine/utility/qtimer.h"
#include "common/engine/wii/e_wiictrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include <revolution/GX/GXTypes.h>
#include "common/base/e_standard_heap.h"
#include "common/engine/ngc/e_ngcengine.h"

class EWiiController : public EController
{
public:
    EWiiController()
    {
        m_bIsButtonCHold = false;
        m_bIsButtonZHold = false;
        m_bIsButtonBHold = false;
        m_bMotorOneActive = false;
        m_bMotorTwoActive = false;
        m_WiiPadInfo.battery = PAD_BATTERY_LEVEL_MAX;
    }
    virtual bool HasVibration() const;
    virtual bool VibrateMotorOne(float Intensity);
    virtual bool VibrateMotorTwo(float Intensity);
    virtual bool StopMotorOne();
    virtual bool StopMotorTwo();
    virtual bool IsMotorOneActive() const;
    virtual bool IsMotorTwoActive() const;
    float GetNunchukTiltPosition(const KPADStatus& status);
    void GetControllerCursorPosition(const KPADStatus& status, float* x, float* y);
    float GetStick(const KPADStatus& status, int stick, int axis);
    unsigned int GetButtons(const KPADStatus& status);
    void UpdateWPADInfo();
    void UpdateMotors();

private:
    friend class EWiiControllerManager;

    bool m_bIsButtonCHold;
    bool m_bIsButtonZHold;
    bool m_bIsButtonBHold;
    _WiiPadInfo m_WiiPadInfo;

public:
    int m_channel;
    bool m_bMotorOneActive;
    bool m_bMotorTwoActive;
};


EWiiControllerManager _wiiCtrlman;

static WPADInfo _wpadInfo[4];
static int _wpadInfoUpdate[4];
static int _wpadInfoPollTime = 400;
EWiiController** _wiiCtrlPads;
EControllerManager* _pCtrlMan;
static bool _wpadInfoCallbackPending;
static bool _wpadInfoFlag[4];

static void* WPADalloc32(unsigned long size) { return ResourceHeap()->MallocAlignedWrapper(size, 32, 0, 0); }

static u8 WPADfree32(void* addr)
{
    ResourceHeap()->Free(addr);
    return 1;
}

static void WPADGetInfoCallback(long chan, long result)
{
    if (result == 0)
    {
        _wpadInfoFlag[chan] = true;
    }
    _wpadInfoCallbackPending = false;
}

EWiiControllerManager::~EWiiControllerManager() {}

_WiiPadInfo* EWiiControllerManager::GetWPADInfo(unsigned int chan)
{
    EWiiController* pCtrl = (EWiiController*)_pCtrlMan->GetController(chan);
    return &pCtrl->m_WiiPadInfo;
}

bool EWiiControllerManager::Init()
{
    WPADRegisterAllocator(WPADalloc32, WPADfree32);
    KPADInit();
    _wiiCtrlPads = (EWiiController**)_ctrlPads;
    for (int i = 0; i < m_numControllers; i++)
    {
        _wiiCtrlPads[i] = new EWiiController;
        _wiiCtrlPads[i]->m_channel = i;
        _ctrlLastActivetime[i].Reset();
        KPADSetPosParam(i, 0.2f, 0.1f);
        KPADSetAccParam(i, 0.1f, 1.0f);
    }
    ENgcControllerManager::Init();
    return true;
}

void EWiiControllerManager::Shutdown() {}

inline void EWiiControllerManager::UpdatePad(int i)
{
    KPADStatus status = m_kpads[i][0];
    EWiiController* pPad = _wiiCtrlPads[i];
    pPad->UpdateWPADInfo();
    pPad->UpdateVibration();
    if (status.wpad_err == 0)
    {
        pPad->m_status |= EController::kStatusAllMask;
        pPad->ResetControllerData(true);
        pPad->UpdateButtonData(pPad->m_bIsControlFaked ? pPad->m_fakeButtons : pPad->GetButtons(status));
        pPad->UpdateStickData(0, 0, pPad->GetStick(status, 0, 0));
        pPad->UpdateStickData(0, 1, pPad->GetStick(status, 0, 1));
        pPad->UpdateStickData(1, 0, 0.0f);
        pPad->UpdateStickData(1, 1, 0.0f);
        float x;
        float y;
        pPad->GetControllerCursorPosition(status, &x, &y);
        pPad->UpdateCursorData(x, y);
        pPad->UpdateNunchukTiltData(pPad->GetNunchukTiltPosition(status));
    }
    else if (status.wpad_err == -3 || status.wpad_err == -2)
    {
        pPad->m_status &= ~EController::kStatusFlagStable;
    }
    else if (status.wpad_err == -1)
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
}

void EWiiControllerManager::Update()
{
    for (int i = 0; i < m_numControllers; i++)
    {
        m_kpads[i][0].trig &= ~KPAD_BUTTON_HOME;
        m_numReads = KPADRead(i, m_kpads[i], 16);
        if (m_numReads > 0)
        {
            UpdatePad(i);
            if (i > 0)
            {
                WPADDisconnect(i);
            }
        }
    }
    ENgcControllerManager::Update();
}

float EWiiController::GetNunchukTiltPosition(const KPADStatus& status)
{
    if (status.dev_type == 1)
    {
        return status.ex_status.fs.acc.z;
    }
    return 0.0f;
}

void EWiiController::GetControllerCursorPosition(const KPADStatus& status, float* x, float* y)
{
    if (status.dpd_valid_fg > 0)
    {
        *x = status.pos.x;
        *y = status.pos.y;
    }
    else
    {
        *x = -1000.0f;
        *y = -1000.0f;
    }
}

float EWiiController::GetStick(const KPADStatus& status, int stick, int axis)
{
    float value = 0.0f;
    if (status.dev_type == 1 && (unsigned)stick <= 1)
    {
        if (axis == 0)
        {
            value = status.ex_status.fs.stick.x;
        }
        else if (axis == 1)
        {
            value = status.ex_status.fs.stick.y;
        }
    }
    return value;
}

unsigned int EWiiController::GetButtons(const KPADStatus& status)
{
    unsigned int buttons = 0;
    m_bIsButtonCHold = (status.hold & KPAD_BUTTON_C) != 0;
    m_bIsButtonZHold = (status.hold & KPAD_BUTTON_Z) != 0;
    m_bIsButtonBHold = (status.hold & KPAD_BUTTON_B) != 0;
    if (m_bIsButtonCHold)
    {
        buttons |= E_BTN_NUNCHUK_C;
    }
    if (m_bIsButtonBHold)
    {
        buttons |= E_BTN_Y;
    }
    if (m_bIsButtonZHold)
    {
        buttons |= E_BTN_NUNCHUK_Z;
    }
    if (status.trig & KPAD_BUTTON_MINUS)
    {
        buttons |= E_BTN_B;
    }
    if (status.trig & KPAD_BUTTON_PLUS)
    {
        buttons |= E_BTN_START;
    }
    if (status.trig & KPAD_BUTTON_1)
    {
        buttons |= E_BTN_Z;
    }
    if (status.trig & KPAD_BUTTON_A)
    {
        buttons |= E_BTN_X;
    }
    if (status.trig & KPAD_BUTTON_2)
    {
        buttons |= E_BTN_SELECT;
    }
    if (status.hold & KPAD_BUTTON_LEFT)
    {
        buttons |= E_BTN_DPAD_LEFT;
    }
    if (status.hold & KPAD_BUTTON_RIGHT)
    {
        buttons |= E_BTN_DPAD_RIGHT;
    }
    if (status.hold & KPAD_BUTTON_DOWN)
    {
        buttons |= E_BTN_DPAD_DOWN;
    }
    if (status.hold & KPAD_BUTTON_UP)
    {
        buttons |= E_BTN_DPAD_UP;
    }
    float left_stick_x = 0.0f;
    if (status.dev_type == 1)
    {
        left_stick_x = status.ex_status.fs.stick.x;
    }
    float left_stick_y = 0.0f;
    if (status.dev_type == 1)
    {
        left_stick_y = status.ex_status.fs.stick.y;
    }
    float fr = left_stick_x > 0.25f ? left_stick_x : 0.0f;
    float fl = left_stick_x < -0.25f ? -left_stick_x : 0.0f;
    float fu = left_stick_y > 0.25f ? left_stick_y : 0.0f;
    float fd = left_stick_y < -0.25f ? -left_stick_y : 0.0f;
    if (fu > 2.0f * fr)
    {
        fr = 0.0f;
    }
    if (fu > 2.0f * fl)
    {
        fl = 0.0f;
    }
    if (fd > 2.0f * fr)
    {
        fr = 0.0f;
    }
    if (fd > 2.0f * fl)
    {
        fl = 0.0f;
    }
    if (fr > 2.0f * fu)
    {
        fu = 0.0f;
    }
    if (fr > 2.0f * fd)
    {
        fd = 0.0f;
    }
    if (fl > 2.0f * fu)
    {
        fu = 0.0f;
    }
    if (fl > 2.0f * fd)
    {
        fd = 0.0f;
    }
    if (fu)
    {
        buttons |= E_BTN_LSTICK_UP;
    }
    if (fd)
    {
        buttons |= E_BTN_LSTICK_DOWN;
    }
    if (fr)
    {
        buttons |= E_BTN_LSTICK_RIGHT;
    }
    if (fl)
    {
        buttons |= E_BTN_LSTICK_LEFT;
    }
    return buttons;
}

void EWiiController::UpdateWPADInfo()
{
    if ((GetStatus() & kStatusConnectedMask) == kStatusConnectedMask)
    {
        int chan = m_channel;
        if (_wpadInfoUpdate[chan] > _wpadInfoPollTime)
        {
            long result = -2;
            if (!_wpadInfoCallbackPending)
            {
                if (_wpadInfoFlag[chan])
                {
                    m_WiiPadInfo.dpd = _wpadInfo[chan].dpd != 0;
                    m_WiiPadInfo.speaker = _wpadInfo[chan].speaker != 0;
                    m_WiiPadInfo.attach = _wpadInfo[chan].attach != 0;
                    m_WiiPadInfo.lowBat = _wpadInfo[chan].lowBat != 0;
                    m_WiiPadInfo.nearempty = _wpadInfo[chan].nearempty != 0;
                    m_WiiPadInfo.battery = (_PADWiiBatteryStatus)_wpadInfo[chan].battery;
                    m_WiiPadInfo.led = _wpadInfo[chan].led;
                    m_WiiPadInfo.reserved = 0;
                    _wpadInfoFlag[chan] = false;
                }
                else
                {
                    result = WPADGetInfoAsync(chan, &_wpadInfo[chan], WPADGetInfoCallback);
                    if (result == 0)
                    {
                        _wpadInfoCallbackPending = true;
                    }
                }
            }
            if (result == 0)
            {
                _wpadInfoUpdate[m_channel] = 0;
            }
        }
        else
        {
            _wpadInfoUpdate[chan]++;
        }
    }
}

bool EWiiControllerManager::WasHomeButtonPressed(bool bClear, unsigned int chan)
{
    int first;
    if (chan < 4)
    {
        first = chan;
    }
    else
    {
        first = 0;
        chan = 3;
    }
    bool bFound = false;
    KPADStatus* pKpad = m_kpads[first];
    for (int i = first; i <= (int)chan; i++, pKpad += 16)
    {
        if (pKpad->trig & KPAD_BUTTON_HOME)
        {
            if (bClear)
            {
                // RETAIL BUG: |= for &=, which sets every other button's trigger bit.
                pKpad->trig |= ~KPAD_BUTTON_HOME;
            }
            bFound = true;
        }
    }
    return bFound;
}

void EWiiControllerManager::ToggleDPD(bool on)
{
    m_dpd1Enabled = on;
    for (int i = 0; i < m_numControllers; i++)
    {
        if (on)
        {
            KPADEnableDPD(i);
        }
        else
        {
            KPADDisableDPD(i);
        }
    }
}

inline bool EWiiController::HasVibration() const { return true; }

inline void EWiiController::UpdateMotors()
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
    if (!IsMotorOneActive() && !IsMotorTwoActive())
    {
        if (!s_bShuttingDown && !bWasInError &&
            (m_MotorStates.m_IntensityOne > 0.0f || m_MotorStates.m_IntensityTwo > 0.0f))
        {
            WPADControlMotor(m_channel, WPAD_MOTOR_RUMBLE);
        }
        else
        {
            WPADControlMotor(m_channel, WPAD_MOTOR_STOP);
        }
    }
}

inline bool EWiiController::VibrateMotorOne(float Intensity)
{
    if (EController::VibrateMotorOne(Intensity))
    {
        UpdateMotors();
        m_bMotorOneActive = true;
        return true;
    }
    return false;
}

inline bool EWiiController::VibrateMotorTwo(float Intensity)
{
    if (EController::VibrateMotorTwo(Intensity))
    {
        UpdateMotors();
        m_bMotorTwoActive = true;
        return true;
    }
    return false;
}

inline bool EWiiController::StopMotorOne()
{
    if (EController::StopMotorOne())
    {
        m_bMotorOneActive = false;
        UpdateMotors();
        return true;
    }
    return false;
}

inline bool EWiiController::StopMotorTwo()
{
    if (EController::StopMotorTwo())
    {
        m_bMotorTwoActive = false;
        UpdateMotors();
        return true;
    }
    return false;
}

inline bool EWiiController::IsMotorOneActive() const { return m_bMotorOneActive; }

inline bool EWiiController::IsMotorTwoActive() const { return m_bMotorTwoActive; }
