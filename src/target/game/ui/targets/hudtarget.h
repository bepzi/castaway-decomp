#ifndef TARGET_GAME_UI_TARGETS_HUDTARGET_H
#define TARGET_GAME_UI_TARGETS_HUDTARGET_H

#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/mditarget.h"

#include "target/game/simulator/utility/bstring2.h"
class ERFont;
class ERShader;
class H2DTarget;
class Interaction;
class MotiveCurveTable;
class cXObject;

enum eDialogState
{
    eDialogState_None = 0,
    eDialogState_WaitingToDisplay = 1,
    eDialogState_Visible = 2,
    eDialogState_WaitingToHide = 3
};

class HUDTarget : public UIObjectBase
{
public:
    enum HudTransition
    {
        kHudTransitionNone = 0,
        kHudTransitionMainMenu = 1,
        kHudTransitionCreateASim = 3
    };

    enum HudState
    {
        kHudStateHidden = 0,
        kHudStateHiding = 1,
        kHudStateShown = 2,
        kHudStateUnknown3 = 3
    };

public:
    struct ModelessDialog
    {
        bool m_bDialogHasContinue;
        BString2 m_DialogText;
        BString2 m_DialogTitle;
        BString2 m_DialogContinueText;
        ERShader* m_pIconShader;
        signed short m_iconHeight;
        signed short m_iconWidth;
        int m_timeoutMS;
        ModelessDialog* m_pNext;
    };

    virtual ~HUDTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    HUDTarget();
    void AttachControllers();
    void ReleaseControllers();
    void SetPlayerVariable(const char* szCommand, const char* szParams);
    char* GetPlayerVariable(const char* szVar);
    unsigned short* GetPlayerLocalizable(const char* szVar);
    void ShowHUD();
    void HideHUD() const;
    void OnPlayerHUDShow();
    void OnPlayerHUDHide();
    void OnPlayerHUDHideStart();
    void OnHUDShow() const;
    void OnHUDHideStart() const;
    void OnHUDHide();
    void InstallHUDIcons();
    bool ShouldHUDBeVisible() const;
    void UpdateTutorialLocks();
    void UpdateClock() const;
    void UpdateActivePlayer(bool b) const;
    void AddMenu(cXObject* pObj, const BString2& strName, unsigned int shaderID, ERShader* pShader);
    void AddMenuItem(cXObject* pObj,
                     Interaction* pAction,
                     const BString2& strName,
                     unsigned int shaderID,
                     ERShader* pShader,
                     int,
                     bool bDisabled) const;
    void NotifyMenuRemoveObj(cXObject* obj);
    void NotifyLotEndOccured();
    void NotifyLotStartOccured();
    void CompleteMenu();
    bool ShowMenu(bool dcObjectChange);
    bool IsMenuAvailable() const;
    void CloseMenu(bool b);
    bool RequestHUD(short hudMode, short jobLevel, short playerNum);
    bool AddHUDControl(short a, short b, short& c) const;
    bool RemoveHUDControl(short a, short b) const;
    bool ManageHUD(short a, short b, short c);
    bool ApplyMotiveCurveArray(unsigned int namespaceID, short curveTable);
    void GotoCAS(int neighborId, int playerNum);
    void GotoMainMenu();
    void RequestTransition(unsigned int transition, int playerNum);
    int GetMotiveCurveTableSize() const;
    bool GetHUDMode() const { return m_hudMode != 0; }
    bool IsHUDHidden() const { return m_nHUDState == kHudStateHidden; }

    unsigned int GetHudTransitionTarget() const { return m_transitionRequested; }

    static ERFont* m_pFont;

private:
    unsigned int m_clockFrames;
    MotiveCurveTable* m_pHudMotiveCurveArray;
    unsigned short m_hudMode;
    unsigned short m_hudJobLevel;
    float m_nDialogTimer;
    ModelessDialog* m_pModelessDialogs;
    ModelessDialog* m_pModelessDialogTail;
    unsigned int m_nModelessDialogCount;
    eDialogState m_dialogState;
    bool m_bInstalledIcon;
    bool m_bHUDInitialized;
    unsigned int m_nHUDState;
    unsigned int m_nPlayerHUDState;
    int m_nPlayerTutorial;
    int m_hudCtrlFilterIDs;
    unsigned int m_transitionRequested;
    int m_jobActivePlayerNum;
    H2DTarget* m_pH2DTarget;
};

bool StartFire();
void CUCS2ToUTF8(const unsigned short* pSrc, int nLen, char* pDst);
enum TutorialLock
{
    kTutorialLockHUD = 1 << 0,
    kTutorialLockActionMenu = 1 << 1,
    kTutorialLockUnknown3 = 1 << 3,
    kTutorialLockUnknown4 = 1 << 4
};

unsigned int GetTutorialLocks(int stage);

#endif
