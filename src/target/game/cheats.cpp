#include "target/game/optionsrecon.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/person.h"
#include "target/game/global.h"
#include "common/engine/core/e_app.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/treesim.h"
#include "common/base/core/e_checksum.h"
#include "target/game/cheats.h"
#include "common/engine/utility/e_cheatmenu.h"
#include "common/engine/utility/e_profile.h"
#include "target/game/simulator/utility/thashlist.h"
#include "target/game/appmain.h"
#include <ctype.h>
#include <limits.h>

static const int kMaxCheatDescriptionLength = 350;
static const int kCheatDescriptionColumn = 51;
static const int kMaxCheatIncrement = 10;
static const int kMaxCheatTokenLength = 64;
static const int kMaxCheatLineLength = 256;
static const float kCheatFloatIncrement = 0.1f;

ECheats::ECheats()
{
    EmptyLookupList();
    m_AlreadyReadCheatsFromFile = false;
}

ECheats::~ECheats()
{
    DisableCheats();
    EmptyLookupList();
}

#define ADD_CHEAT(name, type, pVar, desc, a, b)                                                  \
    do                                                                                           \
    {                                                                                            \
        ECheatLookup* pCheat = new ECheatLookup(m_nextCheatIndex, name, type, pVar, desc, a, b); \
        if (pCheat)                                                                              \
        {                                                                                        \
            m_nextCheatIndex++;                                                                  \
            m_cheatLookup.addNode(pCheat, EChecksum::Compute(pCheat->GetName()));                \
        }                                                                                        \
    } while (0)

