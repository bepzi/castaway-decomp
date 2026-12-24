#ifndef TARGET_GAME_INTERACTOR_OBJECTMANIPULATOR_H
#define TARGET_GAME_INTERACTOR_OBJECTMANIPULATOR_H

#include "target/game/interactor/interactor.h"
#include "target/game/simulator/core/tiles.h"
#include "common/base/core/e_vec3.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/interactor/raymanipulator.h"

class EIObjectMan;
class EVec3;
class FTilePt;
namespace InteractorModule
{
    class InteractorVisualizer;
}
namespace InteractorModule
{
    struct PlacementData;
}
namespace InteractorModule
{
    class PlacementObject;
}
namespace InteractorModule
{
    struct UndoRedoCommand;
}
class ObjSelector;
namespace UISimulatorSupport
{
    class FireMarshall;
}
class cXMTObject;
class cXObject;

namespace InteractorModule
{
    class PlacementObject
    {
    public:
        enum RotateDirection
        {
            CW = 0,
            CCW = 1
        };

    public:
        void ClearDrawOverride();
        bool GetDrawOverrideFlag();
        FTilePt& GetOverrideLocation();
        cXObject* GetObjectInHand();
        bool ObjectIsInHand();
        cXMTObject* GetGridObject();
        void GetOriginalPos(FTilePt& pos) const;
        signed short GetOriginalDir() const;
        PlacementObject();
        ~PlacementObject();
        bool SetObjectColor(cXObject* pObject, unsigned char colorindex);
        bool CreateNewPlacementObjectFromGuid(unsigned int objectGUID, unsigned char colorindex);
        bool GrabExistingObjectInstanceFromId(short objectId);
        void CreateGridObject(const FTilePt& location, cXObject* pObjectInHand);
        cXMTObject* CreateGridTile(ObjSelector* pGridSelector);
        void DestroyGridObject(cXMTObject*& pLeadGridObject);
        bool InitializeGridObject(cXMTObject* pGridObject);
        void AssignOffsetsToGridObject(cXMTObject* pLeadGridObject, cXObject* pObjectInHandLead);
        void Pickup();
        bool IsLegalToPlaceAtLocation(FTilePt& location, InteractorModule::PlacementData& placeData);
        void Place(const FTilePt& location, InteractorModule::PlacementData& placeData);
        bool Drop(InteractorModule::PlacementData* pPlaceData);
        void Initialize();
        bool CanObjectBeDestroyed();
        bool Destroy();
        void Reset();
        void ResetDirection();
        void SetDirection(int dir);
        void Rotate(InteractorModule::PlacementObject::RotateDirection dirToRotate);
        void ResetLocation();
        void SetShaderToValidState(bool bIsValidState);

    private:
        cXObject* m_ObjInHand;
        cXMTObject* m_pGridObjLead;
        FTilePt m_originalPos;
        signed short m_originalDir;
        bool m_bDrawOverrideFlag;
        FTilePt m_bOverrideLocation;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    class ObjectManipulator : public InteractorModule::RayManipulator
    {
    public:
        struct ObjectManipulatorParams;
        struct ObjectManipulatorParams : public InteractorModule::Interactor::InteractorParams
        {
            ObjectManipulatorParams();

            UISimulatorSupport::FireMarshall* m_pFireMarshall;
            bool m_IsInventoryMode;
        };

        virtual ~ObjectManipulator();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void OnStop();
        virtual void Update(float deltaT);
        virtual void UpdateObjectHighlights(EIObjectMan* objMan);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void UpdateOverlapIntersection(InteractorModule::Interactor::OverlapData* pOverlapData);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& vis);
        virtual void Draw(InteractorModule::InteractorVisualizer& vis);
        virtual void UpdateObjectGrabOffset(const EVec3& offset);
        ObjectManipulator();
        bool ResetGrab();
        bool GradualCenterToObject();
        bool LockCursorToObject();
        void SetIsCursorModelEnabled(bool isCursorModelEnabled);
        bool GetIsCursorModelEnabled() const;
        InteractorModule::PlacementObject& GetPlacementObject();

        static InteractorModule::UndoRedoCommand m_UndoRedoCommand;

    protected:
        const char* m_szControllerFilterDebugName;
        InteractorModule::PlacementObject m_PlacementObject;
        EVec3 m_gravityWell;
        float m_gravityWellDist2;
        bool m_IsCursorModelEnabled;
        EVec3 m_GrabOffset;
        bool m_UseOffsetGrabMath;
        bool m_RefocusingOnSelectedObject;
        int m_RefocusSafeFramesCountdown;
        FTilePt m_OldSnapPosTile;
        bool m_IsInventoryMode;
        bool m_bJustPickedUpObject;
        bool m_bMoveEnabled;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    class GrabManipulator : public InteractorModule::ObjectManipulator
    {
    public:
        enum eDestroyObjectContext
        {
            kDOC_None = 0,
            kDOC_Delete = 1,
            kDOC_Sell = 2,
            kDOC_Inventory = 3
        };

    public:
        struct CallbackData;
        struct GrabManipulatorParams;
        struct CallbackData : public InteractorModule::Interactor::CallbackData
        {
            CallbackData(bool bIsCloneMode);

            bool m_IsCloneMode;
            cXObject* m_pCurrentObject;
            bool m_bAddToInventorySuccessful;
        };
        struct GrabManipulatorParams : public InteractorModule::ObjectManipulator::ObjectManipulatorParams
        {
            GrabManipulatorParams();

            bool m_IsCloneMode;
            bool m_UseStartPos;
            EVec3 m_StartPos;
        };

        virtual ~GrabManipulator();
        virtual void OnCreate();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float f);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        GrabManipulator();
        void CancelCurrentGrab();
        void FinishCurrentGrab();
        void TryGrabbingWorldObject();
        void TryGrabbingWorldObjectFromId(short objectId);
        void DestroyObjectInHand(InteractorModule::GrabManipulator::eDestroyObjectContext context);
        void DropCurrentObject();
        void TryRemoveCurrentObjectFromWorld();
        bool OnUndoButton();
        bool CanPickupObject(cXObject* pObject);

    private:
        InteractorModule::GrabManipulator::GrabManipulatorParams m_params;
        int m_actionTakenFrame;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    class PlaceManipulator : public InteractorModule::ObjectManipulator
    {
    public:
        struct CallbackData;
        struct PlaceManipulatorParams;
        struct CallbackData : public InteractorModule::Interactor::CallbackData
        {
            CallbackData();

            mutable bool m_RestartPlacement;
            int m_ObjSelectorGUID;
            cXObject* m_PlacedObject;
        };
        struct PlaceManipulatorParams : public InteractorModule::ObjectManipulator::ObjectManipulatorParams
        {
            PlaceManipulatorParams();

            int m_ObjectGUID;
            unsigned char m_ColorIndex;
            bool m_bSetDirection;
            signed short m_Direction;
            bool m_AllowCancel;
        };

        virtual ~PlaceManipulator();
        virtual void OnCreate();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* pParams);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        PlaceManipulator();
        void StartPlacement(const InteractorModule::PlaceManipulator::PlaceManipulatorParams* pParams);
        void TryPlacingCurrentObject();
        void CancelSession();

    private:
        InteractorModule::PlaceManipulator::PlaceManipulatorParams m_params;
    };
} // namespace InteractorModule

namespace InteractorModule
{
    bool is_object_cloneable(cXObject* pObject);
}

#endif
