#ifndef RVL_SDK_GX_INTERNAL_H
#define RVL_SDK_GX_INTERNAL_H
#include <revolution/GX/GXTypes.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

/**
 * GX internal structures.
 *
 * Wouldn't be necessary if the public ones didn't include padding; but they do,
 * so there has to be different structure definitions.
 *
 * These internal structures are implemented like the RFL ones since we don't
 * have DWARF info for most GX structures.
 */

/**
 * Declare a public structure from the corresponding internal structure.
 * (Implementation size is included to require that such a structure already
 * exists.)
 */
#define GX_DECL_PUBLIC_STRUCT(name, size)                                      \
    typedef struct _##name {                                                   \
        u32 dummy[((size) - sizeof(name##Impl) + sizeof(name##Impl)) / 4];     \
    } name;

typedef struct _GXFifoObjImpl {
    u8* base;
    u8* end;
    u32 size;
    u32 hiWatermark;
    u32 loWatermark;
    u8* readPtr;
    u8* writePtr;
    s32 count;
    u8 wrap;
    u8 isCPUFifo;
    u8 isGPFifo;
} GXFifoObjImpl;

typedef struct _GXLightObjImpl {
    u32 reserved[3];
    GXColor color;
    f32 aa;
    f32 ab;
    f32 ac;
    f32 ka;
    f32 kb;
    f32 kc;
    f32 posX;
    f32 posY;
    f32 posZ;
    f32 dirX;
    f32 dirY;
    f32 dirZ;
} GXLightObjImpl;

typedef struct _GXTexObjImpl {
    u32 mode0;
    u32 mode1;
    u32 image0;
    u32 image3;
    void* userData;
    u32 format;
    u32 tlutName;
    u16 loadCount;
    u8 loadFmt;
    u8 flags;
} GXTexObjImpl;

typedef struct _GXTlutObjImpl {
    u32 tlut;
    u32 loadTlut0;
    u16 numEntries;
} GXTlutObjImpl;

GX_DECL_PUBLIC_STRUCT(GXTexObj, 32);
GX_DECL_PUBLIC_STRUCT(GXTlutObj, 12);

#ifdef __cplusplus
}
#endif
#endif