void ECheats::Init(const EGlobal& Globals)
{
    EmptyLookupList();
    ADD_CHEAT("BOOT2", CHEAT_TYPE_STRING, (void*)&Globals.Cheats, "", false, false);
    ADD_CHEAT("VER", CHEAT_TYPE_VERSION, (void*)&Globals.Cheats.m_ps2SystemGameVersion, "", false, true);
    ADD_CHEAT("VMODE", CHEAT_TYPE_STRING, (void*)&Globals.Cheats.m_ps2SystemVideoStandard, "", false, true);
    ADD_CHEAT("TEXT_TEST_STRING", CHEAT_TYPE_STRING, (void*)&Globals.Cheats.m_textTestString, "", true, true);
    ADD_CHEAT("cheat_version", CHEAT_TYPE_VERSION, (void*)&Globals.Cheats.m_debugCheatVersion, "", true, true);

    ADD_CHEAT("skip_assert_waitforbutton", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugSkipAssertWaitForButton,
              "If enabled will skip the WaitForButton code when ASSERTS occur", false, true);
    ADD_CHEAT("skip_startup_movies", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_configSkipStartupMovies,
              "If enabled the intro and maxis logo movies won't be played", false, true);
    ADD_CHEAT("skip_intro_movie", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_configSkipIntroMovie,
              "If enabled the intro movie won't be played", false, true);
    ADD_CHEAT("skip_maxis_logo", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_configSkipMaxisLogo,
              "If enabled the maxis logo won't be played", false, true);
    ADD_CHEAT("skip_start_screen", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_configSkipStartScreen,
              "If enabled the start screen won't be shown", false, true);
    ADD_CHEAT("skip_lot_intro", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_configSkipLotIntro,
              "If enabled the lot intro camera and thought balloons won't be played", true, true);

    ADD_CHEAT("dont_check_savegame_version", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDontCheckSavegameVersion,
              "If enabled the savegame version check is ignored", false, true);
    ADD_CHEAT("enable_anim_preload_checks", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableAnimPreloadChecks,
              "If this cheat is enabled it will check if animations have been preloaded before attempting to play it.",
              false, true);
    ADD_CHEAT("enable_hdd_support", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableHDDSupport,
              "Enable hdd support", false, true);
    ADD_CHEAT("enable_build_past_fire_code", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enableBuildPastFireCode,
              "If enabled can build without regard to fire code", false, true);
    ADD_CHEAT("enable_override", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableOverride,
              "If enabled will allow the usage of the the resource file (.r files)", false, true);
    ADD_CHEAT("force_sync_head_revision_qdata", CHEAT_TYPE_BOOL,
              (void*)&Globals.Cheats.m_configForceSyncHeadRevisionQdata,
              "If set it forces the head revision qdata to be used", false, true);
    ADD_CHEAT("enable_profiling", CHEAT_TYPE_BOOL, (void*)&ProfileMenu::s_enableProfiling,
              "Enable in-game profiling (must be compiled in or this will get ignored)", false, true);
    ADD_CHEAT("enable_new_main_menu", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_bUseAlternateMainMenu,
              "Use the new \"random\" TSC6 main menu", false, true);
    ADD_CHEAT(
        "juice_disable", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_configJuiceDisable,
        "Disables Juice to allow a faster game startup time.  Information will not be collected by Juice when turned off.",
        true, true);

    ADD_CHEAT("enable_3d_wall_fade", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnable3DWallFade,
              "If enabled the 3d wall fade system is used instead of 2d system", false, true);
    ADD_CHEAT("disable_object_highlighting", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDisableObjectHighlighting,
              "If set object highlighting is disabled", false, true);
    ADD_CHEAT("enable_flash_bounding_boxes", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableFlashBoundingBoxes,
              "Enable colored bounding boxes used by flash text", false, true);
    ADD_CHEAT("enable_uneven_terrain", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enableUnevenTerrain,
              "If enabled, don't draw tiles, walk/place on uneven terrain", false, true);
    ADD_CHEAT("enable_ik", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enableIK, "If enabled, it would allow IK to work",
              false, true);
    ADD_CHEAT("disable_additional_raycasting", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disableAdditionalRayCasting,
              "If enabled, additional rays will be cast to keep sim's feet along slope of terrain", false, true);
    ADD_CHEAT("enable_midlot_fade_flags", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enableMidFadeFlags,
              "Enable midlot fade flags.", false, true);
    ADD_CHEAT("disable_pet_wants_balloons", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disablePetWantsBalloons,
              "If enabled allow pets to have a wants panel in HUD", true, true);

    ADD_CHEAT("enable_modal_dialog_timeout", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableModalDialogTimeout,
              "Used to let modal dialogs timeout for autotesting.", false, true);
    ADD_CHEAT("disable_edith_dialogs", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDisableEdithDialogs,
              "If set edith dialogs are disabled", false, true);
    ADD_CHEAT("enable_ignore_crafting_requirements", CHEAT_TYPE_BOOL, (void*)&PlanManager::cheatIgnoreRequirements,
              "If enabled crafting items uses no requirements", false, true);
    ADD_CHEAT("enable_ignore_crafting_resources", CHEAT_TYPE_BOOL, (void*)&PlanManager::cheatIgnoreResources,
              "If enabled crafting items uses no resources", false, true);
    ADD_CHEAT("enable_show_all_plans", CHEAT_TYPE_BOOL, (void*)&PlanManager::cheatShowAllPlans,
              "If enabled all plans are visible", false, true);
    ADD_CHEAT("mux_win32_emulates_xbox_buttons", CHEAT_TYPE_BOOL,
              (void*)&Globals.Cheats.m_enableWin32EmulateXBoxButtons,
              "Enable for Win32 build to use Xbox button images", false, true);
    ADD_CHEAT("mux_win32_emulates_ngc_buttons", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enableWin32EmulateNGCButtons,
              "Enable for Win32 build to use NGC button images", false, true);
    ADD_CHEAT("mux_win32_emulates_ps2asia_buttons", CHEAT_TYPE_BOOL,
              (void*)&Globals.Cheats.m_enableWin32EmulatePS2AsiaButtons,
              "Enable for Win32 build to use PS2 Asia button images", false, true);
    ADD_CHEAT("enable_apt_debugger", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableAptDebugger,
              "Enable AptDebugger", false, true);
    ADD_CHEAT("enable_player_selectable_pets", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enablePlayerSelectablePets,
              "If enabled allow pets to be selectable by the player", false, true);
    ADD_CHEAT("default_vibration_off", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDefaultVibrationOff,
              "If enabled will disable vibration by default", false, true);
    ADD_CHEAT("enable_all_interactors", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_enableAllInteractors,
              "If enabled cycle btwn all 3 interactors. Direct, Ray(2d), Sim(beam)", true, true);

    ADD_CHEAT("enable_free_items", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_cheatEnableFreeItems,
              "If enabled all items don't cost any money when bought", false, true);
    ADD_CHEAT("show_selector_names", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_cheatShowSelectorNames,
              "If true, the build buy dialog shows selector names", false, true);
    ADD_CHEAT("enable_all_objects_moveable", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_cheatEnableAllObjectsMoveable,
              "If enabled all objects can be moved", false, true);
    ADD_CHEAT("ignore_damage", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_cheatIgnoreDamage,
              "If enabled, damage to objects and Sims is ignored", false, true);
    ADD_CHEAT("disable_passive_influence", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disableAllPassiveInfluenceMotives,
              "Turns off all passive influence motives including MFJH.", false, true);
    ADD_CHEAT("disable_PI_MFJH", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disable_PI_MFJH,
              "Disables Mobile Fonts of Joy and Happiness Passive Influence effect.", false, true);
    ADD_CHEAT("disable_PI_AllButMFJH", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disable_PI_AllButMFJH,
              "This turns off passive influence for everything EXCEPT MFJH.", true, true);
    ADD_CHEAT("enable_sound", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_audioEnableSound,
              "If set enables sound. Otherwise sound is turned off", true, true);

#if defined(EA_PLATFORM_REVOLUTION)
    ADD_CHEAT("stop_reading_DPD", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_StopReadingDPD,
              "Stop reading the dpd for the cursor", false, true);
    ADD_CHEAT("enable_DPD_Panning", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_UseDpdPanning,
              "start using the dpd for panning", false, true);
    ADD_CHEAT("use_wii_multipass_shaders", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_UseMultiPassShaders,
              "Use the multi-pass shader system", false, true);
    ADD_CHEAT("use_new_wii_shader_system", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_UseNewShaderSystem,
              "Use the new shader system", false, true);
    ADD_CHEAT("use_wii_cpu_smooth_skins", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_UseCPUSmoothSkins,
              "Use CPU smooth skins (slower but prettier)", false, true);
    ADD_CHEAT("use_wii_vertex_intensity", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_UseWiiVertexIntensity,
              "Use Wii vertex intensity", false, true);
#endif

    ADD_CHEAT(
        "skip_to_lot", CHEAT_TYPE_U8, (void*)&Globals.Cheats.m_debugSkipToLot,
        "if not 255 then skip mainmenu & cas and go straight into lot (1..16) specified (alw050607 - I don't think this still works",
        false, true);
    ADD_CHEAT("override_ngh_tutorial_stage", CHEAT_TYPE_U8, (void*)&Globals.Cheats.m_debugOverrideNghTutorialStage,
              "Used to override the tutorial stage value in the ngh file", false, true);
    ADD_CHEAT("override_ngh_tutorial_house", CHEAT_TYPE_U8, (void*)&Globals.Cheats.m_debugOverrideNghTutorialHouse,
              "Used to override the tutorial house number in the ngh file", false, true);
    ADD_CHEAT("enable_all_lots_on_map", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableAllLotSelectMap,
              "Enable all lots for transport on pause menu map", false, true);
    ADD_CHEAT("sequence_lots", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugSequenceLots,
              "If enabled will transition lots after spending a random amount of time on each", false, true);
    ADD_CHEAT("sequence_lots_min_sec", CHEAT_TYPE_FLOAT, (void*)&Globals.Cheats.m_debugSequenceLotsMinSec,
              "minimum time on sequenced lot (in secs.)", false, true);
    ADD_CHEAT("sequence_lots_max_sec", CHEAT_TYPE_FLOAT, (void*)&Globals.Cheats.m_debugSequenceLotsMaxSec,
              "maximum time on sequenced lot (in secs.)", false, true);
    ADD_CHEAT("sequence_lots_ff", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugSequenceLotsFastForward,
              "If enabled will fast forward during in-lot time of sequencing lots", true, true);

    ADD_CHEAT("show_missing_assets", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugShowMissingAssets,
              "If enabled, notifications of missing assets will be shown on-screen.", false, true);
    ADD_CHEAT("show_fire_code_values", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_ShowFireCodeValues,
              "Show the fire code values in the fire code violation dialog", false, true);
    ADD_CHEAT("enable_display_anim_names", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableDisplayAnimNames,
              "Used to display the current animations being played. Warning: doesn't work on ps2 currently", false,
              true);
    ADD_CHEAT("enable_character_diagnotics", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableDignostics,
              "Used to display diagnostic information on the current sim", false, true);
    ADD_CHEAT("display_text_boundaries", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDisplayTextBoundaries,
              "Used to highlight the boundaries on the TV where text can't touch", false, true);
    ADD_CHEAT("display_motive_values", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDisplayMotiveValues,
              "If enabled motive values are displayed as numbers", false, true);
    ADD_CHEAT("enable_flash_debug_messages", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugEnableFlashDebugMessages,
              "Enable flash debug messages to output window", false, true);
    ADD_CHEAT("wants_and_fears_log_autocapture", CHEAT_TYPE_BOOL,
              (void*)&Globals.Cheats.m_debugWantsAndFearsLogAutoCapture,
              "Wants and Fears CUI log will automatically capture to a file", false, true);
    ADD_CHEAT("motive_delta_logging", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_traceSetMotiveDelta,
              "Turns on Set Motive logging for Selected Sim.", false, true);

    ADD_CHEAT(
        "tree_sim_prim_profiling_on", CHEAT_TYPE_BOOL, (void*)&TreeSim::sTestingTooLongInPrim,
        "Remembers and toggles Tree Sim primitive profiling on or off.  Can also be set from the Edith Testing dialog.",
        false, true);
    ADD_CHEAT("tree_sim_prim_threshhold", CHEAT_TYPE_FLOAT, (void*)&TreeSim::sTooLongInPrimTime,
              "Sets the time in ms before a prim Trace is triggered.  Can also be set from the Edith Testing dialog.",
              false, true);
    ADD_CHEAT("tree_sim_tick_threshold", CHEAT_TYPE_FLOAT, (void*)&TreeSim::sTooLongInTickTime,
              "Sets the time in ms before a tick Trace is triggered.  Can also be set from the Edith Testing dialog.",
              false, true);
    ADD_CHEAT(
        "tree_sim_prim_trace_only", CHEAT_TYPE_BOOL, (void*)&TreeSim::sTraceOnlyOnPrimBreak,
        "Edith Only: Signals Edith to trace only, not Treeassert.  Can also be set from the Edith Testing dialog.",
        false, true);
    ADD_CHEAT(
        "number_prims_per_tick_before_error", CHEAT_TYPE_S16, (void*)&TreeSim::sMaxIterations,
        "Number of primitives a single object can execute in a tick before we consider it an error.  Used to track large loops.",
        false, true);
    ADD_CHEAT(
        "use_scaled_interaction_choices", CHEAT_TYPE_BOOL, (void*)&cXPerson::sUseScalingInteractionRange,
        "Turns on smart range adjustments for sims.  When in good mood, picks from top 10 choices.  When in bad mood, picks from the top few.",
        false, true);
    ADD_CHEAT("dump_person_interaction_scores", CHEAT_TYPE_BOOL, (void*)&cXPerson::sDumpTFBA,
              "Causes the Simulator to output TFBA scoring and Sim Motives to the output window.", false, true);
    ADD_CHEAT("dump_person_interaction_count", CHEAT_TYPE_U8, (void*)&cXPerson::sDumpTFBACount,
              "Dumps the #n top scores for the Sim to the window.", false, true);
    ADD_CHEAT("display_performance_metrics", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugDisplayPerformanceMetrics,
              "Used to display the fps and cpu.", true, true);

    ADD_CHEAT("enable_clothing_catalog", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_cheatEnableClothingCatalog,
              "If enabled the CAS has all the clothing in the game available", false, true);
    ADD_CHEAT("enable_cas_extra_debug_info", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_casExtraDebugInfo,
              "enable the availability of extra CAS debugging info, including the L1 debug menu.", false, true);
    ADD_CHEAT("display_game_assets_in_cas", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_display_game_assets_in_cas,
              "For debugging in-game assets in CAS", false, true);
    ADD_CHEAT("enable_cas_tweak_ui", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_casEnableTweaking,
              "Accept values from CAS Tweak UI (for lighting and such) Turn off when out of development phase.", false,
              true);
    ADD_CHEAT("enable_sim_npc_editing", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_casEnableSimNpcEditing,
              "If true, NPC configuration options will be available in CAS.", false, true);
    ADD_CHEAT("enable_cas_icon_editing", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_casEnableIconEditing,
              "If true, Icon configuration options will be available in CAS.", false, true);
    ADD_CHEAT("disable_shower_curtain", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disableShowerCurtain,
              "disables the shower curtain", false, true);
    ADD_CHEAT("force_auto_skin_change", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_debugForceAutoSkinchange,
              "If enabled, the Sim will randomly change skin continuously", false, true);
    ADD_CHEAT("enable_cas", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_casEnable,
              "Enable Create-A-Sim -- old Create-A-Roommate", false, true);
    ADD_CHEAT("disable_slide_show", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_disableSlideShow,
              "Disable the slideshow after CAS", false, true);
    ADD_CHEAT("enable_default_as_male", CHEAT_TYPE_BOOL, (void*)&Globals.Cheats.m_casEnableDefaultAsMale,
              "If enabled CAS starts of with a male character as default", true, true);

    bool bOldSoundValue = _globals.Cheats.m_audioEnableSound;
    ReadCheatsFile();
    WriteCheatsFile();
    _globals.m_pOptionsRecon->m_bRumble = !_globals.Cheats.m_debugDefaultVibrationOff;

    if (_pApp->GetArg("-nomovies") || _pApp->GetArg("-test_NGC"))
    {
        _globals.Cheats.m_configSkipStartupMovies = true;
        _globals.Cheats.m_configSkipIntroMovie = true;
        _globals.Cheats.m_configSkipMaxisLogo = true;
        _globals.Cheats.m_configSkipStartScreen = true;
    }

    if (_pApp->GetArg("-enable_dialog_timeout") || _pApp->GetArg("-test_NGC"))
    {
        _globals.Cheats.m_debugEnableModalDialogTimeout = true;
    }

    if (!bOldSoundValue)
    {
        _globals.Cheats.m_audioEnableSound = false;
    }

    m_bCheatsOn = false;
    EnableCheats();
}

