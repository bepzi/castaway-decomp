#include "target/game/aptauxpceorgl.h"
#include "target/external/apt/source/Apt/AptUserFunctions.h"
#include "target/external/apt/source/Apt/AptValueFactory.h"
#include "target/external/apt/source/Apt/aptmatrix.h"
#include "target/external/apt/source/Apt/Display/aptcxform.h"
#include "common/engine/manager/e_fontman.h"
#include "common/engine/utility/e_clock.h"
#include <string.h>
#include "common/base/core/e_debug.h"
#include "target/game/aptauxunit.h"
#include "target/game/aptauxshape.h"
#include "target/game/aptauxgeoinfo.h"
#include "target/game/aptauxtexremap.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "common/engine/graphics/egevert.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uidb.h"
#include "common/base/core/wcharutil.h"
#include "target/external/apt/source/Apt/aptallocatestringparameters.h"
#include "target/game/ui/targets/structdrawcbparams.h"
#include "target/game/unlockdisplay.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/resource/e_rtexture.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/resource/e_rflash.h"
#include "target/game/simulator/core/queue.h"
#include <EASTL/algorithm.h>
#include "target/game/ui/core/uiuserdrawcb.h"
#include "common/base/core/e_mat4.h"
#include "target/game/ui/core/ui3d.h"
#include "target/game/ui/core/ui2d.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "target/game/aptstring.h"
#include "target/game/ui/core/uicore.h"
#include "common/engine/resource/e_rfont.h"
#include "target/external/apt/include/apt/AptSharedPtr.h"
#include <EASTL/memory.h>
#include <EASTL/internal/generic_iterator.h>
#include "common/engine/graphics/e_rc.h"
#include "common/base/core/e_vec2.h"
#include "target/external/apt/source/Apt/AptDisplayList_enums.h"
#include "target/external/apt/include/apt/apt.h"
#include "common/engine/core/e_app.h"
#include "common/base/core/e_string.h"
#include "common/base/e_standard_heap.h"
#include "common/engine/graphics/psystem.h"
#include "target/game/assets/fonts.h"
#include "common/base/e_standard_macros.h"
#include "target/game/timer.h"

#if defined(EA_PLATFORM_PS2)
#define APT_PLATFORM "PS2"
#elif defined(EA_PLATFORM_REVOLUTION)
#define APT_PLATFORM "GC"
#else
#define APT_PLATFORM "Unknown"
#endif

#if defined(EA_PLATFORM_PS2)
static const float kColorScale = 128.0f;
static const float kTriangleDepth = 30.0f;
static const float kCustomControlDepth = 0.0f;
#else
static const float kColorScale = 255.0f;
static const float kTriangleDepth = 20.0f;
static const float kStencilTriangleDepth = 10.0f;
static const float kCustomControlDepth = 0.5f;
static const float kStencilCustomControlDepth = 0.25f;
#endif

extern structDrawCBparams s_drawCBparams;

static const int kMaxFlashNameLength = 256;
static const int kMaxAllocStringLength = 4096;
static const int kMaxDrawStringLength = 2048;

static const size_t kMaxLevels = 60;
static const int kMaxTextures = 350;
static const int kMaxUiObjects = 1;
static const int kMaxFinishedLoads = 256;
static const unsigned int kTextureNotLoaded = 0xFFFFFFFF;
static const int kTextureSlotFree = -1;
static const int kTextureSlotUsed = 1;

static float colourScale[4];
static float colourTranslate[4];
static EMat4 vertexMatrix;
static bool bAptAuxAsyncFlashLoadQueueEmpty = true;
static AptAuxLayerInfo gLevelInfo[kMaxLevels];
static FILE* savedInputsFile;
static AptSavedInputRecord* gaSavedInputs;
static int gnSavedInputFileSize;

struct LoadParams
{
    char szName[kMaxFlashNameLength];
    AptAuxLayerInfo* pLevel;
    AptSharedPtr<AptFile> pAsyncLoadContext;
    void* pMainData;
    void* pConstTable;
};

static LoadParams* aFinishedLoads[kMaxFinishedLoads];
static int nFinishedLoads = 0;
int nPendingLoads = 0;
static ERC* gPrc;
static EClock* aptClock = NULL;
static UIObjectBase* gpUiObjectList[kMaxUiObjects];
static bool gbFinishedFlashInit = false;
static const char* gszFlashInitFile = NULL;
int iUseStencil = 0;
int iUseStencilCCR = 0;
#if defined(EA_PLATFORM_PS2)
int _clampAptColorsAt128 = 1;
#else
int _clampAptColorsAt128 = 0;
#endif
ERFont* gpFont = NULL;
static EVec2 pWXH[kMaxTextures];
static ERTexture* gpTextures[kMaxTextures];
static EShader* gpShaders[kMaxTextures];
static int gTextureSlots[kMaxTextures];
psystem* g_pTextParticleSystem;
AllocatedString allocStrings[kMaxAllocStrings];
AllocatedString defaultAllocString;

bool GetAptAuxAsyncFlashLoadQueueEmpty() { return bAptAuxAsyncFlashLoadQueueEmpty; }

void SetAptAuxAsyncFlashLoadQueueEmpty(bool aptAuxAsyncFlashLoadQueueEmpty)
{ bAptAuxAsyncFlashLoadQueueEmpty = aptAuxAsyncFlashLoadQueueEmpty; }

static unsigned int GetGameFontID() { return kFont_frankfur; }

bool debugLoadSavedInputs(const char* szName)
{
    char szFilename[64];
    strcpy(szFilename, "flash/");
    strcat(szFilename, szName);

    savedInputsFile = efopen(szFilename, "rb");
    if (!savedInputsFile)
    {
        return false;
    }

    efseek(savedInputsFile, 0, SEEK_END);
    gnSavedInputFileSize = eftell(savedInputsFile);
    efseek(savedInputsFile, 0, SEEK_SET);

    gaSavedInputs = (AptSavedInputRecord*)MainHeap()->MallocWrapper(gnSavedInputFileSize, 0);
    efread(gaSavedInputs, 1, gnSavedInputFileSize, savedInputsFile);
    efclose(savedInputsFile);
    savedInputsFile = NULL;
    return true;
}

void debugToggleLoopSavedInputs()
{
    static bool bLoop;
    bLoop = !bLoop;
    AptDebugSetLoopSavedInputs(bLoop);
}

void* SimsAptMalloc(size_t nSize)
{
    void* ptr = AptHeap()->MallocWrapper(nSize, 0);
    return ptr;
}

void SimsAptFreeFunc(void* p)
{
    if (p)
    {
        AptHeap()->Free(p);
    }
}

static void command(const char*, const char*) {}

enum AptDebugLevel
{
    kAptDebugLevelWarning = 1,
    kAptDebugLevelError = 2,
    kAptDebugLevelFatal = 3,
    kAptDebugLevelBreakpoint = 4,
    kAptDebugLevelDebug = 5,
    kAptDebugLevelVerbose = 6
};

