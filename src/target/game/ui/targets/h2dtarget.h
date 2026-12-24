#ifndef TARGET_GAME_UI_TARGETS_H2DTARGET_H
#define TARGET_GAME_UI_TARGETS_H2DTARGET_H

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#include "target/game/ui/targets/uisimulatorsupport.h"

class ACTTarget;
class ActionMenu;
class BString2;
class ERC;
class ERFont;
class ERShader;
class ITBTarget;
class Interaction;
class KFTTarget;
class MDITarget;
class MODTarget;
class MOTTarget;
class RMDTarget;
class RSPTarget;
class SWSTarget;
class UIDialog;
class cXPerson;

enum eSidePanelVisible
{
    eSidePanelVisible_None = 0,
    eSidePanelVisible_Motives = 1,
    eSidePanelVisible_RelationshipSidePanel = 2
};

class H2DTarget : public UIObjectBase
{
public:
    enum SpeedButton
    {
        kSpeedButtonPause = 1 << 0,
        kSpeedButtonSpeedTime = 1 << 1,
        kSpeedButtonUnknown2 = 1 << 2,
    };
    enum eFastForwardState
    {
        eFastForwardState_none = 0,
        eFastForwardState_fast = 1,
        eFastForwardState_very_fast = 2,
        eFastForwardState_pause = 3
    };
    enum HudItem
    {
        kHudItemPauseMenu = 0,
        kHudItemTools = 1,
        kHudItemGoals = 2,
        kHudItemRelationships = 3,
        kHudItemSimSwitcher = 4,
        kHudItemTime = 5,
        kHudItemMotives = 6,
        kHudItemNone = 7
    };
    enum DeferredLoadStep
    {
        kDeferredLoadSWS = 0,
        kDeferredLoadMOT = 1,
        kDeferredLoadRSP = 2,
        kDeferredLoadUnused3 = 3,
        kDeferredLoadMOD = 4,
        kDeferredLoadMDI = 5,
        kDeferredLoadFinish = 6
    };
    enum GameOverStage
    {
        kGameOverStageStart = 0,
        kGameOverStageDelay = 1,
        kGameOverStageLockControls = 2,
        kGameOverStageShowMessage = 3,
        kGameOverStageQuit = 4
    };

    static const int kNumHudItems = 7;
    static const int kSpeedStatePaused = -4;

