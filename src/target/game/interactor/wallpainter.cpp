#include "target/game/interactor/wallpainter.h"
#include "common/base/e_standard_macros.h"
#include "target/game/camera.h"
#include "target/game/cameramanager.h"
#include "target/game/simulator/core/tilewalls.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/global.h"
#include "target/game/walltile.h"
#include <float.h>
#include <limits.h>
#include "target/game/assets/samples.h"

const float InteractorModule::WallPainter::m_paperToolHeight = 3.5f;
const float InteractorModule::WallPainter::m_wallHeight = 3.0f;

namespace InteractorModule
{
    static float kCursorBaseAdditionalRotation = ANGLE_DTOR(90.0f);
}

InteractorModule::WallPainter::WallPainterParams::WallPainterParams()
{
    m_inRemoveMode = false;
    m_segmentsThatCanBeBuilt = 0;
    type = InteractorModule::WALL_PAINTER;
    m_paperData.id = 0;
    m_paperData.wallTile = NULL;
}

InteractorModule::WallPainter::WallPainter()
    : m_StateFlags(0)
    , m_paperTileType(NULL)
    , m_segmentsThatRemainToBeBuilt(0)
    , m_affectedWalls(0)
    , m_IsAnchorDrawingOn(false)
    , m_IsValidAnchorPoint(false)
{ m_interestFade = PyramidFade::kInterestFade_AllObjects; }

InteractorModule::WallPainter::~WallPainter()
{
    if (GetFixedWorld())
    {
        GetFixedWorld()->DestroyWallUndoBuffer(NULL);
    }
}

void InteractorModule::WallPainter::OnCreate()
{
    InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this);
    m_extents.x = 0.5f;
    m_extents.y = 3.0f;
}

void InteractorModule::WallPainter::OnDestroy()
{ InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this); }

void InteractorModule::WallPainter::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    InteractorInputManager::ButtonSemantic butSems[7] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
        { ECTRL_CMD_CANCEL, InteractorInputManager::EICMD_CANCEL },
        { ECTRL_CMD_UNDO, InteractorInputManager::EICMD_UNDO },
        { ECTRL_CMD_CLONE, InteractorInputManager::EICMD_CLONE },
        { ECTRL_CMD_CURSOR_ROTATE_LEFT, InteractorInputManager::EICMD_CURSOR_ROTATE_CW },
        { ECTRL_CMD_CURSOR_ROTATE_RIGHT, InteractorInputManager::EICMD_CURSOR_ROTATE_CCW },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_ACCEPT_3 }
    };
    InteractorInputManager::StickSemantic stickSems[4] = { { 0, 0, InteractorInputManager::EICMD_CURSOR_TRANSLATE_X },
                                                           { 0, 1, InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y },
                                                           { 1, 0, InteractorInputManager::EICMD_CAMERA_TRANSLATE_X },
                                                           { 1, 1, InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y } };
    m_playerId = pParams->iPlayerID;
    m_StateFlags = 0;
    InteractorManager::GetInputManager()->OpenSession(m_playerId, this, 7, butSems, 4, stickSems, "WallPainter", 100);
    SetCameraFilter(m_playerId);
    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    m_pos = pCamera->GetTarget();
    m_pos[2] = 0.0f;
    ClampPosToWorld(m_pos);
    pCamera->SetMode(ESimsCam::CAM_MODE_RAY_INTERACTOR);
    m_StickInputValueRead[0] = EVec2(0.0f);
    m_StickInputValueRead[1] = EVec2(0.0f);
    m_pCamera = NULL;
    m_cursorRotationAdjustment = 0.0f;
    m_params = *(const WallPainterParams*)pParams;
    m_paperTileType = m_params.m_paperData.wallTile;
    m_segmentsThatRemainToBeBuilt = m_params.m_segmentsThatCanBeBuilt;
    m_affectedWalls = 0;
    if (m_params.m_inRemoveMode == 1)
    {
        m_StateFlags |= kStateFlagSellMode;
    }
    else
    {
        m_StateFlags |= kStateFlagBuyMode;
    }
    InteractorResourceSet* pResourceSet =
        InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
    if (pResourceSet)
    {
        pResourceSet->AddShader(m_paperTileType->shaderID);
        if (BlueprintInteractor::m_blueprintMode)
        {
            ExitBlueprintMode();
            ResetCursor();
        }
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "WallPainter::OnStop");
        SetBaseCursorState(CURTarget::kCursorState_Wallpaper);
        _gd.m_pH2DTarget->TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::kTutorial_BuildBuyWallpaper,
                                                  "intro_tool_wallpaper_title", "intro_tool_wallpaper", true, true,
                                                  NULL);
    }
}

void InteractorModule::WallPainter::OnStop()
{
    if (BlueprintInteractor::m_blueprintMode)
    {
        ExitBlueprintMode();
    }
    ClearCameraFilter(m_playerId);
    InteractorManager::GetInputManager()->CloseSession(m_playerId);
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "WallPainter::OnStop");
    if (GetFixedWorld())
    {
        GetFixedWorld()->DestroyWallUndoBuffer(NULL);
    }
}

