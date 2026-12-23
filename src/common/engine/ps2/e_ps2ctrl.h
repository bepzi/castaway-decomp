#ifndef COMMON_ENGINE_PS2_E_PS2CTRL_H
#define COMMON_ENGINE_PS2_E_PS2CTRL_H

#include "common/engine/utility/e_ctrl.h"

struct EPs2PadPort
{
    EPs2PadPort() : m_port(-1), m_slot(-1), m_unknown8(0) {}

    int m_port;
    int m_slot;
    int m_unknown8;
};

class EPs2Controller : public EController
{
public:
    static const int kDmaBufferSize = 256;
    static const int kDmaBufferAlignment = 64;

public:
    EPs2Controller()
    {
        m_port = m_slot = -1;
        m_stickCenter[0][0] = m_stickCenter[0][1] = m_stickCenter[1][0] = m_stickCenter[1][1] = 0;
        m_lastStick[0][0] = m_lastStick[0][1] = m_lastStick[1][0] = m_lastStick[1][1] = 0;
        m_stickRestCount[0] = m_stickRestCount[1] = 0;
    }
    virtual ~EPs2Controller();
    virtual void Update();
    virtual bool Open(const EPs2PadPort& port);
    virtual void UpdateStatus();
    virtual void Read(unsigned char* pData);
    virtual void UpdateData(const unsigned char* pData);
    virtual void Close();

    friend class EPs2ControllerManager;

protected:
    void GetStick(const unsigned char* pData, const int* pCenter, float* pStick);
    void UpdateStickCenter(int stick, int x, int y);

    void* m_pDmaBuffer;
    int m_port;
    int m_slot;
    int m_stickCenter[kNumSticks][kNumStickAxes];
    int m_lastStick[kNumSticks][kNumStickAxes];
    int m_stickRestCount[kNumSticks];
    bool m_bHasData;
    bool m_bUpdated;
    bool m_bRequestPending;
};

#endif
