#ifndef TARGET_GAME_SIMULATOR_UTILITY_CTGMICROTIMER_H
#define TARGET_GAME_SIMULATOR_UTILITY_CTGMICROTIMER_H

#include <EABase/eabase.h>

void QueryPerformanceCounter(int64_t* tempNow);
bool QueryPerformanceFrequency(int64_t* freq);
void InitPerformanceCounter();
void ResetPerformanceCounter();
unsigned int GetTimeDate();
int timeGetTime();
int GetTickCount();
class CTGMicroTimer
{
public:
    CTGMicroTimer()
    {
        mStart = 0;
        mStop = 0;
        QueryPerformanceFrequency(&mFrequency);
        mIsRunning = false;
    }
    ~CTGMicroTimer() {}
    void Start()
    {
        QueryPerformanceCounter(&mStart);
        mIsRunning = true;
    }
    void Stop()
    {
        QueryPerformanceCounter(&mStop);
        mIsRunning = false;
    }

private:
    int64_t mStart;
    int64_t mStop;
    int64_t mFrequency;
    bool mIsRunning;
};

#endif
