#ifndef COMMON_ENGINE_RESOURCE_HDDTHREAD_H
#define COMMON_ENGINE_RESOURCE_HDDTHREAD_H

#include "common/base/core/e_thread.h"
#include <string.h>

class ArcFileInfo
{
public:
    ArcFileInfo();

private:
    friend class HDDThread;

    bool IsCurrent();
    bool IsNamed(const char* name);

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
    HDDThread();
    virtual void Main();
    unsigned int GetSizeToCopy();
    void InvalidateArc(const char* name);
    void StopCopy();
    bool CopyArc(int i);
    bool LoadArcSizes(const char* path);
    bool SaveArcSizes(const char* path);
    int FindArc(const char* name);
    bool ArcIsCurrent(const char* name);
    bool ArcIsCurrent(int i);
    unsigned int GetArcSourceLen(int i);
    unsigned int GetArcCopyStart(int i);
    void SetPriorityHigh();
    void SetPriorityLow();
    void Pause();
    void Resume();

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
