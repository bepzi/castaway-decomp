#ifndef TARGET_GAME_SIMULATOR_QDATA_RESDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_RESDATA_H

#include "common/base/core/e_vector.h"

struct ObjAnimDef;
struct ObjLightDef;

struct ResData
{
    VECTOR<ObjAnimDef> objectStates;
    bool bLoadOnStartup;
    bool bIsWallObj;
    bool bIsCounter;
    bool bIsSink;
    bool bIsSwimPool;
    bool bIsMtModelMtObj;
    bool bShadowCaster;
    bool bConstantUpdate;
    bool bLightSource;
    bool bDynamicLight;
    unsigned int uMemoryCost;
    unsigned int uPerformanceCost;
    unsigned int datasetID_unused;
    unsigned int eorQueueShaderID;
    unsigned int eorcharacterID;
    unsigned int eShadowId;
    float fVertTrans;
    float fXScale;
    float fYScale;
    ObjLightDef* pLightDef;
};

#endif