#undef ADD_CHEAT

void ECheats::Reset()
{
    WriteCheatsFile();
    EmptyLookupList();
}

void ECheats::EmptyLookupList()
{
    m_cheatLookup.clear();
    m_nextCheatIndex = 0;
}

void ECheats::ReadCheatsFile()
{
    m_AlreadyReadCheatsFromFile = true;

#if defined(EA_PLATFORM_PS2)
    EFile* pFile;
    if (!_eorFileSys.Create(pFile, "SYSTEM.CNF", "rb", EFile::DT_UNSPECIFIED, EFile::AM_UNSPECIFIED, 0))
    {
        return;
    }

    char* pFileText = (char*)MainHeap()->MallocWrapper(pFile->GetLength() + 1, 0);
    if (!pFileText)
    {
        _eorFileSys.Destroy(pFile);
        return;
    }

    bool bWrongVersion = false;
    char* pText = pFileText;
    memset(pFileText, 0, pFile->GetLength() + 1);
    pFile->Read(pFileText, pFile->GetLength());
    _eorFileSys.Destroy(pFile);

    HashIterator<ECheatLookup, char*, 64> pCheat;
    while (*pText)
    {
        char szLine[kMaxCheatLineLength];
        szLine[0] = 0;

        char* pLine = szLine;
        while (*pText && *pText != '\n')
        {
            *pLine++ = *pText++;
        }
        if (*pText)
        {
            *pLine++ = *pText++;
        }
        *pLine = 0;
        if (szLine[0] == '#')
        {
            continue;
        }

        char szName[kMaxCheatTokenLength];
        char szValue[kMaxCheatTokenLength];
        szName[0] = 0;
        szValue[0] = 0;

        int pos = 0;
        int i = 0;
        while (isgraph(szLine[pos]) && szLine[pos] != '=' && i < kMaxCheatTokenLength)
        {
            szName[i++] = szLine[pos++];
        }
        szName[i] = 0; // POTENTIAL RETAIL BUG: out of bounds after kMaxCheatTokenLength characters

        while (szLine[pos] && (!isgraph(szLine[pos]) || szLine[pos] == '='))
        {
            pos++;
        }

        i = 0;
        while (isgraph(szLine[pos]) && i < kMaxCheatTokenLength)
        {
            szValue[i++] = szLine[pos++];
        }
        szValue[i] = 0;

        pCheat = m_cheatLookup.find(szName);
        if (pCheat != m_cheatLookup.end())
        {
            ECheatLookup* cheat = *pCheat;
            switch (cheat->GetType())
            {
                case CHEAT_TYPE_BOOL:
                    *(bool*)cheat->GetVarPointer() = AtoI(szValue) != 0;
                    break;
                case CHEAT_TYPE_FLOAT:
                    *(float*)cheat->GetVarPointer() = AtoF(szValue);
                    break;
                case CHEAT_TYPE_U8:
                case CHEAT_TYPE_S8:
                case CHEAT_TYPE_LOG_LEVEL:
                    *(unsigned char*)cheat->GetVarPointer() = AtoI(szValue);
                    break;
                case CHEAT_TYPE_S16:
                    *(short*)cheat->GetVarPointer() = AtoI(szValue);
                    break;
                case CHEAT_TYPE_VERSION:
                {
                    float fGameVersion = 0.0f;
                    float fFileVersion = 0.0f;
                    float fVersion;
                    if (stricmp(szName, "VER") == 0)
                    {
                        if (Sscanf(GAME_VERSION, "%f", &fVersion) == 1)
                        {
                            fGameVersion = fVersion;
                        }
                        if (Sscanf(szValue, "%f", &fVersion) == 1)
                        {
                            fFileVersion = fVersion;
                        }

                        if (fGameVersion != fFileVersion)
                        {
                            bWrongVersion = true;
                        }
                        else
                        {
                            strcpy((char*)cheat->GetVarPointer(), szValue);
                        }
                    }
                    else
                    {
                        if (Sscanf(CHEAT_VERSION, "%f", &fVersion) == 1)
                        {
                            fGameVersion = fVersion;
                        }
                        if (Sscanf(szValue, "%f", &fVersion) == 1)
                        {
                            fFileVersion = fVersion;
                        }

                        if (fFileVersion < fGameVersion)
                        {
                            bWrongVersion = true;
                        }
                        else
                        {
                            strcpy((char*)cheat->GetVarPointer(), szValue);
                        }
                    }
                    break;
                }
                case CHEAT_TYPE_STRING:
                    strcpy((char*)cheat->GetVarPointer(), szValue);
                    break;
            }

            if (bWrongVersion)
            {
                break;
            }
        }
    }

    _pResLoader->EnableReloads(false);
    _pGfx->SetAllowWireframe(false);
    MainHeap()->Free(pFileText);
#endif
}

