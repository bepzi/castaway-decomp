#include "target/game/panelstateman.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_version.h"
#include "common/engine/core/e_app.h"
#include "common/engine/graphics/e_shaderdef.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objectitem.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/pictureinpicture.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/eroom.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/appmain.h"
#include "target/game/e_simsdataman.h"
#include "target/game/simcache.h"
#include "target/game/statemachine/statemachine.h"
#include "target/game/memorymeterwin.h"
#include "target/game/camera.h"
#include "common/engine/resource/e_rfont.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "common/engine/core/e_audio.h"
#if defined(EA_PLATFORM_PS2)
#include <libscf.h>
#include "common/engine/ps2/e_ps2engine.h"
#include "common/engine/ps2/e_ps2graphics.h"
#include "target/game/unlockdisplay.h"
#elif defined(EA_PLATFORM_REVOLUTION)
#include "target/game/ui/targets/trctarget.h"
#include "common/engine/wii/e_wiictrlmanager.h"
#include "common/engine/ngc/e_ngcengine.h"
#include "common/engine/ngc/e_ngcrenderer.h"
#include "target/game/Wii/homebuttonmenu.h"
#include "common/engine/wii/e_wiimemorycard.h"
#include "target/game/statemachine/trcstate.h"
#include <revolution/SC/scapi.h>
#endif
#include "target/game/ibasesiminstance.h"
#include "target/game/isiminstance.h"
#include "target/game/esim.h"
#include "target/game/unlockdisplay.h"
#include "target/game/scrollingtextbox.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/aptstring.h"
#include "target/game/loadingscreen.h"
#include "target/game/AptXmlInterfaces.h"
#include <cstring>
#include <string.h>
#include "common/engine/manager/e_quickdataman.h"
#include "common/engine/utility/qtimer.h"
#include "common/base/core/e_rect.h"
#include "common/engine/graphics/e_window.h"
#include "target/game/statemachine/gamestate.h"
#include "common/engine/manager/e_resourceman.h"
#include "common/engine/manager/e_modelman.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_textureman.h"
#include "common/base/core/e_file.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/engine/graphics/e_renderer.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/graphics/e_shader.h"
#include "common/engine/graphics/e_graphics.h"
#include <EASTL/vector.h>
#include "target/game/statemachine/mustates.h"
#include "common/base/e_standard_heap.h"
#include "target/game/statemachine/thesims.h"
#include "target/game/global.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/ui/core/uiambient.h"
#include "target/game/ui/core/uiaudio.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/aptviewer.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/gamedata.h"
#include "common/engine/resource/e_rmodel.h"
#include "common/engine/manager/e_socialanimationsetman.h"
#include "common/engine/manager/e_soundtrackdataman.h"
#include "target/game/statemachine/livemode.h"
#include "target/game/animation/adult_sim_animator.h"
#include "target/game/animation/chimp_animator.h"
#include "target/game/animation/boar_animator.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/nghresfile.h"
#include "common/engine/manager/effects_emitterman.h"
#include "common/engine/manager/e_ambientscoreman.h"
#include "common/engine/manager/e_datasetman.h"
#include "common/engine/manager/e_edithtreesetman.h"
#include "common/engine/manager/e_binaryman.h"
#include "common/engine/manager/e_flashman.h"
#include "common/engine/manager/effects_sequencerman.h"
#include "common/engine/manager/effects_attachmentman.h"
#include "common/engine/manager/e_characterman.h"
#include "common/engine/manager/e_animman.h"
#include "common/engine/manager/e_soundeventman.h"
#include "common/engine/manager/e_audiosampleman.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/timeofday.h"
#include "common/engine/resource/e_rtexture.h"
#include "target/game/ui/targets/caftarget.h"
#include "common/engine/resource/e_rflash.h"
#include "common/engine/resource/e_rshader.h"
#include "target/game/level/e_levelman.h"
#include "target/game/simulator/core/commander.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/models.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/simulator/utility/ctgmicrotimer.h"

static const int kNghNameLength = 16;
static const float kHomeButtonEnableDelay = 2.4f;
static const float kRebootHoldTime = 3.0f;
static const float kMaxCheatButtonGapMS = 1000.0f;
static const int kMaxScreenShotNameLength = 256;

float gRebootTimer = 0.0f;
bool gRebootRequested = false;
char ESimsApp::m_nameOfNgh[kNghNameLength];
PlayerCheats g_playerCheats;
int ESimsApp::s_startLot = 1;
char rebootName[256];
int rebootArgc;
ESimsApp _app;
int gScreenShotCount = 0;
volatile int aProfile = 0;

