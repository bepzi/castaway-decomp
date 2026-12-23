#include "target/game/ui/targets/bbhtarget.h"
#include "target/game/ui/targets/hutio.h"
#include "target/game/ui/targets/kfttarget.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/interactor/blueprintmode.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/interactor/hutplacemanipulator.h"
#include "target/game/interactor/objectmanipulator.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectfolder.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/core/inventory_tokens.h"
#include "common/base/core/e_locstring.h"
#include "common/engine/core/e_engine.h"
#include "target/game/camera.h"
#include "target/game/assets/binaries.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

short KFTTarget::m_planCrafted;
int KFTTarget::m_lastMode;
int KFTTarget::m_lastIndex;
static const char* const KFT_exists = "KFT_exists";
static const char* const KFT_SelectedCell = "KFT_SelectedCell";
static const char* const KFT_ResourceBoxCount = "KFT_ResourceBoxCount";
static const char* const KFT_MotiveBoxCount = "KFT_MotiveBoxCount";
static const char* const KFT_EnableBuildCallout = "KFT_EnableBuildCallout";
static const char* const KFT_TotInv = "KFT_TotInv";
static const char* const KFT_NewInv = "KFT_NewInv";
static const char* const KFT_UnavInv = "KFT_UnavInv";
static const char* const KFT_Circle = "KFT_Circle";
static const char* const KFT_Display3D = "KFT_Display3D";
static const char* const KFT_Accept = "KFT_Accept";
static const char* const KFT_Cancel = "KFT_Cancel";
static const char* const KFT_Pause = "KFT_Pause";
static const char* const KFT_ShowCallback = "KFT_ShowCallback";
static const char* const KFT_HideCallback = "KFT_HideCallback";
static const char* const KFT_Hi = "KFT_Hi";
static const char* const KFT_Hover = "KFT_Hover";
static const char* const KFT_ScrollCB = "KFT_ScrollCB";
static const char* const KFT_ShadMax = "KFT_ShadMax";
static const char* const KFT_ShadToItem = "KFT_ShadToItem";
static const char* const KFT_ScreenTitle = "KFT_ScreenTitle";
static const char* const KFT_PlanName = "KFT_PlanName";
static const char* const KFT_PlanDescription = "KFT_PlanDescription";
static const char* const KFT_TitleIcon = "KFT_TitleIcon";
static const char* const KFT_ObjDisp2D = "KFT_ObjDisp2D";
static const char* const KFT_SND_BROWSE = "KFT_SND_BROWSE";
static const char* const KFT_SND_ERR = "KFT_SND_ERR";
static const char* const KFT_SND_SEL = "KFT_SND_SEL";
static const char* const KFT_SND_CANCEL = "KFT_SND_CANCEL";
static const char* const KFT_SND_OPEN = "KFT_SND_OPEN";
static const char* const KFT_SND_SEL_PLAN = "KFT_SND_SEL_PLAN";
static const char* const KFTTargetName = "KFTTarget";

