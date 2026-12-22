#include "common/engine/resource/hddthread.h"

HDDThread g_hddThread;

void HDDThread::Main() {}

bool HDDThread::ArcIsCurrent(const char* name) { return ArcIsCurrent(FindArc(name)); }

bool HDDThread::ArcIsCurrent(int i)
{
    if (i >= 0 && i < kMaxArcFiles)
    {
        if (m_arcInfo[i].m_manager && m_arcInfo[i].m_name)
        {
            return m_arcInfo[i].m_upToDate;
        }
        return false;
    }
    return false;
}

static const int kPriorityHigh = 23;
static const int kPriorityLow = 25;

void HDDThread::SetPriorityHigh()
{
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized())
    {
        SetPriority(kPriorityHigh);
    }
}

void HDDThread::SetPriorityLow()
{
    if (_eorFileSys.HDDInitialized() && _eorFileSys.HDDTmpInitialized())
    {
        SetPriority(kPriorityLow);
    }
}
