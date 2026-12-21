#ifndef RVL_SDK_AX_H
#define RVL_SDK_AX_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#include <revolution/AX/AXCL.h>
#include <revolution/AX/AXOut.h>
#include <revolution/AX/AXSPB.h>
#include <revolution/AX/AXVPB.h>

void AXInit(void);
void AXQuit(void);

#ifdef __cplusplus
}
#endif
#endif
