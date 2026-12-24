#ifndef COMMON_BASE_CORE_E_INTERRUPT_H
#define COMMON_BASE_CORE_E_INTERRUPT_H

#if defined(EA_PLATFORM_REVOLUTION)
#include <revolution/OS/OSInterrupt.h>
inline void EDisableInterrupts() { OSDisableInterrupts(); }
inline void EEnableInterrupts() { OSEnableInterrupts(); }
#elif defined(EA_PLATFORM_PS2)
#include <eekernel.h>
inline void EDisableInterrupts() { DIntr(); }
inline void EEnableInterrupts() { EIntr(); }
#else
#error "EDisableInterrupts and EEnableInterrupts are not defined for this platform"
#endif

#endif
