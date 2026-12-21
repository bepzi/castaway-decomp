#ifndef COMMON_ENGINE_CORE_E_ORDERTABLEDATA_H
#define COMMON_ENGINE_CORE_E_ORDERTABLEDATA_H

#include "common/engine/graphics/e_rc_enums.h"

class EInstance;
struct ELevelDrawData;
struct ELights;
class EMat4;
class EVec3;

enum EOrderTableFlag
{
    E_OTD_FUR_CARDS = 1 << 1,
    E_OTD_DIRECT_CALLBACK = 1 << 2
};

class EOrderTableData
{
public:
    EOrderTableData()
    {
        pNext = NULL;
        sortMode = E_SHADER_SORT_DEFAULT;
        sortOffset = 0;
        sortOrderValue1 = 0.0f;
        sortOrderValue2 = 0.0f;
        pvPos = NULL;
        pmOrient = NULL;
        pLights = NULL;
        pInstance = NULL;
        instanceAlpha = 1.0f;
        pfnCallback = NULL;
        callbackParam1 = 0;
        callbackParam2 = 0;
        callbackParam3 = 0;
        m_flags = 0;
    }
    void SetDefaults()
    {
        sortMode = E_SHADER_SORT_DEFAULT;
        sortOffset = 0;
        pvPos = NULL;
        pmOrient = NULL;
        pLights = NULL;
        pInstance = NULL;
        instanceAlpha = 1.0f;
        pfnCallback = NULL;
        callbackParam1 = 0;
        callbackParam2 = 0;
        callbackParam3 = 0;
        m_flags = 0;
    }

    EOrderTableData* pNext;
    int sortMode;
    int sortOffset;
    float sortOrderValue1;
    float sortOrderValue2;
    const EVec3* pvPos;
    const EMat4* pmOrient;
    ELights* pLights;
    EInstance* pInstance;
    float instanceAlpha;
    void (*pfnCallback)(ELevelDrawData&, EOrderTableData*);
    unsigned int callbackParam1;
    unsigned int callbackParam2;
    unsigned int callbackParam3;
    unsigned int m_flags;
};

#endif