HutData KFTTarget::HutDataTable[kNumHuts] = {
    { kPlanHutPlacement01, kBinary_hut_recipe_01_bin, kGUID_hut_placement_01, 40, 4, 4 },
    { kPlanHutPlacement02, kBinary_hut_recipe_02_bin, kGUID_hut_placement_02, 71, 11, 12 },
    { kPlanHutPlacement03, kBinary_hut_recipe_03_bin, kGUID_hut_placement_03, 123, 16, 17 },
    { kPlanHutPlacement04, kBinary_hut_recipe_04_bin, kGUID_hut_placement_04, 116, 19, 21 },
    { kPlanHutPlacement05, kBinary_hut_recipe_05_bin, kGUID_hut_placement_05, 27, 4, 3 },
    { kPlanHutPlacement06, kBinary_hut_recipe_06_bin, kGUID_hut_placement_06, 59, 11, 11 },
    { kPlanHutPlacement07, kBinary_hut_recipe_07_bin, kGUID_hut_placement_07, 91, 16, 17 },
    { kPlanHutPlacement08, kBinary_hut_recipe_08_bin, kGUID_hut_placement_08, 94, 19, 20 },
    { kPlanHutPlacement09, kBinary_hut_recipe_09_bin, kGUID_hut_placement_09, 119, 21, 22 },
    { kPlanHutPlacement10, kBinary_hut_recipe_10_bin, kGUID_hut_placement_10, 116, 25, 27 },
    { kPlanHutPlacement11, kBinary_hut_recipe_11_bin, kGUID_hut_placement_11, 171, 30, 30 },
    { kPlanHutPlacement12, kBinary_hut_recipe_12_bin, kGUID_hut_placement_12, 278, 59, 67 },
    { kPlanHutPlacement13, kBinary_hut_recipe_13_bin, kGUID_hut_placement_13, 170, 38, 46 },
    { kPlanHutPlacement14, kBinary_hut_recipe_14_bin, kGUID_hut_placement_14, 155, 39, 46 },
    { kPlanHutPlacement15, kBinary_hut_recipe_15_bin, kGUID_hut_placement_15, 287, 49, 56 },
    { kPlanHutPlacement16, kBinary_hut_recipe_16_bin, kGUID_hut_placement_16, 314, 56, 68 },
    { kPlanHutPlacement17, kBinary_hut_recipe_17_bin, kGUID_hut_placement_17, 409, 71, 81 },
    { kPlanHutPlacement18, kBinary_hut_recipe_18_bin, kGUID_hut_placement_18, 443, 81, 94 },
    { kPlanHutPlacement19, kBinary_hut_recipe_19_bin, kGUID_hut_placement_19, 337, 63, 72 },
    { kPlanHutPlacement20, kBinary_hut_recipe_20_bin, kGUID_hut_placement_20, 432, 78, 92 },
    { kPlanHutPlacement21, kBinary_hut_recipe_21_bin, kGUID_hut_placement_21, 394, 60, 75 },
    { kPlanHutPlacement22, kBinary_hut_recipe_22_bin, kGUID_hut_placement_22, 521, 100, 116 },
    { kPlanHutPlacement23, kBinary_hut_recipe_23_bin, kGUID_hut_placement_23, 237, 54, 63 },
    { kPlanHutPlacement24, kBinary_hut_recipe_24_bin, kGUID_hut_placement_24, 389, 71, 81 },
    { kPlanWallPlacement01, kBinary_wall_makeshift3_bin, kGUID_wall_placement_01, 19, 3, 2 },
    { kPlanWallPlacement02, kBinary_wall_survival3_bin, kGUID_wall_placement_02, 19, 3, 2 },
    { kPlanWallPlacement03, kBinary_wall_durable3_bin, kGUID_wall_placement_03, 19, 3, 2 },
    { kPlanWallPlacement04, kBinary_wall_stylish3_bin, kGUID_wall_placement_04, 19, 3, 2 },
    { kPlanWallPlacement05, kBinary_wall_makeshift5_bin, kGUID_wall_placement_05, 26, 5, 4 },
    { kPlanWallPlacement06, kBinary_wall_survival5_bin, kGUID_wall_placement_06, 26, 5, 4 },
    { kPlanWallPlacement07, kBinary_wall_durable5_bin, kGUID_wall_placement_07, 26, 5, 4 },
    { kPlanWallPlacement08, kBinary_wall_stylish5_bin, kGUID_wall_placement_08, 26, 5, 4 },
    { kPlanWallPlacement09, kBinary_wall_makeshift7_bin, kGUID_wall_placement_09, 34, 7, 6 },
    { kPlanWallPlacement10, kBinary_wall_survival7_bin, kGUID_wall_placement_10, 34, 7, 6 },
    { kPlanWallPlacement11, kBinary_wall_durable7_bin, kGUID_wall_placement_11, 34, 7, 6 },
    { kPlanWallPlacement12, kBinary_wall_stylish7_bin, kGUID_wall_placement_12, 34, 7, 6 },
    { kPlanWallPlacement13, kBinary_wall_stylish3_in_bin, kGUID_wall_placement_13, 11, 1, 0 },
    { kPlanWallPlacement14, kBinary_wall_stylish5_in_bin, kGUID_wall_placement_14, 19, 3, 2 },
    { kPlanWallPlacement15, kBinary_wall_stylish7_in_bin, kGUID_wall_placement_15, 26, 5, 4 },
};
KFTTarget::KFTModeShader KFTTarget::ModeShaderTable[eKFTType_cardinal] = {
    { eKFTType_shelter, kShader_cat_shelter },
    { eKFTType_clothingGroup, kShader_cat_clothing },
    { eKFTType_tools, kShader_cat_tools },
    { eKFTType_hut, kShader_cat_shelter },
    { eKFTType_wallSegment, kShader_cat_wallpaper_panel },
    { eKFTType_wall, kShader_cat_wallpaper_panel },
    { eKFTType_door, kShader_cat_doors },
    { eKFTType_window, kShader_cat_windows },
    { eKFTType_roof, kShader_cat_roof },
    { eKFTType_seating, kShader_cat_seating },
    { eKFTType_beds, kShader_cat_beds },
    { eKFTType_lighting, kShader_cat_lighting },
    { eKFTType_surface, kShader_cat_surfaces },
    { eKFTType_plumbing, kShader_cat_plumbing },
    { eKFTType_leisure, kShader_cat_decorative },
    { eKFTType_otherPlans, kShader_cat_misc },
    { eKFTType_firepit_stove, kShader_cat_fireplaces },
    { eKFTType_hats, kShader_hats },
    { eKFTType_glasses, kShader_main_plans },
    { eKFTType_shirts, kShader_undershirts },
    { eKFTType_pants, kShader_pants_skirts },
    { eKFTType_shoes, kShader_shoes },
    { eKFTType_arm, kShader_arm_accessories },
    { eKFTType_waist, kShader_waist_accessories },
    { eKFTType_jewelry, kShader_jewerly },
    { eKFTType_forge, kShader_cat_misc },
    { eKFTType_benchRock, kShader_cat_misc },
    { eKFTType_bench1, kShader_cat_misc },
    { eKFTType_bench2, kShader_cat_misc },
    { eKFTType_hitchingPostRaft, kShader_cat_misc },
    { eKFTType_hitchingPostCanoe, kShader_cat_misc },
    { eKFTType_hitchingPostCatamaran, kShader_cat_misc },
    { eKFTType_ropeBridge, kShader_cat_misc },
    { eKFTType_none, kShader_main_plans },
};

