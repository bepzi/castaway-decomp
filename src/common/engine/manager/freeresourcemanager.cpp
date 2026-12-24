#include "common/engine/manager/freeresourcemanager.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/resource/e_resource.h"
#include "common/base/e_standard_heap.h"

unsigned int gUnsafeToFreeResourceEncountered = 0;

static const int kResourcesToFreeWhenFull = 5;
static const int kMaxDeletesPerCall = 256;

FreeResourceManager::FreeResourceManager(EThreadMutex* resMutex)
    : m_resMutex(resMutex), m_numEntries(0), m_maxNumEntries(kMaxFreeEntries)
{
}

void FreeResourceManager::AddItem(EResource* res)
{
    if (!m_resMutex)
    {
        return;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    if (m_numEntries == m_maxNumEntries)
    {
        m_mutex.Release();
        MakeSpace(kResourcesToFreeWhenFull);
        m_mutex.Acquire(ESyncObject::kWaitForever);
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

bool FreeResourceManager::HasItem(EResource* res)
{
    if (!m_resMutex)
    {
        return false;
    }

    m_mutex.Acquire(ESyncObject::kWaitForever);
    bool bFound = false;
    for (int i = 0; i < m_numEntries; i++)
    {
        if (m_entries[i] == res)
        {
            bFound = true;
        }
    }
    m_mutex.Release();
    return bFound;
}

bool FreeResourceManager::RemoveItem(EResource* res)
{
    m_mutex.Acquire(ESyncObject::kWaitForever);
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

    m_resMutex->Acquire(ESyncObject::kWaitForever);
    m_mutex.Acquire(ESyncObject::kWaitForever);

    int n = max < m_numEntries ? max : m_numEntries;
    n = n < kMaxDeletesPerCall ? n : kMaxDeletesPerCall;

    EResource* delList[kMaxDeletesPerCall];
    int i;
    for (i = 0; i < n; i++)
    {
        EResource* res = m_entries[i];
        if ((myHeap && (bool)myHeap->FindCoreBlockForAddress(res) == true) || !res->IsSafeToDelete())
        {
            res = m_entries[n - 1];
            m_entries[n - 1] = m_entries[i];
            m_entries[i] = res;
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
