#include "common/engine/utility/e_clock.h"

static EClock _clock;
static bool _bInitialized;

bool QueryPerformanceFrequency(long long* freq)
{
    *freq = 0x3f0d;
    return true;
}

void QueryPerformanceCounter(long long* tempNow)
{
    if (!_bInitialized)
    {
        *tempNow = 0;
    }
    else
    {
        *tempNow = (long long)(16141.872f * _clock.GetSec());
    }
}

void InitPerformanceCounter()
{
    if (!_bInitialized)
    {
        _clock.Start();
        _bInitialized = true;
    }
}

unsigned int GetTimeDate()
{
    OSCalendarTime td;
    long long time = OSGetTime();
    OSTicksToCalendarTime(time, &td);
    unsigned int result = (td.year << 26);
    result |= ((td.mon & 15) << 22);
    result |= ((td.mday & 31) << 17);
    result |= (td.sec + td.min * 60 + td.hour * 3600) & 0x1FFFF;
    return result;
}

int timeGetTime()
{
    if (!_bInitialized)
    {
        _clock.Start();
        _bInitialized = true;
        return 0;
    }
    return 1000.0f * _clock.GetSec();
}
