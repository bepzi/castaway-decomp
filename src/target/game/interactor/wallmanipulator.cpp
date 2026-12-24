#include "target/game/interactor/wallmanipulator.h"
#include "common/base/core/e_debug.h"
#include "target/game/simulator/core/xrouting.h"
#include <EASTL/internal/red_black_tree.h>
#include "target/game/ui/targets/fencedata.h"
#include <float.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

const float InteractorModule::WallManipulator::m_wallToolHeight = 3.0f;
const float InteractorModule::WallManipulator::m_affectedWallToolHeight = 3.0f;
const float InteractorModule::WallManipulator::m_affectedWallToolFenceHeight = 3.0f;
const int InteractorModule::WallManipulator::UNLIMITED_STOCK = -1;

InteractorModule::WallManipulator::WallManipulatorParams::WallManipulatorParams()
{
    m_inFenceMode = false;
    m_inSellMode = false;
    m_segmentsThatCanBeBuilt = 0;
    m_pFireMarshall = NULL;
    type = InteractorModule::WALL_MANIPULATOR;
    m_fenceData.fenceData = NULL;
    m_fenceData.id = kNoStyle;
}

int InteractorModule::WallManipulator::CalculateAvailableItemCount(int priceperitem)
{
    int result;
    if (_globals.Cheats.m_cheatEnableFreeItems)
    {
        result = UNLIMITED_STOCK;
    }
    else
    {
        int funds = GetSimulatorFunds();
        result = priceperitem != 0 ? funds / priceperitem : UNLIMITED_STOCK;
    }

    return result;
}

InteractorModule::WallManipulator::WallManipulator()
    : m_StateFlags(0)
    , m_segmentsThatCanBeBuilt(0)
    , m_affectedWalls(0)
    , m_selectionLength(0)
    , m_style(kNoStyle)
    , m_IsDrawingEnabled(true)
    , m_pWallArray(NULL)
{
    m_fenceData.fenceData = NULL;
    m_fenceData.id = kNoStyle;
    m_interestFade = PyramidFade::kInterestFade_AllObjects;
}

InteractorModule::WallManipulator::~WallManipulator()
{
    if (GetFixedWorld())
    {
        GetFixedWorld()->DestroyWallUndoBuffer(NULL);
    }
}

void InteractorModule::WallManipulator::OnCreate()
{
    InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this);
    m_extents.x = 0.5f;
    m_extents.y = m_wallToolHeight;
}

void InteractorModule::WallManipulator::OnDestroy()
{ InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this); }

void InteractorModule::WallManipulator::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    m_UndoRedoCommand.Erase();

    InteractorInputManager::ButtonSemantic butSems[] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
        { ECTRL_CMD_CANCEL, InteractorInputManager::EICMD_CANCEL },
        { ECTRL_CMD_UNDO, InteractorInputManager::EICMD_UNDO },
        { ECTRL_CMD_CLONE, InteractorInputManager::EICMD_CLONE },
        { ECTRL_CMD_CURSOR_ROTATE_LEFT, InteractorInputManager::EICMD_CURSOR_ROTATE_CW },
        { ECTRL_CMD_CURSOR_ROTATE_RIGHT, InteractorInputManager::EICMD_CURSOR_ROTATE_CCW },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_ACCEPT_4 },
        { ECTRL_CMD_OPEN_XAM_REL, InteractorInputManager::EICMD_ACCEPT_3 },
#if defined(EA_PLATFORM_REVOLUTION)
        { ECTRL_CMD_CONTROLLER_CURSOR_X, InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X },
        { ECTRL_CMD_CONTROLLER_CURSOR_Y, InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y },
        { ECTRL_CMD_CURSOR_ROOM_BUILD, InteractorInputManager::EICMD_ACCEPT_4 }
#else
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, InteractorInputManager::EICMD_CURSOR_NAV_UP },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, InteractorInputManager::EICMD_CURSOR_NAV_DOWN },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, InteractorInputManager::EICMD_CURSOR_NAV_LEFT },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, InteractorInputManager::EICMD_CURSOR_NAV_RIGHT },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_ACCEPT_4 }
#endif
    };

    InteractorInputManager::StickSemantic stickSems[] = {
        { E_STICK_LEFT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CURSOR_TRANSLATE_X },
        { E_STICK_LEFT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y },
        { E_STICK_RIGHT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CAMERA_TRANSLATE_X },
        { E_STICK_RIGHT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y }
    };

    m_StateFlags = 0;
    m_playerId = pParams->iPlayerID;
    m_params = *(const WallManipulatorParams*)pParams;

    if (m_params.m_inFenceMode == true)
    {
        m_StateFlags |= kStateFlagFenceMode;
        m_style = m_params.m_fenceData.fenceData->type;
    }
    else
    {
        m_style = kNormalStyle;
    }

    if (m_params.m_inFenceMode)
    {
        InteractorResourceSet* pResourceSet =
            InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
        if (!pResourceSet)
        {
            return;
        }

        pResourceSet->AddShader(kShader_build_wall_green);
        m_StateFlags |= kStateFlagFenceMode;
        m_fenceData = m_params.m_fenceData;
    }
    else
    {
        m_StateFlags &= ~kStateFlagFenceMode;
    }

    if (m_params.m_inSellMode)
    {
        m_StateFlags |= kStateFlagSellMode | kStateFlagDestructMode;
        m_StateFlags &= ~kStateFlagFenceMode;
    }

    m_segmentsThatCanBeBuilt = m_params.m_segmentsThatCanBeBuilt;
    m_selectionLength = 0;

    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    m_pos = pCamera->GetTarget();
    m_pos[2] = 0.0f;
    ClampPosToWorld(m_pos);
    pCamera->SetMode(ESimsCam::CAM_MODE_RAY_INTERACTOR);

    m_StickInputValueRead[kMoveStick] = EVec2(0.0f);
    m_StickInputValueRead[kCameraStick] = EVec2(0.0f);
    m_pCamera = NULL;

    InteractorManager::GetInputManager()->OpenSession(m_playerId, this, EAArrayCount(butSems), butSems,
                                                      EAArrayCount(stickSems), stickSems, "WallManipulator",
                                                      EController::kDefaultFilterPriority);
    SetCameraFilter(m_playerId);

    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "WallManipulator::OnStart");
    SetBaseCursorState(IsSellMode() ? CURTarget::kCursorState_Demolish : CURTarget::kCursorState_Wall);

    BlueprintInteractor::m_blueprintMode = true;
    CheckAndReapplyBlueprintMode();

    SendBuildItemCountChangeEvent(m_selectionLength);
    _gd.m_pH2DTarget->TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::kTutorial_BuildBuyWalls,
                                              "intro_tool_walls_title", "intro_tool_walls", true, true, NULL);
}

void InteractorModule::WallManipulator::OnStop()
{
    if (BlueprintInteractor::m_blueprintMode)
    {
        SetBlueprintModeInteractorChanging();
    }

    ClearCameraFilter(m_playerId);
    InteractorManager::GetInputManager()->CloseSession(m_playerId);

    if (m_params.m_inFenceMode)
    {
        InteractorResourceSet* pResourceSet =
            InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
        if (pResourceSet)
        {
            pResourceSet->RemoveShader(kShader_build_wall_green);
        }
    }

    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "WallManipulator::OnStop");

    if (GetFixedWorld())
    {
        GetFixedWorld()->DestroyWallUndoBuffer(NULL);
    }
}