void ESimsApp::SetStartLot(int lot) const
{
    if (lot >= 1)
    {
        E_ASSERT(NghResFile::GetNumHouses());
    }
    s_startLot = lot;
}

void ESimsApp::SetNghName(const char* name) const
{
    if ((strstr(name, ".ngh") || strstr(name, ".NGH")) && strlen(name) > 4)
    {
        strncpy(m_nameOfNgh, name, sizeof(m_nameOfNgh));
        m_nameOfNgh[kNghNameLength - 1] = 0;

        _globals.ngh_offset = 0;
        if (stricmp("Island02.ngh", m_nameOfNgh) == 0)
        {
            _globals.ngh_offset = 10;
        }
        else if (stricmp("Island03.ngh", m_nameOfNgh) == 0)
        {
            _globals.ngh_offset = 20;
        }
    }
}

void ESimsApp::parseCommandLine()
{
    int argc = m_nArgc;
    const char** argv = m_ppszArgv;
    int i;
    const char* pArg;
    char* nextSpace;
    char* nextNextSpace;
    int eatArgCnt;

    rebootName[0] = 0;
    for (int argIndex = 0; argIndex < argc; argIndex++)
    {
        E_ASSERT(argv[argIndex]);
    }

    if (!argv)
    {
        return;
    }
    if (argc <= 0)
    {
        return;
    }
    if (!argv[0])
    {
        return;
    }

    strcpy(rebootName, argv[0]);
    if (argc <= 1)
    {
        return;
    }

    for (i = 0; i < argc;)
    {
        pArg = *argv++;
        i++;
        while (true)
        {
            nextSpace = std::strchr((char*)pArg, ' ');
            nextNextSpace = NULL;
            if (nextSpace)
            {
                *nextSpace = 0;
                nextNextSpace = std::strchr(nextSpace + 1, ' ');
                if (nextNextSpace)
                {
                    *nextNextSpace = 0;
                }
            }

            eatArgCnt = 0;
            if (*pArg == '-')
            {
                const char* pSwitch = pArg + 1;
                const char* pSwitchArg = i < argc ? *argv : NULL;
                if (nextSpace)
                {
                    pSwitchArg = nextSpace + 1;
                }
                if (pSwitchArg && *pSwitchArg == 0)
                {
                    pSwitchArg = NULL;
                }

                switch (*pSwitch)
                {
                    case 'L':
                    case 'l':
                        if (strnicmp(pSwitch, "lot", 3) == 0)
                        {
                            int lot = AtoI(pSwitchArg);
                            if (lot > 0 && lot <= (int)NghResFile::GetNumHouses())
                            {
                                s_startLot = lot;
                            }
                            eatArgCnt = 1;
                        }
                        break;
                    case 'N':
                    case 'n':
                        if (strnicmp(pSwitch, "ngh", 3) == 0)
                        {
                            eatArgCnt = 1;
                            SetNghName(pSwitchArg);
                        }
                        break;
                    case 'M':
                    case 'm':
                    case 'T':
                    case 't':
                        break;
                }
            }

            if (eatArgCnt && nextSpace)
            {
                nextSpace = nextNextSpace;
                eatArgCnt = 0;
            }

            if (!nextSpace)
            {
                break;
            }

            pArg = nextSpace;
        }

        if (eatArgCnt)
        {
            i += eatArgCnt;
            argv += eatArgCnt;
        }
    }
}

ESimsApp::ESimsApp() : m_pGameStateMan(NULL), m_pFullWindow(NULL), m_bOkayToMapController1(false) {}

ESimsApp::~ESimsApp() {}

void ESimsApp::Shutdown()
{
    _globals.BeginSaveGame();
    globs->Shutdown();

    if (_quickdataman.GetCurrentLanguage() && _localizationShaders)
    {
        _shaderman.Free(_localizationShaders);
        _localizationShaders = NULL;
        _localizationShadersCount = 0;
    }

    StateMachineManager::Shutdown();
    m_pGameStateMan->DeleteAllStates();
    SAFE_DELETE(m_pGameStateMan);

    _globals.Reset();
    if (m_pFullWindow)
    {
        delete m_pFullWindow;
    }

    _levelman.Shutdown();
}

struct LocalizationShaders
{ unsigned int shader; };

#if defined(EA_PLATFORM_PS2)
#define BUILD_PLATFORM "PS2"
#elif defined(EA_PLATFORM_REVOLUTION)
#define BUILD_PLATFORM "Wii"
#else
#define BUILD_PLATFORM "Unknown"
#endif

const char* ESimsApp::GetBuildVersion() { return BUILD_PLATFORM " The Sims 2 Console Build B.08.09.0"; }

