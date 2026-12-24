#include "target/game/interactor/objectmanipulator.h"
#include "common/base/core/e_debug.h"
#include "target/game/interactor/blueprintgrid.h"
#include "target/game/interactor/interactor.h"
#include "interactorvisualizer.h"
#include "interactormanager.h"
#include "interactorinputmanager.h"
#include "blueprintmode.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/inventory.h"
#include "target/game/simulator/qdata/resdata.h"
#include <float.h>
#include "target/game/ui/targets/uisimulatorsupport.h"
#include "target/game/assets/samples.h"

InteractorModule::UndoRedoCommand InteractorModule::ObjectManipulator::m_UndoRedoCommand;

namespace InteractorModule
{
    bool is_object_cloneable(cXObject* pObject)
    {
        if (!pObject)
        {
            return false;
        }

        signed short mvflags = pObject->GetData(cXObject::kObjDataMovementFlags);
        return (mvflags & kMovementFlagNotCloneable) == 0;
    }
} // namespace InteractorModule

void InteractorModule::PlacementObject::ClearDrawOverride()
{
    m_bDrawOverrideFlag = false;
    // POTENTIAL RETAIL BUG: -1000 is taken as a direction
    m_bOverrideLocation = FTilePt(-1000);
}

bool InteractorModule::PlacementObject::GetDrawOverrideFlag() { return m_bDrawOverrideFlag; }

FTilePt& InteractorModule::PlacementObject::GetOverrideLocation() { return m_bOverrideLocation; }

cXObject* InteractorModule::PlacementObject::GetObjectInHand() { return m_ObjInHand; }

bool InteractorModule::PlacementObject::ObjectIsInHand() { return m_ObjInHand != NULL; }

cXMTObject* InteractorModule::PlacementObject::GetGridObject() { return m_pGridObjLead; }

void InteractorModule::PlacementObject::GetOriginalPos(FTilePt& pos) const { pos = m_originalPos; }

signed short InteractorModule::PlacementObject::GetOriginalDir() const { return m_originalDir; }

InteractorModule::ObjectManipulator::ObjectManipulatorParams::ObjectManipulatorParams()
{
    m_pFireMarshall = NULL;
    m_IsInventoryMode = false;
}

InteractorModule::ObjectManipulator::ObjectManipulator()
    : m_gravityWell(0.0f)
    , m_gravityWellDist2(kMaxGravityWellDist2)
    , m_IsCursorModelEnabled(true)
    , m_GrabOffset(0.0f)
    , m_UseOffsetGrabMath(true)
    , m_RefocusingOnSelectedObject(false)
    , m_RefocusSafeFramesCountdown(0)
    , m_OldSnapPosTile(-1, -1)
    , m_bJustPickedUpObject(false)
    , m_bMoveEnabled(true)
{ m_UndoRedoCommand.Erase(); }

InteractorModule::ObjectManipulator::~ObjectManipulator() {}

void InteractorModule::ObjectManipulator::OnCreate()
{ InteractorManager::GetSingleton()->GetVisualizer()->CreateResources(*this); }

void InteractorModule::ObjectManipulator::OnDestroy()
{ InteractorManager::GetSingleton()->GetVisualizer()->DestroyResources(*this); }

void InteractorModule::ObjectManipulator::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    m_playerId = pParams->iPlayerID;
    m_IsInventoryMode = ((const ObjectManipulatorParams*)pParams)->m_IsInventoryMode;
    m_OldSnapPosTile.Set(-1, -1);

    InteractorInputManager::ButtonSemantic butSems[] = {
        { ECTRL_CMD_SELECT, InteractorInputManager::EICMD_ACCEPT_1 },
#if defined(EA_PLATFORM_REVOLUTION)
        { ECTRL_CMD_PAUSE, InteractorInputManager::EICMD_ACCEPT_2 },
        { ECTRL_CMD_CANCEL, InteractorInputManager::EICMD_CANCEL },
        { ECTRL_CMD_VIEW_ACTION_TEXT, InteractorInputManager::EICMD_ACCEPT_3 },
        { ECTRL_CMD_CENTER_CAMERA, InteractorInputManager::EICMD_CURSOR_ROTATE_CW },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_SHOW_CATALOG },
        { ECTRL_CMD_CONTROLLER_CURSOR_X, InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X },
        { ECTRL_CMD_CONTROLLER_CURSOR_Y, InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y }
#else
        { ECTRL_ADD_ITEM_TO_INVENTORY, InteractorInputManager::EICMD_ACCEPT_2 },
        { ECTRL_CMD_CANCEL, InteractorInputManager::EICMD_CANCEL },
        { ECTRL_CMD_UNDO, InteractorInputManager::EICMD_UNDO },
        { ECTRL_CMD_CLONE, InteractorInputManager::EICMD_CLONE },
        { ECTRL_CMD_CURSOR_ROTATE_LEFT, InteractorInputManager::EICMD_CURSOR_ROTATE_CW },
        { ECTRL_CMD_CURSOR_ROTATE_RIGHT, InteractorInputManager::EICMD_CURSOR_ROTATE_CCW },
        { ECTRL_CMD_OPEN_XAM_REL, InteractorInputManager::EICMD_ACCEPT_3 },
        { ECTRL_CMD_CURSOR_ROOM_PREVIEW, InteractorInputManager::EICMD_SHOW_CATALOG },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_UP, InteractorInputManager::EICMD_CURSOR_NAV_UP },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_DOWN, InteractorInputManager::EICMD_CURSOR_NAV_DOWN },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_LEFT, InteractorInputManager::EICMD_CURSOR_NAV_LEFT },
        { ECTRL_CMD_DPAD_ONLY_NAVIGATE_RIGHT, InteractorInputManager::EICMD_CURSOR_NAV_RIGHT }
#endif
    };

    InteractorInputManager::StickSemantic stickSems[] = {
        { E_STICK_LEFT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CURSOR_TRANSLATE_X },
        { E_STICK_LEFT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y },
        { E_STICK_RIGHT, E_STICK_AXIS_X, InteractorInputManager::EICMD_CAMERA_TRANSLATE_X },
        { E_STICK_RIGHT, E_STICK_AXIS_Y, InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y }
    };

    InteractorManager::GetInputManager()->OpenSession(pParams->iPlayerID, this, EAArrayCount(butSems), butSems,
                                                      EAArrayCount(stickSems), stickSems, m_szControllerFilterDebugName,
                                                      EController::kDefaultFilterPriority);
    SetCameraFilter(m_playerId);

    m_extents.x = 1.0f;
    m_extents.y = 1.0f;

    if (m_CURRefID == 0)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "ObjectManipulator::OnStart");
    }

    if (m_blueprintMode)
    {
        CheckAndReapplyBlueprintMode();
    }

    _gd.m_pH2DTarget->TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::kTutorial_BuildBuy,
                                              "intro_buildbuy_title", "intro_buildbuy", true, true, NULL);
}

void InteractorModule::ObjectManipulator::OnStop()
{
    if (m_blueprintMode)
    {
        SetBlueprintModeInteractorChanging();
        if (m_IsInventoryMode)
        {
            ExitBlueprintMode();
        }
    }

    ClearCameraFilter(m_playerId);
    InteractorManager::GetInputManager()->CloseSession(m_playerId);

    if (m_CURRefID != 0)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "ObjectManipulator::OnStop");
    }
}

void InteractorModule::ObjectManipulator::OnCommandUpdate(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float value)
{
    switch (cmd)
    {
        case InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
            m_StickInputValueRead[kMoveStick].x = value;
            m_bMoveEnabled = true;
            break;
        case InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
            m_StickInputValueRead[kMoveStick].y = value;
            m_bMoveEnabled = true;
            break;
        case InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
            m_StickInputValueRead[kCameraStick].x = value;
            break;
        case InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
            m_StickInputValueRead[kCameraStick].y = value;
            break;
#if defined(EA_PLATFORM_REVOLUTION)
        case InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X:
            m_ControllerCursorPosition.x = value;
            m_bMoveEnabled = true;
            break;
        case InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y:
            m_ControllerCursorPosition.y = value;
            m_bMoveEnabled = true;
            break;
#endif
        default:
            break;
    }
}

void InteractorModule::ObjectManipulator::OnCommandReleased(
    InteractorModule::InteractorInputManager::InteractorCommand cmd)
{
    switch (cmd)
    {
        case InteractorInputManager::EICMD_CURSOR_TRANSLATE_X:
            m_StickInputValueRead[kMoveStick].x = 0.0f;
            break;
        case InteractorInputManager::EICMD_CURSOR_TRANSLATE_Y:
            m_StickInputValueRead[kMoveStick].y = 0.0f;
            break;
        case InteractorInputManager::EICMD_CAMERA_TRANSLATE_X:
            m_StickInputValueRead[kCameraStick].x = 0.0f;
            break;
        case InteractorInputManager::EICMD_CAMERA_TRANSLATE_Y:
            m_StickInputValueRead[kCameraStick].y = 0.0f;
            break;
#if defined(EA_PLATFORM_REVOLUTION)
        case InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_X:
            m_ControllerCursorPosition.x = 0.0f;
            break;
        case InteractorInputManager::EICMD_TRACK_CONTROLLER_CURSOR_Y:
            m_ControllerCursorPosition.y = 0.0f;
            break;
#endif
        default:
            break;
    }
}

