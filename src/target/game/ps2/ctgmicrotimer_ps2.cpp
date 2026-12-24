#include "common/engine/utility/e_clock.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"
#include <libcdvd.h>

static const float kCounterFrequency = 16141.872f;

static EClock _clock;
static bool _bInitialized;

bool QueryPerformanceFrequency(int64_t* freq)
{
    *freq = (int64_t)kCounterFrequency;
    return true;
}

void QueryPerformanceCounter(int64_t* tempNow)
{
    if (!_bInitialized)
    {
        *tempNow = 0;
    }
    else
    {
        *tempNow = (int64_t)(kCounterFrequency * _clock.GetSec());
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

static inline unsigned char FromBCD(unsigned char value) { return (value >> 4) * 10 + (value & 0xF); }

unsigned int GetTimeDate()
{
    sceCdCLOCK clock;
    sceCdReadClock(&clock);
    if (clock.stat)
    {
        return 0;
    }

    clock.hour = FromBCD(clock.hour);
    clock.minute = FromBCD(clock.minute);
    clock.year = FromBCD(clock.year);
    clock.month = FromBCD(clock.month);
    clock.day = FromBCD(clock.day);
    clock.second = FromBCD(clock.second);

    unsigned int result = clock.year << kTimeDateYearShift;
    result |= (clock.month & kTimeDateMonthMask) << kTimeDateMonthShift;
    result |= (clock.day & kTimeDateDayMask) << kTimeDateDayShift;
    result |= (clock.hour * 3600 + clock.minute * 60 + clock.second) & kTimeDateSecondsMask;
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
