#include "target/game/interactor/raymanipulator.h"
#include "target/game/interactor/interactortypes.h"
#include "target/game/esim.h"
#include "target/game/gamedata.h"
#include "target/game/global.h"
#include "target/game/camera.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/iobjectman.h"
#include "target/game/level/e_rlevel.h"
#include "target/game/level/e_istaticmodel.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/graphics/e_3dwindow.h"
#include "common/engine/graphics/e_animcontroller.h"
#include "common/base/core/e_bound3.h"
#include "common/base/core/e_mat4.h"
#include "common/base/core/e_nodelist.h"
#include "target/game/simulator/core/object.h"
#include "target/game/assets/skeleton_enums.h"
#include <float.h>

#if defined(EA_PLATFORM_REVOLUTION)
static const int kRayManipulatorCursorLeft = -50;
static const int kRayManipulatorCursorRight = SCREEN_WIDTH + 20;
static const int kRayManipulatorCursorTop = -35;
static const int kRayManipulatorCursorBottom = SCREEN_HEIGHT + 20;
#else
static const int kRayManipulatorCursorLeft = 128;
static const int kRayManipulatorCursorRight = SCREEN_WIDTH - 128;
static const int kRayManipulatorCursorTop = 128;
static const int kRayManipulatorCursorBottom = SCREEN_HEIGHT - 128;
#endif

InteractorModule::RayManipulator::RayManipulator()
    : m_RayIntersectPos(EVec3(0.0f, 0.0f, -1.0f))
    , m_LastSelectedRayIntersectPos(EVec3(0.0f, 0.0f, -1.0f))
    , m_bResetArrow(false)
    , m_bObjectHighlighted(false)
    , m_RayDirectionLast(0.0f)
    , m_NearestWall(NULL)
    , m_FloorPosScaleFactor(5.0f)
    , m_CameraSpeedScaleFactor(2.0f)
    , m_ScreenWidth(SCREEN_WIDTH)
    , m_ScreenHeight(SCREEN_HEIGHT)
    , m_TextureWidth(128)
    , m_TextureHeight(64)
    , m_TextureDepth(32)
    , m_cameraPanningSpeed(10.0f)
    , m_LotScaleFactor(0.1f)
    , m_MinimumCameraTurnRadius(6.0f)
    , m_CursorTracker(kRayManipulatorCursorLeft,
                      kRayManipulatorCursorRight,
                      kRayManipulatorCursorTop,
                      kRayManipulatorCursorBottom)
    , m_FloorOffset(0.0f)
{
    Initialize();
    ResetCursor();
}

InteractorModule::RayManipulator::~RayManipulator() {}

void InteractorModule::RayManipulator::SetCameraRotationPoint(const EVec3& p) { m_CameraRotationPoint = p; }

void InteractorModule::RayManipulator::Initialize()
{
    m_RayPicker.SetMultisamplingOn(true);
    ResetCursor();
}

void InteractorModule::RayManipulator::ParseControls()
{
    m_bStickCentered[kCameraStick] = false;
    m_bStickCentered[kMoveStick] = false;

    if (fabsf(m_StickInputValueRead[kMoveStick].x) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold &&
        fabsf(m_StickInputValueRead[kMoveStick].y) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold)
    {
        m_bStickCentered[kMoveStick] = true;
    }

    if (fabsf(m_StickInputValueRead[kCameraStick].x) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold &&
        fabsf(m_StickInputValueRead[kCameraStick].y) < ESimsCam::s_newControlParms.m_cursorOffSimThreshold)
    {
        m_bStickCentered[kCameraStick] = true;
    }
}

