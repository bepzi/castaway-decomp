#include <revolution/OS.h>
#include "common/engine/utility/e_clock.h"
#include "common/engine/ngc/e_ngctexture.h"
#include "common/engine/ngc/e_ngctexturebase.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "common/engine/ngc/e_ngcclock.h"

ENgcClockMan _ngcClockMan;

ENgcClockMan::ENgcClockMan() {}

ENgcClockMan::~ENgcClockMan() {}

void ENgcClockMan::Init() {}

void ENgcClockMan::Update() {}

void ENgcClockMan::Start(EClock* pData)
{
    pData->m_lastTime = OSGetTime();
    pData->m_time = 0.0f;
}

float ENgcClockMan::GetSec(EClock* pData)
{
    OSTime now = OSGetTime();
    int ticks = (int)now - (int)pData->m_lastTime;
    ticks = ticks < 0 ? 0 : ticks;
    pData->m_time += (unsigned int)ticks * (1.0f / (unsigned int)OS_TIME_SPEED);
    pData->m_lastTime = now;
    return pData->m_time;
}

double ENgcClockMan::GetSecDouble(EClock* pData)
{
    OSTime now = OSGetTime();
    int ticks = (int)now - (int)pData->m_lastTime;
    ticks = ticks < 0 ? 0 : ticks;
    pData->m_time += (unsigned int)ticks * (1.0f / (unsigned int)OS_TIME_SPEED);
    pData->m_lastTime = now;
    return pData->m_time;
}
