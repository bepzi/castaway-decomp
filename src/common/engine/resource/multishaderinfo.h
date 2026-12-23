#ifndef COMMON_ENGINE_RESOURCE_MULTISHADERINFO_H
#define COMMON_ENGINE_RESOURCE_MULTISHADERINFO_H

#include "common/engine/manager/e_shaderman.h"

enum TMultiShaderDef
{
    kBadShader = -1,
    kWeather = 0,
    kTimeOfDay = 1,
    kObjectSpecific = 2,

    kTypeCount
};

struct MultiShaderInfo
{
    TMultiShaderDef type;
    float blendInDuration;
    unsigned char shaderCount;
    unsigned char* shaderStateIdxList;
    unsigned int* shaderIdList;

    MultiShaderInfo()
        : type(kBadShader), blendInDuration(0.0f), shaderCount(0), shaderStateIdxList(NULL), shaderIdList(NULL)
    {
    }
    ~MultiShaderInfo() { Deallocate(); }

    void Allocate()
    {
        Deallocate();
        if (shaderCount)
        {
            shaderStateIdxList = (unsigned char*)_shaderman.Alloc(shaderCount, 8);
            shaderIdList = (unsigned int*)_shaderman.Alloc(shaderCount * sizeof(*shaderIdList), 8);
        }
    }

    void Deallocate()
    {
        if (shaderStateIdxList)
        {
            _shaderman.Free(shaderStateIdxList);
            shaderStateIdxList = NULL;
        }
        if (shaderIdList)
        {
            _shaderman.Free(shaderIdList);
            shaderIdList = NULL;
        }
    }
};

#endif