static void setExternVariable(const char* szVariable, const char* szValue)
{
    char szInitMessage[64];
    if (gszFlashInitFile)
    {
        strcpy(szInitMessage, gszFlashInitFile);
        strcat(szInitMessage, "_ready");
        if (strcmp(szInitMessage, szVariable) == 0)
        {
            gbFinishedFlashInit = true;
            gszFlashInitFile = NULL;
            _gpAptViewer->AllowControllerReading(true);
            AptFlushInputQueue();
        }

        return;
    }

    if (szVariable[0] == '_')
    {
        if (strcmp("_debug", szVariable) == 0)
        {
            if (!_globals.Cheats.m_debugEnableFlashDebugMessages)
            {
                return;
            }

            int nLevel;
            bool bAssert = false;
            if (strstr(szValue, "[WARNING]"))
            {
                nLevel = kAptDebugLevelWarning;
            }
            else if (strstr(szValue, "[ERROR]"))
            {
                nLevel = kAptDebugLevelError;
            }
            else if (strstr(szValue, "[FATAL]"))
            {
                nLevel = kAptDebugLevelFatal;
                bAssert = true;
            }
            else if (strstr(szValue, "[BPOINT]"))
            {
                nLevel = kAptDebugLevelBreakpoint;
                bAssert = true;
            }
            else if (strstr(szValue, "[DEBUG]"))
            {
                nLevel = kAptDebugLevelDebug;
            }
            else if (strstr(szValue, "[VERBOSE]"))
            {
                nLevel = kAptDebugLevelVerbose;
            }

            if (bAssert)
            {
                EA_DEBUG_BREAK();
            }

            return;
        }

        if (strcmp("_r", szVariable) == 0)
        {
            _gpAptViewer->AllowControllerReading(true);
            AptFlushInputQueue();
            return;
        }
        if (strcmp("_f", szVariable) == 0)
        {
            AptFlushInputQueue();
            return;
        }
        if (strcmp("_profileStart", szVariable) == 0)
        {
            return;
        }
        if (strcmp("_profileEnd", szVariable) == 0)
        {
            return;
        }
    }

    for (int i = kMaxUiObjects - 1; i >= 0; i--)
    {
        if (gpUiObjectList[i])
        {
            gpUiObjectList[i]->SetVariable(szVariable, szValue);
        }
    }
}

static AptValue* loadVariables(const char*)
{
    const char* szString = "company=E%20A&game=sims&function=loadVariables";
    return AptValueFactory::CreateString(szString);
}

static AptValue* loadVariablesNULL()
{
    const char* szString = "loadVariablesNULL";
    return AptValueFactory::CreateString(szString);
}

static void sendVariables(const char*, const char*, const char*, const char*, int) {}

static int pointHitTest(float, float, void*) { return 0; }

static void getRealTimeClock(AptSysClock*, bool) {}

static int getBytesTotal(const char*, AptGetBytesEnum) { return 0; }

static int getBytesLoaded(const char*, AptGetBytesEnum) { return 0; }

static float getStageWidth() { return SCREEN_WIDTH; }

static float getStageHeight() { return SCREEN_HEIGHT; }

enum AptLanguage
{
    kAptLanguageFrench = 3,
    kAptLanguageGerman = 4,
    kAptLanguageItalian = 5,
    kAptLanguageSpanish = 6,
    kAptLanguageDutch = 7,
    kAptLanguageJapanese = 15,
    kAptLanguageChinese = 18,
    kAptLanguageKorean = 20
};

static AptValue* getExternVariable(const char* szVar)
{
    if (szVar[0] == '_')
    {
        char* szString = NULL;
        if (strcmp("_platform", szVar) == 0)
        {
            szString = (char*)gAptFuncs.pfnMemAlloc(sizeof(APT_PLATFORM));
            Sprintf(szString, APT_PLATFORM);
        }
        else if (strcmp("_build", szVar) == 0)
        {
            szString = (char*)gAptFuncs.pfnMemAlloc(sizeof("release"));
            Sprintf(szString, "release");
        }
        else if (strcmp("_sku", szVar) == 0)
        {
            szString = (char*)gAptFuncs.pfnMemAlloc(sizeof("us"));
            Sprintf(szString, "us");
        }
        else if (strcmp("_lang", szVar) == 0)
        {
            // POTENTIAL RETAIL BUG: the cases are one above ELanguage
            int lang = _quickdataman.GetCurrentLanguage();
            szString = (char*)gAptFuncs.pfnMemAlloc(sizeof("en"));

            switch (lang)
            {
                case kAptLanguageFrench:
                    Sprintf(szString, "fr");
                    break;
                case kAptLanguageGerman:
                    Sprintf(szString, "de");
                    break;
                case kAptLanguageItalian:
                    Sprintf(szString, "it");
                    break;
                case kAptLanguageSpanish:
                    Sprintf(szString, "es");
                    break;
                case kAptLanguageDutch:
                    Sprintf(szString, "nl");
                    break;
                case kAptLanguageJapanese:
                    Sprintf(szString, "ja");
                    break;
                case kAptLanguageChinese:
                    Sprintf(szString, "zh");
                    break;
                case kAptLanguageKorean:
                    Sprintf(szString, "ko");
                    break;
                default:
                    Sprintf(szString, "en");
                    break;
            }
        }
        else if (strcmp("_enable_debug", szVar) == 0)
        {
            szString = (char*)gAptFuncs.pfnMemAlloc(sizeof("0"));
            Sprintf(szString, "0");
        }

        if (szString)
        {
            AptValue* pResult = AptValueFactory::CreateString(szString);
            SimsAptFreeFunc(szString);
            return pResult;
        }
    }

    char* szString = NULL;
    for (int i = kMaxUiObjects - 1; i >= 0; i--)
    {
        if (!gpUiObjectList[i])
        {
            continue;
        }

        szString = gpUiObjectList[i]->GetVariable(szVar);
        if (szString)
        {
            break;
        }
    }

    if (szString)
    {
        AptValue* pValue = AptValueFactory::CreateString(szString);
        SimsAptFreeFunc(szString);
        return pValue;
    }

    return AptValueFactory::CreateString(szVar);
}

static void debugPrintStub(const char*, ...) {}

void debugSetScreenGrabPending(const char*) {}

void debugAddSavedInput(AptSavedInputRecord*, int) {}

#define RELOCATE_POINTER(type, pointer, pBase)                    \
    if (pointer)                                                  \
    {                                                             \
        (pointer) = (type)((char*)(pBase) + (intptr_t)(pointer)); \
    }

static void _loadGeometry(const char* pName, AptAuxLayerInfo* pLevel)
{
    char szFilename[kMaxFlashNameLength];
    strcpy(szFilename, pName);
    strcat(szFilename, ".geo");

    AptAuxGeoInfo* pInfo = pLevel->pBigData->GetGeometry(szFilename);
    pLevel->pGEOData = pInfo;
    if (!pInfo)
    {
        return;
    }

    void* pBase = pLevel->pGEOData;
    RELOCATE_POINTER(AptAuxShape*, pInfo->aShapes, pBase);
    RELOCATE_POINTER(AptAuxTexRemap*, pInfo->remappedTextures, pBase);
    RELOCATE_POINTER(char*, pInfo->textureAssets, pBase);

    for (int i = 0; i < pInfo->nShapeIDs; i++)
    {
        if (pInfo->aShapes[i].nID >= (int)pLevel->aIDToChar.size())
        {
            pLevel->aIDToChar.resize(pInfo->aShapes[i].nID + 1);
        }
        pLevel->aIDToChar[pInfo->aShapes[i].nID] = AptAuxIDToChar(AptAuxCharacterType_Geometry, &pInfo->aShapes[i]);

        RELOCATE_POINTER(AptAuxUnit**, pInfo->aShapes[i].apUnits, pBase);

        for (int j = 0; j < pInfo->aShapes[i].nUnits; j++)
        {
            RELOCATE_POINTER(AptAuxUnit*, pInfo->aShapes[i].apUnits[j], pBase);
            RELOCATE_POINTER(float*, pInfo->aShapes[i].apUnits[j]->prims.pData, pBase);
        }
    }
}