void ECheats::WriteCheatsFile() {}

void ECheats::Update() const {}

void* GetCheatVariable(HashList<ECheatLookup, char*, 64>& list,
                       HashIterator<ECheatLookup, char*, 64>& it,
                       const HashIterator<ECheatLookup, char*, 64>& from)
{
    it = from;
    if (it != list.end())
    {
        ECheatLookup* cheat = *it;
        E_ASSERT(cheat->GetType());
        return cheat->GetVarPointer();
    }

    return NULL;
}

void ECheats::EnableCheats()
{
    HashIterator<ECheatLookup, char*, 64> pCheat;
    for (pCheat = m_cheatLookup.begin(); pCheat != m_cheatLookup.end(); ++pCheat)
    {
        ECheatLookup& cheat = **pCheat;
        if (cheat.AddToMenu())
        {
            cheat.SetDebugMenuItem(new ECheatDMI(*pCheat));
            CheatMenuParams::s_cheatMenuParams.Add(*cheat.GetDebugMenuItem());
        }
    }
}

void ECheats::DisableCheats()
{
    HashIterator<ECheatLookup, char*, 64> pCheat;
    for (pCheat = m_cheatLookup.begin(); pCheat != m_cheatLookup.end(); ++pCheat)
    {
        ECheatLookup& cheat = **pCheat;
        if (cheat.AddToMenu())
        {
            CheatMenuParams::s_cheatMenuParams.Remove(*cheat.GetDebugMenuItem());
            delete cheat.GetDebugMenuItem();
            cheat.SetDebugMenuItem(NULL);
        }
    }
}

