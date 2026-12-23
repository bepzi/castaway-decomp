
#ifndef TARGET_GAME_UI_TARGETS_O2TTARGET_H
#define TARGET_GAME_UI_TARGETS_O2TTARGET_H

#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/targets/msstarget.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/base/core/e_vec2.h"
#include "target/game/ui/core/helpdialog.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include <string.h>

class MSSTarget;
class O2TTarget;

enum O2T_TopLevelState
{
    eStateO2TargetAudio = 0,
    eStateO2TargetMusicSelection = 1,
    eStateO2TargetOptions = 2,

    eStateO2TargetCardinal
};

class O2TTarget : public UIObjectBase
{
public:
    virtual ~O2TTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
#if defined(EA_PLATFORM_REVOLUTION)
    virtual void Update();
#endif
    O2TTarget(int);
    void SetTopLevelState(const char* szCommand, const char* szParams);
    void Shutdown(const char* szCommand, const char* szParams);
    void OnStateChange();
    bool AudioOptionsModified();
    bool GameOptionsModified();
    void SpawnSaveSettingsDialog();
    void OnSaveSettingsDialogClose(int iSelection);
    void RememberAudioOptions();
    void RestoreAudioOptions();
    void RememberGameOptions();
    void RestoreGameOptions();
    float GetScreenXLocal(signed char v);
    signed char GetScreenXGlobal(float f);
    float GetScreenYLocal(signed char v);
    signed char GetScreenYGlobal(float f);
    void UpdateShaders(const char*, const char* szParams);
    void ShowHelp();
    void StartScreenWizard(const char*, const char* szParams);
    void ExitScreenWizard(const char*, const char*);
    void OnSaveGameComplete(bool);
    static bool FlashScreenReady();

private:
    bool m_O2TLoaded;
    O2T_TopLevelState m_CurrentTopLevelState;
    O2T_TopLevelState m_PreviousTopLevelState;
    bool m_bSaveActive;
    int m_SaveGameState;
    int m_OptionsSate;
    int m_CurrentGameState;
    int m_CurrentOptionsState;
    UIDialog m_QuitDialog;
    UIDialog m_SaveSettingsDialog;
    unsigned int m_ControllerFilterID;
    HelpDialog m_HelpDialog;
    bool m_bAttemptingToQuit;
    bool m_bIsCancelling;
    bool m_bDialogActive;
    MSSTarget* m_pMSSTarget;

public:
    bool m_bSelfDestruct;

private:
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif

public:
    static O2TTarget* m_pSingletonPtr;
    static signed char m_CurrentSFXVolume;
    static signed char m_CurrentMusicVolume;
    static signed char m_CurrentAmbientVolume;
    static signed char m_CurrentVoiceVolume;
    static bool m_bRumbleOn;
    static bool m_bCameraRotateDC;
    static bool m_bCameraRotate;
    static bool m_bFreeWill;
    static bool m_bFreeWillClassic;
    static signed char m_DelayInitiateFreeWill;
};

#endif
