#ifndef TARGET_GAME_UI_TARGETS_CAFTARGET_H
#define TARGET_GAME_UI_TARGETS_CAFTARGET_H

#include <EASTL/vector.h>
#include <EASTL/stack.h>
#include "common/base/core/bitflags.h"
#include "target/game/cas/caseventresetcharacter_enums.h"
#include "target/game/simulator/utility/stringbuffer2.h"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/cas/caslistener.h"
#include "target/game/cas/casmediator.h"
#include "target/game/cas/scenes/casscenedefault.h"
#include "common/engine/graphics/e_lights.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/nghresfile.h"

class CASTargetTSC6;
class CasScene;
class CasSimDescription;
class CasSimRenderer;
class CasSimState;
class ERC;
class K2YTarget;
class PlumbBobModel;

enum eCAFMenuButtons
{
    CAF_BUTTON_BACK = -1,
    CAF_BUTTON_NONE = 0,
    CAF_BUTTON_MAIN_BEGIN = 0,
    CAF_BUTTON_MAIN_ADD = 0,
    CAF_BUTTON_MAIN_EDIT = 1,
    CAF_BUTTON_MAIN_DELETE = 2,
    CAF_BUTTON_MAIN_DONE = 3,
    CAF_BUTTON_MAIN_END = 4,
    CAF_BUTTON_ADD_BEGIN = 0,
    CAF_BUTTON_ADD_SIM = 0,
    CAF_BUTTON_ADD_CAT = 1,
    CAF_BUTTON_ADD_DOG = 2,
    CAF_BUTTON_ADD_DONE = 3,
    CAF_BUTTON_ADD_END = 4,
    CAF_BUTTON_SELECT_BEGIN = 0,
    CAF_BUTTON_SELECT_SIMSLOT1 = 0,
    CAF_BUTTON_SELECT_SIMSLOT2 = 1,
    CAF_BUTTON_SELECT_SIMSLOT3 = 2,
    CAF_BUTTON_SELECT_SIMSLOT4 = 3,
    CAF_BUTTON_SELECT_DONE = 4,
    CAF_BUTTON_SELECT_END = 5,
    NUM_CAF_MAIN_BUTTONS = 4,
    NUM_CAF_ADD_BUTTONS = 4,

    NUM_CAF_SELECT_BUTTONS
};

enum eCAFMenuScreens
{
    CAF_MAIN_MENU = 0,
    CAF_ADD_MENU = 1,
    CAF_SELECT_MENU = 2
};

enum eCAFUIMessage
{
    CAF_INVALID_MSG = 0,
    CAF_ADD_FAMILY_MEMBER = 1,
    CAF_EDIT_FAMILY_MEMBER = 2,
    CAF_REMOVE_FAMILY_MEMBER = 3,
    CAF_ADD_SIM = 4,
    CAF_CANCEL = 5,
    CAF_KEYBOARD = 6,
    CAF_DONE = 7,
    CAF_CHOOSE_INITIAL_SIM = 8
};

class CAFTarget : public UIObjectBase, public CasListener
{
public:
    enum Flag
    {
        kFlagMediatorStarted = 6,
        kFlagCharacterListening = 7,
        kFlagShuttingDown = 11,
        kFlagUILoaded = 12,
        kFlagHandleInput = 13,
        kFlagFlashUIScreenShown = 14,
        kFlagFamilySaved = 15
    };

    enum eCAFDialogNavOptions
    {
        CAF_NAV_NONE = 0,
        CAF_NAV_EXIT = 1,
        CAF_NAV_DELETE_CHARACTER = 2,
        CAF_NAV_CHOOSE_INITIAL_SIM = 3
    };
    enum eCAFMode
    {
        CAF_MAIN_MODE = 0,
        CAF_SELECTOR_MODE = 1,
        CAF_CAS_MODE = 2,
        CAF_DIALOG_MODE = 3,
        CAF_OFF_MODE = 4
    };
    enum eCAFTargetState
    {
        CAF_START_TRANSITION = 0,
        CAF_TRANSITION_TO = 1,
        CAF_IN_TARGET_STATE = 2,
        CAF_TARGET_SHUTDOWN = 3,
        CAF_FINISHED_TARGET = 4,
        CAF_TRANSITION_OUT = 5,
        CAF_TARGET_WAIT_FOR_SIM_CREATION = 6,
        CAF_TARGET_CLEANUP = 7
    };
    enum eCharacterTargetMode
    {
        ENTER_TARGET_NEW_CHARACTER = 0,
        ENTER_TARGET_EDIT_CHARACTER = 1
    };

public:
    struct CAFUIScreenState;
    struct CAFUIScreenState
    {
        eCAFMenuScreens screenName;
        unsigned int numButtons;
        unsigned int highlightedButton;
        eCAFMenuButtons parentButtonPressed;
    };

