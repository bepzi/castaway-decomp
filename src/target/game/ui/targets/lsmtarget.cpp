#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/aptstring.h"
#include "target/game/ui/targets/lsmtarget.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/simulator/utility/srand.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/appmain.h"
#include "common/base/core/wcharutil.h"
#include "target/game/aptauxpceorgl.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const char* const LSM_exists = "LSM_exists";
static const char* const LSM_select = "LSM_select";
static const char* const LSM_cancel = "LSM_cancel";
static const char* const LSM_left = "LSM_left";
static const char* const LSM_right = "LSM_right";
static const char* const LSM_legend = "LSM_legend";
static const char* const LSM_info_gadget = "LSM_info_gadget";
static const char* const LSM_info_gadget_bkg = "LSM_info_gadget_bkg";
static const char* const LSM_info_gadget_open_bkg_callback = "LSM_info_gadget_open_bkg_callback";
static const char* const LSM_info_gadget_close_bkg_callback = "LSM_info_gadget_close_bkg_callback";
static const char* const LSM_info_gadget_open_callback = "LSM_info_gadget_open_callback";
static const char* const LSM_info_gadget_close_callback = "LSM_info_gadget_close_callback";
static const char* const LSM_tween_callback = "LSM_tween_callback";
static const char* const LSM_island_name = "LSM_island_name";
static const char* const LSM_travel_time = "LSM_travel_time";
static const char* const LSM_plumbbob = "LSM_plumbbob";
static const char* const LSM_head_shdr = "LSM_head_shdr";
static const char* const LSM_legend_unlit_tiki_shdr = "LSM_legend_unlit_tiki_shdr";
static const char* const LSM_legend_lit_tiki_shdr = "LSM_legend_lit_tiki_shdr";
static const char* const LSM_legend_plumbbob = "LSM_legend_plumbbob";
static const char* const LSM_map_container = "LSM_map_container";
unsigned int LSMTarget::m_wrongIslandShaderTable[LotManager::kNumLots] = {
    kShader_maplot_1_u,  kShader_empty,       kShader_maplot_3_u,  kShader_maplot_4_u,  kShader_maplot_5_u,
    kShader_maplot_6_u,  kShader_maplot_7_u,  kShader_maplot_8_u,  kShader_maplot_9_u,  kShader_maplot_10_u,
    kShader_maplot_11_u, kShader_maplot_12_u, kShader_maplot_13_u, kShader_maplot_14_u, kShader_maplot_15_u,
    kShader_maplot_16_u, kShader_maplot_17_u, kShader_maplot_18_u, kShader_maplot_19_u, kShader_maplot_20_u,
    kShader_maplot_21_u, kShader_maplot_22_u, kShader_maplot_23_u, kShader_maplot_24_u, kShader_maplot_25_u,
    kShader_maplot_26_u, kShader_maplot_27_u
};
unsigned int LSMTarget::m_visibleShaderTable[LotManager::kNumLots] = {
    kShader_maplot_1_v,  kShader_empty,       kShader_maplot_3_v,  kShader_maplot_4_v,  kShader_maplot_5_v,
    kShader_maplot_6_v,  kShader_maplot_7_v,  kShader_maplot_8_v,  kShader_maplot_9_v,  kShader_maplot_10_v,
    kShader_maplot_11_v, kShader_maplot_12_v, kShader_maplot_13_v, kShader_maplot_14_v, kShader_maplot_15_v,
    kShader_maplot_16_v, kShader_maplot_17_v, kShader_maplot_18_v, kShader_maplot_19_v, kShader_maplot_20_v,
    kShader_maplot_21_v, kShader_maplot_22_v, kShader_maplot_23_v, kShader_maplot_24_v, kShader_maplot_25_v,
    kShader_maplot_26_v, kShader_maplot_27_v
};
unsigned int LSMTarget::m_visibleHighlightShaderTable[LotManager::kNumLots] = {
    kShader_maplot_1_v_h,  kShader_empty,         kShader_maplot_3_v_h,  kShader_maplot_4_v_h,  kShader_maplot_5_v_h,
    kShader_maplot_6_v_h,  kShader_maplot_7_v_h,  kShader_maplot_8_v_h,  kShader_maplot_9_v_h,  kShader_maplot_10_v_h,
    kShader_maplot_11_v_h, kShader_maplot_12_v_h, kShader_maplot_13_v_h, kShader_maplot_14_v_h, kShader_maplot_15_v_h,
    kShader_maplot_16_v_h, kShader_maplot_17_v_h, kShader_maplot_18_v_h, kShader_maplot_19_v_h, kShader_maplot_20_v_h,
    kShader_maplot_21_v_h, kShader_maplot_22_v_h, kShader_maplot_23_v_h, kShader_maplot_24_v_h, kShader_maplot_25_v_h,
    kShader_maplot_26_v_h, kShader_maplot_27_v_h
};
unsigned int LSMTarget::m_blockedShaderTable[LotManager::kNumLots] = {
    kShader_maplot_1_b,  kShader_empty,       kShader_maplot_3_b,  kShader_maplot_4_b,  kShader_maplot_5_b,
    kShader_maplot_6_b,  kShader_maplot_7_b,  kShader_maplot_8_b,  kShader_maplot_9_b,  kShader_maplot_10_b,
    kShader_maplot_11_b, kShader_maplot_12_b, kShader_maplot_13_b, kShader_maplot_14_b, kShader_maplot_15_b,
    kShader_maplot_16_b, kShader_maplot_17_b, kShader_maplot_18_b, kShader_maplot_19_b, kShader_maplot_20_b,
    kShader_maplot_21_b, kShader_maplot_22_b, kShader_maplot_23_b, kShader_maplot_24_b, kShader_maplot_25_b,
    kShader_maplot_26_b, kShader_maplot_27_b
};
unsigned int LSMTarget::m_blockedHighlightShaderTable[LotManager::kNumLots] = {
    kShader_maplot_1_b,  kShader_empty,       kShader_maplot_3_b,  kShader_maplot_4_b,  kShader_maplot_5_b,
    kShader_maplot_6_b,  kShader_maplot_7_b,  kShader_maplot_8_b,  kShader_maplot_9_b,  kShader_maplot_10_b,
    kShader_maplot_11_b, kShader_maplot_12_b, kShader_maplot_13_b, kShader_maplot_14_b, kShader_maplot_15_b,
    kShader_maplot_16_b, kShader_maplot_17_b, kShader_maplot_18_b, kShader_maplot_19_b, kShader_maplot_20_b,
    kShader_maplot_21_b, kShader_maplot_22_b, kShader_maplot_23_b, kShader_maplot_24_b, kShader_maplot_25_b,
    kShader_maplot_26_b, kShader_maplot_27_b
};
unsigned int LSMTarget::m_plumbbobShaderTable[kNumAnimFrames] = { kShader_plumb_bob_01, kShader_plumb_bob_02,
                                                                  kShader_plumb_bob_03, kShader_plumb_bob_04 };