void InteractorModule::ObjectManipulator::PreDraw(InteractorModule::InteractorVisualizer& vis) { vis.PreDraw(*this); }

void InteractorModule::ObjectManipulator::Draw(InteractorModule::InteractorVisualizer& vis) { vis.Draw(*this); }

void InteractorModule::ObjectManipulator::Update(float deltaT)
{
    bool bMoveEnabled = m_bMoveEnabled;
    m_bMoveEnabled = false;

    cXObject* handObject = m_PlacementObject.GetObjectInHand();
    if (m_RefocusingOnSelectedObject && handObject)
    {
        EVec2 screenCoords;
        EVec3 worldCoords;
        FTilePt gridCoords(m_PlacementObject.GetOverrideLocation());
        worldCoords = gridCoords.ToWorldSpace3();
        screenCoords = CalculateArrowPos(worldCoords);
        SetNewArrowPosition(screenCoords);
        m_pos = worldCoords;

        if (--m_RefocusSafeFramesCountdown <= 0 && !m_pCamera->InterpolatingInLivemode())
        {
            m_RefocusingOnSelectedObject = false;
        }
    }
    else
    {
        if (BlueprintInteractor::m_blueprintMode != BlueprintInteractor::m_lastBlueprintMode)
        {
            if (_gd.m_pHUDTarget)
            {
                _gd.m_pHUDTarget->CloseMenu(false);
            }

            if (BlueprintInteractor::m_blueprintMode)
            {
                EnterBlueprintMode(false);
            }
            else
            {
                ExitBlueprintMode();
                ResetCursor();
                ResetGrab();
            }

            BlueprintInteractor::m_lastBlueprintMode = BlueprintInteractor::m_blueprintMode;
        }

        if (GetIsBlueprintModeEnabled())
        {
            Interactor::Update(deltaT);

            bool bTileMove = false;
            if (fabsf(m_StickInputValueRead[kMoveStick].x) == kStickOneTile)
            {
                bTileMove = true;
                m_StickInputValueRead[kMoveStick].x = m_StickInputValueRead[kMoveStick].x / kStickOneTile;
            }
            if (fabsf(m_StickInputValueRead[kMoveStick].y) == kStickOneTile)
            {
                bTileMove = true;
                m_StickInputValueRead[kMoveStick].y = m_StickInputValueRead[kMoveStick].y / kStickOneTile;
            }

            if (bTileMove)
            {
                InteractorModule::MoveCursorOneTileAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick],
                                                                           m_pCamera, IM_SNAP_CENTER);
            }
            else
            {
                InteractorModule::MoveCursorAlongCameraTargetVector(m_pos, m_StickInputValueRead[kMoveStick], m_pCamera,
                                                                    m_pCamera->GetCursorSpeed());
            }

            SetCameraRotationPoint(m_pos);
            InteractorModule::ClampPosToWorld(m_pos);
            InteractorModule::SnapPositionToTile(m_pos, m_snapPos, IM_SNAP_CENTER);
        }
        else
        {
            m_pCamera->SetMode(ESimsCam::CAM_MODE_RAY_INTERACTOR);
            ParseControls();

            if (handObject)
            {
                if (!m_bStickCentered[kCameraStick])
                {
                    GradualCenterToObject();
                }
#if !defined(EA_PLATFORM_REVOLUTION)
                else if (m_bStickCentered[kMoveStick] == true && !m_bJustPickedUpObject)
                {
                    LockCursorToObject();
                }
#endif
            }

            RayManipulator::Update(deltaT);
            m_pos += m_GrabOffset;
            m_bJustPickedUpObject = false;
        }
    }

    if (handObject)
    {
        if (handObject->IsMultiTile())
        {
            cXMTObject* mtObjStart = handObject->GetMTObject();
            int xSize;
            int ySize;
            mtObjStart->GetNumTiles(xSize, ySize);

            int xOffset = mtObjStart->GetDef()->subIndex >> 8;
            int yOffset = mtObjStart->GetDef()->subIndex & 0xFF;

            FTileRect rect;
            rect.Set(-xOffset, -yOffset, xSize - xOffset, ySize - yOffset);

            FTilePt tileCenter;
            tileCenter.x.whole = -kHalfTileFracs;
            tileCenter.y.whole = -kHalfTileFracs;
            rect += tileCenter;
            rect.Rotate(mtObjStart->GetData(cXObject::kObjDataDirection));
            tileCenter.x.whole = kHalfTileFracs;
            tileCenter.y.whole = kHalfTileFracs;
            rect += tileCenter;

            int minX = rect.left.Integer();
            int maxX = rect.right.Integer();
            int minY = rect.top.Integer();
            int maxY = rect.bottom.Integer();

            minX += (int)m_pos.y;
            maxX += (int)m_pos.y;
            minY += (int)m_pos.x;
            maxY += (int)m_pos.x;

            if (minX < 1)
            {
                m_pos.y = 1.0f + (m_pos.y - minX);
            }

            if (maxX > GetFixedWorld()->GetXSize() - 1)
            {
                m_pos.y = ((m_pos.y - maxX) + GetFixedWorld()->GetXSize()) - 1.0f;
            }

            if (minY < 1)
            {
                m_pos.x = 1.0f + (m_pos.x - minY);
            }

            if (maxY > GetFixedWorld()->GetYSize() - 1)
            {
                m_pos.x = ((m_pos.x - maxY) + GetFixedWorld()->GetYSize()) - 1.0f;
            }
        }
        else
        {
            if (m_pos.y < 1.0f)
            {
                m_pos.y = 1.0f;
            }
            else if (m_pos.y >= GetFixedWorld()->GetXSize() - 1)
            {
                m_pos.y = GetFixedWorld()->GetXSize() - 2;
            }

            if (m_pos.x < 1.0f)
            {
                m_pos.x = 1.0f;
            }
            else if (m_pos.x >= GetFixedWorld()->GetYSize() - 1)
            {
                m_pos.x = GetFixedWorld()->GetYSize() - 2;
            }
        }

        FTilePt snapPosTile(m_pos.y, m_pos.x);
        if (m_RefocusingOnSelectedObject)
        {
            snapPosTile = m_PlacementObject.GetOverrideLocation();
            EVec3 worldSnapPos = snapPosTile.ToWorldSpace3();
        }

        if (m_OldSnapPosTile != snapPosTile && bMoveEnabled)
        {
            m_OldSnapPosTile = snapPosTile;

            bool bWasPlaced = false;
            if (!GetFixedWorld()->OutOfBounds(CTilePt(snapPosTile, 0)))
            {
                PlacementData placeData;
                if (m_PlacementObject.GetObjectInHand()->GetContainer() == NULL)
                {
                    placeData.m_bOrientToContainer = true;
                }

                if (m_PlacementObject.IsLegalToPlaceAtLocation(snapPosTile, placeData))
                {
                    bWasPlaced = true;
                }

                m_PlacementObject.Place(snapPosTile, placeData);
            }
            else
            {
                PlacementData placeData;
                m_PlacementObject.Pickup();
                m_PlacementObject.Place(snapPosTile, placeData);
            }

            m_PlacementObject.SetShaderToValidState(bWasPlaced);
            CURTarget::Instance()->SetCursorHighlight(bWasPlaced);
        }
    }

    if (m_IsCursorModelEnabled)
    {
        float dz = m_gravityWell.z - m_pos.z;
        m_pos.z = m_pos.z + dz * ESimsCam::s_newControlParms.m_gravityWellZFactor;
    }
}

void InteractorModule::ObjectManipulator::UpdateObjectGrabOffset(const EVec3& offset)
{
    m_GrabOffset = offset;
    m_GrabOffset[2] = 0.0f;
}

bool InteractorModule::ObjectManipulator::ResetGrab()
{
    cXObject* pObject = m_PlacementObject.GetObjectInHand();
    if (!pObject)
    {
        return false;
    }

    EVec3 objcenter = pObject->GetISimInstance()->GetObCenter();
    objcenter.z = 0.0f;

    const FTilePt& objectftilept = pObject->GetLocation();
    {
        EVec3 objectpos(objectftilept.y.ToFloat(), objectftilept.x.ToFloat(), 0.0f);
        EVec3 newoffset = objectpos - objcenter;
        UpdateObjectGrabOffset(newoffset);
    }

    m_pos = objcenter;
    m_pCamera->SetTarget(GetPos());
    EVec2 screenpt = CalculateArrowPos(GetPos());
    SetNewArrowPosition(screenpt);

    m_pos += m_GrabOffset;
    UpdateFloorOffset(0.0f);
    return true;
}

static const float kGrabOffsetDecay = 0.9f;
static const float kCameraCenterRate = 0.25f;

bool InteractorModule::ObjectManipulator::GradualCenterToObject()
{
    cXObject* pObject = m_PlacementObject.GetObjectInHand();
    if (!pObject)
    {
        return false;
    }

    EVec3 newOffset = m_GrabOffset * kGrabOffsetDecay;
    UpdateObjectGrabOffset(newOffset);
    m_FloorOffset *= kGrabOffsetDecay;
    LockCursorToObject();

    EVec3 cameraTarget(m_pCamera->GetTarget());
    int lotId = _globals._pCurHouse->GetLotNum();
    float k_z = InteractorVisualizer::s_gridDrawOffset[lotId - 1];
    EVec3 objCenter = pObject->GetISimInstance()->GetObCenter();
    objCenter.z = k_z;
    m_pCamera->SetTarget(cameraTarget * (1.0f - kCameraCenterRate) + objCenter * kCameraCenterRate);
    return true;
}

