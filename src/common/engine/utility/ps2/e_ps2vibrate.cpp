#include "common/engine/utility/e_vibrate.h"
#include <libpad.h>
#include <string.h>
#include "common/base/core/e_math.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/ps2/e_ps2ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"

static const float kInfiniteDuration = -3.1415f;
static const float kMaxDuration = 10.0f;
static const float kMotorTwoRange = 220.0f;
static const float kMotorTwoMinimum = 35.0f;
static const float kFramesPerSecond = 60.0f;
static const int kFunctionVibrate = 1;
static const int kSubFunctionLowSpeed = 1;
static const int kSubFunctionHighSpeed = 2;
static const int kRequestAccepted = 1;

unsigned char EVibrate::s_u8SysAlign[VibrateControl::kNumDirectBytes];

EVibrate _vibrate;

static inline void SetDuration(ActState* pActuator, float duration)
{
    if (duration != kInfiniteDuration)
    {
        pActuator->Duration = ECLAMP(duration, 0.0f, kMaxDuration);
    }
    else
    {
        pActuator->Duration = kInfiniteDuration;
    }
}

static inline unsigned char GetMotorTwoLevel(float intensity)
{
    float level = intensity * kMotorTwoRange;
    return intensity > 0.0f ? (unsigned char)(level + kMotorTwoMinimum) : (unsigned char)level;
}

static inline bool HasBothMotors(const VibrateControl* pControl)
{
    return pControl->NumActuators == VibrateControl::kMaxActuators &&
           pControl->Actuators[VibrateControl::kMotorOne].Function == kFunctionVibrate &&
           pControl->Actuators[VibrateControl::kMotorOne].DataLength == 0 &&
           pControl->Actuators[VibrateControl::kMotorOne].SubFunction == kSubFunctionHighSpeed &&
           pControl->Actuators[VibrateControl::kMotorTwo].Function == kFunctionVibrate &&
           pControl->Actuators[VibrateControl::kMotorTwo].DataLength == 1 &&
           pControl->Actuators[VibrateControl::kMotorTwo].SubFunction == kSubFunctionLowSpeed;
}

static inline void SendDirect(VibrateControl* pControl)
{
    EController* pController = _pCtrlMan->GetController(pControl->Port);
    if (pController->IsStable() &&
        scePadSetActDirect(pControl->Port, pControl->Slot, pControl->Direct) == kRequestAccepted)
    {
        memcpy(pControl->LastDirect, pControl->Direct, sizeof(pControl->LastDirect));
    }
}

float VibrateControl::GetMotorOneFrames() const { return Actuators[kMotorOne].Duration * kFramesPerSecond; }

float VibrateControl::GetMotorTwoFrames() const { return Actuators[kMotorTwo].Duration * kFramesPerSecond; }

EVibrate::EVibrate()
{
    m_Initialized = false;
    m_Pause = false;
    memset(s_u8SysAlign, 0xFF, sizeof(s_u8SysAlign));
    s_u8SysAlign[0] = 0;
    s_u8SysAlign[1] = 1;
    m_VControls[0].VibrationOn = false;
    m_VControls[1].VibrationOn = false;
    m_VControls[0].NumActuators = 0;
    m_VControls[1].NumActuators = 0;
}

EVibrate::~EVibrate() {}

void EVibrate::Enable()
{
    if (m_Initialized)
    {
        return;
    }

    m_Initialized = true;
    m_Pause = false;
    for (unsigned char port = 0; port < kNumPorts; port++)
    {
        memset(m_VControls[port].Direct, 0, sizeof(m_VControls[port].Direct));
        memset(m_VControls[port].LastDirect, 0, sizeof(m_VControls[port].LastDirect));
        m_VControls[port].Actuators[VibrateControl::kMotorOne].Actuator = 0;
        m_VControls[port].Actuators[VibrateControl::kMotorOne].Duration = kInfiniteDuration;
        m_VControls[port].Actuators[VibrateControl::kMotorOne].Intensity = 0.0f;
        m_VControls[port].Actuators[VibrateControl::kMotorTwo].Actuator = 1;
        m_VControls[port].Actuators[VibrateControl::kMotorTwo].Duration = kInfiniteDuration;
        m_VControls[port].Actuators[VibrateControl::kMotorTwo].Intensity = 0.0f;
        m_VControls[port].VibrationOn = false;
        m_VControls[port].Port = port;
        m_VControls[port].Slot = 0;
    }
}

