#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTUSERFUNCTIONS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTUSERFUNCTIONS_H

#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/AptDisplayList_enums.h"

struct AptAllocateStringParameters;
struct AptCXForm;
struct AptFile;
struct AptMatrix;
struct AptSavedInputRecord;
struct AptSysClock;
class AptValue;

enum AptGetBytesEnum
{
    AptGetBytesEnum_MovieClip = 0,
    AptGetBytesEnum_Sound = 1,
    AptGetBytesEnum_XML = 2,
    AptGetBytesEnum_LoadVars = 3
};

struct AptUserFunctions
{
    AptUserFunctions();
    void ClearSavedInputFunctions();

    void* (*pfnMemAlloc)(size_t);
    void (*pfnMemFree)(void*);
    void (*pfnMemFreeSize)(void*, size_t);
    void (*pfnAssertFail)(const char*, const char*, unsigned int);
    void (*pfnSetBackgroundColour)(unsigned int);
    void (*pfnDebugPrint)(const char*, ...);
    void (*pfnDebugAddSavedInput)(AptSavedInputRecord*, int);
    void (*pfnDebugSetScreenGrabPending)(const char*);
    void (*pfnLoadAnimation)(const char*, AptSharedPtr<AptFile>);
    void (*pfnFreeAnimation)(void*);
    void (*pfnFreeConstantTable)(void*);
    void (*pfnLoadAnimationCompleted)(const char*, const char*);
    void (*pfnCommand)(const char*, const char*);
    AptValue* (*pfnLoadVariables)(const char*);
    AptValue* (*pfnLoadVariablesNULL)(void);
    void (*pfnSetExternVariable)(const char*, const char*);
    AptValue* (*pfnGetExternVariable)(const char*);
    void (*pfnSendVariables)(const char*, const char*, const char*, const char*, int);
    void* (*pfnAllocateString)(AptAllocateStringParameters*);
    void (*pfnDeallocateString)(void*, unsigned int);
    void (*pfnDrawString)(void*, AptMaskRenderOperation);
    void* (*pfnLoadSound)(void*, int, const char*);
    void (*pfnFreeSound)(void*);
    void (*pfnStartSound)(void*, const char*);
    void (*pfnStartSoundStream)(void*, int);
    void* (*pfnLoadTexture)(void*, int);
    void (*pfnFreeTexture)(void*);
    void (*pfnBindTexture)(void*, int, void*);
    void* (*pfnLoadRenderingUnit)(void*, int);
    void (*pfnFreeRenderingUnit)(void*);
    void (*pfnSetVertexMatrix)(AptMatrix*);
    void (*pfnSetColourTransform)(AptCXForm*);
    void (*pfnDrawRenderingUnit)(void*, AptMaskRenderOperation);
    void (*pfnCustomControlRender)(char*, char*, void*, const char*);
    bool (*pfnCustomControlUpdate)(void*);
    int (*pfnPointHitTest)(float, float, void*);
    void (*pfnGetRealTimeClock)(AptSysClock*, bool);
    int (*pfnGetBytesTotal)(const char*, AptGetBytesEnum);
    int (*pfnGetBytesLoaded)(const char*, AptGetBytesEnum);
    void (*pfnUninitializedVarAccess)(const char*);
    float (*pfnGetStageHeight)(void);
    float (*pfnGetStageWidth)(void);
    void (*pfnCustomSavedInputHandler)(void*, unsigned int);
};

extern AptUserFunctions gAptFuncs;

#endif