bool InteractorModule::ObjectManipulator::LockCursorToObject()
{
    cXObject* pObject = m_PlacementObject.GetObjectInHand();
    if (!pObject)
    {
        return false;
    }

    EVec3 cursorFocus = m_pos - m_GrabOffset;
    EVec2 screenpt = CalculateArrowPos(cursorFocus);
    SetNewArrowPosition(screenpt);
    return true;
}

static const float kCursorBoundHalfSize = 0.5f;

void InteractorModule::ObjectManipulator::UpdateObjectHighlights(EIObjectMan* objMan)
{
    if (m_PlacementObject.GetObjectInHand() != NULL)
    {
        return;
    }

    if (GetIsBlueprintModeEnabled())
    {
        UpdateOverlapIntersection(NULL);
        cXObject* pSelectedObject = _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject();
        if (pSelectedObject)
        {
            objMan->TurnOffAllHighlights(m_playerId);
            ISimInstance* pSelectedInstance = pSelectedObject->GetISimInstance();
            if (pSelectedInstance)
            {
                pSelectedInstance->SetHighlight(kCursFlagHighlightPlayer1, true);
            }
        }
        else
        {
            TNodeList<ISimInstance*> allObjects(true);
            objMan->GetObjects(allObjects);

            EBound3 cursorBound;
            cursorBound.vMax.Set(kCursorBoundHalfSize + m_pos.x, kCursorBoundHalfSize + m_pos.y, kCursorBoundHeight);
            cursorBound.vMin.Set(m_pos.x - kCursorBoundHalfSize, m_pos.y - kCursorBoundHalfSize, 0.0f);

            ISimInstance* instance;
            bool shouldHighlight;
            for (NLIteratorPtrType* i = allObjects.Head(); i != NULL; i = ENodeList::Next(i))
            {
                instance = TNodeList<ISimInstance*>::GetData(i);
                const EBound3& currbounds = instance->GetBounds();
                shouldHighlight = false;
                bool overlap = currbounds.Overlap(cursorBound);
                if (overlap)
                {
                    cXObject* pXObj = instance->GetXOb();
                    if (pXObj->GetData(cXObject::kObjDataHidden) == 0 && pXObj->UserCanPickup())
                    {
                        OverlapData overlapData(&currbounds, pXObj);
                        UpdateOverlapIntersection(&overlapData);
                        shouldHighlight = true;
                    }
                }

                instance->SetHighlight(kCursFlagHighlightPlayer1, shouldHighlight);
            }
        }
    }
    else
    {
        RaySceneObjectsIntersectTest(objMan);
    }
}

void InteractorModule::ObjectManipulator::UpdateOverlapIntersection(
    InteractorModule::Interactor::OverlapData* pOverlapData)
{
    if (!m_IsCursorModelEnabled)
    {
        return;
    }

    if (pOverlapData)
    {
        EVec3 center = pOverlapData->m_pBound->Center();
        center.z = pOverlapData->m_pBound->vMax.z;
        EVec3 delta = center - m_pos;
        delta.z = 0.0f;

        float dist2 = delta.MagSq();
        if (dist2 < m_gravityWellDist2)
        {
            m_gravityWell = center;
            m_gravityWellDist2 = dist2;
        }
    }
    else
    {
        m_gravityWell = m_pos;
        m_gravityWell.z = 0.0f;
        m_gravityWellDist2 = kMaxGravityWellDist2;
    }
}

void InteractorModule::ObjectManipulator::SetIsCursorModelEnabled(bool isCursorModelEnabled)
{ m_IsCursorModelEnabled = isCursorModelEnabled; }

bool InteractorModule::ObjectManipulator::GetIsCursorModelEnabled() const { return m_IsCursorModelEnabled; }

InteractorModule::PlacementObject& InteractorModule::ObjectManipulator::GetPlacementObject()
{ return m_PlacementObject; }

InteractorModule::GrabManipulator::GrabManipulatorParams::GrabManipulatorParams()
    : m_IsCloneMode(false), m_UseStartPos(false), m_StartPos(0.0f)
{ type = InteractorModule::GRAB_MANIPULATOR; }

InteractorModule::GrabManipulator::CallbackData::CallbackData(bool bIsCloneMode)
    : m_IsCloneMode(bIsCloneMode), m_pCurrentObject(NULL), m_bAddToInventorySuccessful(false)
{
}

InteractorModule::GrabManipulator::GrabManipulator() { m_interestFade = PyramidFade::kInterestFade_AllObjects; }

InteractorModule::GrabManipulator::~GrabManipulator() {}

void InteractorModule::GrabManipulator::OnCreate() { InteractorModule::ObjectManipulator::OnCreate(); }

void InteractorModule::GrabManipulator::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    m_params = *(const GrabManipulatorParams*)pParams;
    m_szControllerFilterDebugName = "GrabManipulator";
    ObjectManipulator::OnStart(pParams);

    SetBaseCursorState(CURTarget::kCursorState_Grab);
    if (m_params.m_UseStartPos)
    {
        m_pos = m_params.m_StartPos;
    }

    m_PlacementObject.Initialize();
}

void InteractorModule::GrabManipulator::OnCommandPressed(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float f)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            if (!_globals.m_pG2DTarget->IsG2DSpawned())
            {
                if (m_PlacementObject.ObjectIsInHand())
                {
                    m_bMoveEnabled = true;
                    DropCurrentObject();
                }
                else
                {
                    m_bMoveEnabled = true;
                    m_params.m_IsCloneMode = false;
                    TryGrabbingWorldObject();
                }
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_2:
            if (m_actionTakenFrame == _framecount)
            {
                break;
            }

            m_actionTakenFrame = _framecount;
            if (!m_PlacementObject.ObjectIsInHand())
            {
                break;
            }

            if (m_params.m_IsCloneMode)
            {
                m_bMoveEnabled = true;
                UISimulatorSupport::play_sound(kSample_ui_cancel);
                CancelCurrentGrab();
            }
            else
            {
                m_bMoveEnabled = true;
                TryRemoveCurrentObjectFromWorld();
                E_ASSERT(m_PlacementObject.GetObjectInHand());
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            BlueprintInteractor::m_blueprintMode = !BlueprintInteractor::m_blueprintMode;
            UISimulatorSupport::play_sound(kSample_ui_mode_change);
            break;

        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (AllowCursorNavigate())
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (AllowCursorNavigate())
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (AllowCursorNavigate())
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (AllowCursorNavigate())
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = kStickOneTile;
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_CANCEL:
            if (m_actionTakenFrame == _framecount)
            {
                break;
            }

            m_actionTakenFrame = _framecount;
            if (m_PlacementObject.ObjectIsInHand())
            {
                UISimulatorSupport::play_sound(kSample_ui_cancel);
                CancelCurrentGrab();
            }
            else
            {
                OnCommandPressed(InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL, 0.0f);
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_UNDO:
            OnUndoButton();
            break;

        case InteractorModule::InteractorInputManager::EICMD_CLONE:
            if (!m_params.m_IsInventoryMode && !m_PlacementObject.ObjectIsInHand())
            {
                m_params.m_IsCloneMode = true;
                TryGrabbingWorldObject();
            }
            break;

        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CW:
            if (IsCmdDown(ECTRL_CMD_CURSOR_ROTATE_RIGHT))
            {
#if !defined(EA_PLATFORM_REVOLUTION)
                OnUndoButton();
#endif
            }
            else if (m_PlacementObject.GetObjectInHand())
            {
                UISimulatorSupport::play_sound(kSample_ui_rotate_object);
                m_PlacementObject.Rotate(PlacementObject::CCW);
                m_OldSnapPosTile.Set(0, 0);
            }
            break;
#if defined(EA_PLATFORM_REVOLUTION)
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_4:
#endif
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CCW:
            if (IsCmdDown(ECTRL_CMD_CURSOR_ROTATE_LEFT))
            {
#if !defined(EA_PLATFORM_REVOLUTION)
                OnUndoButton();
#endif
            }
            else if (m_PlacementObject.GetObjectInHand())
            {
                UISimulatorSupport::play_sound(kSample_ui_rotate_object);
                m_PlacementObject.Rotate(PlacementObject::CW);
                m_OldSnapPosTile.Set(0, 0);
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_SHOW_CATALOG:
        {
            CallbackData cbd(m_params.m_IsCloneMode);
            NotifyClient(InteractorModule::Interactor::CNS_SHOW_CATALOG, cbd, m_params);
            break;
        }
        case InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL:
            if (m_PlacementObject.GetObjectInHand())
            {
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
            else
            {
                m_UndoRedoCommand.Erase();
                CallbackData cbd(m_params.m_IsCloneMode);
                NotifyClient(InteractorModule::Interactor::CNS_EXIT_TOOL, cbd, m_params);
            }
            break;
    }
}

void InteractorModule::GrabManipulator::OnCommandRepeated(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = kStickOneTile;
            }
            break;
        default:
            break;
    }
}

void InteractorModule::GrabManipulator::CancelCurrentGrab()
{
    CallbackData cbd(m_params.m_IsCloneMode);
    NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_CANCEL, cbd, m_params);

    m_GrabOffset.Set(0.0f);
    if (m_params.m_IsCloneMode)
    {
        m_PlacementObject.Destroy();
    }
    else
    {
        m_PlacementObject.Reset();
    }

    m_params.m_IsCloneMode = false;
    SetBaseCursorState(CURTarget::kCursorState_Grab);
    SetIsCursorModelEnabled(true);
}

