#ifndef PS2_EEKERNEL_H
#define PS2_EEKERNEL_H

#ifdef __cplusplus
extern "C" {
#endif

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

int GetThreadId(void);

int CreateSema(struct SemaParam*);
int DeleteSema(int);
int SignalSema(int);
int iSignalSema(int);
int WaitSema(int);

int DelayThread(unsigned int usec);

#ifdef __cplusplus
}
#endif

#endif
