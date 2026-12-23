#ifndef COMMON_ENGINE_CORE_E_ENGINE_H
#define COMMON_ENGINE_CORE_E_ENGINE_H

#include "common/engine/utility/e_clock.h"
#include "common/base/core/e_event.h"
#include "common/base/core/e_globalmanagerclient.h"

class Background;
class EClock;
class EMat4;
class EQuat;
class ERLevel;
class EVec3;

enum HeapInfoId
{
    kHeapInfoIdDMARing = 20,
    kHeapInfoIdTextureRing = 21,
    kHeapInfoIdSystem = 23
};

struct HeapUseInfo
{
    const char* m_name;
    int m_totalKB;
    int m_freeKB;
    int m_largestFreeKB;
    int m_usedKB;
    int m_numAllocations;
    int m_unknown18;
    unsigned int _pad1C;
    unsigned char m_heapId;
};

struct HeapInfo
{
    const char* m_name;
    unsigned int m_start;
    unsigned int m_end;
    unsigned char _pad0C[0x18];
    unsigned char m_hasAddressRange;
    unsigned char m_heapId;
};

class EEngine : public EGlobalManagerClient
{
public:
    static const char* GetBuildConfig();
    virtual ~EEngine();
    virtual void ManagedShutdown();
    virtual bool Init();
    virtual void EnterMovieMode();
    virtual void ExitMovieMode();
    virtual void PreFrameUpdate();
    virtual void PostFrameUpdate();
    virtual void Idle();
    virtual void ShutdownThreads(bool bShutdownMainThread);
    virtual void Reboot() {}
    virtual unsigned int GetClockCycles() { return 0; }
    virtual void GetMemoryUseSystemInfo(HeapUseInfo* pInfo);
    virtual void GetSystemHeapInfo(HeapInfo* pInfo);
    virtual void GetDMARingMemoryUseInfo(HeapUseInfo* pInfo);
    virtual void GetDMARingHeapInfo(HeapInfo* pInfo);
    virtual void GetTextureRingMemoryUseInfo(HeapUseInfo* pInfo);
    virtual void GetTextureRingHeapInfo(HeapInfo* pInfo);
    virtual void ResetRingPeakUsage() {}
    virtual bool InitSubsystems();
    virtual bool InitFileSystem();
    virtual bool InitResourceManagers();
    virtual void ShutdownResourceManagers();
    virtual void SignalShutdown() {}
    virtual bool ManagedStartup() { return true; }
    void SetCurrentLevel(ERLevel* l) { m_pCurrentLevel = l; }
    ERLevel* GetCurrentLevel() { return m_pCurrentLevel; }
    void SetResetAllowed(bool b) { m_resetAllowed = b; }
    bool IsResetAllowed() const { return m_resetAllowed; }
    EEngine();
    int GetMinRetraces();
    void FrameComplete();
    void PrintBanner();
    void PrintConfiguration();
    void PrintHeapInfo();
    void PrintPoolInfo();
    void ClearCurrentLevel(ERLevel* pLevel);

protected:
    bool m_initialized;
    bool m_frameRatePredictiveSmoothing;
    bool m_resetAllowed;
    EClock m_frameClock;
    EClock m_cpuClock;
    ERLevel* m_pCurrentLevel;

public:
    EEvent m_frameEvent;
};

extern EEngine* _pEngine;
extern EMat4 _mId;
extern EMat4 _mShadowId;
extern EQuat _qId;
extern int _d_retraces;
extern float _dt;
extern float _invdt;
extern int _fps;
extern float _cputime;
extern float _cputime_m1;
extern float _cputime_m2;
extern float _rendtime;
extern float _rendtime_m1;
extern int _evenodd;
extern int _framecount;
extern int _retracecount;
extern float _retracetime;
extern float _dtlim30;
extern float _dtlim20;
extern float _dtlim15;
extern EClock _sysclock;
extern float _gamedt;
extern double _time;
extern volatile bool g_backgroundLoadInProgress;
extern volatile bool g_backgroundSaveInProgress;
extern EVec3 _vZero;

#endif
