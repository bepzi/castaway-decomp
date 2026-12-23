#ifndef COMMON_BASE_PS2_E_PS2INTERRUPT_H
#define COMMON_BASE_PS2_E_PS2INTERRUPT_H

static const int kStatusInterruptsEnabled = 0x10000;

static inline void DisableInterrupts()
{
    int status;
    do
    {
        __asm__ __volatile__("di");
        __asm__ __volatile__("sync.p");
        __asm__ __volatile__("mfc0 %0, $12" : "=r"(status));
        __asm__ __volatile__("" : : : "memory");
    } while (status & kStatusInterruptsEnabled);
}

static inline void EnableInterrupts() { __asm__ __volatile__("ei"); }

#endif