void InteractorModule::GrabManipulator::FinishCurrentGrab()
{
    CallbackData cbd(m_params.m_IsCloneMode);
    cbd.m_pCurrentObject = m_PlacementObject.GetObjectInHand();
    NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS, cbd, m_params);

    m_GrabOffset.Set(0.0f);
    SetBaseCursorState(CURTarget::kCursorState_Grab);
    SetIsCursorModelEnabled(true);
    m_params.m_IsCloneMode = false;
}

void InteractorModule::GrabManipulator::TryGrabbingWorldObject()
{
    TNodeList<ISimInstance*> objList(true);
    objList.RemoveAll();
    _globals._pCurHouse->m_pObjectMan->GetObjectsWithCursorHighlight(kCursFlagHighlightPlayer1, objList);

    NLIteratorPtrType* iter = objList.Head();
    if (!objList.IsEmpty() && iter == objList.Tail())
    {
        ISimInstance* pInst = TNodeList<ISimInstance*>::GetData(iter);
        short objId = pInst->GetXOb()->GetID();
        TryGrabbingWorldObjectFromId(objId);
    }
    else if (!objList.IsEmpty())
    {
        ResetInputState();
        if (m_params.m_IsCloneMode)
        {
            size_t cloneablecount = 0;
            ISimInstance* pISimInstance;
            cXObject* pObject = NULL;
            for (NLIteratorPtrType* it = objList.Head(); it; it = ENodeList::Next(it))
            {
                pISimInstance = TNodeList<ISimInstance*>::GetData(it);
                if (InteractorModule::is_object_cloneable(pISimInstance ? pISimInstance->GetXOb() : NULL))
                {
                    pObject = pISimInstance->GetXOb();
                    cloneablecount++;
                }
            }

            switch (cloneablecount)
            {
                case 0:
                    UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
                    return;

                case 1:
                    if (!pObject)
                    {
                        return;
                    }

                    TryGrabbingWorldObjectFromId(pObject->GetID());
                    return;
                default:
                    break;
            }
        }

        UISimulatorSupport::CreateGrabObjectMenu(objList);
    }
}

static const int kRefocusSafeFrames = 3;

void InteractorModule::GrabManipulator::TryGrabbingWorldObjectFromId(short objectId)
{
    cXObject* pObject = InteractorModule::GetObjectFromInt16(objectId);
    if (pObject)
    {
        cXMTObject* pMTObject = pObject->GetMTObject();
        if (pMTObject)
        {
            pObject = pMTObject->GetFirstMultiTileObject();
        }

        m_bJustPickedUpObject = true;
        EVec3 objorigin(pObject->GetLocation().y.ToFloat(), pObject->GetLocation().x.ToFloat(), 0.0f);

        if (!m_UseOffsetGrabMath)
        {
            m_RefocusingOnSelectedObject = true;
            m_RefocusSafeFramesCountdown = kRefocusSafeFrames;
            ESimsCam* pCamera = CameraManager::GetSingleton()->GetCamera();
            pCamera->SetTarget(objorigin);
        }
        else
        {
            EVec2 current_screen_pos = GetArrowPos();
            EVec3 ray_dir;
            _globals.TransformToWorld(current_screen_pos, ray_dir);
            E3DWindow* win = _globals.GetWin();
            if (!win)
            {
                return;
            }

            EVec3 cam_pos(win->m_lookPos);
            ISimInstance* instance = pObject->GetISimInstance();
            EVec3 hit_pos;
            EVec3 hit_pos2;
            float hit_dist = FLT_MAX;

            bool failed = false;
            if (!SimInstanceHitAABB(-ray_dir, cam_pos + ray_dir * kMaxRayLength, instance, hit_pos, hit_dist))
            {
                failed = true;
            }

            if (!SimInstanceHitAABB(ray_dir, cam_pos, instance, hit_pos2, hit_dist))
            {
                failed = true;
            }

            if (!failed)
            {
                EVec3 hitPosAverage = (hit_pos + hit_pos2) * 0.5f;
                UpdateFloorOffset(hitPosAverage.z);
                EVec3 offset = objorigin - hitPosAverage;
                UpdateObjectGrabOffset(offset);
            }
            else
            {
                UpdateObjectGrabOffset(EVec3(0.0f));
                UpdateFloorOffset(0.0f);
            }
        }
    }

    if (m_params.m_IsCloneMode)
    {
        if (!InteractorModule::is_object_cloneable(pObject))
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        pObject = InteractorModule::GetLeadObjectImpl(pObject);
        if (!pObject)
        {
            return;
        }

        ObjSelector* pSrcSelector = pObject->GetSelector();
        if (!pSrcSelector)
        {
            return;
        }

        pSrcSelector = pSrcSelector->GetMasterSelector();
        if (!pSrcSelector)
        {
            return;
        }

        int price = UISimulatorSupport::get_price(pSrcSelector);
        int funds = GetSimulatorFunds();
        if (!_globals.Cheats.m_cheatEnableFreeItems && price > funds)
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        if (m_params.m_pFireMarshall && !m_params.m_pFireMarshall->AllowPlacement())
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            return;
        }

        int guid = pSrcSelector->GetGUID();
        if (m_PlacementObject.CreateNewPlacementObjectFromGuid(guid, 0))
        {
            cXObject* pNewObject = m_PlacementObject.GetObjectInHand();
            if (pNewObject)
            {
                pNewObject->SetWasPlacedByPlayer(true);
                short srcdir = pObject->GetData(cXObject::kObjDataDirection);

                for (size_t index = 0; index < kPlacementRotationCount; index++)
                {
                    if (pNewObject->GetData(cXObject::kObjDataDirection) == srcdir)
                    {
                        break;
                    }

                    m_PlacementObject.Rotate(InteractorModule::PlacementObject::CW);
                }

                m_bMoveEnabled = true;
            }

            UISimulatorSupport::play_sound(kSample_ui_clone);
            SetIsCursorModelEnabled(false);

            CallbackData cbd(m_params.m_IsCloneMode);
            cbd.m_pCurrentObject = pNewObject;
            NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_PICKUP, cbd, m_params);
            SetBaseCursorState(CURTarget::kCursorState_Paste);
        }
        else
        {
            UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
        }
    }
    else if (m_PlacementObject.GrabExistingObjectInstanceFromId(objectId))
    {
        SetIsCursorModelEnabled(false);
        UISimulatorSupport::play_sound(kSample_ui_grab);

        CallbackData cbd(m_params.m_IsCloneMode);
        cbd.m_pCurrentObject = m_PlacementObject.GetObjectInHand();
        NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_PICKUP, cbd, m_params);
        SetBaseCursorState(CURTarget::kCursorState_Place);
        m_bMoveEnabled = true;
    }
    else
    {
        UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
    }

    m_OldSnapPosTile.Set(0, 0);
}

void InteractorModule::GrabManipulator::DestroyObjectInHand(
    InteractorModule::GrabManipulator::eDestroyObjectContext context)
{
    cXObject* pObject = m_PlacementObject.GetObjectInHand();
    m_UndoRedoCommand.Erase();

    if (pObject)
    {
        ObjSelector* pObjSelector = pObject->GetSelector();
        int guid = pObjSelector ? pObjSelector->GetGUID() : 0;

        switch (context)
        {
            case kDOC_None:
                break;
            case kDOC_Delete:
                m_UndoRedoCommand.m_CommandID = kUndoRedoDeleteObject;
                m_UndoRedoCommand.m_ObjectGUID = guid;
                m_UndoRedoCommand.m_ObjectDir = pObject->GetData(cXObject::kObjDataDirection);
                m_PlacementObject.GetOriginalPos(m_UndoRedoCommand.m_ObjectPos);
                break;
            case kDOC_Sell:
                m_UndoRedoCommand.m_CommandID = kUndoRedoSellObject;
                m_UndoRedoCommand.m_ObjectGUID = guid;
                m_UndoRedoCommand.m_ObjectDir = pObject->GetData(cXObject::kObjDataDirection);
                m_PlacementObject.GetOriginalPos(m_UndoRedoCommand.m_ObjectPos);
                m_UndoRedoCommand.m_Price = UISimulatorSupport::GetObjectValue(pObject);
                break;
            case kDOC_Inventory:
                m_UndoRedoCommand.m_CommandID = kUndoRedoStoreObject;
                m_UndoRedoCommand.m_ObjectGUID = guid;
                m_UndoRedoCommand.m_ObjectDir = pObject->GetData(cXObject::kObjDataDirection);
                m_PlacementObject.GetOriginalPos(m_UndoRedoCommand.m_ObjectPos);
                break;
            default:
                break;
        }
    }

    UISimulatorSupport::NotifyInventoryOfObjectDeletion(pObject);
    m_PlacementObject.Destroy();
    SetIsCursorModelEnabled(true);
    m_params.m_IsCloneMode = false;
    SetBaseCursorState(CURTarget::kCursorState_Place);
}