void InteractorModule::WallPainter::CommitTransaction(
    InteractorModule::Interactor::ClientNotificationState stateMessage)
{
    CallbackData cbd;
    cbd.m_itemID = m_params.m_paperData.id;
    // RETAIL BUG: -1 is WallManipulator's UNLIMITED_STOCK; this class's is INT_MAX, so the -1 tests never hold.
    if (m_segmentsThatRemainToBeBuilt == -1)
    {
        cbd.m_numChangeInNumSegments = 0;
    }
    else
    {
        cbd.m_numChangeInNumSegments = m_segmentsThatRemainToBeBuilt - m_params.m_segmentsThatCanBeBuilt;
    }
    cbd.m_returnedSellList.reserve(m_patternSellList.size());
    for (int i = 0; i < (int)m_patternSellList.size(); i++)
    {
        PatternSellCount sellCount;
        sellCount.pattern = m_patternSellList[i].pattern;
        sellCount.sellCount = m_patternSellList[i].sellCount;
        cbd.m_returnedSellList.push_back(sellCount);
    }
    m_patternSellList.clear();
    NotifyClient(stateMessage, cbd, m_params);
    m_params.m_segmentsThatCanBeBuilt = m_segmentsThatRemainToBeBuilt;
    m_affectedWalls = 0;
    cbd.m_returnedSellList.clear();
}

void InteractorModule::WallPainter::HandleFinalizeRequest()
{
    m_patternSellList.clear();
    bool bDidSucceed = false;
    if (IsValidWallSegment())
    {
        if (m_StateFlags & kStateFlagRoomPreview)
        {
            bDidSucceed = FinalizePaperForRoom();
        }
        else if (m_StateFlags & kStateFlagBuyMode)
        {
            bDidSucceed = FinalizePaperForLine();
        }
        else if (m_StateFlags & kStateFlagSellMode)
        {
            bDidSucceed = FinalizeSellPaperForLine();
        }
    }
    m_StateFlags &= ~(kStateFlagRoomPreview | kStateFlagFinalizeRequested);
    if (bDidSucceed)
    {
        m_anchorPoint = m_pos;
        m_StateFlags &= ~(kStateFlagAnchored | kStateFlagHoldPosSaved);
        CommitTransaction(InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS);
    }
    else
    {
        UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
    }
}

void InteractorModule::WallPainter::HandleSwapRequest()
{
    m_StateFlags = 0;
    UISimulatorSupport::play_sound(kSample_ui_browse);
    CommitTransaction(InteractorModule::Interactor::CNS_SESSION_SWAP_TOOLS);
}

void InteractorModule::WallPainter::HandleExitRequest()
{
    if (m_StateFlags & kStateFlagAnchored)
    {
        UISimulatorSupport::play_sound(kSample_ui_cancel);
        m_StateFlags &= ~(kStateFlagAnchored | kStateFlagExitRequested);
    }
    else
    {
        m_StateFlags &= ~kStateFlagExitRequested;
        OnCommandPressed(InteractorInputManager::EICMD_EXIT_TOOL, 0.0f);
    }
}

void InteractorModule::WallPainter::AdjustCursorPosition()
{
    SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CORNER);
    if (m_anchorPoint != m_snapPos)
    {
        int side = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), m_anchorPoint, m_snapPos, NULL);
        if (side)
        {
            if (m_snapPos.y > m_anchorPoint.y || (m_snapPos.y == m_anchorPoint.y && m_snapPos.x > m_anchorPoint.x))
            {
                m_cursorRotationAdjustment = kCursorBaseAdditionalRotation;
            }
            else
            {
                m_cursorRotationAdjustment = -kCursorBaseAdditionalRotation;
            }
        }
        else
        {
            if (m_snapPos.y > m_anchorPoint.y || (m_snapPos.y == m_anchorPoint.y && m_snapPos.x > m_anchorPoint.x))
            {
                m_cursorRotationAdjustment = -kCursorBaseAdditionalRotation;
            }
            else
            {
                m_cursorRotationAdjustment = kCursorBaseAdditionalRotation;
            }
        }
    }
}

