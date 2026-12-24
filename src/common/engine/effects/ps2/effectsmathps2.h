#ifndef COMMON_ENGINE_EFFECTS_PS2_EFFECTSMATHPS2_H
#define COMMON_ENGINE_EFFECTS_PS2_EFFECTSMATHPS2_H

#define EFFECTS_TABLE_ALIGNMENT 64

// Maps the low 23 bits of a random number to [0, 1).
#define RANDOM_BITS_TO_FLOAT(f, bits) \
    __asm__ __volatile__(             \
        "sll %1, %1, 9\n\t"           \
        "srl %1, %1, 9\n\t"           \
        "lui $8, 0x3F80\n\t"          \
        "or %1, %1, $8\n\t"           \
        "mtc1 %1, %0\n\t"             \
        "mtc1 $8, $f4\n\t"            \
        "nop\n\t"                     \
        "sub.s %0, %0, $f4"           \
        : "=f"(f)                     \
        : "r"(bits)                   \
        : "$8", "$f4")

#endif
