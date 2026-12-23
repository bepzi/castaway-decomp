#include "target/game/interactor/floorpainter.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_vector.h"
#include "target/game/simulator/core/rooms.h"
#include <EASTL/algorithm.h>
#include "target/game/interactor/raymanipulator.h"
#include "target/game/interactor/blueprintmode.h"
#include "target/game/simulator/core/objectiterator.h"
#include "target/game/simulator/core/newarray2d.h"
#include "target/game/camera.h"
#include "target/game/cameramanager.h"
#include "target/game/simulator/core/world.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/global.h"
#include "target/game/interactor/interactorvisualizer.h"
#include "target/game/interactor/floortile.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactortypes.h"
#include "target/game/interactor/interactorresourceset.h"
#include "target/game/ifloor.h"
#include <limits.h>
#include "target/game/interactor/interactorutils.h"
#include "target/game/assets/samples.h"
#include "common/base/e_standard_macros.h"

const int InteractorModule::FloorPainter::UNLIMITED_STOCK = INT_MAX;

InteractorModule::FloorPainter::FloorPainterParams::FloorPainterParams()
{
    tileCount = 0;
    pInvStockChanges = NULL;
    bIsPlaceMode = false;
    floorData.floorTile = NULL;
    floorData.id = 0;
    type = InteractorModule::FLOOR_PAINTER;
}

int InteractorModule::FloorPainter::CalculateAvailableItemCount(int priceperitem)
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

InteractorModule::FloorPainter::FloorPainter()
    : m_StateFlags(0)
    , m_AnchorPos(0.0f)
    , m_previewSortPos(0.0f)
    , m_tilesAvailable(0)
    , m_removedTiles(NULL)
    , m_IsAnchorDrawingOn(true)
{ m_InvStockList.reserve(_globals.GetFloorSet().size()); }

InteractorModule::FloorPainter::~FloorPainter()
{
    if (GetFixedWorld())
    {
        GetFixedWorld()->DestroyFloorUndoBuffer();
    }
}

void InteractorModule::FloorPainter::OnCreate()
{
    InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this);
    m_extents.x = 1.0f;
    m_extents.y = 0.1f;

    int floorPatternCount = _globals.GetFloorSet().size();
    m_removedTiles = new int[floorPatternCount];
}

void InteractorModule::FloorPainter::OnDestroy()
{
    InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this);
    SAFE_DELETE_ARR(m_removedTiles);
}

void InteractorModule::FloorPainter::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    m_UndoRedoCommand.Erase();

    m_params = *(const FloorPainterParams*)pParams;
    if (!m_params.pInvStockChanges)
    {
        m_params.pInvStockChanges = &m_InvStockList;
    }

    InteractorInputManager::ButtonSemantic butSems[] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
        { ECTRL_CMD_CANCEL, InteractorInputManager::EICMD_CANCEL },
        { ECTRL_CMD_UNDO, InteractorInputManager::EICMD_UNDO },
        { ECTRL_CMD_CLONE, InteractorInputManager::EICMD_CLONE },
        { ECTRL_CMD_CURSOR_ROTATE_LEFT, InteractorInputManager::EICMD_CURSOR_ROTATE_CW },
        { ECTRL_CMD_CURSOR_ROTATE_RIGHT, InteractorInputManager::EICMD_CURSOR_ROTATE_CCW },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_ACCEPT_4 },
        { ECTRL_CMD_OPEN_XAM_REL, InteractorInputManager::EICMD_ACCEPT_3 },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, InteractorInputManager::EICMD_CURSOR_NAV_UP },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, InteractorInputManager::EICMD_CURSOR_NAV_DOWN },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, InteractorInputManager::EICMD_CURSOR_NAV_LEFT },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, InteractorInputManager::EICMD_CURSOR_NAV_RIGHT }
    };

    InteractorInputManager::StickSemantic stickSems[] = {
        { E_STICK_LEFT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CURSOR_TRANSLATE_X },
        { E_STICK_LEFT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y },
        { E_STICK_RIGHT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CAMERA_TRANSLATE_X },
        { E_STICK_RIGHT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y }
    };

    m_playerId = m_params.iPlayerID;
    InteractorManager::GetInputManager()->OpenSession(m_playerId, this, EAArrayCount(butSems), butSems,
                                                      EAArrayCount(stickSems), stickSems, "FloorPainter",
                                                      EController::kDefaultFilterPriority);
    SetCameraFilter(m_playerId);

    ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
    m_pos = pCamera->GetTarget();
    ClampPosToWorld(m_pos);
    pCamera->SetMode(ESimsCam::CAM_MODE_RAY_INTERACTOR);

    m_StickInputValueRead[kMoveStick] = EVec2(0.0f);
    m_StickInputValueRead[kCameraStick] = EVec2(0.0f);
    m_pCamera = NULL;

    m_tilesAvailable = m_params.tileCount;
    InteractorResourceSet* pResourceSet =
        InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
    if (!pResourceSet)
    {
        return;
    }

    pResourceSet->AddShader(m_params.floorData.floorTile->shaderID);
    m_StateFlags = 0;
    CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "FloorPainter::OnStart");

    if (m_blueprintMode)
    {
        CheckAndReapplyBlueprintMode();
    }

    SetBaseCursorState(CURTarget::kCursorState_Floor);
    _gd.m_pH2DTarget->TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::kTutorial_BuildBuyFloors,
                                              "intro_tool_floors_title", "intro_tool_floors", true, true, NULL);
}