unsigned int LSMTarget::m_litTikiShaderTable[kNumAnimFrames] = { kShader_torch_02, kShader_torch_03, kShader_torch_04,
                                                                 kShader_torch_05 };
int LSMTarget::m_islandCenterPointTable[kNumIslands][2] = { { -2, -10 }, { -414, -243 }, { -631, -10 } };
int LSMTarget::m_scrollTimeTable[kNumIslands][kNumIslands] = { { 0, 470, 516 }, { 470, 0, 318 }, { 516, 318, 0 } };
LSMTarget::LotRect LSMTarget::m_LotRectTable[LotManager::kNumLots] = {
    { 109, 148, 287, 368 },   { 3000, 3000, 3001, 3001 }, { 269, 230, 375, 364 },   { 269, 98, 447, 250 },
    { 355, 230, 447, 366 },   { 480, 256, 574, 366 },     { 630, 290, 716, 426 },   { 691, 290, 793, 426 },
    { 649, 400, 751, 490 },   { 581, 475, 683, 593 },     { 657, 474, 743, 600 },   { 716, 424, 812, 550 },
    { 690, 513, 812, 615 },   { 788, 434, 870, 600 },     { 540, 392, 670, 540 },   { 730, 298, 860, 446 },
    { 937, 324, 1167, 474 },  { 999, 221, 1181, 347 },    { 909, 222, 1031, 378 },  { 909, 134, 1031, 250 },
    { 1003, 121, 1099, 175 }, { 1073, 158, 1183, 268 },   { 1000, 158, 1096, 268 }, { 1081, 59, 1145, 181 },
    { 1120, 59, 1184, 181 },  { 994, 61, 1098, 141 },     { 909, 89, 1031, 165 }
};

