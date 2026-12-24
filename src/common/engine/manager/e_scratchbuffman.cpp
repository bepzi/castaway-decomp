#include "common/engine/manager/e_scratchbuffman.h"
#include "common/engine/core/e_app.h"
#include "common/base/e_standard_heap.h"

EScratchBuffMan _scratchBuffMan;

EScratchBuffMan::EScratchBuffMan()
{
    m_pBuffer = NULL;
    m_pCurrentOwner = NULL;
    m_pFile = NULL;
    m_line = 0;
    m_buffSize = 0xDEADBEEF;
}

EScratchBuffMan::~EScratchBuffMan()
{
    MainHeap()->Free(m_pBuffer);
    m_pBuffer = NULL;
}

void EScratchBuffMan::Init()
{
    if (m_pBuffer)
    {
        return;
    }

    m_buffSize = _pApp->GetScratchBuffSize();
    if (m_buffSize)
    {
        m_pBuffer = MainHeap()->MallocAlignedWrapper(m_buffSize, 16, 0, 0);
    }
}

void EScratchBuffMan::TryAcquireBuffer(EScratchBuffUser* pUser, const char* pfile, int line)
{
    if (pUser == m_pCurrentOwner)
    {
        pUser->AcquireBuffer(m_pBuffer, kScratchBuffAlreadyOwned);
    }
    if (m_pCurrentOwner)
    {
        pUser->AcquireBuffer(NULL, kScratchBuffOwnedByOther);
    }

    m_pCurrentOwner = pUser;
    m_pFile = pfile;
    m_line = line;
    pUser->AcquireBuffer(m_pBuffer, kScratchBuffAcquired);
}

bool EScratchBuffMan::ReleaseBuffer(EScratchBuffUser* pUser)
{
    m_pCurrentOwner->ReleasedBuffer(pUser);
    m_pCurrentOwner = NULL;
    m_pFile = NULL;
    m_line = 0;
    return true;
}
