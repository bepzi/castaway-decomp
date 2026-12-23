#ifndef COMMON_ENGINE_MANAGER_E_SCRATCHBUFFMAN_H
#define COMMON_ENGINE_MANAGER_E_SCRATCHBUFFMAN_H

enum EScratchBuffState
{
    kScratchBuffAlreadyOwned = 0,
    kScratchBuffAcquired = 1,
    kScratchBuffOwnedByOther = 2
};

class EScratchBuffUser
{
public:
    virtual ~EScratchBuffUser() {}
    virtual void AcquireBuffer(void* pBuff, unsigned int state) {}
    virtual void ReleasedBuffer(EScratchBuffUser*) {}
};

class EResPrefetch;
class EScratchBuffMan
{
public:
    EScratchBuffMan()
    {
        m_pBuffer = NULL;
        m_pCurrentOwner = NULL;
        m_pFile = NULL;
        m_line = 0;
        m_buffSize = 0xDEADBEEF;
    }
    ~EScratchBuffMan();
    void Init();
    void TryAcquireBuffer(EScratchBuffUser* pUser, const char* pfile, int line);
    bool ReleaseBuffer(EScratchBuffUser* pUser);
    bool IsCurrentOwner(EScratchBuffUser* pUser) const { return pUser == m_pCurrentOwner; }

protected:
    const char* m_pFile;
    int m_line;
    EScratchBuffUser* m_pCurrentOwner;
    void* m_pBuffer;
    unsigned int m_buffSize;

private:
    friend class EResPrefetch;
};

extern EScratchBuffMan _scratchBuffMan;

#endif
