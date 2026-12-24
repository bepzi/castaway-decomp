#ifndef COMMON_ENGINE_PS2_E_PS2ENGINE_H
#define COMMON_ENGINE_PS2_E_PS2ENGINE_H

#include "common/base/core/e_mutex.h"
#include "common/base/core/e_string.h"
#include "common/engine/core/e_engine.h"

class EStringRedBlackTree;

struct EPs2IopModule
{
    static const int kHeaderSize = 64;
    static const int kAlignment = 64;
    static const int kMaxNameLength = 32;

    unsigned char* GetData() { return (unsigned char*)this + kHeaderSize; }
    static EPs2IopModule* FromData(unsigned char* pData) { return (EPs2IopModule*)(pData - kHeaderSize); }

    unsigned int size;
    int unused[7];
    char name[kMaxNameLength];
};

class EPs2Engine : public EEngine
{
public:
    enum CacheMode
    {
        kIgnoreCache = 0,
        kUseCache = 1
    };

    EPs2Engine();
    virtual ~EPs2Engine();
    virtual bool Init();
    virtual void EnterMovieMode();
    virtual void ExitMovieMode();
    virtual void PreFrameUpdate();
    virtual void Idle();
    virtual void Reboot();
    virtual unsigned int GetClockCycles()
    {
        unsigned int count;
        __asm__ __volatile__("mfc0 %0, $9" : "=r"(count));
        return count;
    }
    virtual void GetMemoryUseSystemInfo(HeapUseInfo* pInfo);
    virtual void GetSystemHeapInfo(HeapInfo* pInfo);
    virtual void GetDMARingMemoryUseInfo(HeapUseInfo* pInfo);
    virtual void GetDMARingHeapInfo(HeapInfo* pInfo);
    virtual void GetTextureRingMemoryUseInfo(HeapUseInfo* pInfo);
    virtual void GetTextureRingHeapInfo(HeapInfo* pInfo);
    virtual void ResetRingPeakUsage();
    virtual void SignalShutdown();
    static bool InitMemoryManager();

    bool LoadModule(const char* pName,
                    int* pModuleId = NULL,
                    const char* pArguments = "",
                    int argumentsLength = -1,
                    int numRetries = -1,
                    bool bStart = false,
                    CacheMode cacheMode = kUseCache);
    bool ModuleExists(const char* pName);
    bool UnloadModule(const char* pName, int* pResult = NULL);

    void* GetDmaRing() const { return m_pDmaRing; }
    void* GetTextureRing() const { return m_pTextureRing; }

protected:
    bool InitIop();
    bool InitDisc();
    void SetDiscRoot();
    void LoadModuleCache();
    void SaveModuleCache();
    void FreeModuleCache();
    void LoadModuleFile(const char* pName, EPs2IopModule*& pModule, unsigned int& size);
    bool ReadModuleFile(const char* pPath, EPs2IopModule*& pModule, unsigned int& size);
    void GetModuleData(const char* pName, CacheMode cacheMode, unsigned char*& pData, unsigned int& size);
    void FreeModuleData(unsigned char* pData);

    EString m_rootPath;
    EString m_unknown60;
    int m_shutdownSemaphore;
    void* m_pDmaRing;
    void* m_pTextureRing;
    EMutex m_unknownMutex76;
    EStringRedBlackTree* m_pModuleCache;
    bool m_bUseHostFiles;
};

extern EPs2Engine _ps2Engine;
extern const char* _moduleDirectories[];
extern const int _numModuleDirectories;

extern volatile bool _powerOffRequested;

void InstallPowerOffCallback();
void PowerOff();

#endif
