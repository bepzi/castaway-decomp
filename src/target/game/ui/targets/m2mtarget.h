#ifndef TARGET_GAME_UI_TARGETS_M2MTARGET_H
#define TARGET_GAME_UI_TARGETS_M2MTARGET_H

#include "target/game/isiminstance.h"
#include "common/engine/utility/e_memorycard_enums.h"
#include "target/game/simulator/utility/bstring2.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/core/uireflow.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/interactor/interactor.h"
#endif

class MemCardSaveLoad;
class MemoryDevicePort_t;

class MemCardSaveLoad
{
public:
    enum Result
    {
        kResultPending = 0,
        kResultSucceeded = 1,
        kResultFailed = 2,
        kResultLoadSkipped = 3,
        kResultSaveSkipped = 4,
        kResultNoCard = 5,
        kResultCancelled = 6,
        kResultNoSpace = 7,
        kResultCardOnOtherSlot = 8,
        kResultFailedRetry = 9,
    };

public:
    virtual ~MemCardSaveLoad() {}
    virtual int GetResult() = 0;
    MemCardSaveLoad() {}

protected:
    int m_loadResult;
    int m_saveResult;
};

class M2MTarget : public UIObjectBase, private UIDialog
{
public:
    static const int MAX_SS_ITEMS = 8;
    static const int kNumMemCardSlots = 2;
    static const size_t kReturnStringSize = 128;

    enum WidgetState
    {
        WIDGETSTATE_INVISIBLE = 0,
        WIDGETSTATE_INITIALIZING = 1,
        WIDGETSTATE_VISIBLE = 2,
        WIDGETSTATE_RETURN = 3,
        WIDGETSTATE_UNLOADING = 4,
        WIDGETSTATE_UNLOADED = 5
    };

    enum MemResult
    {
        kMemResultCancelled = 0,
        kMemResultProceed = 1
    };

    enum MemSource
    {
        kMemSourceMainMenu = 0,
        kMemSourceCreateASim = 2,
        kMemSourcePauseSave = 4,
        kMemSourceSkipFamilySave = 5,
        kMemSourcePauseQuit = 7,
        kMemSourceNeighborhoodSaveAndQuit = 8,
        kMemSourcePauseSaveAndQuit = 9,
        kMemSourceNeighborhoodSave = 10
    };

    enum Mode
    {
        kModeStart = 0,
        kModeCancelled = 1,
        kModeBootCheck = 2,
        kModeBootCheckFailed = 3,
        kModeConfirmNewGame = 4,
        kModeBootCheckAccepted = 5,
        kModeLoadNoCardDialog = 6,
        kModeNoSpace = 7,
        kModeNoFiles = 8,
        kModeLoadNoCard = 9,
        kModeLoad = 10,
        kModeLoaded = 11,
        kModeSaveBeforeQuit = 12,
        kModeNoSaveBeforeQuit = 13,
        kModeSaveNoCard = 14,
        kModeSaveNoCardDialog = 15,
        kModeSave = 16
    };

    enum NoSpaceType
    {
        NOSPACE = 0,
        NOSPACE_FOLDERS = 1,
        NOSPACE_FILES = 2
    };

public:
    virtual void SetVariable(const char* szCommand, const char*);
    virtual char* GetVariable(const char* szVar);
    virtual unsigned short* GetLocalizable(const char* szVar);
    virtual void Update();
    virtual ~M2MTarget();
    virtual void SelectionCallback(int selected);
    virtual void ZeroInputCallback();
    virtual void DialogClosedCallback();
    M2MTarget();
    void ReflowButtonSelection();
    void PollLoadSaveTarget();
    void OnCancel();
    void OnSaveLoadSucceed();
    void OnSaveLoadFailed(bool retrySaveLoad);
    void OnSlotSelectItemSelected(int n, MemoryDevicePort_t& port) const;
    int OnGetNumItems(const MemoryDevicePort_t& port) const;
    int GetDevice() const;
#if defined(EA_PLATFORM_REVOLUTION)
    void SetDevice(MemoryDevice_t device);
#endif
    void SpawnNoSpaceDialog(M2MTarget::NoSpaceType dialogType);
    void SpawnConfirmStartNewGameDialog();
    void SpawnContinueNoMemCardDialog();
    void SpawnSaveBeforeQuitCASDialog();
    void SpawnSaveBeforeQuitGameDialog();
    void SpawnNoSaveBeforeQuitDialog();
    void GetItemTextDeviceSelect(int device_, unsigned short* retStr);
    void GetItemTextSaveGameSelect(int save_, unsigned short* retStr);
    bool IsItemEnabledDeviceSelect(int device_);
    bool IsItemEnabledSaveGameSelect(int save_) const;
    bool DoesMemoryDeviceExist() const;
    void StartLoadedGame();
    void ReturnFailureDestination();
    void StartNGCMemoryCardBootChecks();
    void UpdateWidgetState();
    void FillWidget();
    void HideWidget();
    void SetupWidgetLayout();
    void UpdateSelection(int direction_);
    bool IsItemEnabled(int item);
    void CalcNumItems();
    void SetCurrState(M2MTarget::WidgetState state);
    void UnloadDialog();
    void PrepareNewGame();
    void PrepareLoadGame();
    void PushButtonFilters();
    void PopButtonFilters();

private:
    MemoryDevicePort_t m_port;
    MemCardSaveLoad* m_saveLoadTarget;
    int m_mode;
    int m_entryMode;
    UIReflow reflow;
    bool m_M2MLoaded;
    BString2 m_body;
    BString2 m_item_text[MAX_SS_ITEMS];
    bool m_selectionMemory[MAX_SS_ITEMS];
    int m_bootcheckresults[kNumMemCardSlots];
    int m_boxHeight;
    unsigned int m_optionHeight;
    M2MTarget::WidgetState m_widgetState;
    M2MTarget::WidgetState m_widgetStatePrev;
    unsigned int m_filterId;
    bool m_bMemCard1Available;
    bool m_bMemCard2Available;
    bool m_bSelectionMade;
    int m_numberOfItems;
    int m_selection;
    StateMachineFlow::eGameState m_destState;

public:
    bool m_bInCreateASim;
    bool m_bInNeightborhood;

private:
#if defined(EA_PLATFORM_REVOLUTION)
    InteractorModule::WiiMoteToMenuInteractor m_WiiMoteToMenuInteractor;
#endif
};

extern char* M2M_buttonN_Table[M2MTarget::MAX_SS_ITEMS];
extern char szItemTextID[15];

#endif
