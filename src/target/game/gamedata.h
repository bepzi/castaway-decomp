#ifndef TARGET_GAME_GAMEDATA_H
#define TARGET_GAME_GAMEDATA_H

#include "target/game/memorymeterwin.h"
#include "target/game/player.h"
#include "target/game/statemachine/mustates.h"
#include "common/engine/utility/qtimer.h"

class CAFTarget;
class CASTargetTSC6;
class CasSimDescription;
class EALTarget;
class EFamilyConstructData;
class ELiveMode;
class EMemoryMeterWin;
class ERC;
class ESimsApp;
class ESimsCam;
class Family;
class FlashPiMenu;
class H2DTarget;
class HUDTarget;
class M2MTarget;
class MMUTarget;
class Neighbor;
class PAZTarget;
class Player;
class QTimer;
class UIObjectBase;

enum XamMode
{
    kXamModeInventory = 11,
    kXamModeMixIngredients = 12,
    kXamModeMixIngredientsGroup = 13,

    kXamModeCount
};

class GameData
{
public:
    static const int kMaxStages = 64;

    enum GameState
    {
        kGameState_Startup = 0,
        kGameState_MainMenu = 1,
        kGameState_Continue = 2,
        kGameState_StoryMode = 3,
        kGameState_FreePlay = 4,

        kGameState_Max
    };
    enum CopyrightFlag
    {
        kCopyrightFlagFadeIn = 1 << 0,
        kCopyrightFlagFadeOut = 1 << 1,
        kCopyrightFlagFadedIn = 1 << 2,
        kCopyrightFlagFadedOut = 1 << 3,
    };
    enum CraftingMode
    {
        kCraftingModeNone = 0,
        kCraftingModePlans = 1,
        kCraftingModeClothingPlans = 2,
        kCraftingModeDirect = 3
    };
    enum CtrlDisableBit
    {
        kCtrlDisableBitMemCard = 1
    };

    static const int kCopyrightFadingMask = kCopyrightFlagFadeIn | kCopyrightFlagFadeOut;

public:
    float GetFourteen();
    float GetEighteen();
    GameData::GameState GetGameState() const { return m_gameState; }
    void SetGameState(GameData::GameState state) { m_gameState = state; }
    void SetInLevel(bool bInLevel) { m_bInLevel = bInLevel; }
    void SetInitialSimSelection(int sim) { m_initialSim = sim; }
    int GetInitialSimSelection() const { return m_initialSim; }
    void SetSelectedFamily(int family) { m_selectedFamily = family; }
    int GetSelectedFamily() const { return m_selectedFamily; }
    Player* GetPlayer() { return &m_player; }
    FlashPiMenu* GetPlayerPiMenu() { return m_player.GetPiMenu(); }
    ESimsCam* GetPlayerCamera() { return m_player.GetCamera(); }
    EMemoryMeterWin* GetMemoryMeterWin() { return &m_memoryMeterWin; }
    void SetAuthorMode(bool bAuthorMode) { m_bAuthorMode = bAuthorMode; }
    bool IsAuthorMode() { return m_bAuthorMode; }
    void SetBuildBuyMode(bool bBuildBuyMode) { m_bBuildBuyMode = bBuildBuyMode; }
    bool IsBuildBuyMode() { return m_bBuildBuyMode; }
    void CopyrightFadeIn()
    {
        m_copyrightFlags =
            (m_copyrightFlags & ~(kCopyrightFlagFadeOut | kCopyrightFlagFadedIn | kCopyrightFlagFadedOut)) |
            kCopyrightFlagFadeIn;
    }
    bool CopyrightIsFadedIn() const { return (m_copyrightFlags & kCopyrightFlagFadedIn) != 0; }
    void CopyrightFadeOut()
    {
        m_copyrightFlags =
            (m_copyrightFlags & ~(kCopyrightFlagFadeIn | kCopyrightFlagFadedIn | kCopyrightFlagFadedOut)) |
            kCopyrightFlagFadeOut;
    }
    bool CopyrightIsFadeOut() const { return (m_copyrightFlags & kCopyrightFlagFadeOut) != 0; }
    bool CopyrightIsFadedOut() const { return (m_copyrightFlags & kCopyrightFlagFadedOut) != 0; }
    bool CopyrightUpLongEnough() { return m_copyrightTimer.Time() > 5.0f; }
    GameData();
    ~GameData();
    void GamePlayShutdown() const;
    void GamePlayReset();
    void LoadDefaultNeighborhood() const;
    void LoadSavedNeighborhood() const;
    void LoadPlayerFamilyThumbnails(bool bLoadFromDisk);
    void UnloadPlayerFamilyThumbnails();
    void PrepareSimData(int neighborId, int nSlotIndex);
    void ReplaceSimData(int neighborId, bool, int nSimNum, int nSlotIndex);
    void PlayerEnterHouse();
    void SetInitialSimSelectionFromSimulator();
    void PrepCreateAFamilyData(int iFamilyNum);
    int CreateAFamilyAddFamilyMember(Family* family, bool bIsPet) const;
    bool StoreCreateAFamilyDataNewGame(int nPrimarySimIndex);
    bool StoreCreateAFamilyDataExistingGame();
    bool SaveSimDescriptionToNeighbor(Neighbor* pNeighbor, CasSimDescription& srcSimDesc);
    bool SaveCreateAFamily(bool bNewGame, int nPrimarySimIndex);
    bool HasCtrlDisableBits() const;
    void SetCtrlDisableBit(int bit);
    void ClearCtrlDisableBit(int bit);
    bool SystemPreUpdate();
    bool SystemPreDraw(ERC*);
    void SystemPostDraw(ERC* prc) const;
    void GotoLiveMode() const;
    bool CopyrightUpdate(float fDeltaTime);
    void CopyrightDraw(ERC* prc);
    void DrawFade(ERC* prc, float fAlpha) const;
    unsigned int GetLocalizedSims2Logo() const;
    unsigned int GetLocalizedEAMovie() const;
    unsigned int GetIntroMovie() const;
    unsigned int GetAttractMovie() const;
    void SetBlackGraphicsBackgroundColor() const;
    void SetUglyGraphicsBackgroundColor() const;
    void UseConfigOptions() const;
    void StageInitTiming(const float* pStageDelta, int iStageCnt) const;
    void StageStartFrame() const;
    void StageEndFrame(const char*, int iOldStage, int iNewStage) const;
    void StageEnd(const char*, const char* tableLabel, bool bLoadFinishing) const;
    void StageOutputActualTimes(const char*) const;
    bool GotoXamMode(int hudMode, int lotNum, int temp3) const;
    bool CustomUiMode(int mode) const;
    int SetBuildBuyPlayer(int player);
    void UnlockFreePlay();