KFTTarget::KFTTarget(KFTTarget::eKFTType mode, UIObjectBase* parent)
    : m_gridShaderTable("KFT_item%s", kNumGridCells, 2)
    , m_resourceIconTable("KFT_ResourceIcon%s", 6, 1)
    , m_ptsIconTable("KFT_PTSIcon%s", KFTRecord::kPlaceToolSkillCount, 1)
    , m_motiveIconTable("KFT_MotiveIcon%s", KFTRecord::kMotiveBoxCount, 1)
    , m_motiveValueTable("KFT_MotiveValue%s", KFTRecord::kMotiveBoxCount, 1)
    , m_resourceValueTable("KFT_ResourceValue%s", KFTRecord::kResourceBoxCount, 1)
    , m_resourceColorTable("KFT_ResourceColor%s", KFTRecord::kResourceBoxCount, 1)
    , m_resourceNameTable("KFT_ResourceName%s", KFTRecord::kResourceBoxCount, 1)
    , m_ptsColorTable("KFT_PTSColor%s", KFTRecord::kPlaceToolSkillCount, 1)
    , m_ptsNameTable("KFT_PTSName%s", KFTRecord::kPlaceToolSkillCount, 1)
    , m_filterId(0)
    , m_currentCell(0)
    , m_records(eastl::allocator("EASTL vector"))
    , m_HelpIndex(0)
    , m_bInToolMode(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(16, "kftSel", NULL, "kftDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_parent = parent;
    m_records.reserve(32);
    m_mode = mode;
    m_object = PLNTarget::m_object;
    m_planCrafted = 0;

    if (m_lastMode == mode)
    {
        m_currentCell = m_lastIndex;
    }
    m_lastMode = mode;

    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &KFTTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &KFTTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &KFTTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &KFTTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = KFTTargetName;
    UIObjectBaseInit();

    int i;
    for (i = 0; i < KFTRecord::kResourceBoxCount; i++)
    {
        InstallGetVariableCommand(m_resourceColorTable[i]);
        InstallGetLocalizableCommand(m_resourceNameTable[i]);
        InstallGetLocalizableCommand(m_resourceValueTable[i]);
    }
    for (i = 0; i < KFTRecord::kPlaceToolSkillCount; i++)
    {
        InstallGetVariableCommand(m_ptsColorTable[i]);
        InstallGetLocalizableCommand(m_ptsNameTable[i]);
    }
    for (i = 0; i < KFTRecord::kMotiveBoxCount; i++)
    {
        InstallGetLocalizableCommand(m_motiveValueTable[i]);
    }
    BlankAllGridItemShaders();

    InstallGetVariableCommand("KFT_exists");
    InstallGetVariableCommand(KFT_SelectedCell);
    InstallGetVariableCommand(KFT_ResourceBoxCount);
    InstallGetVariableCommand(KFT_MotiveBoxCount);
    InstallGetVariableCommand(KFT_EnableBuildCallout);
    InstallGetVariableCommand(KFT_TotInv);
    InstallGetVariableCommand(KFT_NewInv);
    InstallGetVariableCommand(KFT_UnavInv);
    InstallGetVariableCommand(KFT_Circle);
    InstallGetVariableCommand(KFT_Display3D);

    InstallSetVariableCommand(KFT_Accept);
    InstallSetVariableCommand(KFT_Cancel);
    InstallSetVariableCommand(KFT_Pause);
    InstallSetVariableCommand(KFT_ShowCallback);
    InstallSetVariableCommand(KFT_HideCallback);
    InstallSetVariableCommand(KFT_Hi);
    InstallSetVariableCommand(KFT_ScrollCB);
    InstallSetVariableCommand(KFT_ShadMax);
    InstallSetVariableCommand(KFT_ShadToItem);
    InstallSetVariableCommand("KFT_rgKey");
    InstallSetVariableCommand("KFT_rgOffSetX");
    InstallSetVariableCommand("KFT_rgOffSetY");
    InstallSetVariableCommand("KFT_Rollover");
    InstallSetVariableCommand("KFT_rgSizeX");
    InstallSetVariableCommand("KFT_rgSizeY");
    InstallSetVariableCommand(KFT_Hover);

    InstallGetLocalizableCommand(KFT_ScreenTitle);
    InstallGetLocalizableCommand(KFT_PlanName);
    InstallGetLocalizableCommand(KFT_PlanDescription);

    Install2DObject(KFT_ObjDisp2D, get_blank_shader_id(), 0);
    bool found = false;
    for (int i = 0; i < eKFTType_cardinal && !found; i++)
    {
        if (m_mode == ModeShaderTable[i].mode || ModeShaderTable[i].mode == eKFTType_none)
        {
            Install2DObject(KFT_TitleIcon, ModeShaderTable[i].shader, 0);
            found = true;
        }
    }

    InstallAudio(KFT_SND_BROWSE, kSample_ui_browse);
    InstallAudio(KFT_SND_ERR, kSample_ui_out_of_bounds);
    InstallAudio(KFT_SND_SEL, kSample_ui_select);
    InstallAudio(KFT_SND_CANCEL, kSample_ui_cancel);
    InstallAudio(KFT_SND_OPEN, kSample_ui_open);
    InstallAudio(KFT_SND_SEL_PLAN, kSample_ui_plan_select);

    m_filterId = pushAptButtonFilterALL(KFTTargetName);
    InstallUpdate(UIUpdateTable::eHighPriority);

    PopulateRecordsForMode(mode);
    for (int i = 0; i < kNumGridCells; i++)
    {
        bool fail = true;
        if (i < (int)m_records.size())
        {
            KFTRecord* pRec = m_records[i];
            if (pRec && pRec->shaderId)
            {
                Install2DObject(m_gridShaderTable[i], pRec->shaderId, 0);
                fail = false;
            }
        }
        if (fail)
        {
            Install2DObject(m_gridShaderTable[i], get_blank_shader_id(), 0);
        }
    }

    UpdatedSelectedItemInfo();
    SetupCraftingCamera();
    UIAUDIO::Instance()->PlaySound(kSample_ui_page_turn);

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Crafting);
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "KFTTarget::KFTTarget");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#else
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "KFTTarget::KFTTarget");
#endif
    H2DTarget::IncPause(false);
}

KFTTarget::~KFTTarget()
{
    m_lastIndex = m_currentCell;
    H2DTarget::ReleasePause(false);
    _gd.SetBuildBuyMode(false);
    DeleteAllRecords();
    m_FireMarshall.EnforceFireCode();

    UIObjectBaseClean();
    RestoreCamera();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Crafting);
    UIObjectBase::popAptButtonFilter(m_filterId);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "KFTTarget::~KFTTarget");
    }
#else
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "KFTTarget::~KFTTarget");
#endif
    InteractorModule::BlueprintInteractor::BlueprintNotifyQuittingBuildbuy();
}

void KFTTarget::DeleteAllRecords()
{
    for (KFTRecord* const* it = m_records.begin(); it != m_records.end(); ++it)
    {
        KFTRecord* pRec = *it;
        int i;
        for (i = 0; i < KFTRecord::kResourceBoxCount; i++)
        {
            if (pRec->resources[i])
            {
                SAFE_DELETE(pRec->resources[i]);
            }
        }
        for (i = 0; i < KFTRecord::kPlaceToolSkillCount; i++)
        {
            if (pRec->PTSs[i])
            {
                SAFE_DELETE(pRec->PTSs[i]);
            }
        }

        delete pRec;
    }

    m_records.clear();
}

void KFTTarget::EnterToolMode()
{
    m_bInToolMode = true;
    UIObjectBase::UnInstallAudio(KFT_SND_BROWSE);
}

void KFTTarget::ExitToolMode()
{
    m_bInToolMode = false;
    InstallAudio(KFT_SND_BROWSE, kSample_ui_browse);
}

bool KFTTarget::InToolMode() { return m_bInToolMode; }

