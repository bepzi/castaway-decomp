#ifndef COMMON_ENGINE_UTILITY_E_VIBRATE_H
#define COMMON_ENGINE_UTILITY_E_VIBRATE_H

struct ActState
{
    float Duration;
    float Intensity;
    int Actuator;
    int Function;
    int SubFunction;
    int DataLength;
};

struct VibrateControl
{
    ActState Actuators[2];
    bool VibrationOn;
    unsigned char Port;
    unsigned char Slot;
    unsigned char NumActuators;
    unsigned char Direct[6];
    unsigned char LastDirect[6];
};

class EVibrate
{
public:
    static const int kNumPorts = 2;

public:
    EVibrate();
    ~EVibrate();
    void Enable();
    void Disable();
    bool IsOn();
    bool TurnOn(unsigned char Port);
    bool IsControllerReady(unsigned char port);
    void TurnOff(unsigned char port);
    bool IsControllerOn(unsigned char port);
    bool VibrateMotorOne(unsigned char Port, float Intensity, float Duration);
    bool VibrateAll(unsigned char Port, float I1, float I2, float D1, float D2);
    void StopAllVibration();
    bool UpdateVibration();

protected:
    bool m_Initialized;
    bool m_Pause;
    VibrateControl m_VControls[kNumPorts];

    static unsigned char s_u8SysAlign[6];
};

#endif