void InteractorModule::WallPainter::ValidateWallSegment()
{
    bool bIsValid = false;
    m_patternSellList.clear();
    m_affectedWalls = 0;
    if (m_StateFlags & kStateFlagRoomPreview)
    {
        CountWallsInRoomSelection();
        if (m_affectedWalls != 0)
        {
            if (IsSellMode())
            {
                bIsValid = true;
            }
            else if (m_affectedWalls <= m_segmentsThatRemainToBeBuilt || m_segmentsThatRemainToBeBuilt == -1)
            {
                bIsValid = true;
            }
        }
    }
    else
    {
        EVec3 vDragDir;
        EVec3 vStart(m_anchorPoint);
        EVec3 vEnd(m_snapPos);
        int whichSide = GetVisibleSideOfWall(m_pCamera, vStart, vEnd, NULL) == 0;
        vDragDir = vEnd - vStart;
        vDragDir[2] = 0.0f;
        vDragDir = vDragDir.Normalize();
        float ay = EABS(vDragDir.y);
        float ax = EABS(vDragDir.x);
        float testDifference = ax - ay;
        testDifference = EABS(testDifference);
        if (vDragDir.x == 0.0f || vDragDir.y == 0.0f || testDifference < 0.001f)
        {
            bIsValid = true;
        }
        if (bIsValid == true)
        {
            TileWalls walls;
            cFixedWorld* gWorld = GetFixedWorld();
            if (vEnd != vStart)
            {
                CTilePt curTile;
                CTilePt endTile;
                ConvertVertsToTiles(vStart, vEnd, curTile, endTile);
                ForcePointDir(curTile, endTile);
                eCTilePtDir tileDir = CTilePt::GetTileDirection(curTile, endTile);
                if (tileDir != kNone)
                {
                    TileWallsSegment segment = TileWalls::DirToWallSeg(tileDir);
                    DiagonalSideSelector side = kNotSpecified;
                    EorGetAdjacentTile(segment, whichSide, side, curTile, endTile);
                    while (!gWorld->OutOfBounds(curTile) && !(curTile == endTile))
                    {
                        walls = gWorld->GetWall(curTile);
                        if (walls.HasWallNotFence(segment))
                        {
                            WallPattern userBoughtPattern = (WallPattern)_globals.GetWallIndex(m_paperTileType);
                            WallPattern testPattern = walls.GetPattern(segment, side);
                            if (m_StateFlags & kStateFlagBuyMode)
                            {
                                if (testPattern != userBoughtPattern)
                                {
                                    m_affectedWalls++;
                                }
                            }
                            else if (m_StateFlags & kStateFlagSellMode)
                            {
                                if (testPattern != kSheetRockPattern)
                                {
                                    IncrementSellCountForPattern(testPattern, m_patternSellList);
                                    m_affectedWalls++;
                                }
                            }
                        }
                        if ((m_StateFlags & kStateFlagBuyMode) && m_segmentsThatRemainToBeBuilt != -1 &&
                            m_affectedWalls > m_segmentsThatRemainToBeBuilt)
                        {
                            bIsValid = false;
                            break;
                        }
                        curTile += CTilePt::sDirections[tileDir];
                        curTile.mLevel = 1;
                    }
                    if (m_affectedWalls == 0)
                    {
                        bIsValid = false;
                    }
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

void InteractorModule::WallPainter::UpdateStickState()
{
    if (0.0f != m_StickInputValueRead[0].x || 0.0f != m_StickInputValueRead[0].y)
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

void InteractorModule::WallPainter::Update(float delta)
{
    m_patternSellList.clear();
    RayManipulator::Update(delta);
    UpdateStickState();
    m_cursorRotationAdjustment = 0.0f;
    EVec3 wall_hit_pos;
    EInstance* pClosestWall = FindClosestWall(wall_hit_pos, false);
    if (pClosestWall)
    {
        m_IsValidAnchorPoint = true;
        m_pos = GetWallCorner(pClosestWall, wall_hit_pos);
    }
    else
    {
        m_IsValidAnchorPoint = false;
    }
    bool cursorHighlight = false;
    if (IsRoomPreview())
    {
        cursorHighlight = true;
    }
    else if (IsAnchored() && IsValidWallSegment())
    {
        cursorHighlight = true;
    }
    else if (pClosestWall)
    {
        cursorHighlight = true;
    }
    CURTarget::Instance()->SetCursorHighlight(cursorHighlight);
    if (m_StateFlags & kStateFlagAnchored)
    {
        EVec3 bestpos(m_pos);
        float rawmag = (m_anchorPoint - m_pos).Mag();
        EVec3 testpos(0.0f);
        if (rawmag > 1.0f)
        {
            int deg;
            float testdist;
            float smallestdiff = FLT_MAX;
            TileWalls walls;
            cFixedWorld* gWorld = GetFixedWorld();
            for (deg = 0; deg < 360; deg += 45)
            {
                float rad = ANGLE_DTOR(deg);
                testpos.x = m_anchorPoint.x + rawmag * cosf(rad);
                testpos.y = m_anchorPoint.y + rawmag * sinf(rad);
                testdist = (m_pos - testpos).Mag();
                if (testdist < smallestdiff)
                {
                    walls = gWorld->GetWall(CTilePt(testpos.y, testpos.x, 0));
                    if (walls.HasWall())
                    {
                        bestpos = testpos;
                        smallestdiff = testdist;
                    }
                }
            }
        }
        SnapPositionToTile(bestpos, m_pos, IM_SNAP_CORNER);
    }
    if (m_IsValidAnchorPoint || (m_StateFlags & kStateFlagRoomPreview) || (m_StateFlags & kStateFlagSetAnchor) ||
        (m_StateFlags & kStateFlagAnchored))
    {
        m_IsAnchorDrawingOn = true;
    }
    else
    {
        m_IsAnchorDrawingOn = false;
    }
    if (m_StateFlags & kStateFlagSaveHoldPos)
    {
        SaveInHoldPos(m_anchorPoint);
        m_StateFlags &= ~kStateFlagSaveHoldPos;
    }
    else if (m_StateFlags & kStateFlagRestoreHoldPos)
    {
        RestoreFromHoldPos(m_anchorPoint);
        m_anchorPointDrawPos = m_anchorPoint;
        m_StateFlags &= ~kStateFlagRestoreHoldPos;
    }
    if (m_StateFlags & kStateFlagRoomPreview)
    {
        SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CENTER);
        SetAnchorPoint(m_snapPos);
        SetAnchorPointDrawPos(m_snapPos);
        ValidateWallSegment();
    }
    else
    {
        if (m_StateFlags & kStateFlagSetAnchor)
        {
            SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CORNER);
            SetAnchorPoint(m_snapPos);
            SetAnchorPointDrawPos(m_snapPos);
            m_StateFlags &= ~kStateFlagSetAnchor;
        }
        ClampPosToWorld(m_pos);
        if (m_StateFlags & kStateFlagAnchored)
        {
            AdjustCursorPosition();
            ValidateWallSegment();
        }
        else
        {
            SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CORNER);
            SetAnchorPoint(m_snapPos);
            SetAnchorPointDrawPos(m_snapPos);
            m_affectedWalls = 0;
        }
    }
    if (m_StateFlags & kStateFlagFinalizeRequested)
    {
        HandleFinalizeRequest();
    }
    if (m_StateFlags & kStateFlagSwapRequested)
    {
        HandleSwapRequest();
    }
    if (m_StateFlags & kStateFlagBuyMode)
    {
        SendBuildItemCountChangeEvent(m_affectedWalls);
    }
    else
    {
        SendBuildItemCountChangeEvent(m_segmentsThatRemainToBeBuilt + m_affectedWalls);
    }
    if (m_StateFlags & kStateFlagExitRequested)
    {
        HandleExitRequest();
    }
}

void InteractorModule::WallPainter::OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                     float value)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            if ((m_StateFlags & kStateFlagRoomPreview) || (m_StateFlags & kStateFlagAnchored))
            {
                m_StateFlags |= kStateFlagFinalizeRequested;
            }
            else if (!(m_StateFlags & kStateFlagAnchored))
            {
                if (m_IsValidAnchorPoint)
                {
                    m_StateFlags |= kStateFlagAnchored | kStateFlagSetAnchor;
                    UISimulatorSupport::play_sound(kSample_ui_select);
                }
                else
                {
                    UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
                }
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_2:
            if (m_StateFlags & kStateFlagSellMode)
            {
                m_StateFlags = (m_StateFlags & ~kStateFlagAnchored) | kStateFlagSwapRequested;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            if (!(m_StateFlags & kStateFlagAnchored) && !(m_StateFlags & kStateFlagRoomPreview))
            {
                if (m_StateFlags & kStateFlagAnchored)
                {
                    m_StateFlags |= kStateFlagSaveHoldPos;
                }
                m_StateFlags |= kStateFlagRoomPreview;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CANCEL:
            m_StateFlags |= kStateFlagExitRequested;
            break;
        case InteractorModule::InteractorInputManager::EICMD_UNDO:
            OnUndoButton();
            break;
        case InteractorModule::InteractorInputManager::EICMD_CLONE:
            if (!(m_StateFlags & kStateFlagAnchored) && !(m_StateFlags & kStateFlagRoomPreview) &&
                !(m_StateFlags & kStateFlagSetAnchor))
            {
                EVec3 unused;
                EInstance* pClosestWall = FindClosestWall(unused, false);
                if (pClosestWall)
                {
                    const EBound3& bounds = pClosestWall->GetBounds();
                    EVec3 pos0(bounds.vMin);
                    SnapPositionToTile(pos0, pos0, IM_SNAP_CORNER);
                    EVec3 pos1(bounds.vMax);
                    SnapPositionToTile(pos1, pos1, IM_SNAP_CORNER);
                    int visibleside =
                        GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), pos0, pos1, NULL);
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
                    TileWalls theWalls = GetFixedWorld()->GetWall(inTile);
                    if (!theWalls.HasWall(segtype))
                    {
                        return;
                    }
                    int paperpattern = theWalls.GetPattern(segtype, dss);
                    if (paperpattern >= _globals.GetWallSet().size())
                    {
                        return;
                    }
                    if (!_globals.GetWallSet()[paperpattern])
                    {
                        return;
                    }
                    m_params.m_inRemoveMode = false;
                    m_params.m_paperData.id = paperpattern;
                    m_params.m_paperData.wallTile = _globals.GetWallSet()[paperpattern];
                    m_segmentsThatRemainToBeBuilt = m_params.m_segmentsThatCanBeBuilt =
                        CalculateAvailableItemCount(m_params.m_paperData.wallTile->cost);
                    m_StateFlags = (m_StateFlags | kStateFlagBuyMode) & ~kStateFlagSellMode;
                    InteractorResourceSet* pResourceSet =
                        InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
                    if (pResourceSet)
                    {
                        pResourceSet->RemoveShader(m_paperTileType->shaderID);
                        m_paperTileType = m_params.m_paperData.wallTile;
                        pResourceSet->AddShader(m_paperTileType->shaderID);
                    }
                    CallbackData cbd;
                    cbd.m_pWallPaperData = &m_params.m_paperData;
                    NotifyClient(CNS_EVENT_EYEDROPPER_ACTIVATED, cbd, m_params);
                    UISimulatorSupport::play_sound(kSample_ui_clone);
                }
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CW:
            if (IsCmdDown(ECTRL_CMD_CURSOR_ROTATE_RIGHT))
            {
                OnUndoButton();
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CCW:
            if (IsCmdDown(ECTRL_CMD_CURSOR_ROTATE_LEFT))
            {
                OnUndoButton();
            }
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
                NotifyClient(CNS_SHOW_CATALOG, cbd, m_params);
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
                NotifyClient(CNS_EXIT_TOOL, cbd, m_params);
            }
            break;
    }
}

void InteractorModule::WallPainter::OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
            m_StickInputValueRead[0].x = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
            m_StickInputValueRead[0].y = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
            m_StickInputValueRead[1].x = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
            m_StickInputValueRead[1].y = 0.0f;
            break;
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            if (m_StateFlags & kStateFlagRoomPreview)
            {
                m_StateFlags &= ~kStateFlagRoomPreview;
                if (m_StateFlags & kStateFlagHoldPosSaved)
                {
                    m_StateFlags |= kStateFlagRestoreHoldPos;
                }
            }
            break;
    }
}