void InteractorModule::FloorPainter::OnStop()
{
    cFixedWorld* world = GetFixedWorld();
    if (world)
    {
        world->DestroyFloorUndoBuffer();
    }

    if (m_blueprintMode)
    {
        SetBlueprintModeInteractorChanging();
    }

    ClearCameraFilter(m_playerId);
    InteractorManager::GetInputManager()->CloseSession(m_playerId);

    InteractorResourceSet* pResourceSet =
        InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
    if (!pResourceSet)
    {
        return;
    }

    pResourceSet->RemoveShader(m_params.floorData.floorTile->shaderID);
    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "FloorPainter::OnStop");
}

void InteractorModule::FloorPainter::UpdateStickState()
{
    if (0.0f != m_StickInputValueRead[kMoveStick].x || 0.0f != m_StickInputValueRead[kMoveStick].y)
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

void InteractorModule::FloorPainter::Update(float delta)
{
    if (GetIsBlueprintModeEnabled())
    {
        Interactor::Update(delta);
        UpdateStickState();

        if (m_pCamera)
        {
            if (fabsf(m_StickInputValueRead[kMoveStick].x) == kStickOneTile)
            {
                m_StickInputValueRead[kMoveStick].x = m_StickInputValueRead[kMoveStick].x / kStickOneTile;
            }
            if (fabsf(m_StickInputValueRead[kMoveStick].y) == kStickOneTile)
            {
                m_StickInputValueRead[kMoveStick].y = m_StickInputValueRead[kMoveStick].y / kStickOneTile;
            }

            if (m_StateFlags & kStateFlagStickMoveStarted)
            {
                MoveCursorOneTileAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                                         IM_SNAP_CENTER);
            }
            else
            {
                MoveCursorAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                                  m_pCamera->GetCursorSpeed());
            }

            SetCameraRotationPoint(m_pos);
            ClampPosToWorld(m_pos);
            SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CENTER);
        }
    }
    else
    {
        m_StateFlags &= ~(kStateFlagStickMoving | kStateFlagStickMoveStarted);
        RayManipulator::Update(delta);

        m_IsAnchorDrawingOn = CurrentHitPointisValid();
        ClampPosToWorld(m_pos);
        SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CENTER);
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

    if (m_params.pInvStockChanges)
    {
        m_params.pInvStockChanges->clear();
    }

    CURTarget::Instance()->SetCursorHighlight(!IsInInvalidState());

    if (IsInRemoveMode())
    {
        cFixedWorld* pWorld = GetFixedWorld();
        const FloorSet floorset = _globals.GetFloorSet();
        int floorsetsize = floorset.size();
        FloorPattern floorid;
        eastl::vector<int, eastl::allocator> floorpatterncounts;

        if (pWorld && IsInAnchorState())
        {
            floorpatterncounts.resize(floorset.size());
            int startX = 0;
            int startY = 0;
            int endX = 0;
            int endY = 0;
            GetSelectedRectPoints(startX, startY, endX, endY);

            CTilePt ctpt;
            for (int x = startX; x <= endX; x++)
            {
                for (int y = startY; y <= endY; y++)
                {
                    ctpt.Set(x, y, 1);
                    floorid = pWorld->GetFloor(ctpt);
                    if (floorid < floorsetsize && floorset[floorid] && floorset[floorid]->displayInCatalog)
                    {
                        floorpatterncounts[floorid]++;
                    }
                }
            }
        }
        else if (IsInFillState())
        {
            floorpatterncounts.resize(floorset.size());
            int x = m_snapPos.y;
            int y = m_snapPos.x;
            CTilePt ctpt(x, y, 1);

            unsigned short roomID = GetFixedWorld()->GetRoom(ctpt);
            RoomManager* pRoomman = GetRoomManager();
            Room* pRoom = pRoomman ? pRoomman->GetRoom(roomID) : NULL;

            if (pRoom && roomID != Room::kOutsideRoomID)
            {
                const eastl::vector<CTilePt, eastl::allocator>& tiles = pRoom->GetTileList();
                for (const CTilePt* it = tiles.begin(); it != tiles.end(); it++)
                {
                    floorid = pWorld->GetFloor(*it);
                    if (floorid < floorsetsize && floorset[floorid] && floorset[floorid]->displayInCatalog)
                    {
                        floorpatterncounts[floorid]++;
                    }
                }
            }
        }

        int totalcount = 0;
        floorsetsize = floorpatterncounts.size();
        for (size_t index = 0; index < floorsetsize; index++)
        {
            size_t floorpatterncount = floorpatterncounts[index];
            InvStock invstock;
            invstock.count = floorpatterncount;
            if (floorpatterncount)
            {
                invstock.guid = index;
                totalcount += floorpatterncount;
                m_InvStockList.push_back(invstock);
            }
        }

        SendBuildItemCountChangeEvent(totalcount);
    }
    else
    {
        int tilesSelected = 0;
        if (CurrentSelectionIsValid(tilesSelected))
        {
            m_StateFlags &= ~kStateFlagInvalid;
        }
        else
        {
            m_StateFlags |= kStateFlagInvalid;
        }

        SendBuildItemCountChangeEvent(tilesSelected);
    }
}

