#include "target/game/ui/targets/pz2target.h"
#include "common/base/core/e_debug.h"
#include "target/game/optionsrecon.h"
#include "target/game/ui/core/uirouter.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/camera.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/ui/core/uisupport.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/ui/targets/trctarget.h"
#endif
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/simulator/core/edithdialogprim.h"
#include "target/game/simulator/core/syncaudio.h"
#include "target/game/global.h"
#include "target/game/ui/core/uidb.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/cheats.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/hoodmanager.h"
#include "target/game/pictureinpicture.h"
#include "target/game/simulator/core/tfindres.h"
#include "target/game/ui/targets/hudtarget.h"
#include "common/base/core/e_locstring.h"
#include "common/base/core/e_vec4.h"
#include "target/game/gamedata.h"
#include "target/game/iobject.h"
#include "target/game/cas/casutils.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/ifloor.h"
#include "target/game/eorhouse.h"
#include "target/game/animation/sanimator2.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/resource/e_resloader.h"
#include "target/game/appmain.h"
#include "common/engine/resource/e_rquickdata.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/resource/housedata.h"
#include "common/engine/resource/e_rambientscore.h"
#include "common/engine/resource/genderstrings.h"
#include "common/engine/resource/pdastrings.h"
#include "common/engine/resource/memcardstrings.h"
#include "target/game/simulator/qdata/levellightingdata.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/esim.h"
#include "target/game/interactor/floortile.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/objectiterator.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/simulator/core/spriteidtoresidnode.h"
#include "target/game/e_simsdataman.h"
#include "target/game/isiminstance.h"
#include "target/game/ibasesiminstance.h"
#include "target/game/iobjectman.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/level/e_istaticmodel.h"
#include "target/game/simulator/core/commander.h"
#include "target/game/simhead.h"
#include "target/game/wstringutil.h"
#include "common/base/stdio/ea_printf.h"
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "target/game/assets/datasets.h"
#include "target/game/assets/fonts.h"
#include "target/game/assets/quickdatas.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"
#include "target/game/cas/casmediator.h"

EGlobal _globals;

EVec2 _defULTextureCoord = EVec2(0.0f, 1.0f);
EVec2 _defLRTextureCoord = EVec2(1.0f, 0.0f);

extern const int MAX_INTERACTIONS = 10000;

EVec4 _vBlueBack = EVec4(0.015625f, 0.015625f, 0.332f, 0.33f);
EVec4 _BLUEBLACK = EVec4(0.171875f, 0.140625f, 0.390625f, 1.0f);
EVec4 _WHITE = EVec4(1.0f);
EVec4 _BLACK = EVec4(0.0f, 0.0f, 0.0f, 1.0f);
EVec4 _YELLOW = EVec4(0.86f, 0.86f, 0.16f, 1.0f);
EVec4 _BLUE = EVec4(0.0f, 0.08235f, 0.435294f, 1.0f);
EVec4 _RED = EVec4(0.86f, 0.16f, 0.16f, 1.0f);
EVec4 _GREEN = EVec4(0.16f, 0.86f, 0.16f, 1.0f);
EVec4 _CYAN = EVec4(0.16f, 0.86f, 0.86f, 1.0f);
EVec4 _MAJENTA = EVec4(0.86f, 0.16f, 0.86f, 1.0f);
EVec4 _GREAY = EVec4(0.5f, 0.5f, 0.5f, 1.0f);
EVec4 _LT_GREAY = EVec4(0.75f, 0.75f, 0.75f, 1.0f);
EVec4 _DK_GREAY = EVec4(0.25f, 0.25f, 0.25f, 1.0f);
EVec4 _ORANGE = EVec4(0.992f, 0.773f, 0.259f, 1.0f);
EVec4 _LT_BLUE = EVec4(0.255f, 0.608f, 0.996f, 1.0f);
EVec4 _PRESSED = EVec4(0.46f, 0.66f, 0.46f, 1.0f);

static const unsigned short* const _pEmptyString = (const unsigned short*)L"";
static ELocString _emptyString;

static const int kMaxDefaultStringLength = 1028;
static const int kMaxNghFamilyNameLength = 64;

EGlobal::~EGlobal() {}

EGlobal::EGlobal()
{
    _emptyString.SetPtr(&_pEmptyString);
    _pCurCam = NULL;
    _pSelectedSim = NULL;
    _playerInteractorType[0] = InteractorModule::DIRECT_INTERACTOR;
    _playerInteractorType[1] = InteractorModule::DIRECT_INTERACTOR;
    _pCurHouse = NULL;
    ngh_offset = 0;

    m_pUiData = NULL;
    m_pUrbzUiData = NULL;
    m_pTileData = NULL;
    m_pWhiteShader = NULL;
    m_pBlackShader = NULL;
    m_pFont = NULL;
    m_pFontShadowed = NULL;
    m_pSpriteMan = NULL;
    m_pPiP = NULL;
    m_pVibrate = NULL;
    m_pCheats = NULL;
    m_pCameraDirector = NULL;
    m_pTwoPlayerRecord = NULL;

    m_fastForwardEnable = true;
    m_globPlayerCheats = kInitialCheatValue;
    m_pOptionsRecon = NULL;
    m_waveDataTable = NULL;
    m_pSpriteIdToResId = NULL;
    m_pCASQuickdata = NULL;
    m_pWorldQuickdata = NULL;
    m_pSystemLogger = NULL;
    m_TransitionType = Globs::kTTUninitialized;
    m_PreviousLot = 0;
    m_drawTransparentObjects = eDrawTransparentObjects_none;

    memset(&Cheats, 0, sizeof(Cheats));
#if defined(VERSION_NA)
    strcpy(Cheats.m_ps2SystemExeName, "cdrom0:\\SLUS_212.65;1");
#elif defined(VERSION_EU)
    strcpy(Cheats.m_ps2SystemExeName, "cdrom0:\\SLES_537.18;1");
#else
    strcpy(Cheats.m_ps2SystemExeName, "cdrom0:\\CUST_000.00;1");
#endif

    strcpy(Cheats.m_ps2SystemGameVersion, GAME_VERSION);
    strcpy(Cheats.m_ps2SystemVideoStandard, "NTSC");
    strcpy(Cheats.m_ps2SystemHddPower, "NICHDD");
    strcpy(Cheats.m_debugCheatVersion, CHEAT_VERSION);

    Cheats.m_debugOverrideNghTutorialStage = ECheatVariables::kNoDebugOverride;
    Cheats.m_debugOverrideNghTutorialHouse = ECheatVariables::kNoDebugOverride;
    Cheats.m_debugEnableDisplayAnimNames = false;
    Cheats.m_debugEnableAnimPreloadChecks = false;
    Cheats.m_debugDontCheckSavegameVersion = false;
    Cheats.m_debugEnable3DWallFade = true;
    Cheats.m_debugDisplayPerformanceMetrics = false;
    Cheats.m_debugDisplayTextBoundaries = false;
    Cheats.m_debugDisplayMotiveValues = false;
    Cheats.m_debugDisableEdithDialogs = false;
    Cheats.m_debugEnableModalDialogTimeout = false;
    Cheats.m_debugDisableObjectHighlighting = false;
    Cheats.m_debugEnableAllLotSelectMap = false;
    Cheats.m_debugEnableDignostics = false;
    Cheats.m_enableUnevenTerrain = true;
    Cheats.m_enableIK = false;
    Cheats.m_disableAdditionalRayCasting = false;
    Cheats.m_enableMidFadeFlags = false;
    Cheats.m_enableWin32EmulateXBoxButtons = false;
    Cheats.m_enableWin32EmulateNGCButtons = false;
    Cheats.m_enableWin32EmulatePS2AsiaButtons = false;
    Cheats.m_debugEnableFlashBoundingBoxes = false;
    Cheats.m_debugEnableFlashDebugMessages = false;
    Cheats.m_debugEnableAptDebugger = false;
    Cheats.m_debugEnableHDDSupport = true;
    Cheats.m_debugSkipToLot = ECheatVariables::kNoDebugOverride;
    Cheats.m_debugWantsAndFearsLogAutoCapture = false;
    Cheats.m_cheatEnableFreeItems = false;
    Cheats.m_cheatShowSelectorNames = false;
    Cheats.m_cheatEnableClothingCatalog = false;
    Cheats.m_cheatEnableAllObjectsMoveable = false;
    Cheats.m_cheatIgnoreDamage = false;
    Cheats.m_cheatEnableCheatMenu = false;
    Cheats.m_alternative_blueprint_grid = 0;
    Cheats.m_bUseAlternateMainMenu = false;
    Cheats.m_enableBuildPastFireCode = false;
    Cheats.m_debugSkipAssertWaitForButton = false;
    Cheats.m_debugDefaultVibrationOff = false;
    Cheats.m_debugSequenceLots = false;
    Cheats.m_debugSequenceLotsMinSec = 60.0f;
    Cheats.m_debugSequenceLotsMaxSec = 540.0f;
    Cheats.m_debugSequenceLotsFastForward = false;
    Cheats.m_debugForceAutoSkinchange = false;
    Cheats.m_debugShowMissingAssets = false;
    Cheats.m_debugEnableOverride = true;
    Cheats.m_enableAllInteractors = false;
    Cheats.m_disablePetWantsBalloons = false;
    Cheats.m_enablePlayerSelectablePets = false;
    Cheats.m_casEnableDefaultAsMale = false;
    Cheats.m_casEnableSimNpcEditing = false;
    Cheats.m_casEnableIconEditing = false;
    Cheats.m_casExtraDebugInfo = false;
    Cheats.m_disableShowerCurtain = false;
    Cheats.m_display_game_assets_in_cas = false;
    Cheats.m_casEnableTweaking = false;
    Cheats.m_casEnable = false;
    Cheats.m_disableSlideShow = false;
    Cheats.m_audioEnableSound = true;
    Cheats.m_configForceSyncHeadRevisionQdata = true;
    Cheats.m_configSkipStartupMovies = false;
    Cheats.m_configSkipIntroMovie = true;
    Cheats.m_configSkipMaxisLogo = false;
    Cheats.m_configSkipStartScreen = false;
    Cheats.m_configSkipLotIntro = false;
    Cheats.m_configJuiceDisable = false;
    Cheats.m_disableAllPassiveInfluenceMotives = false;
    Cheats.m_disable_PI_MFJH = false;
    Cheats.m_disable_PI_AllButMFJH = false;
    Cheats.m_traceSetMotiveDelta = false;
    Cheats.m_ShowFireCodeValues = false;
#if defined(EA_PLATFORM_REVOLUTION)
    Cheats.m_StopReadingDPD = false;
    Cheats.m_UseDpdPanning = false;
    Cheats.m_UseMultiPassShaders = true;
    Cheats.m_UseNewShaderSystem = false;
    Cheats.m_UseCPUSmoothSkins = false;
    Cheats.m_UseWiiVertexIntensity = true;
#endif

    m_loadLuaRunScript = false;
    m_bGotoNeighborhoodMode = false;
    m_bGotoStartMode = false;
    m_NeighborhoodHouseNum = kLotFirstBeach;
    m_bStoryModeTransferHouses = false;
    m_StoryModeMoveIntoHouseNum = 0;
    m_TransitionID = 0;
    m_bStoryModeStart = false;
    m_aptUpdateCount = 0;
    ISimsObjectModel::m_pWhiteShader = NULL;
    m_bLanguageSelected = false;
    m_bListenToController = true;
    m_bDisableSave = false;
    m_lastSaveSize = 0;
    m_LastSavePercent = 0;

    _pAptViewer = NULL;
    m_pUIQDTarget = NULL;
    m_pUIDBTarget = NULL;
    m_pRouter = NULL;
    m_pUIAUDIOTarget = NULL;
    m_pUIAnalog = NULL;
    m_pG2DTarget = NULL;
    m_pEdithDialogPrim = NULL;

    m_playerFamilyNumber = 0;
    m_casIntroCamType = CasMediator::kCasModeNewGame;
    m_bKeepCurrentNGHLoaded = false;
    m_nTransitionSelectedNeighborID = 0;
    m_pauseMenuLockout = false;
    m_bAutotestIgnoreModalDialogs = false;
    m_bAutotestTurnOffTheDamnIntroCamBecauseItsFIngBROKEN = false;
}