void InteractorModule::WallPainter::OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                    float value)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
            m_StickInputValueRead[0].x = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
            m_StickInputValueRead[0].y = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
            m_StickInputValueRead[1].x = value;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
            m_StickInputValueRead[1].y = value;
            break;
    }
}

void InteractorModule::WallPainter::PreDraw(InteractorModule::InteractorVisualizer& visualizer)
{ visualizer.PreDraw(*this); }

void InteractorModule::WallPainter::Draw(InteractorModule::InteractorVisualizer& visualizer) { visualizer.Draw(*this); }

void InteractorModule::WallPainter::CountWallsInRoomSelection()
{
    EVec3 testPoint;
    testPoint[0] = m_anchorPoint[1];
    testPoint[1] = m_anchorPoint[0];
    testPoint[2] = m_anchorPoint[2];
    CTilePt testtilept(testPoint);
    unsigned short room = GetRoomIdFromPoint(testtilept);
    cFixedWorld* gWorld = GetFixedWorld();
    RoomManager* room_mgr = GetRoomManager();
    m_affectedWalls = 0;
    if (!room_mgr)
    {
        return;
    }
    Room* pRoom = room_mgr->GetRoom(room);
    if (!pRoom)
    {
        return;
    }
    const eastl::vector<CTilePt, eastl::allocator>& floorTiles = pRoom->GetTileList();
    WallPattern pattern = (WallPattern)_globals.GetWallIndex(m_paperTileType);
    m_affectedWalls = _globals._pCurHouse->m_pWallMan->GetNumWalls(room);
    if (m_affectedWalls == 0)
    {
        return;
    }
    eastl::vector<CTilePt, eastl::allocator> diagtiles;
    diagtiles.reserve(floorTiles.size());
    for (const CTilePt* i = floorTiles.begin(); i != floorTiles.end(); i++)
    {
        if (gWorld->HasWalls(*i))
        {
            TileWalls walls = gWorld->GetWall(*i);
            TileWallsSegment aSeg;
            DiagonalSideSelector aSel[2];
            aSel[0] = kNotSpecified;
            aSel[1] = kNotSpecified;
            int sel_count = 0;
            for (aSeg = walls.First(); aSeg != kNoWalls; aSeg = walls.Next(aSeg))
            {
                if (aSeg == kHorizDiag || aSeg == kVertDiag)
                {
                    const CTilePt* diagit = eastl::find(diagtiles.begin(), diagtiles.end(), *i);
                    if (diagit != diagtiles.end())
                    {
                        continue;
                    }
                    diagtiles.push_back(*i);
                    Room* r1 = NULL;
                    Room* r2 = NULL;
                    Room::Sides s1;
                    Room::Sides s2;
                    if (room_mgr->ResolveDiagonal(*i, &r1, &r2, &s1, &s2))
                    {
                        if (r1 && room == r1->GetRoomID())
                        {
                            if (s1 == Room::kRoomRight)
                            {
                                aSel[sel_count++] = kLeft;
                            }
                            else if (s1 == Room::kRoomLeft)
                            {
                                aSel[sel_count++] = kRight;
                            }
                            else if (s1 == Room::kRoomAbove)
                            {
                                aSel[sel_count++] = kTop;
                            }
                            else if (s1 == Room::kRoomBelow)
                            {
                                aSel[sel_count++] = kBottom;
                            }
                        }
                        if (r2 && r2 != r1 && room == r2->GetRoomID())
                        {
                            if (s2 == Room::kRoomRight)
                            {
                                aSel[sel_count++] = kLeft;
                            }
                            else if (s2 == Room::kRoomLeft)
                            {
                                aSel[sel_count++] = kRight;
                            }
                            else if (s2 == Room::kRoomAbove)
                            {
                                aSel[sel_count++] = kTop;
                            }
                            else if (s2 == Room::kRoomBelow)
                            {
                                aSel[sel_count++] = kBottom;
                            }
                        }
                    }
                    else if (aSeg == kHorizDiag)
                    {
                        aSel[sel_count++] = kTop;
                        aSel[sel_count++] = kBottom;
                    }
                    else
                    {
                        aSel[sel_count++] = kRight;
                        aSel[sel_count++] = kLeft;
                    }
                }
                else
                {
                    aSel[1] = kNotSpecified;
                    aSel[0] = kNotSpecified;
                    sel_count = 1;
                }
                for (int i = 0; i < sel_count; i++)
                {
                    if (aSel[i] != kNotSpecified)
                    {
                        aSel[i] = TileWalls::RotateDiagonal(aSel[i], 0);
                    }
                    WallPattern oldPattern = walls.GetPattern(aSeg, aSel[i]);
                    if (oldPattern == pattern)
                    {
                        m_affectedWalls--;
                    }
                    else if (IsSellMode())
                    {
                        if (walls.HasWallNotFence(aSeg))
                        {
                            IncrementSellCountForPattern(oldPattern, m_patternSellList);
                        }
                    }
                    else
                    {
                        IncrementSellCountForPattern(oldPattern, m_patternSellList);
                    }
                }
            }
        }
    }
}

