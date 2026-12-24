#include "common/engine/core/e_engine.h"
#include "common/engine/utility/e_clock.h"
#include "common/engine/utility/e_frag.h"
#include "common/engine/resource/e_resprefetch.h"
#include "common/engine/resource/e_resource.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "common/engine/manager/e_audiostreamman.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/manager/e_characterman.h"
#include "common/engine/manager/e_movieman.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_textureman.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/manager/effects_attachmentman.h"
#include "common/engine/manager/effects_emitterman.h"
#include "common/engine/manager/effects_sequencerman.h"
#include "common/engine/core/background.h"
#include "common/engine/manager/e_flashman.h"
#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_binaryman.h"
#include "common/engine/manager/e_fontman.h"
#include "common/engine/manager/e_ambientscoreman.h"
#include "common/engine/manager/e_socialanimationsetman.h"
#include "common/engine/manager/e_soundtrackdataman.h"
#include "common/engine/effects/effectsfunctions.h"
#include "common/base/core/e_thread.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_quat.h"
#include "common/base/core/e_platformfilesystem.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcrenderer.h"
#endif
#include "common/engine/core/e_scheduler.h"
#include "common/engine/resource/e_resloader.h"
#include "common/engine/resource/e_rshader.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/core/e_audio.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/effects/effectsinterface.h"
#include "common/engine/manager/e_scratchbuffman.h"
#include "common/engine/utility/e_memorycard.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/base/e_standard_trace.h"

static const int kMaxRetraces = 15;

EClock _sysclock;
EMat4 _mId;
EMat4 _mShadowId;
EQuat _qId;
EVec3 _vZero;
EVec3 _vAxes[3];
int _evenodd = 0;
int _framecount = 0;
int _retracecount = 0;
float _retracetime;
float _dtlim30;
float _dtlim20;
float _dtlim15;
int _d_retraces = 1;
float _dt = 1.0f / 60.0f;
float _gamedt = 0.0f;
float _invdt = 60.0f;
int _fps = 60;
float _cputime = 1.0f / 60.0f;
float _cputime_m1 = 1.0f / 60.0f;
float _cputime_m2 = 1.0f / 60.0f;
float _rendtime = 1.0f / 60.0f;
float _rendtime_m1 = 1.0f / 60.0f;
double _time = 0.0;
volatile bool g_backgroundLoadInProgress = false;
volatile bool g_backgroundSaveInProgress = false;

EEngine::EEngine() : EGlobalManagerClient(5)
{
    m_initialized = false;
    m_frameRatePredictiveSmoothing = false;
    m_resetAllowed = true;
    _retracetime = (_iVideoMode == E_VIDEO_MODE_PAL) ? 1.0f / 50.0f : 1.0f / 60.0f;

    _mId.Id();
    _qId.Id();
    _vZero.Set(0.0f);
    _vAxes[0].Set(1.0f, 0.0f, 0.0f);
    _vAxes[1].Set(0.0f, 1.0f, 0.0f);
    _vAxes[2].Set(0.0f, 0.0f, 1.0f);

    m_pCurrentLevel = NULL;
}

EEngine::~EEngine() { ShutdownGlobalManager(); }

void EEngine::ManagedShutdown() { _pEngine = NULL; }

bool EEngine::Init()
{
    if (!InitSubsystems())
    {
        return false;
    }

    _sysclock.Start();
    m_frameClock.Start();
    m_frameEvent.Signal();
    m_frameEvent.Signal();

    Effects::SetSeed2(GetClockCycles());
    Effects::PreComputeRand32Table();

    PrintBanner();
    PrintConfiguration();
    EThread::PrintAllThreads();
    PrintHeapInfo();
    PrintPoolInfo();

    m_initialized = true;
    _enable_trace_log = true;
    return true;
}

void EEngine::ShutdownThreads(bool bShutdownMainThread)
{
    if (_pCtrlMan)
    {
        _pCtrlMan->Shutdown();
    }
    if (_pActualAudio)
    {
        _pActualAudio->Shutdown();
    }

    Effects::ShutdownEffectsSystem();
    ShutdownResourceManagers();

    if (bShutdownMainThread)
    {
        SignalShutdown();
    }
}

int EEngine::GetMinRetraces()
{
    if (m_frameRatePredictiveSmoothing)
    {
        return _d_retraces;
    }

    return 1;
}

void EEngine::EnterMovieMode() { _pResLoader->PauseLoads(); }

void EEngine::ExitMovieMode() { _pResLoader->UnPauseLoads(); }

