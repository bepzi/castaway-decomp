#ifndef RVL_SDK_GD_BASE_H
#define RVL_SDK_GD_BASE_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct _GDLObj {
    u8* start;
    u32 length;
    u8* ptr;
    u8* top;
} GDLObj;

extern GDLObj* __GDCurrentDL;

void GDInitGDLObj(GDLObj* dl, void* start, u32 length);
void GDFlushCurrToMem(void);
void GDPadCurr32(void);
void GDOverflowed(void);

static inline void GDSetCurrent(GDLObj* dl) { __GDCurrentDL = dl; }
static inline GDLObj* GDGetCurrent(void) { return __GDCurrentDL; }

static inline void GDOverflowCheck(u32 size) {
    if (__GDCurrentDL->ptr + size > __GDCurrentDL->top) {
        GDOverflowed();
    }
}

static inline void __GDWrite(u8 data) { *__GDCurrentDL->ptr++ = data; }

static inline void GDWrite_u8(u8 data) {
    GDOverflowCheck(sizeof(u8));
    __GDWrite(data);
}

static inline void GDWrite_u16(u16 data) {
    GDOverflowCheck(sizeof(u16));
    __GDWrite((u8)(data >> 8));
    __GDWrite((u8)(data & 0xFF));
}

// GDGeometry.h: begins a primitive (command byte, then the vertex count).
static inline void GDBegin(u8 prim, u8 vtxfmt, u16 nverts) {
    GDWrite_u8(vtxfmt | prim);
    GDWrite_u16(nverts);
}

#ifdef __cplusplus
}
#endif
#endif