void InteractorModule::FloorPainter::SendBuildItemCountChangeEvent(int tilesLeft)
{
    CallbackData cbd;
    cbd.m_IsRemoveMode = IsInRemoveMode();
    cbd.m_IsArmed = IsArmed();
    cbd.m_TileCount = tilesLeft;
    cbd.m_pInvStockList = m_params.pInvStockChanges;
    NotifyClient(InteractorModule::Interactor::CNS_EVENT_AVAILABLE_BUILD_ITEM_COUNT_CHANGED, cbd, m_params);
}

void InteractorModule::FloorPainter::SendSuccessEvent(int tilecount)
{
    CallbackData cbd;
    cbd.m_IsRemoveMode = IsInRemoveMode();
    cbd.m_IsArmed = false;
    cbd.m_TileCount = tilecount;
    cbd.m_pInvStockList = m_params.pInvStockChanges;
    NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS, cbd, m_params);
}

inline bool InteractorModule::FloorPainter::IsInRemoveMode()
{
    if (m_params.bIsPlaceMode)
    {
        return false;
    }
    return true;
}

inline bool InteractorModule::FloorPainter::IsArmed() { return m_StateFlags & (kStateFlagAnchor | kStateFlagFill); }

void InteractorModule::FloorPainter::HandleActionCmdInRemoveMode()
{
    E_ASSERT(IsInRemoveMode());
    if (IsInFreeState())
    {
        m_StateFlags |= kStateFlagAnchor | kStateFlagRemove;
        m_AnchorPos = m_snapPos;
        UISimulatorSupport::play_sound(kSample_ui_select);
    }
    else if (IsInAnchorState())
    {
        if (IsInInvalidState())
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        m_StateFlags |= kStateFlagCommitting;
        int floorPatternCount = _globals.GetFloorSet().size();
        memset(m_removedTiles, 0, floorPatternCount * sizeof(*m_removedTiles));

        if (m_params.pInvStockChanges)
        {
            m_params.pInvStockChanges->clear();
        }

        if (RemoveFloor(m_removedTiles))
        {
            m_StateFlags = 0;
            UpdateStockChanges(m_removedTiles, floorPatternCount);
            SendSuccessEvent(0);
        }
    }
    else if (IsInFillState())
    {
        if (m_params.pInvStockChanges)
        {
            m_params.pInvStockChanges->clear();
        }

        if (IsInInvalidState())
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        m_StateFlags |= kStateFlagCommitting;
        int floorPatternCount = _globals.GetFloorSet().size();
        memset(m_removedTiles, 0, floorPatternCount * sizeof(*m_removedTiles));

        if (RemoveRoom(m_removedTiles))
        {
            m_StateFlags = 0;
            UpdateStockChanges(m_removedTiles, floorPatternCount);
            SendSuccessEvent(0);
        }
    }
}

void InteractorModule::FloorPainter::UpdateStockChanges(int* floorList, int floorPatternCount)
{
    E_ASSERT(floorPatternCount == _globals.GetFloorSet().size());

    InvStock floorPack;
    for (int i = 0; i < floorPatternCount; i++)
    {
        if (floorList[i] <= 0)
        {
            continue;
        }

        floorPack.guid = i;
        floorPack.count = floorList[i];
        if (m_params.pInvStockChanges)
        {
            m_params.pInvStockChanges->push_back(floorPack);
        }
    }
}

inline bool InteractorModule::FloorPainter::IsInPlaceMode() { return m_params.bIsPlaceMode; }