void KFTTarget::SetVariable(const char* szVar, const char* zValue)
{
    if (varcmp(KFT_Accept, szVar))
    {
        KFTRecord* pRec = GetCurrentItem();
        if (!pRec)
        {
            return;
        }

        bool playErrorSound = true;
        if (IsCraftingRequirementsMet(pRec))
        {
            m_planCrafted = pRec->id;
            playErrorSound = false;
            if ((IsCraftingBenchType(m_object) || pRec->type != kPlanTypeObject) && pRec->type != kPlanTypeHut)
            {
                PlanManager* pPlanManager = PlanManager::GetInstance();
                const Plan* pPlan = pPlanManager->GetPlanByID(m_planCrafted);
                pPlan->ChargeTheSimForThePlan();
                UIAUDIO::Instance()->PlaySound(kSample_ui_plan_select);
                end_dialog(true);
            }
            else if (pRec->type == kPlanTypeObject || pRec->type == kPlanTypeHut)
            {
                bool placementOk = true;
                if (pRec->type == kPlanTypeHut)
                {
                    bool found = false;
                    for (int i = 0; i < kNumHuts && !found; i++)
                    {
                        if (pRec->id == HutDataTable[i].planId)
                        {
                            placementOk = _gd.GetMemoryMeterWin()->TestPlacementCostOK(
                                HutDataTable[i].objectCount, HutDataTable[i].nodesCount, HutDataTable[i].RAMCount);
                            found = true;
                        }
                    }
                }

                if (m_FireMarshall.AllowPlacement() && placementOk)
                {
                    VisibilityCallFunction(false);
                }
                else
                {
                    playErrorSound = true;
                }
            }
        }

        if (playErrorSound)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_error);
            return;
        }

        UIAUDIO::Instance()->PlaySound(kSample_ui_plan_select);
    }
    else if (varcmp(KFT_Cancel, szVar))
    {
        end_dialog(false);
    }
    else if (varcmp(KFT_Pause, szVar)) {}
    else if (varcmp(KFT_ShowCallback, szVar)) {}
    else if (varcmp(KFT_HideCallback, szVar))
    {
        _gd.SetBuildBuyMode(true);
        bool hutOrWallSegment = false;
        for (int i = 0; i < kNumHuts && !hutOrWallSegment; i++)
        {
            if (HutDataTable[i].planId == GetCurrentItem()->id)
            {
                hutOrWallSegment = true;
            }
        }

        KFTInteractorManager::eKFTIMToolMode mode = KFTInteractorManager::eKFTIMToolMode_objects;
        if (hutOrWallSegment)
        {
            mode = KFTInteractorManager::eKFTIMToolMode_huts;
        }
        m_InteractorManager.EnterToolMode(this, GetCurrentItem(), mode);
    }
    else if (varcmp(KFT_Hi, szVar))
    {
        int testCell = 0;
        Sscanf(zValue, "%d", &testCell);
        if (testCell < (int)m_records.size())
        {
            m_currentCell = testCell;
            UpdatedSelectedItemInfo();
            m_lastIndex = m_currentCell;
        }
    }
    else if (varcmp(KFT_Hover, szVar)) {}
    else if (varcmp(KFT_ScrollCB, szVar)) {}
    else if (varcmp(KFT_ShadMax, szVar))
    {
        int numCellsNeeded = 0;
        Sscanf(zValue, "%d", &numCellsNeeded);
    }
    else if (varcmp(KFT_ShadToItem, szVar))
    {
        int gridShaderIndex;
        int itemIndex;
        Sscanf(zValue, "%d,%d", &gridShaderIndex, &itemIndex);
        KFTRecord* pRec = NULL;
        if (itemIndex >= 0 && itemIndex < (int)m_records.size())
        {
            pRec = m_records[itemIndex];
        }

        if (((const int&)gridShaderIndex) < kNumGridCells)
        {
            if (itemIndex >= 0 && pRec && pRec->shaderId)
            {
                Install2DObject(m_gridShaderTable[gridShaderIndex], pRec->shaderId, 0);
            }
            else
            {
                Install2DObject(m_gridShaderTable[gridShaderIndex], get_blank_shader_id(), 0);
            }
        }
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (strcmp("KFT_rgKey", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(zValue);
    }
    else if (strcmp("KFT_rgOffSetX", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(zValue));
    }
    else if (strcmp("KFT_rgOffSetY", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(zValue));
    }
    else if (strcmp("KFT_rgSizeX", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(zValue));
    }
    else if (strcmp("KFT_rgSizeY", szVar) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(zValue));
    }
#endif
    else if (strcmp("KFT_Rollover", szVar) == 0)
    {
        if (!InToolMode() && _globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
}

char* KFTTarget::GetVariable(const char* szVar)
{
    bool bTestSize = true;
    char* pResultString = (char*)SimsAptMalloc(kReturnStringSize);
    memset(pResultString, 0, kReturnStringSize);

    if (varcmp(KFT_exists, szVar))
    {
        strcpy(pResultString, "loaded");
    }
    else if (strncmp("KFT_ResourceColor", szVar, 17) == 0)
    {
        int resNum = 0;
        Sscanf(szVar, "KFT_ResourceColor%d", &resNum);
        KFTRecord* pRec = GetCurrentItem();
        if (pRec && pRec->resources[resNum])
        {
            KFTResourceRecord* rec = pRec->resources[resNum];
            strcpy(pResultString, rec->haveCount >= rec->needCount ? "1" : "0");
        }
        else
        {
            strcpy(pResultString, "2");
        }
    }
    else if (strncmp("KFT_PTSColor", szVar, 12) == 0)
    {
        int ptsNum = 0;
        Sscanf(szVar, "KFT_PTSColor%d", &ptsNum);
        KFTRecord* pRec = GetCurrentItem();
        if (pRec && pRec->PTSs[ptsNum])
        {
            strcpy(pResultString, pRec->PTSs[ptsNum]->satisfied ? "1" : "0");
        }
        else
        {
            strcpy(pResultString, "2");
        }
    }
    else if (varcmp(KFT_SelectedCell, szVar))
    {
        char cellStr[32];
        Sprintf(cellStr, "%d", m_currentCell);
        strcpy(pResultString, cellStr);
    }
    else if (varcmp(KFT_ResourceBoxCount, szVar))
    {
        int resourceCount = 0;
        KFTRecord* pRec = GetCurrentItem();
        if (pRec)
        {
            for (int i = 0; i < KFTRecord::kResourceBoxCount; i++)
            {
                if (pRec->resources[i])
                {
                    resourceCount++;
                }
            }
        }
        Sprintf(pResultString, "%d", resourceCount);
    }
    else if (varcmp(KFT_MotiveBoxCount, szVar))
    {
        int count = 0;
        KFTRecord* pRec = GetCurrentItem();
        if (pRec)
        {
            for (int i = 0; i < KFTRecord::kMotiveBoxCount; i++)
            {
                if (pRec && pRec->motives[i] >= 0)
                {
                    count++;
                }
            }
        }
        Sprintf(pResultString, "%d", count);
    }
    else if (varcmp(KFT_EnableBuildCallout, szVar))
    {
        bool rc = false;
        KFTRecord* pRec = GetCurrentItem();
        if (pRec)
        {
            rc = IsCraftingRequirementsMet(pRec);
        }
        strcpy(pResultString, rc ? "1" : "0");
    }
    else if (varcmp(KFT_TotInv, szVar))
    {
        int count = m_records.size();
        Sprintf(pResultString, "%d", count);
    }
    else if (varcmp(KFT_NewInv, szVar))
    {
        for (int i = 0; i < (int)m_records.size(); i++)
        {
            if (m_records[i]->bNew)
            {
                char tackStr[8];
                Sprintf(tackStr, "%d,", i);
                strcat(pResultString, tackStr);
            }
        }
    }
    else if (varcmp(KFT_UnavInv, szVar))
    {
        char* unavString = GetUnavailableList();
        if (unavString)
        {
            SimsAptFreeFunc(pResultString);
            pResultString = unavString;
            bTestSize = false;
        }
    }
    else if (varcmp(KFT_Circle, szVar))
    {
        EController* pCtrl = _pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex());
        bool pressed = pCtrl->GetCmdDown(ECTRL_CMD_OPEN_XAM_REL, m_filterId);
        if (pressed)
        {
            strcpy(pResultString, "1");
        }
        else
        {
            strcpy(pResultString, "0");
        }
    }
    else if (varcmp(KFT_Display3D, szVar))
    {
        strcpy(pResultString, "0");
    }

    if (bTestSize)
    {
        strlen(pResultString);
    }
    return pResultString;
}

unsigned short* KFTTarget::GetLocalizable(const char* szVar)
{
    unsigned short widestring[4096] = { 0 };
    if (varcmp(KFT_ScreenTitle, szVar))
    {
        ewcscpy(widestring, _globals.GetPDAString("header_crafting"));
        bool found = false;
        int i = 0;
        do
        {
            if (PLNTarget::PLNIconDataTable[i].kftType == m_mode)
            {
                ewcscat(widestring, (const unsigned short*)L" - ");
                ewcscat(widestring, _globals.GetPDAString(PLNTarget::PLNIconDataTable[i].dbStringName));
                found = true;
            }
            i++;
        } while (!found && i < PLNTarget::kNumIcons);
    }
    else if (varcmp(KFT_PlanName, szVar))
    {
        KFTRecord* pRec = GetCurrentItem();
        if (pRec)
        {
            ewcscpy(widestring, pRec->name.c_str());
        }
    }
    else if (varcmp(KFT_PlanDescription, szVar))
    {
        KFTRecord* pRec = GetCurrentItem();
        if (pRec)
        {
            ewcscpy(widestring, pRec->description.c_str());
        }
    }
    else if (strncmp("KFT_ResourceName", szVar, 16) == 0)
    {
        int resNum = 0;
        Sscanf(szVar, "KFT_ResourceName%d", &resNum);
        KFTRecord* pRec = GetCurrentItem();
        if (pRec && pRec->resources[resNum])
        {
            ewcscpy(widestring, pRec->resources[resNum]->name.c_str());
        }
    }
    else if (strncmp("KFT_ResourceValue", szVar, 17) == 0)
    {
        int resNum = 0;
        Sscanf(szVar, "KFT_ResourceValue%d", &resNum);
        KFTRecord* pRec = GetCurrentItem();
        if (pRec && pRec->resources[resNum])
        {
            int haveCount = pRec->resources[resNum]->haveCount;
            int needCount = pRec->resources[resNum]->needCount;
            char numStr[32];
            BString2 numStr2;

            Sprintf(numStr, "%d", haveCount);
            numStr2.assignDebug(numStr);
            ewcscat(widestring, numStr2.c_str());
            ewcscat(widestring, (const unsigned short*)L"/");
            Sprintf(numStr, "%d", needCount);
            numStr2.assignDebug(numStr);
            ewcscat(widestring, numStr2.c_str());
        }
    }
    else if (strncmp("KFT_PTSName", szVar, 11) == 0)
    {
        int resNum = 0;
        Sscanf(szVar, "KFT_PTSName%d", &resNum);
        KFTRecord* pRec = GetCurrentItem();
        if (pRec && pRec->PTSs[resNum])
        {
            ewcscpy(widestring, pRec->PTSs[resNum]->name.c_str());
        }
    }
    else if (strncmp("KFT_MotiveValue", szVar, 15) == 0)
    {
        int resNum = 0;
        Sscanf(szVar, "KFT_MotiveValue%d", &resNum);
        KFTRecord* pRec = GetCurrentItem();
        if (pRec && pRec->motives[resNum] != -1)
        {
            ewcscpy(widestring, pRec->motiveBenefit[resNum].c_str());
        }
    }
    else
    {
        return NULL;
    }

    ewcslen(widestring);
    UIQDTarget::UIQDSubstitutionStrings(widestring);
    ewcslen(widestring);

    unsigned short* pResultString = (unsigned short*)SimsAptMalloc((ewcslen(widestring) + 1) * sizeof(*pResultString));
    ewcscpy(pResultString, widestring);
    return pResultString;
}

void KFTTarget::Update()
{
    m_InteractorManager.Update();
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
    m_FireMarshall.LaunchWarnings();
}

bool KFTTarget::end_dialog(bool bAccepted)
{
    if (_gd.m_CraftingMode == GameData::kCraftingModeDirect)
    {
        cXObject::SetOverrideDialogReturnCode(bAccepted ? kTrueComplete : kFalseComplete);
    }
    m_parent->SetVariable("KFTNotifyComplete", bAccepted ? "0" : "1");
    return true;
}

void KFTTarget::UpdatedSelectedItemInfo()
{
    KFTRecord* pRec = GetCurrentItem();
    int i;
    if (pRec)
    {
        if (pRec->largeShaderId)
        {
            Install2DObject("KFT_ObjDisp2D", pRec->largeShaderId, 0);
        }
        else if (pRec->shaderId)
        {
            Install2DObject("KFT_ObjDisp2D", pRec->shaderId, 0);
        }
        else
        {
            Install2DObject("KFT_ObjDisp2D", get_blank_shader_id(), 0);
        }

        for (i = 0; i < KFTRecord::kResourceBoxCount; i++)
        {
            unsigned int resid = get_blank_shader_id();
            if (pRec->resources[i])
            {
                resid = pRec->resources[i]->shaderId;
            }
            Install2DObject(m_resourceIconTable[i], resid, 0);
        }

        for (i = 0; i < KFTRecord::kPlaceToolSkillCount; i++)
        {
            unsigned int resid = get_blank_shader_id();
            if (pRec->PTSs[i])
            {
                resid = pRec->PTSs[i]->shaderId;
            }
            Install2DObject(m_ptsIconTable[i], resid, 0);
        }

        for (i = 0; i < KFTRecord::kMotiveBoxCount; i++)
        {
            unsigned int resid = get_blank_shader_id();
            if (pRec->motives[i] >= 0)
            {
                resid = UISimulatorSupport::MotiveShaderIDs[pRec->motives[i] % kCatalogRatingCount];
            }
            Install2DObject(m_motiveIconTable[i], resid, 0);
        }
    }
    else
    {
        BlankAllGridItemShaders();
        Install2DObject(KFT_ObjDisp2D, kShader_empty, 0);
    }
}

void KFTTarget::BlankAllGridItemShaders()
{
    int i;
    unsigned int blank = get_blank_shader_id();
    for (i = 0; i < KFTRecord::kResourceBoxCount; i++)
    {
        Install2DObject(m_resourceIconTable[i], blank, 0);
    }
    for (i = 0; i < KFTRecord::kPlaceToolSkillCount; i++)
    {
        Install2DObject(m_ptsIconTable[i], blank, 0);
    }
    for (i = 0; i < KFTRecord::kMotiveBoxCount; i++)
    {
        Install2DObject(m_motiveIconTable[i], blank, 0);
    }
}

void KFTTarget::VisibilityCallFunction(bool bShow)
{
    if (bShow)
    {
        UpdatedSelectedItemInfo();
#if defined(EA_PLATFORM_REVOLUTION)
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "KFTTarget::VisibilityCallFunction Show");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
#else
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "KFTTarget::VisibilityCallFunction Show");
#endif
        AptViewer_CallFunction("kftShow", NULL, NULL, 0, NULL);
    }
    else
    {
        m_InteractorManager.Initialize();
#if defined(EA_PLATFORM_REVOLUTION)
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "KFTTarget::VisibilityCallFunction Hide");
#else
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "KFTTarget::VisibilityCallFunction Hide");
#endif
        AptViewer_CallFunction("kftHide", NULL, NULL, 0, NULL);
    }
}

