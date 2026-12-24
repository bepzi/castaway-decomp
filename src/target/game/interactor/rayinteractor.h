#ifndef TARGET_GAME_INTERACTOR_RAYINTERACTOR_H
#define TARGET_GAME_INTERACTOR_RAYINTERACTOR_H

#include <EASTL/allocator.h>
#include <EASTL/vector.h>
#include "common/base/core/e_vec2.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/physics.h"
#include "target/game/plumbbobowner.h"
#include "target/game/interactor/raypicker.h"

class EIObjectMan;
class EIWallPart;
class EInstance;
class EVec3;
class ISimInstance;
class Interaction;
namespace InteractorModule
{
    struct InteractorInfo;
}
namespace InteractorModule
{
    class InteractorVisualizer;
}
class PlumbBob;

namespace InteractorModule
{
    class RayInteractor : public InteractorModule::Interactor, public PlumbBobOwner
    {
    public:
        enum RayInteractorState
        {
            FOLLOWING_SIM = 0,
            FREE_MOVE = 1,
            WAITING_FOR_MENU = 2
        };

    public:
        virtual ~RayInteractor();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams*);
        virtual void OnStop();
        virtual void Update(float delta);
        virtual void GetInteractorInfo(InteractorModule::InteractorInfo& info);
        virtual void UpdateObjectHighlights(EIObjectMan* objMan);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void ResetInputState();
        virtual float GetSelectionRadius();
        virtual bool ChooseAction(Interaction* pAction);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& v);
        virtual void Draw(InteractorModule::InteractorVisualizer& v);
        virtual void ResetSnapTimer();
        RayInteractor();
        void ParseControls();
        bool CurrentHitPointisValid() const;
        void SetPlumbBob(PlumbBob* pPlumbBob);
        void ImmediatelyCutCursorAndCameraToPos(const EVec3& pos);
        void ResetCursor();
        void ExecuteActionMenu();
        void ReturnPlumbobToSim(PlumbBob*, EVec3&);
        bool IsSimulatorPaused();
        void SetupCamera();
        void CastRay();
        void ClearObjectHighlights(EIObjectMan* objMan);
        bool RaySceneObjectsIntersectTest(EIObjectMan* objMan);
        void UpdateCameraPosition();
        bool UpdateInteractorOnFloorPosition();
        void MoveToNewSim(const EVec3& new_sim_pos);
        float GetCameraSpeedScaledByZoom();
        EVec3 GetPositionAlongCamZ(float dist);
        void CalculateCameraRotationPoint();
        void ClampPosToLot(EVec3& posToUpdate, float* scale_lot_down);
        static InteractorModule::RayInteractor* GetSingleton() { return m_SingletonRayInteractor; }
        void SetupCutToSim() { m_bSetupCutToSimWasRequested = true; }
        unsigned int TakePlumbBobShadowId()
        {
            unsigned int id = m_savePlumbBobShadowId;
            m_savePlumbBobShadowId = -1;
            return id;
        }
        const EVec3& GetCameraRotationPoint() const { return m_CameraRotationPoint; }
        EVec3& GetCurrentIntersectPos() { return m_RayIntersectPos; }

    private:
        float m_time;
        float m_timeToSnap;
        bool m_bSetupCutToSimWasRequested;
        bool m_bRequestedImmediateCutTo;
        unsigned int m_savePlumbBobShadowId;
        bool m_bPlumbBobParticlesInitialized;
        bool m_bPlumbBobReturnHasStarted;
        PlumbBob* m_pPlumbBob;
        Physics m_physics;
        InteractorModule::RayInteractor::RayInteractorState m_state;
        EVec3 m_lastRumbleWell;
        EVec3 m_RayIntersectPos;
        EVec3 m_LastSelectedRayIntersectPos;
        bool m_bSquareKeyPressed;
        bool m_bResetArrow;
        bool m_bObjectHighlighted;
        eastl::vector<ISimInstance*, eastl::allocator> m_RayHitObjectList;
        eastl::vector<ISimInstance*, eastl::allocator> m_FinalObjectsHitByRay;
        EIWallPart* m_NearestWall;
        eastl::vector<EInstance*, eastl::allocator> m_vNearestWalls;
        EVec3 m_RayDirectionLast;
        RayPicker m_RayPicker;
        bool m_simSwitcherMode;
        int m_simSwitcherCountDown;
        bool m_bCursorPointsToGround;
#if defined(EA_PLATFORM_REVOLUTION)
        bool m_bCameraSetup;
#endif

    public:
        EVec3 m_CameraRotationPoint;
        InteractorModule::CursorMovementTracker m_CursorTracker;
        EVec2 m_CursorPoint;
        EVec2 m_CameraDelta;

        static const float s_beamStartGrowTime;
        static const float s_beamGrowDuration;
        static const float m_closeToSimThreshold;
        static EVec3 s_invalidPos;
        static const float s_distanceToCutAfterSelect2;
        static InteractorModule::RayInteractor* m_SingletonRayInteractor;
        static float m_FloorPosScaleFactor;
        static float m_CameraSpeedScaleFactor;
        static float m_ScreenWidth;
        static float m_ScreenHeight;
        static const unsigned short m_TextureWidth;
        static const unsigned short m_TextureHeight;
        static const unsigned char m_TextureDepth;
        static float m_sCameraPanningSpeed;
        static float m_LotScaleFactor;
        static float m_sMinimumCameraTurnRadius;
    };
} // namespace InteractorModule

#endif
