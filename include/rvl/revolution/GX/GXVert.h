#ifndef RVL_SDK_GX_VERT_H
#define RVL_SDK_GX_VERT_H
#include <revolution/GX/GXHardware.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

static inline void GXCmd1u8(const u8 uc) { WGPIPE.uc = uc; }

static inline void GXCmd1u16(const u16 us) { WGPIPE.us = us; }

static inline void GXCmd1u32(const u32 ul) { WGPIPE.ui = ul; }

static inline void GXPosition3f32(const f32 x, const f32 y, const f32 z) {
    WGPIPE.f = x;
    WGPIPE.f = y;
    WGPIPE.f = z;
}

static inline void GXPosition3s16(const s16 x, const s16 y, const s16 z) {
    WGPIPE.s = x;
    WGPIPE.s = y;
    WGPIPE.s = z;
}

static inline void GXPosition2s16(const s16 x, const s16 y) {
    WGPIPE.s = x;
    WGPIPE.s = y;
}

static inline void GXPosition1x16(const u16 us) { WGPIPE.us = us; }

static inline void GXPosition1x8(const u8 uc) { WGPIPE.uc = uc; }

static inline void GXNormal3s8(const s8 x, const s8 y, const s8 z) {
    WGPIPE.sc = x;
    WGPIPE.sc = y;
    WGPIPE.sc = z;
}

static inline void GXNormal1x16(const u16 us) { WGPIPE.us = us; }

static inline void GXNormal1x8(const u8 uc) { WGPIPE.uc = uc; }

static inline void GXColor4u8(const u8 r, const u8 g, const u8 b, const u8 a) {
    WGPIPE.uc = r;
    WGPIPE.uc = g;
    WGPIPE.uc = b;
    WGPIPE.uc = a;
}

static inline void GXColor1u32(const u32 color) { WGPIPE.ui = color; }

static inline void GXColor1x16(const u16 us) { WGPIPE.us = us; }

static inline void GXColor1x8(const u8 uc) { WGPIPE.uc = uc; }

static inline void GXTexCoord2f32(const f32 x, const f32 y) {
    WGPIPE.f = x;
    WGPIPE.f = y;
}

static inline void GXTexCoord2s16(const s16 x, const s16 y) {
    WGPIPE.s = x;
    WGPIPE.s = y;
}

static inline void GXTexCoord2u16(const u16 x, const u16 y) {
    WGPIPE.us = x;
    WGPIPE.us = y;
}

static inline void GXTexCoord1x16(const u16 us) { WGPIPE.us = us; }

static inline void GXTexCoord1x8(const u8 uc) { WGPIPE.uc = uc; }

#ifdef __cplusplus
}
#endif
#endif