LSMTarget::LSMTarget()
    : m_filterId(0)
    , m_shaderNameTable("LSM_%s", LotManager::kNumLots, 1)
    , m_tikiShaderNameTable("LSM_tiki%s", LotManager::kNumLots, 1)
    , m_offsetX(0)
    , m_offsetY(0)
    , m_updateCounter(0)
    , m_displayState(eMapState_map)
    , m_desiredIsland(0)
    , m_tweenActive(false)
    , m_infoTweenActive(false)
    , m_infoTweenActive2(false)
    , m_displayInfoLot(-1)
    , m_lastDisplayInfoLot(-2)
    , m_infoBoxOpen(true)
    , m_openBoxLength(0)
    , m_infoBoxCloseDelayCounter(0)
    , m_CursorTracker(20, 620, 20, 428)
    , m_lotHightlightInitialized(false)
    , m_StickDeflectionThreshold(0.1f)
{
    ERShader* pShader;
    LotManager* pLotManager;
    float timeCost;
    int x;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &LSMTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &LSMTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &LSMTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &LSMTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "LSMTarget";
    UIObjectBaseInit();
    m_CursorTracker.SetEdgeFuzziness(8);
    m_currentLot = UIDB::UIDBGetInt("INV_LotNumber");
    _app.SetStartLot(m_currentLot);
    _globals.SetPreviousLot(m_currentLot);
    _globals.SetTransitionType(Globs::kTTSavedGame);
    m_directionHighlighted = 0;
    m_homeLot = m_lotHighlighted = m_currentLot = m_currentLot - 1;
    m_neighborId = UIDB::UIDBGetInt("CAS_neighborID");
    _globals.SetTransitioningNeighborID(m_neighborId);
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand(LSM_exists);
    InstallSetVariableCommand(LSM_select);
    InstallSetVariableCommand(LSM_cancel);
    InstallSetVariableCommand(LSM_left);
    InstallSetVariableCommand(LSM_right);
    InstallSetVariableCommand(LSM_legend);
    InstallSetVariableCommand(LSM_tween_callback);
    InstallSetVariableCommand(LSM_info_gadget_open_bkg_callback);
    InstallSetVariableCommand(LSM_info_gadget_close_bkg_callback);
    InstallSetVariableCommand(LSM_info_gadget_open_callback);
    InstallSetVariableCommand(LSM_info_gadget_close_callback);
    InstallGetLocalizableCommand(LSM_island_name);
    InstallGetLocalizableCommand(LSM_travel_time);
    Install2DObject("LSM_water", kShader_game_map, 0);
    Install2DObject("LSM_water2", kShader_game_map, 0);
    Install2DObject(LSM_plumbbob, kShader_plumb_bob_01, 0);
    pShader = NULL;
    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(m_neighborId);
    pNeighbor->GetSelector()->GetThumbnail(&pShader);
    Install2DObject(LSM_head_shdr, pShader, 0);
    SAFE_DEL_REF(pShader);
    Install2DObject(LSM_legend_unlit_tiki_shdr, kShader_torch_01, 0);
    Install2DObject(LSM_legend_lit_tiki_shdr, kShader_torch_02, 0);
    Install2DObject(LSM_legend_plumbbob, kShader_plumb_bob_01, 0);
    m_filterId = _globals._pAptViewer->PushAptButtonFilter(m_className);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SELECT);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_CANCEL);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SWITCH_SIM_LEFT);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SWITCH_SIM_RIGHT);
    ResetCursor();
    pLotManager = LotManager::Instance();
    if (_globals.Cheats.m_debugEnableAllLotSelectMap)
    {
        pLotManager->UnlockEverything();
    }
    for (int i = 0; i < LotManager::kNumLots; i++)
    {
        m_lots[i] = new LotRecord();
        LotRecord* pLot = m_lots[i];
        signed short lot1 = (signed short)i + 1;
        pLot->visible = pLotManager->HasLotBeenVisited(lot1);
        if (lot1 == pLotManager->WhereIsHomeTiki())
        {
            pLot->tiki = eTikiState_lit;
        }
        else if (pLotManager->DoesLotHaveTiki(lot1))
        {
            pLot->tiki = eTikiState_unlit;
        }
        signed short energyCost = 0;
        timeCost = 0.0f;
        pLot->blocked = !pLotManager->CanSimGetToLot(m_neighborId, (signed char)((signed char)m_homeLot + 1), lot1,
                                                     energyCost, timeCost, NULL);
        if (_globals.Cheats.m_debugEnableAllLotSelectMap)
        {
            pLot->blocked = false;
        }
        if (i == m_homeLot)
        {
            pLot->plumbbob = true;
            pLot->visible = true;
            pLot->blocked = false;
        }
    }
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_LotSelectMap);
    UpdateAllLotVisibility();
    UpdateAllLotShaders();
    m_currentIsland = GetIslandFromLot(m_currentLot);
    m_desiredIsland = m_currentIsland;
    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("LSM");
    m_reflow.Reflow_Visibility(true);
    m_reflow.Reflow_Id(LSM_plumbbob);
    x = 0;
    int y = 0;
    GetLotCenterPoint(m_currentLot, x, y);
    m_reflow.Reflow_X(x - 16);
    m_reflow.Reflow_Y(y - 16);
    m_reflow.Reflow_Id(LSM_map_container);
    m_offsetX = m_islandCenterPointTable[m_currentIsland][0];
    m_offsetY = m_islandCenterPointTable[m_currentIsland][1];
    m_reflow.Reflow_X(m_offsetX);
    m_reflow.Reflow_Y(m_offsetY);
    m_reflow.SubmitReflowBlock();
    SetupIslandText();
}

