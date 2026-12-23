#ifndef COMMON_BASE_PS2_PPM_PS2TIME_H
#define COMMON_BASE_PS2_PPM_PS2TIME_H

#include <eekernel.h>

static const int kBusClockFrequency = 147456000;

inline int PPMGetTime() { return GetTimerSystemTime() / kBusClockFrequency; }

#endif