int ESimsApp::GetDefaultLanguage() const
{
#if defined(E_LOCALIZATION) && defined(EA_PLATFORM_PS2)
    int language;
    switch (sceScfGetLanguage())
    {
        case SCE_FRENCH_LANGUAGE:
            language = kLanguageFrench;
            break;
        case SCE_GERMAN_LANGUAGE:
            language = kLanguageGerman;
            break;
        case SCE_ITALIAN_LANGUAGE:
            language = kLanguageItalian;
            break;
        case SCE_SPANISH_LANGUAGE:
            language = kLanguageSpanish;
            break;
        case SCE_DUTCH_LANGUAGE:
            language = kLanguageDutch;
            break;
        case SCE_ENGLISH_LANGUAGE:
        case SCE_JAPANESE_LANGUAGE:
        case SCE_PORTUGUESE_LANGUAGE:
        default:
            language = kLanguageEnglish;
            break;
    }

    return language;
#elif defined(E_LOCALIZATION) && defined(EA_PLATFORM_REVOLUTION)
    int language = NGCGetLanguage();
    return language;
#elif defined(E_LOCALIZATION)
    return kLanguageEnglish;
#else
    return 0;
#endif
}

inline void PlayerCheats::StartClock() { _pClockMan->Start(&m_cheatClock); }

void ESimsApp::Init()
{
#if defined(EA_PLATFORM_REVOLUTION)
    _wiiHomeButton.Init();
    _wiiHomeButton.Disable(0, 0);
    ERModel::InitializeWhatShouldBeMetaData();
#endif
    InitManagerArcOffsets1();
    _quickdataman.SetCurrentLanguage(GetDefaultLanguage());
    ShowInitialDisplay();

    _shaderman.AddRef(kShader_s2c_bg_gradient, NULL, 0);
#if defined(EA_PLATFORM_REVOLUTION)
    _shaderman.AddRef(kShader_feetportal1_wii, NULL, 0);
#endif
    _levelman.Init("levels");
    InitManagerArcOffsets2();
    _datasetman.AddRef("introload", NULL, 0);
    _modelman.AddRef(kModel_diamond, NULL, 0);
    _shaderman.AddRef(kShader_ls_footprint_left, NULL, 0);
    _shaderman.AddRef(kShader_ls_footprint_right, NULL, 0);

    QTimer timer;
    int nAddRefIndex = 0;
    float fResManAddRefTimes[4];

    timer.SetLastTime();
    g_effectsAttachmentMan.AddRefAll();
    fResManAddRefTimes[nAddRefIndex++] = timer.LastTime();

    timer.SetLastTime();
    g_socialanimationsetman.AddRefAll();
    fResManAddRefTimes[nAddRefIndex++] = timer.LastTime();

    timer.SetLastTime();
    g_soundtrackdataman.AddRefAll();
    fResManAddRefTimes[nAddRefIndex++] = timer.LastTime();

    timer.SetLastTime();
    g_soundeventman.AddRefAll();
    fResManAddRefTimes[nAddRefIndex++] = timer.LastTime();

    timer.SetLastTime();
    SetNghName("DEFAULT.NGH");
    g_playerCheats.StartClock();
    if (!_globals.m_pWhiteShader)
    {
        _globals.m_pWhiteShader = _shaderman.AddRef(kShader_whiteline, NULL, 0);
    }

    parseCommandLine();
    BString2::s_empty = (const unsigned short*)L"";
    _datasetman.AddRef(_globals.GetGameFontID(), NULL, 0);
    _globals.LoadIntroRequirements();
    _pCtrlMan->MapControllerCommands(g_simsCtrlCommands, g_simsCtrlNumCommands);

    if (!Globs::pNghResFile)
    {
        if ((Globs::pNghResFile = new NghResFile))
        {
            if (!SerializeUIGameData::m_bInitialized)
            {
                SerializeUIGameData::m_bInitialized =
                    GetNghResFile()->RegisterSection(NghResFile::UIxxRegistryID, SerializeUIGameData::Save,
                                                     SerializeUIGameData::Load, SerializeUIGameData::SaveComplete);
            }

            SerializeUIGameData::AllocateLoadBuffers();
        }
    }

    m_pGameStateMan = new EGameStateMan;
    m_pGameStateMan->AddState(new DummyMode);
    m_pGameStateMan->AddState(new ELiveMode);

    _gd.SetBlackGraphicsBackgroundColor();
    if ((m_pFullWindow = new EWindow))
    {
        m_pFullWindow->SetClip(TRect<float>(0.0f, 0.0f, 1.0f, 1.0f));
    }

    initContinue();

#ifdef E_LOCALIZATION
    const ERQTable<LocalizationShaders>* pLocalizationShaderTable;
    _globals.m_pUrbzUiData->GetTable("LocalizationShaders", &pLocalizationShaderTable);
    if (pLocalizationShaderTable)
    {
        _localizationShadersCount = pLocalizationShaderTable->uNumRows;
        _localizationShaders = (unsigned int*)_shaderman.Alloc(_localizationShadersCount * sizeof(unsigned int), 8);
        for (unsigned int i = 0; i < _localizationShadersCount; i++)
        {
            _localizationShaders[i] = pLocalizationShaderTable->pData[i].shader;
        }
    }
#endif

#if defined(EA_PLATFORM_PS2)
    InstallPowerOffCallback();
#endif

    _datasetman.DelRef("introload", EResourceManager::ENABLE_CACHING);
    AdultSimAnimator::InitStaticAnimationElements();
    ChimpAnimator::InitStaticAnimationElements();
    BoarAnimator::InitStaticAnimationElements();
}