ECheatLookup::ECheatLookup(int index,
                           const char* name,
                           CheatType type,
                           void* pVar,
                           const char* pDescr,
                           bool extraNewLine,
                           bool addToMenu)
{
    m_index = index;
    strncpy(m_name, name, sizeof(m_name));
    m_type = type;
    m_name[sizeof(m_name) - 1] = 0;
    m_pVar = pVar;

    E_ASSERT(strlen(pDescr) < kMaxCheatDescriptionLength);
    if ((int)strlen(pDescr) + 1 > kMaxCheatDescriptionLength)
    {
        m_pDescription = "";
    }
    else
    {
        m_pDescription = pDescr;
    }

    m_bAddToMenu = addToMenu;
    m_bExtraNewLine = extraNewLine;
    m_pDMI = NULL;
}

unsigned int ECheatLookup::hash() const { return hash(m_name); }

unsigned int ECheatLookup::hash(const char* name) { return EChecksum::Compute(name); }

bool ECheatLookup::compare(const char* name) const { return strcmp(name, m_name) == 0; }

void ECheatLookup::WriteCheat(EFile* pFile, int& cnt)
{
    char s[kMaxCheatLineLength];
    int len;
    int numTab;
    int i;
    s[0] = 0;

    switch (m_type)
    {
        case CHEAT_TYPE_BOOL:
            Sprintf(s, "%s = %d", m_name, *(bool*)m_pVar);
            break;
        case CHEAT_TYPE_U8:
            Sprintf(s, "%s = %d", m_name, *(unsigned char*)m_pVar);
            break;
        case CHEAT_TYPE_FLOAT:
            Sprintf(s, "%s = %f", m_name, *(float*)m_pVar);
            break;
        case CHEAT_TYPE_S8:
        case CHEAT_TYPE_LOG_LEVEL:
            Sprintf(s, "%s = %d", m_name, *(signed char*)m_pVar);
            break;
        case CHEAT_TYPE_S16:
            Sprintf(s, "%s = %d", m_name, *(short*)m_pVar);
            break;
        case CHEAT_TYPE_VERSION:
        case CHEAT_TYPE_STRING:
            Sprintf(s, "%s = %s", m_name, (char*)m_pVar);
            break;
        default:
            break;
    }

    if (m_pDescription && *m_pDescription)
    {
        len = strlen(s);
        numTab = (kCheatDescriptionColumn - len) >> 2;
        if (numTab == 0)
        {
            numTab = 1;
        }

        if (numTab > 0)
        {
            for (i = 0; i < numTab; i++)
            {
                s[len + i] = '\t';
            }
            s[len + i] = 0;
        }

        strcat(s, "// ");
        strcat(s, m_pDescription);
    }

    strcat(s, "\r\n");
    len = strlen(s);
    if (len != 0)
    {
        pFile->Write(s, len);
    }

    if (m_bExtraNewLine)
    {
        Sprintf(s, "\r\n");
        len = strlen(s);
        pFile->Write(s, len);
        cnt = 0;
    }
}

