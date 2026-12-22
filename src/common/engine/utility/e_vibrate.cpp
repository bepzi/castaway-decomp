#include "common/engine/utility/e_vibrate.h"
#include <string.h>
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/wii/e_wiictrlmanager.h"

unsigned char EVibrate::s_u8SysAlign[6];

EVibrate::EVibrate()
{
    m_Initialized = false;
    m_Pause = false;
    memset(m_VControls, 0, sizeof(m_VControls));
    memset(s_u8SysAlign, 0, sizeof(s_u8SysAlign));
}

EVibrate::~EVibrate() {}

void EVibrate::Enable()
{
    if (!IsOn())
    {
        m_Initialized = true;
        m_Pause = false;
        m_VControls[0].VibrationOn = false;
        m_VControls[1].VibrationOn = false;
    }
}

void EVibrate::Disable() { m_Initialized = false; }

bool EVibrate::IsOn() { return m_Initialized; }

bool EVibrate::TurnOn(unsigned char Port)
{
    EController* pController = _pCtrlMan->GetController(Port);
    if (pController)
    {
        m_VControls[Port].VibrationOn = pController->HasVibration();
    }
    else
    {
        m_VControls[Port].VibrationOn = false;
    }
    return m_VControls[Port].VibrationOn;
}

bool EVibrate::IsControllerReady(unsigned char port) { return IsControllerOn(port); }

void EVibrate::TurnOff(unsigned char port) { m_VControls[port].VibrationOn = false; }

bool EVibrate::IsControllerOn(unsigned char port)
{
    int check = port - kNumPorts;
    if (((unsigned)check >> 31) == 0)
    {
        return false;
    }
    return m_VControls[port].VibrationOn;
}

bool EVibrate::VibrateMotorOne(unsigned char Port, float Intensity, float Duration)
{
    EController* pController = _pCtrlMan->GetController(Port);
    if (pController)
    {
        return pController->VibrateMotorOne(Intensity, Duration);
    }
    return false;
}

bool EVibrate::VibrateAll(unsigned char Port, float I1, float I2, float D1, float D2)
{
    EController* pController = _pCtrlMan->GetController(Port);
    if (pController)
    {
        return pController->VibrateAll(I1, I2, D1, D2);
    }
    return false;
}

void EVibrate::StopAllVibration()
{
    for (int i = 0; i < EControllerManager::kMaxControllers; i++)
    {
        if (!IsControllerOn(i))
        {
            continue;
        }

        EController* pController = _pCtrlMan->GetController(i);
        if (pController)
        {
            pController->StopVibration();
        }
    }
}

bool EVibrate::UpdateVibration() { return true; }