void InteractorModule::GrabManipulator::DropCurrentObject()
{
    cXObject* pPlacedObject = m_PlacementObject.GetObjectInHand();
    FTilePt snapTileLoc(pPlacedObject->GetLocation());
    PlacementData placeData;

    bool objectInHand = m_PlacementObject.ObjectIsInHand();
    if (objectInHand && m_PlacementObject.Drop(&placeData))
    {
        m_UndoRedoCommand.Erase();
        if (pPlacedObject)
        {
            if (m_params.m_IsCloneMode)
            {
                m_UndoRedoCommand.m_CommandID = kUndoRedoBuyObject;
                m_UndoRedoCommand.m_ObjectID = pPlacedObject->GetID();
                m_UndoRedoCommand.m_ObjectDir = pPlacedObject->GetData(cXObject::kObjDataDirection);
                m_UndoRedoCommand.m_ObjectPos = pPlacedObject->GetLocation();
                m_UndoRedoCommand.m_Price = UISimulatorSupport::get_price(pPlacedObject->GetSelector());
            }
            else
            {
                m_UndoRedoCommand.m_CommandID = kUndoRedoMoveObject;
                m_UndoRedoCommand.m_ObjectID = pPlacedObject->GetID();
                m_UndoRedoCommand.m_ObjectDir = m_PlacementObject.GetOriginalDir();
                m_PlacementObject.GetOriginalPos(m_UndoRedoCommand.m_ObjectPos);
            }
        }

        CallbackData cbd(m_params.m_IsCloneMode);
        cbd.m_pCurrentObject = pPlacedObject;
        NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS, cbd, m_params);

        m_GrabOffset.Set(0.0f);
        SetBaseCursorState(CURTarget::kCursorState_Grab);
        SetIsCursorModelEnabled(true);

        if (m_params.m_pFireMarshall)
        {
            m_params.m_pFireMarshall->UpdateFireCode();
        }

        m_params.m_IsCloneMode = false;
    }
    else if (objectInHand)
    {
        m_PlacementObject.Place(snapTileLoc, placeData);
    }
}

void InteractorModule::GrabManipulator::TryRemoveCurrentObjectFromWorld()
{
    if (m_PlacementObject.CanObjectBeDestroyed())
    {
        ResetInputState();
        m_CameraDelta.Set(0.0f);

        CallbackData cbd(m_params.m_IsCloneMode);
        cbd.m_pCurrentObject = m_PlacementObject.GetObjectInHand();
        cbd.m_bAddToInventorySuccessful = false;
        NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_GRAB_REMOVE_FROM_WORLD, cbd, m_params);
    }
    else
    {
        UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
    }
}

bool InteractorModule::GrabManipulator::OnUndoButton()
{
    if (m_PlacementObject.ObjectIsInHand())
    {
        return false;
    }

    if (m_UndoRedoCommand.m_CommandID == kUndoRedoNone)
    {
        return false;
    }

    InventoryItems* pInventory;
    cXObject* pObject;
    ObjSelector* pObjSelector;
    PlacementData placedata;
    PlacementObject placer;

    UndoRedoCommand command(m_UndoRedoCommand);
    m_UndoRedoCommand.Erase();

    switch (command.m_CommandID)
    {
        case kUndoRedoMoveObject:
        {
            pObject = InteractorModule::GetObjectFromInt16(command.m_ObjectID);
            if (CanPickupObject(pObject))
            {
                if (pObject)
                {
                    m_UndoRedoCommand.m_CommandID = kUndoRedoMoveObject;
                    m_UndoRedoCommand.m_ObjectID = pObject->GetID();
                    m_UndoRedoCommand.m_ObjectDir = pObject->GetData(cXObject::kObjDataDirection);
                    m_UndoRedoCommand.m_ObjectPos = pObject->GetLocation();
                }

                placer.GrabExistingObjectInstanceFromId(command.m_ObjectID);
                m_bMoveEnabled = true;
                placer.SetDirection(command.m_ObjectDir);
                placer.Place(command.m_ObjectPos, placedata);
                placer.Drop(NULL);
            }
            break;
        }

        case kUndoRedoDeleteObject:
        {
            m_UndoRedoCommand.m_CommandID = kUndoRedoCreateObject;
            m_UndoRedoCommand.m_ObjectID = 0;
            m_UndoRedoCommand.m_ObjectDir = command.m_ObjectDir;
            m_UndoRedoCommand.m_ObjectPos = command.m_ObjectPos;

            placer.CreateNewPlacementObjectFromGuid(command.m_ObjectGUID, 0);
            m_bMoveEnabled = true;
            placer.SetDirection(command.m_ObjectDir);
            placer.Place(command.m_ObjectPos, placedata);

            pObject = placer.GetObjectInHand();
            if (pObject)
            {
                m_UndoRedoCommand.m_ObjectID = pObject->GetID();
            }

            placer.Drop(NULL);
            break;
        }

        case kUndoRedoCreateObject:
        {
            pObject = InteractorModule::GetObjectFromInt16(command.m_ObjectID);
            if (CanPickupObject(pObject))
            {
                if (pObject)
                {
                    m_UndoRedoCommand.m_CommandID = kUndoRedoDeleteObject;
                    pObjSelector = pObject->GetSelector();
                    m_UndoRedoCommand.m_ObjectGUID = pObjSelector ? pObjSelector->GetGUID() : 0;
                    m_UndoRedoCommand.m_ObjectDir = pObject->GetData(cXObject::kObjDataDirection);
                    m_UndoRedoCommand.m_ObjectPos = pObject->GetLocation();
                }

                placer.GrabExistingObjectInstanceFromId(command.m_ObjectID);
                placer.Destroy();
            }
            break;
        }

        case kUndoRedoSellObject:
        {
            m_UndoRedoCommand.m_CommandID = kUndoRedoBuyObject;
            m_UndoRedoCommand.m_ObjectID = 0;
            m_UndoRedoCommand.m_ObjectDir = command.m_ObjectDir;
            m_UndoRedoCommand.m_ObjectPos = command.m_ObjectPos;
            m_UndoRedoCommand.m_Price = command.m_Price;

            placer.CreateNewPlacementObjectFromGuid(command.m_ObjectGUID, 0);
            m_bMoveEnabled = true;
            placer.SetDirection(command.m_ObjectDir);
            placer.Place(command.m_ObjectPos, placedata);

            pObject = placer.GetObjectInHand();
            if (pObject)
            {
                m_UndoRedoCommand.m_ObjectID = pObject->GetID();
                pObject->SetWasPlacedByPlayer(true);
                pObject->SetData(cXObject::kObjDataCurrentValue, command.m_Price);
            }

            placer.Drop(NULL);
            SetSimulatorFunds(GetSimulatorFunds() - command.m_Price);
            UISimulatorSupport::play_sound(kSample_ui_place_object);
            break;
        }

        case kUndoRedoBuyObject:
        {
            pObject = InteractorModule::GetObjectFromInt16(command.m_ObjectID);
            if (CanPickupObject(pObject))
            {
                if (pObject)
                {
                    pObjSelector = pObject->GetSelector();
                    m_UndoRedoCommand.m_CommandID = kUndoRedoSellObject;
                    m_UndoRedoCommand.m_ObjectGUID = pObjSelector ? pObjSelector->GetGUID() : 0;
                    m_UndoRedoCommand.m_ObjectDir = command.m_ObjectDir;
                    m_UndoRedoCommand.m_ObjectPos = command.m_ObjectPos;
                    m_UndoRedoCommand.m_Price = command.m_Price;
                }

                placer.GrabExistingObjectInstanceFromId(command.m_ObjectID);
                placer.Destroy();
                SetSimulatorFunds(GetSimulatorFunds() + command.m_Price);
                UISimulatorSupport::play_sound(kSample_ui_sell_item);
            }
            break;
        }

        case kUndoRedoStoreObject:
        {
            m_UndoRedoCommand.m_CommandID = kUndoRedoPlaceInventoryObject;
            m_UndoRedoCommand.m_ObjectID = 0;
            m_UndoRedoCommand.m_ObjectDir = command.m_ObjectDir;
            m_UndoRedoCommand.m_ObjectPos = command.m_ObjectPos;

            placer.CreateNewPlacementObjectFromGuid(command.m_ObjectGUID, 0);
            m_bMoveEnabled = true;
            placer.SetDirection(command.m_ObjectDir);
            placer.Place(command.m_ObjectPos, placedata);

            pObject = placer.GetObjectInHand();
            if (pObject)
            {
                m_UndoRedoCommand.m_ObjectID = pObject->GetID();
                pObject->SetWasPlacedByPlayer(true);
            }

            placer.Drop(NULL);

            pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
            if (pInventory)
            {
                pInventory->RemoveObjectItem(command.m_ObjectGUID);
            }
            break;
        }

        case kUndoRedoPlaceInventoryObject:
        {
            pObject = InteractorModule::GetObjectFromInt16(command.m_ObjectID);
            if (CanPickupObject(pObject))
            {
                if (pObject)
                {
                    pObjSelector = pObject->GetSelector();
                    m_UndoRedoCommand.m_CommandID = kUndoRedoStoreObject;
                    m_UndoRedoCommand.m_ObjectGUID = pObjSelector ? pObjSelector->GetGUID() : 0;
                    m_UndoRedoCommand.m_ObjectDir = command.m_ObjectDir;
                    m_UndoRedoCommand.m_ObjectPos = command.m_ObjectPos;
                }

                pInventory = UISimulatorSupport::GetInventoryFromCurrentFamily();
                if (pInventory)
                {
                    pInventory->AddObjectItem(pObject);
                }

                placer.GrabExistingObjectInstanceFromId(command.m_ObjectID);
                placer.Destroy();
            }
            break;
        }

        default:
            return false;
    }

    UISimulatorSupport::play_sound(kSample_ui_cancel);

    CallbackData cbd(m_params.m_IsCloneMode);
    NotifyClient(InteractorModule::Interactor::CNS_EVENT_UNDO, cbd, m_params);
    return true;
}