void InteractorModule::FloorPainter::HandleActionCmdInPlaceMode()
{
    E_ASSERT(IsInPlaceMode());
    if (IsInFreeState())
    {
        m_StateFlags |= kStateFlagAnchor | kStateFlagBuild;
        m_AnchorPos = m_snapPos;
        UISimulatorSupport::play_sound(kSample_ui_select);
    }
    else if (IsInFillState())
    {
        if (IsInInvalidState())
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        m_StateFlags |= kStateFlagCommitting;
        int floorPatternCount = _globals.GetFloorSet().size();
        memset(m_removedTiles, 0, floorPatternCount * sizeof(*m_removedTiles));

        int floorsPainted = PaintRoom(m_removedTiles);
        if (floorsPainted > 0)
        {
            UpdateStockChanges(m_removedTiles, floorPatternCount);
            SendSuccessEvent(floorsPainted);
        }

        m_tilesAvailable -= floorsPainted;
        m_StateFlags = 0;
    }
    else if (IsInAnchorState())
    {
        if (IsInInvalidState())
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        m_StateFlags |= kStateFlagCommitting;
        int floorPatternCount = _globals.GetFloorSet().size();
        memset(m_removedTiles, 0, floorPatternCount * sizeof(*m_removedTiles));

        int floorsPainted = PaintFloor(m_removedTiles);
        if (floorsPainted > 0)
        {
            UpdateStockChanges(m_removedTiles, floorPatternCount);
            SendSuccessEvent(floorsPainted);
        }

        m_tilesAvailable -= floorsPainted;
        m_StateFlags = 0;
    }
}

void InteractorModule::FloorPainter::OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd,
                                                      float value)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            if (IsInRemoveMode())
            {
                HandleActionCmdInRemoveMode();
                break;
            }

            E_ASSERT(IsInPlaceMode());
            HandleActionCmdInPlaceMode();
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_2:
            if (IsInRemoveMode() && IsInFreeState())
            {
                InvStock stock;
                const FloorSet& floorSet = _globals.GetFloorSet();
                stock.count = m_tilesAvailable - m_params.tileCount;
                stock.guid = m_params.floorData.id;

                if (m_params.pInvStockChanges)
                {
                    m_params.pInvStockChanges->push_back(stock);
                }

                SwapTools();
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            m_blueprintMode = !m_blueprintMode;
            UISimulatorSupport::play_sound(kSample_ui_mode_change);
            break;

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

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_4:
            if (IsInFreeState())
            {
                E_ASSERT(!IsInAnchorState());
                m_StateFlags |= kStateFlagFill;
                m_StateFlags |= IsInPlaceMode() ? kStateFlagBuild : kStateFlagRemove;
                m_AnchorPos = m_snapPos;
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_CANCEL:
            if (IsInFreeState())
            {
                OnCommandPressed(InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL, 0.0f);
            }
            else if (IsInAnchorState())
            {
                UISimulatorSupport::play_sound(kSample_ui_cancel);
                m_StateFlags = 0;
                if (m_params.pInvStockChanges)
                {
                    m_params.pInvStockChanges->clear();
                }
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_UNDO:
            OnUndoButton();
            break;

        case InteractorModule::InteractorInputManager::EICMD_CLONE:
            if (!IsInAnchorState() && !IsInFillState())
            {
                CTilePt ctpt(m_snapPos.y, m_snapPos.x, 0);
                TileWalls wall = GetFixedWorld()->GetWall(ctpt);
                if (wall.HasDiagonal())
                {
                    UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
                    return;
                }

                int floorpattern = GetFixedWorld()->GetFloor(ctpt);
                if (floorpattern >= _globals.GetFloorSet().size())
                {
                    return;
                }

                FloorTile* pFloorTile = _globals.GetFloorSet()[floorpattern];
                if (!pFloorTile)
                {
                    return;
                }
                if (!pFloorTile->displayInCatalog)
                {
                    UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
                    return;
                }

                InteractorResourceSet* pResourceSet =
                    InteractorManager::GetSingleton()->GetVisualizer()->GetInteractorResourceSet(this);
                pResourceSet->RemoveShader(m_params.floorData.floorTile->shaderID);

                m_params.floorData.id = floorpattern;
                m_params.floorData.floorTile = pFloorTile;
                m_params.tileCount = CalculateAvailableItemCount(pFloorTile->cost);
                m_params.bIsPlaceMode = true;

                pResourceSet->AddShader(m_params.floorData.floorTile->shaderID);
                UISimulatorSupport::play_sound(kSample_ui_clone);

                CallbackData cbd;
                cbd.m_pFloorData = &m_params.floorData;
                NotifyClient(InteractorModule::Interactor::CNS_EVENT_EYEDROPPER_ACTIVATED, cbd, m_params);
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
            if ((m_StateFlags & kStateFlagAnchor) || (m_StateFlags & kStateFlagFill) || IsInRemoveMode())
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
            if ((m_StateFlags & kStateFlagAnchor) || (m_StateFlags & kStateFlagFill))
            {
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
            else
            {
                CallbackData cbd;
                NotifyClient(InteractorModule::Interactor::CNS_EXIT_TOOL, cbd, m_params);
            }
            break;
    }
}

void InteractorModule::FloorPainter::OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd,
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
    }
}

void InteractorModule::FloorPainter::OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd)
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
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_4:
            if (IsInFillState())
            {
                m_StateFlags = 0;
                if (m_params.pInvStockChanges)
                {
                    m_params.pInvStockChanges->clear();
                }
            }
            break;
    }
}