static void* loadTexture(void* pUserData, int nID)
{
    int i;
    AptAuxLayerInfo* pLevel = (AptAuxLayerInfo*)pUserData;
    void* pLoadedTexture = NULL;

    if (pLevel->pGEOData->nRemappedTextures)
    {
        AptAuxTexRemap* scan = pLevel->pGEOData->remappedTextures;
        for (i = 0; i < pLevel->pGEOData->nRemappedTextures; i++, scan++)
        {
            if (scan->nOrigID == nID)
            {
                if (((unsigned int*)pLevel->pGEOData->textureAssets)[scan->nNewID] != kTextureNotLoaded)
                {
                    return ((void**)pLevel->pGEOData->textureAssets)[scan->nNewID];
                }

                pLoadedTexture = &((unsigned int*)pLevel->pGEOData->textureAssets)[scan->nNewID];
                nID = scan->nNewID;
                break;
            }
        }
    }

    int texNum = 0;
    for (i = 0; i < kMaxTextures; i++)
    {
        if (gTextureSlots[i] == kTextureSlotFree)
        {
            gTextureSlots[i] = kTextureSlotUsed;
            texNum = i;
            break;
        }
    }

    if (_globals.Cheats.m_debugEnableFlashDebugMessages)
    {
        for (i = 0; i < kMaxTextures; i++)
        {
            E_ASSERT(gTextureSlots[i] == kTextureSlotFree || gTextureSlots[i] == kTextureSlotUsed);
        }
    }

    char szBuf[32];
    Sprintf(szBuf, "%03d.tgq", nID);
    int width = 0;
    int height = 0;

    gpTextures[texNum] = pLevel->pBigData->GetTexture(szBuf, width, height);
    pWXH[texNum].x = width;
    pWXH[texNum].y = height;

    EShaderDef sd;
    sd.geometryModes = 0;
    sd.nRenderPasses = 1;
    sd.sortOffset = 0;
    EShaderRenderPassDef& rpd = sd.rp[0];
    rpd.pTexture = gpTextures[texNum]->m_pTexture;
    rpd.rasterModes = E_RASTER_ALPHABLEND | E_RASTER_TEXTURE;
    rpd.combine = E_COMBINE_MODULATE;
    gpShaders[texNum] = _pGfx->CreateShader(sd);

    if (pLoadedTexture)
    {
        *(unsigned int*)pLoadedTexture = texNum;
    }

    return (void*)texNum;
}

static void freeTexture(void* texture)
{
    unsigned int nTexID = (unsigned int)(uintptr_t)texture;
    if (gpShaders[nTexID])
    {
        _pGfx->Destroy(gpShaders[nTexID]);
        gpShaders[nTexID] = NULL;
    }

    SAFE_DEL_REF(gpTextures[nTexID]);
    gTextureSlots[nTexID] = kTextureSlotFree;
}

static void bindTexture(void* pUserData, int nID, void* texture)
{
    AptAuxLayerInfo* pLevel = (AptAuxLayerInfo*)pUserData;
    if (nID >= (int)pLevel->aIDToChar.size())
    {
        pLevel->aIDToChar.resize(nID + 1);
    }
    pLevel->aIDToChar[nID] = AptAuxIDToChar(AptAuxCharacterType_Texture, texture);

    AptAuxIDToChar* e = pLevel->aIDToChar.end();
    for (AptAuxIDToChar* i = pLevel->aIDToChar.begin(); i != e; i++)
    {
        if (i->GetType() != AptAuxCharacterType_Geometry)
        {
            continue;
        }

        AptAuxShape* pShape = (AptAuxShape*)i->GetData();
        for (int iUnit = 0; iUnit < pShape->nUnits; iUnit++)
        {
            AptAuxUnit* pUnit = pShape->apUnits[iUnit];
            switch (pUnit->eType)
            {
                case AptAuxUnitType_TriTiled:
                case AptAuxUnitType_TriClipped:
                {
                    int nTexID = (int)(intptr_t)pLevel->aIDToChar[pUnit->triTiled.nBitmapCharID].GetData();
                    if ((int)(intptr_t)texture == nTexID)
                    {
                        pUnit->triTiled.nTextureID = nTexID;
                    }
                    break;
                }
            }
        }
    }
}

static void setColourTransform(AptCXForm* pCXForm)
{
    memcpy(colourScale, pCXForm->scale, sizeof(colourScale));
    memcpy(colourTranslate, pCXForm->translate, sizeof(colourTranslate));
}

void AptAuxPCEorGL_VertexMatrixId() { vertexMatrix.Id(); }

static void setVertexMatrix(AptMatrix* pMatrix)
{
    vertexMatrix.d[0][0] = pMatrix->a;
    vertexMatrix.d[0][1] = pMatrix->b;
    vertexMatrix.d[1][0] = pMatrix->c;
    vertexMatrix.d[1][1] = pMatrix->d;
    vertexMatrix.d[3][0] = pMatrix->tx;
    vertexMatrix.d[3][1] = pMatrix->ty;
}

static void* loadSound(void*, int, const char*) { return NULL; }

static void startSoundStream(void*, int) {}

static void startSound(void*, const char*) {}

static void freeSound(void*) {}

static void setBackgroundColour(unsigned int) {}

static void myassert(const char*, const char*, unsigned int) {}

static void* loadRenderingUnit(void* pUserData, int nID)
{ return ((AptAuxLayerInfo*)pUserData)->aIDToChar[nID].GetData(); }

static void freeRenderingUnit(void*) {}

static void DrawTriSolid(const AptAuxUnit* pUnit, AptMaskRenderOperation maskOp);
static void DrawTriTiledClipped(AptAuxUnit* pUnit, AptMaskRenderOperation maskOp);

static void drawRenderingUnit(void* renderingUnit, AptMaskRenderOperation eMaskOperation)
{
    AptAuxShape* pShape = (AptAuxShape*)renderingUnit;
    for (int iUnit = 0; iUnit < pShape->nUnits; iUnit++)
    {
        AptAuxUnit* pUnit = pShape->apUnits[iUnit];
        switch (pUnit->eType)
        {
            case AptAuxUnitType_TriSolid:
                DrawTriSolid(pUnit, eMaskOperation);
                break;
            case AptAuxUnitType_TriTiled:
            case AptAuxUnitType_TriClipped:
                DrawTriTiledClipped(pUnit, eMaskOperation);
                break;
            case AptAuxUnitType_LineSolid:
                break;
        }
    }
}

#if defined(EA_PLATFORM_PS2)
#define CLEAR_STENCIL(prc)                                                                                    \
    {                                                                                                         \
        (prc)->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 0);                                          \
        EVec4 color(0.0f);                                                                                    \
        (prc)->Texture(NULL, 0);                                                                              \
        (prc)->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), color, 0.0f); \
    }
#endif

