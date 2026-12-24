#include "common/base/core/e_thread.h"
#include "common/base/core/e_vec3.h"
#include "common/base/core/e_globalmanager.h"
#include "common/engine/core/e_app.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcengine.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2engine.h"
#endif

EThread _idleThread;
static void (*_pExitFunc)() = NULL;

#if defined(EA_PLATFORM_PS2)
static const int kIdleThreadPriority = 102;
#elif defined(EA_PLATFORM_REVOLUTION)
static const int kIdleThreadPriority = 30;
#else
static const int kIdleThreadPriority = 5;
#endif

static int StartEngine(int argc, char** argv)
{
    EGlobalManager::Startup();
    _pApp->SetArgs(argc, argv);

    _idleThread.AttachToCallingThread();
    _idleThread.SetName("Idle");
    return 0;
}

extern "C" int main(int argc, char** argv)
{
#if defined(EA_PLATFORM_REVOLUTION)
    ENgcEngine::InitMemoryManager();
    ENgcEngine::InitConsole();
#elif !defined(EA_PLATFORM_PS2)
#error "The memory manager is not set up for this platform"
#endif

    StartEngine(argc, argv);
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

#if defined(EA_PLATFORM_PS2)
extern "C" void InitMemoryBeforeMain() { EPs2Engine::InitMemoryManager(); }
#endif

void SetExitFunction(void (*pExitFunc)()) { _pExitFunc = pExitFunc; }
