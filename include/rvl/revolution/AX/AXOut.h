#ifndef RVL_SDK_AX_OUT_H
#define RVL_SDK_AX_OUT_H
#include <revolution/AX/AXVPB.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef void (*AXUserCallback)(void);

AXUserCallback AXRegisterCallback(AXUserCallback callback);

#ifdef __cplusplus
}
#endif
#endif
