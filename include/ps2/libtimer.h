#ifndef PS2_LIBTIMER_H
#define PS2_LIBTIMER_H

#ifdef __cplusplus
extern "C" {
#endif

/* The timer counts every 256th cycle of the bus clock. */
#define SCE_TIMER_BUSCLK_256 2

int sceInitTimer(int mode);
unsigned long sceGetTimerSystemTime(void);
void sceTimerBusClock2USec(unsigned long clocks, unsigned int* sec, unsigned int* usec);

#ifdef __cplusplus
}
#endif

#endif