bool InteractorModule::WallPainter::FinalizePaperForRoom()
{
    EVec3 testPoint;
    testPoint[0] = m_anchorPoint[1];
    testPoint[1] = m_anchorPoint[0];
    testPoint[2] = m_anchorPoint[2];
    CTilePt wherePt(testPoint);
    unsigned short room = GetRoomIdFromPoint(wherePt);
    cFixedWorld* gWorld = GetFixedWorld();
    RoomManager* room_mgr = GetRoomManager();
    if (!room_mgr)
    {
        return false;
    }
    Room* pRoom = room_mgr->GetRoom(room);
    if (!pRoom)
    {
        return false;
    }
    const eastl::vector<CTilePt, eastl::allocator>& floorTiles = pRoom->GetTileList();
    const CTilePt* i;
    WallPattern pattern = (WallPattern)_globals.GetWallIndex(m_paperTileType);
    bool bUnlimited = _globals.Cheats.m_cheatEnableFreeItems || m_segmentsThatRemainToBeBuilt == -1;
    if (!bUnlimited && m_affectedWalls > m_segmentsThatRemainToBeBuilt && !(m_StateFlags & kStateFlagSellMode))
    {
        return false;
    }
    if (!bUnlimited)
    {
        if (m_StateFlags & kStateFlagSellMode)
        {
            m_segmentsThatRemainToBeBuilt = 0;
        }
        else
        {
            m_segmentsThatRemainToBeBuilt -= m_affectedWalls;
        }
    }
    gWorld->PrepareWallUndoBuffer(NULL);
    m_UndoRedoCommand.Erase();
    for (i = floorTiles.begin(); i != floorTiles.end(); i++)
    {
        CTilePt thePt(*i);
        if (gWorld->HasWalls(thePt))
        {
            TileWalls walls = gWorld->GetWall(thePt);
            TileWallsSegment aSeg;
            DiagonalSideSelector aSel[2];
            aSel[0] = kNotSpecified;
            aSel[1] = kNotSpecified;
            int sel_count = 0;
            for (aSeg = walls.First(); aSeg != kNoWalls; aSeg = walls.Next(aSeg))
            {
                if (aSeg == kHorizDiag || aSeg == kVertDiag)
                {
                    CTilePt wherePt(thePt);
                    Room* r1 = NULL;
                    Room* r2 = NULL;
                    Room::Sides s1;
                    Room::Sides s2;
                    if (room_mgr->ResolveDiagonal(wherePt, &r1, &r2, &s1, &s2))
                    {
                        if (r1 && room == r1->GetRoomID())
                        {
                            if (s1 == Room::kRoomRight)
                            {
                                aSel[sel_count++] = kLeft;
                            }
                            else if (s1 == Room::kRoomLeft)
                            {
                                aSel[sel_count++] = kRight;
                            }
                            else if (s1 == Room::kRoomAbove)
                            {
                                aSel[sel_count++] = kTop;
                            }
                            else if (s1 == Room::kRoomBelow)
                            {
                                aSel[sel_count++] = kBottom;
                            }
                        }
                        if (r2 && r2 != r1 && room == r2->GetRoomID())
                        {
                            if (s2 == Room::kRoomRight)
                            {
                                aSel[sel_count++] = kLeft;
                            }
                            else if (s2 == Room::kRoomLeft)
                            {
                                aSel[sel_count++] = kRight;
                            }
                            else if (s2 == Room::kRoomAbove)
                            {
                                aSel[sel_count++] = kTop;
                            }
                            else if (s2 == Room::kRoomBelow)
                            {
                                aSel[sel_count++] = kBottom;
                            }
                        }
                    }
                    else if (aSeg == kHorizDiag)
                    {
                        aSel[sel_count++] = kTop;
                        aSel[sel_count++] = kBottom;
                    }
                    else
                    {
                        aSel[sel_count++] = kRight;
                        aSel[sel_count++] = kLeft;
                    }
                }
                else
                {
                    aSel[1] = kNotSpecified;
                    aSel[0] = kNotSpecified;
                    sel_count = 1;
                }
                for (int i = 0; i < sel_count; i++)
                {
                    if (aSel[i] != kNotSpecified)
                    {
                        aSel[i] = TileWalls::RotateDiagonal(aSel[i], 0);
                    }
                    cFixedWorld* gWorld = GetFixedWorld();
                    TileWalls theWalls = gWorld->GetWall(thePt);
                    WallPattern oldPattern = theWalls.GetPattern(aSeg, aSel[i]);
                    if (oldPattern != pattern)
                    {
                        theWalls.SetPattern(pattern, aSeg, aSel[i]);
                        gWorld->SetWall(thePt, theWalls);
                        if (oldPattern != kSheetRockPattern && theWalls.HasWallNotFence(aSeg))
                        {
                            IncrementSellCountForPattern(oldPattern, m_patternSellList);
                        }
                    }
                }
            }
        }
    }
    if (m_StateFlags & kStateFlagSellMode)
    {
        m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveWallpaper;
        m_UndoRedoCommand.m_Price = calc_paper_price(m_patternSellList);
    }
    else
    {
        int count = EABS(m_segmentsThatRemainToBeBuilt - m_params.m_segmentsThatCanBeBuilt);
        int cost = (m_params.m_paperData.wallTile ? m_params.m_paperData.wallTile->cost : 0);
        int price = count * cost;
        m_UndoRedoCommand.m_CommandID = kUndoRedoPaintWallpaper;
        m_UndoRedoCommand.m_Price = price;
    }
    GetFixedWorld()->ComputeRooms(0);
    _globals.RecalcHouse();
    GetHouse()->ComputeAndStoreLotData();
    return true;
}