void ESimsApp::InitManagerArcOffsets1()
{
    EFile* pFile = _modelman.GetArchiveFile();
    if (pFile)
    {
        _modelman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _shaderman.GetArchiveFile();
    if (pFile)
    {
        _shaderman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _textureman.GetArchiveFile();
    if (pFile)
    {
        _textureman.SetDiscOffset(pFile->GetLSN());
    }
}

void ESimsApp::InitManagerArcOffsets2()
{
    EFile* pFile = _levelman.GetArchiveFile();
    if (pFile)
    {
        _levelman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = g_ambientscoreman.GetArchiveFile();
    if (pFile)
    {
        g_ambientscoreman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _quickdataman.GetArchiveFile();
    if (pFile)
    {
        _quickdataman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _datasetman.GetArchiveFile();
    if (pFile)
    {
        _datasetman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _animman.GetArchiveFile();
    if (pFile)
    {
        _animman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = g_soundeventman.GetArchiveFile();
    if (pFile)
    {
        g_soundeventman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _pAudiosampleman->GetArchiveFile();
    if (pFile)
    {
        _pAudiosampleman->SetDiscOffset(pFile->GetLSN());
    }

    pFile = _characterman.GetArchiveFile();
    if (pFile)
    {
        _characterman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _binaryman.GetArchiveFile();
    if (pFile)
    {
        _binaryman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _edithtreesetman.GetArchiveFile();
    if (pFile)
    {
        _edithtreesetman.SetDiscOffset(pFile->GetLSN());
    }

    pFile = g_effectsAttachmentMan.GetArchiveFile();
    if (pFile)
    {
        g_effectsAttachmentMan.SetDiscOffset(pFile->GetLSN());
    }

    pFile = g_effectsEmitterMan.GetArchiveFile();
    if (pFile)
    {
        g_effectsEmitterMan.SetDiscOffset(pFile->GetLSN());
    }

    pFile = g_effectsSequencerMan.GetArchiveFile();
    if (pFile)
    {
        g_effectsSequencerMan.SetDiscOffset(pFile->GetLSN());
    }

    pFile = _flashman.GetArchiveFile();
    if (pFile)
    {
        _flashman.SetDiscOffset(pFile->GetLSN());
    }
}

#if defined(EA_PLATFORM_PS2)
static const float kInitialLogoScale = 0.1f;
static const float kFullLogoScale = 0.99f;
static const float kLogoGrowthPerFrame = 0.3f;
static const float kLogoHalfWidth = 0.3f;
static const float kLogoAspectRatio = 1.4f;

void ESimsApp::ShowInitialDisplay()
{
    ERShader* pBg = _shaderman.AddRef(kShader_s2c_bg_gradient, NULL, 0);
#if defined(E_LOCALIZATION) && defined(EA_PLATFORM_PS2)
    ERShader* pLogo = _shaderman.AddRef(kShader_s2cpets_logo_plumbob, NULL, 0);
#else
    ERShader* pLogo = _shaderman.AddRef(kShader_s2cpets_logo_eng, NULL, 0);
#endif
    EWindow win;
    float scale = kInitialLogoScale;

    for (int fullSizeFramesLeft = 1; fullSizeFramesLeft >= 0;)
    {
        _pEngine->PreFrameUpdate();
        ERC* prc = _pGfx->Open(RC_IMMEDIATE);
        win.Select(prc);

        if (pBg)
        {
            pBg->Select(prc, 0);
            prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                      EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        }
        if (pLogo)
        {
            pLogo->Select(prc, 0);
            float width = scale * kLogoHalfWidth;
            float height = scale * (kLogoHalfWidth / kLogoAspectRatio);
            prc->Rect(EVec2(0.5f - width, 0.5f - height), EVec2(width + 0.5f, height + 0.5f), EVec2(0.0f, 1.0f),
                      EVec2(1.0f, 0.0f), EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        }

        _pGfx->Close(prc);

        if (scale < kFullLogoScale)
        {
            scale += (1.0f - scale) * kLogoGrowthPerFrame;
        }
        else
        {
            scale = 1.0f;
            fullSizeFramesLeft--;
        }

        _pEngine->PostFrameUpdate();
    }

    if (pBg)
    {
        pBg->DelRef();
    }
    if (pLogo)
    {
        pLogo->DelRef();
    }
}
#else
void ESimsApp::ShowInitialDisplay()
{
#if defined(EA_PLATFORM_REVOLUTION)
    unsigned int shaderIdScreenA;
    int osLanguage = SCGetLanguage();
    switch (osLanguage)
    {
        default:
            shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_english : kShader_strapa_608x456_english;
            break;
        case SC_LANG_FR:
            shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_french : kShader_strapa_608x456_french;
            break;
        case SC_LANG_DE:
            shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_german : kShader_strapa_608x456_german;
            break;
        case SC_LANG_IT:
            shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_italian : kShader_strapa_608x456_italian;
            break;
        case SC_LANG_SP:
            shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_spanish_eu : kShader_strapa_608x456_spanish_eu;
            break;
        case SC_LANG_NL:
            shaderIdScreenA =
                _pGfx->GetWiiWideScreen() ? kShader_strapa_16_9_832x456_dutch : kShader_strapa_608x456_dutch;
            break;
    }
#else
    unsigned int shaderIdScreenA = kShader_s2c_bg_gradient;
#endif

    ERShader* pBg = _shaderman.AddRef(shaderIdScreenA, NULL, 0);
    EWindow win;
    _pEngine->PreFrameUpdate();
    _pEngine->PostFrameUpdate();
    _pEngine->PreFrameUpdate();

    ERC* prc = _pGfx->Open(RC_IMMEDIATE);
    win.Select(prc);

    int numOfFullScenePasses = GetCurrentRenderer()->GetNumberOfFullScenePasses();
    for (int i = 0; i < numOfFullScenePasses; i++)
    {
        GetCurrentRenderer()->BeginFullScenePass(i);
        if (pBg)
        {
            pBg->Select(prc, 0);
            prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                      EVec4(1.0f, 1.0f, 1.0f, 1.0f), 0.0f);
        }

        GetCurrentRenderer()->EndFullScenePass(i);
    }

    _pGfx->Close(prc);
    _pEngine->PostFrameUpdate();
    if (pBg)
    {
        pBg->DelRef();
    }
}
#endif

void ESimsApp::initContinue()
{
    LoadSimulatorGlobs();
    StateMachineManager::Startup();
    StateMachineManager* pManager = StateMachineManager::GetManager();
    StateMachine* pMachine = pManager->AddMachine(new TheSimsStateMachine(0, 'SIMS'));
    if (0)
    {
        AptHeap()->MallocWrapper(0, 0);
    }

    pMachine->EnableValidateHeapCheck(true);
    pMachine->EnableAutoTestLog(true);

    pManager->AddMachine(new MUStateMachine(0, 'MUST'));
    pManager->AddMachine(new LoadingScreenStateMachine(0, 'LdSc'));
#if defined(EA_PLATFORM_REVOLUTION)
    StateMachine* pTRCStateMachine = pManager->AddMachine(new TRCStateMachine(7, 'TRCS'));
    if (pTRCStateMachine)
    {
        pTRCStateMachine->Disable();
    }

    const unsigned short* pLine1 = _globals.GetNewUIString("ngc_ipl_banner_1", NULL);
    const unsigned short* pLine2 = _globals.GetNewUIString("ngc_ipl_banner_2", NULL);
    EWiiMemoryCard::SetComments(pLine1, pLine2);
    _wiiMemCard.SetLanguage(NGCGetLanguage());
#endif
}

void ESimsApp::SetGameState(OVERALL_GAME_STATE state) { EApp::SetGameState(state); }

void ESimsApp::LoadSimulatorGlobs() { InitPerformanceCounter(); }

void ProfileHook() { aProfile++; }

void ESimsApp::UpdateCheats() const
{
    if (!_pCtrlMan)
    {
        return;
    }

    EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
    if (pCtrl && pCtrl->GetBtnPressedMask(EController::kIgnoreFilters))
    {
        g_playerCheats.Capture(pCtrl);
    }
}

void ESimsApp::UpdateApt() const
{
    if (_globals.IsUIUpdateEnabled())
    {
        _globals._pAptViewer->NewReadController(0, false, 0, true);
        _globals._pAptViewer->UpdateAll();
    }
}

void ESimsApp::UpdateGame() const
{
    if (!g_backgroundSaveInProgress)
    {
        StateMachineManager::UpdateMachines(_dt);
    }

    _gd.CopyrightUpdate(_dt);
}

void ESimsApp::UpdateShaders(float dt) const
{
    float animDt = dt != 0.0f ? dt : _dt;
    float xsfDt = dt != 0.0f ? dt : _dt;
    int hour = 0;
    int minute = 0;
    int weather = 0;

    cSimulator* pSimulator = GetSimulator();
    if (pSimulator && pSimulator->GetMode() == cSimulator::kSimMode)
    {
        if (!pSimulator->IsPausedAtAll() && !pSimulator->IsStopped())
        {
            animDt *= pSimulator->GetSpeedMultiplier();
        }
        else
        {
            animDt = 0.0f;
        }
        xsfDt = animDt;
    }

    WeatherManager* pWeatherManager = GetWeatherManager();
    if (pSimulator && _globals._pCurHouse)
    {
        hour = pSimulator->GetGlobal(cSimulator::kSimGlobalHour);
        minute = pSimulator->GetGlobal(cSimulator::kSimGlobalMinute);
        weather = pWeatherManager->GetWeather();
    }
    else if (pWeatherManager && !pWeatherManager->IsSuspended() && pWeatherManager->IsForceRain())
    {
        hour = pWeatherManager->GetCurrentHour() + GameTime::EpochHour;
        minute = pWeatherManager->GetCurrentMinute() + GameTime::EpochMinute;
        weather = pWeatherManager->GetWeather();
        animDt = pWeatherManager->GetShaderDT();
        xsfDt = pWeatherManager->GetShaderDT();
    }

    EShader::UpdateAll(animDt);
    ERShader::UpdateAll(xsfDt, hour, minute, weather);
}

void ESimsApp::UpdateAudio() const
{
    if (m_appState == E_APPSTATE_NORMAL && GetSoundPlayer())
    {
        GetSoundPlayer()->Update();
    }

    UIAUDIO::Instance()->Update();
    UIAMBIENT::Instance()->Update();
#if !defined(EA_PLATFORM_REVOLUTION)
    _pActualAudio->Update();
#endif
}

static void DrawGame(ERC* prc)
{
    if (_pGfx->FrameBufferClearFlag())
    {
        StateMachineManager::DrawMachines(prc);
    }

    if (_gd.m_bPreDrawStatus && _gd.m_pCAFTarget)
    {
        _gd.m_pCAFTarget->Draw(prc);
    }
    else if (_gd.m_bPreDrawStatus && _gd.m_pCharacterTarget)
    {
        _gd.m_pCharacterTarget->Draw(prc);
    }

    if (_gd.m_bPreDrawStatus && _globals.IsUIDrawEnabled())
    {
        if (_globals.m_pCameraDirector && _globals.m_pCameraDirector->IsInControl() &&
            _globals.m_pCameraDirector->GetLetterBox())
        {
#if defined(EA_PLATFORM_REVOLUTION)
            if (_globals.m_pTRCTarget && !_globals.m_pTRCTarget->IsShowing())
            {
                return;
            }
#else
            return;
#endif
        }

        _globals._pAptViewer->Draw(prc);
    }
}

void ESimsApp::UpdateDraw()
{
#if defined(EA_PLATFORM_REVOLUTION)
    static bool bEnabledHBM;
    static float hbmTime;
#endif

    ERC* prc = m_prc = _pGfx->Open(RC_IMMEDIATE);

#if defined(EA_PLATFORM_REVOLUTION)
    ERLevel* pLevel = _pEngine->GetCurrentLevel();
    if (pLevel)
    {
        bool prevVal = _ngcRenderer.ForceDisableFullSceneAA(true);
        pLevel->DrawToShadowMap(prc);
        _ngcRenderer.ForceDisableFullSceneAA(prevVal);
    }
#endif

    int numOfFullScenePasses = GetCurrentRenderer()->GetNumberOfFullScenePasses();
    for (int i = 0; i < numOfFullScenePasses; i++)
    {
        GetCurrentRenderer()->BeginFullScenePass(i);
        DrawGame(prc);
        StateMachineManager::DrawTopmostMachines(prc);
        _gd.CopyrightDraw(prc);

#if defined(EA_PLATFORM_REVOLUTION)
        if (!bEnabledHBM)
        {
            hbmTime += _dt;
            if (hbmTime > kHomeButtonEnableDelay)
            {
                _wiiHomeButton.Enable();
                bEnabledHBM = true;
            }
        }

        if (bEnabledHBM)
        {
            _wiiHomeButton.UpdateDraw(
                ((EWiiControllerManager*)_pCtrlMan)->WasHomeButtonPressed(true, EControllerManager::kMaxControllers));
        }
#endif

        GetCurrentRenderer()->EndFullScenePass(i);
    }

    _pGfx->Close(prc);
    m_prc = NULL;

    if (m_takeBigScreenshot)
    {
        _pGfx->EndFrame();

#if defined(EA_PLATFORM_PS2)
        char fn[kMaxScreenShotNameLength];
        for (int i = 0;; i++)
        {
            Sprintf(fn, "screenshot%d.tga", i);
            EFile* pFile;
            _eorFileSys.Create(pFile, fn, "r", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0);
            if (!pFile)
            {
                break;
            }

            _eorFileSys.Destroy(pFile);
        }

        _ps2Gfx.BeginScreenShot(fn, m_screenShotTilesX, m_screenShotTilesY);
#endif

        for (int y = m_screenShotTilesY - 1; y >= 0; y--)
        {
            for (int x = 0; x < m_screenShotTilesX; x++)
            {
                EWindow::ScaleForScreenshot(true, m_screenShotTilesX, m_screenShotTilesY, x, y);
                _pGfx->BeginFrame();
                ERC* prc = m_prc = _pGfx->Open(RC_IMMEDIATE);
                EWindow win;
                win.Select(prc);

                DrawGame(prc);
                _pGfx->Close(prc);
                _pGfx->EndFrame();

#if defined(EA_PLATFORM_PS2)
                _ps2Gfx.CaptureScreenShotTile(NULL, x, 0, m_screenShotTilesX, 1, false);
#else
                char fn[kMaxScreenShotNameLength];
                Sprintf(fn, "screenshot-x%dy%d.raw", x + 1, y + 1);
                _pGfx->GetScreenShot(fn);
#endif
            }
#if defined(EA_PLATFORM_PS2)
            _ps2Gfx.WriteScreenShotRow(m_screenShotTilesX, m_screenShotTilesY);
#endif
        }
#if defined(EA_PLATFORM_PS2)
        _ps2Gfx.EndScreenShot();
#endif

        EWindow::ScaleForScreenshot(true, 1, 1, 0, 0);
        _pGfx->BeginFrame();
        ERC* prc = m_prc = _pGfx->Open(RC_IMMEDIATE);
        EWindow win;
        win.Select(prc);
        StateMachineManager::DrawMachines(prc);
        _pGfx->Close(prc);

        EWindow::ScaleForScreenshot(false, 1, 1, 0, 0);
        m_takeBigScreenshot = false;
    }
}

#if defined(EA_PLATFORM_REVOLUTION)
void ESimsApp::UpdateReset() const
{
    if (!_pCtrlMan)
    {
        return;
    }

    if (_pCtrlMan->GetCmdDownAllCtrl(ECTRL_CMD_REBOOT_GAME, NULL, 0))
    {
        gRebootTimer += _dt;
        if (gRebootTimer > kRebootHoldTime)
        {
            _pEngine->ShutdownThreads(false);
            _pEngine->Reboot();
        }
    }
    else
    {
        gRebootTimer = 0.0f;
    }
}
#endif

void ESimsApp::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (m_bOkayToMapController1 && !_pCtrlMan->GetPlayerMapped())
    {
        int mappedController = _globals.TryAutoMapPlayer();
        if (mappedController != -1)
        {
            _globals._pAptViewer->SetUnmappedControllerRead(-1);
        }
    }
#endif

    ProfileHook();
    UpdateCheats();
    UpdateApt();
    UpdateGame();
    UpdateAudio();
    UpdateShaders(0.0f);
    UpdateDraw();
#if defined(EA_PLATFORM_REVOLUTION)
    UpdateReset();
#endif
}

void ESimsApp::PostFrameUpdate()
{
#if defined(EA_PLATFORM_REVOLUTION)
    bool wasHomeButtonPressed =
        ((EWiiControllerManager*)_pCtrlMan)->WasHomeButtonPressed(true, EControllerManager::kMaxControllers);
    if (wasHomeButtonPressed)
    {
        _ngcRenderer.ForceDisableFullSceneAA(true);
        bool bPrev = _ngcRenderer.EnablePrevFrameCopy(true);
        _pGfx->BeginFrame();
        UpdateDraw();
        _pGfx->EndFrame();
        _ngcRenderer.EnablePrevFrameCopy(bPrev);
        _ngcRenderer.ForceDisableFullSceneAA(false);
    }

    _wiiHomeButton.PostFrameUpdate(wasHomeButtonPressed);
#endif
}

void ESimsApp::SetupForMovie() {}

void ESimsApp::CleanupAfterMovie() {}

EAHeap* ESimsApp::GetMovieHeap() { return ResourceHeap(); }

void ESimsApp::TakeBigScreenshot(int tilesX, int tilesY)
{
    m_takeBigScreenshot = true;
    m_screenShotTilesX = tilesX;
    m_screenShotTilesY = tilesY;
}

bool PlayerCheats::Capture(EController* pCtrl)
{
    bool bCheatFound = false;
    unsigned short uNewBtn = pCtrl->GetBtnPressedMask(EController::kIgnoreFilters);
    if (!IsSingleButton(uNewBtn) || !(uNewBtn & _globals.GetAllPlayerCheatsMask()))
    {
        m_bPurgeButtons = true;
        return false;
    }

    float fCurrentMS = 1000.0f * _pClockMan->GetSec(&m_cheatClock);
    bool bTooMuchTimeSinceLastButton = fCurrentMS >= kMaxCheatButtonGapMS + m_fCurrentMS;
    m_fCurrentMS = fCurrentMS;
    if (bTooMuchTimeSinceLastButton)
    {
        m_bPurgeButtons = true;
    }

    if (m_bPurgeButtons)
    {
        PurgeBtnMemory();
    }

    m_btnMemory[m_currentBtnIndex].btn = uNewBtn;
    unsigned short btnMask = CreateBtnMask();
    for (int iPlayerCheat = 0; iPlayerCheat < EGlobal::kNumCheats; iPlayerCheat++)
    {
        if ((btnMask & _globals.GetPlayerCheatsMask(iPlayerCheat)) != _globals.GetPlayerCheatsMask(iPlayerCheat))
        {
            continue;
        }

        int memStart = m_currentBtnIndex;
        while (GetNextIndex(memStart) != m_currentBtnIndex)
        {
            if (!m_btnMemory[memStart].btn || !_globals.GetPlayerCheatsSequence(iPlayerCheat, 0))
            {
                continue;
            }

            bool bSuccess = false;
            int memCur = memStart;
            for (int numCheatBtn = 0; numCheatBtn <= EGlobal::kCheatLength; numCheatBtn++)
            {
                if (!_globals.GetPlayerCheatsSequence(iPlayerCheat, numCheatBtn) ||
                    numCheatBtn == EGlobal::kCheatLength)
                {
                    bSuccess = true;
                    break;
                }

                if (_globals.GetPlayerCheatsSequence(iPlayerCheat, numCheatBtn) != m_btnMemory[memCur].btn)
                {
                    break;
                }

                GetNextIndex(memCur);
            }

            if (bSuccess)
            {
                bCheatFound = true;
                _globals.TogglePlayerCheat(iPlayerCheat);
            }
        }
    }

    if (bCheatFound)
    {
        PurgeBtnMemory();
        return true;
    }

    GetNextIndex(m_currentBtnIndex);
    return false;
}

int PlayerCheats::GetNextIndex(int& index) const
{
    if (++index >= kNumButtons)
    {
        index = 0;
    }
    return index;
}

bool PlayerCheats::IsSingleButton(unsigned short mask) const
{
    bool bOneBitSet = false;
    for (int power = 0; power < 16; power++)
    {
        if ((mask & (1 << power)) == 0)
        {
            continue;
        }

        if (!bOneBitSet)
        {
            bOneBitSet = true;
        }
        else
        {
            bOneBitSet = false;
            break;
        }
    }

    return bOneBitSet;
}

void PlayerCheats::PurgeBtnMemory()
{
    m_bPurgeButtons = false;
    m_currentBtnIndex = 0;
    for (int i = 0; i < kNumButtons; i++)
    {
        m_btnMemory[i].btn = 0;
    }
}

unsigned short PlayerCheats::CreateBtnMask() const
{
    unsigned short mask = 0;
    for (int i = 0; i < kNumButtons; i++)
    {
        mask |= m_btnMemory[i].btn;
    }
    return mask;
}

bool PlayerCheats::IsButtonGapExpired() const { return m_fCurrentMS > kMaxCheatButtonGapMS; }

inline PlayerCheats::~PlayerCheats() {}

inline PlayerCheats::PlayerCheats() : m_currentBtnIndex(0), m_bPurgeButtons(false)
{
    for (int i = 0; i < kNumButtons; i++)
    {
        m_btnMemory[i].btn = 0;
    }
}