static void customControlRender(char* szType, char* szTarget, void* renderingUnit, const char*)
{
    if (!renderingUnit)
    {
        return;
    }

    int len = strlen(szTarget);
    while (--len > 0 && szTarget[len - 1] != '/') {}
    char* useStr = szTarget + len;

#if !defined(EA_PLATFORM_REVOLUTION)
    EShader::DirtyShader();
#endif

    float rectListArgs[16];
    EVec2 vTL;
    EVec2 vBR;
    EVec2 vTransformedTL;
    EVec2 vTransformedBR;
    EVec3 tl;
    EVec3 br;
    EVec4 fixColorScale;
    EVec4 fixColorTranslate;
    AptAuxShape* pShape = (AptAuxShape*)renderingUnit;
    const EMat4& projection = _gpAptViewer->GetNormalizedProjection();

    fixColorScale[0] = ECLAMP(colourScale[AptColourChannel_Red], 0.0f, 1.0f);
    fixColorScale[1] = ECLAMP(colourScale[AptColourChannel_Green], 0.0f, 1.0f);
    fixColorScale[2] = ECLAMP(colourScale[AptColourChannel_Blue], 0.0f, 1.0f);
    fixColorScale[3] = ECLAMP(colourScale[AptColourChannel_Alpha], 0.0f, 1.0f);
    fixColorTranslate[0] = ECLAMP(colourTranslate[AptColourChannel_Red], 0.0f, 1.0f);
    fixColorTranslate[1] = ECLAMP(colourTranslate[AptColourChannel_Green], 0.0f, 1.0f);
    fixColorTranslate[2] = ECLAMP(colourTranslate[AptColourChannel_Blue], 0.0f, 1.0f);
    fixColorTranslate[3] = ECLAMP(colourTranslate[AptColourChannel_Alpha], 0.0f, 1.0f);

    float zValue = kCustomControlDepth;

    if (pShape->nUnits == 1)
    {
        AptAuxUnit* pUnit = pShape->apUnits[0];
        if (pUnit->prims.nPrims == 2)
        {
            const float* p = pUnit->prims.pData;
            vTL.x = p[0];
            vTL.y = p[1];
            vBR = vTL;
            for (int i = 0; i < 5; i++)
            {
                float x = *p++;
                float y = *p++;
                if (vTL.x > x)
                {
                    vTL.x = x;
                }
                if (vTL.y > y)
                {
                    vTL.y = y;
                }
                if (vBR.x < x)
                {
                    vBR.x = x;
                }
                if (vBR.y < y)
                {
                    vBR.y = y;
                }
            }

            tl.Set(vTL.x, vTL.y, 0.0f);
            tl *= vertexMatrix;
            tl *= projection;
            vTransformedTL = tl;

            br.Set(vBR.x, vBR.y, 0.0f);
            br *= vertexMatrix;
            br *= projection;
            vTransformedBR = br;
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    EShader::DirtyShader();
#endif

    bool bCCRMA = false;
    bool bCCRMS = false;
    if (strcmp(szType, "CCRMA") == 0)
    {
        bCCRMA = true;
    }
    else if (strcmp(szType, "CCRMS") == 0)
    {
        bCCRMS = true;
    }

    if (strcmp(szType, "CCR2D") == 0 || bCCRMA || bCCRMS)
    {
        UI2D* pUi2d = UI2D::Instance();
        ERShader* pShader = pUi2d->GetShader(useStr);
        if (!pShader)
        {
            return;
        }

#if defined(EA_PLATFORM_PS2)
        if (bCCRMA)
        {
            if (!iUseStencil)
            {
                CLEAR_STENCIL(gPrc);
            }
            gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 1);
            iUseStencil++;
        }
        else if (bCCRMS)
        {
            gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 0);
            iUseStencil--;
        }
        else if (iUseStencil)
        {
            gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_DSTALPHA, 0);
        }
        else
        {
            gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 0);
        }

        EVec4 color(1.0f);
        color.Mult(color, fixColorScale);
        color += fixColorTranslate;
        pShader->Select(gPrc, 0);

        if (!bCCRMA && !bCCRMS)
        {
            gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
        }
#else
        if (bCCRMA)
        {
            gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 1);
            pShader->Select(gPrc, 0);
            gPrc->ZTest(true, E_ZTEST_ALWAYS, 0, 0);
            zValue = kStencilCustomControlDepth;
            iUseStencilCCR++;
        }
        else if (bCCRMS)
        {
            gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 1);
            pShader->Select(gPrc, 0);
            gPrc->ZTest(true, E_ZTEST_ALWAYS, 0, 0);
            zValue = kCustomControlDepth;
            iUseStencilCCR--;
        }
        else if (iUseStencil || iUseStencilCCR)
        {
            gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 1);
            pShader->Select(gPrc, 0);
            if (iUseStencil)
            {
                gPrc->ZTest(true, E_ZTEST_GEQUAL, 1, 0);
            }
            else if (iUseStencilCCR)
            {
                gPrc->ZTest(true, E_ZTEST_EQUAL, 1, 0);
            }

            zValue = kStencilCustomControlDepth;
        }
        else
        {
            gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 0);
            pShader->Select(gPrc, 0);
        }

        EVec4 color(1.0f);
        color.Mult(color, fixColorScale);
        color += fixColorTranslate;

        if (!bCCRMA && (!bCCRMS & !iUseStencilCCR & !iUseStencil))
        {
            gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
        }
#endif

        if (vTL.x != -vBR.x)
        {
            float dist = 0.5f * (vBR.x - vTL.x);
            vertexMatrix[3] += vertexMatrix[0] * (vBR.x - dist);
            vBR.x = dist;
        }
        if (vTL.y != -vBR.y)
        {
            float dist = 0.5f * (vBR.y - vTL.y);
            vertexMatrix[3] += vertexMatrix[1] * (vBR.y - dist);
            vBR.y = dist;
        }

        rectListArgs[0] = -vBR.x;
        rectListArgs[1] = -vBR.y;
        rectListArgs[2] = vBR.x;
        rectListArgs[3] = vBR.y;

        rectListArgs[4] = 0.0f;
        rectListArgs[5] = 1.0f;
        rectListArgs[6] = 1.0f;
        rectListArgs[7] = 0.0f;

        float scaleX = projection[0].x;
        float scaleY = projection[1].y;
        rectListArgs[8] = vertexMatrix[0].x * scaleX;
        rectListArgs[9] = vertexMatrix[0].y * scaleY;
        rectListArgs[10] = vertexMatrix[3].x * scaleX + projection[3].x;
        rectListArgs[11] = 0.0f;
        rectListArgs[12] = vertexMatrix[1].x * scaleX;
        rectListArgs[13] = vertexMatrix[1].y * scaleY;
        rectListArgs[14] = vertexMatrix[3].y * scaleY + projection[3].y;
        rectListArgs[15] = 0.0f;

        gPrc->RectListRot(1, rectListArgs, color, zValue);
    }
    else if (strcmp(szType, "CCR3D") == 0)
    {
        UI3D* pUi3d = UI3D::Instance();
        CUnlockDisplay* pDisplay = pUi3d->GetDisplayObject(useStr);
        if (!pDisplay)
        {
            return;
        }

        pDisplay->SetDisplayBox(vTransformedTL.x, vTransformedTL.y, vTransformedBR.x, vTransformedBR.y);
        pDisplay->Draw(gPrc);
    }
    else if (strcmp(szType, "CCRCB") == 0)
    {
        vTL = EVec3(vTL) * vertexMatrix;
        vBR = EVec3(vBR) * vertexMatrix;
        s_drawCBparams.TL = &vTL;
        s_drawCBparams.BR = &vBR;
        s_drawCBparams.nColourScale = &fixColorScale;
        s_drawCBparams.nColourTranslate = &fixColorTranslate;
        UIUserDrawCBTable::Instance()->ExecuteCallback(gPrc, useStr);
    }
    else
    {
        return;
    }

    EShader::DirtyShader();
}