void InteractorModule::FloorPainter::OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd,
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
    }
}

void InteractorModule::FloorPainter::PreDraw(InteractorModule::InteractorVisualizer& visualizer)
{ visualizer.PreDraw(*this); }

void InteractorModule::FloorPainter::Draw(InteractorModule::InteractorVisualizer& visualizer)
{ visualizer.Draw(*this); }

bool InteractorModule::FloorPainter::IsValidFloorPlacement(const CTilePt& point, FloorPattern floorpat)
{
    unsigned char floorFlags = GetFixedWorld()->GetFlags(point);
    bool ok = (floorFlags & kTileFlagBuildable) == kTileFlagBuildable && !(floorFlags & kTileFlagNotEditable);
    if (!ok)
    {
        return false;
    }

    if (floorpat == kNoFloor)
    {
        return true;
    }

    for (ObjectIterator i(point, ObjectIterator::kAll); !i.finished(); ++i)
    {
        cXObject* thisobj = *i;
        E_ASSERT(thisobj);
        int pflags = thisobj->GetData(cXObject::kObjDataPlacementFlags);
        if (!(pflags & kPlacementFlagAllowOnFloor))
        {
            return false;
        }
    }

    return true;
}

bool InteractorModule::FloorPainter::SetFloorTile(CTilePt* pCTilePt,
                                                  FloorPattern floorTileId,
                                                  int* replacedFloorPatternCounts)
{
    bool tileWasReplaced = false;
    if (IsValidFloorPlacement(*pCTilePt, floorTileId))
    {
        cFixedWorld& world = *GetFixedWorld();
        TileWalls wall = world.GetWall(*pCTilePt);
        if (!wall.HasDiagonal())
        {
            FloorPattern pat = world.SetFloor(*pCTilePt, floorTileId);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    replacedFloorPatternCounts[pat]++;
                }
                tileWasReplaced = true;
            }
        }
        else
        {
            DiagonalSideSelector A;
            DiagonalSideSelector B;
            if (wall.HasWall(kVertDiag))
            {
                A = kLeft;
                B = kRight;
            }
            else
            {
                E_ASSERT(wall.HasWall(kHorizDiag));
                A = kTop;
                B = kBottom;
            }

            FloorPattern pat = wall.SetFloorValue(floorTileId, B);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    replacedFloorPatternCounts[pat]++;
                }
                tileWasReplaced = true;
            }

            pat = wall.SetFloorValue(floorTileId, A);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    replacedFloorPatternCounts[pat]++;
                }
                tileWasReplaced = true;
            }

            world.SetWall(*pCTilePt, wall);
            world.SetFloor(*pCTilePt, kDummyFloor);
        }
    }

    return tileWasReplaced;
}

bool InteractorModule::FloorPainter::SetFloorTile(const CTilePt& cTilePt,
                                                  FloorPattern floorTileId,
                                                  Room* pRoom,
                                                  int* pReplacedFloorPatternCounts)
{
    if (!IsValidFloorPlacement(cTilePt, floorTileId))
    {
        return false;
    }

    bool bTileWasReplaced = false;
    TileWalls walls = GetFixedWorld()->GetWall(cTilePt);
    if (!walls.HasDiagonal())
    {
        FloorPattern pat = GetFixedWorld()->SetFloor(cTilePt, floorTileId);
        if (pat != floorTileId)
        {
            if (pat != kNoFloor)
            {
                pReplacedFloorPatternCounts[pat]++;
            }
            bTileWasReplaced = true;
        }
    }
    else
    {
        DiagonalSideSelector A = kNotSpecified;
        DiagonalSideSelector B = kNotSpecified;
        CheckDiagForRoomContainment(pRoom, cTilePt, walls, A, B);

        if (A == kNotSpecified)
        {
            FloorPattern pat = walls.SetFloorValue(floorTileId, B);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    pReplacedFloorPatternCounts[pat]++;
                }
                bTileWasReplaced = true;
            }
        }
        else if (B == kNotSpecified)
        {
            FloorPattern pat = walls.SetFloorValue(floorTileId, A);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    pReplacedFloorPatternCounts[pat]++;
                }
                bTileWasReplaced = true;
            }
        }
        else
        {
            FloorPattern pat = walls.SetFloorValue(floorTileId, B);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    pReplacedFloorPatternCounts[pat]++;
                }
                bTileWasReplaced = true;
            }

            pat = walls.SetFloorValue(floorTileId, A);
            if (pat != floorTileId)
            {
                if (pat != kNoFloor)
                {
                    pReplacedFloorPatternCounts[pat]++;
                }
                bTileWasReplaced = true;
            }
        }

        GetFixedWorld()->SetWall(cTilePt, walls);
        GetFixedWorld()->SetFloor(cTilePt, kDummyFloor);
    }

    return bTileWasReplaced;
}

