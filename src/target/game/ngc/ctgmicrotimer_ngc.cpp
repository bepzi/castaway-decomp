#include "common/engine/utility/e_clock.h"

static const float kCounterFrequency = 16141.872f;

static EClock _clock;
static bool _bInitialized;

bool QueryPerformanceFrequency(long long* freq)
{
    *freq = (long long)kCounterFrequency;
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
        *tempNow = (long long)(kCounterFrequency * _clock.GetSec());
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

static const int kTimeDateYearShift = 26;
static const int kTimeDateMonthShift = 22;
static const int kTimeDateMonthMask = 0xF;
static const int kTimeDateDayShift = 17;
static const int kTimeDateDayMask = 0x1F;
static const int kTimeDateSecondsMask = 0x1FFFF;

unsigned int GetTimeDate()
{
    OSCalendarTime td;
    long long time = OSGetTime();
    OSTicksToCalendarTime(time, &td);
    unsigned int result = (td.year << kTimeDateYearShift);
    result |= ((td.mon & kTimeDateMonthMask) << kTimeDateMonthShift);
    result |= ((td.mday & kTimeDateDayMask) << kTimeDateDayShift);
    result |= (td.sec + td.min * 60 + td.hour * 3600) & kTimeDateSecondsMask;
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

int GetTickCount() { return 1000.0f * _clock.GetSec(); }

void ResetPerformanceCounter()
{
    _clock.Start();
    _bInitialized = true;
}
