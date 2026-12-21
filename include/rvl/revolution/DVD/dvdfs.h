#ifndef RVL_SDK_DVD_FS_H
#define RVL_SDK_DVD_FS_H
#include <revolution/DVD/dvd.h>
#include <revolution/OS/OSThread.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef struct DVDFileInfo DVDFileInfo;

typedef void (*DVDCallback)(s32 result, DVDFileInfo* fileInfo);

struct DVDFileInfo {
    DVDCommandBlock cb;
    u32 startAddr;
    u32 length;
    DVDCallback callback;
};

BOOL DVDOpen(const char* fileName, DVDFileInfo* fileInfo);
BOOL DVDClose(DVDFileInfo* fileInfo);
BOOL DVDReadAsyncPrio(DVDFileInfo* fileInfo, void* addr, s32 length,
                      s32 offset, DVDCallback callback, s32 priority);
s32 DVDReadPrio(DVDFileInfo* fileInfo, void* addr, s32 length, s32 offset,
                s32 priority);

#ifdef __cplusplus
}
#endif
#endif