bool InteractorModule::WallPainter::FinalizePaperForLine()
{
    GetFixedWorld()->PrepareWallUndoBuffer(NULL);
    int visibleSide = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), m_anchorPoint, m_snapPos, NULL);
    bool ret = SubmitPaperLine(m_anchorPoint, m_snapPos, (WallPattern)_globals.GetWallIndex(m_paperTileType),
                               visibleSide == 0);
    if (ret == true)
    {
        int count = EABS(m_segmentsThatRemainToBeBuilt - m_params.m_segmentsThatCanBeBuilt);
        int cost = (m_params.m_paperData.wallTile ? m_params.m_paperData.wallTile->cost : 0);
        int price = count * cost;
        m_UndoRedoCommand.m_CommandID = kUndoRedoPaintWallpaper;
        m_UndoRedoCommand.m_Price = price;
        GetRoomManager()->ComputeRooms();
        GetFixedWorld()->ComputeRooms(0);
        _globals.RecalcHouse();
        GetHouse()->ComputeAndStoreLotData();
    }
    return ret;
}

bool InteractorModule::WallPainter::FinalizeSellPaperForLine()
{
    GetFixedWorld()->PrepareWallUndoBuffer(NULL);
    int visibleSide = GetVisibleSideOfWall(CameraManager::GetSingleton()->GetCamera(), m_anchorPoint, m_snapPos, NULL);
    bool ret = SubmitPaperLine(m_anchorPoint, m_snapPos, kSheetRockPattern, visibleSide == 0);
    if (ret == true)
    {
        m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveWallpaper;
        m_UndoRedoCommand.m_Price = calc_paper_price(m_patternSellList);
        GetRoomManager()->ComputeRooms();
        GetFixedWorld()->ComputeRooms(0);
        _globals.RecalcHouse();
        GetHouse()->ComputeAndStoreLotData();
    }
    return ret;
}