void InteractorModule::WallManipulator::CommitTransaction(
    InteractorModule::Interactor::ClientNotificationState stateMessage)
{
    CallbackData cbd;
    cbd.m_pWallData = &m_params.m_fenceData;

    if (m_segmentsThatCanBeBuilt == UNLIMITED_STOCK)
    {
        cbd.m_numChangeInNumSegments = 0;
    }
    else
    {
        cbd.m_numChangeInNumSegments = m_segmentsThatCanBeBuilt - m_params.m_segmentsThatCanBeBuilt;
    }

    cbd.m_returnedFenceSellList.reserve(m_fenceSellList.size());
    for (int i = 0; i < (int)m_fenceSellList.size(); i++)
    {
        FenceSellCount fenceSellCount;
        fenceSellCount.fenceStyle = m_fenceSellList[i].fenceStyle;
        fenceSellCount.sellCount = m_fenceSellList[i].sellCount;
        cbd.m_returnedFenceSellList.push_back(fenceSellCount);
    }
    m_fenceSellList.clear();

    cbd.m_returnedPaperSellList.reserve(m_paperSellList.size());
    for (int i = 0; i < (int)m_paperSellList.size(); i++)
    {
        PatternSellCount paperSellCount;
        paperSellCount.pattern = m_paperSellList[i].pattern;
        paperSellCount.sellCount = m_paperSellList[i].sellCount;
        cbd.m_returnedPaperSellList.push_back(paperSellCount);
    }
    m_paperSellList.clear();

    cbd.m_returnedDoorWindowSellList.reserve(m_doorWindowSellList.size());
    for (int i = 0; i < (int)m_doorWindowSellList.size(); i++)
    {
        InvStock doorWindowSellCount;
        doorWindowSellCount.guid = m_doorWindowSellList[i].guid;
        doorWindowSellCount.count = m_doorWindowSellList[i].count;
        cbd.m_returnedDoorWindowSellList.push_back(doorWindowSellCount);
    }
    m_doorWindowSellList.clear();

    NotifyClient(stateMessage, cbd, m_params);
    m_params.m_segmentsThatCanBeBuilt = m_segmentsThatCanBeBuilt;
    m_selectionLength = 0;

    GlobalDispatch(kCommandComputeRooms, 0);
    GlobalDispatch(kCommandUpdateWallAdjacencies, 0);
    GlobalDispatch(kCommandUpdateRooms, 1);
}

bool InteractorModule::WallManipulator::FinalizePlacement()
{
    m_UndoRedoCommand.Erase();

    EVec3 v0(m_anchorPoint);
    EVec3 v1(m_snapPos);

    bool canAdd = false;
    int totalWallsBuilt = GetWallLineCost(v0, v1, canAdd, false);
    if (!canAdd)
    {
        return false;
    }

    bool unlimited = _globals.Cheats.m_cheatEnableFreeItems || m_segmentsThatCanBeBuilt == UNLIMITED_STOCK;
    if (!unlimited && totalWallsBuilt > m_segmentsThatCanBeBuilt)
    {
        return false;
    }

    GetFixedWorld()->PrepareWallUndoBuffer(NULL);
    int placeholder = 0;
    if (!SubmitLine(v0, v1, placeholder, true, false))
    {
        GetFixedWorld()->UndoWallChanges();
        return false;
    }

    ERoomWallBuildReturnCode previewRetCode =
        _globals._pCurHouse->m_pWallMan->PreviewWallBuild((m_StateFlags & kStateFlagFenceMode) != 0);
    if (previewRetCode == kERoomWallBuild_Success)
    {
        if (!unlimited)
        {
            m_segmentsThatCanBeBuilt -= totalWallsBuilt;
        }

        int wallCost = m_params.m_fenceData.fenceData ? m_params.m_fenceData.fenceData->cost : 0;
        m_UndoRedoCommand.m_CommandID = kUndoRedoBuildWall;
        m_UndoRedoCommand.m_Price = totalWallsBuilt * wallCost;

        GetFixedWorld()->CommitWallChanges();
        return true;
    }

    if (previewRetCode == kERoomWallBuild_TooManyRooms)
    {
        m_StateFlags &= ~kStateFlagRoomPreview;
        m_HelpDialog.m_useWarningIcon = true;
        m_HelpDialog.SpawnHelpDialog("warning", "bb_room_limit", NULL, true, "ok");
    }

    GetFixedWorld()->UndoWallChanges();
    return false;
}

bool InteractorModule::WallManipulator::FinalizeWallDel(const EVec3& v0, const EVec3& v1, int& count)
{
    count = 0;
    GetFixedWorld()->PrepareWallUndoBuffer(NULL);

    int wallsSold = 0;
    if (!SubmitLine(v0, v1, wallsSold, true, true))
    {
        GetFixedWorld()->UndoWallChanges();
        return false;
    }

    bool testFences = (m_StateFlags & kStateFlagFenceMode) != 0;
    PreviewNRooms();
    if (_globals._pCurHouse->m_pWallMan->PreviewWallBuild(testFences))
    {
        GetFixedWorld()->UndoWallChanges();
        GetFixedWorld()->PrepareWallUndoBuffer(NULL);

        CTilePt c0;
        CTilePt c1;
        ConvertVertsToTiles(v0, v1, c0, c1);

        eCTilePtDir tileDir = CTilePt::GetTileDirection(c0, c1);
        TileWallsSegment theSeg = TileWalls::DirToWallSeg(tileDir);
        _globals._pCurHouse->m_pWallMan->DeleteERoomWallContainingSegment(theSeg, c0, c1);

        if (_globals._pCurHouse->m_pWallMan->PreviewWallBuild(testFences))
        {
            GetFixedWorld()->UndoWallChanges();
            return false;
        }
    }

    if (m_segmentsThatCanBeBuilt != UNLIMITED_STOCK && wallsSold != kInvalidWallCount)
    {
        m_segmentsThatCanBeBuilt += wallsSold;
    }

    if (wallsSold == kInvalidWallCount)
    {
        count = 0;
    }
    else
    {
        count = wallsSold;
    }

    GetFixedWorld()->CommitWallChanges();
    return true;
}

bool InteractorModule::WallManipulator::FillRoomEndpointsArray(EVec3* outputArray)
{
    float l = (m_snapPos[0] < m_anchorPoint[0]) ? m_snapPos[0] : m_anchorPoint[0];
    float r = (m_snapPos[0] > m_anchorPoint[0]) ? m_snapPos[0] : m_anchorPoint[0];
    float t = (m_snapPos[1] < m_anchorPoint[1]) ? m_snapPos[1] : m_anchorPoint[1];
    float b = (m_snapPos[1] > m_anchorPoint[1]) ? m_snapPos[1] : m_anchorPoint[1];

    outputArray[0] = EVec3(l, t, 0.0f);
    outputArray[1] = EVec3(r, t, 0.0f);
    outputArray[2] = EVec3(r, b, 0.0f);
    outputArray[3] = EVec3(l, b, 0.0f);

    return true;
}

int InteractorModule::WallManipulator::CountWallsInRoomSelection()
{
    m_selectionLength = 0;
    int numSelectedWalls = 0;

    EVec3 corners[kNumRoomCorners];
    if (!FillRoomEndpointsArray(corners))
    {
        return 0;
    }

    for (int i = 0; i < kNumRoomCorners; i++)
    {
        int currentSideCount = CheckForAffectedWalls(corners[i], corners[(i + 1) % kNumRoomCorners]);
        if (currentSideCount == kInvalidWallCount)
        {
            return kInvalidWallCount;
        }

        numSelectedWalls += currentSideCount;
    }

    return numSelectedWalls;
}

bool InteractorModule::WallManipulator::FinalizeRoom()
{
    m_UndoRedoCommand.Erase();

    EVec3 corners[kNumRoomCorners];
    FillRoomEndpointsArray(corners);

    if (IsSellMode())
    {
        int total = 0;
        int count = 0;
        m_pWallArray = GetFixedWorld()->CreateWallUndoBuffer();

        for (int i = 0; i < kNumRoomCorners; i++)
        {
            FinalizeWallDel(corners[i], corners[(i + 1) % kNumRoomCorners], count);
            total += count;
        }

        GetFixedWorld()->PrepareWallUndoBuffer(m_pWallArray);
        GetFixedWorld()->DestroyWallUndoBuffer(m_pWallArray);
        m_pWallArray = NULL;

        int wallCost = m_params.m_fenceData.fenceData ? m_params.m_fenceData.fenceData->cost : 0;
        m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveWall;
        m_UndoRedoCommand.m_Price = total * wallCost;

        return true;
    }

    bool bCanAddWall[kNumRoomCorners];
    int totalWallsBuilt = 0;
    for (int i = 0; i < kNumRoomCorners; i++)
    {
        int wallCost = GetWallLineCost(corners[i], corners[(i + 1) % kNumRoomCorners], bCanAddWall[i], false);
        if (bCanAddWall[i])
        {
            totalWallsBuilt += wallCost;
        }
    }

    bool unlimited = _globals.Cheats.m_cheatEnableFreeItems || m_segmentsThatCanBeBuilt == UNLIMITED_STOCK;
    if (!unlimited && totalWallsBuilt > m_segmentsThatCanBeBuilt)
    {
        return false;
    }

    GetFixedWorld()->PrepareWallUndoBuffer(NULL);
    int cost = 0;
    for (int i = 0; i < kNumRoomCorners; i++)
    {
        if (bCanAddWall[i])
        {
            SubmitLine(corners[i], corners[(i + 1) % kNumRoomCorners], cost, true, false);
        }
    }

    ERoomWallBuildReturnCode previewRetCode =
        _globals._pCurHouse->m_pWallMan->PreviewWallBuild((m_StateFlags & kStateFlagFenceMode) != 0);
    if (previewRetCode == kERoomWallBuild_Success)
    {
        if (!unlimited)
        {
            m_segmentsThatCanBeBuilt -= totalWallsBuilt;
        }

        int wallCost = m_params.m_fenceData.fenceData ? m_params.m_fenceData.fenceData->cost : 0;
        m_UndoRedoCommand.m_CommandID = kUndoRedoBuildWall;
        m_UndoRedoCommand.m_Price = totalWallsBuilt * wallCost;

        GetFixedWorld()->CommitWallChanges();
        return true;
    }

    if (previewRetCode == kERoomWallBuild_TooManyRooms)
    {
        m_StateFlags &= ~kStateFlagRoomPreview;
        m_HelpDialog.m_useWarningIcon = true;
        m_HelpDialog.SpawnHelpDialog("warning", "bb_room_limit", NULL, true, "ok");
    }

    GetFixedWorld()->UndoWallChanges();
    return false;
}