void ECheatDMI::GetDescription(char* szBuffer, int bufLen)
{
    strncpy(szBuffer, m_pVariable->GetName(), bufLen);
    szBuffer[bufLen - 1] = 0;
}

void ECheatDMI::GetValue(char* szBuffer)
{
    switch (m_pVariable->GetType())
    {
        case CHEAT_TYPE_BOOL:
            if (*(bool*)m_pVariable->GetVarPointer())
            {
                strcpy(szBuffer, "true");
            }
            else
            {
                strcpy(szBuffer, "false");
            }
            break;

        case CHEAT_TYPE_U8:
            Sprintf(szBuffer, "%d", *(unsigned char*)m_pVariable->GetVarPointer());
            break;
        case CHEAT_TYPE_S8:
        case CHEAT_TYPE_LOG_LEVEL:
            Sprintf(szBuffer, "%d", *(signed char*)m_pVariable->GetVarPointer());
            break;
        case CHEAT_TYPE_S16:
            Sprintf(szBuffer, "%d", *(short*)m_pVariable->GetVarPointer());
            break;
        case CHEAT_TYPE_FLOAT:
            Sprintf(szBuffer, "%f", *(float*)m_pVariable->GetVarPointer());
            break;
        default:
            szBuffer[0] = 0;
            break;
    }
}

void ECheatDMI::ButtonPress(EDebugMenuButton button)
{
    switch (m_pVariable->GetType())
    {
        case CHEAT_TYPE_BOOL:
            if (button == E_DMB_LEFT || button == E_DMB_RIGHT)
            {
                *(bool*)m_pVariable->GetVarPointer() = !*(bool*)m_pVariable->GetVarPointer();
            }
            break;

        case CHEAT_TYPE_U8:
            if (button == E_DMB_LEFT)
            {
                if (*(unsigned char*)m_pVariable->GetVarPointer() != 0)
                {
                    (*(unsigned char*)m_pVariable->GetVarPointer())--;
                }
                else
                {
                    *(unsigned char*)m_pVariable->GetVarPointer() = UINT8_MAX;
                }
            }
            else if (button == E_DMB_RIGHT)
            {
                if (*(unsigned char*)m_pVariable->GetVarPointer() < UINT8_MAX)
                {
                    (*(unsigned char*)m_pVariable->GetVarPointer())++;
                }
                else
                {
                    *(unsigned char*)m_pVariable->GetVarPointer() = 0;
                }
            }
            break;

        case CHEAT_TYPE_FLOAT:
            if (button == E_DMB_LEFT)
            {
                *(float*)m_pVariable->GetVarPointer() -= kCheatFloatIncrement;
            }
            else if (button == E_DMB_RIGHT)
            {
                *(float*)m_pVariable->GetVarPointer() += kCheatFloatIncrement;
            }
            break;

        case CHEAT_TYPE_S8:
            if (button == E_DMB_LEFT)
            {
                if (*(signed char*)m_pVariable->GetVarPointer() > INT8_MIN)
                {
                    (*(signed char*)m_pVariable->GetVarPointer())--;
                }
                else
                {
                    *(signed char*)m_pVariable->GetVarPointer() = INT8_MAX;
                }
            }
            else if (button == E_DMB_RIGHT)
            {
                if (*(signed char*)m_pVariable->GetVarPointer() < INT8_MAX)
                {
                    (*(signed char*)m_pVariable->GetVarPointer())++;
                }
                else
                {
                    *(signed char*)m_pVariable->GetVarPointer() = INT8_MIN;
                }
            }
            break;

        case CHEAT_TYPE_S16:
            if (button == E_DMB_LEFT)
            {
                if (*(short*)m_pVariable->GetVarPointer() > INT16_MIN)
                {
                    (*(short*)m_pVariable->GetVarPointer())--;
                }
                else
                {
                    *(short*)m_pVariable->GetVarPointer() = INT16_MAX;
                }
            }
            else if (button == E_DMB_RIGHT)
            {
                if (*(short*)m_pVariable->GetVarPointer() < INT16_MAX)
                {
                    (*(short*)m_pVariable->GetVarPointer())++;
                }
                else
                {
                    *(short*)m_pVariable->GetVarPointer() = INT16_MIN;
                }
            }
            break;

        default:
            break;
    }
}

