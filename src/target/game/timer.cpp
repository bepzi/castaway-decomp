#include "target/game/timer.h"
#include "common/engine/utility/e_clock.h"

static const float kMaxFrameTime = 0.5f;

static float fFrameTime;
static float fCurrentTime;
static float fPrevTime;
static unsigned int uFrameTime;
static unsigned int uCurrentTime;
static unsigned int uPrevTime;
static float fDelta = 0.0f;
static EClock* gpClock = NULL;

int Timer_Init(EClock* pClock)
{
    gpClock = pClock;
    _pClockMan->Start(pClock);
    fCurrentTime = _pClockMan->GetSec(gpClock);
    uCurrentTime = (int)(1000.0f * fCurrentTime);
    return 1;
}

int Timer_Reset()
{
    fCurrentTime = _pClockMan->GetSec(gpClock);
    uCurrentTime = (int)(1000.0f * fCurrentTime);
    return 1;
}

void Timer_StartFrame()
{
    if (fDelta == 0.0f)
    {
        fPrevTime = fCurrentTime;
        uPrevTime = uCurrentTime;
        fCurrentTime = _pClockMan->GetSec(gpClock);
        uCurrentTime = (int)(1000.0f * fCurrentTime);
        fFrameTime = fCurrentTime - fPrevTime;
        uFrameTime = uCurrentTime - uPrevTime;

        if (fFrameTime > kMaxFrameTime || fFrameTime < 0.0f)
        {
            fPrevTime = fCurrentTime = _pClockMan->GetSec(gpClock);
            uPrevTime = uCurrentTime = 1000.0f * fCurrentTime;
            fFrameTime = fCurrentTime - fPrevTime;
            uFrameTime = uCurrentTime - uPrevTime;
        }
    }
    else
    {
        fFrameTime = fDelta;
        uPrevTime = uCurrentTime;
        fCurrentTime += fDelta;
        uCurrentTime = (int)(60.0f * fCurrentTime);
        uFrameTime = uCurrentTime - uPrevTime;
    }
}

float Timer_GetFrameTime() { return fFrameTime; }

float Timer_GetCurrentTime() { return fCurrentTime; }

unsigned int Timer_GetTicks() { return uFrameTime; }

unsigned int Timer_GetCurrentTicks() { return uCurrentTime; }
