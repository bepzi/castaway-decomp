#ifndef COMMON_BASE_PS2_E_PS2QUAT_H
#define COMMON_BASE_PS2_E_PS2QUAT_H

#include "common/base/core/e_quat.h"

// Normalised point at u on the cubic Bezier curve with the control points q0 to q3.
inline void VU0CubicNlerp(EQuat& qOut, const EQuat& q0, const EQuat& q1, const EQuat& q2, const EQuat& q3, float u)
{
    __asm__ __volatile__(
        "mfc1 $8, %5\n\t"
        "lqc2 $vf4, 0x0(%2)\n\t"
        "qmtc2 $8, $vf8\n\t"
        "lqc2 $vf5, 0x0(%3)\n\t"
        "vaddw.x $vf9, $vf0, $vf0w\n\t"
        "vsub.x $vf10, $vf9, $vf8\n\t"
        "lqc2 $vf6, 0x0(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf10x\n\t"
        "vmaddx.xyzw $vf11, $vf5, $vf8x\n\t"
        "lqc2 $vf7, 0x0(%4)\n\t"
        "vmulax.xyzw $ACC, $vf6, $vf10x\n\t"
        "vmaddx.xyzw $vf12, $vf11, $vf8x\n\t"
        "vmulax.xyzw $ACC, $vf11, $vf10x\n\t"
        "vmaddx.xyzw $vf13, $vf7, $vf8x\n\t"
        "vmulax.xyzw $ACC, $vf12, $vf10x\n\t"
        "vmaddx.xyzw $vf14, $vf13, $vf8x\n\t"
        "vmul.xyzw $vf15, $vf14, $vf14\n\t"
        "vaddy.x $vf15, $vf15, $vf15y\n\t"
        "vaddz.x $vf15, $vf15, $vf15z\n\t"
        "vaddw.x $vf15, $vf15, $vf15w\n\t"
        "vsqrt $Q, $vf15x\n\t"
        "vwaitq\n\t"
        "vaddq.x $vf15, $vf0, $Q\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vdiv $Q, $vf0w, $vf15x\n\t"
        "vsub.xyzw $vf16, $vf0, $vf0\n\t"
        "vwaitq\n\t"
        "vmulq.xyzw $vf16, $vf14, $Q\n\t"
        "sqc2 $vf16, 0x0(%0)"
        :
        : "r"(&qOut), "r"(&q0), "r"(&q1), "r"(&q2), "r"(&q3), "f"(u)
        : "$8", "memory");
}

// Lerps from q towards qA and qB, then between those two, then from q towards the result, which is normalised.
inline void
VU0DoubleNlerp(EQuat& qOut, const EQuat& q, const EQuat& qA, const EQuat& qB, float uA, float uB, float uAB, float u)
{
    __asm__ __volatile__(
        "mfc1 $8, %4\n\t"
        "lqc2 $vf4, 0x0(%1)\n\t"
        "qmtc2 $8, $vf7\n\t"
        "lqc2 $vf5, 0x0(%2)\n\t"
        "vaddw.x $vf8, $vf0, $vf0w\n\t"
        "vsub.x $vf9, $vf8, $vf7\n\t"
        "lqc2 $vf6, 0x0(%3)\n\t"
        "mfc1 $8, %5\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf9x\n\t"
        "vmaddx.xyzw $vf10, $vf5, $vf7x\n\t"
        "qmtc2 $8, $vf7\n\t"
        "vaddw.x $vf8, $vf0, $vf0w\n\t"
        "vsub.x $vf9, $vf8, $vf7\n\t"
        "mfc1 $8, %6\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf9x\n\t"
        "vmaddx.xyzw $vf11, $vf6, $vf7x\n\t"
        "qmtc2 $8, $vf7\n\t"
        "vaddw.x $vf8, $vf0, $vf0w\n\t"
        "vsub.x $vf9, $vf8, $vf7\n\t"
        "mfc1 $8, %7\n\t"
        "vmulax.xyzw $ACC, $vf10, $vf9x\n\t"
        "vmaddx.xyzw $vf12, $vf11, $vf7x\n\t"
        "qmtc2 $8, $vf7\n\t"
        "vaddw.x $vf8, $vf0, $vf0w\n\t"
        "vsub.x $vf9, $vf8, $vf7\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf9x\n\t"
        "vmaddx.xyzw $vf14, $vf12, $vf7x\n\t"
        "vmul.xyzw $vf15, $vf14, $vf14\n\t"
        "vaddy.x $vf15, $vf15, $vf15y\n\t"
        "vaddz.x $vf15, $vf15, $vf15z\n\t"
        "vaddw.x $vf15, $vf15, $vf15w\n\t"
        "vsqrt $Q, $vf15x\n\t"
        "vwaitq\n\t"
        "vaddq.x $vf15, $vf0, $Q\n\t"
        "vnop\n\t"
        "vnop\n\t"
        "vdiv $Q, $vf0w, $vf15x\n\t"
        "vsub.xyzw $vf16, $vf0, $vf0\n\t"
        "vwaitq\n\t"
        "vmulq.xyzw $vf16, $vf14, $Q\n\t"
        "sqc2 $vf16, 0x0(%0)"
        :
        : "r"(&qOut), "r"(&q), "r"(&qA), "r"(&qB), "f"(uA), "f"(uB), "f"(uAB), "f"(u)
        : "$8", "memory");
}

#endif
