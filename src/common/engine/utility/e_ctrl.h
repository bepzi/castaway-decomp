#ifndef COMMON_ENGINE_UTILITY_E_CTRL_H
#define COMMON_ENGINE_UTILITY_E_CTRL_H

struct EBtnToCmdAssoc;
class EControllerData;
class EVec2;

enum EButton
{
    E_BTN_L2 = 1 << 0,
    E_BTN_Z = 1 << 1,
    E_BTN_L = 1 << 2,
    E_BTN_R = 1 << 3,
    E_BTN_Y = 1 << 4,
    E_BTN_A = 1 << 5,
    E_BTN_X = 1 << 6,
    E_BTN_B = 1 << 7,
    E_BTN_SELECT = 1 << 8,
    E_BTN_NUNCHUK_C = 1 << 9,
    E_BTN_NUNCHUK_Z = 1 << 10,
    E_BTN_START = 1 << 11,
    E_BTN_DPAD_UP = 1 << 12,
    E_BTN_DPAD_RIGHT = 1 << 13,
    E_BTN_DPAD_DOWN = 1 << 14,
    E_BTN_DPAD_LEFT = 1 << 15,
    E_BTN_LSTICK_UP = 1 << 16,
    E_BTN_LSTICK_RIGHT = 1 << 17,
    E_BTN_LSTICK_DOWN = 1 << 18,
    E_BTN_LSTICK_LEFT = 1 << 19,
    E_BTN_RSTICK_UP = 1 << 20,
    E_BTN_RSTICK_RIGHT = 1 << 21,
    E_BTN_RSTICK_DOWN = 1 << 22,
    E_BTN_RSTICK_LEFT = 1 << 23,
    E_BTN_UNKNOWN25 = 1 << 25
};

static const unsigned int E_BTN_BUTTONS_MASK = 0xFFFF;
static const unsigned int E_BTN_ALL_MASK = 0xFFFFFFFF;
static const unsigned int E_BTN_LSTICK_MASK =
    E_BTN_LSTICK_UP | E_BTN_LSTICK_RIGHT | E_BTN_LSTICK_DOWN | E_BTN_LSTICK_LEFT;
static const unsigned int E_BTN_RSTICK_MASK =
    E_BTN_RSTICK_UP | E_BTN_RSTICK_RIGHT | E_BTN_RSTICK_DOWN | E_BTN_RSTICK_LEFT;

enum EStick
{
    E_STICK_LEFT = 0,
    E_STICK_RIGHT = 1
};

enum EStickAxis
{
    E_STICK_AXIS_X = 0,
    E_STICK_AXIS_Y = 1
};

struct EBtnToCmdAssoc
{
    static int CompareControllerCommands(const void* pA, const void* pB);
    static int CompareControllerCommandToKey(const void* pKey, const void* pElem);

    unsigned int nCommandId;
    unsigned int nBitfield;
};

struct EButtonFilter
{
    EButtonFilter() : m_filterId(0), m_filterPriority(0), m_filterMask(0) {}

    unsigned int m_filterId;
    unsigned int m_filterPriority;
    unsigned int m_filterMask;
};

struct EVibrateState
{
    float m_IntensityOne;
    float m_IntensityTwo;
    float m_DelayOne;
    float m_DelayTwo;
};

class EController
{
public:
    static const int kNumButtonBits = 32;
    static const int kNumAutoRepeatButtons = kNumButtonBits;
    static const int kNumSticks = 2;
    static const int kNumStickAxes = 2;
    static const int kDefaultFilterPriority = 100;
    static const int kMaxFilters = 32;
    static const unsigned int kIgnoreFilters = 0xFFFFFFFF;

    enum StatusFlag
    {
        kStatusFlagConnected = 1 << 0,
        kStatusFlagStable = 1 << 1,
        kStatusFlagAnalog = 1 << 2,
    };

