#ifndef TARGET_GAME_APTAUXPCEORGL_H
#define TARGET_GAME_APTAUXPCEORGL_H

#include "target/game/simulator/core/queue.h"
#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "target/external/apt/source/Apt/AptUserFunctions.h"

struct AptAuxGeoInfo;
struct AptSavedInputRecord;
class AptViewer;
class ERC;
class ERFont;
class EVec2;
class FlashBigFile;
class UIObjectBase;
struct psystem;

enum AptAuxCharacterType
{
    AptAuxCharacterType_None = 0,
    AptAuxCharacterType_Geometry = 1,
    AptAuxCharacterType_Texture = 2
};

struct AptAuxIDToChar
{
    AptAuxIDToChar() : eType(AptAuxCharacterType_None), pData(NULL) {}
    AptAuxIDToChar(AptAuxCharacterType type, void* data) : eType(type), pData(data) {}
    AptAuxCharacterType GetType() const { return eType; }

    void* GetData() { return pData; }

private:
    AptAuxCharacterType eType;
    void* pData;
};

struct AptAuxLayerInfo
{
    AptAuxLayerInfo()
    {
        bInUse = 0;
        pGEOData = NULL;
        pMainData = NULL;
        pBigData = NULL;
    }

    int bInUse;
    FlashBigFile* pBigData;
    AptAuxGeoInfo* pGEOData;
    eastl::vector<AptAuxIDToChar, eastl::allocator> aIDToChar;
    void* pMainData;
};

struct LoadParams;
class EString;

struct LoadingFlashItems
{
    LoadParams* pLP;
    int nId;
    EString* szBaseFilename;
};

extern Queue<LoadingFlashItems, 256> loadingQueue;

bool GetAptAuxAsyncFlashLoadQueueEmpty();
void SetAptAuxAsyncFlashLoadQueueEmpty(bool aptAuxAsyncFlashLoadQueueEmpty);
bool debugLoadSavedInputs(const char* szName);
void debugToggleLoopSavedInputs();
void* SimsAptMalloc(size_t nSize);
void SimsAptFreeFunc(void* p);
void debugSetScreenGrabPending(const char*);
void debugAddSavedInput(AptSavedInputRecord*, int);
void AptAuxPCEorGL_VertexMatrixId();
void Debug_DrawTextBox(ERC* prc, EVec2& tl, EVec2& br, int which);
void drawStringEor(void* string, AptMaskRenderOperation);
bool AptAuxIsFlashLoaded(const LoadingFlashItems& item);
void AptAuxCheckFlashLoadingForBeingDone();
void AptAuxPCEorGL_FinishAsyncLoads();
void AptAuxPCEorGL_FreeConstantTable(void*);
void AptAuxPCEorGL_FreeAnimation(void* pUserHandle);
void AptAuxPCEorGL_TimerInit();
class AptAuxFontList;
void AptAuxPCEorGL_Initialize(int nWidth, int nHeight, AptAuxFontList* pFonts);
void AptAuxPCEorGL_TimerStartFrame();
unsigned int AptAuxPCEorGL_TimerGetTicks();
void AptAuxPCEorGL_Shutdown();
void AptAuxPCEorGL_SetRC(ERC* prc);
void AptAuxPCEorGL_SetFont(ERFont* pFont);
UIObjectBase* AptAuxPCEorGL_SetUiObject(UIObjectBase* uiObject);
bool AptAuxPCEorGL_RemoveUiObject(const UIObjectBase* uiObject);
void AptAuxPCEorGL_WaitOn(const char* szFile);
bool AptAuxPCEorGL_LoadFile(const char* szName);
void AptAuxPCEorGL_Update(unsigned int nDeltaTime);
void AptAuxPCEorGL_Render();
void AptAuxPCEorGL_FlushInputQueue();
void UCS2ToUTF8(unsigned short* pSrc, int nLen, char* pDst);
void UTF8ToUCS2(char* szSrc, int nLen, unsigned short* pDst);
extern int iUseStencil;
extern int iUseStencilCCR;
extern int _clampAptColorsAt128;
extern AptViewer* _gpAptViewer;

#endif
