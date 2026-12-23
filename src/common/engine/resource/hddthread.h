#ifndef COMMON_ENGINE_RESOURCE_HDDTHREAD_H
#define COMMON_ENGINE_RESOURCE_HDDTHREAD_H

#include "common/base/core/e_thread.h"
#include <string.h>

class ArcFileInfo
{
public:
    ArcFileInfo() : m_name(NULL), m_manager(NULL), m_sourceLen(0), m_copyStart(0), m_upToDate(false) {}

private:
    friend class HDDThread;

    bool IsCurrent()
    {
        if (m_manager && m_name)
        {
            return m_upToDate;
        }
        return false;
    }

    bool IsNamed(const char* name)
    {
        if (!name || !m_name)
        {
            return false;
        }
        return stricmp(m_name, name) == 0;
    }

    char* m_name;
    char* m_manager;
    unsigned int m_sourceLen;
    unsigned int m_copyStart;
    bool m_upToDate;
};

class HDDThread : public EThread
{
public:
    static const int kMaxArcFiles = 32;

public:
    HDDThread()
    {
        m_doDelete = false;
        m_doCopy = true;
        m_doFormat = false;
        m_doTest = false;
        memset(m_readSpeed, 0, sizeof(m_readSpeed));
        memset(m_writeSpeed, 0, sizeof(m_writeSpeed));
        memset(m_sceReadSpeed, 0, sizeof(m_sceReadSpeed));
        memset(m_sceWriteSpeed, 0, sizeof(m_sceWriteSpeed));
    }
    virtual void Main();
    int FindArc(const char* name)
    {
        for (int i = 0; i < kMaxArcFiles; i++)
        {
            if (m_arcInfo[i].IsNamed(name))
            {
                return i;
            }
        }
        return -1;
    }
    bool ArcIsCurrent(const char* name);
    bool ArcIsCurrent(int i);
    void SetPriorityHigh();
    void SetPriorityLow();

private:
    ArcFileInfo m_arcInfo[kMaxArcFiles];
    volatile bool m_doDelete;
    volatile bool m_doCopy;
    volatile bool m_doFormat;
    volatile bool m_doTest;
    unsigned int m_readSpeed[7];
    unsigned int m_writeSpeed[7];
    unsigned int m_sceReadSpeed[7];
    unsigned int m_sceWriteSpeed[7];
};

extern HDDThread g_hddThread;

#endif