static void* allocateString(AptAllocateStringParameters* pParameters)
{
    int i = 0;
    bool found = false;
    do
    {
        if (!allocStrings[i].bUsed)
        {
            found = true;
        }
        else
        {
            i++;
        }
    } while (!found && i < kMaxAllocStrings);

    AllocatedString* pAllocString = &allocStrings[i];
    if (!found)
    {
        if (defaultAllocString.bUsed)
        {
            defaultAllocString.bUsed = 0;
            if (defaultAllocString.szText)
            {
                gAptFuncs.pfnMemFree(defaultAllocString.szText);
                defaultAllocString.szText = NULL;
            }
            if (defaultAllocString.pParagraph)
            {
                SAFE_DELETE(defaultAllocString.pParagraph);
            }
        }

        pAllocString = &defaultAllocString;
    }

    pAllocString->bUsed = 1;
    pAllocString->fLeft = pParameters->x0;
    pAllocString->fTop = pParameters->y0;
    pAllocString->fRight = pParameters->x1;
    pAllocString->fBottom = pParameters->y1;
    pAllocString->eAlignment = pParameters->eAlignment;
    pAllocString->nColour = pParameters->nColour;
    pAllocString->fontSize = pParameters->fFontHeight;

    int len = 0;
    if (pParameters->szString)
    {
        len = strlen(pParameters->szString);
    }

    if (len)
    {
        pAllocString->szText = (char*)gAptFuncs.pfnMemAlloc(len + 1);
        strcpy(pAllocString->szText, pParameters->szString);
    }
    else
    {
        char defaultString[2] = " ";
        pAllocString->szText = (char*)gAptFuncs.pfnMemAlloc(strlen(defaultString) + 1);
        strcpy(pAllocString->szText, defaultString);
    }

    if (!pAllocString->pParagraph)
    {
        unsigned short* localString =
            (unsigned short*)MainHeap()->MallocWrapper(kMaxAllocStringLength * sizeof(*localString), 0);
        localString[0] = 0;

        char*& szText = pAllocString->szText;
        if (!strncmp("qd:", szText, 3))
        {
            unsigned short* qdString = UIQDTarget::GetQuickdataText(szText);
            if (qdString)
            {
                ewcscpy(localString, qdString);
                UIQDTarget::UIQDSubstitutionStrings(localString);
            }
        }
        else if (!strncmp("uidb:s:", szText, 7))
        {
            unsigned short* uidbString = UIDB::UIDBGetString(pAllocString->szText + 7);
            ewcscpy(localString, uidbString);
        }
        else if (!strncmp("getloc:", szText, 7))
        {
            unsigned short* wideStr =
                GetLocalizableCommandTable::Instance()->ExecuteCommand(szText + 7, pAllocString->szText + 7);
            if (wideStr)
            {
                ewcscpy(localString, wideStr);
                SimsAptFreeFunc(wideStr);
            }
        }
        else if (pAllocString->szText)
        {
            UTF8ToUCS2(pAllocString->szText, strlen(szText) + 1, localString);
            UIQDTarget::UIQDSubstitutionStrings(localString);
        }

        EVec4 vColor;
        unsigned int color = pAllocString->nColour;
        vColor.x = ((color >> 16) & 0xFF) / 255.0f;
        vColor.y = ((color >> 8) & 0xFF) / 255.0f;
        vColor.z = (color & 0xFF) / 255.0f;
        vColor.w = 1.0f;

        EVec2 tl(pAllocString->fLeft, pAllocString->fTop);
        EVec2 br(pAllocString->fRight, pAllocString->fBottom);
        AptParagraph* pParagraph = new AptParagraph;
        pParagraph->Build(tl, br, pAllocString->fontSize, vColor, pAllocString->eAlignment, localString);
        pAllocString->pParagraph = pParagraph;

        MainHeap()->Free(localString);

        int lines = 0;
        for (AptLine* line = pParagraph->m_pLineList; line; line = line->m_pNext)
        {
            lines++;
        }

        pParameters->nMaxScroll = lines;
        pParameters->fTextWidth = pAllocString->pParagraph->m_vTextSize.x / SCREEN_WIDTH;
        pParameters->fTextHeight = pAllocString->pParagraph->m_vTextSize.y / SCREEN_HEIGHT;
    }

    return pAllocString;
}

void Debug_DrawTextBox(ERC* prc, EVec2& tl, EVec2& br, int which)
{
    if (tl.x < 0.0f)
    {
        tl.x = 0.0f;
    }
    if (tl.x > 1.0f)
    {
        tl.x = 1.0f;
    }
    if (tl.y < 0.0f)
    {
        tl.y = 0.0f;
    }
    if (tl.y > 1.0f)
    {
        tl.y = 1.0f;
    }

    if (br.x < 0.0f)
    {
        br.x = 0.0f;
    }
    if (br.x > 1.0f)
    {
        br.x = 1.0f;
    }
    if (br.y < 0.0f)
    {
        br.y = 0.0f;
    }
    if (br.y > 1.0f)
    {
        br.y = 1.0f;
    }

    EVec4 color;
    float alpha = 0.25f;
    switch (which % 8)
    {
        case 0:
            color = EVec4(1.0f, 0.0f, 0.0f, alpha);
            break;
        case 1:
            color = EVec4(0.0f, 1.0f, 0.0f, alpha);
            break;
        case 2:
            color = EVec4(0.0f, 0.0f, 1.0f, alpha);
            break;
        case 3:
            color = EVec4(1.0f, 1.0f, 0.0f, alpha);
            break;
        case 4:
            color = EVec4(0.0f, 1.0f, 1.0f, alpha);
            break;
        case 5:
            color = EVec4(1.0f, 0.0f, 1.0f, alpha);
            break;
        case 6:
            color = EVec4(0.75f, 0.75f, 0.75f, alpha);
            break;
        default:
            color = EVec4(1.0f, 1.0f, 1.0f, alpha);
            break;
    }

    prc->Texture(NULL, 0);
    prc->Rect(tl, br, EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), color, 0.0f);
}

void drawStringEor(void* string, AptMaskRenderOperation)
{
    AllocatedString* pString = (AllocatedString*)string;
    if (!gpFont)
    {
        return;
    }

    E_ASSERT(strlen(pString->szText) > 0);

    EVec4 vColor;
    EVec4 fixColorScale;
    EVec4 fixColorTranslate;
    vColor.x = ((pString->nColour >> 16) & 0xFF) / 255.0f;
    vColor.y = ((pString->nColour >> 8) & 0xFF) / 255.0f;
    vColor.z = (pString->nColour & 0xFF) / 255.0f;
    vColor.w = 1.0f;

    fixColorScale[0] = ECLAMP(colourScale[AptColourChannel_Red], 0.0f, 1.0f);
    fixColorScale[1] = ECLAMP(colourScale[AptColourChannel_Green], 0.0f, 1.0f);
    fixColorScale[2] = ECLAMP(colourScale[AptColourChannel_Blue], 0.0f, 1.0f);
    fixColorScale[3] = ECLAMP(colourScale[AptColourChannel_Alpha], 0.0f, 1.0f);
    fixColorTranslate[0] = ECLAMP(colourTranslate[AptColourChannel_Red], 0.0f, 1.0f);
    fixColorTranslate[1] = ECLAMP(colourTranslate[AptColourChannel_Green], 0.0f, 1.0f);
    fixColorTranslate[2] = ECLAMP(colourTranslate[AptColourChannel_Blue], 0.0f, 1.0f);
    fixColorTranslate[3] = ECLAMP(colourTranslate[AptColourChannel_Alpha], 0.0f, 1.0f);

    vColor.Mult(vColor, fixColorScale);
    vColor += fixColorTranslate;

    EVec2 vTrans;
    vTrans.x = vertexMatrix.d[3][0] / _pGfx->GetScreenXSize();
    vTrans.y = vertexMatrix.d[3][1] / _pGfx->GetScreenYSize();
    EVec2 vScale;
    vScale.x = vertexMatrix.d[0][0];
    vScale.y = vertexMatrix.d[1][1];

    if (_globals.Cheats.m_debugEnableFlashBoundingBoxes)
    {
        EVec3 vCTL(pString->fLeft, pString->fTop, 0.0f);
        EVec3 vCBR(pString->fRight, pString->fBottom, 0.0f);
        const EMat4& orthoProj = _gpAptViewer->GetNormalizedProjection();
        vCTL *= vertexMatrix;
        vCTL *= orthoProj;
        vCBR *= vertexMatrix;
        vCBR *= orthoProj;
        int fhich = 16.0f * vCTL.y + 16.0f * vCTL.x;
        Debug_DrawTextBox(gPrc, vCTL, vCBR, fhich);
    }

    gpFont->Select(gPrc);
    gpFont->SetColor(vColor);

    if (pString->pParagraph)
    {
        if (iUseStencil)
        {
            gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_DSTALPHA, 0);
#if defined(EA_PLATFORM_PS2)
            gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
#else
            gPrc->ZTest(true, E_ZTEST_GEQUAL, 1, 0);
#endif
        }
        else
        {
            gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 0);
#if !defined(EA_PLATFORM_PS2)
            gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
#endif
        }

        EMat4 mTransform(vertexMatrix);
        EShader::DirtyShader();
        gpFont->SetSize(pString->pParagraph->m_fontSize, 1.0f, true);
        pString->pParagraph->Draw(gPrc, &mTransform, &fixColorScale, &fixColorTranslate);
        return;
    }

    EVec2 vTL;
    vTL.x = pString->fLeft / _pGfx->GetScreenXSize();
    vTL.y = pString->fTop / _pGfx->GetScreenYSize();
    EVec2 vBR;
    vBR.x = pString->fRight / _pGfx->GetScreenXSize();
    vBR.y = pString->fBottom / _pGfx->GetScreenYSize();
    EVec2 vSize;
    vSize.x = vBR.x - vTL.x;
    vSize.y = vBR.y - vTL.y;

    EVec2 vOrigin;
    vOrigin.x = vTL.x + vTrans.x;
    vOrigin.y = vTL.y + vTrans.y;
    EVec2 vCenter;
    vCenter.x = vOrigin.x + vSize.x / 2.0f;
    vCenter.y = vOrigin.y + vSize.y / 2.0f;

    unsigned short* outString =
        (unsigned short*)MainHeap()->MallocWrapper(kMaxDrawStringLength * sizeof(*outString), 0);
    UTF8ToUCS2(pString->szText, strlen(((AllocatedString*)string)->szText) + 1, outString);

    EVec2 vPrintArea;
    vPrintArea = gpFont->GetStringSize(outString, NULL, false);
    gpFont->Draw(gPrc, outString, vCenter, E_FAX_CENTER, E_FAY_CENTER, NULL, NULL, E_MATTYPE_APPLYCHAR, NULL, false);
    MainHeap()->Free(outString);
}

