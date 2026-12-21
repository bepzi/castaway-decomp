#ifndef RVL_SDK_OS_THREAD_H
#define RVL_SDK_OS_THREAD_H
#include <revolution/OS/OSContext.h>
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

typedef enum { OS_THREAD_DETACHED = (1 << 0) } OSThreadFlag;

typedef struct OSThreadQueue {
    struct OSThread* head;
    struct OSThread* tail;
} OSThreadQueue;

typedef struct OSMutexQueue {
    struct OSMutex* head;
    struct OSMutex* tail;
} OSMutexQueue;
typedef struct OSThreadLink {
    struct OSThread* next;
    struct OSThread* prev;
} OSThreadLink;
typedef struct OSMutexLink {
    struct OSMutex* next;
    struct OSMutex* prev;
} OSMutexLink;

typedef struct OSThread {
    OSContext context;
    u16 state;
    u16 attr;
    s32 suspend;
    s32 priority;
    s32 base;
    void* val;
    OSThreadQueue* queue;
    OSThreadLink link;
    OSThreadQueue queueJoin;
    struct OSMutex* mutex;
    OSMutexQueue queueMutex;
    OSThreadLink linkActive;
    u8* stackBase;
    u32* stackEnd;
    s32 error;
    void* specific[2];
} OSThread;

typedef void* (*OSThreadFunc)(void* arg);

OSThread* OSGetCurrentThread(void);
BOOL OSCreateThread(OSThread* thread, OSThreadFunc func, void* funcArg,
                    void* stackBegin, u32 stackSize, s32 prio, u16 flags);
void OSExitThread(OSThread* thread);
void OSCancelThread(OSThread* thread);
s32 OSResumeThread(OSThread* thread);
s32 OSSuspendThread(OSThread* thread);
BOOL OSSetThreadPriority(OSThread* thread, s32 prio);

#ifdef __cplusplus
}
#endif
#endif