void EEngine::PreFrameUpdate()
{
    static bool first = true;
    static float dtHist[2];

    m_frameEvent.Wait();
    _pClockMan->Update();
    _pClockMan->Start(&m_cpuClock);
    _evenodd = !_evenodd;
    _framecount++;

    float frameTime = _pClockMan->GetSec(&m_frameClock);
    _pClockMan->Start(&m_frameClock);
    _time += frameTime;

    if (m_frameRatePredictiveSmoothing)
    {
        float cpu = _cputime > _cputime_m1 ? _cputime : _cputime_m1;
        float rend = _rendtime > _rendtime_m1 ? _rendtime : _rendtime_m1;
        float t = cpu > rend ? cpu : rend;
        _d_retraces = 0.5 + t / _retracetime;
        _d_retraces = ECLAMP(_d_retraces, 1, kMaxRetraces);
    }
    else
    {
        _d_retraces = 0.5 + frameTime / _retracetime;
        _d_retraces = ECLAMP(_d_retraces, 1, kMaxRetraces);
    }

    _retracecount += _d_retraces;

    if (m_frameRatePredictiveSmoothing)
    {
        float smoothDt = frameTime < _retracetime ?
                             _retracetime :
                             (frameTime > kMaxRetraces * _retracetime ? kMaxRetraces * _retracetime : frameTime);

        if (first)
        {
            first = false;
            dtHist[0] = dtHist[1] = _retracetime;
        }

        float averageDt = (smoothDt + dtHist[0] + dtHist[1]) / 3.0f;
        dtHist[1] = dtHist[0];
        dtHist[0] = smoothDt;
        _dt = averageDt;
    }
    else
    {
        _dt = _d_retraces * _retracetime;
    }

    if ((_dtlim30 = _dt) > 1.0f / 30.0f)
    {
        _dtlim30 = 1.0f / 30.0f;
    }
    if ((_dtlim20 = _dt) > 1.0f / 20.0f)
    {
        _dtlim20 = 1.0f / 20.0f;
    }
    if ((_dtlim15 = _dt) > 1.0f / 15.0f)
    {
        _dtlim15 = 1.0f / 15.0f;
    }

    if (_dt == 0.0f)
    {
        _invdt = 0.0f;
    }
    else
    {
        _invdt = 1.0f / _dt;
    }

#if !defined(EA_PLATFORM_REVOLUTION)
    if (_iVideoMode == E_VIDEO_MODE_PAL)
    {
        _fps = 50 / _d_retraces;
    }
    else
    {
        _fps = 60 / _d_retraces;
    }

    _pSched->m_frameCount++;
#endif

    _frag.Update();
    _pCtrlMan->Update();
#if defined(EA_PLATFORM_PS2)
    _vibrate.UpdateVibration();
#elif !defined(EA_PLATFORM_REVOLUTION)
    for (int i = 0; i < EControllerManager::kMaxControllers; i++)
    {
        EController* pController = _pCtrlMan->GetController(i);
        if (pController)
        {
            pController->UpdateVibration();
        }
    }
#endif

    _pGfx->BeginFrame();
    _pBackground->Update();
    _pResLoader->Update();
}

void EEngine::PostFrameUpdate()
{
    _pGfx->DrawTiming();
    _pGfx->EndFrame();

    _cputime_m2 = _cputime_m1;
    _cputime_m1 = _cputime;
    _cputime = _pClockMan->GetSec(&m_cpuClock);
}

void EEngine::FrameComplete() { _pSched->QueueCompletionEvent(m_frameEvent); }

void EEngine::PrintBanner() {}

void EEngine::PrintConfiguration() {}

void EEngine::PrintHeapInfo() {}

void EEngine::PrintPoolInfo() {}

const char* EEngine::GetBuildConfig() { return "release-dvd"; }

bool EEngine::InitSubsystems()
{
    _pClockMan->Init();
    if (!InitFileSystem())
    {
        return false;
    }
    if (!_pGfx->Init())
    {
        return false;
    }

    _scratchBuffMan.Init();
    if (!InitResourceManagers())
    {
        return false;
    }

    Effects::InitializeEffectsSystem();
    if (!_pCtrlMan->Init())
    {
        return false;
    }
    if (_pMemoryCard->InitMemoryCard() != EMC_SUCCESS)
    {
        return false;
    }

    if (_pActualAudio)
    {
        _pActualAudio->InitAudio();
    }

    return true;
}

bool EEngine::InitFileSystem() { return _eorFileSys.Init(EFile::DT_UNSPECIFIED); }

