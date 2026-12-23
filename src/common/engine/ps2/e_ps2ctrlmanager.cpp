#include "common/engine/ps2/e_ps2ctrlmanager.h"
#include <libcdvd.h>
#include <libpad.h>
#include "common/base/core/e_debug.h"
#include "common/base/core/e_event.h"
#include "common/base/core/e_sleep.h"
#include "common/engine/ps2/e_ps2ctrl.h"
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2keyboard.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/engine/core/e_engine.h"

EPs2Controller** _ps2CtrlPads = NULL;
EControllerManager* _pCtrlMan = NULL;
EPs2ControllerManager _ps2CtrlMan;

inline EPs2ControllerManager::EPs2ControllerManager()
{
    _pCtrlMan = this;
    m_pReadBuffer = NULL;
}

EPs2ControllerManager::~EPs2ControllerManager()
{
    MainHeap()->Free(m_pReadBuffer);
    _pCtrlMan = NULL;
}

void EPs2ControllerManager::Update()
{
    m_dataMutex.Lock();
    EControllerManager::Update();
    m_dataMutex.Unlock();
}

bool EPs2ControllerManager::Init()
{
    bool bSuccess = EControllerManager::Init();
    if (bSuccess)
    {
        scePadInit(0);
        m_pReadBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(kReadBufferSize, kReadBufferAlignment, 0, 0);
        _ps2CtrlPads = (EPs2Controller**)_ctrlPads;

        EPs2PadPort port;
        for (int i = 0; i < kMaxControllers; i++)
        {
            _ctrlPads[i] = new EPs2Controller;
            port.m_port = i;
            port.m_slot = 0;
            _ps2CtrlPads[i]->Open(port);
        }

        m_messageQueue.Create(kMessageQueueSize);
        bSuccess = StartUpdateThread();
    }
    return bSuccess;
}

void EPs2ControllerManager::Shutdown()
{
    WaitForMessages();
    StopUpdateThread();

    for (int i = 0; i < kMaxControllers; i++)
    {
        _ps2CtrlPads[i]->Close();
        delete _ps2CtrlPads[i];
    }

    scePadEnd();
    for (int i = 0; i < kMaxControllers; i++)
    {
        E_ASSERT(_ps2CtrlPads[i] == NULL);
    }
    EControllerManager::Shutdown();
}

bool EPs2ControllerManager::StartUpdateThread()
{
    bool bStarted = false;
    SetName("Ps2ControllerUpdate");
    if (Create(kThreadPriority, kThreadStackSize, NULL))
    {
        Start();
        bStarted = true;
    }

    sceCdPOffCallback(NULL, NULL);
    return bStarted;
}

void EPs2ControllerManager::StopUpdateThread()
{
    m_messageQueue.Destroy();
    Suspend();
    Destroy();
}

void EPs2ControllerManager::Main()
{
    while (true)
    {
        _ps2Renderer.WaitForVBlank();
        if (_powerOffRequested && !g_backgroundSaveInProgress)
        {
            PowerOff();
        }

        UpdateControllerStatus();
        UpdateControllerData();
        ProcessMessage();
    }
}

void EPs2ControllerManager::UpdateControllerStatus()
{
    for (int i = 0; i < kMaxControllers; i++)
    {
        m_dataMutex.Lock();
        _ps2CtrlPads[i]->UpdateStatus();
        m_dataMutex.Unlock();
    }
}

void EPs2ControllerManager::UpdateControllerData()
{
    for (int i = 0; i < kMaxControllers; i++)
    {
        if (_ps2CtrlPads[i]->IsStable())
        {
            _ps2CtrlPads[i]->Read(m_pReadBuffer);
            m_dataMutex.Lock();
            _ps2CtrlPads[i]->UpdateData(m_pReadBuffer);
            m_dataMutex.Unlock();
        }
        else
        {
            m_dataMutex.Lock();
            _ps2CtrlPads[i]->ClearAllData();
            m_dataMutex.Unlock();
        }
    }
}

void EPs2ControllerManager::Flush()
{
    m_dataMutex.Lock();
    for (int i = 0; i < kMaxControllers; i++)
    {
        _ps2CtrlPads[i]->Flush();
    }
    m_dataMutex.Unlock();
}

void EPs2ControllerManager::WaitForMessages()
{
    EEvent event(1);
    SendMessage(new EPs2ControllerMessage(&event));
    event.Wait();
}

