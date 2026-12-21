#ifndef RVL_SDK_OS_RESET_H
#define RVL_SDK_OS_RESET_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

void OSShutdownSystem(void);
void OSRestart(u32 resetCode);
void OSReturnToMenu(void);

#ifdef __cplusplus
}
#endif
#endif