void ECheatDMI::ButtonPress(EDebugMenuButton button, float f)
{
    int inc = kMaxCheatIncrement * f;
    inc = ECLAMP(inc, 1, kMaxCheatIncrement);

    switch (m_pVariable->GetType())
    {
        case CHEAT_TYPE_U8:
        {
            unsigned char& val = *(unsigned char*)m_pVariable->GetVarPointer();
            int sval = val;
            sval += button == E_DMB_LEFT ? -inc : inc;
            sval = ECLAMP(sval, 0, (int)UINT8_MAX);
            val = sval;
            break;
        }

        case CHEAT_TYPE_S8:
        {
            signed char& val = *(signed char*)m_pVariable->GetVarPointer();
            int sval = val;
            sval += button == E_DMB_LEFT ? -inc : inc;
            sval = ECLAMP(sval, INT8_MIN, INT8_MAX);
            val = sval;
            break;
        }

        case CHEAT_TYPE_S16:
        {
            short& val = *(short*)m_pVariable->GetVarPointer();
            int sval = val;
            sval += button == E_DMB_LEFT ? -inc : inc;
            sval = ECLAMP(sval, INT16_MIN, INT16_MAX);
            val = sval;
            break;
        }

        case CHEAT_TYPE_BOOL:
        case CHEAT_TYPE_LOG_LEVEL:
        case CHEAT_TYPE_FLOAT:
        default:
            break;
    }
}

inline CheatType ECheatDMI::GetType() { return m_pVariable->GetType(); }

inline void* ECheatDMI::GetVariable() { return m_pVariable->GetVarPointer(); }

EBtnToCmdAssoc g_simsCtrlCommands[] = {
    { ECTRL_CMD_CHAT_HISTORY_UP, 0 },
    { ECTRL_CMD_CHAT_HISTORY_DOWN, 0 },
    { ECTRL_CMD_CHAT_TOGGLE, 0 },
    { ECTRL_CMD_ACTIVATE_DEBUG_MENU, E_BTN_Y | E_BTN_A | E_BTN_B },
    { ECTRL_CMD_SIM_INFO_OPEN, E_BTN_X },
    { ECTRL_CMD_SIM_INFO_CLOSE, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_SIM_INFO_MOOD, E_BTN_DPAD_UP },
    { ECTRL_CMD_SIM_INFO_PERSONALITY, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_SIM_INFO_JOB, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_SIM_INFO_RELATIONS, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_REBOOT_GAME, E_BTN_SELECT | E_BTN_START },
    { ECTRL_CMD_REL_NAVIGATE_LEFT, E_BTN_RSTICK_LEFT },
    { ECTRL_CMD_REL_NAVIGATE_RIGHT, E_BTN_RSTICK_RIGHT },
    { ECTRL_CMD_CURSOR_ROOM_PREVIEW, E_BTN_SELECT },
#if defined(EA_PLATFORM_REVOLUTION)
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_UP },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_DOWN },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_LEFT },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_RIGHT },
    { ECTRL_CMD_NAVIGATE_UP, E_BTN_DPAD_UP },
    { ECTRL_CMD_NAVIGATE_DOWN, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_NAVIGATE_LEFT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_NAVIGATE_RIGHT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_NAVIGATE_UP, E_BTN_LSTICK_UP },
    { ECTRL_CMD_NAVIGATE_DOWN, E_BTN_LSTICK_DOWN },
    { ECTRL_CMD_NAVIGATE_LEFT, E_BTN_LSTICK_LEFT },
    { ECTRL_CMD_NAVIGATE_RIGHT, E_BTN_LSTICK_RIGHT },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, E_BTN_DPAD_UP },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_SELECT, E_BTN_X },
    { ECTRL_CMD_CANCEL, E_BTN_Y },
    { ECTRL_CMD_OPEN_XAM_REL, E_BTN_Z },
    { ECTRL_CMD_START_GAME, E_BTN_X },
    { ECTRL_CMD_JUST_START, E_BTN_X },
    { ECTRL_CMD_PAUSE, E_BTN_Z },
    { ECTRL_CMD_CAMERA_ROTATE_LEFT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_CAMERA_ROTATE_RIGHT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_CAMERA_ZOOM_IN, E_BTN_DPAD_UP },
    { ECTRL_CMD_CAMERA_ZOOM_OUT, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_CURSOR_ROTATE_LEFT, E_BTN_START },
    { ECTRL_CMD_CURSOR_ROTATE_RIGHT, E_BTN_B },
    { ECTRL_CMD_SPEED_TIME, E_BTN_NUNCHUK_C },
    { ECTRL_CMD_SELECT_ACTION, E_BTN_NUNCHUK_Z },
    { ECTRL_CMD_ACTIONMENU_PREVIOUS_OBJECT, E_BTN_B },
    { ECTRL_CMD_ACTIONMENU_NEXT_OBJECT, E_BTN_START },
    { ECTRL_CMD_OPEN_XAM_BASE, E_BTN_NUNCHUK_C },
    { ECTRL_CMD_SWITCH_SIM_LEFT, E_BTN_NUNCHUK_Z },
    { ECTRL_CMD_CHANGE_CONTROL_MODE, E_BTN_Z },
    { ECTRL_CMD_GAMEPLAY_SELECT, E_BTN_X },
    { ECTRL_CMD_CURSOR_SELL, E_BTN_Y },
    { ECTRL_CMD_CURSOR_WALLS, E_BTN_A },
    { ECTRL_CMD_ACTION_QUEUE, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_START_TEAR_DOWN, E_BTN_Y },
    { ECTRL_CMD_CENTER_CAMERA, E_BTN_NUNCHUK_Z },
    { ECTRL_ADD_ITEM_TO_INVENTORY, E_BTN_DPAD_UP },
    { ECTRL_CMD_SWAP_BUILD_TOOL, E_BTN_Y },
    { ECTRL_CMD_CURSOR_ROOM_BUILD, E_BTN_Y },
    { ECTRL_CMD_HELP, E_BTN_Z },
    { ECTRL_CMD_VIEW_ACTION_TEXT, E_BTN_NUNCHUK_C },
    { ECTRL_CMD_PAGE_LEFT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_PAGE_RIGHT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_TOOLS, E_BTN_Z },
    { ECTRL_CMD_TOOLS_2, E_BTN_Z },
    { ECTRL_CMD_UNDO, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_CLONE, E_BTN_UNKNOWN25 },
    { ECTRL_CMD_PAN, E_BTN_NUNCHUK_Z },
    { ECTRL_CMD_PREVIEW_ITEM, E_BTN_Y },
    { ECTRL_CMD_ANALOG_ONLY_NAVIGATE_UP, E_BTN_LSTICK_UP },
    { ECTRL_CMD_ANALOG_ONLY_NAVIGATE_DOWN, E_BTN_LSTICK_DOWN },
    { ECTRL_CMD_ANALOG_ONLY_NAVIGATE_LEFT, E_BTN_LSTICK_LEFT },
    { ECTRL_CMD_ANALOG_ONLY_NAVIGATE_RIGHT, E_BTN_LSTICK_RIGHT },
