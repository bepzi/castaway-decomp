#include "common/base/core/e_globalmanager.h"
#include "common/base/core/e_globalmanagerclient.h"

EGMClientData EGlobalManager::m_clients[kMaxClients];
bool EGlobalManager::m_startupComplete = false;
bool EGlobalManager::m_shutdownComplete = true;
int EGlobalManager::m_nClients = 0;
int EGlobalManager::m_nStartedUpClients = 0;

void EGlobalManager::Register(EGlobalManagerClient* pClient, int priority)
{
    EGMClientData* pc = &m_clients[m_nClients++];
    pc->pClient = pClient;
    pc->priority = priority;
}

bool EGlobalManager::Startup()
{
    if (m_startupComplete)
    {
        return true;
    }

    m_startupComplete = true;
    m_shutdownComplete = false;

    for (int i = 0; i < m_nClients; i++)
    {
        for (int j = i + 1; j < m_nClients; j++)
        {
            EGMClientData* a = &m_clients[i];
            EGMClientData* b = &m_clients[j];
            if (b->priority < a->priority)
            {
                EGMClientData temp = *a;
                *a = *b;
                *b = temp;
            }
        }
    }

    for (; m_nStartedUpClients < m_nClients; m_nStartedUpClients++)
    {
        if (!m_clients[m_nStartedUpClients].pClient->ManagedStartup())
        {
            m_startupComplete = false;
            return false;
        }
    }

    return true;
}

void EGlobalManager::Shutdown()
{
    if (m_shutdownComplete)
    {
        return;
    }

    m_shutdownComplete = true;
    m_startupComplete = false;
    while (m_nStartedUpClients > 0)
    {
        m_clients[m_nStartedUpClients - 1].pClient->ManagedShutdown();
        m_nStartedUpClients--;
    }
}
