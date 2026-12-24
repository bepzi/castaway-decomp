#include "common/engine/ps2/e_ps2engine.h"
#include "common/base/core/e_automutex.h"
#include "common/base/core/e_stringredblacktree.h"
#include "common/base/e_standard_heap.h"
#include "common/base/e_standard_macros.h"
#include "common/base/e_standard_trace.h"
#include "common/base/ps2/e_ps2filesystem.h"
#include "common/base/stdio/ea_printf.h"
#include "common/engine/core/e_scheduler.h"
#include "common/engine/ps2/e_ps2audio.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "common/engine/ps2/e_ps2immediaterc.h"
#include "common/engine/ps2/e_ps2movie.h"
#include "common/engine/ps2/e_ps2reboot.h"
#include "common/engine/ps2/e_ps2renderer.h"
#include <eekernel.h>
#include <libcdvd.h>
#include <sifdev.h>
#include <sifrpc.h>
#include <string.h>

extern "C" char _end[];
extern "C" char _stack[];
extern "C" void* sbrk(int size);

static const unsigned int kReservedStackSize = 3 * 1024;
static const unsigned int kHeapAlignment = 64;
static const unsigned int kDMAHeapSize = 3200 * 1024;
static const unsigned int kResourceHeapSize = 6660 * 1024;
static const unsigned int kModelHeapSize = 800 * 1024;
static const unsigned int kTextureHeapSize = 3600 * 1024;
static const unsigned int kShaderHeapSize = 160 * 1024;
static const unsigned int kAnimationHeapSize = 1600 * 1024;
static const unsigned int kFlashesHeapSize = 560 * 1024;
static const unsigned int kAptHeapSize = 220 * 1024;
static const unsigned int kAudioHeapSize = 156 * 1024;
static const unsigned int kDmaRingSize = 768 * 1024;
static const unsigned int kTextureRingSize = 120 * 1024;
static const unsigned int kRingAlignment = 16;

#if defined(VERSION_EU)
static const int kSkuNumber = 2;
#else
static const int kSkuNumber = 1;
#endif
static const int kMaxModulePath = 128;
static const int kMaxModuleArguments = 256;
static const char kModuleArgumentSeparator = '`';
static const int kModuleNotResident = 1;
static const int kModuleNotResidentId = 0xF0000000;

static const int kNumDebugTimers = 4;
static const int kMaxDebugTimerName = 32;

class EPs2DebugTimers
{
public:
    EPs2DebugTimers();
    void SetName(int timer, const char* pName);
    void Start(int timer);
    void Stop(int timer);
    void AddTime(int timer, int cycles);

protected:
    struct Timer
    {
        int m_elapsed;
        int m_start;
        int m_unknown8;
        char m_name[kMaxDebugTimerName];
    };

    Timer m_timers[kNumDebugTimers];
};

static char s_debugTimerNames[kNumDebugTimers][kMaxDebugTimerName] = { "vu1", "vram", "texture load", "gs dlist" };

EPs2DebugTimers::EPs2DebugTimers()
{
    for (int i = 0; i < kNumDebugTimers; i++)
    {
        m_timers[i].m_elapsed = 0;
        m_timers[i].m_start = 0;
        m_timers[i].m_unknown8 = 0;
        Sprintf(m_timers[i].m_name, s_debugTimerNames[i]);
    }
}

void EPs2DebugTimers::SetName(int timer, const char* pName) { Sprintf(m_timers[timer].m_name, pName); }

void EPs2DebugTimers::Start(int timer) { m_timers[timer].m_start = _ps2Engine.GetClockCycles(); }

void EPs2DebugTimers::Stop(int timer)
{ m_timers[timer].m_elapsed = _ps2Engine.GetClockCycles() - m_timers[timer].m_start; }

void EPs2DebugTimers::AddTime(int timer, int cycles) { m_timers[timer].m_elapsed += cycles; }

EPs2DebugTimers _ps2DebugTimers;

EEngine* _pEngine = NULL;
EPs2Engine _ps2Engine;

const char* _moduleDirectories[] = { "IOP/", "IOP2/", "IREXTRA/" };
const int _numModuleDirectories = sizeof(_moduleDirectories) / sizeof(_moduleDirectories[0]);

static bool s_bSaveModuleCache = false;
volatile bool _powerOffRequested = false;

