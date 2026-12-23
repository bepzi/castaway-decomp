#ifndef COMMON_BASE_PPMALLOC_PPM_TIME_H
#define COMMON_BASE_PPMALLOC_PPM_TIME_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/ppm_ngctime.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/ppm_ps2time.h"
#endif

#endif