LSMTarget::~LSMTarget()
{
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "NGHTarget::~NGHTarget");
    CURTarget::Instance()->SetPosition(320, 224);
    for (int i = 0; i < LotManager::kNumLots; i++)
    {
        delete m_lots[i];
    }
    _globals._pAptViewer->PopAptButtonFilter(m_filterId);
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_LotSelectMap);
    UIObjectBaseClean();
}

void LSMTarget::SetVariable(const char* szCommand, const char*)
{
    unsigned char transitions[LotManager::kNumLots];
    if (!StateMachineFlow::IsFlowRequestPending())
    {
        if (varcmp(LSM_select, szCommand))
        {
            if (m_displayState == eMapState_map)
            {
                if (IsValidLot(m_lotHighlighted) && !m_lots[m_lotHighlighted]->blocked)
                {
                    signed short energyCost = 0;
                    float timeCost = 0.0f;
                    LotManager::Instance()->CanSimGetToLot(m_neighborId, (signed char)((signed char)m_homeLot + 1),
                                                           (signed char)((signed char)m_lotHighlighted + 1), energyCost,
                                                           timeCost, transitions);
                    int lastTransition = 0;
                    for (int i = 0; i < LotManager::kNumLots && transitions[i] != 0; i++)
                    {
                        lastTransition = transitions[i];
                    }
                    Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByID(m_neighborId);
                    if (pNeighbor == NULL)
                    {
                        return;
                    }
                    if (m_lotHighlighted + 1 != _app.GetStartLot())
                    {
                        _app.SetStartLot(m_lotHighlighted + 1);
                        _globals.SetTransitionType(Globs::kTTViaMap);
                        pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataLastTransition, lastTransition);
                    }
                    StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_ENTER_LEVEL);
                    UIAUDIO::Instance()->PlaySound(kSample_ui_select);
                }
                else
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                }
                if (!StateMachineFlow::IsFlowRequestPending())
                {
                    if (!m_tweenActive && m_directionHighlighted == -1)
                    {
                        m_desiredIsland--;
                        if (m_desiredIsland < 0)
                        {
                            m_desiredIsland = 0;
                        }
                        if (!DoesIslandHaveVisibleLot(m_desiredIsland))
                        {
                            m_desiredIsland++;
                            UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                        }
                        m_directionHighlighted = 0;
                    }
                    else if (!m_tweenActive && m_directionHighlighted == 1)
                    {
                        m_desiredIsland++;
                        if (m_desiredIsland >= kNumIslands)
                        {
                            m_desiredIsland = kNumIslands - 1;
                        }
                        if (!DoesIslandHaveVisibleLot(m_desiredIsland))
                        {
                            m_desiredIsland--;
                            UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                        }
                        m_directionHighlighted = 0;
                    }
                }
            }
        }
        else if (varcmp(LSM_cancel, szCommand))
        {
            if (m_displayState == eMapState_map)
            {
                UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
                StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_ENTER_LEVEL);
            }
        }
        else if (varcmp(LSM_left, szCommand))
        {
            if (m_displayState == eMapState_map)
            {
                if (!m_tweenActive)
                {
                    m_desiredIsland--;
                    if (m_desiredIsland < 0)
                    {
                        m_desiredIsland = 0;
                    }
                    else
                    {
                        m_reflow.OpenReflowBlock();
                        m_reflow.Reflow_Id("LSM_island_gadget");
                        m_reflow.Reflow_Action("PressArrow,Left");
                        m_reflow.SubmitReflowBlock();
                    }
                }
            }
        }
        else if (varcmp(LSM_right, szCommand))
        {
            if (m_displayState == eMapState_map)
            {
                if (!m_tweenActive)
                {
                    m_desiredIsland++;
                    if (m_desiredIsland >= kNumIslands)
                    {
                        m_desiredIsland = kNumIslands - 1;
                    }
                    else
                    {
                        m_reflow.OpenReflowBlock();
                        m_reflow.Reflow_Id("LSM_island_gadget");
                        m_reflow.Reflow_Action("PressArrow,Right");
                        m_reflow.SubmitReflowBlock();
                    }
                    if (!DoesIslandHaveVisibleLot(m_desiredIsland))
                    {
                        m_desiredIsland--;
                        UIAUDIO::Instance()->PlaySound(kSample_ui_error);
                    }
                }
            }
        }
        else if (varcmp(LSM_legend, szCommand))
        {
            switch (m_displayState)
            {
                case eMapState_map:
                    m_displayState = eMapState_legend;
                    m_reflow.ResetVisibility("LSM_legend_container", true);
                    m_reflow.ResetVisibility("LSM_relocate", false);
                    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "LSMTarget::LSM_legend");
                    break;
                case eMapState_legend:
                    m_displayState = eMapState_map;
                    m_reflow.ResetVisibility("LSM_legend_container", false);
                    m_reflow.ResetVisibility("LSM_relocate", true);
                    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "LSMTarget::LSM_legend");
                    break;
            }
            UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
        }
        else if (varcmp(LSM_tween_callback, szCommand))
        {
            m_tweenActive = false;
            SetupIslandText();
        }
        else if (varcmp(LSM_info_gadget_open_callback, szCommand))
        {
            m_infoTweenActive = false;
            m_infoBoxOpen = true;
        }
        else if (varcmp(LSM_info_gadget_open_bkg_callback, szCommand))
        {
            m_infoTweenActive2 = false;
        }
        else if (varcmp(LSM_info_gadget_close_callback, szCommand))
        {
            m_infoTweenActive = false;
        }
        else if (varcmp(LSM_info_gadget_close_bkg_callback, szCommand))
        {
            m_infoTweenActive2 = false;
        }
    }
}

char* LSMTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(32);
    retStr[0] = 0;
    if (varcmp(LSM_exists, szVar))
    {
        UIAUDIO::Instance()->PlaySound(kSample_ui_page_turn);
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* LSMTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr;
    unsigned short* outString;
    wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (varcmp(LSM_island_name, szVar))
    {
        if (IsValidLot(m_lotHighlighted))
        {
            const unsigned short* lot_name = GetLotName(m_lotHighlighted);
            ewcscpy(wideStr, lot_name);
        }
    }
    else if (varcmp(LSM_travel_time, szVar))
    {
        if (IsValidLot(m_lotHighlighted))
        {
            BString2 travelString;
            MakeTravelTimeMsg(travelString);
            ewcscpy(wideStr, travelString.c_str());
        }
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void LSMTarget::Update()
{
    LotRecord* pLot;
    int tFrame;
    m_updateCounter++;
    if (m_updateCounter >= 8)
    {
        if (!m_tweenActive)
        {
            if (m_currentIsland != m_desiredIsland && m_desiredIsland < kNumIslands)
            {
                m_reflow.OpenTweenBlock(
                    LSM_map_container,
                    m_scrollTimeTable[m_currentIsland % kNumIslands][m_desiredIsland % kNumIslands] * 2, 1,
                    LSM_tween_callback);
                m_offsetX = m_islandCenterPointTable[m_desiredIsland][0];
                m_offsetY = m_islandCenterPointTable[m_desiredIsland][1];
                m_reflow.Tween_X(m_offsetX);
                m_reflow.Tween_Y(m_offsetY);
                m_reflow.SubmitTweenBlock();
                m_tweenActive = true;
                m_currentIsland = m_desiredIsland;
                UpdateAllLotShaders();
                CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
                CURTarget::Instance()->SetCursorHighlight(false);
            }
            if (m_displayState == eMapState_map)
            {
                m_currentLot = GetLotAtCursor(m_CursorPoint);
                bool needToUpdateAllLotShaders = false;
                if (m_lotHighlighted != m_currentLot || !m_lotHightlightInitialized)
                {
                    m_lotHightlightInitialized = true;
                    if (IsValidLot(m_lotHighlighted))
                    {
                        m_lots[m_lotHighlighted]->highlight = 0;
                        needToUpdateAllLotShaders = true;
                        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
                        CURTarget::Instance()->SetCursorHighlight(false);
                    }
                    if (IsValidLot(m_currentLot))
                    {
                        pLot = m_lots[m_currentLot];
                        pLot->highlight = true;
                        pLot->plumbbob = true;
                        needToUpdateAllLotShaders = true;
                        if (pLot->blocked)
                        {
                            CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Disabled);
                            CURTarget::Instance()->SetCursorHighlight(true);
                        }
                        else
                        {
                            CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
                            CURTarget::Instance()->SetCursorHighlight(true);
                        }
                    }
                    if (needToUpdateAllLotShaders)
                    {
                        UpdateAllLotShaders();
                    }
                    m_lotHighlighted = m_currentLot;
                    SetupIslandText();
                }
            }
        }
        if (!(m_updateCounter & 3))
        {
            tFrame = SRand256() % kNumAnimFrames;
            if (tFrame == m_lastFireFrame)
            {
                tFrame = (tFrame + 1) % kNumAnimFrames;
            }
            int pFrame = (m_updateCounter >> 3) % kNumAnimFrames;
            if (m_displayState == eMapState_map)
            {
                Install2DObject(LSM_plumbbob, m_plumbbobShaderTable[pFrame], 0);
                unsigned char found = 0;
                for (int i = 0; i < LotManager::kNumLots && !found; i++)
                {
                    LotRecord* pLot = m_lots[i];
                    if (pLot->visible && pLot->tiki != eTikiState_none && pLot->tiki == eTikiState_lit)
                    {
                        Install2DObject(m_tikiShaderNameTable[i], m_litTikiShaderTable[tFrame], 0);
                        found = 1;
                    }
                }
            }
            else
            {
                Install2DObject(LSM_legend_plumbbob, m_plumbbobShaderTable[pFrame], 0);
                Install2DObject(LSM_legend_lit_tiki_shdr, m_litTikiShaderTable[tFrame], 0);
            }
        }
        if (!m_infoTweenActive && !m_infoTweenActive2)
        {
            if (m_displayInfoLot != m_lastDisplayInfoLot)
            {
                if (IsValidLot(m_displayInfoLot))
                {
                    BString2 travelString;
                    MakeTravelTimeMsg(travelString);
                    EVec2 travelTextBox =
                        GetTextSize(travelString.c_str(), EVec2(0, 0), EVec2(SCREEN_WIDTH, SCREEN_HEIGHT), 12.0f);
                    const unsigned short* lot_name = GetLotName(m_lotHighlighted);
                    EVec2 textBox =
                        GetTextSize((unsigned short*)lot_name, EVec2(0, 0), EVec2(SCREEN_WIDTH, SCREEN_HEIGHT), 12.0f);
                    char actionStr[1024];
                    tFrame = textBox.x > travelTextBox.x ? (int)textBox.x : (int)travelTextBox.x;
                    if (m_infoBoxOpen && tFrame == m_openBoxLength)
                    {
                        m_reflow.OpenReflowBlock();
                        m_reflow.Reflow_Id(LSM_island_name);
                        m_reflow.Reflow_FontSizeOverride(12);
                        m_reflow.Reflow_Visibility(true);
                        m_reflow.Reflow_Id(LSM_travel_time);
                        m_reflow.Reflow_FontSizeOverride(12);
                        m_reflow.Reflow_Visibility(true);
                        m_reflow.SubmitReflowBlock();
                        m_lastDisplayInfoLot = m_displayInfoLot;
                    }
                    else
                    {
                        if (m_openBoxLength == 0)
                        {
                            m_reflow.OpenReflowBlock();
                            m_reflow.Reflow_Id(LSM_info_gadget_bkg);
                            Sprintf(actionStr, "Resize, %d, %d", tFrame + 108, 62);
                            m_reflow.Reflow_Action(actionStr);
                            m_reflow.Reflow_Id(LSM_info_gadget);
                            Sprintf(actionStr, "Resize, %d, %d", tFrame + 96, 50);
                            m_reflow.Reflow_Action(actionStr);
                            m_reflow.SubmitReflowBlock();
                        }
                        else
                        {
                            m_reflow.OpenTweenBlock(LSM_info_gadget_bkg, 100, 1, LSM_info_gadget_open_bkg_callback);
                            m_reflow.Tween_W(tFrame + 108);
                            m_reflow.SubmitTweenBlock();
                            m_infoTweenActive2 = true;
                            m_reflow.OpenTweenBlock(LSM_info_gadget, 100, 1, LSM_info_gadget_open_callback);
                            m_reflow.Tween_W(tFrame + 96);
                            m_reflow.SubmitTweenBlock();
                            m_infoTweenActive = true;
                        }
                        m_reflow.OpenReflowBlock();
                        m_reflow.Reflow_Id(LSM_island_name);
                        m_reflow.Reflow_Visibility(false);
                        m_reflow.Reflow_Id(LSM_travel_time);
                        m_reflow.Reflow_Visibility(false);
                        m_reflow.SubmitReflowBlock();
                        m_openBoxLength = tFrame;
                    }
                    m_infoBoxCloseDelayCounter = 0;
                }
                else if (m_infoBoxOpen)
                {
                    m_infoBoxCloseDelayCounter++;
                    if (m_infoBoxCloseDelayCounter > 6)
                    {
                        m_reflow.OpenReflowBlock();
                        m_reflow.Reflow_Id(LSM_island_name);
                        m_reflow.Reflow_Visibility(false);
                        m_reflow.Reflow_Id(LSM_travel_time);
                        m_reflow.Reflow_Visibility(false);
                        m_reflow.SubmitReflowBlock();
                        m_lastDisplayInfoLot = m_displayInfoLot;
                        m_reflow.OpenTweenBlock(LSM_info_gadget_bkg, 125, 0, LSM_info_gadget_close_bkg_callback);
                        m_reflow.Tween_W(14);
                        m_reflow.SubmitTweenBlock();
                        m_infoTweenActive2 = true;
                        m_reflow.OpenTweenBlock(LSM_info_gadget, 125, 0, LSM_info_gadget_close_callback);
                        m_reflow.Tween_W(2);
                        m_reflow.SubmitTweenBlock();
                        m_infoTweenActive = true;
                        m_infoBoxOpen = false;
                    }
                }
            }
        }
        if (m_updateCounter < 300 && m_updateCounter % 30 == 4)
        {
            m_reflow.OpenReflowBlock();
            m_reflow.Reflow_Id("LSM_swf");
            int moodMeter = UIDB::UIDBGetInt("MoodMeter");
            char setMoodStr[32];
            Sprintf(setMoodStr, "a%d", moodMeter);
            m_reflow.Reflow_SwfAnimation(setMoodStr);
            m_reflow.SubmitReflowBlock();
        }
#if defined(EA_PLATFORM_REVOLUTION)
        if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
        {
            EVec2 dummy(0.0f);
            m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        }
        int x = m_CursorPoint.x;
        if (x < 320)
        {
            m_directionHighlighted = -1;
        }
        else if (x >= 320)
        {
            m_directionHighlighted = 1;
        }
        else
        {
            m_directionHighlighted = 0;
        }
#endif
    }
}

void LSMTarget::UpdateAllLotVisibility()
{
    m_reflow.OpenReflowBlock();
    for (int i = 0; i < LotManager::kNumLots; i++)
    {
        LotRecord* pLot = m_lots[i];
        m_reflow.Reflow_Id(m_shaderNameTable[i]);
        m_reflow.Reflow_Visibility(pLot->visible);
        m_reflow.Reflow_Id(m_tikiShaderNameTable[i]);
        if (pLot->visible && pLot->tiki != eTikiState_none)
        {
            m_reflow.Reflow_Visibility(true);
            if (pLot->tiki == eTikiState_lit)
            {
                Install2DObject(m_tikiShaderNameTable[i], kShader_torch_02, 0);
            }
            else
            {
                Install2DObject(m_tikiShaderNameTable[i], kShader_torch_01, 0);
            }
        }
        else
        {
            m_reflow.Reflow_Visibility(false);
        }
    }
    m_reflow.SubmitReflowBlock();
}

void LSMTarget::UpdateAllLotShaders()
{
    for (int i = 0; i < LotManager::kNumLots; i++)
    {
        LotRecord* pLot = m_lots[i];
        if ((m_currentIsland == 0 && i > 5) || (m_currentIsland == 1 && (i > 15 || i <= 5)) ||
            (m_currentIsland == 2 && i <= 15))
        {
            if (pLot->shaderState != eLotShaderState_wrong_island)
            {
                pLot->shaderState = eLotShaderState_wrong_island;
                Install2DObject(m_shaderNameTable[i], m_wrongIslandShaderTable[i], 0);
            }
        }
        else if (pLot->visible)
        {
            if (pLot->blocked)
            {
                if (pLot->highlight)
                {
                    if (pLot->shaderState != eLotShaderState_blocked_highlight)
                    {
                        pLot->shaderState = eLotShaderState_blocked_highlight;
                        Install2DObject(m_shaderNameTable[i], m_blockedHighlightShaderTable[i], 0);
                    }
                }
                else if (pLot->shaderState != eLotShaderState_blocked)
                {
                    pLot->shaderState = eLotShaderState_blocked;
                    Install2DObject(m_shaderNameTable[i], m_blockedShaderTable[i], 0);
                }
            }
            else if (pLot->highlight)
            {
                if (pLot->shaderState != eLotShaderState_visible_highlight)
                {
                    pLot->shaderState = eLotShaderState_visible_highlight;
                    Install2DObject(m_shaderNameTable[i], m_visibleHighlightShaderTable[i], 0);
                }
            }
            else if (pLot->shaderState != eLotShaderState_visible)
            {
                pLot->shaderState = eLotShaderState_visible;
                Install2DObject(m_shaderNameTable[i], m_visibleShaderTable[i], 0);
            }
        }
    }
}

void LSMTarget::ResetCursor()
{
    SetCursor(320, 224);
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "LSMTarget::ResetCursor");
    CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
}