EPs2Engine::EPs2Engine()
{
    _pEngine = this;

    SemaParam param;
    param.initCount = 0;
    param.maxCount = 1;
    param.option = 0;
    m_shutdownSemaphore = CreateSema(&param);

    m_pModuleCache = NULL;
    m_bUseHostFiles = false;
}

EPs2Engine::~EPs2Engine() {}

#define INIT_HEAP(heap, start, remaining, size)      \
    EORDbgTrace("Initializing %s:\n", #heap);        \
    EORDbgTrace("   start       = 0x%08X\n", start); \
    EORDbgTrace("   size        = 0%08d\n", size);   \
    heap()->Init((void*)start, size);                \
    start += size;                                   \
    remaining -= size

bool EPs2Engine::InitMemoryManager()
{
    unsigned int heapSize = (unsigned int)_stack;
    heapSize -= kReservedStackSize;
    heapSize -= (unsigned int)_end;
    EORDbgTrace("Memory available from OS is %d KB\n", heapSize >> 10);

    unsigned int memoryStart = (unsigned int)sbrk(heapSize);
    unsigned int heapStart = (memoryStart + kHeapAlignment - 1) & ~(kHeapAlignment - 1);
    heapSize -= heapStart - memoryStart;

    INIT_HEAP(DMAHeap, heapStart, heapSize, kDMAHeapSize);
    INIT_HEAP(ResourceHeap, heapStart, heapSize, kResourceHeapSize);
    INIT_HEAP(ModelHeap, heapStart, heapSize, kModelHeapSize);
    INIT_HEAP(TextureHeap, heapStart, heapSize, kTextureHeapSize);
    INIT_HEAP(ShaderHeap, heapStart, heapSize, kShaderHeapSize);
    INIT_HEAP(AnimationHeap, heapStart, heapSize, kAnimationHeapSize);
    INIT_HEAP(FlashesHeap, heapStart, heapSize, kFlashesHeapSize);
    INIT_HEAP(AptHeap, heapStart, heapSize, kAptHeapSize);
    INIT_HEAP(AudioHeap, heapStart, heapSize, kAudioHeapSize);
    INIT_HEAP(MainHeap, heapStart, heapSize, heapSize);

    EAHeap::InitializeHeapStatics();
    FPHeap::InitializeHeapStatics();

    _ps2Engine.m_pDmaRing = DMAHeap()->MallocAlignedWrapper(kDmaRingSize, kRingAlignment, 0, 0);
    _ps2Engine.m_pTextureRing = DMAHeap()->MallocAlignedWrapper(kTextureRingSize, kRingAlignment, 0, 0);
    return true;
}

bool EPs2Engine::Init()
{
    if (!InitIop())
    {
        return false;
    }

    sceCdDiskReady(0);
    if (!EEngine::Init())
    {
        return false;
    }

    FreeModuleCache();
    return true;
}

bool EPs2Engine::InitIop()
{
    SetDiscRoot();
    sceSifInitRpc(0);
    sceSifLoadFileReset();
    sceFsReset();
    sceSifInitIopHeap();
    EORDbgTrace("IOP Starting memory free:  %d\n", sceSifQueryTotalFreeMemSize() >> 10);

    if (!InitDisc())
    {
        return false;
    }

    EString image("cdrom0:\\IOPRP300.IMG;1");
    EORDbgTrace("IOP module replacement:\"%s\"\n", image.c_str());
    sceSifExitCmd();
    while (!sceSifRebootIop(image))
    {
        EORDbgTrace("Can't boot IOP because \"%s\" file can't be found.", image.c_str());
    }
    EORDbgTrace("\nIOP rebooted - ProDG Tuner will not work\n\n");
    while (!sceSifSyncIop()) {}

    EORDbgTrace("Initializing SIF...\n");
    sceSifInitRpc(0);
    _sif_initialized = true;
    sceSifLoadFileReset();
    sceFsReset();
    sceSifInitIopHeap();

    if (!InitDisc())
    {
        return false;
    }

    _ps2Gfx.InitDisplay();
    LoadModuleCache();
    EORDbgTrace("Loading IRX modules...\n");
    if (LoadModule("sio2man") && LoadModule("padman") && LoadModule("libsd") && LoadModule("stream"))
    {
        return true;
    }
    return false;
}

bool EPs2Engine::InitDisc()
{
    if (sceCdInit(SCECdINIT) > 0)
    {
        bool isDvd;
        int diskType = sceCdGetDiskType();
        if (diskType == SCECdPS2DVD)
        {
            EORDbgTrace("detected media: DVD\n");
            isDvd = true;
        }
        else if (diskType == SCECdPS2CD || diskType == SCECdPS2CDDA)
        {
            EORDbgTrace("detected media: CD\n");
            isDvd = false;
        }
        else
        {
            EORDbgTrace("detected media: unknown format\n");
            isDvd = false;
        }

        int media = isDvd ? SCECdDVD : SCECdCD;
        EORDbgTrace("set media mode: %d\n", media);
        sceCdMmode(media);
    }
    else
    {
        EORDbgTrace("CD(DVD)-ROM subsystem failed to initialize\n");
    }
    return true;
}

void EPs2Engine::SetDiscRoot()
{
    m_rootPath = "cdrom0:/";
    m_rootPath.AppendSlash();
}

void EPs2Engine::LoadModuleCache()
{
    if (m_pModuleCache)
    {
        return;
    }

    m_pModuleCache = new EStringRedBlackTree;
    EString path = m_rootPath + EString("IOPSKU") + EString(kSkuNumber) + EString(".DAT");
    if (!m_bUseHostFiles)
    {
        path += ";1";
        path.ForwardToBackSlashes();
    }

    int file = sceOpen(path, SCE_RDONLY);
    if (file < 0)
    {
        return;
    }

    EORDbgTrace("Loading IOP module cache...\n");
    int length = sceLseek(file, 0, SCE_SEEK_END);
    sceLseek(file, 0, SCE_SEEK_SET);
    unsigned char* pCache = (unsigned char*)MainHeap()->MallocAlignedWrapper(length, EPs2IopModule::kAlignment, 0, 0);
    int bytesRead = sceRead(file, pCache, length);
    sceClose(file);
    if (bytesRead != length)
    {
        MainHeap()->Free(pCache);
        return;
    }

    int offset = 0;
    while (offset < length)
    {
        EPs2IopModule* pCachedModule = (EPs2IopModule*)(pCache + offset);
        int size = pCachedModule->size;
        EORDbgTrace("Module=\"%s\", size=%d\n", pCachedModule->name, size);
        void* pModule =
            MainHeap()->MallocAlignedWrapper(size + EPs2IopModule::kHeaderSize, EPs2IopModule::kAlignment, 0, 0);
        memcpy(pModule, pCachedModule, size + EPs2IopModule::kHeaderSize);
        m_pModuleCache->Insert(pCachedModule->name, (unsigned int)pModule, false);
        offset += EPs2IopModule::kHeaderSize + size;
    }
    MainHeap()->Free(pCache);
}

void EPs2Engine::SaveModuleCache()
{
    if (!s_bSaveModuleCache)
    {
        return;
    }

    EORDbgTrace("Saving IOP cache\n");
    EString path = EString("IOPSKU") + EString(kSkuNumber) + EString(".DAT");
    EFile* pFile;
    if (_eorFileSys.Create(pFile, path, "w", EFile::DT_HOST, EFile::AM_UNSPECIFIED, 0))
    {
        EORDbgTrace("Creating IOP cache file '%s'\n", path.c_str());
        for (EStringRedBlackTreeNode* pNode = m_pModuleCache->Head(); pNode; pNode = pNode->pNext)
        {
            EPs2IopModule* pModule = (EPs2IopModule*)pNode->value;
            const char* pName = pModule->name;
            if (stricmp(pName, "dev9") != 0 && stricmp(pName, "atad") != 0 && stricmp(pName, "hdd") != 0 &&
                stricmp(pName, "pfs") != 0 && stricmp(pName, "usbd") != 0 && stricmp(pName, "usbkeybd") != 0 &&
                stricmp(pName, "usbmouse") != 0 && stricmp(pName, "ilink") != 0 && stricmp(pName, "ilinktty") != 0)
            {
                pFile->Write(pModule, pModule->size + EPs2IopModule::kHeaderSize);
                EORDbgTrace("'%s' saved to IOP cache\n", pName);
            }
            else
            {
                EORDbgTrace("'%s' ignored - NOT saved to IOP cache\n", pName);
            }
        }
        _eorFileSys.Destroy(pFile);
    }
    else
    {
        EORDbgTrace("Couldn't create IOP cache file on host\n");
    }
}

void EPs2Engine::FreeModuleCache()
{
    if (!m_pModuleCache)
    {
        return;
    }

    SaveModuleCache();
    for (EStringRedBlackTreeNode* pNode = m_pModuleCache->Head(); pNode; pNode = pNode->pNext)
    {
        void* pModule = (void*)pNode->value;
        MainHeap()->Free(pModule);
    }
    m_pModuleCache->RemoveAll();
    SAFE_DELETE(m_pModuleCache);
}

bool EPs2Engine::ReadModuleFile(const char* pPath, EPs2IopModule*& pModule, unsigned int& size)
{
    char discPath[kMaxModulePath];
    if (!m_bUseHostFiles)
    {
        strcpy(discPath, pPath);
        EString::ForwardToBackSlashes(discPath);
        pPath = discPath;
    }

    int file = sceOpen(pPath, SCE_RDONLY);
    if (file < 0)
    {
        return false;
    }

    int length = sceLseek(file, 0, SCE_SEEK_END);
    int alignedLength = (length + EPs2IopModule::kAlignment - 1) & ~(EPs2IopModule::kAlignment - 1);
    sceLseek(file, 0, SCE_SEEK_SET);
    unsigned char* pBuffer = (unsigned char*)MainHeap()->MallocAlignedWrapper(
        alignedLength + EPs2IopModule::kHeaderSize, EPs2IopModule::kAlignment, 0, 0);
    int bytesRead = sceRead(file, pBuffer + EPs2IopModule::kHeaderSize, length);
    sceClose(file);
    if (bytesRead != length)
    {
        MainHeap()->Free(pBuffer);
        return false;
    }

    if (bytesRead < alignedLength)
    {
        memset(pBuffer + EPs2IopModule::kHeaderSize + bytesRead, 0, alignedLength - bytesRead);
    }
    memset(pBuffer, 0, EPs2IopModule::kHeaderSize);
    ((EPs2IopModule*)pBuffer)->size = alignedLength;
    pModule = (EPs2IopModule*)pBuffer;
    size = alignedLength;
    return true;
}

void EPs2Engine::LoadModuleFile(const char* pName, EPs2IopModule*& pModule, unsigned int& size)
{
    EString path = m_rootPath + "IOP/" + EString(pName).MakeUpper() + ".IRX";
    if (!m_bUseHostFiles)
    {
        path += ";1";
    }
    if (ReadModuleFile(path, pModule, size))
    {
        return;
    }

    path = m_rootPath + "IREXTRA/" + EString(pName).MakeUpper() + ".IRX";
    if (!m_bUseHostFiles)
    {
        path += ";1";
    }
    if (ReadModuleFile(path, pModule, size))
    {
        return;
    }

    path = m_rootPath + "IOP2/" + EString(pName).MakeUpper() + ".IRX";
    if (!m_bUseHostFiles)
    {
        path += ";1";
    }
    if (ReadModuleFile(path, pModule, size))
    {
        return;
    }
}

void EPs2Engine::GetModuleData(const char* pName, CacheMode cacheMode, unsigned char*& pData, unsigned int& size)
{
    unsigned int cachedModule;
    if (cacheMode == kUseCache && m_pModuleCache && m_pModuleCache->Find(pName, &cachedModule))
    {
        EPs2IopModule* pModule = (EPs2IopModule*)cachedModule;
        pData = pModule->GetData();
        size = pModule->size;
    }
    else
    {
        EPs2IopModule* pModule;
        unsigned int moduleSize;
        LoadModuleFile(pName, pModule, moduleSize);
        strncpy(pModule->name, pName, EPs2IopModule::kMaxNameLength - 1);
        pModule->name[EPs2IopModule::kMaxNameLength - 1] = 0;
        if (m_pModuleCache)
        {
            m_pModuleCache->Insert(pName, (unsigned int)pModule, false);
        }
        pData = pModule->GetData();
        size = moduleSize;
    }
    SyncDCache(pData, pData + size - 1);
}

void EPs2Engine::FreeModuleData(unsigned char* pData)
{
    if (!m_pModuleCache)
    {
        EPs2IopModule* pModule = EPs2IopModule::FromData(pData);
        MainHeap()->Free(pModule);
    }
}

bool EPs2Engine::LoadModule(const char* pName,
                            int* pModuleId,
                            const char* pArguments,
                            int argumentsLength,
                            int numRetries,
                            bool bStart,
                            CacheMode cacheMode)
{
    static char s_arguments[kMaxModuleArguments];

    if (argumentsLength >= 0)
    {
        memcpy(s_arguments, pArguments, argumentsLength);
    }
    else
    {
        argumentsLength = strlen(pArguments) + 1;
        strcpy(s_arguments, pArguments);
        for (int i = 0; s_arguments[i]; i++)
        {
            if (s_arguments[i] == kModuleArgumentSeparator)
            {
                s_arguments[i] = 0;
            }
        }
    }

    if (numRetries == -1)
    {
        numRetries = 0;
    }

    int result = 0;
    unsigned char* pData;
    unsigned int size;
    GetModuleData(pName, cacheMode, pData, size);

    int moduleId;
    do
    {
        void* pIopData = sceSifAllocIopHeap(size);
        sceSifDmaData dma;
        dma.data = (unsigned int)pData;
        dma.addr = (unsigned int)pIopData;
        dma.size = size;
        dma.mode = 0;
        sceSifSetDma(&dma, 1);

        if (bStart)
        {
            if (argumentsLength > 1)
            {
                moduleId = sceSifLoadStartModuleBuffer(pIopData, argumentsLength, s_arguments, &result);
            }
            else
            {
                moduleId = sceSifLoadStartModuleBuffer(pIopData, 0, NULL, &result);
            }
        }
        else
        {
            if (argumentsLength > 1)
            {
                moduleId = sceSifLoadModuleBuffer(pIopData, argumentsLength, s_arguments);
            }
            else
            {
                moduleId = sceSifLoadModuleBuffer(pIopData, 0, NULL);
            }
        }
        sceSifFreeIopHeap(pIopData);

        if (result == kModuleNotResident)
        {
            moduleId = kModuleNotResidentId;
            break;
        }

        if (numRetries)
        {
            numRetries--;
        }
    } while (numRetries && moduleId < 0);

    FreeModuleData(pData);
    if (pModuleId)
    {
        *pModuleId = moduleId;
    }
    return moduleId > 0;
}

bool EPs2Engine::ModuleExists(const char* pName)
{
    const char* directories[] = { "IOP2/", "IREXTRA/", "IOP/", "", NULL };
    for (int i = 0; directories[i]; i++)
    {
        EString path = m_rootPath + directories[i] + pName + ".IRX";
        if (!m_bUseHostFiles)
        {
            path += ";1";
            path.ForwardToBackSlashes();
        }

        int file = sceOpen(path, SCE_RDONLY);
        if (file >= 0)
        {
            sceClose(file);
            return true;
        }
    }
    return false;
}

bool EPs2Engine::UnloadModule(const char* pName, int* pResult)
{
    EString name(pName);
    int moduleId = sceSifSearchModuleByName(name);
    if (moduleId >= 0)
    {
        int result;
        if (sceSifStopModule(moduleId, 1, "", &result) >= 0)
        {
            if (pResult)
            {
                *pResult = result;
            }
            if (sceSifUnloadModule(moduleId) >= 0)
            {
                return true;
            }
        }
    }
    return false;
}

void EPs2Engine::Reboot() { Ps2Reboot(); }

void EPs2Engine::EnterMovieMode()
{
    EEngine::EnterMovieMode();
    _pGfx->Flush();
    _ps2Audio.EnterMovieMode();
    _ps2Gfx.SetMovieMode(true);
}

void EPs2Engine::ExitMovieMode()
{
    EEngine::ExitMovieMode();
    _pGfx->Flush();
    _ps2Audio.ExitMovieMode();
    _ps2Gfx.SetMovieMode(false);
}

void EPs2Engine::Idle()
{
    WaitSema(m_shutdownSemaphore);
    _ps2Renderer.Shutdown();
    _ps2Gfx.ResetDevices();
    DeleteSema(m_shutdownSemaphore);
}

void EPs2Engine::SignalShutdown() { SignalSema(m_shutdownSemaphore); }

void EPs2Engine::GetMemoryUseSystemInfo(HeapUseInfo* pInfo)
{
    pInfo->m_name = "IOP Memory";
    pInfo->m_heapId = kHeapInfoIdSystem;
    pInfo->m_totalKB = sceSifQueryMemSize() >> 10;
    // POTENTIAL RETAIL BUG: this is the used memory, and the next line shifts it a second time
    pInfo->m_freeKB = (sceSifQueryMemSize() - sceSifQueryTotalFreeMemSize()) >> 10;
    pInfo->m_largestFreeKB =
        (pInfo->m_freeKB < sceSifQueryMaxFreeMemSize() ? pInfo->m_freeKB : sceSifQueryMaxFreeMemSize()) >> 10;
    pInfo->m_usedKB = pInfo->m_totalKB - pInfo->m_freeKB;
    pInfo->m_numAllocations = 1;
    pInfo->m_unknown18 = 0;
}

void EPs2Engine::GetSystemHeapInfo(HeapInfo* pInfo)
{
    pInfo->m_name = "IOP Memory";
    pInfo->m_hasAddressRange = false;
    pInfo->m_heapId = kHeapInfoIdSystem;
}

void EPs2Engine::GetDMARingMemoryUseInfo(HeapUseInfo* pInfo)
{
    pInfo->m_name = "DMA Ring";
    pInfo->m_heapId = kHeapInfoIdDMARing;
    pInfo->m_totalKB = EPs2ImmediateRC::GetDmaRingSizeKB();
    pInfo->m_freeKB = (EPs2ImmediateRC::kDmaRingSize - EPs2ImmediateRC::GetDmaRingUsed()) >> 10;
    pInfo->m_largestFreeKB = EPs2ImmediateRC::GetDmaRingSizeKB() - (EPs2ImmediateRC::GetDmaRingPeakUsed() >> 10);
    pInfo->m_usedKB = (EPs2ImmediateRC::GetDmaRingPeakUsed() + 1023) >> 10;
    pInfo->m_numAllocations = EPs2ImmediateRC::GetDmaRingAllocCount();
    pInfo->m_unknown18 = 0;
}

void EPs2Engine::GetDMARingHeapInfo(HeapInfo* pInfo)
{
    pInfo->m_name = "DMA Ring";
    pInfo->m_hasAddressRange = true;
    pInfo->m_heapId = kHeapInfoIdDMARing;
    pInfo->m_start = (unsigned int)m_pDmaRing;
    // POTENTIAL RETAIL BUG: adds KB to an address in bytes
    pInfo->m_end = pInfo->m_start + EPs2ImmediateRC::GetDmaRingSizeKB();
}

void EPs2Engine::GetTextureRingMemoryUseInfo(HeapUseInfo* pInfo)
{
    pInfo->m_name = "Texture Ring";
    pInfo->m_heapId = kHeapInfoIdTextureRing;
    pInfo->m_totalKB = EPs2Renderer::GetTextureRingSizeKB();
    pInfo->m_freeKB = (EPs2Renderer::kTextureRingSize - EPs2Renderer::GetTextureRingUsed()) >> 10;
    pInfo->m_largestFreeKB = EPs2Renderer::GetTextureRingSizeKB() - (EPs2Renderer::GetTextureRingPeakUsed() >> 10);
    pInfo->m_usedKB = (EPs2Renderer::GetTextureRingPeakUsed() + 1023) >> 10;
    pInfo->m_numAllocations = EPs2Renderer::GetTextureRingAllocCount();
    pInfo->m_unknown18 = 0;
}

void EPs2Engine::GetTextureRingHeapInfo(HeapInfo* pInfo)
{
    pInfo->m_name = "Texture Ring";
    pInfo->m_hasAddressRange = true;
    pInfo->m_heapId = kHeapInfoIdTextureRing;
    pInfo->m_start = (unsigned int)m_pTextureRing;
    // POTENTIAL RETAIL BUG: adds KB to an address in bytes
    pInfo->m_end = pInfo->m_start + EPs2Renderer::GetTextureRingSizeKB();
}

void EPs2Engine::ResetRingPeakUsage()
{
    EPs2ImmediateRC::ResetDmaRingPeakUsed();
    EPs2Renderer::ResetTextureRingPeakUsed();
}

void PowerOff()
{
    static bool s_bPoweringOff = false;
    if (!s_bPoweringOff)
    {
        s_bPoweringOff = true;
        if (sceSifSearchModuleByName("pfs") >= 0)
        {
            sceDevctl("pfs:", PDIOC_CLOSEALL, NULL, 0, NULL, 0);
        }
        if (sceSifSearchModuleByName("dev9") >= 0)
        {
            while (sceDevctl("dev9x:", DDIOC_OFF, NULL, 0, NULL, 0) < 0) {}
        }

        int status;
        while (!sceCdPowerOff(&status) || status) {}
    }
    while (true) {}
}

static void PowerOffCallback(void*) { _powerOffRequested = true; }

void InstallPowerOffCallback() { sceCdPOffCallback(PowerOffCallback, (void*)&_powerOffRequested); }

void EPs2Engine::PreFrameUpdate()
{
    EPs2ImmediateRC::ResetDmaRingUsed();
    EPs2Renderer::ResetTextureRingUsed();
    EEngine::PreFrameUpdate();
}
