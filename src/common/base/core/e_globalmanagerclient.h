#ifndef COMMON_BASE_CORE_E_GLOBALMANAGERCLIENT_H
#define COMMON_BASE_CORE_E_GLOBALMANAGERCLIENT_H

#include "common/base/core/e_globalmanager.h"

class EGlobalManagerClient
{
public:
    EGlobalManagerClient(int priority) { EGlobalManager::Register(this, priority); }
    virtual ~EGlobalManagerClient() { ShutdownGlobalManager(); }
    virtual bool ManagedStartup() { return true; }
    virtual void ManagedShutdown() {}

protected:
    void ShutdownGlobalManager()
    {
        if (!EGlobalManager::m_shutdownComplete)
        {
            EGlobalManager::Shutdown();
        }
    }
};

#endif