bool EEngine::InitResourceManagers()
{
    _pResLoader->Init();
    _pBackground->Init();

    _shaderman.Init("shaders");
    _textureman.Init("textures");
    _animman.Init("animations");
    _modelman.Init("models");
    if (_pAudiosampleman)
    {
        _pAudiosampleman->Init("samples");
    }
    _characterman.Init("characters");
    _datasetman.Init("datasets");
    _quickdataman.Init("quickdatas");
    _flashman.Init("flashes");
    g_effectsAttachmentMan.Init("effectsAttachments");
    g_effectsEmitterMan.Init("effectsEmitters");
    g_effectsSequencerMan.Init("effectsSequencers");
    _fontman.Init("fonts");
    _edithtreesetman.Init("edithtreesets");
    _audiostreamman.Init("audiostreams");
    _movieman.Init("movies");
    _binaryman.Init("binaries");
    g_socialanimationsetman.Init("socialanimationsets");
    g_ambientscoreman.Init("ambientscores");
    g_soundtrackdataman.Init("soundtrackdatas");
    g_soundeventman.Init("soundevents");

    _resPrefetch.Init();
    return true;
}

void EEngine::ShutdownResourceManagers()
{
    _resPrefetch.Shutdown();
    _flashman.Shutdown();
    _datasetman.Shutdown();
    if (_pAudiosampleman)
    {
        _pAudiosampleman->Shutdown();
    }
    _audiostreamman.Shutdown();
    _quickdataman.Shutdown();
    _binaryman.Shutdown();
    _movieman.Shutdown();
    _animman.Shutdown();
    _characterman.Shutdown();
    _modelman.Shutdown();
    _fontman.Shutdown();
    _shaderman.Shutdown();
    _textureman.Shutdown();
    g_ambientscoreman.Shutdown();
    g_socialanimationsetman.Shutdown();
    g_soundtrackdataman.Shutdown();
    g_soundeventman.Shutdown();
    g_effectsAttachmentMan.Shutdown();
    g_effectsEmitterMan.Shutdown();
    g_effectsSequencerMan.Shutdown();
    _pBackground->Shutdown();
    _pResLoader->Shutdown();
}

void EEngine::ClearCurrentLevel(ERLevel* pLevel)
{
    if (m_pCurrentLevel == pLevel)
    {
        m_pCurrentLevel = NULL;
    }
}

void EEngine::Idle()
{
    for (;;)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        CheckRenderFIFOError();
#elif !defined(EA_PLATFORM_PS2)
#error "EEngine::Idle does not wait for shutdown on this platform"
#endif
    }
}

void EEngine::GetDMARingMemoryUseInfo(HeapUseInfo* pInfo)
{
    pInfo->m_name = "DMA Ring";
    pInfo->m_heapId = kHeapInfoIdDMARing;
    pInfo->m_totalKB = 0;
    pInfo->m_freeKB = 0;
    pInfo->m_largestFreeKB = 0;
    pInfo->m_usedKB = 0;
    pInfo->m_numAllocations = 0;
    pInfo->m_unknown18 = 0;
}

void EEngine::GetDMARingHeapInfo(HeapInfo* pInfo)
{
    pInfo->m_name = "DMA Ring";
    pInfo->m_hasAddressRange = false;
    pInfo->m_heapId = kHeapInfoIdDMARing;
}

void EEngine::GetTextureRingMemoryUseInfo(HeapUseInfo* pInfo)
{
    pInfo->m_name = "Texture Ring";
    pInfo->m_heapId = kHeapInfoIdTextureRing;
    pInfo->m_totalKB = 0;
    pInfo->m_freeKB = 0;
    pInfo->m_largestFreeKB = 0;
    pInfo->m_usedKB = 0;
    pInfo->m_numAllocations = 0;
    pInfo->m_unknown18 = 0;
}

void EEngine::GetTextureRingHeapInfo(HeapInfo* pInfo)
{
    pInfo->m_name = "Texture Ring";
    pInfo->m_hasAddressRange = false;
    pInfo->m_heapId = kHeapInfoIdTextureRing;
}

void EEngine::GetMemoryUseSystemInfo(HeapUseInfo* pInfo)
{
    pInfo->m_name = "System Heap";
    pInfo->m_heapId = kHeapInfoIdSystem;
    pInfo->m_totalKB = 1;
    pInfo->m_freeKB = 0;
    pInfo->m_largestFreeKB = 0;
    pInfo->m_usedKB = 0;
    pInfo->m_numAllocations = 0;
    pInfo->m_unknown18 = 0;
}

void EEngine::GetSystemHeapInfo(HeapInfo* pInfo)
{
    pInfo->m_name = "System Heap";
    pInfo->m_hasAddressRange = false;
    pInfo->m_heapId = kHeapInfoIdSystem;
}