void InteractorModule::RayManipulator::Update(float dt)
{
    Interactor::Update(dt);

    if (m_bResetArrow)
    {
        ResetCursor();
    }

    CastRay();
    CalculateCameraRotationPoint();
    ParseControls();

    m_bIsPanningMode = IsCmdDown(ECTRL_CMD_PAN);
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorTracker.Update(m_StickInputValueRead[kMoveStick], m_CursorPoint, m_CameraDelta, m_bIsPanningMode,
                           m_ControllerCursorPosition);
#else
    m_CursorTracker.Update(m_StickInputValueRead[kMoveStick], m_CursorPoint, m_CameraDelta, m_bIsPanningMode,
                           EVec2(0.0f));
#endif

    if (m_bIsPanningMode && !kHasControllerCursor)
    {
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Panning);
    }
    else
    {
        CURTarget::Instance()->SetCursorState(m_BaseCursorState);
    }

    UpdateCameraPosition();
    UpdateInteractorOnFloorPosition();
}

void InteractorModule::RayManipulator::SetNewArrowPosition(const EVec2& newPos)
{
    m_CursorTracker.SetCursor(newPos.x, newPos.y);
    m_CursorPoint = newPos;
}

void InteractorModule::RayManipulator::ResetCursor()
{
    m_CursorTracker.SetCursor(m_ScreenWidth / 2.0f, m_ScreenHeight / 2.0f);
    m_bResetArrow = false;
    m_CursorTracker.Reset();
}

void InteractorModule::RayManipulator::CastRay()
{
    EVec2 current_screen_pos(m_CursorPoint.x / m_ScreenWidth, m_CursorPoint.y / m_ScreenHeight);
    EVec3 ray_dir;
    _globals.TransformToWorld(current_screen_pos, ray_dir);
    m_RayDirectionLast = ray_dir;

    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return;
    }

    EVec3 cam_pos(win->m_lookPos);
    EVec3 hit_pos;
    float tBest = kMaxRayLength;

    float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
    float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
    int lotId = _globals._pCurHouse->GetLotNum() - 1;
    float k_z = InteractorVisualizer::s_gridDrawOffset[lotId];
    EBound3 worldBB;
    worldBB.vMin = EVec3(0.0f, 0.0f, k_z);
    worldBB.vMax = EVec3(xSize, ySize, xSize);

    RayPicker::IntersectRayAABB(EVec3(cam_pos), ray_dir, worldBB, tBest, hit_pos);
    m_RayIntersectPos = hit_pos;
}

void InteractorModule::RayManipulator::CalculateCameraRotationPoint()
{
    if (!m_pCamera)
    {
        return;
    }

    float cam_zoom_ratio = m_pCamera->GetCurZoomRatio();
    cam_zoom_ratio += 1.0f;
    cam_zoom_ratio = 1.0f / cam_zoom_ratio;
    float distance_in_front_of_cam = 2.0f * (cam_zoom_ratio * m_MinimumCameraTurnRadius);
    m_CameraRotationPoint = GetPositionAlongCamZ(distance_in_front_of_cam);
    ClampPosToLot(m_CameraRotationPoint, NULL);
}

void InteractorModule::RayManipulator::ClampPosToLot(EVec3& posToUpdate, float* scale_lot_down)
{
    float xSize = Globs::pFixedWorld->GetYSize() - 1.0f;
    float ySize = Globs::pFixedWorld->GetXSize() - 1.0f;
    float scale = scale_lot_down ? *scale_lot_down : m_LotScaleFactor;

    float x_max = xSize - scale * xSize;
    float x_min = 1.0f + scale * xSize;
    float y_max = ySize - scale * ySize;
    float y_min = 1.0f + scale * ySize;

    posToUpdate[0] = (posToUpdate[0] < x_min) ? x_min : ((posToUpdate[0] > x_max) ? x_max : posToUpdate[0]);
    posToUpdate[1] = (posToUpdate[1] < y_min) ? y_min : ((posToUpdate[1] > y_max) ? y_max : posToUpdate[1]);

    int lotId = _globals._pCurHouse->GetLotNum() - 1;
    float k_z = InteractorVisualizer::s_gridDrawOffset[lotId];
    posToUpdate[2] = k_z;
}

