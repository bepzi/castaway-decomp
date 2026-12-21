#ifndef RVL_SDK_DVD_H
#define RVL_SDK_DVD_H
#include <revolution/types.h>
#ifdef __cplusplus
extern "C" {
#endif

// Forward declarations
typedef struct OSAlarm;

typedef enum {
    DVD_STATE_FATAL_ERROR = -1,
    DVD_STATE_END = 0,
    DVD_STATE_BUSY = 1,
    DVD_STATE_WAITING = 2,
    DVD_STATE_COVER_CLOSED = 3,
    DVD_STATE_NO_DISK = 4,
    DVD_STATE_COVER_OPEN = 5,
    DVD_STATE_WRONG_DISK = 6,
    DVD_STATE_STOP_MOTOR_FAILED = 7,
    DVD_STATE_PAUSING = 8,
    DVD_STATE_CANCELED = 10,
    DVD_STATE_RETRY = 11,
    DVD_STATE_MOTOR_STOPPED = 12,
} DVDState;

typedef struct DVDCommandBlock DVDCommandBlock;

typedef void (*DVDCBCallback)(s32 result, DVDCommandBlock* block);

struct DVDCommandBlock {
    DVDCommandBlock* next;
    DVDCommandBlock* prev;
    u32 command;
    s32 state;
    u32 offset;
    u32 length;
    void* addr;
    u32 currTransferSize;
    u32 transferredSize;
    struct DVDDiskID* id;
    DVDCBCallback callback;
    void* userData;
};

void DVDInit(void);
s32 DVDGetDriveStatus(void);

s32 DVDCancel(DVDCommandBlock* block);
s32 DVDGetCommandBlockStatus(volatile DVDCommandBlock* block);

#ifdef __cplusplus
}
#endif
#endif