void KFTTarget::ExitBBHMode(bool bAccepted)
{
    if (bAccepted)
    {
        PlanManager* pPlanManager = PlanManager::GetInstance();
        const Plan* pPlan = pPlanManager->GetPlanByID(m_planCrafted);
        pPlan->ChargeTheSimForThePlan();
        DeleteAllRecords();
        PopulateRecordsForMode(m_mode);
    }

    VisibilityCallFunction(true);
    UISimulatorSupport::play_sound(kSample_ui_close);
}

char* KFTTarget::GetUnavailableList()
{
    int size = m_records.size() * 5;
    char* retData = (char*)SimsAptMalloc(size + 1);
    memset(retData, 0, size + 1);
    char* retInsert = retData;

    for (int i = 0; i < (int)m_records.size(); i++)
    {
        KFTRecord* pRec = m_records[i];
        if (pRec && !IsCraftingRequirementsMet(pRec))
        {
            Sprintf(retInsert, "%2.2d,", i);
            retInsert += strlen(retInsert);
        }
    }

    return retData;
}

KFTRecord* KFTTarget::GetCurrentItem()
{
    if (m_currentCell >= 0 && m_currentCell < (int)m_records.size())
    {
        return m_records[m_currentCell];
    }
    return NULL;
}

bool KFTTarget::IsCraftingRequirementsMet(KFTRecord* pRec)
{
    if (pRec)
    {
        bool satisfied = true;
        int i = 0;
        do
        {
            if (pRec->resources[i] && !PlanManager::GetInstance()->IgnoringRequirements() &&
                pRec->resources[i]->haveCount < pRec->resources[i]->needCount)
            {
                satisfied = false;
            }
            i++;
        } while (satisfied && i < KFTRecord::kResourceBoxCount);

        i = 0;
        do
        {
            if (pRec->PTSs[i] && !pRec->PTSs[i]->satisfied)
            {
                satisfied = false;
            }
            i++;
        } while (satisfied && i < KFTRecord::kPlaceToolSkillCount);
        return satisfied;
    }

    return false;
}

