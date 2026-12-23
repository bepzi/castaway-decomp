#ifndef COMMON_ENGINE_UTILITY_E_CLOCK_H
#define COMMON_ENGINE_UTILITY_E_CLOCK_H

#include <EABase/eabase.h>

class EClock;

class EClock
{
public:
    void Start();
    float GetSec();

protected:
    friend class ENgcClockMan;
    friend class EPs2ClockMan;

    int64_t m_lastTime;
#if defined(EA_PLATFORM_REVOLUTION)
    float m_time;
#endif
};

class EClockMan
{
public:
    virtual ~EClockMan() {}
    virtual void Init() = 0;
    virtual void Update() = 0;
    virtual void Start(EClock* pData) = 0;
    virtual float GetSec(EClock* pData) = 0;
    virtual double GetSecDouble(EClock* pData) = 0;
};

extern EClockMan* _pClockMan;

inline float EClock::GetSec() { return _pClockMan->GetSec(this); }

inline void EClock::Start() { _pClockMan->Start(this); }

#endif