void InteractorModule::WallManipulator::HandleFinalizeRequest()
{
    m_fenceSellList.clear();

    bool bDidSucceed = false;
    if (m_StateFlags & kStateFlagValidWallSegment)
    {
        if (m_StateFlags & kStateFlagRoomPreview)
        {
            bDidSucceed = FinalizeRoom();
#if defined(EA_PLATFORM_REVOLUTION)
            m_StateFlags &= ~kStateFlagRoomPreview;
#endif
        }
        else if (!IsBuyMode() || IsDestructMode())
        {
            m_UndoRedoCommand.Erase();
            ClearWallFadeOffList();

            int segcount = 0;
            bDidSucceed = FinalizeWallDel(m_anchorPoint, m_snapPos, segcount);

            int wallCost = m_params.m_fenceData.fenceData ? m_params.m_fenceData.fenceData->cost : 0;
            m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveWall;
            m_UndoRedoCommand.m_Price = segcount * wallCost;
        }
        else if (IsBuyMode())
        {
            bDidSucceed = FinalizePlacement();
        }
    }

    if (m_params.m_pFireMarshall)
    {
        m_params.m_pFireMarshall->UpdateFireCode();
    }

    m_StateFlags &= ~kStateFlagFinalizeRequested;

    if (bDidSucceed == true)
    {
        GetObjectModule()->InvalidateAllRoutes();
        m_anchorPoint = m_pos;
        m_StateFlags &= ~(kStateFlagAnchored | kStateFlagBuyMode | kStateFlagRoomPreview);

        if (!(m_StateFlags & kStateFlagDestructMode))
        {
            m_StateFlags &= ~kStateFlagSellMode;
        }

        CommitTransaction(InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS);
    }
    else
    {
        UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
    }
}

void InteractorModule::WallManipulator::HandleSwapRequest()
{
    m_StateFlags = 0;
    UISimulatorSupport::play_sound(kSample_ui_browse);
    CommitTransaction(InteractorModule::Interactor::CNS_SESSION_SWAP_TOOLS);
}

void InteractorModule::WallManipulator::HandleExitRequest()
{
    if ((m_StateFlags & kStateFlagAnchored) || (m_StateFlags & kStateFlagRoomPreview))
    {
        UISimulatorSupport::play_sound(kSample_ui_cancel);
        m_StateFlags &= ~(kStateFlagAnchored | kStateFlagBuyMode | kStateFlagRoomPreview | kStateFlagExitRequested);

        if (!(m_StateFlags & kStateFlagDestructMode))
        {
            m_StateFlags &= ~kStateFlagSellMode;
        }
    }
    else
    {
        m_StateFlags &= ~kStateFlagExitRequested;
        OnCommandPressed(InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL, 0.0f);
    }
}

void InteractorModule::WallManipulator::AdjustCursorPosition()
{ SnapPositionToTile(m_pos, m_snapPos, InteractorModule::IM_SNAP_CORNER); }

void InteractorModule::WallManipulator::ValidateWallSegment()
{
    bool bIsValid = false;
    m_selectionLength = 0;
    m_affectedWalls = 0;
    m_vOff = EVec3(0.0f);

    if (m_StateFlags & kStateFlagRoomPreview)
    {
        m_affectedWalls = CountWallsInRoomSelection();
        if (m_selectionLength != 0)
        {
            if (IsSellMode())
            {
                bIsValid = m_affectedWalls > 0;
            }
            else if (m_selectionLength > m_affectedWalls)
            {
                if (m_selectionLength <= m_segmentsThatCanBeBuilt)
                {
                    bIsValid = true;
                }
                else if (m_segmentsThatCanBeBuilt == UNLIMITED_STOCK)
                {
                    bIsValid = true;
                }
            }
        }
    }
    else
    {
        EVec3 vDragDir = m_snapPos - m_anchorPoint;
        vDragDir[2] = 0.0f;
        vDragDir = vDragDir.Normalize();

        float testDifference = EABS(vDragDir.x) - EABS(vDragDir.y);
        testDifference = EABS(testDifference);

        if (vDragDir.x == 0.0f || vDragDir.y == 0.0f || testDifference < kDiagonalTolerance)
        {
            bIsValid = true;
        }

        if (bIsValid == true)
        {
            EVec3 vStart(m_anchorPoint);
            EVec3 vEnd(m_snapPos);

            GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), vStart, vEnd, &m_vOff);
            vStart += m_vOff;
            vEnd += m_vOff;

            m_selectionLength = 0;
            m_affectedWalls = CheckForAffectedWalls(vStart, vEnd);

            if (m_affectedWalls != kInvalidWallCount)
            {
                if (m_affectedWalls == 0)
                {
                    if (m_StateFlags & kStateFlagDestructMode)
                    {
                        bIsValid = false;
                    }
                    else
                    {
                        m_StateFlags |= kStateFlagBuyMode;
                        m_StateFlags &= ~kStateFlagSellMode;
                    }
                }
                else if (!(m_StateFlags & kStateFlagDestructMode))
                {
                    m_StateFlags |= kStateFlagSellMode;
                    m_StateFlags &= ~kStateFlagBuyMode;
                }
            }
            else
            {
                bIsValid = false;
            }
        }
    }

    if (bIsValid == true)
    {
        m_StateFlags |= kStateFlagValidWallSegment;
    }
    else
    {
        m_StateFlags &= ~kStateFlagValidWallSegment;
    }
}

void InteractorModule::WallManipulator::UpdateStickState()
{
    if (m_StickInputValueRead[kMoveStick].x != 0.0f || m_StickInputValueRead[kMoveStick].y != 0.0f)
    {
        if (m_StateFlags & kStateFlagStickMoving)
        {
            m_StateFlags &= ~kStateFlagStickMoveStarted;
        }
        else
        {
            m_StateFlags |= kStateFlagStickMoving | kStateFlagStickMoveStarted;
        }
    }
    else
    {
        m_StateFlags &= ~(kStateFlagStickMoving | kStateFlagStickMoveStarted);
    }
}

void InteractorModule::WallManipulator::ClearWallFadeOffList()
{
    for (int i = 0; i < (int)m_WallFadeOffList.size(); i++)
    {
        m_WallFadeOffList[i]->SetForceFadeOff(false);
    }

    m_WallFadeOffList.clear();
}