void EGlobal::SetAuthorModeCheats()
{
    Cheats.m_cheatEnableFreeItems = true;
    Cheats.m_cheatEnableClothingCatalog = true;
    Cheats.m_cheatEnableAllObjectsMoveable = true;
}

unsigned int EGlobal::GetGameFontID() const { return kFont_frankfur; }

void EGlobal::LoadIntroRequirements()
{
    if (!m_pWhiteShader)
    {
        m_pWhiteShader = _shaderman.AddRef(kShader_whiteline, NULL, 0);
    }

    if (!m_pFont)
    {
        m_pFont = _fontman.AddRef(GetGameFontID(), NULL, 0);
        if (m_pFont)
        {
            m_pFont->LoadFont();
        }
    }

    if (!m_pUiData)
    {
        m_pUiData = _quickdataman.AddRef(kQuickData_simsui, NULL, 0);
    }
    if (!m_pUrbzUiData)
    {
        m_pUrbzUiData = _quickdataman.AddRef(kQuickData_urbzui, NULL, 0);
    }
    if (!m_pCASQuickdata)
    {
        m_pCASQuickdata = _quickdataman.AddRef(kQuickData_createasim, NULL, 0);
    }
    if (!m_pOptionsRecon)
    {
        m_pOptionsRecon = new OptionsRecon;
    }

    LoadPreGlobalRequirements();
    if (_pAptViewer)
    {
        return;
    }

    _pAptViewer = CreateAptViewer();
    if (!_pAptViewer)
    {
        return;
    }

    _pAptViewer->Init(NULL);
    _globals._pAptViewer->SetUseButtonFilters(false);

    GetVariableCommandTable::Instance();
    SetVariableCommandTable::Instance();
    GetLocalizableCommandTable::Instance();
    UIUpdateTable::Instance();
    UIDrawTable::Instance();
    UI2D::Instance();
    UI3D::Instance();
    UIAUDIO::Instance();
    UIAMBIENT::Instance();
    SyncAudio::Instance();
    UIUserDrawCBTable::Instance();
    UIDB::UIDBInit();

    if (!m_pRouter)
    {
        m_pRouter = new UIRouter;
    }
    if (!m_pUIQDTarget)
    {
        m_pUIQDTarget = new UIQDTarget;
    }
    if (!m_pUIDBTarget)
    {
        m_pUIDBTarget = new UIDBTarget;
    }
    if (!m_pUIAUDIOTarget)
    {
        m_pUIAUDIOTarget = new UIAUDIOTarget;
    }
    if (!m_pUIAnalog)
    {
        m_pUIAnalog = new UIAnalog;
    }
    if (!m_pUIScreenManager)
    {
        m_pUIScreenManager = new UIScreenManager;
    }
    if (!m_pG2DTarget)
    {
        m_pG2DTarget = new G2DTarget;
    }
    if (!m_pEdithDialogPrim)
    {
        m_pEdithDialogPrim = new EdithDialogPrimitive;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    if (!m_pTRCTarget)
    {
        m_pTRCTarget = new TRCTarget;
    }
#endif

    UIButtonImages::Startup();
    _pAptViewer->Load("s2c_root", true);
    SetUIDrawEnable(false);
    SetUIUpdateEnable(false);

    UI2D* pUI2D = UI2D::Instance();
    if (!pUI2D)
    {
        return;
    }

    const char* const kGlobalShaders = "GlobalShaders";
    pUI2D->InstallEntry("tile_pane_decor_titleboxcap", kShader_tile_pane_decor_titleboxcap, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_fx_tintsquare", kShader_tile_fx_tintsquare, kGlobalShaders, 0);
    pUI2D->InstallEntry("ui-tab_back", kShader_ui_tab_back, kGlobalShaders, 0);
    pUI2D->InstallEntry("ui-tab_front", kShader_ui_tab_front, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel00_corner", kShader_tile_pane_bevel00_corner, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel00_side", kShader_tile_pane_bevel00_side, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel00_fill", kShader_tile_pane_bevel00_fill, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel01_corner", kShader_tile_pane_bevel01_corner, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel01_side", kShader_tile_pane_bevel01_side, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel01_fill", kShader_tile_pane_bevel01_fill, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel02_corner", kShader_tile_pane_bevel02_corner, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel02_side", kShader_tile_pane_bevel02_side, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel02_fill", kShader_tile_pane_bevel02_fill, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel03_corner", kShader_tile_pane_bevel03_corner, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel03_side", kShader_tile_pane_bevel03_side, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel03_fill", kShader_tile_pane_bevel03_fill, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel04_corner", kShader_tile_pane_bevel04_corner, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel04_side", kShader_tile_pane_bevel04_side, kGlobalShaders, 0);
    pUI2D->InstallEntry("tile_pane_bevel04_fill", kShader_tile_pane_bevel04_fill, kGlobalShaders, 0);
}

void EGlobal::LoadPreGlobalRequirements()
{
    Globs::pEORCheats = &Cheats;
    m_pCheats = new ECheats;
    m_pCheats->Init(*this);
}

void EGlobal::SetDefaults()
{
    const ERQTable<WallSet>* pWalTab;
    const ERQTable<FloorSet>* pFloorTab;
    const ERQTable<FenceSet>* pFenceTab;

    _pCurCam = NULL;
    _curGameState = EGameStateId(EGameStateId::kNone);
    _global_house_offx = 0.5f;
    _pSelectedSim = NULL;
    _global_house_offy = 0.5f;
    _pFloorSet = NULL;
    _pWallSet = NULL;
    _pFenceSet = NULL;
    _pCurHouse = NULL;

    if (!m_pTileData)
    {
        m_pTileData = _quickdataman.AddRef(kQuickData_simstiles, NULL, 0);
        m_pTileData->GetTable("WallSet", &pWalTab);
        _pWallSet = pWalTab->pData;
        m_pTileData->GetTable("FloorSet", &pFloorTab);
        _pFloorSet = pFloorTab->pData;
        m_pTileData->GetTable("FenceSet", &pFenceTab);
        _pFenceSet = pFenceTab->pData;
    }

    if (!m_pSpriteIdToResId)
    {
        m_pSpriteIdToResId = _quickdataman.AddRef(kQuickData_simsobjects, NULL, 0);
        E_ASSERT(m_pSpriteIdToResId->GetImage());
    }
    if (!m_waveDataTable)
    {
        m_waveDataTable = _quickdataman.AddRef(kQuickData_simsobjects, NULL, 0);
    }
    if (!m_pWorldQuickdata)
    {
        m_pWorldQuickdata = _quickdataman.AddRef(kQuickData_world, NULL, 0);
    }
    if (!m_pBlackShader)
    {
        m_pBlackShader = _shaderman.AddRef(kShader_blackline, NULL, 0);
    }
    if (!m_pFontShadowed)
    {
        m_pFontShadowed = _fontman.AddRef(_globals.GetGameFontID(), NULL, 0);
    }
    if (!ISimsObjectModel::m_pWhiteShader)
    {
        ISimsObjectModel::m_pWhiteShader = _shaderman.AddRef(kShader_whitelight, NULL, 0);
    }

    if (!m_pSpriteMan)
    {
        m_pSpriteMan = new ESpriteRenderMan;
    }
    if (!m_pPiP)
    {
        m_pPiP = new EPictureInPicture;
    }
    if (!m_pCameraDirector)
    {
        m_pCameraDirector = new CameraDirector;
    }

    m_pVibrate = new EVibrate;
    m_pVibrate->Enable();
    m_pVibrate->TurnOn(0);
    m_pVibrate->TurnOn(1);

    m_drawTransparentObjects = eDrawTransparentObjects_none;
    ESims3DHead::InitShaders();
    m_bGotoNeighborhoodMode = false;
    m_bGotoStartMode = false;

    globs->Startup();
    Globs::pEORGlobals = &_globals;
    SetupSubstitutionStrings();
    InitPlayerCheats();

    if (!_gd.m_pFamilyConstructData)
    {
        _gd.m_pFamilyConstructData = new EFamilyConstructData;
        _gd.m_pFamilyConstructData->m_pFamilyName = new StackString2<256>;

        if (Cheats.m_casEnableDefaultAsMale)
        {
            _gd.m_pFamilyConstructData->m_simCustomData[0].SetCustomSimDescription(new CasSimDescription(true));
        }
    }
}

void EGlobal::SetupSubstitutionStrings()
{
    _sHoursLookup = (const unsigned short*)L"hour";
    _sHours24Lookup = (const unsigned short*)L"hours24";
    _sMinLookup = (const unsigned short*)L"min";
    _sAM_PMLookup = (const unsigned short*)L"am-pm";
    _sNum = (const unsigned short*)L"num";
    _sAmount = (const unsigned short*)L"amount";
    _sName = (const unsigned short*)L"name";
    _sLiquidate = (const unsigned short*)L"liquidate";

    _sDlrSgn = (const unsigned short*)L"$";
    _s1000s = (const unsigned short*)L"1000s";
    _s100s = (const unsigned short*)L"100s";
    _sColon = (const unsigned short*)L":";
    _sComma = (const unsigned short*)L",";
    _sLbrack = (const unsigned short*)L"<";
    _sRbrack = (const unsigned short*)L">";
    _sButtonSymbol = (const unsigned short*)L"b";
    _sNewLine = (const unsigned short*)L"\\n";

    _sAButtNGC = (const unsigned short*)L"X";
#if defined(EA_PLATFORM_REVOLUTION)
    _sBButtNGC = (const unsigned short*)L"Tri";
    _sXButtNGC = (const unsigned short*)L"O";
    _sYButtNGC = (const unsigned short*)L"Sqr";
    _sLButtNGC = (const unsigned short*)L"L1";
    _sRButtNGC = (const unsigned short*)L"R1";
    _sZButtNGC = (const unsigned short*)L"R2";
#else
    _sBButtNGC = (const unsigned short*)L"O";
    _sXButtNGC = (const unsigned short*)L"Tri";
    _sYButtNGC = (const unsigned short*)L"Sqr";
    _sLButtNGC = (const unsigned short*)L"L1";
    _sRButtNGC = (const unsigned short*)L"R1";
    _sZButtNGC = (const unsigned short*)L"L2R2";
#endif
    _sLanalogButtNGC = (const unsigned short*)L"Lanalog";
    _sRanalogButtNGC = (const unsigned short*)L"Ranalog";
    _sSelectButtNGC = (const unsigned short*)L"Select";
    _sStartButtNGC = (const unsigned short*)L"Start";
    _sWallButtonButtNGC = (const unsigned short*)L"WallButton";
    _sCenterCursorButtonButtNGC = (const unsigned short*)L"CenterCursorButton";
    _sDpadButtNGC = (const unsigned short*)L"Dpad";

    _sHungerButtNGC = (const unsigned short*)L"Hunger";
    _sComfortButtNGC = (const unsigned short*)L"Comfort";
    _sHygieneButtNGC = (const unsigned short*)L"Hygiene";
    _sBladderButtNGC = (const unsigned short*)L"Bladder";
    _sEnergyButtNGC = (const unsigned short*)L"Energy";
    _sFunButtNGC = (const unsigned short*)L"Fun";
    _sSocialButtNGC = (const unsigned short*)L"Social";
    _sRoomButtNGC = (const unsigned short*)L"Room";

    _sGButtNGC = (const unsigned short*)L"G";
    _sDButtNGC = (const unsigned short*)L"D";
    _sIButtNGC = (const unsigned short*)L"I";
    _ssxButtNGC = (const unsigned short*)L"sx";
    _sdxButtNGC = (const unsigned short*)L"dx";

    _sDpadUpButtNGC = (const unsigned short*)L"Dpad_UP";
    _sDpadDownButtNGC = (const unsigned short*)L"Dpad_DOWN";
    _sDpadLeftButtNGC = (const unsigned short*)L"Dpad_LEFT";
    _sDpadRightButtNGC = (const unsigned short*)L"Dpad_RIGHT";

    _sThe1TextNGC = (const unsigned short*)L"The1";
    _sThe2TextNGC = (const unsigned short*)L"The2";
    _sThe3TextNGC = (const unsigned short*)L"The3";
    _sButton1NGC = (const unsigned short*)L"Button1";
    _sButton2NGC = (const unsigned short*)L"Button2";
    _sButton3NGC = (const unsigned short*)L"Button3";
#if !defined(EA_PLATFORM_REVOLUTION)
    _sR2ButtPS2 = (const unsigned short*)L"R2";
#endif
}

void EGlobal::Reset()
{
    _pCurCam = NULL;
    SAFE_DEL_REF(m_pUiData);
    SAFE_DEL_REF(m_pUrbzUiData);
    SAFE_DEL_REF(m_pCASQuickdata);
    SAFE_DEL_REF(m_pWorldQuickdata);
    SAFE_DEL_REF(m_pTileData);
    SAFE_DEL_REF(m_pSpriteIdToResId);
    SAFE_DEL_REF(m_waveDataTable);
    SAFE_DEL_REF(m_pWhiteShader);
    SAFE_DEL_REF(m_pBlackShader);
    SAFE_DEL_REF(m_pFont);
    SAFE_DEL_REF(m_pFontShadowed);

    if (_datasetman.GetRef(kDataset_globals))
    {
        _datasetman.DelRef(kDataset_globals, EResourceManager::ENABLE_CACHING);
    }

    SAFE_DEL_REF(ISimsObjectModel::m_pWhiteShader);

    if (m_pCheats)
    {
        m_pCheats->Reset();
        SAFE_DELETE(m_pCheats);
    }

    if (m_pVibrate)
    {
        if (m_pVibrate->IsControllerOn(0))
        {
            m_pVibrate->TurnOff(0);
        }
        if (m_pVibrate->IsControllerOn(1))
        {
            m_pVibrate->TurnOff(1);
        }
        m_pVibrate->Disable();
        SAFE_DELETE(m_pVibrate);
    }

    SAFE_DELETE(m_pPiP);
    SAFE_DELETE(_pCurHouse);
    SAFE_DELETE(m_pSpriteMan);
    SAFE_DELETE(m_pOptionsRecon);
    SAFE_DELETE(m_pCameraDirector);

    ESims3DHead::ResetShaders();
    m_bGotoNeighborhoodMode = false;
    m_bGotoStartMode = false;

    SAFE_DELETE(m_pEdithDialogPrim);
    SAFE_DELETE(m_pG2DTarget);
#if defined(EA_PLATFORM_REVOLUTION)
    SAFE_DELETE(m_pTRCTarget);
#endif
    SAFE_DELETE(m_pUIAnalog);
    SAFE_DELETE(m_pUIAUDIOTarget);
    SAFE_DELETE(m_pUIDBTarget);
    SAFE_DELETE(m_pUIQDTarget);
    SAFE_DELETE(m_pRouter);
    SAFE_DELETE(_gd.m_pM2MTarget);
    SAFE_DELETE(_gd.m_pPAZTarget);
    SAFE_DELETE(_gd.m_pPDSTarget);

    CURTarget::Shutdown();
    UIButtonImages::Shutdown();
    UIDB::UIDBShutdown();
    SyncAudio::Shutdown();
    UIAMBIENT::Shutdown();
    UIUserDrawCBTable::Shutdown();
    UIAUDIO::Shutdown();
    UI3D::Shutdown();
    UI2D::Shutdown();
    UIDrawTable::Shutdown();
    UIUpdateTable::Shutdown();
    SetVariableCommandTable::Shutdown();
    GetVariableCommandTable::Shutdown();

    if (_pAptViewer)
    {
        SAFE_DELETE(_pAptViewer);
    }
}

void EGlobal::SetCurHouse(int house)
{
    SAFE_DELETE(_pCurHouse);
    _pCurHouse = new EHouse(EVec2(_globals._global_house_offx, _globals._global_house_offy), house, NULL, true, true,
                            true, false);
}

void EGlobal::ClearCurHouse() { SAFE_DELETE(_pCurHouse); }

E3DWindow* EGlobal::GetWin()
{
    if (!_pCurCam)
    {
        return NULL;
    }
    return _pCurCam->GetWin();
}

void EGlobal::SetCam(ESimsCam* p0) { _pCurCam = p0; }

ESimsCam* EGlobal::GetCam() { return _pCurCam; }

void EGlobal::SetCameraDirector(CameraDirector* p0) { _pCurCameraDirector = p0; }

void EGlobal::UpdateCamera()
{
    if (_pCurCameraDirector)
    {
        _pCurCameraDirector->Update();
    }

    if (_pCurCam)
    {
        _pCurCam->Update();
    }
}

void EGlobal::TransformToWorld(const EVec2& vScreenIn, EVec3& vWorldOut)
{
    if (GetWin())
    {
        GetWin()->TransformToWorld(vScreenIn, vWorldOut);
    }
}

ELocString EGlobal::GetLiveModeMenuUIString(const char*) const { return _emptyString; }

ELocString EGlobal::HouseNameText(const char* pRef)
{
    if (!pRef)
    {
        return _emptyString;
    }

    const ERQTable<HouseData>* pTab;
    m_pUrbzUiData->GetTable("HouseData", &pTab);
    const HouseData* pData = NULL;
    _globals.m_pUrbzUiData->GetRow(pTab, pRef, &pData);
    if (pData == NULL)
    {
        return _emptyString;
    }
    else
    {
        return pData->houseName;
    }
}

ELocString EGlobal::HouseIntroText(const char*) const { return _emptyString; }

unsigned int EGlobal::GetHouseLevelId(const char* houseName)
{
    if (houseName)
    {
        const ERQTable<HouseData>* pTab;
        m_pUrbzUiData->GetTable("HouseData", &pTab);
        const HouseData* pData;
        _globals.m_pUrbzUiData->GetRow(pTab, houseName, &pData);
        if (pData)
        {
            return pData->lotType;
        }
    }

    return 0;
}

unsigned int EGlobal::GetHouseGrassShaderId(const char* houseName)
{
    if (houseName)
    {
        const ERQTable<HouseData>* pTab;
        m_pUrbzUiData->GetTable("HouseData", &pTab);
        const HouseData* pData;
        _globals.m_pUrbzUiData->GetRow(pTab, houseName, &pData);
        if (pData)
        {
            return pData->grassShader;
        }
    }

    return 0;
}

const Level::LightingSequence* EGlobal::GetHouseLightingSequence(int lotNum) const
{
    const ERQTable<Level::WorldData>* pWorldDataTable = NULL;
    _globals.m_pWorldQuickdata->GetTable("WorldData", &pWorldDataTable);
    // POTENTIAL RETAIL BUG: should be <=
    if (pWorldDataTable->uNumRows < 1 || pWorldDataTable->pData->levelData.size() < lotNum - 1)
    {
        return _globals.GetDefaultLightingSequence();
    }

    const Level::LevelData* pLevelData = &pWorldDataTable->pData->levelData[lotNum - 1];
    return pLevelData->lighting;
}

const Level::LightingSequence* EGlobal::GetCurrentHouseLightingSequence() const
{
    if (!_pCurHouse)
    {
        return GetDefaultLightingSequence();
    }
    return GetHouseLightingSequence(_pCurHouse->GetLotNum());
}

const Level::LightingSequence* EGlobal::GetDefaultLightingSequence() const
{
    const ERQTable<Level::LightingSequence>* pLevelLightingSequenceTable = NULL;
    _globals.m_pWorldQuickdata->GetTable("LevelLightingSequence", &pLevelLightingSequenceTable);
    if (!pLevelLightingSequenceTable)
    {
        return NULL;
    }

    const Level::LightingSequence* pLightingSequenceData = NULL;
    _globals.m_pWorldQuickdata->GetRow(pLevelLightingSequenceTable, "Default", &pLightingSequenceData);
    return pLightingSequenceData;
}

const Level::LevelData* EGlobal::GetLevelData(int lotNum) const
{
    const ERQTable<Level::WorldData>* pWorldDataTable = NULL;
    _globals.m_pWorldQuickdata->GetTable("WorldData", &pWorldDataTable);
    // POTENTIAL RETAIL BUG: should be <=
    if (pWorldDataTable->uNumRows < 1 || pWorldDataTable->pData->levelData.size() < lotNum - 1)
    {
        return NULL;
    }

    const Level::LevelData* pLevelData = &pWorldDataTable->pData->levelData[lotNum - 1];
    return pLevelData;
}

const Level::LevelData* EGlobal::GetCurrentLevelData() const
{
    if (!_pCurHouse)
    {
        return NULL;
    }
    return GetLevelData(_pCurHouse->GetLotNum());
}

const Level::WorldData* EGlobal::GetWorldData() const
{
    const ERQTable<Level::WorldData>* pWorldDataTable = NULL;
    _globals.m_pWorldQuickdata->GetTable("WorldData", &pWorldDataTable);
    if (pWorldDataTable->uNumRows == 0)
    {
        return NULL;
    }
    return (const Level::WorldData*)pWorldDataTable->pData;
}

struct NewUIStrings
{ ELocString string; };

struct WantItem
{
    unsigned short id;
    ELocString string;
    unsigned int icon;
};

struct WantCategory
{
    int categoryId;
    VECTOR<WantItem> items;
};

ELocString EGlobal::GetNewUIString(const char* pRef, const char* pDefault)
{
    if (pRef)
    {
        const ERQTable<NewUIStrings>* pTab;
        m_pUrbzUiData->GetTable("NewUIStrings", &pTab);
        const NewUIStrings* pData;
        _globals.m_pUrbzUiData->GetRow(pTab, pRef, &pData);

        if (!pData && !pDefault)
        {
            _globals.m_pUrbzUiData->GetRow(pTab, "deprecated_string_message", &pData);
        }
        // POTENTIAL RETAIL BUG: default wins over pData
        else if (pDefault && strlen(pDefault) < kMaxDefaultStringLength)
        {
            unsigned short msgBufW[kMaxDefaultStringLength];
            const unsigned short* pMsg = msgBufW;
            CopyCharStrToWString(pDefault, msgBufW, sizeof(msgBufW));

            ELocString defaultStr;
            defaultStr.SetPtr(&pMsg);
            return defaultStr;
        }

        if (pData)
        {
            return pData->string;
        }
    }

    return _emptyString;
}

ELocString EGlobal::GetGenderString(const char* pRef, bool bMale)
{
    unsigned int index;
    const ERQTable<GenderStrings>* pTab;
    const GenderStrings* pData;
    ELocString msgNotFound = _globals.GetNewUIString("deprecated_string_message", NULL);

    if (pRef && !strncmp("GS", pRef, 2) && strlen(pRef) == 4 && isdigit(pRef[2]) && isdigit(pRef[3]))
    {
        index = 0;
        Sscanf(pRef + 2, "%d", &index);
        if (index < 100)
        {
            m_pUrbzUiData->GetTable("GenderStrings", &pTab);
            _globals.m_pUrbzUiData->GetRow(pTab, pRef, &pData);
            if (!pData)
            {
                return msgNotFound;
            }
            if (bMale)
            {
                return pData->maleString;
            }
            return pData->femaleString;
        }
    }

    return msgNotFound;
}

ELocString EGlobal::GetPDAString(const char* pRef)
{
    if (pRef)
    {
        const ERQTable<PDAStrings>* pTab;
        m_pUrbzUiData->GetTable("PDAStrings", &pTab);
        const PDAStrings* pData = NULL;
        _globals.m_pUrbzUiData->GetRow(pTab, pRef, &pData);
        if (pData)
        {
            return pData->string;
        }
    }

    return _emptyString;
}

ELocString EGlobal::GetWantFearCategoryString(int categoryId, int itemId)
{
    const ERQTable<WantCategory>* catTable;
    m_pUrbzUiData->GetTable("WantCategory", &catTable);

    if (catTable)
    {
        const WantCategory* pData = catTable->pData;
        for (int i = 0; i < (int)catTable->uNumRows; i++)
        {
            if (pData[i].categoryId != categoryId)
            {
                continue;
            }

            const VECTOR<WantItem>& items = pData[i].items;
            for (int nextItem = 0; nextItem < items.size(); nextItem++)
            {
                if (items[nextItem].id == itemId)
                {
                    return items[nextItem].string;
                }
            }
            break;
        }
    }

    return _emptyString;
}

RelationshipTable* EGlobal::GetRelationshipTableRow(unsigned int guid)
{
    if (guid)
    {
        const ERQTable<RelationshipTable>* pTab;
        m_pUrbzUiData->GetTable("RelationshipTable", &pTab);
        if (pTab)
        {
            const RelationshipTable* pData = pTab->pData;
            for (int i = 0; i < (int)pTab->uNumRows; i++)
            {
                if (pData[i].simGUID == guid)
                {
                    return (RelationshipTable*)&pData[i];
                }
            }
        }
    }

    return NULL;
}

ELocString EGlobal::GetMemCardString(const char* pRef)
{
    if (pRef)
    {
        const ERQTable<MemCardStrings>* pTab;
        m_pUrbzUiData->GetTable("MemCardStrings", &pTab);
        const MemCardStrings* pData;
        _globals.m_pUrbzUiData->GetRow(pTab, pRef, &pData);
        if (pData)
        {
            return pData->string;
        }
    }

    return _emptyString;
}

void EGlobal::GetNghFamilyName(BString2& name) const
{
    if (!name.length())
    {
        return;
    }
    if (name[0] != '#')
    {
        return;
    }

    char buffer[kMaxNghFamilyNameLength];
    int i = 0;
    const unsigned short* ptr = name.c_str() + 1;
    unsigned short* newName = new unsigned short[name.length() + 1];
    while (i < kMaxNghFamilyNameLength)
    {
        newName[i] = *ptr;
        if (!(buffer[i] = *ptr))
        {
            break;
        }
        i++;
        ptr++;
    }

    name = newName;
    delete[] newName;
}

void EGlobal::GetNghHouseName(BString2& name)
{
    if (!name.length())
    {
        return;
    }
    if (name[0] != '#')
    {
        return;
    }

    const ERQTable<HouseData>* pTab;
    const HouseData* pData;
    static const size_t kBufferSize = 64;
    char buffer[kBufferSize];
    m_pUrbzUiData->GetTable("HouseData", &pTab);

    int i = 0;
    const unsigned short* ptr = name.c_str() + 1;
    unsigned short* newName = new unsigned short[name.length() + 1];
    for (; i < kBufferSize; i++, ptr++)
    {
        newName[i] = *ptr;
        if (!(buffer[i] = *ptr))
        {
            break;
        }
    }

    _globals.m_pUrbzUiData->GetRow(pTab, buffer, &pData);
    if (pData)
    {
        name = pData->houseName;
    }
    else
    {
        name = newName;
    }

    delete[] newName;
}

struct ShiftJISMapping
{
    unsigned short unicode;
    unsigned short shiftJIS;
};

static const int kShiftJISLeadByte = 0x82;
static const int kShiftJISUpperA = 0x60;
static const int kShiftJISLowerA = 0x81;
static const int kShiftJISZero = 0x4F;
static const unsigned short kShiftJISAsterisk = 0x9681;

size_t EGlobal::ConvertToShiftJIS(const unsigned short* src, unsigned short* dst, size_t dstSize) const
{
    const ERQTable<ShiftJISMapping>* pTab;
    m_pUiData->GetTable("Shift_JISMapping", &pTab);

    const ShiftJISMapping* pMappings = pTab->pData;
    int numMappings = pTab->uNumRows;
    int i = 0;
    size_t bytesLeft = dstSize;
    dst[0] = 0;

    while (bytesLeft >= 2 * sizeof(*dst) && src[i])
    {
        unsigned short sjis = kShiftJISAsterisk;
        if (src[i] >= 'A' && src[i] <= 'Z')
        {
            sjis = (src[i] - 'A' + kShiftJISUpperA) << 8;
            sjis |= kShiftJISLeadByte;
        }
        else if (src[i] >= 'a' && src[i] <= 'z')
        {
            sjis = (src[i] - 'a' + kShiftJISLowerA) << 8;
            sjis |= kShiftJISLeadByte;
        }
        else if (src[i] >= '0' && src[i] <= '9')
        {
            sjis = (src[i] - '0' + kShiftJISZero) << 8;
            sjis |= kShiftJISLeadByte;
        }
        else if (src[i] == '\n')
        {
            sjis = src[i];
        }
        else
        {
            for (int j = 0; j < numMappings; j++)
            {
                if (pMappings[j].unicode == src[i])
                {
                    sjis = pMappings[j].shiftJIS;
                    break;
                }
            }
        }

        dst[i++] = sjis;
        bytesLeft -= sizeof(*dst);
    }

    size_t length = i * sizeof(*dst);
    if (length < dstSize)
    {
        dst[i] = 0;
    }
    return length;
}

int EGlobal::GetFloorIndex(const FloorTile* pTile) const
{
    const VECTOR<FloorTile*>& tiles = *_pFloorSet;
    int iSize = tiles.size();
    for (int i = 0; i < iSize; i++)
    {
        if (tiles[i] == pTile)
        {
            return i;
        }
    }

    return 0;
}

int EGlobal::GetWallIndex(const WallTile* pTile) const
{
    const VECTOR<WallTile*>& tiles = *_pWallSet;
    int iSize = tiles.size();
    for (int i = 0; i < iSize; i++)
    {
        if (tiles[i] == pTile)
        {
            return i;
        }
    }

    return 0;
}

inline cXPerson* EGlobal::GetSelectedPerson() const { return _pSelectedSim; }

void EGlobal::SetSelectedPerson(cXPerson* newSelection)
{
    if (!newSelection)
    {
        _pSelectedSim = NULL;
        GetSimulator()->SetGlobal(cSimulator::kSimGlobalSelectedSimID, 0);
    }

    cXPerson* cursel = _pSelectedSim; // POTENTIAL RETAIL BUG: already NULL when deselecting
    if (cursel == newSelection)
    {
        return;
    }

    if (cursel)
    {
        cursel->SetHilite(cursel->GetHilite() & ~cXObject::kMF_HiliteSelected);
        cursel->GetSAnimator()->SetPlayerControl(false);
    }

    if (newSelection)
    {
        _pSelectedSim = newSelection;
        newSelection->SetHilite(newSelection->GetHilite() | cXObject::kMF_HiliteSelected);
        newSelection->GetSAnimator()->SetPlayerControl(true);
        newSelection->GetESimPerson()->GrabPlumbBob(newSelection->GetESimPerson());
        newSelection->GetSAnimator()->ResetAwarenessManager();
    }

    if (_gd.m_pH2DTarget)
    {
        _gd.m_pH2DTarget->SelectedPersonChanged(newSelection);
    }

    signed short playerObjectId = 0;
    if (_pSelectedSim)
    {
        playerObjectId = _pSelectedSim->GetID();
    }

    GetSimulator()->SetGlobal(cSimulator::kSimGlobalSelectedSimID, playerObjectId);

    if (_pSelectedSim)
    {
        GetNeighborhood()->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarPlayer1NeighborID,
                                              _pSelectedSim->GetNeighborID());
    }
    GetSimulator()->SetGlobal(cSimulator::kSimGlobalSelectedSimID, playerObjectId);
}

bool EGlobal::IsPlayerInSocialMode(int) const
{
    cXPerson* pSelectedPerson = GetSelectedPerson();
    return !pSelectedPerson ? false : pSelectedPerson->IsInSocialMode();
}

int EGlobal::GetFamilyIndexOfPerson(ObjectModule* pObjMod, Family* family, const cXPerson* sel) const
{
    if (!sel)
    {
        return -1;
    }

    int n = family->CountMembers();
    for (int i = 0; i < n; i++)
    {
        if (pObjMod->GetPersonByGUID(family->GetIndexedMember(i)->GetGUID()) == sel)
        {
            return i;
        }
    }

    return -1;
}

cXPerson* EGlobal::FindNextInFamily(Family* family, int startIndex, cXPerson* sel, bool includeAtWork)
{
    ObjectModule* pObjMod = GetObjectModule();
    int n = family->CountMembers();
    for (int j = startIndex + 1; j < n; j++)
    {
        cXPerson* newSel = pObjMod->GetPersonByGUID(family->GetIndexedMember(j)->GetGUID());
        if (!newSel || newSel->GetID() != newSel->GetData(cXObject::kObjDataObjectID) || newSel == sel ||
            newSel->GetMiscFlag(cXObject::kMF_Dead))
        {
            continue;
        }

        if (!includeAtWork)
        {
            if (!newSel->IsSelectableByPlayer())
            {
                continue;
            }
        }
        else if (!newSel->IsSelectableByPlayer() && newSel->IsInWorld() == true)
        {
            continue;
        }
        return newSel;
    }

    return NULL;
}

void EGlobal::AdvanceSelectedPerson()
{
    ObjectModule* pObjMod = GetObjectModule();
    if (!pObjMod || !pObjMod->IsSelectionSwitchingAllowed())
    {
        return;
    }

    cXPerson* sel = FindNextSelectablePerson(_globals._pSelectedSim, false);
    if (sel)
    {
        SetSelectedPerson(sel);
    }
}

cXPerson* EGlobal::FindNextSelectablePerson(cXPerson* sel, bool includeAtWork)
{
    ObjectModule* pObjMod = GetObjectModule();
    if (!pObjMod || !pObjMod->IsSelectionSwitchingAllowed())
    {
        return NULL;
    }

    int numFamilies = GetNeighborhood()->GetNumFamilies();
    int curFamilyNum;
    int curFamilyIndex = -1;
    cXPerson* ret = NULL;

    if (sel)
    {
        for (curFamilyNum = 0; curFamilyNum < numFamilies; curFamilyNum++)
        {
            curFamilyIndex = GetFamilyIndexOfPerson(pObjMod, GetNeighborhood()->GetFamilyByIndex(curFamilyNum), sel);
            if (curFamilyIndex >= 0)
            {
                break;
            }
        }

        if (curFamilyIndex < 0)
        {
            curFamilyNum = 0;
            curFamilyIndex = -1;
        }
    }
    else
    {
        curFamilyNum = 0;
        curFamilyIndex = -1;
    }

    ret = FindNextInFamily(GetNeighborhood()->GetFamilyByIndex(curFamilyNum), curFamilyIndex, sel, includeAtWork);
    if (ret)
    {
        return ret;
    }

    for (int i = 1; i < numFamilies + 1; i++)
    {
        Family* nextFamily = GetNeighborhood()->GetFamilyByIndex((curFamilyNum + i) % numFamilies);
        ret = FindNextInFamily(nextFamily, -1, sel, includeAtWork);
        if (ret)
        {
            return ret;
        }
    }

    return NULL;
}

bool EGlobal::SelectPrevInFamily(Family* family, int startIndex)
{
    ObjectModule* pObjMod = GetObjectModule();
    int n = family->CountMembers();
    if (startIndex == -1)
    {
        startIndex = n;
    }

    for (int j = startIndex - 1; j >= 0; j--)
    {
        cXPerson* newSel = pObjMod->GetPersonByGUID(family->GetIndexedMember(j)->GetGUID());
        if (newSel && newSel->GetID() == newSel->GetData(cXObject::kObjDataObjectID) && newSel != GetSelectedPerson() &&
            !newSel->GetMiscFlag(cXObject::kMF_Dead) && newSel->IsInWorld() &&
            !newSel->GetData(cXObject::kObjDataHidden) && newSel->IsSelectableByPlayer())
        {
            SetSelectedPerson(newSel);
            return true;
        }
    }

    return false;
}

void EGlobal::ReverseSelectedPerson()
{
    ObjectModule* pObjMod = GetObjectModule();
    if (!pObjMod || !pObjMod->IsSelectionSwitchingAllowed())
    {
        return;
    }

    cXPerson* sel = _globals._pSelectedSim;
    int numFamilies = GetNeighborhood()->GetNumFamilies();
    int curFamilyNum;
    int curFamilyIndex = -1;

    for (curFamilyNum = 0; curFamilyNum < numFamilies; curFamilyNum++)
    {
        curFamilyIndex = GetFamilyIndexOfPerson(pObjMod, GetNeighborhood()->GetFamilyByIndex(curFamilyNum), sel);
        if (curFamilyIndex >= 0)
        {
            break;
        }
    }
    if (curFamilyIndex < 0)
    {
        curFamilyNum = 0;
        curFamilyIndex = -1;
    }

    if (SelectPrevInFamily(GetNeighborhood()->GetFamilyByIndex(curFamilyNum), curFamilyIndex))
    {
        return;
    }

    for (int i = 1; i < numFamilies + 1; i++)
    {
        Family* nextFamily = GetNeighborhood()->GetFamilyByIndex((curFamilyNum - i + numFamilies) % numFamilies);
        if (SelectPrevInFamily(nextFamily, -1))
        {
            return;
        }
    }

    SetSelectedPerson(sel);
}

void EGlobal::GetCursorPosAsFtile(FTilePt& pOut) const
{
    EVec3 vcurspos(0.0f);
    InteractorModule::Interactor* pInteractor =
        InteractorModule::InteractorManager::GetSingleton()->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
    if (pInteractor)
    {
        vcurspos = pInteractor->GetPos();
    }

    float fy = vcurspos[0] - _globals._global_house_offx;
    float fx = vcurspos[1] - _globals._global_house_offy;

    int xint = fx;
    int yint = fy;

    if (fx - (int)fx >= 0.5)
    {
        xint++;
    }
    if (fy - (int)fy >= 0.5)
    {
        yint++;
    }

    pOut.Set(xint, yint);
}

void EGlobal::DestroyInstance(IBaseSimInstance** ppInstance)
{
    if (*ppInstance)
    {
        ISimInstance* pInstance = (*ppInstance)->GetSimInstance();
        if (_pSelectedSim == pInstance->GetXOb())
        {
            _pSelectedSim = NULL;
        }

        _pCurHouse->GetRLevel()->RemoveInstance(pInstance);
        pInstance->CleanupStuff(_pCurHouse->GetRLevel());
        pInstance->RemoveSubModelsFromHouse(_pCurHouse->GetRLevel());
        _pCurHouse->m_pObjectMan->FreeSimsObjectInstance(pInstance);
    }
    *ppInstance = NULL;
}

void EGlobal::AllocInstance(cXObject* pObject)
{
    if (pObject->GetSelector()->GetIsPerson())
    {
        return;
    }

    if (!pObject->GetISimInstance())
    {
        ISimInstance* pInst = _pCurHouse->m_pObjectMan->AddObject(pObject, _pCurHouse->GetRLevel());
        pObject->SetISimInstance(pInst);
    }
    else
    {
        pObject->GetISimInstance()->SetObjOrient();
    }
}

void EGlobal::AllocPersonInstance(cXPerson* pPerson) const
{
    if (!_globals._pCurHouse || !_globals._pCurHouse->m_pObjectMan || !_globals._pCurHouse->GetRLevel())
    {
        return;
    }

    cXObject* pObj = NULL;
    ESim* pSim = new ESim(pPerson);
    if (!pSim)
    {
        return;
    }

    _globals._pCurHouse->m_pObjectMan->AttachObject(pSim);
    _globals._pCurHouse->GetRLevel()->InsertInstance(pSim, NULL);

    pObj = pPerson->GetObject();
    EIStaticModel* shadow = pSim->GetShadow();
    if (shadow)
    {
        shadow->m_instanceFlags |= E_INSTANCE_SHADOW;
        _globals._pCurHouse->GetRLevel()->InsertInstance(shadow, NULL);
        shadow->RegisterThisSideFn((unsigned int)pObj, ThisSide);
        shadow->RegisterHiddenFn((unsigned int)pObj, Hidden);
    }

    pSim->RegisterThisSideFn((unsigned int)pObj, ThisSide);
    pSim->RegisterHiddenFn((unsigned int)pObj, Hidden);
    pPerson->SetISimInstance(pSim);
    pPerson->SetESimPerson(pSim);
}

ESpriteRender* EGlobal::AllocSpriteRenderer(cXObject* pSprite) { return m_pSpriteMan->AddSprite(pSprite); }

void EGlobal::FreeSpriteRenderer(cXObject* pObj)
{
    if (m_pSpriteMan)
    {
        m_pSpriteMan->MarkSprite(pObj);
    }
}

void EGlobal::UpdateSpriteRenderer(SpriteSlot* pSprite) { m_pSpriteMan->SetSprite(pSprite); }

const SpriteIdToResIdNode* EGlobal::ConvertSpriteIdToResId(unsigned int id)
{
    const ERQTable<SpriteIdToResIdNode>* pTab;
    m_pSpriteIdToResId->GetTable("SpriteIdToResIdNode", &pTab);
    const SpriteIdToResIdNode* pData = FindRes(pTab->pData, pTab->pData + pTab->uNumRows, id);
    return pData;
}

ECntrMdlLkupTable& EGlobal::GetCounterModelTable()
{
    const ERQTable<ECntrMdlLkupTable>* pTab;
    m_pSpriteIdToResId->GetTable("ECntrMdlLkupTable", &pTab);
    return *(ECntrMdlLkupTable*)pTab->pData;
}

void EGlobal::LoadSelectorData(ObjSelector* sel, bool bWait) const { _simsdataman.LoadSelectorData(sel, bWait); }

void EGlobal::UnloadSelectorData(ObjSelector* sel) const { _simsdataman.UnloadSelectorData(sel, true); }

void OrientObjectInstance(cXObject* pObj)
{
    if (pObj->GetISimInstance())
    {
        pObj->GetISimInstance()->SetObjOrient();
    }
}

ISimInstance* GetObjectInstance(cXObject* pObj) { return pObj ? pObj->GetISimInstance() : NULL; }

void EGlobal::RecalcHouse()
{
    if (_pCurHouse)
    {
        _pCurHouse->ReCalcHouse();
        _pCurHouse->m_pObjectMan->PostLoad();
    }
}

void EGlobal::BeginSaveGame() const
{
    if (_app.IsCallingThread())
    {
        _pGfx->Flush();
        _pResLoader->FlushCommandQueue();
    }

    _pGfx->Flush();

    if (_globals._pCurHouse && _globals._curGameState == EGameStateId::kLiveMode)
    {
        _globals._pCurHouse->DestroyWalls();
        EIFloor::DestroyFloors();
    }

    SAnimator2::SetWallArrayDirty();
}

void EGlobal::EndSaveGame() const
{
    if (_globals._pCurHouse)
    {
        _globals._pCurHouse->ReCalcHouse();
    }
    SAnimator2::SetWallArrayDirty();
}

void CollectInteractionsForObject(cXObject* pXObj, InteractionList& mInteractions, int maxToAdd)
{
    if (pXObj == NULL || _globals._pSelectedSim == NULL)
    {
        return;
    }
    CollectInteractionsForObject(pXObj, mInteractions, _globals._pSelectedSim, maxToAdd, false);
}

void CollectInteractionsForObject(cXObject* pXObj,
                                  InteractionList& mInteractions,
                                  cXPerson* pPerson,
                                  int maxToAdd,
                                  bool bSameTileOnlyInDC)
{
    if (pXObj == NULL || pPerson == NULL)
    {
        return;
    }

    int originalSize = mInteractions.size();
    if (pXObj->IsMultiTile())
    {
        ObjDefinition* pDef = pXObj->GetDef();
        int groupId = pDef->interactionGroup;
        bool isInteractionGroupLead = groupId < 0;
        bool bMt = pDef->pResData ? pDef->pResData->bIsMtModelMtObj != 0 : false;
        cXMTObject* mtobj = pXObj->GetMTObject();
        if (!mtobj->IsDynamic() && pDef->guid != kGUID_cursor_tile && pDef->guid != kGUID_cursor_wall && !bMt)
        {
            for (mtobj = mtobj->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
            {
                if (mtobj->GetDef()->interactionGroup < 0)
                {
                    ObjTestSim testSim1(pPerson, mtobj);
                    testSim1.AppendInteractionsForMenu(mInteractions, maxToAdd, bSameTileOnlyInDC);
                    if ((int)(mInteractions.size() - originalSize) >= maxToAdd)
                    {
                        return;
                    }
                }
            }

            return;
        }

        if (isInteractionGroupLead)
        {
            for (mtobj = mtobj->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
            {
                ObjDefinition* pDef2 = mtobj->GetDef();
                int groupId2 = pDef2->interactionGroup;
                if (EABS(groupId2) == EABS(groupId) && mtobj->GetDef()->interactionGroup < 0)
                {
                    ObjTestSim testSim1(pPerson, mtobj);
                    testSim1.AppendInteractionsForMenu(mInteractions, maxToAdd, bSameTileOnlyInDC);
                    if ((int)(mInteractions.size() - originalSize) >= maxToAdd)
                    {
                        return;
                    }
                }
            }

            return;
        }

        ObjTestSim testSim1(pPerson, pXObj);
        testSim1.AppendInteractionsForMenu(mInteractions, maxToAdd, bSameTileOnlyInDC);
        return;
    }

    ObjTestSim testSim1(pPerson, pXObj);
    testSim1.AppendInteractionsForMenu(mInteractions, maxToAdd, bSameTileOnlyInDC);
}

bool EGlobal::CheckForZeroExtentOverride(const CTilePt& pt, const cXObject* pObjToIgnore) const
{
    ObjectIterator i(pt, ObjectIterator::kAll);
    for (; !i.finished(); ++i)
    {
        cXObject* pTempOb = *i;
        if (pTempOb != pObjToIgnore && (pTempOb->GetDef()->miscFlags & kObjDefMiscFlagZeroExtentOverrideMask))
        {
            return true;
        }
    }

    return false;
}

bool EGlobal::CheckForZeroExtentOverride(cXObject* pObj) const
{ return (pObj->GetDef()->miscFlags & kObjDefMiscFlagZeroExtentOverrideMask) != 0; }

void EGlobal::SetBackgroundColor(float r, float g, float b) const
{
    EVec3 old_background_color;
    int old_background_alpha;
    _pGfx->GetBackgroundColor(old_background_color, old_background_alpha);
    _pGfx->SetBackgroundColor(EVec3(r, g, b), old_background_alpha, _pGfx->FrameBufferClearRequestFlag());
}

void EGlobal::ResetBackgroundColor() const
{ _pGfx->SetBackgroundColor(EVec3(0.0f, 0.0f, 0.0f), 0, _pGfx->FrameBufferClearRequestFlag()); }

void EGlobal::UseOptionsScreenAdjustXY() const
{
    bool bChanged = false;
    signed char nX = _globals.m_pOptionsRecon->m_nScreenAdjustX;
    if (nX < -OptionsRecon::kMaxScreenAdjust)
    {
        nX = -OptionsRecon::kMaxScreenAdjust;
        bChanged = true;
    }
    else if (nX > OptionsRecon::kMaxScreenAdjust)
    {
        nX = OptionsRecon::kMaxScreenAdjust;
        bChanged = true;
    }

    signed char nY = _globals.m_pOptionsRecon->m_nScreenAdjustY;
    if (nY < -OptionsRecon::kMaxScreenAdjust)
    {
        nY = -OptionsRecon::kMaxScreenAdjust;
        bChanged = true;
    }
    else if (nY > OptionsRecon::kMaxScreenAdjust)
    {
        nY = OptionsRecon::kMaxScreenAdjust;
        bChanged = true;
    }

    if (bChanged)
    {
        _globals.m_pOptionsRecon->m_nScreenAdjustX = nX;
        _globals.m_pOptionsRecon->m_nScreenAdjustY = nY;
    }

    _pGfx->SetScreenXOffset(nX);
    _pGfx->SetScreenYOffset(nY);
}

unsigned int EGlobal::GetPlayerCheats() const { return m_globPlayerCheats; }

bool EGlobal::IsPlayerCheatOn(int nCheat) const { return (m_globPlayerCheats & (1 << nCheat)) != 0; }

void EGlobal::TogglePlayerCheat(int cheat)
{
    if (cheat == kPlayerCheatUnknown23)
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_aspiration_wheel);
        return;
    }

    m_globPlayerCheats ^= 1 << cheat;
    bool bCheatIsOn = IsPlayerCheatOn(cheat);
    if (bCheatIsOn && (cheat == kPlayerCheatBonusBlouse1 || cheat == kPlayerCheatBonusBlouse2 ||
                       cheat == kPlayerCheatBonusJumpsuit || cheat == kPlayerCheatTikiHead))
    {
        if (_gd.m_pCharacterTarget && !CasUtils::UseArchetype())
        {
            _gd.m_pCharacterTarget->AddBonusClothingItem(cheat);
        }
        else
        {
            bCheatIsOn = false;
        }
    }

    if (Globs::pSound)
    {
        if (bCheatIsOn)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_shimmer);
        }
        else
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_nemesis_lose);
        }
    }
}