void EVibrate::Disable() { m_Initialized = false; }

bool EVibrate::TurnOn(unsigned char Port)
{
    if (IsInvalidPort(Port) || !m_Initialized)
    {
        return false;
    }

    _ps2CtrlMan.TurnOnVibration(&m_VControls[Port]);
    return false;
}

bool EVibrate::ExecuteTurnOn(VibrateControl* pControl)
{
    if (scePadGetState(pControl->Port, pControl->Slot) == scePadStateStable)
    {
        pControl->NumActuators = scePadInfoAct(pControl->Port, pControl->Slot, -1, 0);
        for (int i = 0; i < pControl->NumActuators && i < VibrateControl::kMaxActuators; i++)
        {
            pControl->Actuators[i].Function = scePadInfoAct(pControl->Port, pControl->Slot, i, InfoActFunct);
            pControl->Actuators[i].SubFunction = scePadInfoAct(pControl->Port, pControl->Slot, i, InfoActSub);
            pControl->Actuators[i].DataLength = scePadInfoAct(pControl->Port, pControl->Slot, i, InfoActSize);
        }

        if (HasBothMotors(pControl))
        {
            if (scePadSetActAlign(pControl->Port, pControl->Slot, s_u8SysAlign) != kRequestAccepted)
            {
                return false;
            }

            pControl->VibrationOn = false;
            return true;
        }
    }

    pControl->VibrationOn = false;
    return false;
}

void EVibrate::TurnOff(unsigned char port)
{
    if (IsInvalidPort(port))
    {
        return;
    }

    _ps2CtrlMan.TurnOffVibration(&m_VControls[port]);
}

void EVibrate::ExecuteTurnOff(VibrateControl* pControl) { pControl->VibrationOn = false; }

bool EVibrate::IsControllerReady(unsigned char port)
{
    if (IsInvalidPort(port) || !m_Initialized)
    {
        return false;
    }

    if (IsControllerOn(port))
    {
        return true;
    }

    _ps2CtrlMan.CheckVibrationReady(&m_VControls[port]);
    return false;
}

bool EVibrate::ExecuteCheckReady(VibrateControl* pControl)
{
    if (scePadGetReqState(pControl->Port, pControl->Slot) == scePadReqStateComplete)
    {
        pControl->VibrationOn = true;
    }
    else
    {
        pControl->VibrationOn = false;
    }

    return pControl->VibrationOn;
}

void EVibrate::StopAllVibration()
{
    if (!m_Initialized)
    {
        return;
    }

    StopVibration(0);
    StopVibration(1);
}

void EVibrate::Pause()
{
    if (!m_Initialized || m_Pause)
    {
        return;
    }

    m_Pause = true;
    if (IsControllerReady(0))
    {
        _ps2CtrlMan.PauseVibration(&m_VControls[0]);
    }
    if (IsControllerReady(1))
    {
        _ps2CtrlMan.PauseVibration(&m_VControls[1]);
    }
}

void EVibrate::ExecutePause(VibrateControl* pControl)
{
    memcpy(pControl->LastDirect, pControl->Direct, sizeof(pControl->LastDirect));
    pControl->Direct[VibrateControl::kMotorOne] = 0;
    pControl->Direct[VibrateControl::kMotorTwo] = 0;
    scePadSetActDirect(pControl->Port, pControl->Slot, pControl->Direct);
}

void EVibrate::Resume()
{
    if (!m_Initialized || !m_Pause)
    {
        return;
    }

    m_Pause = false;
    if (IsControllerReady(0))
    {
        _ps2CtrlMan.ResumeVibration(&m_VControls[0]);
    }
    if (IsControllerReady(1))
    {
        _ps2CtrlMan.ResumeVibration(&m_VControls[1]);
    }
}

void EVibrate::ExecuteResume(VibrateControl* pControl)
{
    if (scePadSetActDirect(pControl->Port, pControl->Slot, pControl->LastDirect) == kRequestAccepted)
    {
        memcpy(pControl->Direct, pControl->LastDirect, sizeof(pControl->Direct));
    }
}

