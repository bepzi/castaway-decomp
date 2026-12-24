#ifndef TARGET_GAME_APPMAIN_H
#define TARGET_GAME_APPMAIN_H

#include "common/engine/core/e_app_enums.h"
#include "common/engine/core/e_app.h"
#include "common/engine/utility/e_clock.h"

class EAHeap;
struct EBtnToCmdAssoc;
class EController;
class EGameStateMan;
class ERC;
class EWindow;
class PlayerCheats;

class ESimsApp : public EApp
{
public:
    virtual ~ESimsApp();
    virtual void SetupForMovie();
    virtual void CleanupAfterMovie();
    virtual const char* GetBuildVersion();
    virtual const char* GetAppName() { return "The Sims Castaway"; }
    virtual EAHeap* GetMovieHeap();
    virtual int GetEventTableSize() { return 0; }
    virtual void SetGameState(OVERALL_GAME_STATE state);
    virtual void ShowInitialDisplay();
    virtual void Init();
    virtual void Update();
    virtual void PostFrameUpdate();
    virtual void Shutdown();
    int GetStartLot() const { return s_startLot; }
    char* GetNghName() const { return m_nameOfNgh; }
    void SetStartLot(int lot) const;
    void SetNghName(const char* name) const;
    void parseCommandLine();
    ESimsApp();
    int GetDefaultLanguage() const;
    void InitManagerArcOffsets1();
    void InitManagerArcOffsets2();
    void initContinue();
    void LoadSimulatorGlobs();
    void UpdateCheats() const;
    void UpdateApt() const;
    void UpdateGame() const;
    void UpdateShaders(float dt) const;
    void UpdateAudio() const;
    void UpdateDraw();
    void TakeBigScreenshot(int tilesX, int tilesY);
    void UpdateReset() const;

    EGameStateMan* m_pGameStateMan;
    ERC* m_prc;
    EWindow* m_pFullWindow;
    bool m_bOkayToMapController1;

    static char m_nameOfNgh[];
    static int s_startLot;

protected:
    bool m_takeBigScreenshot;
    int m_screenShotTilesX;
    int m_screenShotTilesY;
};

class PlayerCheats
{
public:
    static const int kNumButtons = 6;

public:
    void StartClock();
    bool Capture(EController* pCtrl);
    int GetNextIndex(int& index) const;
    bool IsSingleButton(unsigned short mask) const;
    void PurgeBtnMemory();
    unsigned short CreateBtnMask() const;
    bool IsButtonGapExpired() const;
    ~PlayerCheats();
    PlayerCheats();

private:
    EClock m_cheatClock;
    float m_fCurrentMS;
    int m_currentBtnIndex;
    bool m_bPurgeButtons;

    struct
    { unsigned short btn; } m_btnMemory[kNumButtons];
};

void ProfileHook();
extern EBtnToCmdAssoc g_simsCtrlCommands[];
extern PlayerCheats g_playerCheats;
extern int g_simsCtrlNumCommands;
extern float gRebootTimer;
extern bool gRebootRequested;
extern int gScreenShotCount;
extern volatile int aProfile;

#endif
