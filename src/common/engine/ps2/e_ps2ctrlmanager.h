#ifndef COMMON_ENGINE_PS2_E_PS2CTRLMANAGER_H
#define COMMON_ENGINE_PS2_E_PS2CTRLMANAGER_H

#include <stddef.h>
#include "common/base/core/e_automutex.h"
#include "common/base/core/e_chunkpool.h"
#include "common/base/core/e_msgqueue.h"
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_thread.h"
#include "common/engine/manager/e_ctrlmanager.h"

class EEvent;
class EPs2Controller;
struct VibrateControl;

struct EPs2ControllerMessage
{
    enum Type
    {
        kSignalEvent = 1,
        kTurnOnVibration = 2,
        kTurnOffVibration = 3,
        kCheckVibrationReady = 4,
        kPauseVibration = 5,
        kResumeVibration = 6,
        kVibrateMotorOne = 7,
        kVibrateMotorTwo = 8,
        kVibrateAll = 9,
        kStopMotorOne = 10,
        kStopMotorTwo = 11,
        kStopVibration = 12
    };

    static const int kMaxArgs = 4;

    void* operator new(size_t size);
    void operator delete(void* p);

    EPs2ControllerMessage(EEvent* pEvent) : m_type(kSignalEvent), m_pEvent(pEvent) {}
    EPs2ControllerMessage(Type type, VibrateControl* pControl) : m_type(type), m_pControl(pControl) {}

    Type m_type;
    union
    {
        EEvent* m_pEvent;
        VibrateControl* m_pControl;
    };
    float m_args[kMaxArgs];
};

class EPs2ControllerManager : public EControllerManager, public EThread
{
public:
    EPs2ControllerManager();
    virtual ~EPs2ControllerManager();
    virtual void Update();
    virtual bool Init();
    virtual void Shutdown();
    virtual void Flush();
    virtual void UpdateControllerStatus();
    virtual void UpdateControllerData();
    virtual void Main();
    void TurnOnVibration(VibrateControl* pControl);
    void TurnOffVibration(VibrateControl* pControl);
    void CheckVibrationReady(VibrateControl* pControl);
    void PauseVibration(VibrateControl* pControl);
    void ResumeVibration(VibrateControl* pControl);
    void VibrateMotorOne(VibrateControl* pControl, float Intensity, float Duration);
    void VibrateMotorTwo(VibrateControl* pControl, float Intensity, float Duration);
    void VibrateAll(VibrateControl* pControl, float I1, float I2, float D1, float D2);
    void StopMotorOne(VibrateControl* pControl);
    void StopMotorTwo(VibrateControl* pControl);
    void StopVibration(VibrateControl* pControl);

    void* AllocMessage()
    {
        EAutoMutex autoMutex(m_messagePoolMutex);
        return m_messagePool.Alloc();
    }
    void FreeMessage(void* pMessage)
    {
        EAutoMutex autoMutex(m_messagePoolMutex);
        m_messagePool.Free(pMessage);
    }

protected:
    static const int kThreadPriority = 90;
    static const int kThreadStackSize = 16384;
    static const int kReadBufferSize = 32;
    static const int kReadBufferAlignment = 64;
    static const int kMessageQueueSize = 32;
    static const int kMessagePoolChunkSize = 32;

    bool StartUpdateThread();
    void StopUpdateThread();
    void WaitForMessages();
    void ProcessMessage();
    void SendMessage(EPs2ControllerMessage* pMessage);

    unsigned char* m_pReadBuffer;
    EMutex m_dataMutex;
    EMutex m_messagePoolMutex;
    TChunkPool<EPs2ControllerMessage, kMessagePoolChunkSize> m_messagePool;
    EMsgQueue m_messageQueue;
};

extern EPs2ControllerManager _ps2CtrlMan;
extern EPs2Controller** _ps2CtrlPads;

inline void* EPs2ControllerMessage::operator new(size_t) { return _ps2CtrlMan.AllocMessage(); }

inline void EPs2ControllerMessage::operator delete(void* p) { _ps2CtrlMan.FreeMessage(p); }

#endif
