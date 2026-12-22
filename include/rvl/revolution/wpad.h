#ifndef RVL_SDK_WPAD_H
#define RVL_SDK_WPAD_H
#include <revolution/FS/fs.h>
#include <revolution/NAND.h>
#include <revolution/OS.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

#define WPAD_CHAN0 0
#define WPAD_CHAN1 1
#define WPAD_CHAN2 2
#define WPAD_CHAN3 3

#define WPAD_MOTOR_STOP 0
#define WPAD_MOTOR_RUMBLE 1

#define WPAD_ERR_NONE 0
#define WPAD_ERR_NO_CONTROLLER (-1)
#define WPAD_ERR_BUSY (-2)
#define WPAD_ERR_TRANSFER (-3)

#define WPAD_DEV_CORE 0
#define WPAD_DEV_FREESTYLE 1
#define WPAD_DEV_CLASSIC 2
#define WPAD_DEV_NOT_FOUND 253

typedef void* (*WPADAlloc)(u32 size);
typedef u8 (*WPADFree)(void* ptr);
void WPADRegisterAllocator(WPADAlloc alloc, WPADFree freeFunc);
s32 WPADProbe(s32 chan, u32* type);
void WPADControlMotor(s32 chan, u32 command);
void WPADDisconnect(s32 chan);

typedef struct WPADInfo {
    int dpd;
    int speaker;
    int attach;
    int lowBat;
    int nearempty;
    unsigned char battery;
    unsigned char led;
    unsigned char protocol;
    unsigned char firmware;
} WPADInfo;
long WPADGetInfoAsync(long chan, WPADInfo* info, void (*callback)(long, long));

#ifdef __cplusplus
}
#endif
#endif