void EPs2ControllerManager::ProcessMessage()
{
    unsigned int message;
    if (!m_messageQueue.Receive(&message, false))
    {
        return;
    }

    EPs2ControllerMessage* pMessage = (EPs2ControllerMessage*)message;
    switch (pMessage->m_type)
    {
        case EPs2ControllerMessage::kSignalEvent:
            pMessage->m_pEvent->Signal();
            break;
        case EPs2ControllerMessage::kTurnOnVibration:
            if (EVibrate::ExecuteTurnOn(pMessage->m_pControl))
            {
                EPs2Controller* pController = (EPs2Controller*)GetController(pMessage->m_pControl->Port);
                pController->m_bRequestPending = true;
            }
            break;
        case EPs2ControllerMessage::kTurnOffVibration:
            EVibrate::ExecuteTurnOff(pMessage->m_pControl);
            break;
        case EPs2ControllerMessage::kCheckVibrationReady:
            if (EVibrate::ExecuteCheckReady(pMessage->m_pControl))
            {
                EPs2Controller* pController = (EPs2Controller*)GetController(pMessage->m_pControl->Port);
                pController->m_bRequestPending = false;
            }
            break;
        case EPs2ControllerMessage::kPauseVibration:
            EVibrate::ExecutePause(pMessage->m_pControl);
            break;
        case EPs2ControllerMessage::kResumeVibration:
            EVibrate::ExecuteResume(pMessage->m_pControl);
            break;
        case EPs2ControllerMessage::kVibrateMotorOne:
            EVibrate::ExecuteVibrateMotorOne(pMessage->m_pControl, pMessage->m_args[0], pMessage->m_args[1]);
            break;
        case EPs2ControllerMessage::kVibrateMotorTwo:
            EVibrate::ExecuteVibrateMotorTwo(pMessage->m_pControl, pMessage->m_args[0], pMessage->m_args[1]);
            break;
        case EPs2ControllerMessage::kVibrateAll:
            EVibrate::ExecuteVibrateAll(pMessage->m_pControl, pMessage->m_args[0], pMessage->m_args[1],
                                        pMessage->m_args[2], pMessage->m_args[3]);
            break;
        case EPs2ControllerMessage::kStopMotorOne:
            EVibrate::ExecuteStopMotorOne(pMessage->m_pControl);
            break;
        case EPs2ControllerMessage::kStopMotorTwo:
            EVibrate::ExecuteStopMotorTwo(pMessage->m_pControl);
            break;
        case EPs2ControllerMessage::kStopVibration:
            EVibrate::ExecuteStopVibration(pMessage->m_pControl);
            break;
    }

    delete pMessage;
}

void EPs2ControllerManager::SendMessage(EPs2ControllerMessage* pMessage)
{
    E_ASSERT(m_messageQueue.GetCount() < m_messageQueue.GetSize());

    ESleep sleeper;
    while (m_messageQueue.GetCount() == m_messageQueue.GetSize())
    {
        sleeper.Sleep(1);
    }
    m_messageQueue.Send((unsigned int)pMessage, true);
}

void EPs2ControllerManager::TurnOnVibration(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kTurnOnVibration, pControl)); }

void EPs2ControllerManager::TurnOffVibration(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kTurnOffVibration, pControl)); }

void EPs2ControllerManager::CheckVibrationReady(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kCheckVibrationReady, pControl)); }

void EPs2ControllerManager::PauseVibration(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kPauseVibration, pControl)); }

void EPs2ControllerManager::ResumeVibration(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kResumeVibration, pControl)); }

void EPs2ControllerManager::VibrateMotorOne(VibrateControl* pControl, float Intensity, float Duration)
{
    EPs2ControllerMessage* pMessage = new EPs2ControllerMessage(EPs2ControllerMessage::kVibrateMotorOne, pControl);
    pMessage->m_args[0] = Intensity;
    pMessage->m_args[1] = Duration;
    SendMessage(pMessage);
}

void EPs2ControllerManager::VibrateMotorTwo(VibrateControl* pControl, float Intensity, float Duration)
{
    EPs2ControllerMessage* pMessage = new EPs2ControllerMessage(EPs2ControllerMessage::kVibrateMotorTwo, pControl);
    pMessage->m_args[0] = Intensity;
    pMessage->m_args[1] = Duration;
    SendMessage(pMessage);
}

void EPs2ControllerManager::VibrateAll(VibrateControl* pControl, float I1, float I2, float D1, float D2)
{
    EPs2ControllerMessage* pMessage = new EPs2ControllerMessage(EPs2ControllerMessage::kVibrateAll, pControl);
    pMessage->m_args[0] = I1;
    pMessage->m_args[1] = I2;
    pMessage->m_args[2] = D1;
    pMessage->m_args[3] = D2;
    SendMessage(pMessage);
}

void EPs2ControllerManager::StopMotorOne(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kStopMotorOne, pControl)); }

void EPs2ControllerManager::StopMotorTwo(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kStopMotorTwo, pControl)); }

void EPs2ControllerManager::StopVibration(VibrateControl* pControl)
{ SendMessage(new EPs2ControllerMessage(EPs2ControllerMessage::kStopVibration, pControl)); }