void LSMTarget::SetCursor(unsigned int x, unsigned int y)
{
    m_CursorTracker.SetCursor(x, y);
    m_CursorTracker.Reset();
    m_CursorPoint = EVec2((float)x, (float)y);
}

int LSMTarget::GetLotAtCursor(EVec2& pt)
{
    int rc = -1;
    int i = 0;
    do
    {
        LotRecord* pLot = m_lots[i];
        if (pLot->visible && pLot->shaderState != eLotShaderState_wrong_island)
        {
            int x = (int)pt.x - m_offsetX;
            int y = (int)pt.y - m_offsetY;
            if (x >= m_LotRectTable[i].lx + 10 && x <= m_LotRectTable[i].rx - 10 && y >= m_LotRectTable[i].ty + 10 &&
                y <= m_LotRectTable[i].by - 10)
            {
                rc = i;
            }
        }
        i++;
    } while (i < LotManager::kNumLots && rc == -1);
    return rc;
}

bool LSMTarget::IsValidLot(int lot)
{
    if (lot >= 0 && lot < LotManager::kNumLots)
    {
        return true;
    }
    return false;
}

bool LSMTarget::DoesIslandHaveVisibleLot(int island)
{
    int firstLot = 0;
    int lastLot;
    switch (island)
    {
        case 0:
            lastLot = 5;
            break;
        case 1:
            firstLot = 6;
            lastLot = 15;
            break;
        case 2:
            firstLot = 16;
            lastLot = 26;
            break;
        default:
            return false;
    }
    bool rc = false;
    for (int i = firstLot; i <= lastLot && !rc; i++)
    {
        if (m_lots[i]->visible)
        {
            rc = true;
        }
    }
    return rc;
}