bool InteractorModule::GrabManipulator::CanPickupObject(cXObject* pObject)
{
    cXObject* pObjectLead = InteractorModule::GetLeadObjectImpl(pObject);
    if (!pObjectLead || !pObjectLead->UserCanPickup())
    {
        return false;
    }

    return true;
}

InteractorModule::PlaceManipulator::CallbackData::CallbackData()
{
    m_RestartPlacement = false;
    m_ObjSelectorGUID = 0;
    m_PlacedObject = NULL;
}

InteractorModule::PlaceManipulator::PlaceManipulatorParams::PlaceManipulatorParams()
    : m_ObjectGUID(0), m_ColorIndex(0), m_bSetDirection(false), m_Direction(0), m_AllowCancel(true)
{ type = InteractorModule::PLACE_MANIPULATOR; }

InteractorModule::PlaceManipulator::PlaceManipulator() { m_interestFade = PyramidFade::kInterestFade_AllObjects; }

InteractorModule::PlaceManipulator::~PlaceManipulator() {}

void InteractorModule::PlaceManipulator::OnCreate()
{
    InteractorModule::ObjectManipulator::OnCreate();
    m_szControllerFilterDebugName = "Interactor-Placemode";
}

void InteractorModule::PlaceManipulator::OnStart(const InteractorModule::Interactor::InteractorParams* pParams)
{
    ObjectManipulator::OnStart(pParams);
    if (!BlueprintInteractor::m_blueprintMode)
    {
        RayManipulator::Update(0.1f);

        ESimsCam* pSimsCam = _gd.GetPlayerCamera();
        if (pSimsCam)
        {
            m_pos = pSimsCam->GetTarget();
        }

        ClampPosToWorld(m_pos);
    }

    if (m_CURRefID == 0)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "PlaceManipulator::OnStart");
    }

    SetBaseCursorState(CURTarget::kCursorState_Place);
    const PlaceManipulatorParams* pPlaceManipulatorParams = (const PlaceManipulatorParams*)pParams;
    StartPlacement(pPlaceManipulatorParams);
}

void InteractorModule::PlaceManipulator::OnCommandPressed(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_1:
            if (m_PlacementObject.ObjectIsInHand())
            {
                TryPlacingCurrentObject();
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_3:
            BlueprintInteractor::m_blueprintMode = !BlueprintInteractor::m_blueprintMode;
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CANCEL:
            if (m_PlacementObject.ObjectIsInHand() && m_params.m_AllowCancel)
            {
                CancelSession();
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CW:
            m_bMoveEnabled = true;
            UISimulatorSupport::play_sound(kSample_ui_rotate_object);
            m_PlacementObject.Rotate(PlacementObject::CCW);
            m_OldSnapPosTile.Set(0, 0);
            break;
        case InteractorModule::InteractorInputManager::EICMD_ACCEPT_4:
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_ROTATE_CCW:
            m_bMoveEnabled = true;
            UISimulatorSupport::play_sound(kSample_ui_rotate_object);
            m_PlacementObject.Rotate(PlacementObject::CW);
            m_OldSnapPosTile.Set(0, 0);
            break;
        case InteractorModule::InteractorInputManager::EICMD_SHOW_CATALOG:
        {
            CallbackData cbd;
            NotifyClient(InteractorModule::Interactor::CNS_SHOW_CATALOG, cbd, m_params);
            break;
        }
        case InteractorModule::InteractorInputManager::EICMD_EXIT_TOOL:
            if (m_PlacementObject.GetObjectInHand())
            {
                UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
            }
            else
            {
                m_UndoRedoCommand.Erase();
                CallbackData cbd;
                NotifyClient(InteractorModule::Interactor::CNS_EXIT_TOOL, cbd, m_params);
            }
            break;
    }
}

void InteractorModule::PlaceManipulator::OnCommandRepeated(
    InteractorModule::InteractorInputManager::InteractorCommand cmd,
    float)
{
    switch (cmd)
    {
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_UP:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_DOWN:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].y = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_LEFT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = -kStickOneTile;
            }
            break;
        case InteractorModule::InteractorInputManager::EICMD_CURSOR_NAV_RIGHT:
            if (BlueprintInteractor::m_blueprintMode)
            {
                m_bMoveEnabled = true;
                m_StickInputValueRead[kMoveStick].x = kStickOneTile;
            }
            break;
    }
}

void InteractorModule::PlaceManipulator::StartPlacement(
    const InteractorModule::PlaceManipulator::PlaceManipulatorParams* pParams)
{
    if (!pParams)
    {
        return;
    }

    m_params = *pParams;
    if (!m_PlacementObject.CreateNewPlacementObjectFromGuid(m_params.m_ObjectGUID, m_params.m_ColorIndex))
    {
        return;
    }

    if (m_params.m_bSetDirection)
    {
        cXObject* pObject = m_PlacementObject.GetObjectInHand();
        if (pObject)
        {
            for (size_t index = 0; index < kPlacementRotationCount; index++)
            {
                if (pObject->GetData(cXObject::kObjDataDirection) == m_params.m_Direction)
                {
                    break;
                }

                m_PlacementObject.Rotate(PlacementObject::CW);
            }
        }
    }

    SetIsCursorModelEnabled(false);
    m_bMoveEnabled = true;
}

void InteractorModule::PlaceManipulator::TryPlacingCurrentObject()
{
    m_UndoRedoCommand.Erase();

    cXObject* pSavedObject = m_PlacementObject.GetObjectInHand();
    if (!pSavedObject)
    {
        return;
    }

    FTilePt snapTileLoc(pSavedObject->GetLocation());
    PlacementData placeData;
    signed short saveddirection = pSavedObject->GetData(cXObject::kObjDataDirection);

    if (m_PlacementObject.Drop(&placeData) == true)
    {
        if (m_params.m_IsInventoryMode)
        {
            m_UndoRedoCommand.m_CommandID = kUndoRedoPlaceInventoryObject;
        }
        else
        {
            m_UndoRedoCommand.m_CommandID = kUndoRedoBuyObject;
        }

        m_UndoRedoCommand.m_ObjectID = pSavedObject->GetID();
        m_UndoRedoCommand.m_ObjectDir = saveddirection;
        m_UndoRedoCommand.m_ObjectPos = pSavedObject->GetLocation();
        m_UndoRedoCommand.m_Price = UISimulatorSupport::get_price(pSavedObject->GetSelector());

        if (pSavedObject)
        {
            pSavedObject->SetWasPlacedByPlayer(true);
        }

        CallbackData cbd;
        cbd.m_ObjSelectorGUID = m_params.m_ObjectGUID;
        cbd.m_PlacedObject = pSavedObject;
        NotifyClient(InteractorModule::Interactor::CNS_OPERATION_STATE_SUCCESS, cbd, m_params);

        if (cbd.m_RestartPlacement)
        {
            m_params.m_bSetDirection = true;
            m_params.m_Direction = saveddirection;
            StartPlacement(&m_params);
        }
        else
        {
            SetIsCursorModelEnabled(true);
            EVec2 screenpt = CalculateArrowPos(pSavedObject->GetISimInstance()->GetObCenter());
            SetNewArrowPosition(screenpt);

            if (m_CURRefID)
            {
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PlaceManipulator::TryPlacingCurrentObject");
            }
        }
    }
    else
    {
        m_PlacementObject.Place(snapTileLoc, placeData);
    }
}

void InteractorModule::PlaceManipulator::CancelSession()
{
    CallbackData cbd;
    NotifyClient(InteractorModule::Interactor::CNS_SESSION_CANCEL, cbd, m_params);

    bool bRecomputeLightingGrid = false;
    cXObject* pObject = m_PlacementObject.GetObjectInHand();
    if (pObject)
    {
        bRecomputeLightingGrid = false;
        if (pObject->GetObjectLightSource() == kOLS_Lamp || pObject->IsWindow())
        {
            bRecomputeLightingGrid = true;
        }

        EVec2 screenpt(0.0f);
        if (pObject->GetISimInstance())
        {
            screenpt = CalculateArrowPos(pObject->GetISimInstance()->GetObCenter());
        }

        SetNewArrowPosition(screenpt);
        if (m_CURRefID)
        {
            CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "PlaceManipulator::CancelSession");
        }
    }

    m_PlacementObject.Destroy();
    if (bRecomputeLightingGrid)
    {
        RecomputeLightingGrid(NULL);
    }

    SetIsCursorModelEnabled(true);

    if (BlueprintInteractor::m_blueprintMode)
    {
        ExitBlueprintMode();
    }
}