#define SET_CHEAT_SEQUENCE(cheat, btn0, btn1, btn2, btn3, btn4) \
    m_globCheatSequence[cheat][0] = btn0;                       \
    m_globCheatSequence[cheat][1] = btn1;                       \
    m_globCheatSequence[cheat][2] = btn2;                       \
    m_globCheatSequence[cheat][3] = btn3;                       \
    m_globCheatSequence[cheat][4] = btn4;                       \
    m_globCheatSequence[cheat][kCheatLength - 1] = 0

void EGlobal::InitPlayerCheats()
{
#if defined(EA_PLATFORM_REVOLUTION)
    SET_CHEAT_SEQUENCE(kPlayerCheatGnome, E_BTN_Y, E_BTN_NUNCHUK_Z, E_BTN_DPAD_UP, E_BTN_DPAD_DOWN, E_BTN_Y);
    SET_CHEAT_SEQUENCE(kPlayerCheatMaxMotives, E_BTN_B, E_BTN_START, E_BTN_NUNCHUK_Z, E_BTN_NUNCHUK_Z, E_BTN_X);
    SET_CHEAT_SEQUENCE(kPlayerCheatChangeSkill, E_BTN_SELECT, E_BTN_DPAD_UP, E_BTN_DPAD_RIGHT, E_BTN_NUNCHUK_Z,
                       E_BTN_DPAD_RIGHT);
    SET_CHEAT_SEQUENCE(kPlayerCheatCreditsPhoto, E_BTN_DPAD_DOWN, E_BTN_DPAD_DOWN, E_BTN_SELECT, E_BTN_SELECT,
                       E_BTN_DPAD_UP);
    SET_CHEAT_SEQUENCE(kPlayerCheatBonusBlouse1, E_BTN_X, E_BTN_SELECT, E_BTN_NUNCHUK_C, E_BTN_Y, E_BTN_SELECT);
    SET_CHEAT_SEQUENCE(kPlayerCheatBonusBlouse2, E_BTN_NUNCHUK_Z, E_BTN_NUNCHUK_Z, E_BTN_X, E_BTN_NUNCHUK_Z,
                       E_BTN_SELECT);
    SET_CHEAT_SEQUENCE(kPlayerCheatBonusJumpsuit, E_BTN_NUNCHUK_Z, E_BTN_SELECT, E_BTN_DPAD_UP, E_BTN_SELECT,
                       E_BTN_DPAD_LEFT);
    SET_CHEAT_SEQUENCE(kPlayerCheatTikiHead, E_BTN_NUNCHUK_C, E_BTN_SELECT, E_BTN_DPAD_RIGHT, E_BTN_Y, E_BTN_DPAD_DOWN);
    SET_CHEAT_SEQUENCE(kPlayerCheatAllPlans, E_BTN_START, E_BTN_START, E_BTN_B, E_BTN_B, E_BTN_NUNCHUK_Z);
    SET_CHEAT_SEQUENCE(kPlayerCheatAllTools, E_BTN_X, E_BTN_B, E_BTN_X, E_BTN_B, E_BTN_X);
    SET_CHEAT_SEQUENCE(kPlayerCheatFood, E_BTN_NUNCHUK_C, E_BTN_DPAD_DOWN, E_BTN_DPAD_DOWN, E_BTN_DPAD_UP, E_BTN_START);
    SET_CHEAT_SEQUENCE(kPlayerCheatResources, E_BTN_X, E_BTN_X, E_BTN_DPAD_DOWN, E_BTN_DPAD_DOWN, E_BTN_X);
    SET_CHEAT_SEQUENCE(kPlayerCheatMaxInventory, E_BTN_DPAD_LEFT, E_BTN_DPAD_RIGHT, E_BTN_DPAD_LEFT, E_BTN_DPAD_RIGHT,
                       E_BTN_X);
    SET_CHEAT_SEQUENCE(kPlayerCheatMaxRelationship, E_BTN_NUNCHUK_Z, E_BTN_START, E_BTN_X, E_BTN_Y, E_BTN_SELECT);
#else
    SET_CHEAT_SEQUENCE(kPlayerCheatGnome, E_BTN_R, E_BTN_L, E_BTN_DPAD_DOWN, E_BTN_B, E_BTN_Z);
    SET_CHEAT_SEQUENCE(kPlayerCheatMaxMotives, E_BTN_Z, E_BTN_DPAD_UP, E_BTN_X, E_BTN_B, E_BTN_L);
    SET_CHEAT_SEQUENCE(kPlayerCheatChangeSkill, E_BTN_Y, E_BTN_L, E_BTN_L, E_BTN_DPAD_LEFT, E_BTN_Y);
    SET_CHEAT_SEQUENCE(kPlayerCheatCreditsPhoto, E_BTN_DPAD_RIGHT, E_BTN_DPAD_DOWN, E_BTN_DPAD_LEFT, E_BTN_R, E_BTN_L);
    SET_CHEAT_SEQUENCE(kPlayerCheatBonusBlouse1, E_BTN_X, E_BTN_Y, E_BTN_L, E_BTN_L, E_BTN_B);
    SET_CHEAT_SEQUENCE(kPlayerCheatBonusBlouse2, E_BTN_B, E_BTN_Z, E_BTN_Z, E_BTN_Y, E_BTN_DPAD_DOWN);
    SET_CHEAT_SEQUENCE(kPlayerCheatBonusJumpsuit, E_BTN_Y, E_BTN_Y, E_BTN_L2, E_BTN_DPAD_UP, E_BTN_DPAD_UP);
    SET_CHEAT_SEQUENCE(kPlayerCheatTikiHead, E_BTN_Z, E_BTN_R, E_BTN_B, E_BTN_B, E_BTN_DPAD_DOWN);
    SET_CHEAT_SEQUENCE(kPlayerCheatAllPlans, E_BTN_X, E_BTN_Y, E_BTN_L2, E_BTN_B, E_BTN_R);
    SET_CHEAT_SEQUENCE(kPlayerCheatResources, E_BTN_B, E_BTN_Y, E_BTN_DPAD_DOWN, E_BTN_X, E_BTN_DPAD_LEFT);
    SET_CHEAT_SEQUENCE(kPlayerCheatMaxInventory, E_BTN_DPAD_LEFT, E_BTN_DPAD_RIGHT, E_BTN_B, E_BTN_Z, E_BTN_B);
    SET_CHEAT_SEQUENCE(kPlayerCheatMaxRelationship, E_BTN_L, E_BTN_DPAD_UP, E_BTN_Z, E_BTN_DPAD_LEFT, E_BTN_Y);
#endif

    unsigned short allMask = 0;
    for (int cheatNum = 0; cheatNum < kNumCheats; cheatNum++)
    {
        unsigned short btnMask = 0;
        for (int i = 0; i < kCheatLength; i++)
        {
            btnMask |= m_globCheatSequence[cheatNum][i];
        }

        m_globCheatMask[cheatNum] = btnMask;
        allMask |= btnMask;
    }

    m_allCheatBtnMask = allMask;
}