void EVibrate::ExecuteVibrateMotorOne(VibrateControl* pControl, float Intensity, float Duration)
{
    Intensity = ECLAMP(Intensity, 0.0f, 1.0f);
    if (pControl->Direct[VibrateControl::kMotorOne] != 0 && Intensity > 0.0f)
    {
        if (Duration != kInfiniteDuration)
        {
            pControl->Actuators[VibrateControl::kMotorOne].Duration = ECLAMP(Duration, 0.0f, kMaxDuration);
        }
        return;
    }

    pControl->Actuators[VibrateControl::kMotorOne].Intensity = Intensity;
    SetDuration(&pControl->Actuators[VibrateControl::kMotorOne], Duration);
    pControl->Direct[VibrateControl::kMotorOne] = Intensity > 0.0f ? 1 : 0;
    SendDirect(pControl);
}

void EVibrate::ExecuteVibrateMotorTwo(VibrateControl* pControl, float Intensity, float Duration)
{
    Intensity = ECLAMP(Intensity, 0.0f, 1.0f);
    if (pControl->Actuators[VibrateControl::kMotorTwo].Intensity == Intensity)
    {
        if (Duration != kInfiniteDuration)
        {
            pControl->Actuators[VibrateControl::kMotorTwo].Duration = ECLAMP(Duration, 0.0f, kMaxDuration);
        }
        return;
    }

    unsigned char level = GetMotorTwoLevel(Intensity);
    // POTENTIAL RETAIL BUG: drops the duration, so the motor never stops by itself
    if (Duration != kInfiniteDuration)
    {
        pControl->Actuators[VibrateControl::kMotorTwo].Intensity = Intensity;
    }

    pControl->Direct[VibrateControl::kMotorTwo] = level;
    pControl->Actuators[VibrateControl::kMotorTwo].Duration = kInfiniteDuration;
    SendDirect(pControl);
}

bool EVibrate::VibrateMotorOne(unsigned char Port, float Intensity, float Duration)
{
    if (!m_Initialized)
    {
        return false;
    }

    if (IsInvalidPort(Port) || !IsControllerOn(Port))
    {
        return false;
    }

    _ps2CtrlMan.VibrateMotorOne(&m_VControls[Port], Intensity, Duration);
    return true;
}

bool EVibrate::VibrateMotorTwo(unsigned char Port, float Intensity, float Duration)
{
    if (!m_Initialized)
    {
        return false;
    }

    if (IsInvalidPort(Port) || !IsControllerOn(Port))
    {
        return false;
    }

    _ps2CtrlMan.VibrateMotorTwo(&m_VControls[Port], Intensity, Duration);
    return true;
}

bool EVibrate::VibrateAll(unsigned char Port, float I1, float I2, float D1, float D2)
{
    if (!m_Initialized || IsInvalidPort(Port) || !IsControllerOn(Port))
    {
        return false;
    }

    _ps2CtrlMan.VibrateAll(&m_VControls[Port], I1, I2, D1, D2);
    return true;
}

void EVibrate::ExecuteVibrateAll(VibrateControl* pControl, float I1, float I2, float D1, float D2)
{
    memset(pControl->Direct, 0, sizeof(pControl->Direct));

    float Intensity = ECLAMP(I1, 0.0f, 1.0f);
    pControl->Direct[VibrateControl::kMotorOne] = Intensity > 0.0f ? 1 : 0;
    pControl->Actuators[VibrateControl::kMotorOne].Intensity = Intensity;
    SetDuration(&pControl->Actuators[VibrateControl::kMotorOne], D1);

    Intensity = ECLAMP(I2, 0.0f, 1.0f);
    pControl->Direct[VibrateControl::kMotorTwo] = GetMotorTwoLevel(Intensity);
    pControl->Actuators[VibrateControl::kMotorTwo].Intensity = Intensity;
    SetDuration(&pControl->Actuators[VibrateControl::kMotorTwo], D2);

    if (memcmp(pControl->LastDirect, pControl->Direct, sizeof(pControl->LastDirect)) != 0)
    {
        SendDirect(pControl);
    }
}

