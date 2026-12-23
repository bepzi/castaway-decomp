#ifndef TARGET_GAME_STATEMACHINE_THESIMS_H
#define TARGET_GAME_STATEMACHINE_THESIMS_H

#include "target/game/statemachine/gamestate.h"
#include "common/base/core/e_version.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/statemachine/statemachine.h"
#include "target/game/fader.h"

class BackgroundPane;
class BootTarget;
class ERC;
class ERFont;
class LanguageSel;
class Wrapper;

class TheSimsStateMachine : public StateMachineFlow
{
public:
    enum StateId
    {
        kStateNGCLicense = 0,
        kStateNGCHealthWarning = 1,
        kStateWiiNunchuckRequired = 2,
        kStateMemCardCheck = 3,
        kStateEAMovie = 4,
        kStateMaxisLogo = 5,
        kStateSimsIntroMovie = 6,
        kStateStartScreen = 7,
        kStateEnterMainMenu = 8,
        kStateMainMenu = 9,
        kStatePreGame = 10,
        kStatePreGameCreateAFamily = 11,
        kStatePreGameSetup = 12,
        kStateInLevelStory = 13,
        kStateInLevelCreateASim = 14,
        kStateNeighborhood = 16,
        kStateUrbzModeNewGame = 17,
        kStateLiveModeInit = 18,
        kStateLiveModeChangeHouse = 19,
        kStateChooseLanguage = 200
    };

public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    TheSimsStateMachine(int id, int tag) : StateMachineFlow(id, tag) {}
};

class CreateASimBaseState : public StateMachineFlow
{
public:
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float f);
    virtual void Draw(ERC*);
    void GetDatasetName(char* buffer) const;
    void OnBackOut();
    CreateASimBaseState(int id) : StateMachineFlow(id, 'FCAS')
    {
        m_bWaitingForBG = false;
        m_bWaitingForExit = false;
        m_bAccepted = false;
        m_bCanceled = false;
    }

    bool CASAccepted() { return !m_bWaitingForExit && m_bAccepted; }

    bool CASCanceled() { return !m_bWaitingForExit && m_bCanceled; }

private:
    bool m_bWaitingForBG;
    bool m_bWaitingForExit;
    bool m_bAccepted;
    bool m_bCanceled;
};

#ifdef E_LOCALIZATION
class TheSimsChooseLanguageState : public StateMachineState
{
public:
    TheSimsChooseLanguageState(int id) : StateMachineState(id, -1), m_pLanguageSel(NULL) {}
    virtual ~TheSimsChooseLanguageState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);

private:
    LanguageSel* m_pLanguageSel;
};
#endif

class TheSimsNGCLicenseState : public StateMachineState
{
public:
    virtual ~TheSimsNGCLicenseState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    TheSimsNGCLicenseState();

private:
    ERFont* m_pFont;
    unsigned short m_szLicenseText[21];
    float m_fAlpha;
};

class TheSimsNGCHealthWarningState : public StateMachineState
{
public:
    virtual ~TheSimsNGCHealthWarningState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    TheSimsNGCHealthWarningState();

private:
    Wrapper* m_pLogoWrapper;
    BackgroundPane* m_pLogoPane;
    Fader m_fader;
    unsigned int m_shaderIdScreenA;
    unsigned int m_shaderIdScreenB;
};

class TheSimsWiiNunchuckRequiredState : public StateMachineState
{
public:
    virtual ~TheSimsWiiNunchuckRequiredState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    TheSimsWiiNunchuckRequiredState();

private:
    Wrapper* m_pLogoWrapper;
    BackgroundPane* m_pLogoPane;
    Fader m_fader;
};

class TheSimsMemCardCheckState : public StateMachineState
{
public:
    virtual ~TheSimsMemCardCheckState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float);
    virtual void Draw(ERC* prc);
    TheSimsMemCardCheckState();

#if defined(EA_PLATFORM_PS2)
private:
    BootTarget* m_pBootTarget;
#endif
};

class TheSimsEAMovieState : public StateMachineState
{
public:
    virtual ~TheSimsEAMovieState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float);
    virtual void Draw(ERC*);
    TheSimsEAMovieState();

private:
    bool m_aptDisabled;
};

class TheSimsMaxisLogoState : public StateMachineState
{
public:
    virtual ~TheSimsMaxisLogoState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC* prc);
    TheSimsMaxisLogoState();

private:
    Wrapper* m_pLogoWrapper;
    BackgroundPane* m_pLogoPane;
    Fader m_fader;
};

class TheSimsSimsIntroMovieState : public StateMachineState
{
public:
    virtual ~TheSimsSimsIntroMovieState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Update(float fDeltaSeconds);
    TheSimsSimsIntroMovieState();

private:
    float m_fAlpha;
    bool m_bFadeOut;
    bool m_aptDisabled;
};

class TheSimsEnterMainMenuState : public StateMachineState
{
public:
    virtual ~TheSimsEnterMainMenuState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC*);
    virtual void DrawTopmost(ERC*);
    TheSimsEnterMainMenuState();

private:
    bool m_bGlobalsDatasetLoaded;
    unsigned int m_nMainMenuDatasetID;
    char m_szMainMenuDatasetName[64];
};

class TheSimsMainMenuState : public StateMachineFlow
{
public:
    virtual ~TheSimsMainMenuState() {}
    virtual void Startup();
    virtual void Shutdown();
    virtual void Reset();
    virtual void Update(float fDeltaSeconds);
    virtual void Draw(ERC*);
    TheSimsMainMenuState(int id) : StateMachineFlow(id, 'FMAI') {}
    void LeavingMainMenuCleanup() const;
};

class DummyMode : public EGameState
{
public:
    virtual ~DummyMode();
    virtual void Init(int);
    virtual void Update();
    virtual void Draw(ERC*);
    virtual void Reset(int);
    DummyMode();
};

#endif