    GameData::GameState m_gameState;
    EMemoryMeterWin m_memoryMeterWin;
    bool m_bDrawBlackOneFrame;
    bool m_bWasCtrlOneUnplugged;
    bool m_bWasCtrlTwoUnplugged;
#if !defined(EA_PLATFORM_REVOLUTION)
    bool m_bIgnoreSecondController;
#endif
    int m_iFamilyNum;
    CASTargetTSC6* m_pCharacterTarget;
    CAFTarget* m_pCAFTarget;
    HUDTarget* m_pHUDTarget;
    H2DTarget* m_pH2DTarget;
    M2MTarget* m_pM2MTarget;
    MMUTarget* m_pMMUTarget;
    EALTarget* m_pEALTarget;
    PAZTarget* m_pPAZTarget;
    UIObjectBase* m_pPDSTarget;
    EFamilyConstructData* m_pFamilyConstructData;
    bool m_bAuthorModeSaveDuringTransitions;
    bool m_bLoadDefaultNeighborhood;
    bool m_bPreDrawStatus;
    bool m_bInLevel;
    bool m_bInGamePlay;
    bool m_bQuitGamePlay;
    bool m_bInTransition;
    bool m_bMUQuitBackToMainMenu;
    bool m_bQuittingToMainMenu;
    bool m_bFreePlayUnlocked;
    bool m_bUpdateWalls;
    ELiveMode* m_pLiveMode;
    bool m_bCenterOnSelected;
    int m_iCenterOnSelectedDelayFrames;
    int m_initialSim;
    int m_selectedFamily;
    QTimer m_qtimer;
    bool m_SimSwitcherLockout;
    int m_CraftingMode;

private:
    bool m_bAuthorMode;
    bool m_bBuildBuyMode;
    Player m_player;
    unsigned int m_copyrightFlags;
    float m_copyrightAlpha;
    QTimer m_copyrightTimer;
    unsigned int m_bCtrlDisableBits;
    int m_BuildBuyPlayer;

    static QTimer s_stageTimer;
    static QTimer s_frameTimer;
    static int s_iStage;
    static int s_iStageCntMax;
    static const float* s_pStageDelta;
    static float s_fScaleFactor;
    static float s_fWorstIterationTime;
    static int s_iWorstIterationStageStart;
    static int s_iWorstIterationStageEnd;
    static float s_fStageDelta[kMaxStages];
    static float s_fStageDeltaRecip[kMaxStages];
    static float s_fStageDeltaActual[kMaxStages];
    static float s_fStageTotal;
};
extern GameData _gd;

extern ESimsApp _app;

#endif