void KFTTarget::PopulateRecordsForMode(KFTTarget::eKFTType type)
{
    const Plan* pPlanData;
    m_records.clear();
    if (IsCraftingBenchType(type))
    {
        m_object = type;
        type = eKFTType_none;
    }

    PlanManager* pPlanManager = PlanManager::GetInstance();
    pPlanData = pPlanManager->GetPlan(type, NULL, m_object);
    while (pPlanData)
    {
        if (pPlanManager->IsPlanUnlocked(pPlanData->ID))
        {
            AddRecord(pPlanData);
        }
        pPlanData = pPlanManager->GetPlan(type, pPlanData, m_object);
    }
}

bool KFTTarget::AddRecord(const Plan* pPlanData)
{
    BString2 temp;
    ELocString name;
    int i;

    KFTRecord* pRec = new KFTRecord();
    m_records.push_back(pRec);
    m_records.size();

    char str[1028];
    InventoryItems* pFamilyInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
    for (i = 0; i < pPlanData->GetNumberOfResources(); i++)
    {
        InventoryTokens* pResource = pPlanData->GetResource(i);
        int count = pPlanData->GetResourceCount(i);
        if (!count)
        {
            continue;
        }

        KFTResourceRecord* r = new KFTResourceRecord();
        if (pResource->GetName(name))
        {
            r->name.assign(name.c_str());
        }

        r->shaderId = pResource->GetSmallShaderSymbol(false);
        if (r->shaderId == 0)
        {
            r->shaderId = pResource->GetLargeShaderSymbol(false);
            if (r->shaderId == 0)
            {
                r->shaderId = kShader_shd_____;
            }
        }

        r->needCount = count;
        r->haveCount = 0;
        if (pFamilyInventory)
        {
            r->haveCount = pFamilyInventory->GetTokenItemCount(pResource->ID);
        }
        if (PlanManager::cheatIgnoreResources || _gd.IsAuthorMode())
        {
            r->haveCount = r->needCount;
        }
        pRec->resources[i] = r;
    }

    for (i = 0; i < pPlanData->GetNumberOfRequirements(); i++)
    {
        int level = pPlanData->GetRequirementLevel(i);
        KFTPlaceToolSkillRecord* p = new KFTPlaceToolSkillRecord();
        if (pPlanData->GetRequirementName(i, name))
        {
            p->name.assign(name.c_str());
            if (level > 0)
            {
                p->name.append((const unsigned short*)L": ");
                Sprintf(str, "%d", level);
                temp.assignDebug(str);
                p->name.append(temp);
            }
        }
        else
        {
            p->name.assign((const unsigned short*)L"");
        }

        p->shaderId = pPlanData->GetRequirementShader(i);
        p->satisfied = pPlanData->DoesSimFillRequirement(i, m_object);
        pRec->PTSs[i] = p;
    }

    for (i = 0; i < KFTRecord::kMotiveBoxCount; i++)
    {
        int count = pPlanData->GetNumberOfMotivesForCatalog();
        if (i < count)
        {
            char numStr[32];
            pRec->motives[i] = pPlanData->GetCatalogMotive(i);
            Sprintf(numStr, "%d", pPlanData->GetCatalogValue(i));
            pRec->motiveBenefit[i].assignDebug(numStr);
        }
        else
        {
            pRec->motives[i] = -1;
        }
    }

    pRec->id = pPlanData->ID;
    pRec->type = pPlanData->type;
    pRec->guid = pPlanData->GetGUID();
    pRec->bNew = false;

    if (pPlanData->GetName(name))
    {
        pRec->name.assign(name.c_str());
    }
    else
    {
        pRec->name.assign((const unsigned short*)L"");
    }
    if (pPlanData->GetDescription(name))
    {
        pRec->description = name.c_str();
    }
    else
    {
        pRec->description.assign((const unsigned short*)L"");
    }

    pRec->shaderId = pPlanData->GetSmallShaderSymbol();
    pRec->largeShaderId = pPlanData->GetLargeShaderSymbol();
    return true;
}