    static unsigned int m_nPauseRefCount;
#if defined(EA_PLATFORM_REVOLUTION)
    static const float m_fSuperHudFade_CursorMovtThreshold;
    static const float m_fSuperHudFade_FrameThreshold;
    static const float m_fSuperHudFade_FrameAlphaDecrement;
    static const float m_fSuperHudFade_MaxAlpha;
    static const float m_fCursorXLimit;
    static const float m_fCursorYLimit;
    static const float m_fCursorXLimit_Widescreen;
#endif

public:
    virtual ~H2DTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual void Update();
    virtual void Draw(ERC* prc);
    void TriggerGameOver() { m_endOfGameFlag = true; }
    H2DTarget();
#if defined(EA_PLATFORM_REVOLUTION)
    bool GetPauseMenuActive() { return m_bPauseMenuActive; }
    void SetPauseMenuActive(bool b) { m_bPauseMenuActive = b; }
    bool IsHudReturnPending() { return m_bHudReturnPending; }
    bool DoProcessDPDMovt();
    void SetSuperHUDAlpha(float alpha);
#endif
    bool IsMoodActive();
    static void IncPause(bool playMusic);
    static void ReleasePause(bool playMusic);
    bool CloseSidePanels() const;
    void SelectedPersonChanged(cXPerson* person);
    bool SpawnRewardMomentDialog(int type, int unlockIndex);
    void ACTCancelModeExited();
    void SpawnIntroThoughtBalloon(UIDialog* pDialog);
    void CleanupIntroThoughtBalloon();
    void SpawnModelessDialog(UIDialog* pDialog);
    void TryCreateTutorialDialog(UISimulatorSupport::TutorialGUIManager::TutorialUnlockIndex index,
                                 char* titleid,
                                 char* bodyid,
                                 bool bUseNewUIStrings,
                                 bool bMarkDialogAsViewed,
                                 void (*pTutorialDialogCallback)(int));
    void CleanupModelessDialogs();
    int CountModelessDialogs();
    void AddAction(const Interaction* a, const BString2& b, unsigned int c, ERShader* d, unsigned int e) const;
    void AddActionSimSwitcher(const Interaction* a,
                              const BString2& b,
                              unsigned int c,
                              ERShader* d,
                              unsigned int e) const;
    void ActivateSimSwitcher();
    void DeactivateSimSwitcher();
    bool IsSimSwitcherActive();
    cXPerson* GetSimSwitcherPlayer();
    void RemoveAction(const Interaction* a) const;
    void RemoveAllActions() const;
    bool IsActionQueueAvailable() const;
    bool IsActionMenuFlashReady();
    void MOTInWarning(int n) const;
    void RewardMomentDialogClosed();
    bool ShouldH2DBeVisible() const;
    void DisplayFastForwardState(H2DTarget::eFastForwardState state);
    void ShowPauseIcon(int player);
    void HidePauseIcon();
    void RelationshipChangeOccured(int n);
    void UpdateSpeedControls();
    bool EnableSpeedControls(bool enableSpeedControls);
    bool AutolaunchCrafting(int mode);
    signed short GetCraftingResult();
    void ToggleHutObjectTransparency();
    void NotifyLotEndOccured();
    void NotifyLotStartOccured();
#if defined(EA_PLATFORM_REVOLUTION)
    void RegisterMotivesForDPD(int x, int y, int c, int d);
    void SetHudReturnPending(bool b) { m_bHudReturnPending = b; }
    bool IsCursorOverSuperHud() { return m_bSuperHudHover; }
#endif

private:
    ERFont* m_pFont;
    MODTarget* m_pMODTarget;

public:
    ActionMenu* m_pActionMenu;
    bool m_StartFire;

private:
    MOTTarget* m_pMOTTarget;
    RSPTarget* m_pRSPTarget;
    ACTTarget* m_pACTTarget;
    ITBTarget* m_pITBTarget;
    MDITarget* m_pMDITarget;
    RMDTarget* m_pRMDTarget;

public:
    SWSTarget* m_pSWSTarget;

private:
    KFTTarget* m_pKFTTarget;
    int m_pausePlayer;
    int m_rmdType;
    int m_rmdUnlockIndex;
    bool m_spawnRMD;
    bool m_deleteRMDTarget;
    bool m_textButtonPressed;
    unsigned int m_filterId;
    bool m_cancelButtonPressed;
    int m_cancelButtonDownCount;
    bool m_cancelModeEnabled;
    unsigned int m_cancelModeFilter;
    eSidePanelVisible m_openedPanel;
    int m_deferredLoadCounter;
    float m_time;
    UISimulatorSupport::TutorialGUIManager m_tutorialManager;
    bool m_EnableSpeedControls;
    unsigned int m_nLastSpeedButtons;
    unsigned int m_nSpeedButtons;
    int m_nLastSpeedState;
    int m_nSpeedState;
    bool m_enableGameOverDraw;
    int m_gameOverStage;
    int notifyKFTCompleteOccured;
    UIReflow m_reflow;
    int m_pauseTimer;
    int m_fastforwardTimer;
    H2DTarget::eFastForwardState m_fastForwardState;
    bool m_endOfGameFlag;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bPauseMenuActive;
    unsigned int m_SelectedItem;
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
    EVec2 m_prevCursorPoint;
    bool m_bSuperHudVisible;
    bool m_bHudReturnPending;
    bool m_bIsPaused;
    bool m_bSuperHudHover;
    int m_iSuperHudFade_CursorMovtCounter;
    int m_SuperHudAlpha;
#endif
};

#endif
