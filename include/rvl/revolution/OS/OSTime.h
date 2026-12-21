#ifndef RVL_SDK_OS_TIME_H
#define RVL_SDK_OS_TIME_H
#include <revolution/OS/OSHardware.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Time base frequency = 1/4 bus clock
#define OS_TIME_SPEED (OS_BUS_CLOCK_SPEED / 4)

#define OS_TICKS_TO_MSEC(x) ((x) / (OS_TIME_SPEED / 1000))

#define OS_MSEC_TO_TICKS(x) ((x) * (OS_TIME_SPEED / 1000))

typedef struct OSCalendarTime {
    int sec;
    int min;
    int hour;
    int mday;
    int mon;
    int year;
    int wday;
    int yday;
    int msec;
    int usec;
} OSCalendarTime;

typedef s64 OSTime;
typedef u32 OSTick;

OSTime OSGetTime(void);
OSTick OSGetTick(void);

void OSTicksToCalendarTime(s64 time, OSCalendarTime* cal);

#ifdef __cplusplus
}
#endif
#endif
