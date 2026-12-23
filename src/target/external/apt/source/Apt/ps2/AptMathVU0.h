#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_PS2_APTMATHVU0_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_PS2_APTMATHVU0_H

#include "target/external/apt/include/apt/AptStd/AptMath.h"

// Loads the transform that VU0ConcatTransform appends to
static inline void VU0LoadTransform(AptMath::ClipTransform_t* pTransform)
{
    asm volatile(
        "lqc2 $vf4, 0x0(%0)\n\t"
        "lqc2 $vf5, 0x10(%0)\n\t"
        "lqc2 $vf6, 0x20(%0)\n\t"
        "lqc2 $vf7, 0x30(%0)\n\t"
        "lqc2 $vf19, 0x40(%0)\n\t"
        "lqc2 $vf20, 0x50(%0)"
        :
        : "r"(pTransform));
}

static inline void VU0ConcatTransform(AptMath::ClipTransform_t* pTransform)
{
    asm volatile(
        "lqc2 $vf8, 0x0(%2)\n\t"
        "vmul.xyzw $vf19, $vf19, $vf8\n\t"
        "lqc2 $vf8, 0x0(%1)\n\t"
        "vadd.xyzw $vf20, $vf20, $vf8\n\t"
        "lqc2 $vf8, 0x0(%0)\n\t"
        "lqc2 $vf9, 0x10(%0)\n\t"
        "lqc2 $vf11, 0x30(%0)\n\t"
        "vmulax.xyzw ACC, $vf4, $vf8x\n\t"
        "vmaddy.xyzw $vf8, $vf5, $vf8y\n\t"
        "vmulax.xyzw ACC, $vf4, $vf9x\n\t"
        "sqc2 $vf19, 0x40(%0)\n\t"
        "vmaddy.xyzw $vf9, $vf5, $vf9y\n\t"
        "vmulax.xyzw ACC, $vf4, $vf11x\n\t"
        "sqc2 $vf20, 0x50(%0)\n\t"
        "vmadday.xyzw ACC, $vf5, $vf11y\n\t"
        "vmaddw.xyzw $vf11, $vf7, $vf11w\n\t"
        "vmove.xyzw $vf4, $vf8\n\t"
        "vmove.xyzw $vf5, $vf9\n\t"
        "vmove.xy $vf7, $vf11\n\t"
        "sqc2 $vf4, 0x0(%0)\n\t"
        "sqc2 $vf5, 0x10(%0)\n\t"
        "sqc2 $vf6, 0x20(%0)\n\t"
        "sqc2 $vf7, 0x30(%0)"
        :
        : "r"(pTransform), "r"(&pTransform->vColorAdd4), "r"(&pTransform->vColorMul4));
}

#endif
