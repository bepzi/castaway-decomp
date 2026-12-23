#include "common/base/core/e_thread.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_globalmanager.h"
#include "common/engine/core/e_app.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcengine.h"
#endif

EThread _idleThread;
static void (*_pExitFunc)();

static const int kIdleThreadPriority = 30;

extern "C" int main(int argc, char** argv)
{
#if defined(EA_PLATFORM_REVOLUTION)
    ENgcEngine::InitMemoryManager();
    ENgcEngine::InitConsole();
#endif
    EGlobalManager::Startup();
    _pApp->SetArgs(argc, argv);

    _idleThread.AttachToCallingThread();
    _idleThread.SetName("Idle");
    StartApplicationThread(_pApp);
    _idleThread.SetPriority(kIdleThreadPriority);
    _pEngine->Idle();

    EGlobalManager::Shutdown();
    if (_pExitFunc)
    {
        _pExitFunc();
    }
    return 0;
}
