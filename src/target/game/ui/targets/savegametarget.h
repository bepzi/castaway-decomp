#ifndef TARGET_GAME_UI_TARGETS_SAVEGAMETARGET_H
#define TARGET_GAME_UI_TARGETS_SAVEGAMETARGET_H

#include "target/game/simulator/core/nghresfile_enums.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "common/engine/utility/e_memorycard.h"
#include "common/engine/utility/qtimer.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"

class M2MTarget;
class MemoryDevicePort_t;

enum SaveGamePass
{
    eSTAGE_0_PRESAVE = 0,
    eSTAGE_1_XBOX_SPAWNEXTRADIALOG = 1,
    eSTAGE_2_XBOX_FORCESELECTION = 2,
    eSTAGE_BG_WAITBEFORESAVE = 3,
    eSTAGE_BG_WAITBEFORESAVE2 = 4,
    eSTAGE_BG_WAITBEFORESAVE3 = 5,
    eSTAGE_3_SAVENOW = 6,
    eSTAGE_BG_WAITONSAVE = 7,
    eSTAGE_BG_WAITONSAVE2 = 8,
    eSTAGE_BG_WAITONSAVE3 = 9,
    eSTAGE_POSTSAVE = 10,
    eSTAGE_INACTIVE = 11
};

class SaveGameTarget : public UIObjectBase, public UIDialog, public MemCardSaveLoad
{
public:
    enum SaveState
    {
        STATE_STARTCHECKS = 0,
        STATE_CHECKCARD = 1,
        STATE_SAVECONFIRM = 2,
        STATE_MEMCARDREMOVED = 3,
        STATE_NOCARD = 4,
        STATE_WRONGDEVICE = 5,
        STATE_CARDDAMAGED = 6,
        STATE_CARDCORRUPT = 7,
        STATE_OVERWRITE = 8,
        STATE_NOSPACE = 9,
        STATE_FORMATDECIDE = 10,
        STATE_FORMATCONFIRM = 11,
        STATE_FORMATCANCEL = 12,
        STATE_FORMATFAIL = 13,
        STATE_STARTFORMAT = 14,
        STATE_FORMATTING = 15,
        STATE_FORMATSUCCESS = 16,
        STATE_STARTSAVING = 17,
        STATE_SAVING = 18,
        STATE_SAVINGFAILED = 19,
        STATE_SAVESUCCEEDED = 20,
        STATE_RETURNFAILED = 21,
        STATE_RETURNFAILEDRETRY = 22
    };
    enum SaveGameFlag
    {
        kSaveFlagSkipHouse = 1 << 0,
        kSaveFlagSilent = 1 << 1,
        kSaveFlagOfferManageMemCard = 1 << 2,
        kSaveFlagCheckCardInSlot = 1 << 3,
        kSaveFlagReportCancel = 1 << 4,
        kSaveFlagFailOnNoSpace = 1 << 5,
        kSaveFlagNoErrorDialogs = 1 << 6,
        kSaveFlagUnknown7 = 1 << 7,
        kSaveFlagUnknown8 = 1 << 8,
    };
    enum NoSpaceType
    {
        NOSPACE = 0,
        NOSPACE_FOLDERS = 1,
        NOSPACE_FILES = 2
    };

public:
    virtual void Update();
    virtual ~SaveGameTarget();
    virtual void SelectionCallback(int selection);
    virtual void ZeroInputCallback();
    virtual void Hide();
    virtual int GetResult();
#if defined(EA_PLATFORM_REVOLUTION)
    static void RestoreMusic();
    static void PauseMusic();
#endif
    SaveGameTarget(M2MTarget* parent, const MemoryDevicePort_t& port_, int saveGameFlags_);
    bool PerformMemoryCardChecks();
    void SpawnCheckingDialog();
    void SpawnCardCorruptDialog();
    void SpawnWrongDeviceDialog();
    void SpawnCardDamagedDialog();
    void SpawnFormatDecideDialog();
    void SpawnFormatConfirmDialog();
    void SpawnFormattingDialog();
    void SpawnFormatCancelDialog();
    void SpawnFormatFailDialog();
    void SpawnFormatSuccessDialog();
    void SpawnNoSpaceDialog(SaveGameTarget::NoSpaceType type);
    void SpawnOverwriteDialog();
    void SpawnSaveConfirmDialog();
    void SpawnSavingDialog();
    void SpawnSaveSucceededDialog();
    void SpawnSaveFailedDialog();
    void SpawnMemCardRemovedDialog();
    bool PerformSaveGame();
    void BGCall_SaveGame();
    static void BGExec_SaveGame(void* pSGT_);
    int GetDevice() const { return m_M2MparentTarget->GetDevice(); }

private:
    M2MTarget* m_M2MparentTarget;
#if defined(EA_PLATFORM_REVOLUTION)
    bool m_bCheckingBothSlots;
    bool m_bOnOtherSlot;
    unsigned int m_curDiskOpenCount;
#endif
    MemoryDevicePort_t m_port;
    SaveGameTarget::SaveState m_state;
    bool m_bSelectionMade;
    SaveGamePass m_saveGamePass;
    int m_saveGameFlags;
    EMC_OpStatus m_saveGameOps;
    bool m_bSaveSucceeded;
    bool m_bUpdateWalls;
    bool m_bSimulatorPaused;
    bool m_bAttemptedFormat;
    bool m_bFormatSucceeded;
    bool m_bCardRemovedDuringSave;
    int m_filterId;
    int m_nNumFramesToWait;
    QTimer m_saveTimer;
    float m_minimumDisplayTime;
};

#endif