bool InteractorModule::WallPainter::SubmitPaperLine(const EVec2& v0,
                                                    const EVec2& v1,
                                                    WallPattern pattern,
                                                    int whichSide)
{
    CTilePt c0;
    CTilePt c1;
    WallPattern userBoughtPattern = (WallPattern)_globals.GetWallIndex(m_paperTileType);
    bool bBuyMode = (m_StateFlags & kStateFlagBuyMode) != 0;
    ConvertVertsToTiles(EVec3(v0), EVec3(v1), c0, c1);
    ForcePointDir(c0, c1);
    eCTilePtDir tileDir = CTilePt::GetTileDirection(c0, c1);
    if (tileDir == kNone)
    {
        return false;
    }
    TileWallsSegment theSeg = TileWalls::DirToWallSeg(tileDir);
    CTilePt inTile(c0);
    CTilePt endPoint(c1);
    DiagonalSideSelector side = kNotSpecified;
    EorGetAdjacentTile(theSeg, whichSide, side, inTile, endPoint);
    if ((m_StateFlags & kStateFlagBuyMode) && m_segmentsThatRemainToBeBuilt != -1 &&
        m_affectedWalls > m_segmentsThatRemainToBeBuilt && !_globals.Cheats.m_cheatEnableFreeItems)
    {
        return false;
    }
    if (m_segmentsThatRemainToBeBuilt != -1)
    {
        if (bBuyMode == true)
        {
            m_segmentsThatRemainToBeBuilt -= m_affectedWalls;
        }
    }
    cFixedWorld* gWorld = GetFixedWorld();
    int nwallsadded = 0;
    bool done = false;
    while (!done)
    {
        TileWalls theWalls = gWorld->GetWall(inTile);
        if (theWalls.HasWall(theSeg) && gWorld->MayEditTile(inTile))
        {
            WallPattern testPattern = theWalls.GetPattern(theSeg, kNotSpecified);
            if (bBuyMode)
            {
                if (testPattern != userBoughtPattern && testPattern != kSheetRockPattern)
                {
                    IncrementSellCountForPattern(testPattern, m_patternSellList);
                }
            }
            else if (testPattern != kSheetRockPattern)
            {
                IncrementSellCountForPattern(testPattern, m_patternSellList);
            }
            theWalls.SetPattern(pattern, theSeg, side);
            gWorld->SetWall(inTile, theWalls);
        }
        inTile = inTile + CTilePt::sDirections[tileDir];
        inTile.mLevel = 1;
        done = gWorld->OutOfBounds(inTile) || inTile == endPoint;
        nwallsadded++;
        if (nwallsadded >= gWorld->GetMaxSize())
        {
            break;
        }
    }
    GetHouse()->ComputeAndStoreLotData();
    return true;
}

