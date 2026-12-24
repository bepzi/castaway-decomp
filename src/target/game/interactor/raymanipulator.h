#ifndef TARGET_GAME_INTERACTOR_RAYMANIPULATOR_H
#define TARGET_GAME_INTERACTOR_RAYMANIPULATOR_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/blueprintmode.h"
#include "target/game/interactor/interactor.h"
#include "target/game/interactor/raypicker.h"

class EIObjectMan;
class EIWallPart;
class EInstance;
class EVec2;
class EVec3;
class ISimInstance;
namespace InteractorModule
{
    struct InteractorInfo;
}

static const int kWallAngleStep = 45; // in degrees
static const float kDiagonalTolerance = 0.001f;

namespace InteractorModule
{
    class RayManipulator : public InteractorModule::BlueprintInteractor
    {
    public:
        virtual ~RayManipulator();
        virtual void Update(float dt);
        virtual void GetInteractorInfo(InteractorModule::InteractorInfo& info);
        virtual void UpdateObjectGrabOffset(const EVec3&);
        RayManipulator();
        void SetCameraRotationPoint(const EVec3& p);
        void Initialize();
        void ParseControls();
        void SetNewArrowPosition(const EVec2& newPos);
        void ResetCursor();
        void CastRay();
        void CalculateCameraRotationPoint();
        void ClampPosToLot(EVec3& posToUpdate, float* scale_lot_down);
        void ResetArrow();
        EVec3 GetPositionAlongCamZ(float dist);
        void UpdateCameraPosition();
        float GetCameraSpeedScaledByZoom();
        bool UpdateInteractorOnFloorPosition();
        void UpdateFloorOffset(float floorOffset);
        bool SimInstanceHitAABB(const EVec3& ray_dir,
                                const EVec3& cam_pos,
                                ISimInstance* instance,
                                EVec3& out_hit_pos,
                                float& out_hit_dist);
        bool RaySceneObjectsIntersectTest(EIObjectMan* objMan);
        EInstance* FindClosestWall(EVec3& hit_point, bool force);
        EInstance* FindClosestWallMultiSampled(EVec3& hit_point);
        EVec3 GetWallCorner(EInstance* instance, const EVec3& hit_pos);
        EVec2 CalculateArrowPos(const EVec3& world_pos);
        EVec2 GetArrowPos();
        bool IsCmdDown(unsigned int ectrlcmd) const;
        bool AllowCursorNavigate() const;
        const EVec3& GetCameraRotationPoint() const { return m_CameraRotationPoint; }

        float GetDistanceToLastSelection() const;
        bool CurrentHitPointisValid() const { return m_RayIntersectPos.z >= 0.0f; }

    private:
        EVec3 m_RayIntersectPos;
        EVec3 m_LastSelectedRayIntersectPos;
        bool m_bResetArrow;
        bool m_bObjectHighlighted;
        EVec3 m_RayDirectionLast;
        RayPicker m_RayPicker;
        float m_MaxCursorSpeed;
        EVec3 m_CameraRotationPoint;
        EVec3 m_PreviousWallHitPos;
        float m_CurrentCursorSpeed;
        eastl::vector<ISimInstance*, eastl::allocator> m_RayHitObjectList;
        eastl::vector<ISimInstance*, eastl::allocator> m_FinalObjectsHitByRay;
        EIWallPart* m_NearestWall;
        eastl::vector<EInstance*, eastl::allocator> m_vNearestWalls;
        eastl::vector<EInstance*, eastl::allocator> m_FinalObjectsHitByRayWithWalls;
        float m_FloorPosScaleFactor;
        float m_CameraSpeedScaleFactor;
        float m_ScreenWidth;
        float m_ScreenHeight;
        unsigned short m_TextureWidth;
        unsigned short m_TextureHeight;
        unsigned char m_TextureDepth;
        float m_cameraPanningSpeed;
        float m_LotScaleFactor;
        float m_MinimumCameraTurnRadius;
        InteractorModule::CursorMovementTracker m_CursorTracker;
        EVec2 m_CursorPoint;

    protected:
        EVec2 m_CameraDelta;
        float m_FloorOffset;
        bool m_bIsPanningMode;
    };
} // namespace InteractorModule

#endif
