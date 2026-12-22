#include "common/base/core/e_msgqueue.h"
#include "common/base/core/e_mutex.h"
#include "common/base/core/e_thread.h"
#include "common/base/ngc/e_ngcsemaphore.h"
#include "common/engine/core/backgroundcmd.h"

#include "common/engine/core/background.h"

Background* _pBackground;

#include "common/base/core/e_event.h"

class BackgroundImpl : public Background, private EThread
{
public:
    static const int kMaxQueuedCommands = 32;
    static const int kBackgroundThreadPriority = 25;
    static const int kBackgroundStackSize = 0x8000;

    BackgroundImpl()
    {
        m_bInitialized = false;
        _pBackground = this;
    }
    virtual void Init();
    virtual void Shutdown();
    virtual void TerminateThread();
    virtual bool IsCallingThread();
    virtual void Update();
    virtual void Flush();
    virtual void ExecuteRoutine(void (*pRoutine)(void));
    virtual void ExecuteArgRoutine(void (*pArgRoutine)(void*), void* data);
    virtual ~BackgroundImpl();
    virtual void Main();
    void SendCommand(BackgroundCmd* pCmd);

    bool m_bInitialized;
    EMutex m_cmdMutex;
    EMsgQueue m_msgQueue;
};

BackgroundImpl _background;

Background::~Background() {}

BackgroundImpl::~BackgroundImpl() {}

void BackgroundImpl::Shutdown()
{
    Flush();
    TerminateThread();
    m_msgQueue.Destroy();
    m_bInitialized = false;
    _pBackground = NULL;
}

void BackgroundImpl::TerminateThread()
{
    BackgroundCmd* pCmd = new BackgroundCmd;
    pCmd->m_cmd = kBackCmdTerminate;
    SendCommand(pCmd);
}

void BackgroundImpl::Init()
{
    m_msgQueue.Create(kMaxQueuedCommands);
    SetName("Background");
    EThread::Create(kBackgroundThreadPriority, kBackgroundStackSize, NULL);
    EThread::Start();
    m_bInitialized = true;
}

void BackgroundImpl::Update() {}

void BackgroundImpl::ExecuteRoutine(void (*pRoutine)(void))
{
    BackgroundCmd* pCmd = new BackgroundCmd;
    pCmd->m_cmd = kBackCmdExecRoutine;
    pCmd->m_pRoutine = pRoutine;
    SendCommand(pCmd);
}

void BackgroundImpl::ExecuteArgRoutine(void (*pArgRoutine)(void*), void* data)
{
    BackgroundCmd* pCmd = new BackgroundCmd;
    pCmd->m_cmd = kBackCmdExecArgRoutine;
    pCmd->m_pArgRoutine = pArgRoutine;
    pCmd->m_pArg = data;
    SendCommand(pCmd);
}

void BackgroundImpl::SendCommand(BackgroundCmd* pCmd) { m_msgQueue.Send((unsigned int)pCmd, true); }

void BackgroundImpl::Flush()
{
    if (IsCallingThread())
    {
        return;
    }

    EEvent flushEvent(1);
    BackgroundCmd* pCmd = new BackgroundCmd;
    pCmd->m_cmd = kBackCmdFlush;
    pCmd->m_pFlushEvent = &flushEvent;
    m_msgQueue.Send((unsigned int)pCmd, true);
    flushEvent.Wait();
}

bool BackgroundImpl::IsCallingThread() { return EThread::IsCallingThread(); }

void BackgroundImpl::Main()
{
    unsigned int msg;
    while (true)
    {
        if (!m_msgQueue.Receive(&msg, true))
        {
            continue;
        }

        BackgroundCmd* pCmd = (BackgroundCmd*)msg;
        switch (pCmd->m_cmd)
        {
            case kBackCmdTerminate:
                delete pCmd;
                return;
            case kBackCmdFlush:
                pCmd->m_pFlushEvent->Signal();
                delete pCmd;
                break;
            case kBackCmdExecRoutine:
                if (pCmd->m_pRoutine)
                {
                    pCmd->m_pRoutine();
                }
                delete pCmd;
                break;
            case kBackCmdExecArgRoutine:
                if (pCmd->m_pArgRoutine)
                {
                    pCmd->m_pArgRoutine(pCmd->m_pArg);
                }
                delete pCmd;
                break;
            default:
                break;
        }

        ValidateStack();
    }
}