    virtual void SetVariable(const char* szVar, const char* szValue);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual void Draw(ERC* prc);
    virtual ~CAFTarget();
    bool IsShuttingdown() const { return m_nFlags[kFlagShuttingDown]; }
    CAFTarget(bool bSkipUI);
    void Init(bool);
    void StartupMediator();
    void AddFamilyMember(int nCharNum);
    void ShutdownMediator();
    bool IsShutdown();
    void Shutdown();
    void PlayClosingSequence();
    bool IsClosingSequenceComplete();
    void PauseClosingSequence();
    void UnpauseClosingSequence();
    void UpdateSimAnimationTracksForNewSlide(CasSceneDefault::eSlideShowSequence slide);
    void UpdateSimAnimations();
    void FreezeSimAnimations();
    void SetupSimsForCAF();
    void SaveNewCharacter(CasSimDescription& simDesc, int charSlot, bool newSimInSlot);
    void ResetToCAFMainMode();
    void LoadInitialScreen();
    void UpdateRenderer();
    void UpdateSelectorMode();
    void DrawRenderer(ERC* prc);
    void DrawTarget(ERC* prc);
    void DrawPlumbBob(ERC* prc);
    CasMediator* GetCharacterTargetMediator();
    void onButtonSelect();
    bool IsFreeFamilySlot();
    int GetFirstFreeFamilySlot();
    int CountFamilyMembers();
    bool FamilyMembersMax();
    int LastFilledFamilyMemberSlot();
    void HandleCAS();
    void EnterCAS();
    void EnterCASForEdit();
    bool FamilyHasOneSim();
    void ResetCharacterRotations();
    void LoadCAFUIScreen();
    void UnLoadCAFUIScreen();
    bool SaveCASDataToNeighborhood();
    void SaveCharToFamilySlot(int nCharNum);
    void GotoGame();
    void EnterSimSelectorMode();
    void ExitSimSelectorMode();
    void HideFlashUIScreen();
    void RefreshFlashUIScreen();
    void SetCAFMode(CAFTarget::eCAFMode mode);
    void SetFidgetModeForAllSims(bool bFidgeting);
    void DeleteAllClothingItemsInInventoryForAllSims();
    void SpawnYesNoDialog(CAFTarget::eCAFDialogNavOptions navOption,
                          const unsigned short* msg,
                          const unsigned short* title,
                          int preselected);
    void DialogYesNoSelectionCallback(int selection);
    void DialogNoSelectionCallback();
    void SpawnOKDialog(const unsigned short* msg, const unsigned short* title);
    void DialogOKSelectionCallback(int);
    void SetTargetState(Character::eSpecies species,
                        CAFTarget::eCharacterTargetMode mode,
                        CAFTarget::eCAFTargetState state,
                        int slot);
    unsigned int PickFreeSimPositionNum(CasSimRenderer* pCurrCharRenderer);
    void DeallocateMorphResources(int iSimSlot);
    void SetHandleInput(bool bValue) { m_nFlags.setFlag(kFlagHandleInput, bValue); }
    bool HasCharacterInSlot(int nSlot) const { return m_nFlags[nSlot % NghResFile::GetNumSimsPerFamily()]; }
    void SetHasCharacterInSlot(int nSlot, bool bValue)
    { m_nFlags.setFlag(nSlot % NghResFile::GetNumSimsPerFamily(), bValue); }
    CasSimRenderer* GetSimRenderer(int nSlot) { return m_pSimRenderer[nSlot % NghResFile::GetNumSimsPerFamily()]; }
    CasScene* const GetScene() { return m_pScene; }

    CasMediator m_mediator;
    CasSimState** m_pCharState;
    CasSimRenderer** m_pSimRenderer;
    int m_currentCharSlot;
    int m_prevUIFocus;
    int m_curPartUIFocus;
    CAFTarget::CAFUIScreenState m_currentScreenState;
    eastl::stack<CAFTarget::CAFUIScreenState, eastl::vector<CAFTarget::CAFUIScreenState, eastl::allocator> >
        m_UIScreenStack;
    UIScreenID m_lastUnloadedScreen;
    int m_shutdownStage;
    BitFlags<unsigned int> m_nFlags;
    CAFTarget::eCAFMode m_CAFMode;
    UIDialog m_UIDialog;
    CAFTarget::eCAFDialogNavOptions m_DialogNavOption;
    StackString2<256> m_strFamilyName;
    CASTargetTSC6* m_pCharacterTarget;
    K2YTarget* m_pK2YTarget;
    CasScene* m_pScene;
    unsigned int m_filterId;
    PlumbBobModel* m_pSelector;
    ELights m_plumbBobLight;

    struct TargetState
    {
        Character::eSpecies speciesType;
        CAFTarget::eCAFTargetState transState;
        CAFTarget::eCharacterTargetMode targetMode;
        int charSlot;
    } m_TargetState;

    eCAFUIMessage m_CAFUIState;

private:
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToGridInteractor m_WiiMoteToGridInteractor;
    InteractorModule::CursorMovementTracker m_CursorTracker;
    EVec2 m_CursorPoint;
#endif
};

#endif
