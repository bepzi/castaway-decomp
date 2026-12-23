#include "common/engine/ps2/e_ps2clock.h"
#include <libtimer.h>

EPs2ClockMan _ps2ClockMan;
EClockMan* _pClockMan = &_ps2ClockMan;

EPs2ClockMan::~EPs2ClockMan() {}

EPs2ClockMan::EPs2ClockMan() {}

void EPs2ClockMan::Update() {}

void EPs2ClockMan::Init() { sceInitTimer(SCE_TIMER_BUSCLK_256); }

void EPs2ClockMan::Start(EClock* pData) { pData->m_lastTime = sceGetTimerSystemTime(); }

float EPs2ClockMan::GetSec(EClock* pData)
{
    unsigned int seconds;
    unsigned int microseconds;
    sceTimerBusClock2USec(sceGetTimerSystemTime() - pData->m_lastTime, &seconds, &microseconds);
    return seconds + microseconds * 0.000001f;
}

double EPs2ClockMan::GetSecDouble(EClock* pData)
{
    unsigned int seconds;
    unsigned int microseconds;
    sceTimerBusClock2USec(sceGetTimerSystemTime() - pData->m_lastTime, &seconds, &microseconds);
    return seconds + microseconds * 0.000001f;
}
