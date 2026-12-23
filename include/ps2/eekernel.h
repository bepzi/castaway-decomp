#ifndef PS2_EEKERNEL_H
#define PS2_EEKERNEL_H

#ifdef __cplusplus
extern "C" {
#endif

#define THS_RUN 0x01
#define THS_READY 0x02
#define THS_WAIT 0x04
#define THS_SUSPEND 0x08
#define THS_WAITSUSPEND 0x0c
#define THS_DORMANT 0x10

#define WRITEBACK_DCACHE 0

#define INTC_VBLANK_S 2
#define DMAC_VIF1 1
#define DMAC_GIF 2

#define ExitHandler() __asm__ __volatile__("sync.l\n\tei")

struct ThreadParam {
    int status;
    void (*entry)(void*);
    void* stack;
    int stackSize;
    void* gpReg;
    int initPriority;
    int currentPriority;
    unsigned int attr;
    unsigned int option;
    int waitType;
    int waitId;
    int wakeupCount;
};

struct SemaParam {
    int currentCount;
    int maxCount;
    int initCount;
    int numWaitThreads;
    unsigned int attr;
    unsigned int option;
};

int DIntr(void);
int EIntr(void);

int AddIntcHandler2(int cause, int (*handler)(int cause, void* arg, void* addr), int next, void* arg);
int RemoveIntcHandler(int cause, int id);
int EnableIntc(int cause);
int DisableIntc(int cause);
int AddDmacHandler2(int channel, int (*handler)(int channel, void* arg, void* addr), int next, void* arg);
int RemoveDmacHandler(int channel, int id);
int EnableDmac(int channel);
int DisableDmac(int channel);

int CreateThread(struct ThreadParam*);
int DeleteThread(int);
int StartThread(int, void* arg);
int ExitDeleteThread(void);
int TerminateThread(int);
int ChangeThreadPriority(int, int priority);
int GetThreadId(void);
int ReferThreadStatus(int, struct ThreadParam*);
int SleepThread(void);
int WakeupThread(int);
int SuspendThread(int);
int ResumeThread(int);

int CreateSema(struct SemaParam*);
int DeleteSema(int);
int SignalSema(int);
int iSignalSema(int);
int WaitSema(int);

int DelayThread(unsigned int usec);

void FlushCache(int operation);
void SyncDCache(void* start, void* end);
long GetTimerSystemTime(void);

void LoadExecPS2(const char* filename, int num_args, char* args[]);

void scePrintf(const char*, ...);

#ifdef __cplusplus
}
#endif

#endif