bool KFTTarget::IsClothingType(KFTTarget::eKFTType type)
{
    if (type >= eKFTType_first_clothing && type <= eKFTType_last_clothing)
    {
        return true;
    }
    return false;
}

bool KFTTarget::IsCraftingBenchType(KFTTarget::eKFTType type)
{
    if (type >= eKFTType_first_crafting_bench && type <= eKFTType_last_crafting_bench)
    {
        return true;
    }
    return false;
}

bool KFTTarget::HasPlanType(KFTTarget::eKFTType type, KFTTarget::eKFTType benchType)
{
    bool rc = false;
    PlanManager* pPlanManager = PlanManager::GetInstance();
    const Plan* pPlan = pPlanManager->GetPlan(type, NULL, benchType);
    if (pPlan)
    {
        rc = true;
    }
    return rc;
}

KFTInteractorManager::KFTInteractorManager()
{
    m_Item = NULL;
    m_pBBHTarget = NULL;
    m_counterExitInteractionMode = 0.0f;
}

KFTInteractorManager::~KFTInteractorManager() { SAFE_DELETE(m_pBBHTarget); }

void KFTInteractorManager::Initialize()
{
    if (!m_pBBHTarget)
    {
        m_pBBHTarget = new BBHTarget(true);
    }
}

void KFTInteractorManager::EnterToolMode(KFTTarget* pKFTTarget,
                                         KFTRecord* pRec,
                                         KFTInteractorManager::eKFTIMToolMode mode)
{
    m_pKFTTarget = pKFTTarget;
    m_Item = pRec;
    m_pBBHTarget->ShowBuildBuyHUD();
    m_pKFTTarget->EnterToolMode();

    if (mode == eKFTIMToolMode_huts)
    {
        EnterHutPlacementMode(pRec->id);
    }
    else
    {
        EnterPlaceMode();
    }
}

void KFTInteractorManager::ExitInteractionMode(bool bPlaced)
{
    UISimulatorSupport::set_interactor_to_null();
    m_pKFTTarget->ExitBBHMode(bPlaced);
    m_pBBHTarget->HideBuildBuyHUD();
    m_pKFTTarget->ExitToolMode();
    _gd.SetBuildBuyMode(false);
}

void KFTInteractorManager::Update()
{
    if (m_pBBHTarget && m_pBBHTarget->IsBuildBuyHUDActive())
    {
        m_pBBHTarget->UpdateBuildBuyHUD();
    }

    if (m_counterExitInteractionMode > 0.0f)
    {
        m_counterExitInteractionMode -= _dt;
        if (m_counterExitInteractionMode <= 0.0f)
        {
            ExitInteractionMode(true);
        }
    }
}

void KFTInteractorManager::UpdateBBHState(BBHPriceInfo* info, unsigned int shaderId, int mode, bool bSellingPig)
{
    m_pBBHTarget->SetSellingPig(bSellingPig);
    m_pBBHTarget->SetBBHMode((BBHTarget::eBBHMode)mode);
    m_pBBHTarget->SetCurrentPriceAndShaderID(info, shaderId);
}