void InteractorModule::FloorPainter::RemoveFloorTile(CTilePt* pCTilePt, int* floorPatternCounts)
{
    if (!IsValidFloorPlacement(*pCTilePt, kNoFloor))
    {
        return;
    }

    cFixedWorld& world = *GetFixedWorld();
    TileWalls wall = world.GetWall(*pCTilePt);
    FloorPattern floorPat;
    if (!wall.HasDiagonal())
    {
        floorPat = world.GetFloor(*pCTilePt);
        const FloorSet floorSet = _globals.GetFloorSet();
        if (floorSet[floorPat]->displayInCatalog)
        {
            floorPatternCounts[floorPat]++;
            world.SetFloor(*pCTilePt, kNoFloor);
        }
    }
    else
    {
        DiagonalSideSelector A;
        DiagonalSideSelector B;
        if (wall.HasWall(kVertDiag))
        {
            A = kLeft;
            B = kRight;
        }
        else
        {
            E_ASSERT(wall.HasWall(kHorizDiag));
            A = kTop;
            B = kBottom;
        }

        bool resetFloor = false;
        const FloorSet floorSet = _globals.GetFloorSet();

        floorPat = wall.GetFloorValue(B);
        if (floorSet[floorPat]->displayInCatalog)
        {
            floorPatternCounts[floorPat]++;
            wall.SetFloorValue(kNoFloor, B);
            resetFloor = true;
        }

        floorPat = wall.GetFloorValue(A);
        if (floorSet[floorPat]->displayInCatalog)
        {
            floorPatternCounts[floorPat]++;
            wall.SetFloorValue(kNoFloor, A);
            resetFloor = true;
        }

        if (resetFloor)
        {
            world.SetWall(*pCTilePt, wall);
            world.SetFloor(*pCTilePt, kDummyFloor);
        }
    }
}

void InteractorModule::FloorPainter::GetSelectedRectPoints(int& a, int& b, int& c, int& d)
{
    a = m_snapPos.y < m_AnchorPos.y ? m_snapPos.y : m_AnchorPos.y;
    b = m_snapPos.x < m_AnchorPos.x ? m_snapPos.x : m_AnchorPos.x;
    c = m_snapPos.y > m_AnchorPos.y ? m_snapPos.y : m_AnchorPos.y;
    d = m_snapPos.x > m_AnchorPos.x ? m_snapPos.x : m_AnchorPos.x;
}

int InteractorModule::FloorPainter::PaintFloor(int* replacedFloorPatternCounts)
{
    m_UndoRedoCommand.Erase();
    GetFixedWorld()->PrepareFloorUndoBuffer();

    int startX, startY, endX, endY;
    GetSelectedRectPoints(startX, startY, endX, endY);

    CTilePt ctpt;
    int tileCount = 0;
    FloorPattern floorTileId = (FloorPattern)m_params.floorData.id;

    for (int x = startX; x <= endX; x++)
    {
        for (int y = startY; y <= endY; y++)
        {
            ctpt.Set(x, y, 1);
            if (SetFloorTile(&ctpt, floorTileId, replacedFloorPatternCounts))
            {
                tileCount++;
            }
        }
    }

    if (EIFloor::TestCreateFloors())
    {
        GetFixedWorld()->CommitFloorChanges();

        int price = 0;
        if (m_params.floorData.floorTile)
        {
            price = tileCount * m_params.floorData.floorTile->cost;
        }

        m_UndoRedoCommand.m_Price = price;
        m_UndoRedoCommand.m_CommandID = kUndoRedoPaintFloor;
    }
    else
    {
        GetFixedWorld()->UndoFloorChanges();
        UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
        tileCount = 0;
    }

    return tileCount;
}

bool InteractorModule::FloorPainter::RemoveFloor(int* floorPatternCounts)
{
    m_UndoRedoCommand.Erase();
    GetFixedWorld()->PrepareFloorUndoBuffer();

    int startX, startY, endX, endY;
    GetSelectedRectPoints(startX, startY, endX, endY);

    CTilePt ctpt;
    for (int x = startX; x <= endX; x++)
    {
        for (int y = startY; y <= endY; y++)
        {
            ctpt.Set(x, y, 1);
            RemoveFloorTile(&ctpt, floorPatternCounts);
        }
    }

    if (EIFloor::TestCreateFloors())
    {
        if (m_params.floorData.id != kNoFloor)
        {
            UISimulatorSupport::play_sound(kSample_ui_place_object);
        }
        else
        {
            UISimulatorSupport::play_sound(kSample_ui_grab);
        }

        GetFixedWorld()->CommitFloorChanges();

        int price = 0;
        const FloorSet floorset = _globals.GetFloorSet();
        int count = floorset.size();
        for (int index = 0; index < count; index++)
        {
            FloorTile* pFloorTile = floorset[index];
            if (pFloorTile)
            {
                price += floorPatternCounts[index] * pFloorTile->cost;
            }
        }

        m_UndoRedoCommand.m_Price = price;
        m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveFloor;
    }
    else
    {
        GetFixedWorld()->UndoFloorChanges();
        UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
        return false;
    }

    return true;
}

