#ifndef COMMON_ENGINE_GRAPHICS_PS2_PARTICLEPROCESSPS2_H
#define COMMON_ENGINE_GRAPHICS_PS2_PARTICLEPROCESSPS2_H

#include "target/game/level/pvector4.h"
#include <eekernel.h>

static inline void LerpColor(PVector4* pColor, const PVector4& from, const PVector4& to, float t)
{
    int oldIntr = DIntr();
    __asm__ __volatile__(
        "lqc2 $vf4, 0x0(%1)\n\t"
        "lqc2 $vf5, 0x0(%2)\n\t"
        "mfc1 $8, %3\n\t"
        "qmtc2 $8, $vf6\n\t"
        "vmulax.xyzw $ACC, $vf5, $vf6x\n\t"
        "vmsubax.xyzw $ACC, $vf4, $vf6x\n\t"
        "vmaddw.xyzw $vf9, $vf4, $vf0w\n\t"
        "sqc2 $vf9, 0x0(%0)"
        :
        : "r"(pColor), "r"(&from), "r"(&to), "f"(t)
        : "$8", "memory");
    if (oldIntr)
    {
        EIntr();
    }
}

#endif
