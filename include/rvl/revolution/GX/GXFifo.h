#ifndef RVL_SDK_GX_FIFO_H
#define RVL_SDK_GX_FIFO_H
#include <revolution/GX/GXInternal.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

GX_DECL_PUBLIC_STRUCT(GXFifoObj, 128);

typedef void (*GXBreakPtCallback)(void);

GXBool GXGetCPUFifo(GXFifoObj* fifo);
void GXGetFifoPtrs(const GXFifoObj* fifo, void** readPtr, void** writePtr);
void GXGetFifoLimits(const GXFifoObj* fifo, u32* hiWatermark, u32* loWatermark);
GXBreakPtCallback GXSetBreakPtCallback(GXBreakPtCallback callback);
void GXEnableBreakPt(void* breakPt);
void GXDisableBreakPt(void);

#ifdef __cplusplus
}
#endif
#endif
