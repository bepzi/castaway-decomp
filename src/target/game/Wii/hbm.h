#ifndef TARGET_GAME_WII_HBM_H
#define TARGET_GAME_WII_HBM_H

#include "target/game/Wii/vec2.h"
#include <revolution/MEM/mem_allocator.h>
#include "target/game/Wii/kpadstatus.h"

enum HBMSelectBtnNum
{
    HBM_SELECT_NULL = -1,
    HBM_SELECT_HOMEBTN = 0,
    HBM_SELECT_BTN1 = 1,
    HBM_SELECT_BTN2 = 2,
    HBM_SELECT_BTN3 = 3,
    HBM_SELECT_BTN4 = 4,

    HBM_SELECT_MAX
};

struct HBMKPadData
{
    KPADStatus* kpad;
    Vec2 pos;
    unsigned long use_devtype;
};

struct HBMControllerData
{ HBMKPadData wiiCon[4]; };

struct HBMDataInfo
{
    void* layoutBuf;
    void* spkSeBuf;
    void* msgBuf;
    void* configBuf;
    void* mem;
    int (*sound_callback)(int, int);
    int backFlag;
    int region;
    int cursor;
    int messageFlag;
    unsigned long configBufSize;
    unsigned long memSize;
    float frameDelta;
    Vec2 adjust;
    MEMAllocator* pAllocator;
};

extern "C" void HBMCreate(const HBMDataInfo*);
extern "C" void HBMDelete(void);
extern "C" void HBMInit(void);
extern "C" int HBMCalc(const HBMControllerData*);
extern "C" void HBMDraw(void);
extern "C" int HBMGetSelectBtnNum(void);
extern "C" void HBMSetAdjustFlag(int);
extern "C" void HBMCreateDvdSound(const char*, void*, unsigned long);
extern "C" void HBMUpdateSound(void);

#endif