#else
    { ECTRL_CMD_CURSOR_ROTATE_LEFT, E_BTN_L },
    { ECTRL_CMD_CURSOR_ROTATE_RIGHT, E_BTN_R },
    { ECTRL_CMD_SLOW_TIME, E_BTN_L },
    { ECTRL_CMD_SPEED_TIME, E_BTN_R },
    { ECTRL_CMD_PREVIEW_ITEM, E_BTN_R },
    { ECTRL_CMD_START_GAME, E_BTN_START },
    { ECTRL_CMD_JUST_START, E_BTN_START },
    { ECTRL_CMD_PAUSE, E_BTN_START },
    { ECTRL_CMD_ACTIONMENU_PREVIOUS_ACTION, E_BTN_DPAD_UP },
    { ECTRL_CMD_ACTIONMENU_NEXT_ACTION, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_ACTIONMENU_PREVIOUS_OBJECT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_ACTIONMENU_NEXT_OBJECT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_UP },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_DOWN },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_LEFT },
    { ECTRL_CMD_RIGHT_STICK, E_BTN_RSTICK_RIGHT },
    { ECTRL_CMD_NAVIGATE_UP, E_BTN_DPAD_UP },
    { ECTRL_CMD_NAVIGATE_DOWN, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_NAVIGATE_LEFT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_NAVIGATE_RIGHT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_NAVIGATE_UP, E_BTN_LSTICK_UP },
    { ECTRL_CMD_NAVIGATE_DOWN, E_BTN_LSTICK_DOWN },
    { ECTRL_CMD_NAVIGATE_LEFT, E_BTN_LSTICK_LEFT },
    { ECTRL_CMD_NAVIGATE_RIGHT, E_BTN_LSTICK_RIGHT },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, E_BTN_DPAD_UP },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, E_BTN_DPAD_DOWN },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, E_BTN_DPAD_LEFT },
    { ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, E_BTN_DPAD_RIGHT },
    { ECTRL_CMD_CHANGE_CONTROL_MODE, E_BTN_SELECT },
    { ECTRL_CMD_GAMEPLAY_SELECT, E_BTN_X },
    { ECTRL_CMD_CURSOR_SELL, E_BTN_B },
    { ECTRL_CMD_ACTION_QUEUE, E_BTN_SELECT },
    { ECTRL_CMD_START_TEAR_DOWN, E_BTN_B },
    { ECTRL_CMD_HELP, E_BTN_SELECT },
    { ECTRL_CMD_PAGE_LEFT, E_BTN_L },
    { ECTRL_CMD_PAGE_RIGHT, E_BTN_R },
    { ECTRL_CMD_SWITCH_SIM_LEFT, E_BTN_L2 },
    { ECTRL_CMD_SWITCH_SIM_RIGHT, E_BTN_Z },
    { ECTRL_CMD_TOOLS, E_BTN_L2 },
    { ECTRL_CMD_TOOLS_2, E_BTN_Z },
    { ECTRL_CMD_CLONE, E_BTN_L2 },
    { ECTRL_CMD_UNDO, E_BTN_Z },
    { ECTRL_CMD_PAN, E_BTN_B },
    { ECTRL_CMD_CURSOR_WALLS, E_BTN_A },
    { ECTRL_CMD_CENTER_CAMERA, E_BTN_A },
    { ECTRL_ADD_ITEM_TO_INVENTORY, E_BTN_B },
    { ECTRL_CMD_SWAP_BUILD_TOOL, E_BTN_A },
    { ECTRL_CMD_SELECT, E_BTN_X },
    { ECTRL_CMD_CANCEL, E_BTN_Y },
    { ECTRL_CMD_OPEN_XAM_BASE, E_BTN_B },
    { ECTRL_CMD_OPEN_XAM_REL, E_BTN_A },
#endif
    { INT_MAX, 0 },
};
int g_simsCtrlNumCommands = EAArrayCount(g_simsCtrlCommands);