int InteractorModule::WallPainter::GetShaderID() { return m_paperTileType->shaderID; }

void InteractorModule::WallPainter::SendBuildItemCountChangeEvent(int segementsLeft)
{
    CallbackData cbd;
    cbd.m_numChangeInNumSegments = segementsLeft;
    cbd.m_returnedSellList = m_patternSellList;
    cbd.m_IsArmed = false;
    if (IsAnchored() || IsRoomPreview())
    {
        cbd.m_IsArmed = true;
    }
    NotifyClient(InteractorModule::Interactor::CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED, cbd, m_params);
}

bool InteractorModule::WallPainter::GetIsAnchorDrawingOn() const { return m_IsAnchorDrawingOn; }

EVec3& InteractorModule::WallPainter::GetAnchorPos() { return m_anchorPoint; }

EVec3& InteractorModule::WallPainter::GetAnchorDrawPos() { return m_anchorPointDrawPos; }

float InteractorModule::WallPainter::GetPaperToolHeight() const { return m_paperToolHeight; }

float InteractorModule::WallPainter::GetWallHeight() const { return m_wallHeight; }

void InteractorModule::WallPainter::SaveInHoldPos(const EVec3& v)
{
    if (!(m_StateFlags & kStateFlagHoldPosSaved))
    {
        m_holdPos = v;
        m_StateFlags |= kStateFlagHoldPosSaved;
    }
}

void InteractorModule::WallPainter::RestoreFromHoldPos(EVec3& vToRestore)
{
    if (m_StateFlags & kStateFlagHoldPosSaved)
    {
        vToRestore = m_holdPos;
        m_StateFlags &= ~kStateFlagHoldPosSaved;
    }
    else
    {
        vToRestore = EVec3(0.0f);
    }
}

int InteractorModule::WallPainter::calc_paper_price(
    const eastl::vector<InteractorModule::PatternSellCount, eastl::allocator>&) const
{ return 0; }

bool InteractorModule::WallPainter::OnUndoButton()
{
    if (m_UndoRedoCommand.m_CommandID == kUndoRedoNone)
    {
        return false;
    }
    UndoRedoCommand command = m_UndoRedoCommand;
    m_UndoRedoCommand.Erase();
    switch (command.m_CommandID)
    {
        case kUndoRedoPaintWallpaper:
            UISimulatorSupport::play_sound(kSample_ui_money_up);
            m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveWallpaper;
            m_UndoRedoCommand.m_Price = command.m_Price;
            GetFixedWorld()->UndoWallChanges();
            SetSimulatorFunds(GetSimulatorFunds() + command.m_Price);
            break;
        case kUndoRedoRemoveWallpaper:
            UISimulatorSupport::play_sound(kSample_ui_money_down);
            m_UndoRedoCommand.m_CommandID = kUndoRedoPaintWallpaper;
            m_UndoRedoCommand.m_Price = command.m_Price;
            GetFixedWorld()->UndoWallChanges();
            SetSimulatorFunds(GetSimulatorFunds() - command.m_Price);
            break;
        default:
            return false;
    }
    UISimulatorSupport::play_sound(kSample_ui_cancel);
    CallbackData cbd;
    NotifyClient(InteractorModule::Interactor::CNS_EVENT_UNDO, cbd, m_params);
    return true;
}

int InteractorModule::WallPainter::CalculateAvailableItemCount(int priceperitem)
{
    int result;
    if (_globals.Cheats.m_cheatEnableFreeItems)
    {
        result = UNLIMITED_STOCK;
    }
    else
    {
        int funds = GetSimulatorFunds();
        if (priceperitem != 0)
        {
            result = funds / priceperitem;
        }
        else
        {
            result = UNLIMITED_STOCK;
        }
    }
    return result;
}
