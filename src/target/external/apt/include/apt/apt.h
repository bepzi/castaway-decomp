#ifndef TARGET_EXTERNAL_APT_INCLUDE_APT_APT_H
#define TARGET_EXTERNAL_APT_INCLUDE_APT_APT_H

#include <stddef.h>
#include "target/external/apt/source/Apt/_Apt_enums.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"

struct AptInitParmsT
{
    AptInitParmsT()
        : iButtonSetSize(512)
        , iInputSetSize(512)
        , iListenerSetSize(64)
        , iActionPoolSize(256)
        , iMaxIntervalFunctions(64)
        , iMaxButtonInstances(256)
        , iMaxNewMovieClipsPerFrame(384)
        , iMaxQueuedInputs(64)
        , iStackSize(384)
        , iCallStackDepth(32)
        , iDeferedVectorSize(256)
        , iStringPoolSize(1024)
        , iRegArraySize(128)
        , iZombieVectorSize(64)
        , bDefaultMouseWheelFlag(false)
        , bPrintZombieDump(false)
    {
    }

    int iButtonSetSize;
    int iInputSetSize;
    int iListenerSetSize;
    int iActionPoolSize;
    int iMaxIntervalFunctions;
    int iMaxButtonInstances;
    int iMaxNewMovieClipsPerFrame;
    int iMaxQueuedInputs;
    int iStackSize;
    int iCallStackDepth;
    int iDeferedVectorSize;
    int iStringPoolSize;
    int iRegArraySize;
    int iZombieVectorSize;
    bool bDefaultMouseWheelFlag;
    bool bPrintZombieDump;
};

class AptExtObject;
class AptValue;
struct AptFile;
struct AptSavedInputRecord;
class IAptXmlImpl;
void AptInitialize(const AptInitParmsT* pAptInitParms, bool bEnableDebugger);
bool AptReset();
void AptSetXMLImplementor(IAptXmlImpl* pImpl);

void AptSetValidFocusButton();
void AptLoadAnimation(const char* szBaseName, const char* szTarget);
void AptPreloadAnimation(const char* szBaseName);
void AptCancelPreloadedAnimation(const char* szBaseName);
AptValue* AptFindAnimation(const char* szTarget);
void AptUpdate(unsigned int nDeltaTime);
void AptFlushInputQueue();
void AptShutdown(int bQuiet);
void AptAddToInputQueue(AptInputType eInput, AptInputState eState, AptInputController eController);
void AptRender();
void AptGetAnimationSize(int* pnWidth, int* pnHeight);
void AptCallFunction(const char* szName, char* szReturnValue, const char* szObject, int nNumParams, ...);
bool AptIsFunctionDefined(const char* szName);
void AptClearButtonInstances();
void AptResetTime();
void AptSetInternalVariable(const char* szName, const char* szValue);
void AptGetInternalVariable(const char* szName, char* szValue);
void AptUnRegisterExtension(AptExtObject* pExtension);
void AptUnRegisterExtension(const char* szName);
char* AptValueToString(const AptValue* pValue, char* szValue);
int AptValueToInteger(const AptValue* pValue);
float AptValueToFloat(const AptValue* pValue);
bool AptValueToBool(const AptValue* pValue);
void AptCompleteAnimationAsyncLoad(AptSharedPtr<AptFile> f, void* pData, void* pConstTable, void* pUserData);
void AptEnableGarbageCollection(bool bEnable);
void AptPartialGarbageCollection();
void AptAllocatorInitialize(size_t, size_t, size_t, size_t);
void AptAllocatorShutdown();
bool AptDebugAddSavedInput(const void* pData, int nSize);
void AptDebugPlaySavedInputs(AptSavedInputRecord* pSavedInputs, int nSize);
void AptDebugSetLoopSavedInputs(bool bLoop);

#endif