void InteractorModule::RayManipulator::ResetArrow() { m_bResetArrow = true; }

EVec3 InteractorModule::RayManipulator::GetPositionAlongCamZ(float dist)
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return EVec3(0.0f, 0.0f, 0.0f);
    }

    EVec3 cam_pos(win->m_lookPos);
    EMat4 cam_matrix(win->m_mLookAtPos);
    EVec3 camera_z_axis;
    camera_z_axis = cam_matrix[2];
    camera_z_axis = -camera_z_axis;
    camera_z_axis.z = 0.0f;

    EVec3 pos(cam_pos);
    pos += camera_z_axis * dist;
    pos.z = 0.0f;
    return pos;
}

void InteractorModule::RayManipulator::UpdateCameraPosition()
{
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return;
    }

    if (!m_pCamera)
    {
        return;
    }

    float cam_acc = m_cameraPanningSpeed * _dt;
    float f_delta_x = m_CameraDelta.x * cam_acc;
    float f_delta_y = m_CameraDelta.y * cam_acc;
    f_delta_y = -f_delta_y;

    EMat4 cam_matrix(win->m_mLookAtPos);
    EVec3 camera_x_axis;
    EVec3 camera_z_axis;
    camera_x_axis = cam_matrix[0];
    camera_z_axis = cam_matrix[2];

    float scale_factor = GetCameraSpeedScaledByZoom();
    EVec3 delta_x_axis;
    delta_x_axis = camera_x_axis * (scale_factor * f_delta_x);
    delta_x_axis.z = 0.0f;
    EVec3 delta_z_axis;
    delta_z_axis = camera_z_axis * (scale_factor * f_delta_y);
    delta_z_axis.z = 0.0f;

    EVec3 final_offset = delta_x_axis + delta_z_axis;
    EVec3 camera_target_look_at(m_pCamera->GetTarget());
    camera_target_look_at += final_offset;
    ClampPosToLot(camera_target_look_at, NULL);

    if (m_bStickCentered[kMoveStick] != true || m_bStickCentered[kCameraStick])
    {
        m_pCamera->SetTarget(camera_target_look_at);
    }
}

float InteractorModule::RayManipulator::GetCameraSpeedScaledByZoom()
{
    float cam_zoom_ratio = m_pCamera->GetCurZoomRatio();
    cam_zoom_ratio += 1.0f;
    float scale_factor = (m_CameraSpeedScaleFactor / 2.0f) * cam_zoom_ratio;
    return scale_factor;
}

bool InteractorModule::RayManipulator::UpdateInteractorOnFloorPosition()
{
    m_pos = m_RayIntersectPos;
    return true;
}

float InteractorModule::RayManipulator::GetDistanceToLastSelection() const
{
    EVec3 delta(m_RayIntersectPos);
    delta -= m_LastSelectedRayIntersectPos;
    return delta.Mag();
}

void InteractorModule::RayManipulator::UpdateFloorOffset(float floorOffset) { m_FloorOffset = floorOffset; }

void InteractorModule::RayManipulator::UpdateObjectGrabOffset(const EVec3&) {}