int LSMTarget::GetIslandFromLot(int lot)
{
    if (lot <= 5)
    {
        return 0;
    }
    if (lot <= 15)
    {
        return 1;
    }
    return 2;
}

void LSMTarget::GetLotCenterPoint(int lot, int& x, int& y)
{
    x = (m_LotRectTable[lot].lx + m_LotRectTable[lot].rx) / 2;
    y = (m_LotRectTable[lot].ty + m_LotRectTable[lot].by) / 2;
}

void LSMTarget::SetupIslandText()
{
    char pdaStringName[256];
    m_reflow.OpenReflowBlock();
    m_reflow.Reflow_Id("LSM_hud_text_container");
    m_reflow.Reflow_Visibility(true);
    Sprintf(pdaStringName, "SetText,qd:PDAStrings::island_name_%d", m_currentIsland);
    m_reflow.Reflow_Id("LSM_island_gadget");
    m_reflow.Reflow_Action(pdaStringName);
    m_reflow.Reflow_Action("SetAlign,center");
    if (DoesIslandHaveVisibleLot(m_currentIsland - 1))
    {
        m_reflow.Reflow_Action("ShowArrow,Left");
    }
    else
    {
        m_reflow.Reflow_Action("HideArrow,Left");
    }
    if (DoesIslandHaveVisibleLot(m_currentIsland + 1))
    {
        m_reflow.Reflow_Action("ShowArrow,Right");
    }
    else
    {
        m_reflow.Reflow_Action("HideArrow,Right");
    }
    m_reflow.SubmitReflowBlock();
    m_displayInfoLot = m_lotHighlighted;
}

