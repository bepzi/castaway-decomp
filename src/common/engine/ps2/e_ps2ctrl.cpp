#include "common/engine/ps2/e_ps2ctrl.h"
#include <libpad.h>
#include "common/base/core/e_vec2.h"
#include "common/base/e_standard_heap.h"

enum PadDataOffset
{
    kPadDataButtonsHigh = 2,
    kPadDataButtonsLow = 3,
    kPadDataRightStick = 4,
    kPadDataLeftStick = 6
};

static const int kStickCenterValue = 127;
static const int kStickRangeNegative = 127;
static const int kStickRangePositive = 128;
static const int kStickRestRadius = 48;
static const int kStickRestMaxMove = 8;
static const int kStickRestMaxCount = 8;

static const int kPadModeAnalog = 7;
static const int kPadModeAnalogOffset = 1;
static const int kPadModeLock = 3;

static const float kStickDeadZone = 0.375f;
static const float kStickLiveZoneScale = 1.6f;
static const float kStickButtonMin = -(8.0f / 127.0f);
static const float kStickButtonMax = 8.0f / 128.0f;
static const float kLeftStickButtonScale = 1.5f;
static const float kLeftStickButtonMax = kStickButtonMax * kLeftStickButtonScale;
static const float kDominantDirectionRatio = 2.0f;

EPs2Controller::~EPs2Controller() {}

bool EPs2Controller::Open(const EPs2PadPort& port)
{
    m_pDmaBuffer = MainHeap()->MallocAlignedWrapper(kDmaBufferSize, kDmaBufferAlignment, 0, 0);
    bool bOpened = scePadPortOpen(port.m_port, port.m_slot, m_pDmaBuffer) == 1;
    m_port = port.m_port;
    m_slot = port.m_slot;
    m_bUpdated = false;
    m_bRequestPending = false;
    return bOpened;
}

void EPs2Controller::Update()
{
    if (!m_bUpdated)
    {
        EController::Update();
    }
    m_bUpdated = true;
}

void EPs2Controller::UpdateStatus()
{
    if (m_bRequestPending)
    {
        return;
    }

    m_status = kStatusFlagConnected;

    int state = scePadGetState(m_port, m_slot);
    if (state == scePadStateDiscon)
    {
        m_status &= ~kStatusFlagConnected;
    }
    else if (state == scePadStateStable || state == scePadStateFindCTP1)
    {
        if (scePadInfoMode(m_port, m_slot, InfoModeCurID, -1) != kPadModeAnalog)
        {
            scePadSetMainMode(m_port, m_slot, kPadModeAnalogOffset, kPadModeLock);
        }
        else
        {
            m_status |= kStatusFlagStable;
        }
    }

    if ((m_status & kStatusFlagStable) && scePadInfoMode(m_port, m_slot, InfoModeCurID, 0) == kPadModeAnalog)
    {
        m_status |= kStatusFlagAnalog;
    }
}

void EPs2Controller::Read(unsigned char* pData)
{
    if (scePadRead(m_port, m_slot, pData))
    {
        m_bHasData = true;
    }
    else
    {
        m_bHasData = false;
    }
}

