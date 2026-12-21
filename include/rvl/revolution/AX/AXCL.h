#ifndef RVL_SDK_AX_CL_H
#define RVL_SDK_AX_CL_H
#include <revolution/AX/AXVPB.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define AX_MODE_DPL2 2

void AXSetMode(u32 mode);

#ifdef __cplusplus
}
#endif
#endif