bool EVibrate::StopMotorOne(unsigned char port)
{
    if (!m_Initialized || IsInvalidPort(port) || !IsControllerOn(port))
    {
        return false;
    }

    if (m_VControls[port].Direct[VibrateControl::kMotorOne] == 0)
    {
        m_VControls[port].Actuators[VibrateControl::kMotorOne].Duration = kInfiniteDuration;
        return true;
    }

    _ps2CtrlMan.StopMotorOne(&m_VControls[port]);
    return true;
}

void EVibrate::ExecuteStopMotorOne(VibrateControl* pControl)
{
    pControl->Direct[VibrateControl::kMotorOne] = 0;
    pControl->Actuators[VibrateControl::kMotorOne].Intensity = 0.0f;
    pControl->Actuators[VibrateControl::kMotorOne].Duration = kInfiniteDuration;
    SendDirect(pControl);
}

bool EVibrate::StopMotorTwo(unsigned char port)
{
    if (!m_Initialized || IsInvalidPort(port) || !IsControllerOn(port))
    {
        return false;
    }

    if (m_VControls[port].Direct[VibrateControl::kMotorTwo] == 0)
    {
        m_VControls[port].Actuators[VibrateControl::kMotorTwo].Duration = kInfiniteDuration;
        return true;
    }

    _ps2CtrlMan.StopMotorTwo(&m_VControls[port]);
    return true;
}

void EVibrate::ExecuteStopMotorTwo(VibrateControl* pControl)
{
    pControl->Direct[VibrateControl::kMotorTwo] = 0;
    pControl->Actuators[VibrateControl::kMotorTwo].Intensity = 0.0f;
    pControl->Actuators[VibrateControl::kMotorTwo].Duration = kInfiniteDuration;
    SendDirect(pControl);
}

bool EVibrate::StopVibration(unsigned char port)
{
    if (!m_Initialized || IsInvalidPort(port) || !IsControllerOn(port))
    {
        return false;
    }

    _ps2CtrlMan.StopVibration(&m_VControls[port]);
    return true;
}

void EVibrate::ExecuteStopVibration(VibrateControl* pControl)
{
    unsigned char noVibration[VibrateControl::kNumDirectBytes];
    memset(noVibration, 0, sizeof(noVibration));

    if (memcmp(pControl->Direct, noVibration, sizeof(noVibration)) == 0)
    {
        return;
    }

    pControl->Direct[VibrateControl::kMotorOne] = 0;
    pControl->Direct[VibrateControl::kMotorTwo] = 0;
    pControl->Actuators[VibrateControl::kMotorOne].Intensity = 0.0f;
    pControl->Actuators[VibrateControl::kMotorTwo].Intensity = 0.0f;
    pControl->Actuators[VibrateControl::kMotorOne].Duration = kInfiniteDuration;
    pControl->Actuators[VibrateControl::kMotorTwo].Duration = kInfiniteDuration;
    SendDirect(pControl);
}

bool EVibrate::UpdateVibration()
{
    enum
    {
        kMotorOneDone = 1 << 0,
        kMotorTwoDone = 1 << 1
    };

    if (!m_Initialized)
    {
        return false;
    }
    if (m_Pause)
    {
        return true;
    }

    for (unsigned char port = 0; port < kNumPorts; port++)
    {
        int done = 0;
        if (!IsControllerOn(port))
        {
            continue;
        }

        if (m_VControls[port].Actuators[VibrateControl::kMotorOne].Duration != kInfiniteDuration)
        {
            if (m_VControls[port].Actuators[VibrateControl::kMotorOne].Duration <= 0.0f)
            {
                done = kMotorOneDone;
            }
            m_VControls[port].Actuators[VibrateControl::kMotorOne].Duration -= _dt;
        }

        if (m_VControls[port].Actuators[VibrateControl::kMotorTwo].Duration != kInfiniteDuration)
        {
            if (m_VControls[port].Actuators[VibrateControl::kMotorTwo].Duration <= 0.0f)
            {
                done |= kMotorTwoDone;
            }
            m_VControls[port].Actuators[VibrateControl::kMotorTwo].Duration -= _dt;
        }

        if (done == (kMotorOneDone | kMotorTwoDone))
        {
            StopVibration(port);
        }
        else if (done & kMotorOneDone)
        {
            StopMotorOne(port);
        }
        else if (done & kMotorTwoDone)
        {
            StopMotorTwo(port);
        }
    }

    return true;
}
