#ifndef TARGET_EXTERNAL_APT_SOURCE_APT_APTUSERFUNCTIONS_H
#define TARGET_EXTERNAL_APT_SOURCE_APT_APTUSERFUNCTIONS_H

#include "target/external/apt/include/apt/AptSharedPtr.h"
#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/game/aptauxpceorgl.h"

struct AptAllocateStringParameters;
struct AptCXForm;
struct AptFile;
struct AptMatrix;
struct AptSavedInputRecord;
struct AptSysClock;
class AptValue;

struct AptUserFunctions
{
    AptUserFunctions();

    void* (*pfnMemAlloc)(size_t);
    void (*pfnMemFree)(void*);
    void (*pfnMemFreeSize)(void*, size_t);
    void (*pfnAssertFail)(char*, char*, unsigned int);
    void (*pfnSetBackgroundColour)(unsigned int);
    void (*pfnDebugPrint)(char*, ...);
    void (*pfnDebugAddSavedInput)(AptSavedInputRecord*, int);
    void (*pfnDebugSetScreenGrabPending)(char*);
    void (*pfnLoadAnimation)(char*, AptSharedPtr<AptFile>);
    void (*pfnFreeAnimation)(void*);
    void (*pfnFreeConstantTable)(void*);
    void (*pfnLoadAnimationCompleted)(char*, char*);
    void (*pfnCommand)(char*, char*);
    AptValue* (*pfnLoadVariables)(char*);
    AptValue* (*pfnLoadVariablesNULL)(void);
    void (*pfnSetExternVariable)(char*, char*);
    AptValue* (*pfnGetExternVariable)(char*);
    void (*pfnSendVariables)(char*, char*, char*, char*, int);
    void* (*pfnAllocateString)(AptAllocateStringParameters*);
    void (*pfnDeallocateString)(void*, unsigned int);
    void (*pfnDrawString)(void*, AptMaskRenderOperation);
    void* (*pfnLoadSound)(void*, int, char*);
    void (*pfnFreeSound)(void*);
    void (*pfnStartSound)(void*, char*);
    void (*pfnStartSoundStream)(void*, int);
    void* (*pfnLoadTexture)(void*, int);
    void (*pfnFreeTexture)(void*);
    void (*pfnBindTexture)(void*, int, void*);
    void* (*pfnLoadRenderingUnit)(void*, int);
    void (*pfnFreeRenderingUnit)(void*);
    void (*pfnSetVertexMatrix)(AptMatrix*);
    void (*pfnSetColourTransform)(AptCXForm*);
    void (*pfnDrawRenderingUnit)(void*, AptMaskRenderOperation);
    void (*pfnCustomControlRender)(char*, char*, void*, char*);
    bool (*pfnCustomControlUpdate)(void*);
    int (*pfnPointHitTest)(float, float, void*);
    void (*pfnGetRealTimeClock)(AptSysClock*, unsigned char);
    int (*pfnGetBytesTotal)(char*, AptGetBytesEnum);
    int (*pfnGetBytesLoaded)(char*, AptGetBytesEnum);
    void (*pfnUninitializedVarAccess)(char*);
    float (*pfnGetStageHeight)(void);
    float (*pfnGetStageWidth)(void);
    void (*pfnCustomSavedInputHandler)(void*, unsigned int);
};

extern AptUserFunctions gAptFuncs;

#endif