void InteractorModule::WallManipulator::Update(float delta)
{
    float rad;
    if (!m_pCamera)
    {
        return;
    }

    ClearWallFadeOffList();
    m_fenceSellList.clear();

    if (GetIsBlueprintModeEnabled())
    {
        SetCameraRotationPoint(m_pos);
        Interactor::Update(delta);
        m_IsDrawingEnabled = true;
    }
    else if ((m_StateFlags & kStateFlagAnchored) || (m_StateFlags & kStateFlagRoomPreview))
    {
        m_IsDrawingEnabled = true;
        ParseControls();

        if (!m_bStickCentered[kCameraStick])
        {
            m_pCamera->SetTarget(GetPos());
            EVec2 screenpt = CalculateArrowPos(GetPos());
            SetNewArrowPosition(screenpt);
        }
        else
        {
            RayManipulator::Update(delta);
        }
    }
    else
    {
        RayManipulator::Update(delta);
        m_IsDrawingEnabled = CurrentHitPointisValid();
    }

    bool enableCursor = IsValidWallSegment();
    if (!IsAnchored() && !IsRoomPreview())
    {
        enableCursor = true;
    }

    if (m_StateFlags & kStateFlagSetAnchor)
    {
        enableCursor = true;
    }

    CURTarget::Instance()->SetCursorHighlight(enableCursor);
    UpdateStickState();

    if (fabsf(m_StickInputValueRead[kMoveStick].x) == kStickOneTile)
    {
        m_StickInputValueRead[kMoveStick].x = m_StickInputValueRead[kMoveStick].x / kStickOneTile;
    }

    if (fabsf(m_StickInputValueRead[kMoveStick].y) == kStickOneTile)
    {
        m_StickInputValueRead[kMoveStick].y = m_StickInputValueRead[kMoveStick].y / kStickOneTile;
    }

    if (m_StateFlags & kStateFlagSetAnchor)
    {
        SnapPositionToTile(m_pos, m_snapPos, InteractorModule::IM_SNAP_CORNER);
        SetAnchorPoint(m_snapPos);
        SetAnchorPointDrawPos(m_snapPos);

        if (GetIsBlueprintModeEnabled())
        {
            if (m_StickInputValueRead[kMoveStick][0] == 0.0f && m_StickInputValueRead[kMoveStick][1] == 0.0f)
            {
                EVec2 tempStickInputValueRead(0.0f, 1.0f);
                MoveCursorOneTileAlongCameraTargetVector(m_pos, tempStickInputValueRead, m_pCamera,
                                                         InteractorModule::IM_SNAP_CORNER);
            }
            else
            {
                MoveCursorOneTileAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                                         InteractorModule::IM_SNAP_CORNER);
            }
        }

        m_StateFlags &= ~kStateFlagSetAnchor;
    }
    else if (GetIsBlueprintModeEnabled())
    {
        if (m_StateFlags & kStateFlagStickMoveStarted)
        {
            MoveCursorOneTileAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                                     InteractorModule::IM_SNAP_CORNER);
        }
        else
        {
            MoveCursorAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                              m_pCamera->GetCursorSpeed());
        }
    }

    ClampPosToWorld(m_pos);
    if (!(m_StateFlags & kStateFlagAnchored) && !(m_StateFlags & kStateFlagRoomPreview))
    {
        m_selectionLength = 0;
        SnapPositionToTile(m_pos, m_snapPos, InteractorModule::IM_SNAP_CORNER);
        SetAnchorPoint(m_snapPos);
        SetAnchorPointDrawPos(m_snapPos);
    }
    else
    {
        EVec3 bestpos(m_pos);
        if (!(m_StateFlags & kStateFlagRoomPreview))
        {
            float rawmag = (m_anchorPoint - m_pos).Mag();
            EVec3 testpos(0.0f);
            if (rawmag > 1.0f)
            {
                float smallestdiff = FLT_MAX;
                for (int deg = 0; deg < 360; deg += kWallAngleStep)
                {
                    rad = ANGLE_DTOR(deg);
                    testpos.x = m_anchorPoint.x + cosf(rad) * rawmag;
                    testpos.y = m_anchorPoint.y + sinf(rad) * rawmag;

                    float testdist = (m_pos - testpos).Mag();
                    if (testdist < smallestdiff)
                    {
                        bestpos = testpos;
                        smallestdiff = testdist;
                    }
                }
            }
        }

        AdjustCursorPosition();
        SnapPositionToTile(bestpos, m_snapPos, InteractorModule::IM_SNAP_CORNER);
        ValidateWallSegment();
    }

    if (m_blueprintMode != m_lastBlueprintMode)
    {
        if (m_blueprintMode)
        {
            EnterBlueprintMode(false);
        }
        else
        {
            ExitBlueprintMode();
        }

        m_lastBlueprintMode = m_blueprintMode;
    }

    if (m_StateFlags & kStateFlagFinalizeRequested)
    {
        HandleFinalizeRequest();
    }

    if (m_StateFlags & kStateFlagSwapRequested)
    {
        HandleSwapRequest();
    }

    SendBuildItemCountChangeEvent(m_selectionLength);

    if (m_StateFlags & kStateFlagExitRequested)
    {
        HandleExitRequest();
    }
}

