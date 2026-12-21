#ifndef RVL_SDK_GX_PERF_H
#define RVL_SDK_GX_PERF_H
#include <revolution/GX/GXHardware.h>
#include <revolution/GX/GXInit.h>
#include <revolution/GX/GXTypes.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

void GXSetGPMetric(u32 perf0, u32 perf1);
void GXClearGPMetric(void);

#ifdef __cplusplus
}
#endif
#endif