static void deallocateString(void* string, unsigned int)
{
    AllocatedString* pString = (AllocatedString*)string;
    pString->bUsed = 0;
    if (pString->szText)
    {
        gAptFuncs.pfnMemFree(pString->szText);
        pString->szText = NULL;
    }
    if (pString->pParagraph)
    {
        SAFE_DELETE(pString->pParagraph);
    }
}

static void hardwareInit(float, float) {}

bool AptAuxIsFlashLoaded(const LoadingFlashItems& item)
{
    ERFlash* flash = (ERFlash*)_flashman.GetRef(EResourceManager::CalcId(item.szBaseFilename->c_str(), true));
    if (!flash)
    {
        return false;
    }

    flash->DelRef();
    return true;
}

void AptAuxCheckFlashLoadingForBeingDone()
{
    LoadingFlashItems elem;
    while (loadingQueue.Count())
    {
        elem = loadingQueue.Peek(0);
        ERFlash* flash = (ERFlash*)_flashman.GetRef(elem.nId);
        if (!flash)
        {
            break;
        }

        LoadParams* pLP = elem.pLP;
        char szFilename[kMaxFlashNameLength];
        pLP->pLevel->pBigData = flash->GetFlashBigData();
        flash->DelRef();

        strcpy(szFilename, elem.szBaseFilename->c_str());
        strcat(szFilename, ".apt");
        pLP->pLevel->pMainData = pLP->pLevel->pBigData->GetDataSection(szFilename);
        pLP->pMainData = pLP->pLevel->pMainData;

        strcpy(szFilename, elem.szBaseFilename->c_str());
        strcat(szFilename, ".const");
        pLP->pConstTable = pLP->pLevel->pBigData->GetDataSection(szFilename);
        _loadGeometry(elem.szBaseFilename->c_str(), pLP->pLevel);

        aFinishedLoads[nFinishedLoads++] = pLP;
        AptAuxPCEorGL_FinishAsyncLoads();
        AptCallFunction("handleSWFLoadComplete", NULL, NULL, 1, elem.szBaseFilename->c_str());
        loadingQueue.Dequeue(elem);
        SAFE_DELETE(elem.szBaseFilename);
    }

    if (loadingQueue.Count() == 0 && !GetAptAuxAsyncFlashLoadQueueEmpty())
    {
        SetAptAuxAsyncFlashLoadQueueEmpty(true);
    }
}

void AptAuxPCEorGL_LoadAnimation(const char* szBaseName, AptSharedPtr<AptFile> pAsyncLoadContext)
{
    AptFlushInputQueue();
    AptAuxCheckFlashLoadingForBeingDone();

    LoadParams* pLP = (LoadParams*)MainHeap()->MallocWrapper(sizeof(*pLP), 0);
    memset(pLP, 0, sizeof(*pLP));
    strcpy(pLP->szName, szBaseName);

    for (unsigned int i = 0; i < kMaxLevels; i++)
    {
        if (!gLevelInfo[i].bInUse)
        {
            pLP->pLevel = &gLevelInfo[i];
            gLevelInfo[i].bInUse = 1;
            break;
        }
    }

    pLP->pAsyncLoadContext = pAsyncLoadContext;

    char szFilename[kMaxFlashNameLength];
    char szBaseFilename[kMaxFlashNameLength];
    const char* pSlash;
    for (pSlash = &pLP->szName[strlen(pLP->szName) - 1]; pSlash >= pLP->szName; pSlash--)
    {
        if (*pSlash == '/' || *pSlash == '\\')
        {
            break;
        }
    }

    if (pSlash >= pLP->szName)
    {
        strcpy(szBaseFilename, pSlash + 1);
    }
    else
    {
        strcpy(szBaseFilename, pLP->szName);
    }

    strcpy(szFilename, szBaseFilename);
    LoadingFlashItems elem;
    elem.pLP = pLP;
    elem.szBaseFilename = new EString(szBaseFilename);
    elem.nId = EResourceManager::CalcId(szFilename, true);
    _flashman.AddRefAsync(szFilename);
    loadingQueue.Enqueue(elem);
    SetAptAuxAsyncFlashLoadQueueEmpty(false);
}

void AptAuxPCEorGL_FinishAsyncLoads()
{
    for (int i = 0; i < nFinishedLoads; i++)
    {
        AptCompleteAnimationAsyncLoad(aFinishedLoads[i]->pAsyncLoadContext, aFinishedLoads[i]->pMainData,
                                      aFinishedLoads[i]->pConstTable, aFinishedLoads[i]->pLevel);
        aFinishedLoads[i]->pAsyncLoadContext = AptSharedPtr<AptFile>(NULL);
        MainHeap()->Free(aFinishedLoads[i]);
        aFinishedLoads[i] = NULL;
    }

    nFinishedLoads = 0;
}

void AptAuxPCEorGL_FreeConstantTable(void*) {}

void AptAuxPCEorGL_FreeAnimation(void* pUserHandle)
{
    AptAuxLayerInfo* pLevel = (AptAuxLayerInfo*)pUserHandle;
    pLevel->bInUse = 0;
    eastl::vector<AptAuxIDToChar, eastl::allocator> temp;
    pLevel->aIDToChar.swap(temp);
    if (pLevel->pBigData)
    {
        SAFE_DELETE(pLevel->pBigData);
    }
}

void AptAuxPCEorGL_TimerInit() { Timer_Init(aptClock); }

void AptAuxPCEorGL_TimerStartFrame() { Timer_StartFrame(); }

unsigned int AptAuxPCEorGL_TimerGetTicks() { return Timer_GetTicks(); }

