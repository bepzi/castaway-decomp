#ifndef TARGET_GAME_LEVEL_PEMITTER_H
#define TARGET_GAME_LEVEL_PEMITTER_H

#include "target/game/level/pmatrix4.h"
#include "target/game/level/pvector4.h"

class ERC;
struct LL;
struct LLNode;
class PVector4;
struct particle;
struct pemitterinfo;
struct psystem;

enum PEmitterFlag
{
    PEMITTER_FLAG_PAUSED = 1 << 0,
    PEMITTER_FLAG_UNKNOWN1 = 1 << 1,
    PEMITTER_FLAG_SUBMIT = 1 << 2,
    PEMITTER_FLAG_DEFERDELETE = 1 << 14,
    PEMITTER_FLAG_MODEL = 1 << 21,
    PEMITTER_FLAG_MODELS = 1 << 25,
    PEMITTER_FLAG_FOREGROUND = 1 << 27
};

struct pemitter
{
    PMatrix4 LcsWcs;
    PVector4 vLocalGravity;
    unsigned int nFlags;
    LL* pLL;
    float fTime;
    float fFracP;
    char sName[28];
    int fDeferDeleteTimer;
    void* pTex;
    float fTurbulanceCtr;
    pemitterinfo* pInfo;
    LLNode* pParentNode;
    void (*pSubmitCB)(particle*, PVector4*, float, float, PVector4*, void*);
    void (*pPreProcessCB)(void*);
    void (*pProcessCB)(void*);
    void (*pCreateCB)(pemitter*, PVector4*, PVector4*);
    void* pCBData;
    void (*pPostDestroyCB)(void*);
    void* pCBPostDestroyData;
    void (*pIntervalCB)(void*);
    void* pCBIntervalData;
    unsigned int iCullStatus;
    psystem* pParentPSystem;
    float fScale;
};

extern int g_nParticleSprites;
extern ERC* g_pRC;
extern PVector4* g_pParticleVectors;

#endif
