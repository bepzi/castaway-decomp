#ifndef COMMON_BASE_CORE_E_SLEEP_H
#define COMMON_BASE_CORE_E_SLEEP_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsleep.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2sleep.h"
#else
#error "ESleep is not defined for this platform"
#endif

#endif
