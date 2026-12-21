#ifndef COMMON_ENGINE_UTILITY_QTIMER_H
#define COMMON_ENGINE_UTILITY_QTIMER_H

#include "common/engine/utility/e_clock.h"
#include "common/engine/core/e_engine.h"

class QTimer
{
public:
    QTimer() : m_fStartTime(0.0f), m_fLastTime(0.0f) {}
    ~QTimer() {}
    float RealTime() { return _sysclock.GetSec(); }
    float Time() { return RealTime() - m_fStartTime; }
    float GetLastTime() { return m_fLastTime - m_fStartTime; }
    float SetLastTime()
    {
        m_fLastTime = RealTime();
        return GetLastTime();
    }
    float LastTime() { return RealTime() - m_fLastTime; }
    void Reset() { m_fStartTime = m_fLastTime = RealTime(); }

private:
    float m_fStartTime;
    float m_fLastTime;
};

#endif