void EPs2Controller::UpdateData(const unsigned char* pData)
{
    if (m_bUpdated)
    {
        ResetControllerData((m_status & kStatusFlagStable) != 0);
        m_bUpdated = false;
    }

    if (m_bHasData)
    {
        unsigned int buttons = ((pData[kPadDataButtonsHigh] << 8) | pData[kPadDataButtonsLow]) ^ E_BTN_BUTTONS_MASK;

        float stick[kNumStickAxes];
        int rawStick[kNumStickAxes];
        rawStick[E_STICK_AXIS_X] = pData[kPadDataLeftStick];
        rawStick[E_STICK_AXIS_Y] = pData[kPadDataLeftStick + 1];
        GetStick(pData + kPadDataLeftStick, m_stickCenter[E_STICK_LEFT], stick);

        // POTENTIAL RETAIL BUG: used without a value
        float stickMin = stickMin * kLeftStickButtonScale;
        float right = stick[E_STICK_AXIS_X] > kLeftStickButtonMax ? stick[E_STICK_AXIS_X] : 0.0f;
        float left = stick[E_STICK_AXIS_X] < stickMin ? -stick[E_STICK_AXIS_X] : 0.0f;
        float up = stick[E_STICK_AXIS_Y] > kLeftStickButtonMax ? stick[E_STICK_AXIS_Y] : 0.0f;
        float down = stick[E_STICK_AXIS_Y] < stickMin ? -stick[E_STICK_AXIS_Y] : 0.0f;

        if (up > kDominantDirectionRatio * right)
        {
            right = 0.0f;
        }
        if (up > kDominantDirectionRatio * left)
        {
            left = 0.0f;
        }
        if (down > kDominantDirectionRatio * right)
        {
            right = 0.0f;
        }
        if (down > kDominantDirectionRatio * left)
        {
            left = 0.0f;
        }

        if (right > kDominantDirectionRatio * up)
        {
            up = 0.0f;
        }
        if (right > kDominantDirectionRatio * down)
        {
            down = 0.0f;
        }
        if (left > kDominantDirectionRatio * up)
        {
            up = 0.0f;
        }
        if (left > kDominantDirectionRatio * down)
        {
            down = 0.0f;
        }

        if (up)
        {
            buttons |= E_BTN_LSTICK_UP;
        }
        if (down)
        {
            buttons |= E_BTN_LSTICK_DOWN;
        }
        if (right)
        {
            buttons |= E_BTN_LSTICK_RIGHT;
        }
        if (left)
        {
            buttons |= E_BTN_LSTICK_LEFT;
        }

        UpdateStickData(E_STICK_LEFT, E_STICK_AXIS_X, stick[E_STICK_AXIS_X]);
        UpdateStickData(E_STICK_LEFT, E_STICK_AXIS_Y, stick[E_STICK_AXIS_Y]);
        UpdateStickCenter(E_STICK_LEFT, pData[kPadDataLeftStick], pData[kPadDataLeftStick + 1]);

        GetStick(pData + kPadDataRightStick, m_stickCenter[E_STICK_RIGHT], stick);
        if (stick[E_STICK_AXIS_X] > kStickButtonMax)
        {
            buttons |= E_BTN_RSTICK_RIGHT;
        }
        else if (stick[E_STICK_AXIS_X] < kStickButtonMin)
        {
            buttons |= E_BTN_RSTICK_LEFT;
        }

        if (stick[E_STICK_AXIS_Y] > kStickButtonMax)
        {
            buttons |= E_BTN_RSTICK_UP;
        }
        else if (stick[E_STICK_AXIS_Y] < kStickButtonMin)
        {
            buttons |= E_BTN_RSTICK_DOWN;
        }

        UpdateStickData(E_STICK_RIGHT, E_STICK_AXIS_X, stick[E_STICK_AXIS_X]);
        UpdateStickData(E_STICK_RIGHT, E_STICK_AXIS_Y, stick[E_STICK_AXIS_Y]);
        UpdateStickCenter(E_STICK_RIGHT, pData[kPadDataRightStick], pData[kPadDataRightStick + 1]);

        if (m_bIsControlFaked)
        {
            buttons = m_fakeButtons;
        }
        UpdateButtonData(buttons);
    }
    else
    {
        ClearAllData();
    }
}

void EPs2Controller::UpdateStickCenter(int stick, int x, int y)
{
    int offsetX = x - kStickCenterValue;
    int offsetY = y - kStickCenterValue;
    int moveX = offsetX - m_lastStick[stick][E_STICK_AXIS_X];
    int moveY = offsetY - m_lastStick[stick][E_STICK_AXIS_Y];

    if (offsetX * offsetX + offsetY * offsetY < kStickRestRadius * kStickRestRadius &&
        moveX * moveX + moveY * moveY <= kStickRestMaxMove * kStickRestMaxMove)
    {
        m_stickRestCount[stick]++;
        if (m_stickRestCount[stick] > kStickRestMaxCount)
        {
            m_stickRestCount[stick] = 0;
            m_stickCenter[stick][E_STICK_AXIS_X] = m_lastStick[stick][E_STICK_AXIS_X] + moveX / 2;
            m_stickCenter[stick][E_STICK_AXIS_Y] = m_lastStick[stick][E_STICK_AXIS_Y] + moveY / 2;
        }
    }
    else
    {
        m_stickRestCount[stick] = 0;
    }

    m_lastStick[stick][E_STICK_AXIS_X] = offsetX;
    m_lastStick[stick][E_STICK_AXIS_Y] = offsetY;
}

void EPs2Controller::GetStick(const unsigned char* pData, const int* pCenter, float* pStick)
{
    int value = pData[E_STICK_AXIS_X] - kStickCenterValue;
    int range = value < 0 ? kStickRangeNegative : kStickRangePositive;
    float x = (float)value / range;

    value = pData[E_STICK_AXIS_Y] - kStickCenterValue;
    range = value < 0 ? kStickRangeNegative : kStickRangePositive;
    float y = (float)value / range;

    EVec2 vStick(x, y);
    float length = vStick.Mag();
    if (length > 1.0f)
    {
        length = 1.0f;
    }

    if (length < kStickDeadZone)
    {
        pStick[E_STICK_AXIS_X] = pStick[E_STICK_AXIS_Y] = 0.0f;
        return;
    }

    length -= kStickDeadZone;
    length *= kStickLiveZoneScale;
    if (length > 1.0f)
    {
        length = 1.0f;
    }

    vStick.Normalize();
    vStick *= length;
    pStick[E_STICK_AXIS_X] = vStick.x;
    pStick[E_STICK_AXIS_Y] = -vStick.y;
}

void EPs2Controller::Close()
{
    scePadPortClose(m_port, m_slot);
    MainHeap()->Free(m_pDmaBuffer);
}
