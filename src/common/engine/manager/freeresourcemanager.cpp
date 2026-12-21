#include "common/engine/manager/freeresourcemanager.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_resource.h"
#include "common/base/e_standard_heap.h"

int _lastCtrlUpdate;
unsigned int gUnsafeToFreeResourceEncountered;

FreeResourceManager::FreeResourceManager(EThreadMutex* resMutex)
    : m_resMutex(resMutex), m_numEntries(0), m_maxNumEntries(800)
{
}

void FreeResourceManager::AddItem(EResource* res)
{
    if (!m_resMutex)
    {
        return;
    }
    m_mutex.Acquire(-1);
    if (m_numEntries == m_maxNumEntries)
    {
        m_mutex.Release();
        MakeSpace(5);
        m_mutex.Acquire(-1);
        if (m_numEntries == m_maxNumEntries)
        {
            m_mutex.Release();
            res->SafeDelete();
            return;
        }
    }
    m_entries[m_numEntries] = res;
    m_numEntries++;
    m_mutex.Release();
}

bool FreeResourceManager::RemoveItem(EResource* res)
{
    m_mutex.Acquire(-1);
    int i;
    for (i = 0; i < m_numEntries; i++)
    {
        if (m_entries[i] == res)
        {
            break;
        }
    }
    if (i >= m_numEntries)
    {
        m_mutex.Release();
        return false;
    }
    for (; i < m_numEntries - 1; i++)
    {
        m_entries[i] = m_entries[i + 1];
    }
    m_numEntries--;
    m_mutex.Release();
    return true;
}

unsigned int FreeResourceManager::MakeSpaceExceptInThisHeap(EAHeap* myHeap, int max)
{
    if (!m_resMutex)
    {
        return 0;
    }
    m_resMutex->Acquire(-1);
    m_mutex.Acquire(-1);
    int count = m_numEntries;
    if (max < count)
    {
        count = max;
    }
    int n = 256;
    if (count < 256)
    {
        n = count;
    }
    EResource* delList[256];
    int i;
    for (i = 0; i < n; i++)
    {
        EResource* res = m_entries[i];
        if ((myHeap && (bool)myHeap->FindCoreBlockForAddress(res) == true) || !res->IsSafeToDelete())
        {
            EResource* last = m_entries[n - 1];
            m_entries[n - 1] = m_entries[i];
            m_entries[i] = last;
            n--;
            i--;
            gUnsafeToFreeResourceEncountered++;
        }
        else
        {
            delList[i] = res;
            res->m_pManager->m_resourceMap.Remove(res->m_resId);
        }
    }
    for (i = 0; i < m_numEntries - n; i++)
    {
        m_entries[i] = m_entries[i + n];
    }
    m_numEntries -= n;
    m_resMutex->Release();
    m_mutex.Release();
    unsigned int bytes = 0;
    for (i = 0; i < n; i++)
    {
        EResource* res = delList[i];
        bytes += res->m_size + 1;
        res->SafeDelete();
    }
    return bytes;
}

unsigned int FreeResourceManager::MakeSpace(int max) { return MakeSpaceExceptInThisHeap(NULL, max); }

int FreeResourceManager::GetUnreferencedResourceCount() { return m_numEntries; }