bool InteractorModule::RayManipulator::SimInstanceHitAABB(const EVec3& ray_dir,
                                                          const EVec3& cam_pos,
                                                          ISimInstance* instance,
                                                          EVec3& out_hit_pos,
                                                          float& out_hit_dist)
{
    EBoundSphere sphere;
    EBound3 currentBounds;
    if (instance->GetXOb()->IsPerson())
    {
        ESim* sim = (ESim*)instance;
        bool model_loaded = sim->GetIsModelLoaded();
        bool is_changing = sim->GetIsChangingOutfit();
        if (!model_loaded || is_changing)
        {
            return false;
        }

        EVec3 sim_pos;
        EMat4 TempMat;
        int node_count = instance->GetAnimController()->GetNodeCount();
        if (node_count > kAdultNode_Bip01_Spine)
        {
            instance->GetAnimController()->CalcNodeOrient(kAdultNode_Bip01_Spine, TempMat);
            sim_pos = TempMat[3];
        }
        else
        {
            instance->GetPos(sim_pos);
        }

        EVec3 min_corner(sim_pos.x - kSimPickHalfSize, sim_pos.y - kSimPickHalfSize, sim_pos.z - kSimPickHalfSize);
        EVec3 max_corner(kSimPickHalfSize + sim_pos.x, kSimPickHalfSize + sim_pos.y, kSimPickHalfSize + sim_pos.z);
        currentBounds.vMin = min_corner;
        currentBounds.vMax = max_corner;
    }
    else
    {
        float elevation;
        currentBounds = instance->GetBounds();
        if (ERLevel::FindOuterLotIntersectionDown(((EIStaticModel*)instance)->GetOrient()[3], kOuterLotRayStartHeight,
                                                  elevation, &instance->m_lastElevationHit))
        {
            currentBounds.vMin.z += elevation;
            currentBounds.vMax.z += elevation;
        }
    }

    currentBounds.CalcBoundSphere(sphere);
    if (sphere.radius < kMinPickRadius)
    {
        sphere.radius = kMinPickRadius;
    }
    currentBounds.Compute(sphere);
    bool obj_hit = RayPicker::IntersectRayAABB(cam_pos, ray_dir, currentBounds, out_hit_dist, out_hit_pos);
    return obj_hit;
}

bool InteractorModule::RayManipulator::RaySceneObjectsIntersectTest(EIObjectMan* objMan)
{
    static int frame_number = 0;
    frame_number++;
    frame_number %= RayPicker::kTestInterval;
    if (frame_number != 0)
    {
        return false;
    }

    EVec2 current_screen_pos(m_CursorPoint.x / m_ScreenWidth, m_CursorPoint.y / m_ScreenHeight);
    EVec3 ray_dir;
    _globals.TransformToWorld(current_screen_pos, ray_dir);
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return false;
    }

    if (!m_pCamera)
    {
        return false;
    }

    m_RayHitObjectList.clear();
    m_FinalObjectsHitByRay.clear();
    m_vNearestWalls.clear();
    m_NearestWall = NULL;

    EVec3 cam_pos(win->m_lookPos);
    TNodeList<ISimInstance*> allObjects(true);
    objMan->GetObjects(allObjects);
    float nearest_distance = FLT_MAX;
    EVec3 hit_pos;

    for (NLIteratorPtrType* i = allObjects.Head(); i; i = ENodeList::Next(i))
    {
        ISimInstance* instance = TNodeList<ISimInstance*>::GetData(i);
        instance->SetHighlight(kCursFlagHighlightPlayer1, false);

        float hit_dist = FLT_MAX;
        bool obj_hit = SimInstanceHitAABB(ray_dir, cam_pos, instance, hit_pos, hit_dist);

        float near_plane = m_pCamera->GetNearPlane();
        if (obj_hit && hit_dist != 0.0f && !instance->IsHidden() && hit_dist > near_plane)
        {
            cXObject* pObj = instance->GetXOb();
            if (pObj && pObj->UserCanPickup() == true && pObj->GetData(cXObject::kObjDataHidden) == 0)
            {
                m_RayHitObjectList.push_back(instance);
            }
        }

        if (obj_hit && hit_dist < nearest_distance && hit_dist != 0.0f && !instance->IsHidden() &&
            hit_dist > near_plane)
        {
            nearest_distance = hit_dist;
        }
    }

    float dist = -1.0f;
    EInstance* nearest_wall = m_RayPicker.FindClosestArchitectureHit(m_pCamera, (int)m_CursorPoint.x,
                                                                     (int)m_CursorPoint.y, dist, m_vNearestWalls, true);
    m_NearestWall = (EIWallPart*)nearest_wall;

    bool rayPickerHitWall = false;
    bool rayPickerHitFloor = false;
    m_RayPicker.CreateImageMultiSampled(m_RayHitObjectList, m_CursorPoint.x, m_CursorPoint.y, m_vNearestWalls,
                                        m_FinalObjectsHitByRay, rayPickerHitFloor, rayPickerHitWall);

    if (m_FinalObjectsHitByRay.empty())
    {
        m_bObjectHighlighted = false;
        CURTarget::Instance()->SetCursorHighlight(false);
        return false;
    }

    m_bObjectHighlighted = false;
    cXObject* pSelectedObject = NULL;
    if (_gd.m_pH2DTarget && _gd.m_pH2DTarget->m_pActionMenu)
    {
        pSelectedObject = _gd.m_pH2DTarget->m_pActionMenu->GetSelectedObject();
    }

    if (pSelectedObject)
    {
        ISimInstance* pSelectedInstance = pSelectedObject->GetISimInstance();
        if (pSelectedInstance)
        {
            pSelectedInstance->SetHighlight(kCursFlagHighlightPlayer1, true);
        }
    }
    else
    {
        for (ISimInstance** it = m_FinalObjectsHitByRay.begin(); it != m_FinalObjectsHitByRay.end(); ++it)
        {
            ISimInstance* closest_instance = *it;
            if (!closest_instance)
            {
                continue;
            }

            m_bObjectHighlighted = true;
            closest_instance->SetHighlight(kCursFlagHighlightPlayer1, true);
            CURTarget::Instance()->SetCursorHighlight(true);
        }
    }

    return true;
}