#undef SET_CHEAT_SEQUENCE

int EGlobal::TryAutoMapPlayer() const
{
    if (_pCtrlMan->GetPlayerMapped())
    {
        return _pCtrlMan->GetPlayerMapped();
    }

    for (int i = 0; i < _pCtrlMan->GetControllerCount(); i++)
    {
        EController* control = _pCtrlMan->GetController(i);
        if (!control->GetCmdPressed(ECTRL_CMD_SELECT, EController::kIgnoreFilters))
        {
            continue;
        }

        bool bAlreadyMapped = false;
        if (_pCtrlMan->GetPlayerMapped() && i == _pCtrlMan->GetPlayerControllerIndex())
        {
            bAlreadyMapped = true;
        }

        if (!bAlreadyMapped)
        {
            _pCtrlMan->MapPlayerToController(i);
            return i;
        }
    }

    return -1;
}

bool EGlobal::IsSaveGameEnabled() const
{
    bool bNotHUDMode = !_gd.m_pHUDTarget->GetHUDMode();
    bool bEnabled = false;
    if (bNotHUDMode && (!_globals.m_pCameraDirector->IsLockedState() || !_globals.m_pCameraDirector->GetLetterBox()))
    {
        bEnabled = true;
    }
    return bEnabled;
}

void EGlobal::SetStartStallTimer() {}

void EGlobal::TraceStallTimer(char*) {}

int GetSimulatorFunds()
{
    if (GetSimulator() == NULL)
    {
        return 0;
    }
    return GetSimulator()->GetFunds();
}

bool SetSimulatorFunds(int funds)
{
    if (GetSimulator() == NULL)
    {
        return false;
    }
    GetSimulator()->SetFunds(funds);
    return true;
}

int GetSimPetPoints() { return 0; }

void AddSimulatorFunds(int amount) { SetSimulatorFunds(GetSimulatorFunds() + amount); }

void SetUIStatusText(const char*, ...) {}

unsigned int GetClockCycleCount()
{
#if defined(EA_PLATFORM_REVOLUTION)
    return OSGetTick();
#elif defined(EA_PLATFORM_PS2)
    unsigned int count;
    __asm__ __volatile__("mfc0 %0, $9" : "=r"(count));
    return count;
#else
    return clock();
#endif
}

unsigned int LoadHousePreloadDataset(int n, char* s)
{
    char housepredataset[64];
    Sprintf(housepredataset, "lot_%02d%s", n, s);
    _datasetman.AddRefAsync(housepredataset);
    return EResourceManager::CalcId(housepredataset, true);
}
