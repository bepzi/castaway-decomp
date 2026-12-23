#ifndef COMMON_BASE_NGC_PPM_NGCTIME_H
#define COMMON_BASE_NGC_PPM_NGCTIME_H

#include <revolution/OS/OSTime.h>

inline int PPMGetTime() { return OSGetTime() / OS_TIME_SPEED; }

#endif