InteractorModule::PlacementObject::PlacementObject()
    : m_ObjInHand(NULL), m_pGridObjLead(NULL), m_bDrawOverrideFlag(false)
{
}

InteractorModule::PlacementObject::~PlacementObject() {}

bool InteractorModule::PlacementObject::SetObjectColor(cXObject* pObject, unsigned char colorindex)
{
    if (!pObject)
    {
        return false;
    }

    ISimInstance* pISimInstance = pObject->GetISimInstance();
    if (pISimInstance)
    {
        pISimInstance->ModifyColor(colorindex);
    }

    pObject->SetColorIndex(colorindex);

    cXMTObject* pMTObject = pObject->GetMTObject();
    if (!pMTObject)
    {
        return true;
    }

    for (pMTObject = pMTObject->GetFirstMultiTileObject(); pMTObject; pMTObject = pMTObject->GetNextMultiTileObject())
    {
        pMTObject->SetColorIndex(colorindex);
        pISimInstance = pMTObject->GetISimInstance();
        if (pISimInstance)
        {
            pISimInstance->ModifyColor(colorindex);
        }
    }

    return true;
}

bool InteractorModule::PlacementObject::CreateNewPlacementObjectFromGuid(unsigned int objectGUID,
                                                                         unsigned char colorindex)
{
    if (m_ObjInHand)
    {
        return false;
    }

    float firevalue = UISimulatorSupport::FireMarshall::GetCompositeFireValue(true);
    if (firevalue > 1.0f)
    {
        return false;
    }

    m_ObjInHand = CreateObjectFromGUID(objectGUID);
    if (m_ObjInHand)
    {
        SetObjectColor(m_ObjInHand, colorindex);
        CreateGridObject(m_ObjInHand->GetLocation(), m_ObjInHand);
        m_bOverrideLocation = m_ObjInHand->GetLocation();
        RecomputeLightingGrid(m_ObjInHand);
    }

    return m_ObjInHand != NULL;
}

bool InteractorModule::PlacementObject::GrabExistingObjectInstanceFromId(short objectId)
{
    cXObject* pObject = GetObjectFromInt16(objectId);
    if (pObject)
    {
        pObject = GetLeadObjectImpl(pObject);
        if (pObject && pObject->UserCanPickup())
        {
            m_ObjInHand = pObject;
            pObject->GetLocation(&m_originalPos);
            m_bOverrideLocation = m_originalPos;
            m_originalDir = m_ObjInHand->GetData(cXObject::kObjDataDirection);
            CreateGridObject(m_originalPos, pObject);
            UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(m_ObjInHand);
            return true;
        }

        E_ASSERT(pObject && pObject->UserCanPickup());
    }

    return false;
}

void InteractorModule::PlacementObject::CreateGridObject(const FTilePt& location, cXObject* pObjectInHand)
{
    BluePrintGrid::SetObjectInHand(pObjectInHand);
    ObjSelector* pGridSelector = GetObjectFolder()->GetSelectorByGUID(kGUID_cursor_tile);

    if (pObjectInHand && pObjectInHand->IsMultiTile())
    {
        cXMTObject* pMTObject = pObjectInHand->GetMTObject()->GetFirstMultiTileObject();
        for (cXMTObject* pMTObj = pMTObject; pMTObj; pMTObj = pMTObj->GetNextMultiTileObject())
        {
            cXMTObject* pGridObject = CreateGridTile(pGridSelector);
            if (!m_pGridObjLead)
            {
                m_pGridObjLead = pGridObject;
            }
        }

        if (pMTObject)
        {
            pMTObject->UserPickup(false);
        }

        if (m_pGridObjLead)
        {
            m_pGridObjLead->Reset(true);
        }

        AssignOffsetsToGridObject(m_pGridObjLead, pMTObject);
        if (m_pGridObjLead->CanPlace(location, 1, NULL, 0))
        {
            m_pGridObjLead->Place(location, 1, NULL, 0);
        }
    }
    else if (pObjectInHand && !pObjectInHand->IsMultiTile())
    {
        m_pGridObjLead = CreateGridTile(pGridSelector);
        if (pObjectInHand)
        {
            pObjectInHand->UserPickup(false);
        }

        if (m_pGridObjLead)
        {
            m_pGridObjLead->Reset(true);
        }

        m_pGridObjLead->fXOff = m_pGridObjLead->fYOff = m_pGridObjLead->fLevelOff = 0;

        if (m_pGridObjLead->CanPlace(location, 1, NULL, 0))
        {
            m_pGridObjLead->Place(location, 1, NULL, 0);
        }
    }

    for (cXMTObject* curObj = m_pGridObjLead->GetFirstMultiTileObject(); curObj;
         curObj = curObj->GetNextMultiTileObject())
    {
        curObj->SetMiscFlag(cXObject::kMF_Initialized, true);
    }

    GlobalDispatch(kCommandObjectCreated, m_pGridObjLead->GetID());
}

cXMTObject* InteractorModule::PlacementObject::CreateGridTile(ObjSelector* pGridSelector)
{
    ObjectModule* pObjectModule = GetObjectModule();
    cXMTObject* pGridObject = new cXMTObject(pGridSelector, m_pGridObjLead, pObjectModule);
    pObjectModule->AddObject(pGridObject, 0);
    InitializeGridObject(pGridObject);
    return pGridObject;
}

void InteractorModule::PlacementObject::DestroyGridObject(cXMTObject*& pLeadGridObject)
{
    BluePrintGrid::SetObjectInHand(NULL);
    if (pLeadGridObject)
    {
        GetObjectModule()->KillObject(pLeadGridObject->GetID());
        pLeadGridObject = NULL;
    }
}

bool InteractorModule::PlacementObject::InitializeGridObject(cXMTObject* pGridObject)
{
    if (!pGridObject)
    {
        return false;
    }

    pGridObject->Initialize();
    GetEORGlobals()->AllocInstance(pGridObject);
    return true;
}

void InteractorModule::PlacementObject::AssignOffsetsToGridObject(cXMTObject* pLeadGridObject,
                                                                  cXObject* pObjectInHandLead)
{
    if (!pLeadGridObject || !pObjectInHandLead)
    {
        return;
    }

    if (!pObjectInHandLead->IsMultiTile())
    {
        return;
    }

    cXMTObject* pLead = pObjectInHandLead->GetMTObject();
    pLead->AssignOffsets();

    for (cXMTObject* pGridObject = pLeadGridObject; pGridObject; pGridObject = pGridObject->fMultiNext)
    {
        if (pLead)
        {
            pGridObject->fXOff = pLead->fXOff;
            pGridObject->fYOff = pLead->fYOff;
            pGridObject->fLevelOff = pLead->fLevelOff;
            pLead = pLead->fMultiNext;
        }
    }
}

void InteractorModule::PlacementObject::Pickup()
{
    if (m_ObjInHand && m_ObjInHand->IsInWorld())
    {
        Globs::s_handlingPlacementObject = true;
        m_ObjInHand->Pickup();
        Globs::s_handlingPlacementObject = false;
    }

    if (m_pGridObjLead && m_pGridObjLead->IsInWorld())
    {
        m_pGridObjLead->Pickup();
    }
}

bool InteractorModule::PlacementObject::IsLegalToPlaceAtLocation(FTilePt& location,
                                                                 InteractorModule::PlacementData& placeData)
{
    if (!m_ObjInHand)
    {
        return false;
    }

    Pickup();
    return InteractorModule::IsLegalToPlaceAtLocation(m_ObjInHand, location, &placeData);
}

void InteractorModule::PlacementObject::Place(const FTilePt& location, InteractorModule::PlacementData& placeData)
{
    if (!m_ObjInHand)
    {
        return;
    }

    bool bCanPlace = m_pGridObjLead->CanPlace(location, 1, NULL, 0);
    if (!bCanPlace)
    {
        return;
    }

    Globs::s_handlingPlacementObject = true;
    if (placeData.m_bPlacedInSlot)
    {
        m_ObjInHand->Place(location, 1, m_ObjInHand->GetObjectFromID(placeData.m_ContainerID), placeData.m_SlotNum);
    }
    else
    {
        m_ObjInHand->Place(location, 1, NULL, 0);
    }
    Globs::s_handlingPlacementObject = false;

    if (m_pGridObjLead)
    {
        m_pGridObjLead->Place(location, 1, NULL, 0);
    }
}

bool InteractorModule::PlacementObject::Drop(InteractorModule::PlacementData* pPlaceData)
{
    if (m_ObjInHand && InteractorModule::FinalUserPlaceObject(m_ObjInHand, pPlaceData) == true)
    {
        m_ObjInHand = NULL;
        DestroyGridObject(m_pGridObjLead);
        ClearDrawOverride();
        return true;
    }

    UISimulatorSupport::play_sound(kSample_ui_out_of_bounds);
    return false;
}

void InteractorModule::PlacementObject::Initialize() { ClearDrawOverride(); }

