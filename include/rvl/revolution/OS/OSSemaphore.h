#ifndef RVL_SDK_OS_SEMAPHORE_H
#define RVL_SDK_OS_SEMAPHORE_H

#include <revolution/OS.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OSSemaphore {
    volatile s32 count;
    OSThreadQueue queue;
} OSSemaphore;

void OSInitSemaphore(OSSemaphore* semaphore, s32 count);
s32 OSWaitSemaphore(OSSemaphore* semaphore);
s32 OSTryWaitSemaphore(OSSemaphore* semaphore);
s32 OSSignalSemaphore(OSSemaphore* semaphore);

#ifdef __cplusplus
}
#endif

#endif
