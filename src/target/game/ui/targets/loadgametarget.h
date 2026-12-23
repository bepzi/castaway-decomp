#ifndef TARGET_GAME_UI_TARGETS_LOADGAMETARGET_H
#define TARGET_GAME_UI_TARGETS_LOADGAMETARGET_H

#include "target/game/ui/targets/m2mtarget.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/ui/core/uibase.h"

class M2MTarget;
class MemoryDevicePort_t;

class LoadGameTarget : public UIObjectBase, public UIDialog, public MemCardSaveLoad
{
public:
    enum LoadState
    {
        STATE_INITIALIZING = -1,
        STATE_CHECKING = 0,
        STATE_CHECKCARD = 1,
        STATE_LOADCONFIRM = 2,
        STATE_STARTLOAD = 3,
        STATE_LOADING = 4,
        STATE_LOADFAILED = 5,
        STATE_LOADSUCCEEDED = 6,
        STATE_MEMCARDREMOVED = 7,
        STATE_NOSAVE = 8,
        STATE_WRONGDEVICE = 9,
        STATE_CARDDAMAGED = 10,
        STATE_CARDCORRUPT = 11,
        STATE_INVALIDSAVE = 12,
        STATE_FORMATDECIDE = 13,
        STATE_FORMATCONFIRM = 14,
        STATE_FORMATCANCEL = 15,
        STATE_FORMATFAIL = 16,
        STATE_STARTFORMAT = 17,
        STATE_FORMATTING = 18,
        STATE_FORMATSUCCESS = 19,
        STATE_DELETE_FILE = 20,
        STATE_RETURNNOCARD = 21,
        STATE_RETURNFAILED = 22,
        STATE_CHECKING_TIMED = 23
    };
    enum LoadGameFlag
    {
        kLoadFlagOfferRetry = 1 << 0,
        kLoadFlagLoadCacheIfMissing = 1 << 1,
        kLoadFlagReportCancel = 1 << 2,
    };
    enum LoadGamePass
    {
        kLoadGamePassStart = 0,
        kLoadGamePassWait = 1,
        kLoadGamePassFinish = 2
    };

public:
    static void SetupCreateASim(int lot, int neighborId);
    virtual void Update();
    virtual ~LoadGameTarget();
    virtual void SelectionCallback(int selection);
    virtual void ZeroInputCallback();
    virtual int GetResult();
    LoadGameTarget(M2MTarget* parent, const MemoryDevicePort_t& port_, int loadGameFlags_);
    bool PerformMemoryCardChecks();
    bool PerformLoad();
    void SpawnCheckingDialog(bool amDeleting);
    void SpawnWrongDeviceDialog();
    void SpawnCardDamagedDialog();
    void SpawnCardCorruptDialog();
    void SpawnWrongSaveDialog();
    void SpawnNoSaveDialog();
    void SpawnLoadConfirmDialog();
    void SpawnLoadingDialog();
    void SpawnLoadSucceededDialog();
    void SpawnLoadFailedDialog();
    void SpawnMemCardRemovedDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    void SpawnFormatDecideDialog();
    void SpawnFormatConfirmDialog();
    void SpawnFormattingDialog();
    void SpawnFormatCancelDialog();
    void SpawnFormatFailDialog();
    void SpawnFormatSuccessDialog();
#endif
    void BackgroundPerformLoad();
    void BGCall_PerformLoad();
    static void BGExec_PerformLoad(void* p);
    int GetDevice() const { return m_M2MparentTarget->GetDevice(); }

private:
    M2MTarget* m_M2MparentTarget;
#if defined(EA_PLATFORM_REVOLUTION)
    bool bCheckingBothSlots;
    bool bOnOtherSlot;
    unsigned int m_curDiskOpenCount;
#endif
    MemoryDevicePort_t m_port;
    LoadGameTarget::LoadState m_state;
    bool m_bSelectionMade;
    int m_loadGamePass;
    int m_loadGameFlags;
    bool m_bContinueNoSpace;
    bool m_bLoadConfirmed;
    bool m_bPerformLoad;
    int m_filterId;
    float m_delayTimer;
};

#endif