    static const int kStatusConnectedMask = kStatusFlagConnected | kStatusFlagAnalog;
    static const int kStatusAllMask = kStatusFlagConnected | kStatusFlagStable | kStatusFlagAnalog;

public:
    virtual ~EController();
    virtual int GetStatus() { return m_status; }
    virtual bool IsStable() { return (m_status & kStatusFlagStable) != 0; }
    virtual bool HasVibration() const;
    virtual bool VibrateMotorOne(float Intensity);
    virtual bool VibrateMotorOne(float Intensity, float Delay);
    virtual bool VibrateMotorTwo(float Intensity);
    virtual bool VibrateMotorTwo(float Intensity, float Delay);
    virtual bool VibrateAll(float I1, float I2);
    virtual bool VibrateAll(float I1, float I2, float D1, float D2);
    virtual bool StopMotorOne();
    virtual bool StopMotorOne(float delayOne);
    virtual bool StopMotorTwo();
    virtual bool StopMotorTwo(float delayTwo);
    virtual bool StopVibration();
    virtual bool UpdateVibration();
    virtual bool IsMotorOneActive() const;
    virtual bool IsMotorTwoActive() const;
    virtual void PauseMotors();
    virtual void ResumeMotors();
    virtual void Flush();
    virtual void Update();
    bool GetCmdDown(unsigned int nCommandId, unsigned int filterId)
    { return GetCmdResult(nCommandId, GetBtnDownMask(filterId), GetBtnDownMask(filterId), false); }
    bool GetBtnPressedAny(unsigned int mask, unsigned int index)
    { return GetBtnResultAny(GetBtnPressedMask(index), false, mask); }
    bool GetBtnReleasedAny(unsigned int mask, unsigned int index)
    { return GetBtnResultAny(GetBtnReleasedMask(index), false, mask); }
    bool GetCmdPressed(unsigned int nCommandId, unsigned int filterId)
    { return GetCmdResult(nCommandId, GetBtnPressedMask(filterId), GetBtnDownMask(filterId), false); }
    bool GetCmdReleased(unsigned int nCommandId, unsigned int filterId)
    { return GetCmdResult(nCommandId, GetBtnReleasedMask(filterId), GetBtnUpMask(filterId), false); }
    bool GetCmdUp(unsigned int nCommandId, unsigned int filterId)
    { return GetCmdResult(nCommandId, GetBtnUpMask(filterId), GetBtnUpMask(filterId), false); }
    bool GetCmdRepeat(unsigned int nCommandId, unsigned int filterId)
    { return GetCmdResult(nCommandId, GetBtnRepeatMask(filterId), GetBtnDownMask(filterId), false); }
    bool GetBtnDown(unsigned int mask, unsigned int index) { return GetBtnResult(GetBtnDownMask(index), false, mask); }
    bool GetBtnDownAny(unsigned int mask, unsigned int index)
    { return GetBtnResultAny(GetBtnDownMask(index), false, mask); }
    bool GetBtnPressed(unsigned int mask, unsigned int index)
    { return GetBtnResult(GetBtnPressedMask(index), false, mask); }
    EController();
    void UpdateAutoRepeat();
    void ClearAllData();
    void ClearAppData(bool bClearWasUp);
    void SetCommandMap(EBtnToCmdAssoc* commands, int numCommands);
    void InvertHorizontalAxis(int stick);
    void InvertVerticalAxis(int stick);
    bool IsInUse();
    bool GetControllerCursorPosition(EVec2* pPos);
    bool GetNunchukTilt(float* pTilt);
    void ResetControllerData(bool keepUp);
    void UpdateButtonData(unsigned int buttons);
    void UpdateStickData(int stick, int axis, float value);
    void UpdateCursorData(float x, float y);
    void UpdateNunchukTiltData(float tilt);
    void SwapAxes(int stick);
    void AddButtons(unsigned int buttons);
    float GetStick(int stickIndex, int axisIndexIn, unsigned int filterId);
    bool StickMoved(int index, float minDelta, unsigned int filterId);
    float GetLastStick(int stickIndex, int axisIndexIn, unsigned int filterId);
    bool GetBtnResult(unsigned int state, bool excl, unsigned int mask);
    bool GetBtnResultAny(unsigned int state, bool excl, unsigned int mask);
    bool GetCmdResult(unsigned int nCommandId, unsigned int state1, unsigned int state2, bool excl);
    unsigned int AddFilter(unsigned int buttonMask, const char*, int priority);
    void RemoveFilter(unsigned int filterId);
    bool SetFilterMask(unsigned int filterId, unsigned int buttonMask);
    void AddCmdToFilter(unsigned int filterId, unsigned int nCommandId);
    void AddCmdsToFilter(unsigned int filterId, const unsigned int* pCommands, int numCommands);
    void RemoveCmdFromFilter(unsigned int filterId, unsigned int nCommandId);
    void AddBtnToFilter(unsigned int filterId, unsigned int buttons);
    void RemoveBtnFromFilter(unsigned int filterId, unsigned int buttons);
    unsigned int GetCmdButtonMask(unsigned int nCommandId);
    int GetFilterIndex(unsigned int filterId);
    unsigned int GetFilterMask(unsigned int filterId);
    unsigned int GetBtnDownMask(unsigned int filterId);
    unsigned int GetBtnUpMask(unsigned int filterId);
    unsigned int GetBtnPressedMask(unsigned int filterId);
    unsigned int GetBtnReleasedMask(unsigned int filterId);
    unsigned int GetBtnRepeatMask(unsigned int filterId);
    EBtnToCmdAssoc* FindFirstCommand(unsigned int nCommandId);

    friend class EWiiControllerManager;
    friend class ENgcControllerManager;

    static int _nCtrlPads;

protected:
    int m_id;
    int m_status;
    int m_filterStackTop;
    EButtonFilter m_filterStack[kMaxFilters];
    bool m_bAxesSwapped[kNumSticks];
    int m_axisDirection[kNumSticks][kNumStickAxes];
    EBtnToCmdAssoc* m_pButtonToCommand;
    int m_numCommands;
    bool m_bIsControlFaked;
    unsigned int m_fakeButtons;
    unsigned int m_autoRepeatState;
    unsigned char m_autoRepeat[kNumAutoRepeatButtons];
    unsigned char m_autoRepeatDelay;
    unsigned char m_autoRepeatRate;
    EVibrateState m_MotorStates;
    EVibrateState m_MotorStatesBackup;
    EControllerData* m_pControllerThreadData;
    EControllerData* m_pControllerAppData;
    bool m_bEnableVibration;
};

#endif
