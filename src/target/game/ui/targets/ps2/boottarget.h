#ifndef TARGET_GAME_UI_TARGETS_PS2_BOOTTARGET_H
#define TARGET_GAME_UI_TARGETS_PS2_BOOTTARGET_H

#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/g2dtarget.h"

class BootTarget : public UIObjectBase, public UIDialog
{
public:
    enum State
    {
        kStateHDDUnformatted = 0,
        kStateHDDNoFolders = 1,
        kStateHDDNoFiles = 2,
        kStateHDDNoSpace = 3,
        kStateChecking = 4,
        kStateNoSpace = 5,
        kStateNoSpacePrompt = 6,
        kStateNoMemCardsPrompt = 7,
        kStateRetry = 8,
        kStateClosing = 9,
        kStateFinished = 10,
        kStateCheckingDelay = 11
    };

    static const float kCheckingDelay;

public:
    BootTarget();
    virtual ~BootTarget();
    virtual void SelectionCallback(int selection);
    virtual void ZeroInputCallback();
    virtual void DialogClosedCallback();
    virtual void Update();
    bool IsFinished();
    void SpawnHDDNoSpaceDialog();
    void SpawnHDDUnformattedDialog();
    void SpawnHDDNoFoldersDialog();
    void SpawnHDDNoFilesDialog();
    void SpawnCheckingDialog();
    void SpawnNoSpaceDialog();
    void SpawnNoMemCardsDialog();
    bool HaveCardsChanged();
    bool CheckDevices();
    bool CanSave();
    void StartSecondCardCheck();
    bool HasAnyDevice() const
    {
        if (!m_bCard1InSlot && !m_bCard2InSlot && !m_bHDDReady)
            return false;
        return true;
    }

private:
    State m_state;
    bool m_bCard1InSlot;
    bool m_bCard2InSlot;
    bool m_bHDDReady;
    float m_checkingDelay;
    bool m_bTriedSecondCard;
};

#endif
