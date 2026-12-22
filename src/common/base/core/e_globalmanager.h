#ifndef COMMON_BASE_CORE_E_GLOBALMANAGER_H
#define COMMON_BASE_CORE_E_GLOBALMANAGER_H

class EGlobalManagerClient;

struct EGMClientData
{
    EGlobalManagerClient* pClient;
    int priority;
};

class EGlobalManager
{
public:
    static const int kMaxClients = 32;

public:
    static void Register(EGlobalManagerClient* pClient, int priority);
    static bool Startup();
    static void Shutdown();

    static bool m_startupComplete;
    static bool m_shutdownComplete;
    static EGMClientData m_clients[kMaxClients];
    static int m_nClients;
    static int m_nStartedUpClients;
};

#endif
