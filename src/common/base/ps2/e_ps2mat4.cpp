#include "common/base/ps2/e_ps2mat4.h"
#include <eekernel.h>

void VU0Transform(float* pOut, const float* pMatrix, const float* pVector)
{
    DIntr();
    __asm__ __volatile__(
        "lqc2 $vf4, 0x0(%1)\n\t"
        "lqc2 $vf5, 0x10(%1)\n\t"
        "lqc2 $vf6, 0x20(%1)\n\t"
        "lqc2 $vf7, 0x30(%1)\n\t"
        "lqc2 $vf8, 0x0(%2)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "sqc2 $vf9, 0x0(%0)"
        :
        : "r"(pOut), "r"(pMatrix), "r"(pVector)
        : "memory");
    EIntr();
}

void VU0PreScale(EMat4& mOut, const EMat4& m, float s)
{
    DIntr();
    __asm__ __volatile__(
        "mfc1 $8, %2\n\t"
        "qmtc2 $8, $vf8\n\t"
        "lqc2 $vf4, 0x0(%1)\n\t"
        "lqc2 $vf5, 0x10(%1)\n\t"
        "lqc2 $vf6, 0x20(%1)\n\t"
        "vmulx.xyz $vf4, $vf4, $vf8x\n\t"
        "vmulx.xyz $vf5, $vf5, $vf8x\n\t"
        "vmulx.xyz $vf6, $vf6, $vf8x\n\t"
        "sqc2 $vf4, 0x0(%0)\n\t"
        "sqc2 $vf5, 0x10(%0)\n\t"
        "sqc2 $vf6, 0x20(%0)"
        :
        : "r"(&mOut), "r"(&m), "f"(s)
        : "$8", "memory");
    EIntr();
}

void VU0PreScale(EMat4& mOut, const EMat4& m, const EVec3& v)
{
    DIntr();
    __asm__ __volatile__(
        "lq $8, 0x0(%2)\n\t"
        "lq $9, 0x10(%2)\n\t"
        "mtsab %2, 0\n\t"
        "qfsrv $10, $9, $8\n\t"
        "qmtc2 $10, $vf8\n\t"
        "lqc2 $vf4, 0x0(%1)\n\t"
        "lqc2 $vf5, 0x10(%1)\n\t"
        "lqc2 $vf6, 0x20(%1)\n\t"
        "vmulx.xyz $vf4, $vf4, $vf8x\n\t"
        "vmuly.xyz $vf5, $vf5, $vf8y\n\t"
        "vmulz.xyz $vf6, $vf6, $vf8z\n\t"
        "sqc2 $vf4, 0x0(%0)\n\t"
        "sqc2 $vf5, 0x10(%0)\n\t"
        "sqc2 $vf6, 0x20(%0)"
        :
        : "r"(&mOut), "r"(&m), "r"(&v)
        : "$8", "$9", "$10", "memory");
    EIntr();
}

void EMat4::Mult4x4(const EMat4& a, const EMat4& b)
{
    DIntr();
    __asm__ __volatile__(
        "lqc2 $vf4, 0x0(%2)\n\t"
        "lqc2 $vf5, 0x10(%2)\n\t"
        "lqc2 $vf6, 0x20(%2)\n\t"
        "lqc2 $vf7, 0x30(%2)\n\t"
        "lqc2 $vf8, 0x0(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf8x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf8y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf8z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf8w\n\t"
        "lqc2 $vf10, 0x10(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf10x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf10y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf10z\n\t"
        "vmaddw.xyzw $vf8, $vf7, $vf10w\n\t"
        "sqc2 $vf9, 0x0(%0)\n\t"
        "lqc2 $vf11, 0x20(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf11x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf11y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf11z\n\t"
        "vmaddw.xyzw $vf9, $vf7, $vf11w\n\t"
        "sqc2 $vf8, 0x10(%0)\n\t"
        "lqc2 $vf10, 0x30(%1)\n\t"
        "vmulax.xyzw $ACC, $vf4, $vf10x\n\t"
        "vmadday.xyzw $ACC, $vf5, $vf10y\n\t"
        "vmaddaz.xyzw $ACC, $vf6, $vf10z\n\t"
        "vmaddw.xyzw $vf8, $vf7, $vf10w\n\t"
        "sqc2 $vf9, 0x20(%0)\n\t"
        "sqc2 $vf8, 0x30(%0)"
        :
        : "r"(this), "r"(&a), "r"(&b)
        : "memory");
    EIntr();
}

EMat4& EMat4::PreTranslate(const EVec3& v)
{
    DIntr();
    __asm__ __volatile__(
        "lq $8, 0x0(%1)\n\t"
        "lq $9, 0x10(%1)\n\t"
        "mtsab %1, 0\n\t"
        "qfsrv $10, $9, $8\n\t"
        "qmtc2 $10, $vf8\n\t"
        "lqc2 $vf4, 0x0(%0)\n\t"
        "lqc2 $vf5, 0x10(%0)\n\t"
        "lqc2 $vf6, 0x20(%0)\n\t"
        "lqc2 $vf7, 0x30(%0)\n\t"
        "vmulax.xyz $ACC, $vf4, $vf8x\n\t"
        "vmadday.xyz $ACC, $vf5, $vf8y\n\t"
        "vmaddz.xyz $vf9, $vf6, $vf8z\n\t"
        "vadd.xyz $vf7, $vf7, $vf9\n\t"
        "sqc2 $vf7, 0x30(%0)"
        :
        : "r"(this), "r"(&v)
        : "$8", "$9", "$10", "memory");
    EIntr();
    return *this;
}
