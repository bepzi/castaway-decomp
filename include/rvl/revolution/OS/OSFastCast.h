#ifndef RVL_SDK_OS_FAST_CAST_H
#define RVL_SDK_OS_FAST_CAST_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

static inline void OSInitFastCast(void) {
    // clang-format off
    asm {
        li r3, 4
        oris r3, r3, 4
        mtspr 0x392, r3

        li r3, 5
        oris r3, r3, 5
        mtspr 0x393, r3
        
        li r3, 6
        oris r3, r3, 6
        mtspr 0x394, r3
        
        li r3, 7
        oris r3, r3, 7
        mtspr 0x395, r3
    }
}

static inline u8 __OSf32tou8(register f32 arg) {
    register u8 r;
    u32 a;
    register u32* ptr = &a;

    // clang-format off
    asm {
        psq_st arg, 0(ptr), 1, 2
        lbz r, 0(ptr)
    }
    // clang-format on

    return r;
}

static inline void OSf32tou8(register f32* in, volatile register u8* out) { *out = __OSf32tou8(*in); }

static inline f32 __OSs16tof32(register const s16* arg) {
    register f32 ret;

    // clang-format off
    asm {
        psq_l ret, 0(arg), 1, 5
    }
    // clang-format on

    return ret;
}

static inline void OSs16tof32(register s16* in, volatile register f32* out) { *out = __OSs16tof32(in); }

static inline f32 __OSs8tof32(register const s8* arg) {
    register f32 ret;

    // clang-format off
    asm {
        psq_l ret, 0(arg), 1, 4
    }
    // clang-format on

    return ret;
}

static inline void OSs8tof32(register s8* in, volatile register f32* out) { *out = __OSs8tof32(in); }

static inline f32 __OSu8tof32(register const u8* arg) {
    register f32 ret;

    // clang-format off
    asm {
        psq_l ret, 0(arg), 1, 2
    }
    // clang-format on

    return ret;
}

static inline void OSu8tof32(register u8* in, volatile register f32* out) { *out = __OSu8tof32(in); }

static inline s8 __OSf32tos8(register f32 arg) {
    register s8 r;
    u32 a;
    register u32* ptr = &a;

    // clang-format off
    asm {
        psq_st arg, 0(ptr), 1, 4
        lbz r, 0(ptr)
        extsb r, r
    }
    // clang-format on

    return r;
}

static inline void OSf32tos8(register f32* in, volatile register s8* out) { *out = __OSf32tos8(*in); }

static inline s16 __OSf32tos16(register f32 arg) {
    register s16 r;
    u32 a;
    register u32* ptr = &a;

    // clang-format off
    asm {
        psq_st arg, 0(ptr), 1, 5
        lha r, 0(ptr)
    }
    // clang-format on

    return r;
}

static inline void OSf32tos16(register f32* in, volatile register s16* out) { *out = __OSf32tos16(*in); }

#ifdef __cplusplus
}
#endif
#endif
