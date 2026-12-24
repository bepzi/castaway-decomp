#ifndef TARGET_GAME_UI_TARGETS_MM5TARGET_H
#define TARGET_GAME_UI_TARGETS_MM5TARGET_H

#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"

class CRDTarget;
class ERC;
class ERFont;
class K2YTarget;
class MMSTarget;

enum MMU_MAIN_MENU_MODE
{
    MMU_TOP_LEVEL = 0,
    MMU_CREDITS = 1,
    MMU_KEYBOARD = 2,

    MMU_MAIN_MENU_CARDINAL
};

enum MMU_MAIN_SCREEN_CHOICE
{
    MMU_CONTINUE_EXISTING_NEIGHBORHOOD = 0,
    MMU_CREDIT_CHOICE = 1,
    MMU_CREATE_NEW_NEIGHBORHOOD = 2,

    MMU_MAIN_SCREEN_CHOICE_CARDINAL
};

enum MMU_MODE
{
    MAIN_SCREEN = 0,
    NGH_SCREEN = 1,
    LOT_SCREEN = 2
};

class MMUTarget : public UIObjectBase
{
public:
    static const int kNumIcons = 3;

public:
#if defined(EA_PLATFORM_REVOLUTION)
    static void ClearButtonIcons();
#endif
    virtual ~MMUTarget();
    virtual void SetVariable(const char* szCommand, const char* szParams);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual void Draw(ERC*);
    MMU_MAIN_SCREEN_CHOICE GetCurrentMainScreenChoice() const { return m_CurrentTopLevelChoice; }
    MMUTarget();
    void OnButtonChange(const char* szParams);
    void OnButtonSelect(const char* szParams);
    void SetupCAS();
    void OnStartGameComplete(bool bSuccess);
    void LaunchNewGame();
    void LaunchSavedGame();
    void LaunchSelectedLot();
    unsigned short* GetListItemName(const char* szVar);
    unsigned short* GetNGHListItemName(const char* szVar) const;
    unsigned short* GetLotListItemName(const char* szVar) const;
    void OnNeighborhoodSelected(const char* szParams);
    void OnLotSelected(const char* szParams);
    void SetDevelopmentMenuVariable(const char* szCommand, const char* szParams);
    void OnCancelKeyPressed(const char*, const char*);
    void OnSquareKeyPressed(const char*, const char*);
    void LaunchKeyboard();
    void RemoveKeyboard();
    void CreateNewGameDialog();
    void OnNewGameDialogClose(int selection);
    bool ShouldShowNewGameDialog();
    bool update_icons();

private:
    bool m_bInitialized;
    MMU_MODE m_currentMode;
    MMU_MODE m_previousMode;
    unsigned int m_lotSelected;
    unsigned int m_nghSelected;
    MMU_MAIN_SCREEN_CHOICE m_CurrentTopLevelChoice;
    MMU_MAIN_SCREEN_CHOICE m_PreviousTopLevelChoice;
    CRDTarget* m_pCRDTarget;
    UIDialog m_Dialog;
    ERFont* m_pFont;
    MMU_MAIN_MENU_MODE m_MainMenuMode;
    K2YTarget* m_pK2YTarget;
    bool m_UseAlternateIcon[kNumIcons];
    MMSTarget* m_pMMSTarget;
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
