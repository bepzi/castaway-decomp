#ifndef TARGET_GAME_INTERACTOR_DIRECTINTERACTOR_H
#define TARGET_GAME_INTERACTOR_DIRECTINTERACTOR_H

#include "common/base/core/e_nodelist.h"
#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/plumbbobowner.h"
#include "target/game/animation/sanimator2.h"

class EIObjectMan;
class EVec2;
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
class NLIteratorPtrType;
class PlumbBob;
class cXObject;
class cXPerson;

enum DCStatus
{
    kDCStatusNoFreeMove = 0,
    kDCStatusFreeMove = 1,
    kDCStatusSnapTo = 2,
    kDCStatusCameraDirectorInControl = 3
};

namespace InteractorModule
{
    class DirectInteractor : public InteractorModule::Interactor, public PlumbBobOwner
    {
    public:
        static EVec3 s_invalidPos;

        virtual ~DirectInteractor();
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
        virtual void ResetIdleTime();
        virtual float GetSelectionRadius();
        virtual void ExecuteObjectActionMenu(cXObject* pObj);
        virtual void StopInObjectMenu();
        virtual bool ChooseAction(Interaction* pAction);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& vis);
        virtual void Draw(InteractorModule::InteractorVisualizer& vis);
        void SwapControlModes();
        DirectInteractor();
        void ParseControls();
        SAnimator2::eAnimState GetDesiredAnimState(bool bFlag, const EVec2& stick);
        bool InitPlayerPos();
        void UpdatePlumbBob();
        void UpdateControlStatus();
        bool CameraDirectorPermitsDirectControl();
        void SetVelocityModifiers();
        void SendNeutralFreeMoveInput();
        void InterpretFreeMoveInput();
        void UpdateInteractorPos();
        bool HasStickMoved(const EVec2& stick);
        void SetAdvanceRightISim(cXObject* obj);
        void SetAdvanceLeftISim(cXObject* obj);
        void SetExpandedMenuISim(cXObject* obj);
        void SetLeftArrow(bool b);
        void SetRightArrow(bool b);
        void ResetDisplayArrows(TNodeList<ISimInstance*>& objList, NLIteratorPtrType*& it);
        void GetInteractionMenuObjectList(TNodeList<ISimInstance*>& objList);
        bool IsSimulatorPaused();
        bool ShouldHighlightObject(cXObject* obj, float maxDist);
        void StartCancelTimer();
        void ClearCancelTimer();
        void CancelQueuedActions();
        bool CheckCancelTimer();
        void ExecuteActionMenu();
        void SetupCamera();
        void SetAutonomous();
        void SetPlumbBobPos(const EVec3& pos);
        float GetDistanceToClosestWall();
        void RunObjectTree(cXObject* pObj, short treeID);
        void ClearUsingEdithMenu();
        DCStatus GetControlStatus() { return m_controlStatus; }
        bool IsAutonomous() { return m_bAutonomy; }

    private:
        DCStatus m_controlStatus;
        bool m_posInited;
        bool m_swapControlModes;
        cXPerson* m_pPlayer;
        float m_normalConeRadians;
        PlumbBob* m_pPlumbBob;
        bool m_bPlumbBobParticlesInitialized;
        bool m_bAutonomy;
        bool m_bCancelTimerActive;
        float m_fCancelTimer;
        bool m_simSwitcherMode;
        int m_simSwitcherCountDown;
        float m_ClosestDistanceToWallAllowedForRun;
        bool m_stickMovementOccured;
        bool m_playerMoveOccured;
        int m_actionProximity;
        TNodeList<ISimInstance*> m_lastObjList;
        ISimInstance* m_pISimAdvanceRight;
        ISimInstance* m_pISimAdvanceLeft;
        ISimInstance* m_pISimExpandMenu;
        bool m_dcObjectChange;
        bool m_usingEdithMenu;
    };
} // namespace InteractorModule

#endif