EVec2 LSMTarget::GetTextSize(unsigned short* text, EVec2 vTL, EVec2 vBR, float fontSize)
{
    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Left, text);
    EVec2 ret;
    ret.x = paragraph.GetPrintWidth();
    ret.y = paragraph.GetParagraphHeight();
    return ret;
}

const unsigned short* LSMTarget::GetLotName(int lot)
{
    char* houseName = GetHouseNameText(lot + 1);
    const unsigned short* lot_name = _globals.HouseNameText(houseName);
    return lot_name;
}

void LSMTarget::MakeTravelTimeMsg(BString2& msg)
{
    bool blocked = true;
    short energyCost = 0;
    float timeCost = 0.0f;
    if (IsValidLot(m_lotHighlighted))
    {
        LotManager* pLotManager = LotManager::Instance();
        blocked =
            !pLotManager->CanSimGetToLot(m_neighborId, (signed char)m_homeLot + 1,
                                         (signed char)((signed char)m_lotHighlighted + 1), energyCost, timeCost, NULL);
    }
    if (!blocked)
    {
        short hours = (short)timeCost;
        short minutes = (short)(int)(60.0f * timeCost) % 60;
        char numberStr[256];
        Sprintf(numberStr, "%d", hours);
        msg.assignDebug(numberStr);
        msg.append(_globals.GetPDAString("hours_dot"));
        Sprintf(numberStr, "%d ", minutes);
        BString2 temp;
        temp.assignDebug(numberStr);
        msg.append(temp);
        msg.append(_globals.GetPDAString("hours_away"));
    }
    else
    {
        msg.assign(_globals.GetPDAString("not_enough_energy"));
    }
}