bool InteractorModule::PlacementObject::CanObjectBeDestroyed()
{ return m_ObjInHand ? InteractorModule::CanObjectBeDestroyed(m_ObjInHand) : false; }

bool InteractorModule::PlacementObject::Destroy()
{
    bool bWasDestroyed = false;
    if (m_ObjInHand)
    {
        Globs::s_handlingPlacementObject = true;
        bWasDestroyed = InteractorModule::DestroyObject(m_ObjInHand);
        Globs::s_handlingPlacementObject = false;
        m_ObjInHand = NULL;
        ClearDrawOverride();
    }

    if (m_pGridObjLead)
    {
        DestroyGridObject(m_pGridObjLead);
    }

    return bWasDestroyed;
}

void InteractorModule::PlacementObject::Reset()
{
    ResetDirection();
    ResetLocation();

    cXObject* pObject = m_ObjInHand;
    if (pObject && (pObject->IsStructure() || pObject->IsDoor() || pObject->IsWindow() || pObject->IsGate()))
    {
        cXMTObject* pMTObj = pObject->GetMTObject();
        if (pMTObj)
        {
            for (cXMTObject* pMTObject = pMTObj->GetFirstMultiTileObject(); pMTObject;
                 pMTObject = pMTObject->GetNextMultiTileObject())
            {
                pMTObject->RunTree(kOEP_userPlacement, 0, NULL);
            }
        }
    }

    if (m_pGridObjLead)
    {
        DestroyGridObject(m_pGridObjLead);
    }

    m_ObjInHand = NULL;
    ClearDrawOverride();
}

void InteractorModule::PlacementObject::ResetDirection()
{
    if (m_ObjInHand)
    {
        Globs::s_handlingPlacementObject = true;
        InteractorModule::SetDirection(m_originalDir, m_ObjInHand);
        Globs::s_handlingPlacementObject = false;
    }
}

void InteractorModule::PlacementObject::SetDirection(int dir)
{
    if (m_ObjInHand)
    {
        Globs::s_handlingPlacementObject = true;
        InteractorModule::SetDirection(dir, m_ObjInHand);
        Globs::s_handlingPlacementObject = false;
    }
}

void InteractorModule::PlacementObject::Rotate(InteractorModule::PlacementObject::RotateDirection dirToRotate)
{
    if (!m_ObjInHand)
    {
        return;
    }

    if (!m_pGridObjLead)
    {
        return;
    }

    int theta = m_ObjInHand->GetData(cXObject::kObjDataDirection);
    if (dirToRotate == CCW)
    {
        theta -= 2;
        theta = (theta < 0) ? kTileDirectionWest : ((theta > kTileDirectionWest) ? kTileDirectionNorth : theta);
    }
    else if (dirToRotate == CW)
    {
        theta += 2;
        theta = (theta < 0) ? kTileDirectionWest : ((theta > kTileDirectionWest) ? kTileDirectionNorth : theta);
    }

    if (theta == m_ObjInHand->GetData(cXObject::kObjDataDirection))
    {
        return;
    }

    FTilePt loc(m_ObjInHand->GetLocation());
    Globs::s_handlingPlacementObject = true;
    if (m_ObjInHand->IsInWorld())
    {
        m_ObjInHand->Pickup();
    }

    if (m_pGridObjLead->IsInWorld())
    {
        m_pGridObjLead->Pickup();
    }

    for (int rotCount = 0; rotCount < kTileDirectionCount; rotCount++)
    {
        if (m_ObjInHand->GetData(cXObject::kObjDataDirection) == theta)
        {
            break;
        }

        m_ObjInHand->Turn(1);
        m_pGridObjLead->Turn(1);

        if (m_ObjInHand->IsMultiTile())
        {
            cXObject* pLeadObject = InteractorModule::GetLeadObjectImpl(m_ObjInHand);
            for (cXMTObject* srch = pLeadObject->GetMTObject(); srch; srch = srch->fMultiNext)
            {
                for (int slotCnt = srch->CountObjectSlots() - 1; slotCnt >= 0; slotCnt--)
                {
                    cXObject* child = srch->GetContainedObject(slotCnt);
                    if (child && !child->IsMultiTile())
                    {
                        child->Turn(1);
                    }
                }
            }
        }
        else
        {
            for (int slotCnt = m_ObjInHand->CountObjectSlots() - 1; slotCnt >= 0; slotCnt--)
            {
                cXObject* child = m_ObjInHand->GetContainedObject(slotCnt);
                if (child && !child->IsMultiTile())
                {
                    child->Turn(1);
                }
            }
        }
    }

    InteractorModule::PlacementData placeData;
    placeData.m_bOrientToContainer = false;
    const ResData* pResData = UISimulatorSupport::GetResDataFromSelector(m_ObjInHand->GetSelector());
    if (pResData && pResData->bIsSink)
    {
        placeData.m_bOrientToContainer = true;
    }

    bool bIsLegalToPlace = IsLegalToPlaceAtLocation(loc, placeData);
    if (bIsLegalToPlace)
    {
        if (placeData.m_bPlacedInSlot)
        {
            m_ObjInHand->Place(loc, 1, m_ObjInHand->GetObjectFromID(placeData.m_ContainerID), placeData.m_SlotNum);
            m_ObjInHand->ForceLocation();
        }
        else
        {
            m_ObjInHand->Place(loc, 1, NULL, 0);
            m_ObjInHand->ForceLocation();
        }
    }
    else
    {
        Place(loc, placeData);
    }

    Globs::s_handlingPlacementObject = false;
    if (m_pGridObjLead->CanPlace(loc, m_pGridObjLead->GetLevel(), NULL, 0))
    {
        m_pGridObjLead->Place(loc, m_pGridObjLead->GetLevel(), NULL, 0);
    }

    AssignOffsetsToGridObject(m_pGridObjLead, m_ObjInHand);
    OrientObjectInstance(m_ObjInHand);
}

void InteractorModule::PlacementObject::ResetLocation()
{
    InteractorModule::PlacementData placeData;
    bool bIsLegalToPlace = IsLegalToPlaceAtLocation(m_originalPos, placeData);
    Pickup();

    if (bIsLegalToPlace)
    {
        if (m_ObjInHand->IsMultiTile())
        {
            cXMTObject* mtobj = m_ObjInHand->GetMTObject();
            for (mtobj = mtobj->GetFirstMultiTileObject(); mtobj; mtobj = mtobj->GetNextMultiTileObject())
            {
                mtobj->EnableSim(true);
                mtobj->SetHilite(mtobj->GetHilite() & ~1);
            }
        }

        if (placeData.m_bPlacedInSlot)
        {
            m_ObjInHand->Place(m_originalPos, 1, m_ObjInHand->GetObjectFromID(placeData.m_ContainerID),
                               placeData.m_SlotNum);
        }
        else
        {
            m_ObjInHand->Place(m_originalPos, 1, NULL, 0);
        }
        InteractorModule::UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(m_ObjInHand);
    }
    else
    {
        if (placeData.m_bPlacedInSlot)
        {
            m_ObjInHand->Place(m_originalPos, 1, m_ObjInHand->GetObjectFromID(placeData.m_ContainerID),
                               placeData.m_SlotNum);
        }
        else
        {
            m_ObjInHand->Place(m_originalPos, 1, NULL, 0);
        }
        InteractorModule::UpdateAllObjectsInWorldAfterFirstPickupOrFinalPlace(m_ObjInHand);
    }

    InteractorModule::ShadeModelToShowValidState(m_ObjInHand, true);
}

void InteractorModule::PlacementObject::SetShaderToValidState(bool bIsValidState)
{
    if (!m_ObjInHand)
    {
        return;
    }

    InteractorModule::ShadeModelToShowValidState(m_ObjInHand, bIsValidState);
    if (m_ObjInHand->IsMultiTile())
    {
        cFixedWorld* world = GetFixedWorld();
        FTilePt firstLoc(m_ObjInHand->GetLocation());

        for (cXMTObject* pCurrentObject = m_pGridObjLead->GetFirstMultiTileObject(); pCurrentObject;
             pCurrentObject = pCurrentObject->GetNextMultiTileObject())
        {
            bool bIsValid = bIsValidState;
            if (!bIsValidState)
            {
                FTilePt curLoc(firstLoc);
                curLoc += FTilePt(pCurrentObject->fXOff, pCurrentObject->fYOff);
                if (!world->OutOfBounds(CTilePt(curLoc, 0)) && world->IsBuildable(CTilePt(curLoc, 0)))
                {
                    bIsValid = true;
                }
            }

            ISimInstance* pCurrentInstance = pCurrentObject->GetISimInstance();
            pCurrentInstance->SetHighlight(kCursFlagPlacementValid, bIsValid);
            pCurrentInstance->SetHighlight(kCursFlagPlacementError, !bIsValid);
        }
    }
    else
    {
        for (cXMTObject* pCurrentObject = m_pGridObjLead->GetFirstMultiTileObject(); pCurrentObject;
             pCurrentObject = pCurrentObject->GetNextMultiTileObject())
        {
            ISimInstance* pCurrentInstance = pCurrentObject->GetISimInstance();
            pCurrentInstance->SetHighlight(kCursFlagPlacementValid, bIsValidState);
            pCurrentInstance->SetHighlight(kCursFlagPlacementError, !bIsValidState);
        }
    }
}
