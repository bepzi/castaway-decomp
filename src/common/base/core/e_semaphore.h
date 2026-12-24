#ifndef COMMON_BASE_CORE_E_SEMAPHORE_H
#define COMMON_BASE_CORE_E_SEMAPHORE_H

#if defined(EA_PLATFORM_REVOLUTION)
#include "common/base/ngc/e_ngcsemaphore.h"
#elif defined(EA_PLATFORM_PS2)
#include "common/base/ps2/e_ps2semaphore.h"
#else
#error "ESemaphore is not defined for this platform"
#endif

#endif