EInstance* InteractorModule::RayManipulator::FindClosestWall(EVec3& hit_point, bool force)
{
    if (!force)
    {
        static int frame_number = 0;
        frame_number++;
        frame_number %= RayPicker::kTestInterval;
        if (frame_number != 0)
        {
            hit_point = m_PreviousWallHitPos;
            return (EInstance*)m_NearestWall;
        }
    }

    m_RayHitObjectList.clear();
    m_FinalObjectsHitByRay.clear();
    m_vNearestWalls.clear();
    m_NearestWall = NULL;
    m_FinalObjectsHitByRayWithWalls.clear();

    if (!m_pCamera)
    {
        return NULL;
    }

    float dist = -1.0f;
    m_RayPicker.FindClosestArchitectureHit(m_pCamera, (int)m_CursorPoint.x, (int)m_CursorPoint.y, dist, m_vNearestWalls,
                                           false);
    if (m_vNearestWalls.empty())
    {
        return NULL;
    }

    float hit_dist = -1.0f;
    EInstance* nearest_wall = m_RayPicker.FindClosestBasedOnBBox(m_vNearestWalls, m_pCamera, (int)m_CursorPoint.x,
                                                                 (int)m_CursorPoint.y, hit_dist, hit_point);
    m_NearestWall = (EIWallPart*)nearest_wall;
    m_PreviousWallHitPos = hit_point;
    return nearest_wall;
}

EInstance* InteractorModule::RayManipulator::FindClosestWallMultiSampled(EVec3& hit_point)
{
    m_RayHitObjectList.clear();
    m_FinalObjectsHitByRay.clear();
    m_vNearestWalls.clear();
    m_NearestWall = NULL;
    m_FinalObjectsHitByRayWithWalls.clear();

    if (!m_pCamera)
    {
        return NULL;
    }

    float dist = -1.0f;
    m_RayPicker.FindClosestArchitectureHit(m_pCamera, (int)m_CursorPoint.x, (int)m_CursorPoint.y, dist, m_vNearestWalls,
                                           true);
    if (m_vNearestWalls.empty())
    {
        return NULL;
    }

    bool rayPickerHitWall = false;
    bool rayPickerHitFloor = false;
    m_RayPicker.CreateImageMultiSampledWithWalls(m_RayHitObjectList, m_CursorPoint.x, m_CursorPoint.y, m_vNearestWalls,
                                                 m_FinalObjectsHitByRayWithWalls, rayPickerHitFloor, rayPickerHitWall);
    if (!rayPickerHitWall || m_FinalObjectsHitByRayWithWalls.empty())
    {
        return NULL;
    }

    float hit_dist = -1.0f;
    EInstance* nearest_wall = m_RayPicker.FindClosestBasedOnBBox(
        m_FinalObjectsHitByRayWithWalls, m_pCamera, (int)m_CursorPoint.x, (int)m_CursorPoint.y, hit_dist, hit_point);
    m_NearestWall = (EIWallPart*)nearest_wall;
    m_PreviousWallHitPos = hit_point;
    return nearest_wall;
}

