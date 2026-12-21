#ifndef RVL_SDK_GX_INIT_H
#define RVL_SDK_GX_INIT_H
#include <revolution/GX/GXFifo.h>
#include <revolution/GX/GXInternal.h>
#include <revolution/GX/GXTypes.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

GXFifoObj* GXInit(void* base, u32 size);

#ifdef __cplusplus
}
#endif
#endif
