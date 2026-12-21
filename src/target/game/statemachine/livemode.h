#ifndef TARGET_GAME_STATEMACHINE_LIVEMODE_H
#define TARGET_GAME_STATEMACHINE_LIVEMODE_H

#include "target/game/statemachine/statemachine.h"
#include "target/game/statemachine/gamestate.h"

class CameraDirector;
class ERC;
class ERShader;
class ESimsCam;

enum IntroCameraStartState
{
    INTROCAMERA_NONE = 0,
    INTROCAMERA_TRIGGERED = 1,
    INTROCAMERA_WAITTOSTART = 2,
    INTROCAMERA_STARTED = 3,
    INTROCAMERA_WAITFOREDITHCAM = 4,
    INTROCAMERA_INTERPTOGAME = 5,
    INTROCAMERA_INTOGAME = 6
};

class LiveModeInitState : public StateMachineState
{
public:
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float dt);
    virtual void Draw(ERC*);
    void DatasetFinishAddRefAsync();
    LiveModeInitState(int id) : StateMachineState(id, -1) { m_asyncDatasetId = 0; }

    bool DatasetPendingAddRefAsync() const { return m_asyncDatasetId != 0; }

private:
    unsigned int m_asyncDatasetId;
};

class LiveModeChangeHouseStateMachine : public StateMachine
{
public:
    enum StateId
    {
        kStateDemolishHouse = 0,
        kStateSaveHouse = 1,
        kStateUnloadHouse = 2,
        kStateLoadHouse = 3
    };

public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* pGraphicsState);
    LiveModeChangeHouseStateMachine(int id, int tag) : StateMachine(id, tag) {}
};

class ELiveMode : public EGameState
{
public:
    virtual ~ELiveMode();
    virtual void Init(int);
    virtual void Update();
    virtual void Draw(ERC* prc);
    virtual void Reset(int);
    virtual void PauseAllSounds();
    ELiveMode();
    void ChangeHouse() const;
    void GotoStartMode();
    void QuitToMainMenu();
    bool IsReadyForUpdate();
    void UpdateIntroCamera();
    void DrawMain(ERC* prc);
    void TriggerIntroCamera(CameraDirector* pCameraDirector);
    bool StartIntroCamera(CameraDirector* pCameraDirector, ESimsCam* pCamera);
    bool EndIntroCamera(CameraDirector* pCameraDirector, ESimsCam* pCamera) const;
    IntroCameraStartState GetIntroCameraState() const { return m_introCameraState; }
    bool IsRunningIntroCamera() const { return m_introCameraState != INTROCAMERA_NONE; }
    void SetGoingToNeighborhoodMode(bool b) { m_bGoingToNeighborhoodMode = b; }
    void SetInitialized(bool b) { m_bInitialized = b; }
    bool IsInitialized() const { return m_bInitialized; }

    void SetDontDraw(bool b) { m_bDontDraw = b; }

    IntroCameraStartState m_introCameraState;
    float m_waitTimer;
    bool m_bStoryModeIntroScreenUp;
    bool m_bAskingToSave;
    bool m_bGoingToNeighborhoodMode;
    bool m_bSettingUp;

protected:
    bool m_bInitialized;
    bool m_bDontDraw;
    bool m_BackgroundColorSet;
    ERShader* m_p2PlayerDivShad;

private:
    int m_currIntoCameraLevel;
};

class ChangeHouseDemolishHouse : public StateMachineState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    ChangeHouseDemolishHouse(int id);
};

class ChangeHouseSaveHouse : public StateMachineState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    ChangeHouseSaveHouse(int id);
};

class ChangeHouseUnloadHouse : public StateMachineState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    ChangeHouseUnloadHouse(int id);
};

class ChangeHouseLoadHouse : public StateMachineState
{
public:
    virtual void Reset();
    virtual void Update(float dt);
    void DatasetFinishAddRefAsync();
    bool DatasetPendingAddRefAsync() const;
    ChangeHouseLoadHouse(int id);

private:
    unsigned int m_asyncDatasetId;
};

void ProfileLoadStages_Init();
void ProfileLoadStages_Tick(int);
void ProfileLoadStages_Done();
void ProfileLoadStages_Log();
void ProfileLoadStages_LoadingScreenStart(unsigned int);

#endif
