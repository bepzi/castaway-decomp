#ifndef TARGET_GAME_TIMER_H
#define TARGET_GAME_TIMER_H

class EClock;

int Timer_Init(EClock* pClock);
int Timer_Reset();
void Timer_StartFrame();
float Timer_GetFrameTime();
float Timer_GetCurrentTime();
unsigned int Timer_GetTicks();
unsigned int Timer_GetCurrentTicks();

#endif
