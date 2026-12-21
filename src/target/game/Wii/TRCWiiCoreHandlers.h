#ifndef TARGET_GAME_WII_TRCWIICOREHANDLERS_H
#define TARGET_GAME_WII_TRCWIICOREHANDLERS_H

struct TRCWiiInit
{
    TRCWiiInit() : pAllocAlignFunc(NULL), pAllocFunc(NULL), pFreeFunc(NULL) {}

    void* (*pAllocAlignFunc)(char*, int, int);
    void* (*pAllocFunc)(char*, int);
    unsigned char (*pFreeFunc)(void*);
};

#endif
