#ifndef TARGET_GAME_SIMULATOR_QDATA_RESDATA_H
#define TARGET_GAME_SIMULATOR_QDATA_RESDATA_H

#include "common/base/core/e_vector.h"

struct ObjAnimDef;
struct ObjLightDef;

struct ResData
{
    VECTOR<ObjAnimDef> objectStates;
    unsigned char bLoadOnStartup;
    unsigned char bIsWallObj;
    unsigned char bIsCounter;
    unsigned char bIsSink;
    unsigned char bIsSwimPool;
    unsigned char bIsMtModelMtObj;
    unsigned char bShadowCaster;
    unsigned char bConstantUpdate;
    unsigned char bLightSource;
    unsigned char bDynamicLight;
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
