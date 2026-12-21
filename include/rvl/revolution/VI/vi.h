#ifndef RVL_SDK_VI_H
#define RVL_SDK_VI_H
#include <revolution/GX.h>
#include <revolution/types.h>
#include <revolution/VI/vitypes.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    VI_TV_FMT_NTSC,
    VI_TV_FMT_PAL,
    VI_TV_FMT_MPAL,
    VI_TV_FMT_DEBUG,
    VI_TV_FMT_DEBUG_PAL,
    VI_TV_FMT_EURGB60,
    VI_TV_FMT_6,
    VI_TV_FMT_7,
    VI_TV_FMT_8,
} VITvFormat;

typedef enum VIScanMode {
    VI_SCAN_MODE_INT,
    VI_SCAN_MODE_NON_INT,
    VI_SCAN_MODE_PROG,
    VI_SCAN_MODE_3D,
} VIScanMode;

typedef void (*VIRetraceCallback)(u32 retraceCount);

VIRetraceCallback VISetPreRetraceCallback(VIRetraceCallback callback);
VIRetraceCallback VISetPostRetraceCallback(VIRetraceCallback callback);

void VIInit(void);
void VIWaitForRetrace(void);

void VIConfigure(const GXRenderModeObj* rmo);
void VIFlush(void);
void VISetNextFrameBuffer(void* fb);

void VISetBlack(BOOL black);

typedef enum _VITimeToDIM {
    VI_DM_DEFAULT = 0,
    VI_DM_10M = 1,
    VI_DM_15M = 2
} VITimeToDIM;
VITimeToDIM VISetTimeToDimming(VITimeToDIM type);

VITvFormat VIGetTvFormat(void);
VIScanMode VIGetScanMode(void);

u32 VIGetNextField(void);

#ifdef __cplusplus
}
#endif
#endif
