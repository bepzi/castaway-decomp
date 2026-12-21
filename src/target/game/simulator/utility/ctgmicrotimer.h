#ifndef TARGET_GAME_SIMULATOR_UTILITY_CTGMICROTIMER_H
#define TARGET_GAME_SIMULATOR_UTILITY_CTGMICROTIMER_H

void QueryPerformanceCounter(long long* tempNow);
bool QueryPerformanceFrequency(long long* freq);
void InitPerformanceCounter();
unsigned int GetTimeDate();
int timeGetTime();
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
    long long mStart;
    long long mStop;
    long long mFrequency;
    bool mIsRunning;
};

#endif
