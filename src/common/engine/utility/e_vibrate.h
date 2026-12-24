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
    enum Motor
    {
        kMotorOne = 0,
        kMotorTwo = 1
    };

    static const int kMaxActuators = 2;
    static const int kNumDirectBytes = 6;

    float GetMotorOneFrames() const;
    float GetMotorTwoFrames() const;

    ActState Actuators[kMaxActuators];
    bool VibrationOn;
    unsigned char Port;
    unsigned char Slot;
    unsigned char NumActuators;
    unsigned char Direct[kNumDirectBytes];
    unsigned char LastDirect[kNumDirectBytes];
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
#if defined(EA_PLATFORM_PS2)
    bool IsControllerOn(unsigned char port)
    {
        if (IsInvalidPort(port))
        {
            return false;
        }
        return m_VControls[port].VibrationOn;
    }
    bool IsInvalidPort(unsigned char port) { return port >= kNumPorts; }
#else
    bool IsControllerOn(unsigned char port);
#endif
    bool VibrateMotorOne(unsigned char Port, float Intensity, float Duration);
    bool VibrateAll(unsigned char Port, float I1, float I2, float D1, float D2);
    void StopAllVibration();
    bool UpdateVibration();
#if defined(EA_PLATFORM_PS2)
    bool VibrateMotorTwo(unsigned char Port, float Intensity, float Duration);
    bool StopMotorOne(unsigned char port);
    bool StopMotorTwo(unsigned char port);
    bool StopVibration(unsigned char port);
    void Pause();
    void Resume();

    static bool ExecuteTurnOn(VibrateControl* pControl);
    static void ExecuteTurnOff(VibrateControl* pControl);
    static bool ExecuteCheckReady(VibrateControl* pControl);
    static void ExecutePause(VibrateControl* pControl);
    static void ExecuteResume(VibrateControl* pControl);
    static void ExecuteVibrateMotorOne(VibrateControl* pControl, float Intensity, float Duration);
    static void ExecuteVibrateMotorTwo(VibrateControl* pControl, float Intensity, float Duration);
    static void ExecuteVibrateAll(VibrateControl* pControl, float I1, float I2, float D1, float D2);
    static void ExecuteStopMotorOne(VibrateControl* pControl);
    static void ExecuteStopMotorTwo(VibrateControl* pControl);
    static void ExecuteStopVibration(VibrateControl* pControl);
#endif

protected:
    bool m_Initialized;
    bool m_Pause;
    VibrateControl m_VControls[kNumPorts];

    static unsigned char s_u8SysAlign[VibrateControl::kNumDirectBytes];
};

extern EVibrate _vibrate;

#endif