void AptAuxPCEorGL_Initialize(int nWidth, int nHeight, AptAuxFontList*)
{
    gAptFuncs.pfnMemAlloc = SimsAptMalloc;
    gAptFuncs.pfnMemFree = SimsAptFreeFunc;
    gAptFuncs.pfnMemFreeSize = NULL;
    gAptFuncs.pfnLoadAnimation = AptAuxPCEorGL_LoadAnimation;
    gAptFuncs.pfnFreeConstantTable = AptAuxPCEorGL_FreeConstantTable;
    gAptFuncs.pfnFreeAnimation = AptAuxPCEorGL_FreeAnimation;
    gAptFuncs.pfnAssertFail = myassert;
    gAptFuncs.pfnCommand = command;
    gAptFuncs.pfnSetExternVariable = setExternVariable;
    gAptFuncs.pfnGetExternVariable = getExternVariable;
    gAptFuncs.pfnLoadVariables = loadVariables;
    gAptFuncs.pfnLoadVariablesNULL = loadVariablesNULL;
    gAptFuncs.pfnSendVariables = sendVariables;
    gAptFuncs.pfnPointHitTest = pointHitTest;
    gAptFuncs.pfnGetRealTimeClock = getRealTimeClock;
    gAptFuncs.pfnGetBytesTotal = getBytesTotal;
    gAptFuncs.pfnGetBytesLoaded = getBytesLoaded;
    gAptFuncs.pfnDebugPrint = debugPrintStub;
    gAptFuncs.pfnDebugSetScreenGrabPending = debugSetScreenGrabPending;
    gAptFuncs.pfnDebugAddSavedInput = debugAddSavedInput;
    gAptFuncs.pfnLoadTexture = loadTexture;
    gAptFuncs.pfnFreeTexture = freeTexture;
    gAptFuncs.pfnBindTexture = bindTexture;
    gAptFuncs.pfnLoadSound = loadSound;
    gAptFuncs.pfnFreeSound = freeSound;
    gAptFuncs.pfnStartSound = startSound;
    gAptFuncs.pfnStartSoundStream = startSoundStream;
    gAptFuncs.pfnLoadRenderingUnit = loadRenderingUnit;
    gAptFuncs.pfnDrawRenderingUnit = drawRenderingUnit;
    gAptFuncs.pfnFreeRenderingUnit = freeRenderingUnit;
    gAptFuncs.pfnSetColourTransform = setColourTransform;
    gAptFuncs.pfnSetVertexMatrix = setVertexMatrix;
    gAptFuncs.pfnSetBackgroundColour = setBackgroundColour;
    gAptFuncs.pfnCustomControlRender = customControlRender;
    gAptFuncs.pfnAllocateString = allocateString;
    gAptFuncs.pfnDrawString = drawStringEor;
    gAptFuncs.pfnDeallocateString = deallocateString;
    gAptFuncs.pfnGetStageWidth = getStageWidth;
    gAptFuncs.pfnGetStageHeight = getStageHeight;

    AptAllocatorInitialize(0x10000, 0x4000, 0x10000, 0x4000);
    savedInputsFile = NULL;

    colourTranslate[0] = 0.0f;
    colourTranslate[1] = 0.0f;
    colourTranslate[2] = 0.0f;
    colourTranslate[3] = 0.0f;
    colourScale[0] = 1.0f;
    colourScale[1] = 1.0f;
    colourScale[2] = 1.0f;
    colourScale[3] = 1.0f;
    vertexMatrix.Id();
    hardwareInit(nWidth, nHeight);

    if (gaSavedInputs)
    {
        AptDebugPlaySavedInputs(gaSavedInputs, gnSavedInputFileSize);
    }

    aptClock = new EClock;
    if (!gpFont && _fontman.IsValid(GetGameFontID()))
    {
        gpFont = _fontman.AddRef(GetGameFontID(), NULL, 0);
    }

    memset(allocStrings, 0, sizeof(allocStrings));
    memset(aFinishedLoads, 0, sizeof(aFinishedLoads));
    nFinishedLoads = 0;
    memset(gLevelInfo, 0, sizeof(gLevelInfo));
    memset(gpUiObjectList, 0, sizeof(gpUiObjectList));
    for (int i = 0; i < kMaxTextures; i++)
    {
        pWXH[i].x = pWXH[i].y = 0.0f;
        gTextureSlots[i] = kTextureSlotFree;
        gpTextures[i] = NULL;
    }

    PSystemCreate(&g_pTextParticleSystem, "textpsys");
}

void AptAuxPCEorGL_Shutdown()
{
    if (aptClock)
    {
        SAFE_DELETE(aptClock);
    }
    if (gaSavedInputs)
    {
        MainHeap()->Free(gaSavedInputs);
    }

    AptAllocatorShutdown();

    memset(allocStrings, 0, sizeof(allocStrings));
    memset(aFinishedLoads, 0, sizeof(aFinishedLoads));
    nFinishedLoads = 0;
    memset(gLevelInfo, 0, sizeof(gLevelInfo));
    memset(gpUiObjectList, 0, sizeof(gpUiObjectList));

    gpFont->DelRef();
    gpFont = NULL;
    PSystemDestroy(&g_pTextParticleSystem);
}

static void GetScaledVertexColor(unsigned int* pColor, unsigned int color)
{
    float a = (1.0f / 255.0f) * (color >> 24);
    float r = (1.0f / 255.0f) * ((color >> 16) & 0xFF);
    float g = (1.0f / 255.0f) * ((color >> 8) & 0xFF);
    float b = (1.0f / 255.0f) * (color & 0xFF);

    a *= colourScale[AptColourChannel_Alpha];
    r *= colourScale[AptColourChannel_Red];
    g *= colourScale[AptColourChannel_Green];
    b *= colourScale[AptColourChannel_Blue];
    a += colourTranslate[AptColourChannel_Alpha];
    r += colourTranslate[AptColourChannel_Red];
    g += colourTranslate[AptColourChannel_Green];
    b += colourTranslate[AptColourChannel_Blue];
    a *= kAlphaScale;
    r *= kColorScale;
    g *= kColorScale;
    b *= kColorScale;

    a = a <= 0.0f ? 0.0f : a;
    r = r <= 0.0f ? 0.0f : r;
    g = g <= 0.0f ? 0.0f : g;
    b = b <= 0.0f ? 0.0f : b;
    if (_clampAptColorsAt128)
    {
        a = a >= 128.0f ? 128.0f : a;
        r = r >= 128.0f ? 128.0f : r;
        g = g >= 128.0f ? 128.0f : g;
        b = b >= 128.0f ? 128.0f : b;
    }
    else
    {
        a = a >= 255.0f ? 255.0f : a;
        r = r >= 255.0f ? 255.0f : r;
        g = g >= 255.0f ? 255.0f : g;
        b = b >= 255.0f ? 255.0f : b;
    }

    pColor[0] = (int)r;
    pColor[1] = (int)g;
    pColor[2] = (int)b;
    pColor[3] = (int)a;
}

static const int kNumTriangleVerts = 3;

static void DrawTriSolid(const AptAuxUnit* pUnit, AptMaskRenderOperation maskOp)
{
#if defined(EA_PLATFORM_PS2)
    gPrc->ModelMatrix(&vertexMatrix);
    EShader::DirtyShader();

    const float zValue = kTriangleDepth;
    if (maskOp == AptMaskRenderOperation_Add)
    {
        if (!iUseStencil)
        {
            CLEAR_STENCIL(gPrc);
        }
        gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 1);
        iUseStencil++;
    }
    else if (maskOp == AptMaskRenderOperation_Subtract)
    {
        gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 0);
        iUseStencil--;
    }
    else if (iUseStencil)
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_DSTALPHA, 0);
    }
    else
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 0);
    }
    gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
#else
    EShader::DirtyShader();
    gPrc->ModelMatrix(&vertexMatrix);

    float zValue = kTriangleDepth;
    if (maskOp == AptMaskRenderOperation_Add)
    {
        gPrc->ZTest(true, E_ZTEST_ALWAYS, 0, 0);
        zValue = kStencilTriangleDepth;
        gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 1);
        gPrc->ZClear(0.0f, 0.0f, 1.0f, 1.0f, 1.0f);
        iUseStencil++;
    }
    else if (maskOp == AptMaskRenderOperation_Subtract)
    {
        gPrc->ZTest(true, E_ZTEST_ALWAYS, 0, 0);
        zValue = kTriangleDepth;
        gPrc->Stencil(E_STENCILWRITE_ALPHA, E_STENCILTEST_NONE, 1);
        iUseStencil--;
    }
    else if (iUseStencil)
    {
        gPrc->ZTest(true, E_ZTEST_EQUAL, 1, 0);
        zValue = kStencilTriangleDepth;
    }
    else
    {
        gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
    }
#endif

    unsigned int vertexColor[4];
    GetScaledVertexColor(vertexColor, pUnit->triSolid.nColour);
    EGEVert verts[kNumTriangleVerts];
#if defined(EA_PLATFORM_PS2)
    memset(verts, 0, sizeof(verts));