EVec3 InteractorModule::RayManipulator::GetWallCorner(EInstance* instance, const EVec3& hit_pos)
{
    EVec3 corner;
    EBound3 mBound(instance->GetBounds());

    EVec3 bbox_max(mBound.vMax);
    EVec3 bbox_min(mBound.vMin);
    bbox_max.z = 0.0f;
    bbox_min.z = 0.0f;

    EVec3 final_hit_pos(hit_pos);
    final_hit_pos.z = 0.0f;
    EVec3 hit_to_min = final_hit_pos - bbox_min;
    float dist_to_min = hit_to_min.Mag();
    EVec3 hit_to_max = final_hit_pos - bbox_max;
    float dist_to_max = hit_to_max.Mag();

    if (dist_to_min < dist_to_max)
    {
        corner = bbox_min;
    }
    else
    {
        corner = bbox_max;
    }

    corner.z = 0.0f;
    return corner;
}

EVec2 InteractorModule::RayManipulator::CalculateArrowPos(const EVec3& world_pos)
{
    EVec2 screen_loc(0.5f, 0.5f);
    E3DWindow* win = _globals.GetWin();
    if (!win)
    {
        return screen_loc;
    }

    bool in_front_of_cam = win->TransformToScreen(world_pos, screen_loc);
    if (!in_front_of_cam)
    {
        screen_loc.x = m_ScreenWidth / 2.0f;
        screen_loc.y = m_ScreenHeight / 2.0f;
        return screen_loc;
    }

    screen_loc.x *= m_ScreenWidth;
    screen_loc.x = eastl::min(screen_loc.x, m_ScreenWidth);
    screen_loc.y *= m_ScreenHeight;
    screen_loc.y = eastl::min(screen_loc.y, m_ScreenHeight);
    return screen_loc;
}

EVec2 InteractorModule::RayManipulator::GetArrowPos()
{
    EVec2 screen_pos(m_CursorPoint.x / m_ScreenWidth, m_CursorPoint.y / m_ScreenHeight);
    return screen_pos;
}

bool InteractorModule::RayManipulator::IsCmdDown(unsigned int ectrlcmd) const
{
    EController* pCtrl = _pCtrlMan->GetController(GetPlayerId());
    if (!pCtrl)
    {
        return false;
    }

    InteractorInputManager* pIIM = InteractorManager::GetSingleton()->GetInputManager();
    if (!pIIM)
    {
        return false;
    }

    InteractorInputManager::InstanceData* pInstanceData = pIIM->GetSessionData(GetPlayerId());
    if (!pInstanceData)
    {
        return false;
    }

    unsigned int filterId = pInstanceData->GetControllerFilterId();
    return pCtrl->GetCmdDown(ectrlcmd, filterId);
}

bool InteractorModule::RayManipulator::AllowCursorNavigate() const
{
    bool allowed = m_blueprintMode;
#if defined(EA_PLATFORM_REVOLUTION)
    allowed |= m_bIsPanningMode;
#endif
    return allowed;
}

void InteractorModule::RayManipulator::GetInteractorInfo(InteractorModule::InteractorInfo& info)
{
    info.m_floorPos.x = m_pos.x;
    info.m_floorPos.y = m_pos.y;
    info.m_extents = m_extents;
    info.m_extents.y = m_pos.z;
}
