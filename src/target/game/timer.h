#ifndef TARGET_GAME_TIMER_H
#define TARGET_GAME_TIMER_H

class EClock;

int Timer_Init(EClock* pClock);
void Timer_StartFrame();
unsigned int Timer_GetTicks();

#endif
