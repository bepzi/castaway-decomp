#ifndef RVL_SDK_AI_H
#define RVL_SDK_AI_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct OSContext;

typedef void (*AIDMACallback)(void);

AIDMACallback AIRegisterDMACallback(AIDMACallback callback);
void AIInitDMA(void* buffer, u32 length);
void AIStartDMA(void);
u32 AIGetDMAStartAddr(void);
void AIInit(void* stack);

#ifdef __cplusplus
}
#endif
#endif