void InteractorModule::WallManipulator::OnCommandPressed(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            if (!(m_StateFlags & kStateFlagAnchored) && !(m_StateFlags & kStateFlagRoomPreview))
            {
                bool allowanchor;
                if (m_StateFlags & kStateFlagDestructMode)
                {
                    allowanchor = true;
                }
                else
                {
                    allowanchor = m_params.m_pFireMarshall && m_params.m_pFireMarshall->AllowPlacement();
                }

                if (allowanchor)
                {
                    m_StateFlags |= kStateFlagAnchored | kStateFlagSetAnchor;
                    UISimulatorSupport::play_sound(kSample_ui_select);
                }
                else
                {
                    UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
                }
            }
            else
            {
                m_StateFlags |= kStateFlagFinalizeRequested;
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_2:
            if (m_StateFlags & kStateFlagDestructMode)
            {
                m_StateFlags = (m_StateFlags & ~kStateFlagAnchored) | kStateFlagSwapRequested;
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            m_blueprintMode = !m_blueprintMode;
            UISimulatorSupport::play_sound(kSample_ui_mode_change);
            break;

        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (AllowCursorNavigate())
            {
                m_StickInputValueRead[kMoveStick].y = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (AllowCursorNavigate())
            {
                m_StickInputValueRead[kMoveStick].y = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (AllowCursorNavigate())
            {
                m_StickInputValueRead[kMoveStick].x = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (AllowCursorNavigate())
            {
                m_StickInputValueRead[kMoveStick].x = kStickOneTile;
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_4:
            if (!(m_StateFlags & kStateFlagAnchored))
            {
                m_StateFlags |= kStateFlagRoomPreview;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CANCEL:
            m_StateFlags |= kStateFlagExitRequested;
            break;

        case InteractorModule::InteractorInputManager::EICMD_SHOW_CATALOG:
            if ((m_StateFlags & kStateFlagAnchored) || (m_StateFlags & kStateFlagRoomPreview) ||
                (m_StateFlags & kStateFlagSellMode))
            {
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
            else
            {
                CallbackData cbd;
                NotifyClient(InteractorModule::Interactor::CNS_SHOW_CATALOG, cbd, m_params);
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL:
            if ((m_StateFlags & kStateFlagAnchored) || (m_StateFlags & kStateFlagRoomPreview))
            {
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
            else
            {
                CallbackData cbd;
                NotifyClient(InteractorModule::Interactor::CNS_EXIT_TOOL, cbd, m_params);
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_UNDO:
            OnUndoButton();
            break;

        case InteractorModule::InteractorInputManager::EICMD_CLONE:
        {
            if ((m_StateFlags & kStateFlagAnchored) || (m_StateFlags & kStateFlagRoomPreview))
            {
                break;
            }

            EVec3 unused;
            ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
            m_pCamera = pCamera;
            EInstance* pClosestWall = FindClosestWall(unused, true);
            m_pCamera = NULL;

            if (!pClosestWall)
            {
                break;
            }

            const EBound3& bounds = pClosestWall->GetBounds();
            EVec3 pos0(bounds.vMin);
            SnapPositionToTile(pos0, pos0, InteractorModule::IM_SNAP_CORNER);
            EVec3 pos1(bounds.vMax);
            SnapPositionToTile(pos1, pos1, InteractorModule::IM_SNAP_CORNER);

            int visibleside = GetVisibleSideOfWall(pCamera, pos0, pos1, NULL);

            CTilePt ctilept0;
            CTilePt ctilept1;
            ConvertVertsToTiles(pos0, pos1, ctilept0, ctilept1);
            ForcePointDir(ctilept0, ctilept1);

            eCTilePtDir tileptdir = CTilePt::GetTileDirection(ctilept0, ctilept1);
            if (tileptdir == kNone)
            {
                return;
            }

            TileWallsSegment segtype = TileWalls::DirToWallSeg(tileptdir);
            CTilePt inTile(ctilept0);
            CTilePt endPoint(ctilept1);
            DiagonalSideSelector dss = kNotSpecified;
            EorGetAdjacentTile(segtype, visibleside == 0, dss, inTile, endPoint);

            TileWalls tilewalls = GetFixedWorld()->GetWall(inTile);
            WallStyle wallstyle = tilewalls.GetStyle(segtype);
            bool bIsFence = tilewalls.HasFenceNotWall(segtype);

            InteractorResourceSet* pResourceSet =
                InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
            if (!pResourceSet)
            {
                return;
            }

            if (m_params.m_inFenceMode)
            {
                pResourceSet->RemoveShader(kShader_build_wall_green);
            }

            m_params.m_inFenceMode = bIsFence;
            m_params.m_inSellMode = false;

            if (m_params.m_inFenceMode)
            {
                m_params.m_fenceData.id = wallstyle;
            }
            else
            {
                m_params.m_fenceData.id = kNormalStyle;
            }

            m_params.m_fenceData.fenceData = UISimulatorSupport::GetFenceDataFromWallStyle(m_params.m_fenceData.id);
            if (!m_params.m_fenceData.fenceData)
            {
                return;
            }

            m_params.m_segmentsThatCanBeBuilt = CalculateAvailableItemCount(m_params.m_fenceData.fenceData->cost);
            m_style = (WallStyle)m_params.m_fenceData.fenceData->type;

            if (m_params.m_inFenceMode)
            {
                pResourceSet->AddShader(kShader_build_wall_green);
                m_StateFlags |= kStateFlagFenceMode;
            }
            else
            {
                m_StateFlags &= ~kStateFlagFenceMode;
            }

            m_fenceData = m_params.m_fenceData;
            m_StateFlags &= ~kStateFlagDestructMode;

            CallbackData cbd;
            cbd.m_pWallData = &m_params.m_fenceData;
            NotifyClient(InteractorModule::Interactor::CNS_EVENT_EYEDROPPER_ACTIVATED, cbd, m_params);
            break;
        }

        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CW:
            if (IsCmdDown(ECTRL_CMD_CURSOR_ROTATE_RIGHT))
            {
#if !defined(EA_PLATFORM_REVOLUTION)
                OnUndoButton();
#endif
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CCW:
            if (IsCmdDown(ECTRL_CMD_CURSOR_ROTATE_LEFT))
            {
#if !defined(EA_PLATFORM_REVOLUTION)
                OnUndoButton();
#endif
            }
            break;
        default:
            break;
    }
}

void InteractorModule::WallManipulator::OnCommandRepeated(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (m_blueprintMode)
            {
                m_StickInputValueRead[kMoveStick].y = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (m_blueprintMode)
            {
                m_StickInputValueRead[kMoveStick].y = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (m_blueprintMode)
            {
                m_StickInputValueRead[kMoveStick].x = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (m_blueprintMode)
            {
                m_StickInputValueRead[kMoveStick].x = kStickOneTile;
            }
            break;
        default:
            break;
    }
}

void InteractorModule::WallManipulator::OnCommandReleased(
    InteractorModule::InteractorInputManager::InteractorCommand cmd)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
            m_StickInputValueRead[kMoveStick].x = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
            m_StickInputValueRead[kMoveStick].y = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
            m_StickInputValueRead[kCameraStick].x = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
            m_StickInputValueRead[kCameraStick].y = 0.0f;
            break;
#if defined(EA_PLATFORM_REVOLUTION)
        case InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X:
            m_ControllerCursorPosition.x = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y:
            m_ControllerCursorPosition.y = 0.0f;
            break;
#endif
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_4:
#if !defined(EA_PLATFORM_REVOLUTION)
            m_StateFlags &= ~kStateFlagRoomPreview;
#endif
            break;
        default:
            break;
    }
}

void InteractorModule::WallManipulator::OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                        float value)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
            m_StickInputValueRead[kMoveStick].x = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
            m_StickInputValueRead[kMoveStick].y = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
            m_StickInputValueRead[kCameraStick].x = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
            m_StickInputValueRead[kCameraStick].y = value;
            break;
#if defined(EA_PLATFORM_REVOLUTION)
        case InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X:
            m_ControllerCursorPosition.x = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y:
            m_ControllerCursorPosition.y = value;
            break;
#endif
        default:
            break;
    }
}

int InteractorModule::WallManipulator::GetTexGenMode()
{
    if (m_StateFlags & kStateFlagValidWallSegment)
    {
        if (IsBuyMode())
        {
            if (m_StateFlags & kStateFlagFenceMode)
            {
                return m_textGetModeValidFence;
            }

            return m_textGetModeValid;
        }

        return m_textGetModeSellValid;
    }

    return m_textGetModeInvalid;
}

void InteractorModule::WallManipulator::PreDraw(InteractorModule::InteractorVisualizer& visualizer)
{ visualizer.PreDraw(*this); }

void InteractorModule::WallManipulator::Draw(InteractorModule::InteractorVisualizer& visualizer)
{ visualizer.Draw(*this); }

int InteractorModule::WallManipulator::GetWallLineCost(const EVec3& v0,
                                                       const EVec3& v1,
                                                       bool& bFoundAnAffectedWall,
                                                       bool bIsSellMode)
{
    bFoundAnAffectedWall = false;
    CTilePt c0;
    CTilePt c1;
    EVec3 vStart(v0);
    EVec3 vEnd(v1);
    ConvertVertsToTiles(vStart, vEnd, c0, c1);

    eCTilePtDir tileDir = CTilePt::GetTileDirection(c0, c1);
    if (tileDir == kNone)
    {
        return 0;
    }

    cFixedWorld* gWorld = GetFixedWorld();
    TileWallsSegment theSeg = TileWalls::DirToWallSeg(tileDir);
    bool done = false;
    CTilePt inTile(c0);
    int totalWallsBuilt = 0;

    while (!done)
    {
        if (bIsSellMode)
        {
            if (CanChangeTileDelete(inTile, theSeg))
            {
                bFoundAnAffectedWall = true;
                if (m_StateFlags & kStateFlagFenceMode)
                {
                    totalWallsBuilt--;
                }
                else
                {
                    totalWallsBuilt--;
                }
            }
        }
        else if (CanChangeTileAdd(inTile, theSeg))
        {
            bFoundAnAffectedWall = true;
            totalWallsBuilt++;
        }

        inTile = inTile + CTilePt::sDirections[tileDir];
        inTile.mLevel = 1;
        done = gWorld->OutOfBuildingBounds(inTile, false) || inTile == c1;
    }

    return totalWallsBuilt;
}

bool InteractorModule::WallManipulator::SubmitLine(const EVec3& v0,
                                                   const EVec3& v1,
                                                   int& changeInNumberOfWalls,
                                                   bool,
                                                   bool bDeleteWall)
{
    CTilePt c0;
    CTilePt c1;
    EVec3 vStart = v0 + m_vOff;
    EVec3 vEnd = v1 + m_vOff;
    ConvertVertsToTiles(vStart, vEnd, c0, c1);

    eCTilePtDir tileDir = CTilePt::GetTileDirection(c0, c1);
    changeInNumberOfWalls = kInvalidWallCount;

    int side = 0;
    if (bDeleteWall == true)
    {
        side = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), vStart, vEnd, NULL);
        changeInNumberOfWalls = HandleDeleteLine(c0, c1, tileDir, -side);
    }
    else
    {
        changeInNumberOfWalls = HandleAddLine(c0, c1, tileDir, side);
    }

    return changeInNumberOfWalls != kInvalidWallCount;
}

bool InteractorModule::WallManipulator::DoesNotConflictWithExistingArchitecture(const CTilePt& inTile,
                                                                                TileWallsSegment theSeg)
{
    int mPlacementError = kPlacementErrorNone;
    cFixedWorld* gWorld = GetFixedWorld();
    TileWalls theWalls = gWorld->GetWall(inTile);

    if (!gWorld->MayEditTile(inTile))
    {
        return false;
    }

    bool canAdd = theWalls.CanAdd(theSeg);
    if (canAdd)
    {
        ObjectIterator i(inTile, ObjectIterator::kAll);
        switch (theSeg)
        {
            case kHorizDiag:
            case kVertDiag:
                for (; !i.finished(); ++i)
                {
                    cXObject* obj = *i;
                    short type = obj->GetType();
                    E_ASSERT(type >= kObjTypeUnknown && type <= kObjTypeUnused34);

                    if (type != kObjTypeMouseType)
                    {
                        canAdd = false;
                        mPlacementError = kPlacementErrorObjectInTheWay;
                        break;
                    }
                }
            case kTopLeft:
            case kTopRight:
                for (; !i.finished(); ++i)
                {
                    cXObject* thisobj = *i;
                    if (thisobj->GetType() == kObjTypePerson)
                    {
                        continue;
                    }

                    short wflags = thisobj->GetData(cXObject::kObjDataWallPlacementFlags);
                    short objDir = thisobj->GetData(cXObject::kObjDataDirection);

                    TileWallsSegment rotseg = TileWalls::RotateSegment(
                        theSeg, ((short)(kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1);
                    if ((rotseg == kTopLeft && (wflags & kWallPlacementFlagProhibitTopLeft)) ||
                        (rotseg == kBottomLeft && (wflags & kWallPlacementFlagProhibitBottomLeft)) ||
                        (rotseg == kTopRight && (wflags & kWallPlacementFlagProhibitTopRight)) ||
                        (rotseg == kBottomRight && (wflags & kWallPlacementFlagProhibitBottomRight)))
                    {
                        canAdd = false;
                        if (mPlacementError == kPlacementErrorNone)
                        {
                            mPlacementError = kPlacementErrorObjectProhibitsWall;
                        }
                        break;
                    }
                }

                if (canAdd)
                {
                    CTilePt neighbor(inTile);
                    if (theSeg == kTopLeft)
                    {
                        neighbor += CTilePt(kNW, 0);
                    }
                    else
                    {
                        neighbor += CTilePt(kNE, 0);
                    }

                    if (!gWorld->MayEditTile(neighbor))
                    {
                        return false;
                    }

                    CTilePt worldNeighbor(neighbor);
                    TileWallsSegment theNeighborSeg = TileWalls::RotateSegment(theSeg, 2);

                    i = ObjectIterator(worldNeighbor, ObjectIterator::kAll);
                    for (; !i.finished(); ++i)
                    {
                        cXObject* thisobj = *i;
                        if (thisobj->GetType() == kObjTypePerson)
                        {
                            continue;
                        }

                        short wflags = thisobj->GetData(cXObject::kObjDataWallPlacementFlags);
                        short objDir = thisobj->GetData(cXObject::kObjDataDirection);
                        TileWallsSegment rotseg = TileWalls::RotateSegment(
                            theNeighborSeg, ((short)(kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1);
                        if ((rotseg == kTopLeft && (wflags & kWallPlacementFlagProhibitTopLeft)) ||
                            (rotseg == kBottomLeft && (wflags & kWallPlacementFlagProhibitBottomLeft)) ||
                            (rotseg == kTopRight && (wflags & kWallPlacementFlagProhibitTopRight)) ||
                            (rotseg == kBottomRight && (wflags & kWallPlacementFlagProhibitBottomRight)))
                        {
                            canAdd = false;
                            if (mPlacementError == kPlacementErrorNone)
                            {
                                mPlacementError = kPlacementErrorObjectProhibitsWall;
                            }
                            break;
                        }
                    }
                }
                break;
            default:
                break;
        }
    }

    return canAdd;
}

bool InteractorModule::WallManipulator::CanChangeTileAdd(const CTilePt& inTile, TileWallsSegment inSeg)
{
    cFixedWorld* gWorld = GetFixedWorld();
    TileWalls theWalls = gWorld->GetWall(inTile);
    if (theWalls.HasWall(inSeg))
    {
        return false;
    }

    if (LegalWallTile(inTile, inSeg))
    {
        return DoesNotConflictWithExistingArchitecture(inTile, inSeg);
    }

    return false;
}

bool InteractorModule::WallManipulator::CanChangeTileDelete(const CTilePt& inTile, TileWallsSegment inSeg)
{
    cFixedWorld* gWorld = GetFixedWorld();
    TileWalls theWalls = gWorld->GetWall(inTile);

    bool hasWallNotFence = theWalls.HasWallNotFence(inSeg);
    bool hasWall = theWalls.HasWall(inSeg);
    bool hasFence = hasWall && IsFenceStyle(theWalls.GetStyle(inSeg));

    if (!hasWall)
    {
        return false;
    }

    if ((m_StateFlags & kStateFlagFenceMode) && !hasFence)
    {
        return false;
    }

    if (!(m_StateFlags & kStateFlagFenceMode) && !(m_StateFlags & kStateFlagDestructMode) && !hasWallNotFence)
    {
        return false;
    }

    bool canDelete = true;
    if (!gWorld->MayEditTile(inTile))
    {
        return false;
    }

    switch (inSeg)
    {
        case kTopLeft:
        case kTopRight:
        {
            for (ObjectIterator i(inTile, ObjectIterator::kAll); !i.finished(); ++i)
            {
                cXObject* thisobj = *i;
                if (thisobj->GetType() == kObjTypePortal)
                {
                    WallStyle style = theWalls.GetStyle(inSeg);
                    if (IsDoorlikeStyle(style) || IsWindowStyle(style))
                    {
                        short wflags = thisobj->GetData(cXObject::kObjDataWallPlacementFlags);
                        short objDir = thisobj->GetData(cXObject::kObjDataDirection);
                        TileWallsSegment rotseg = TileWalls::RotateSegment(
                            inSeg, ((short)(kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1);
                        if ((rotseg == kTopLeft && (wflags & kWallPlacementFlagRequireTopLeft)) ||
                            (rotseg == kBottomLeft && (wflags & kWallPlacementFlagRequireBottomLeft)) ||
                            (rotseg == kTopRight && (wflags & kWallPlacementFlagRequireTopRight)) ||
                            (rotseg == kBottomRight && (wflags & kWallPlacementFlagRequireBottomRight)))
                        {
                            canDelete = false;
                        }
                    }
                    break;
                }
                else if (thisobj->GetType() != kObjTypePortal && thisobj->GetType() != kObjTypePerson)
                {
                    short wflags = thisobj->GetData(cXObject::kObjDataWallPlacementFlags);
                    short objDir = thisobj->GetData(cXObject::kObjDataDirection);
                    TileWallsSegment rotseg = TileWalls::RotateSegment(
                        inSeg, ((short)(kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1);
                    if ((rotseg == kTopLeft && (wflags & kWallPlacementFlagRequireTopLeft)) ||
                        (rotseg == kBottomLeft && (wflags & kWallPlacementFlagRequireBottomLeft)) ||
                        (rotseg == kTopRight && (wflags & kWallPlacementFlagRequireTopRight)) ||
                        (rotseg == kBottomRight && (wflags & kWallPlacementFlagRequireBottomRight)))
                    {
                        canDelete = false;
                        break;
                    }
                }
            }

            if (canDelete)
            {
                CTilePt neighbor(inTile);
                if (inSeg == kTopLeft)
                {
                    neighbor += CTilePt::sDirections[kNW];
                }
                else
                {
                    neighbor += CTilePt::sDirections[kNE];
                }

                CTilePt& worldNeighbor = neighbor;
                if (!gWorld->MayEditTile(worldNeighbor))
                {
                    return false;
                }

                TileWallsSegment theNeighborSeg = TileWalls::RotateSegment(inSeg, 2);
                for (ObjectIterator j(worldNeighbor, ObjectIterator::kAll); !j.finished(); ++j)
                {
                    cXObject* thisobj = *j;
                    if (thisobj->GetType() == kObjTypePortal || thisobj->GetType() == kObjTypePerson)
                    {
                        continue;
                    }

                    short wflags = thisobj->GetData(cXObject::kObjDataWallPlacementFlags);
                    short objDir = thisobj->GetData(cXObject::kObjDataDirection);
                    TileWallsSegment rotseg = TileWalls::RotateSegment(
                        theNeighborSeg, ((short)(kTileDirectionCount - objDir) & (kTileDirectionCount - 1)) >> 1);
                    if ((rotseg == kTopLeft && (wflags & kWallPlacementFlagRequireTopLeft)) ||
                        (rotseg == kBottomLeft && (wflags & kWallPlacementFlagRequireBottomLeft)) ||
                        (rotseg == kTopRight && (wflags & kWallPlacementFlagRequireTopRight)) ||
                        (rotseg == kBottomRight && (wflags & kWallPlacementFlagRequireBottomRight)))
                    {
                        canDelete = false;
                        break;
                    }
                }
            }
            break;
        }
        case kHorizDiag:
        case kVertDiag:
            break;
        default:
            break;
    }

    return canDelete;
}

int InteractorModule::WallManipulator::HandleDeleteLine(const CTilePt& startTile,
                                                        const CTilePt& endTile,
                                                        const eCTilePtDir& tileDir,
                                                        int)
{
    if (tileDir == kNone)
    {
        return 0;
    }

    cFixedWorld* gWorld = GetFixedWorld();
    CTilePt curTile(startTile);
    TileWallsSegment wallSeg = TileWalls::DirToWallSeg(tileDir);

    TileWalls wallsOnCurTile;
    int wallsDeleted = kInvalidWallCount;

    while (!(curTile == endTile) && !gWorld->OutOfBuildingBounds(curTile, false))
    {
        wallsOnCurTile = gWorld->GetWall(curTile);
        bool pieceFound;
        if (m_StateFlags & kStateFlagDestructMode)
        {
            pieceFound = wallsOnCurTile.HasWall(wallSeg);
        }
        else if (m_StateFlags & kStateFlagFenceMode)
        {
            pieceFound = wallsOnCurTile.HasFenceNotWall(wallSeg);
        }
        else
        {
            pieceFound = wallsOnCurTile.HasWallNotFence(wallSeg);
        }

        if (pieceFound && CanChangeTileDelete(curTile, wallSeg))
        {
            if (m_StateFlags & kStateFlagFenceMode)
            {
                WallStyle testStyle = wallsOnCurTile.GetStyle(wallSeg);
                if (testStyle != m_style)
                {
                    IncrementSellCountForStyle(testStyle);
                    if (wallsDeleted == kInvalidWallCount)
                    {
                        wallsDeleted = 0;
                    }
                }
                else if (wallsDeleted == kInvalidWallCount)
                {
                    wallsDeleted = 1;
                }
                else
                {
                    wallsDeleted++;
                }
            }
            else if (!(m_StateFlags & kStateFlagDestructMode))
            {
                CTilePt adjTile;
                TileWalls wallsOnAdjTile;
                WallPattern testPattern = wallsOnCurTile.GetPattern(wallSeg, kNotSpecified);
                if (testPattern)
                {
                    IncrementSellCountForPattern(testPattern, m_paperSellList);
                }

                adjTile = curTile;
                TileWalls::GetAdjacentTile(wallSeg, &adjTile);
                wallsOnAdjTile = gWorld->GetWall(adjTile);
                TileWallsSegment adjSeg = TileWalls::GetOppositeSegment(wallSeg);
                testPattern = wallsOnAdjTile.GetPattern(adjSeg, kNotSpecified);
                if (testPattern)
                {
                    IncrementSellCountForPattern(testPattern, m_paperSellList);
                }

                if (wallsDeleted == kInvalidWallCount)
                {
                    wallsDeleted = 1;
                }
                else
                {
                    wallsDeleted++;
                }
            }
            else if (wallsOnCurTile.HasFenceNotWall(wallSeg))
            {
                WallStyle testStyle = wallsOnCurTile.GetStyle(wallSeg);
                IncrementSellCountForStyle(testStyle);

                if (wallsDeleted == kInvalidWallCount)
                {
                    wallsDeleted = 0;
                }
            }
            else if (wallsOnCurTile.HasWallNotFence(wallSeg))
            {
                IncrementSellCountForStyle(kNormalStyle);

                CTilePt adjTile;
                TileWalls wallsOnAdjTile;
                WallPattern testPattern = wallsOnCurTile.GetPattern(wallSeg, kNotSpecified);
                if (testPattern)
                {
                    IncrementSellCountForPattern(testPattern, m_paperSellList);
                }

                adjTile = curTile;
                TileWalls::GetAdjacentTile(wallSeg, &adjTile);
                TileWallsSegment adjSeg = TileWalls::GetOppositeSegment(wallSeg);
                wallsOnAdjTile = gWorld->GetWall(adjTile);
                testPattern = wallsOnAdjTile.GetPattern(adjSeg, kNotSpecified);
                if (testPattern)
                {
                    IncrementSellCountForPattern(testPattern, m_paperSellList);
                }

                if (wallsDeleted == kInvalidWallCount)
                {
                    wallsDeleted = 1;
                }
                else
                {
                    wallsDeleted++;
                }
            }

            ERoom::DeleteWallAtTile(curTile, wallsOnCurTile, wallSeg);
        }

        curTile += CTilePt::sDirections[tileDir];
        curTile.mLevel = 1;
    }

    return wallsDeleted;
}

int InteractorModule::WallManipulator::HandleAddLine(const CTilePt& startTile,
                                                     const CTilePt& endTile,
                                                     const eCTilePtDir& tileDir,
                                                     int)
{
    if (tileDir == kNone)
    {
        return kInvalidWallCount;
    }

    cFixedWorld* gWorld = GetFixedWorld();
    CTilePt curTile(startTile);
    TileWallsSegment wallSeg = TileWalls::DirToWallSeg(tileDir);

    TileWalls wallsOnCurTile;
    int cost = 0;
    bool failedToAddWall = false;

    while (!(curTile == endTile) && !gWorld->OutOfBuildingBounds(curTile, false))
    {
        wallsOnCurTile = gWorld->GetWall(curTile);
        if (wallsOnCurTile.CanAdd(wallSeg))
        {
            if (!gWorld->OutOfBuildingBounds(curTile, EIWallPart::isDiagonal(wallSeg)))
            {
                AddWallAtTile(curTile, wallsOnCurTile, wallSeg);
            }
            else
            {
                failedToAddWall = true;
            }
        }
        else
        {
            failedToAddWall = true;
        }

        curTile += CTilePt::sDirections[tileDir];
        curTile.mLevel = 1;
        cost++;
    }

    if (failedToAddWall)
    {
        while (curTile != startTile)
        {
            curTile -= CTilePt::sDirections[tileDir];
            curTile.mLevel = 1;

            wallsOnCurTile = gWorld->GetWall(curTile);
            if (CanChangeTileDelete(curTile, wallSeg))
            {
                ERoom::DeleteWallAtTile(curTile, wallsOnCurTile, wallSeg);
            }
        }

        cost = 0;
    }

    if (cost == 0)
    {
        return kInvalidWallCount;
    }

    return cost;
}

bool InteractorModule::WallManipulator::LegalWallTile(const CTilePt& in, TileWallsSegment inSeg)
{
    cFixedWorld* gWorld = GetFixedWorld();
    if (inSeg == kNoWalls)
    {
        if (!gWorld->OutOfBuildingBounds(in, false) && gWorld->MayEditTile(in))
        {
            return true;
        }

        return false;
    }

    CTilePt adjTile(in);
    TileWalls::GetAdjacentTile(inSeg, &adjTile);

    if (gWorld->OutOfBuildingBounds(in, false) || gWorld->OutOfBuildingBounds(adjTile, false))
    {
        return false;
    }

    if (!gWorld->MayEditTile(in) || !gWorld->MayEditTile(adjTile))
    {
        return false;
    }

    int j = 0;
    do
    {
        for (ObjectIterator i(j == 0 ? in : adjTile, ObjectIterator::kAll); !i.finished(); ++i)
        {
            cXObject* anObj = *i;
            if (anObj->GetData(cXObject::kObjDataHidden) != 0)
            {
                continue;
            }

            if (anObj->GetType() == kObjTypePerson)
            {
                cXPerson* pPerson = anObj->GetPerson();
                XRoute* pRoute = pPerson->GetCurrentRoute();
                if (pRoute)
                {
                    pRoute->SetValid(false);
                }

                return false;
            }

            if (anObj->GetData(cXObject::kObjDataUseCount) > 0)
            {
                return false;
            }

            cXMTObject* mtObject = anObj->GetMTObject();
            if (mtObject)
            {
                for (mtObject = mtObject->GetFirstMultiTileObject(); mtObject;
                     mtObject = mtObject->GetNextMultiTileObject())
                {
                    if (mtObject->GetData(cXObject::kObjDataUseCount) > 0)
                    {
                        return false;
                    }
                }
            }
        }

        if (adjTile == in)
        {
            break;
        }

        j++;
    } while (j < 2);

    return true;
}

bool InteractorModule::WallManipulator::AddWallAtTile(const CTilePt& inTile,
                                                      TileWalls& theWalls,
                                                      TileWallsSegment theSeg)
{
    if (!CanChangeTileAdd(inTile, theSeg))
    {
        return false;
    }

    cFixedWorld* gWorld = GetFixedWorld();
    bool hasWall = theWalls.HasWall(theSeg);
    if (!hasWall || m_style != theWalls.GetStyle(theSeg))
    {
        theWalls.AddWall(theSeg);
        theWalls.SetStyle(m_style, theSeg);
        theWalls.SetPattern(kSheetRockPattern, theSeg, kNotSpecified);
        gWorld->SetWall(inTile, theWalls);

        CTilePt adjTile(inTile);
        TileWalls::GetAdjacentTile(theSeg, &adjTile);
        TileWallsSegment adjSeg = TileWalls::GetOppositeSegment(theSeg);
        TileWalls adjWalls = gWorld->GetWall(adjTile);
        adjWalls.SetPattern(kSheetRockPattern, adjSeg, kNotSpecified);
        gWorld->SetWall(adjTile, adjWalls);
    }

    return true;
}

bool InteractorModule::WallManipulator::PreviewNRooms()
{
    GetFixedWorld()->ComputeRooms(0);
    int nRooms = 0;
    RoomManager* pRoomman = GetRoomManager();
    const eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>& roomlist =
        pRoomman->GetRoomCollection();

    for (eastl::map<unsigned short, Room*, eastl::less<unsigned short>, eastl::allocator>::const_iterator roomItr =
             roomlist.begin();
         roomItr != roomlist.end(); roomItr++)
    {
        Room* pRoom = pRoomman->GetRoom(roomItr);
        if (pRoom->Used() && !pRoom->IsOutside())
        {
            nRooms++;
        }
    }

    return nRooms < ERoom::kMaxInsideRooms;
}

void InteractorModule::WallManipulator::IncrementSellCountForStyle(WallStyle fenceStyle)
{
    bool bFoundit = false;
    FenceSellCount fenceSellCount;

    for (int i = 0; i < (int)m_fenceSellList.size(); i++)
    {
        if (m_fenceSellList[i].fenceStyle == fenceStyle)
        {
            m_fenceSellList[i].sellCount++;
            bFoundit = true;
            break;
        }
    }

    if (!bFoundit)
    {
        fenceSellCount.fenceStyle = fenceStyle;
        fenceSellCount.sellCount = 1;
        m_fenceSellList.push_back(fenceSellCount);
    }
}

int InteractorModule::WallManipulator::CheckForAffectedWalls(const EVec3& vStart, const EVec3& vEnd)
{
    CTilePt startTile;
    CTilePt endTile;
    ConvertVertsToTiles(vStart, vEnd, startTile, endTile);

    eCTilePtDir tileDir = CTilePt::GetTileDirection(startTile, endTile);
    if (tileDir == kNone)
    {
        return 0;
    }

    TileWallsSegment segment = TileWalls::DirToWallSeg(tileDir);
    cFixedWorld* gWorld = GetFixedWorld();
    TileWalls walls;

    EVec3 curPos(vStart);
    EVec3 nextPos(curPos);
    GetAdjacentTileCoordinates(tileDir, 1, nextPos);

    CTilePt curTile(startTile);
    CTilePt nextTile = curTile + CTilePt::sDirections[tileDir];

    int wallsAffected = 0;
    if (gWorld->OutOfBuildingBounds(curTile, false))
    {
        return kInvalidWallCount;
    }

    EHouse* ehouse = _globals._pCurHouse;
    ERoom* eroom[1];
    eroom[0] = ehouse ? ehouse->m_pWallMan : NULL;
    CTilePt adjTile;

    while (!gWorld->OutOfBuildingBounds(curTile, false) && curTile != endTile)
    {
        if (EIWallPart::isDiagonal(segment))
        {
            for (int testDir = 0; testDir <= kSE; testDir++)
            {
                CTilePt testTile = curTile + CTilePt::sDirections[testDir];
                if (gWorld->OutOfBuildingBounds(testTile, false) || (gWorld->GetFlags(testTile) & kTileFlagNotRoutable))
                {
                    m_selectionLength = 0;
                    wallsAffected = kInvalidWallCount;
                    break;
                }
            }
        }

        if (!LegalWallTile(curTile, segment))
        {
            wallsAffected = kInvalidWallCount;
            m_selectionLength = 0;
            break;
        }

        if (!DoesNotConflictWithExistingArchitecture(curTile, segment))
        {
            wallsAffected = kInvalidWallCount;
            m_selectionLength = 0;
            break;
        }

        m_selectionLength++;
        walls = gWorld->GetWall(curTile);
        bool pieceFound = walls.HasWall(segment);
        if (pieceFound)
        {
            IncrementSellCountForStyle(walls.GetStyle(segment));
            if (eroom[0])
            {
                EIWallPart* ewall = eroom[0]->GetWallFromTileAndSegment(segment, curTile);
                if (ewall)
                {
                    ewall->SetForceFadeOff(true);
                }

                adjTile = curTile;
                TileWalls::GetAdjacentTile(segment, &adjTile);
                TileWallsSegment adjSegment = TileWalls::GetOppositeSegment(segment);
                ewall = eroom[0]->GetWallFromTileAndSegment(adjSegment, adjTile);
                if (ewall)
                {
                    ewall->SetForceFadeOff(true);
                }
            }

            wallsAffected++;
        }

        curTile = nextTile;
        nextTile += CTilePt::sDirections[tileDir];
        nextTile.mLevel = 1;
        curPos = nextPos;
        GetAdjacentTileCoordinates(tileDir, 1, nextPos);
    }

    if (wallsAffected == 0 && m_selectionLength > 0 && m_segmentsThatCanBeBuilt != UNLIMITED_STOCK &&
        m_selectionLength > m_segmentsThatCanBeBuilt)
    {
        wallsAffected = kInvalidWallCount;
    }

    return wallsAffected;
}

void InteractorModule::WallManipulator::SendBuildItemCountChangeEvent(int nSelectionLength)
{
    CallbackData cbd;
    cbd.m_numChangeInNumSegments = nSelectionLength;
    cbd.m_returnedFenceSellList = m_fenceSellList;

    cbd.m_IsArmed = false;
    if (IsAnchored() || IsRoomPreview())
    {
        cbd.m_IsArmed = true;
    }

    NotifyClient(CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED, cbd, m_params);
    m_fenceSellList.clear();
}

bool InteractorModule::WallManipulator::GetIsDrawingEnabled() const { return m_IsDrawingEnabled; }

EVec3& InteractorModule::WallManipulator::GetAnchorPos() { return m_anchorPoint; }

EVec3& InteractorModule::WallManipulator::GetAnchorDrawPos() { return m_anchorPointDrawPos; }

float InteractorModule::WallManipulator::GetWallHeight() const { return m_wallToolHeight; }

float InteractorModule::WallManipulator::GetAffectedWallHeight() const { return m_affectedWallToolHeight; }

bool InteractorModule::WallManipulator::OnUndoButton()
{
    if (m_UndoRedoCommand.m_CommandID == kUndoRedoNone)
    {
        return false;
    }

    UndoRedoCommand command = m_UndoRedoCommand;
    m_UndoRedoCommand.Erase();

    switch (command.m_CommandID)
    {
        case kUndoRedoBuildWall:
            m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveWall;
            m_UndoRedoCommand.m_Price = command.m_Price;
            GetFixedWorld()->UndoWallChanges();
            SetSimulatorFunds(GetSimulatorFunds() + command.m_Price);
            UISimulatorSupport::play_sound(kSample_ui_sell_item);
            break;
        case kUndoRedoRemoveWall:
            m_UndoRedoCommand.m_CommandID = kUndoRedoBuildWall;
            m_UndoRedoCommand.m_Price = command.m_Price;
            GetFixedWorld()->UndoWallChanges();
            SetSimulatorFunds(GetSimulatorFunds() - command.m_Price);
            UISimulatorSupport::play_sound(kSample_ui_place_wall);
            break;
        default:
            return false;
    }

    CallbackData cbd;
    NotifyClient(CNS_EVENT_UNDO, cbd, m_params);
    UISimulatorSupport::play_sound(kSample_ui_cancel);
    return true;
}