int InteractorModule::FloorPainter::PaintRoom(int* pReplacedFloorPatternCounts)
{
    int x = m_snapPos.y;
    int y = m_snapPos.x;
    CTilePt ctpt(x, y, 1);

    unsigned short roomID = GetFixedWorld()->GetRoom(ctpt);
    RoomManager* pRoomman = GetRoomManager();
    Room* pRoom = pRoomman ? pRoomman->GetRoom(roomID) : NULL;

    int tileCount = 0;
    int tilesNotPlaced = 0;
    if (pRoom && roomID != Room::kOutsideRoomID)
    {
        const eastl::vector<CTilePt, eastl::allocator>& tiles = pRoom->GetTileList();
        FloorPattern floorTileId = (FloorPattern)m_params.floorData.id;
        if (!tiles.empty())
        {
            GetFixedWorld()->PrepareFloorUndoBuffer();
            for (const CTilePt* it = tiles.begin(); it != tiles.end(); it++)
            {
                if (!SetFloorTile(*it, floorTileId, pRoom, pReplacedFloorPatternCounts))
                {
                    tilesNotPlaced++;
                }
            }

            if (EIFloor::TestCreateFloors())
            {
                if (floorTileId != kNoFloor)
                {
                    UISimulatorSupport::play_sound(kSample_ui_place_object);
                }
                else
                {
                    UISimulatorSupport::play_sound(kSample_ui_grab);
                }

                GetFixedWorld()->CommitFloorChanges();
                tileCount = tiles.size();

                int price = 0;
                if (m_params.floorData.floorTile)
                {
                    price = (tileCount - tilesNotPlaced) * m_params.floorData.floorTile->cost;
                }

                m_UndoRedoCommand.m_CommandID = kUndoRedoPaintFloor;
                m_UndoRedoCommand.m_Price = price;
            }
            else
            {
                GetFixedWorld()->UndoFloorChanges();
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
        }
    }

    // POTENTIAL RETAIL BUG: negative if TestCreateFloors failed
    return tileCount - tilesNotPlaced;
}

bool InteractorModule::FloorPainter::RemoveRoom(int* replacedFloorPatternCounts)
{
    int x = m_snapPos.y;
    int y = m_snapPos.x;
    CTilePt ctpt(x, y, 1);

    unsigned short roomID = GetFixedWorld()->GetRoom(ctpt);
    RoomManager* pRoomman = GetRoomManager();
    Room* pRoom = pRoomman ? pRoomman->GetRoom(roomID) : NULL;

    if (pRoom && roomID != Room::kOutsideRoomID)
    {
        const eastl::vector<CTilePt, eastl::allocator>& tiles = pRoom->GetTileList();
        FloorPattern floorTileId = (FloorPattern)m_params.floorData.id;
        if (!tiles.empty())
        {
            GetFixedWorld()->PrepareFloorUndoBuffer();
            CTilePt tile;
            for (const CTilePt* it = tiles.begin(); it != tiles.end(); it++)
            {
                tile = *it;
                RemoveFloorTile(&tile, replacedFloorPatternCounts);
            }

            if (EIFloor::TestCreateFloors())
            {
                if (floorTileId != kNoFloor)
                {
                    UISimulatorSupport::play_sound(kSample_ui_place_object);
                }
                else
                {
                    UISimulatorSupport::play_sound(kSample_ui_grab);
                }

                GetFixedWorld()->CommitFloorChanges();

                int price = 0;
                const FloorSet floorset = _globals.GetFloorSet();
                int count = floorset.size();
                for (int index = 0; index < count; index++)
                {
                    FloorTile* pFloorTile = floorset[index];
                    if (pFloorTile)
                    {
                        price += replacedFloorPatternCounts[index] * pFloorTile->cost;
                    }
                }

                m_UndoRedoCommand.m_Price = price;
                m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveFloor;
            }
            else
            {
                GetFixedWorld()->UndoFloorChanges();
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
                return false;
            }
        }
    }

    return true;
}

void InteractorModule::FloorPainter::CheckDiagForRoomContainment(Room* pRoom,
                                                                 const CTilePt& cTilePt,
                                                                 TileWalls& walls,
                                                                 DiagonalSideSelector& A,
                                                                 DiagonalSideSelector& B)
{
    A = kNotSpecified;
    B = kNotSpecified;
    if (!walls.HasDiagonal())
    {
        return;
    }

    bool leftIn = pRoom->IsTileInRoom(CTilePt(cTilePt.GetX() - 1, cTilePt.GetY(), 1));
    bool rightIn = pRoom->IsTileInRoom(CTilePt(cTilePt.GetX() + 1, cTilePt.GetY(), 1));

    if (leftIn)
    {
        if (walls.HasWall(kHorizDiag))
        {
            A = kTop;
        }
        else
        {
            A = kLeft;
        }
    }

    if (rightIn)
    {
        if (walls.HasWall(kHorizDiag))
        {
            B = kBottom;
        }
        else
        {
            B = kRight;
        }
    }
}

void InteractorModule::FloorPainter::SwapTools()
{
    CallbackData cbd;
    cbd.m_IsRemoveMode = IsInRemoveMode();
    cbd.m_pInvStockList = m_params.pInvStockChanges;
    NotifyClient(InteractorModule::Interactor::CNS_SESSION_SWAP_TOOLS, cbd, m_params);
    UISimulatorSupport::play_sound(kSample_ui_browse);
}

bool InteractorModule::FloorPainter::CurrentSelectionIsValid(int& tilesSelected)
{
    tilesSelected = 0;
    if (IsInAnchorState())
    {
        int startX, startY, endX, endY;
        GetSelectedRectPoints(startX, startY, endX, endY);

        CTilePt ctpt;
        int tileCount = 0;
        FloorPattern floorTileId = (FloorPattern)m_params.floorData.id;
        cFixedWorld& world = *GetFixedWorld();
        FloorPattern pat;

        for (int x = startX; x <= endX; x++)
        {
            for (int y = startY; y <= endY; y++)
            {
                ctpt.Set(x, y, 1);
                pat = world.GetFloor(ctpt);
                if (IsValidFloorPlacement(ctpt, pat) && pat != floorTileId)
                {
                    tileCount++;
                }
            }
        }

        tilesSelected = tileCount;
        return IsInPlaceMode() ? tileCount <= m_tilesAvailable && tileCount != 0 : tileCount > 0;
    }

    if (IsInFillState())
    {
        CTilePt ctpt(m_snapPos.y, m_snapPos.x, 1);
        unsigned short roomID = GetFixedWorld()->GetRoom(ctpt);
        RoomManager* pRoomman = GetRoomManager();
        Room* pRoom = pRoomman ? pRoomman->GetRoom(roomID) : NULL;

        int tileCount = 0;
        if (pRoom && roomID != Room::kOutsideRoomID)
        {
            const eastl::vector<CTilePt, eastl::allocator>& tiles = pRoom->GetTileList();
            FloorPattern floorTileId = (FloorPattern)m_params.floorData.id;
            if (!tiles.empty())
            {
                cFixedWorld& world = *GetFixedWorld();
                FloorPattern pat;
                for (const CTilePt* it = tiles.begin(); it != tiles.end(); it++)
                {
                    pat = world.GetFloor(*it);
                    // POTENTIAL RETAIL BUG: should check *it
                    if (IsValidFloorPlacement(ctpt, pat) && pat != floorTileId)
                    {
                        tileCount++;
                    }
                }
            }
        }

        tilesSelected = tileCount;
        return IsInPlaceMode() ? tileCount <= m_tilesAvailable : tileCount > 0;
    }

    return true;
}

bool InteractorModule::FloorPainter::GetIsAnchorDrawingOn() const { return m_IsAnchorDrawingOn; }

bool InteractorModule::FloorPainter::OnUndoButton()
{
    if (m_UndoRedoCommand.m_CommandID == kUndoRedoNone)
    {
        return false;
    }

    UndoRedoCommand command = m_UndoRedoCommand;
    m_UndoRedoCommand.Erase();

    switch (command.m_CommandID)
    {
        case kUndoRedoPaintFloor:
            m_UndoRedoCommand.m_CommandID = kUndoRedoRemoveFloor;
            m_UndoRedoCommand.m_Price = command.m_Price;
            GetFixedWorld()->UndoFloorChanges();
            GetFixedWorld()->CommitFloorChanges();
            SetSimulatorFunds(GetSimulatorFunds() + command.m_Price);
            UISimulatorSupport::play_sound(kSample_ui_sell_item);
            break;
        case kUndoRedoRemoveFloor:
            m_UndoRedoCommand.m_CommandID = kUndoRedoPaintFloor;
            m_UndoRedoCommand.m_Price = command.m_Price;
            GetFixedWorld()->UndoFloorChanges();
            GetFixedWorld()->CommitFloorChanges();
            SetSimulatorFunds(GetSimulatorFunds() - command.m_Price);
            UISimulatorSupport::play_sound(kSample_ui_place_floor);
            break;
    }

    UISimulatorSupport::play_sound(kSample_ui_cancel);

    CallbackData cbd;
    NotifyClient(InteractorModule::Interactor::CNS_EVENT_UNDO, cbd, m_params);
    return true;
}