void KFTInteractorManager::EnterPlaceMode()
{
    if (!m_Item)
    {
        return;
    }
    if (!m_Item->guid)
    {
        return;
    }

    ObjSelector* pObjSelector = GetObjectFolder()->GetSelectorByGUID(m_Item->guid);
    if (!pObjSelector)
    {
        m_Item->guid = kGUID_placeholder;
    }

    BBHPriceInfo priceInfo;
    priceInfo.count = 1;
    priceInfo.value = 0;
    priceInfo.toolActive = true;
    UpdateBBHState(&priceInfo, m_Item->shaderId, BBHTarget::eBBHMode_Place, false);

    InteractorModule::PlaceManipulator::PlaceManipulatorParams params;
    params.iPlayerID = 0;
    params.fnNotificationCallBack =
        (void (*)(InteractorModule::Interactor::CallbackData*))static_PlaceManipulatorCallback;
    params.uiCallbackUserData = (int)this;
    params.m_ObjectGUID = pObjSelector->GetGUID(); // POTENTIAL RETAIL BUG: pObjSelector may be NULL
    params.m_IsInventoryMode = true;
    params.m_ColorIndex = 0;
    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

void KFTInteractorManager::EnterHutPlacementMode(int planId)
{
    if (!m_Item)
    {
        return;
    }

    BBHPriceInfo priceInfo;
    priceInfo.count = 1;
    priceInfo.value = 0;
    priceInfo.toolActive = true;
    UpdateBBHState(&priceInfo, m_Item->shaderId, BBHTarget::eBBHMode_Place, false);

    InteractorModule::HutPlaceManipulator::HutPlaceManipulatorParams params;
    params.iPlayerID = 0;
    params.fnNotificationCallBack =
        (void (*)(InteractorModule::Interactor::CallbackData*))static_HutPlaceManipulatorCallback;
    params.uiCallbackUserData = (int)this;
    params.m_binaryGUID = kBinary_hut_recipe_01_bin;
    params.m_ObjectGUID = kGUID_placeholder;

    for (int i = 0; i < KFTTarget::kNumHuts; i++)
    {
        if (planId != KFTTarget::HutDataTable[i].planId)
        {
            continue;
        }

        params.m_binaryGUID = KFTTarget::HutDataTable[i].binaryGuid;
        params.m_ObjectGUID = KFTTarget::HutDataTable[i].placementObjectGuid;
        if (_globals.Cheats.m_debugDisplayMotiveValues)
        {
            params.m_ObjectGUID = kGUID_placeholder;
        }
        break;
    }

    params.m_ColorIndex = 0;
    InteractorModule::InteractorManager::GetSingleton()->ChangeActiveInteractor(&params);
}

void KFTInteractorManager::static_PlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    KFTInteractorManager* pThis = (KFTInteractorManager*)pData->uiUserData;
    if (pThis)
    {
        pThis->PlaceModeCallback(pData);
    }
}

void KFTInteractorManager::static_HutPlaceManipulatorCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    KFTInteractorManager* pThis = (KFTInteractorManager*)pData->uiUserData;
    if (pThis)
    {
        pThis->HutPlaceModeCallback(pData);
    }
}

bool KFTInteractorManager::PlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            ExitInteractionMode(false);
            return true;

        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
        {
            const InteractorModule::PlaceManipulator::CallbackData* pPlaceData =
                (const InteractorModule::PlaceManipulator::CallbackData*)pData;
            if (_gd.IsAuthorMode() && pPlaceData->m_PlacedObject)
            {
                cXObject* pObject = pPlaceData->m_PlacedObject->GetInteractionLeader();
                if (pObject && (pObject->IsHutObject() || pObject->IsDoor() || pObject->IsWindow() ||
                                pObject->IsStructure() || pObject->IsRoof() || pObject->IsGate()))
                {
                    Behavior* beh = pObject->GetBehavior();
                    pObject->RunCheckTree(beh, pObject->GetID(), kTreeHutObjectForceCompletion, NULL);
                }
            }

            PlanManager::GetInstance()->ObjectPlanPlaced(m_Item->guid);
            UIAUDIO::Instance()->PlaySound(kSample_ui_aspiration_wheel);
            m_pKFTTarget->UpdateFireCode();
            m_counterExitInteractionMode = 1.0f;
            return true;
        }

        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->ToggleHutObjectTransparency();
            }
            return true;
        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            ExitInteractionMode(false);
            return true;
    }

    return false;
}

bool KFTInteractorManager::HutPlaceModeCallback(const InteractorModule::Interactor::CallbackData* pData)
{
    switch (pData->state)
    {
        case InteractorModule::Interactor::CNS_SESSION_CANCEL:
            ExitInteractionMode(false);
            return true;
        case InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS:
            UIAUDIO::Instance()->PlaySound(kSample_ui_aspiration_wheel);
            m_pKFTTarget->UpdateFireCode();
            m_counterExitInteractionMode = 1.0f;
            return true;
        case InteractorModule::Interactor::CNS_SHOW_CATALOG:
            if (_gd.m_pH2DTarget)
            {
                _gd.m_pH2DTarget->ToggleHutObjectTransparency();
            }
            return true;
        case InteractorModule::Interactor::CNS_EXIT_TOOL:
            ExitInteractionMode(false);
            return true;
    }

    return false;
}

void KFTTarget::SetupCraftingCamera()
{
    ESimsCam* pSimsCam = _gd.GetPlayerCamera();
    if (!pSimsCam)
    {
        return;
    }

    m_PrevCameraMode = pSimsCam->GetMode();
    SimsCameraParameters* pParams = pSimsCam->m_params;
    m_PrevZoom = pSimsCam->GetZoom();
    m_PrevTilt = pSimsCam->GetTilt();
    m_PrevMinZoom = pParams->m_minZoom;
    m_PrevMaxZoom = pParams->m_maxZoom;
    m_PrevMinTilt = pParams->m_minTilt;
    m_PrevMaxTilt = pParams->m_maxTilt;

    pParams->m_minZoom = 8.0f;
    pParams->m_maxZoom = 20.0f;
    pParams->m_minTilt = 20.0f;
    pParams->m_maxTilt = 60.0f;

    if (pSimsCam->GetZoom() < pParams->m_minZoom)
    {
        pSimsCam->SetZoom(pParams->m_minZoom);
    }
    else if (pSimsCam->GetZoom() > pParams->m_maxZoom)
    {
        pSimsCam->SetZoom(pParams->m_maxZoom);
    }
    if (pSimsCam->GetTilt() < pParams->m_minTilt)
    {
        pSimsCam->SetTilt(pParams->m_minTilt);
    }
    else if (pSimsCam->GetTilt() > pParams->m_maxTilt)
    {
        pSimsCam->SetTilt(pParams->m_maxTilt);
    }
}

void KFTTarget::RestoreCamera()
{
    ESimsCam* pSimsCam = _gd.GetPlayerCamera();
    if (!pSimsCam)
    {
        return;
    }

    SimsCameraParameters* pParams = pSimsCam->m_params;
    pParams->m_minZoom = m_PrevMinZoom;
    pParams->m_maxZoom = m_PrevMaxZoom;
    pParams->m_minTilt = m_PrevMinTilt;
    pParams->m_maxTilt = m_PrevMaxTilt;

    pSimsCam->SetMode((ESimsCam::CameraMode)m_PrevCameraMode);
    pSimsCam->SetZoom(m_PrevZoom);
    pSimsCam->SetTilt(m_PrevTilt);
    pSimsCam->CenterOnSelectedSim();
}