#endif

    int count = pUnit->prims.nPrims;
    float* p = pUnit->prims.pData;
    while (count > 0)
    {
        for (int vert = 0; vert < kNumTriangleVerts; vert++)
        {
            verts[vert].vModel.x = *p++;
            verts[vert].vModel.y = *p++;
            verts[vert].vModel.z = zValue;
            verts[vert].vModel.w = 0.0f;

            verts[vert].color[0] = vertexColor[0];
            verts[vert].color[1] = vertexColor[1];
            verts[vert].color[2] = vertexColor[2];
            verts[vert].color[3] = vertexColor[3];
        }

        gPrc->TriStrip(verts, kNumTriangleVerts);
        count--;
    }

    if (iUseStencil)
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_DSTALPHA, 0);
    }
    else
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 0);
    }

    gPrc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);

#if defined(EA_PLATFORM_REVOLUTION)
    EShader::DirtyShader();
#endif
}

static const int kNumTriangleUVIndices = 12;
static int _aptTriangleUVidx[kNumTriangleUVIndices] = { 0, 3, 0, 1, 2, 1, 2, 1, 2, 3, 0, 3 };

static void DrawTriTiledClipped(AptAuxUnit* pUnit, AptMaskRenderOperation maskOp)
{
    if (maskOp == AptMaskRenderOperation_Add || maskOp == AptMaskRenderOperation_Subtract)
    {
        DrawTriSolid(pUnit, maskOp);
        return;
    }

    int nTexID = pUnit->triTiled.nTextureID;
    if (!gpShaders[nTexID])
    {
        return;
    }

    gPrc->ModelMatrix(&vertexMatrix);
    gpShaders[nTexID]->Select(gPrc, 0);

    float zValue = kTriangleDepth;
#if defined(EA_PLATFORM_PS2)
    if (iUseStencil)
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_DSTALPHA, 0);
    }
    else
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR, E_STENCILTEST_NONE, 0);
    }
    gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
#else
    if (iUseStencil)
    {
        gPrc->ZTest(true, E_ZTEST_EQUAL, 1, 0);
        zValue = kStencilTriangleDepth;
    }
    else
    {
        gPrc->Stencil(E_STENCILWRITE_COLOR_ALPHA, E_STENCILTEST_UNKNOWN3, 0);
        gPrc->ZTest(false, E_ZTEST_LEQUAL, 0, 0);
    }
#endif

    unsigned int vertexColor[4];
    GetScaledVertexColor(vertexColor, pUnit->triTiled.nColour);
    EGEVert verts[kNumTriangleVerts];

    int count = pUnit->prims.nPrims;
    float* p = pUnit->prims.pData;
    int vertexUvNumber = 0;
    while (count > 0)
    {
        for (int vert = 0; vert < kNumTriangleVerts; vert++)
        {
            verts[vert].vModel.x = *p++;
            verts[vert].vModel.y = *p++;
            verts[vert].vModel.z = zValue;
            verts[vert].vModel.w = 0.0f;

            verts[vert].tc.x = pUnit->triTiled.afUVs[_aptTriangleUVidx[vertexUvNumber]];
            verts[vert].tc.y = pUnit->triTiled.afUVs[_aptTriangleUVidx[vertexUvNumber + 1]];
            vertexUvNumber += 2;

            verts[vert].color[0] = vertexColor[0];
            verts[vert].color[1] = vertexColor[1];
            verts[vert].color[2] = vertexColor[2];
            verts[vert].color[3] = vertexColor[3];
        }

        if (vertexUvNumber >= kNumTriangleUVIndices)
        {
            vertexUvNumber = 0;
        }

        gPrc->TriStrip(verts, kNumTriangleVerts);
        count--;
    }

    gPrc->ZTest(true, E_ZTEST_LEQUAL, 0, 0);
    EShader::DirtyShader();
}

void AptAuxPCEorGL_SetRC(ERC* prc) { gPrc = prc; }

void AptAuxPCEorGL_SetFont(ERFont* pFont) { gpFont = pFont; }

UIObjectBase* AptAuxPCEorGL_SetUiObject(UIObjectBase* uiObject)
{
    if (!uiObject)
    {
        return NULL;
    }

    AptAuxPCEorGL_RemoveUiObject(uiObject);

    int i;
    for (i = 0; i < kMaxUiObjects; i++)
    {
        if (!gpUiObjectList[i])
        {
            gpUiObjectList[i] = uiObject;
            break;
        }
    }

    if (i)
    {
        return gpUiObjectList[i - 1];
    }

    return NULL;
}

bool AptAuxPCEorGL_RemoveUiObject(const UIObjectBase* uiObject)
{
    int i = 0;
    bool bFound = false;
    for (i = 0; i < kMaxUiObjects; i++)
    {
        if (uiObject == gpUiObjectList[i])
        {
            bFound = true;
            break;
        }
    }

    if (bFound)
    {
        for (; i < kMaxUiObjects - 1; i++)
        {
            gpUiObjectList[i] = gpUiObjectList[i + 1];
        }
        gpUiObjectList[kMaxUiObjects - 1] = NULL;
    }

    return bFound;
}

void AptAuxPCEorGL_WaitOn(const char* szFile)
{
    gbFinishedFlashInit = false;
    gszFlashInitFile = szFile;

    while (!gbFinishedFlashInit)
    {
        AptAuxCheckFlashLoadingForBeingDone();
        AptUpdate(1);
    }

    gszFlashInitFile = NULL;
}

bool AptAuxPCEorGL_LoadFile(const char* szName)
{
    EString fullPath(_pApp->GetRootDirectory());
    fullPath += "data/";
    fullPath += "flash/";
    fullPath += szName;
    AptLoadAnimation(fullPath, "_level0");
    return true;
}

void AptAuxPCEorGL_Update(unsigned int nDeltaTime)
{
    AptAuxCheckFlashLoadingForBeingDone();
    AptUpdate(nDeltaTime);
}

void AptAuxPCEorGL_Render() { AptRender(); }

void AptAuxPCEorGL_FlushInputQueue() { AptFlushInputQueue(); }

void UCS2ToUTF8(unsigned short* pSrc, int nLen, char* pDst)
{
    if (nLen == -1)
    {
        unsigned short* p = pSrc;
        nLen = 0;
        while (*p)
        {
            p++;
            nLen++;
        }
        nLen++;
    }

    for (int i = 0; i < nLen; i++)
    {
        if (pSrc[i] <= 0x7F)
        {
            *pDst++ = pSrc[i];
        }
        else if (pSrc[i] <= 0x7FF)
        {
            *pDst++ = ((pSrc[i] & 0x7C0) >> 6) | 0xC0;
            *pDst++ = (pSrc[i] & 0x3F) | 0x80;
        }
        else
        {
            *pDst++ = ((pSrc[i] & 0xF000) >> 12) | 0xE0;
            *pDst++ = ((pSrc[i] & 0xFC0) >> 6) | 0x80;
            *pDst++ = (pSrc[i] & 0x3F) | 0x80;
        }
    }
}

void UTF8ToUCS2(char* szSrc, int nLen, unsigned short* szDst)
{
    unsigned char* pSrc = (unsigned char*)szSrc;
    unsigned short* pDst = szDst;
    while (pSrc < (unsigned char*)szSrc + nLen)
    {
        // POTENTIAL RETAIL BUG: invalid bytes loop forever
        if (*pSrc <= 0x7F)
        {
            *pDst++ = *pSrc++;
        }
        else if ((*pSrc & 0xE0) == 0xC0)
        {
            *pDst++ = ((pSrc[0] & 0x1F) << 6) | (pSrc[1] & 0x3F);
            pSrc += 2;
        }
        else if ((*pSrc & 0xF0) == 0xE0)
        {
            *pDst++ = ((pSrc[0] & 0x0F) << 12) | ((pSrc[1] & 0x3F) << 6) | (pSrc[2] & 0x3F);
            pSrc += 3;
        }
    }
}
