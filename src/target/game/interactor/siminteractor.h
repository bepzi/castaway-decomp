#ifndef TARGET_GAME_INTERACTOR_SIMINTERACTOR_H
#define TARGET_GAME_INTERACTOR_SIMINTERACTOR_H

#include "common/base/core/e_vec3.h"
#include "common/base/core/e_bound3.h"
#include "target/game/interactor/interactor.h"
#include "target/game/interactor/interactorinputmanager.h"
#include "target/game/physics.h"
#include "target/game/plumbbobowner.h"

class EIObjectMan;
class ERC;
class ERModel;
class EVec3;
class FadeSquare;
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
class cXObject;

class FadeSquare
{
public:
    EVec3& GetPos() { return m_pos; }
    FadeSquare();
    ~FadeSquare();
    void StartDraw(EVec3& pos, bool initEfect);
    void StartFade();
    void StopDraw();
    void Update(float elapsedTime);
    bool ShouldDraw();
    void Draw(ERC* pERC, EVec3& color);

private:
    EVec3 m_pos;
    ERModel* m_model;
    float m_time;
    bool m_fading;
    bool m_initEffect;
};

namespace InteractorModule
{
    class SimInteractor : public InteractorModule::Interactor, public PlumbBobOwner
    {
    public:
        static const int kNumFadeSquares = 10;

        enum SimInteractorState
        {
            FOLLOWING_SIM = 0,
            FREE_MOVE = 1,
            WAITING_FOR_MENU = 2
        };

        static const float s_beamStartGrowTime;
        static const float s_beamGrowDuration;

    public:
        virtual ~SimInteractor();
        virtual void OnCreate();
        virtual void OnDestroy();
        virtual void OnStart(const InteractorModule::Interactor::InteractorParams* params);
        virtual void OnStop();
        virtual void Update(float dt);
        virtual void GetInteractorInfo(InteractorModule::InteractorInfo& info);
        virtual void UpdateObjectHighlights(EIObjectMan* objMan);
        virtual void OnCommandPressed(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void OnCommandReleased(InteractorModule::InteractorInputManager::InteractorCommand cmd);
        virtual void OnCommandUpdate(InteractorModule::InteractorInputManager::InteractorCommand cmd, float value);
        virtual void OnCommandRepeated(InteractorModule::InteractorInputManager::InteractorCommand cmd, float);
        virtual void ResetInputState();
        virtual float GetSelectionRadius();
        virtual void UpdateOverlapIntersection(InteractorModule::Interactor::OverlapData* pOverlapData);
        virtual bool ChooseAction(Interaction* pAction);
        virtual void PreDraw(InteractorModule::InteractorVisualizer& v);
        virtual void Draw(InteractorModule::InteractorVisualizer& v);
        virtual float GetBeamScale();
        virtual void ResetSnapTimer();
        void SetupCutToSim() { m_bSetupCutToSimWasRequested = true; }
        FadeSquare* GetFadeSquare(int i) { return &m_fadeSquare[i]; }
        unsigned int TakePlumbBobShadowId()
        {
            unsigned int id = m_savePlumbBobShadowId;
            m_savePlumbBobShadowId = -1;
            return id;
        }
        SimInteractor();
        void ParseControls();
        void SetPlumbBob(PlumbBob* pPlumbBob);
        void ImmediatelyCutCursorAndCameraToPos(const EVec3& pos);
        void ExecuteActionMenu();
        void ReturnPlumbobToSim(PlumbBob*, EVec3&);
        bool IsSimulatorPaused();
        void SetupCamera();

        static const float m_closeToSimThreshold;
        static const float s_gravityWellVelocity;
        static EVec3 s_invalidPos;
        static const float s_gravityWellTimeToAct;
        static const float s_distanceToCutAfterSelect2;
        static const float s_rumbleIntensityForWell;

    private:
        FadeSquare m_fadeSquare[kNumFadeSquares];
        int m_nextFadeSquare;
        float m_time;
        float m_timeToSnap;
        bool m_bSetupCutToSimWasRequested;
        bool m_bRequestedImmediateCutTo;
        unsigned int m_savePlumbBobShadowId;
        bool m_bPlumbBobParticlesInitialized;
        bool m_bPlumbBobReturnHasStarted;
        PlumbBob* m_pPlumbBob;
        Physics m_physics;
        EVec3 m_gravityWell;
        float m_gravityWellDist2;
        EBound3 m_gravityWellBound;
        EVec3 m_gravityWellLast;
        EVec3 m_lastGravityWellInfluence;
        float m_gravityWellTimer;
        InteractorModule::SimInteractor::SimInteractorState m_state;
        EVec3 m_lastRumbleWell;
        const cXObject* m_gravityObject;
        const cXObject* m_lastGravityObject;
        bool m_simSwitcherMode;
        int m_simSwitcherCountDown;
    };
} // namespace InteractorModule

#endif
