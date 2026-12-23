#include "common/engine/resource/hddthread.h"

HDDThread g_hddThread;

void HDDThread::Main() {}

bool HDDThread::ArcIsCurrent(const char* name) { return ArcIsCurrent(FindArc(name)); }

bool HDDThread::ArcIsCurrent(int i)
{
    if (i >= 0 && i < kMaxArcFiles)
    {
        return m_arcInfo[i].IsCurrent();
    }
    return false;
}

#if defined(EA_PLATFORM_PS2)
static const int kPriorityHigh = 96;
static const int kPriorityLow = 98;
#else
static const int kPriorityHigh = 23;
static const int kPriorityLow = 25;
#endif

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
