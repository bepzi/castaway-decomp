#include "target/game/ui/targets/ps2/boottarget.h"
#include "common/base/core/e_platformfilesystem.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/utility/e_memorycard.h"
#include "target/game/aptviewer.h"
#include "target/game/global.h"
#include "target/game/simsmemcardwrap.h"
#include "target/game/ui/core/platformtextids.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiscreenmanager.h"

static const float kCheckingDelay = 1.0f;

BootTarget::BootTarget()
    : m_state(kStateChecking)
    , m_bCard1InSlot(false)
    , m_bCard2InSlot(false)
    , m_bHDDReady(false)
    , m_bTriedSecondCard(false)
{
    UI_OBJECT_BASE_INIT(BootTarget, "BootTarget");
    UI_DIALOG_INIT(BootTarget, "BootTarget");

    InstallUpdate(UIUpdateTable::eHighPriority);

    bool bHDDReady = _eorFileSys.HDDInitialized() && _eorFileSys.HDDSaveInitialized();
    if (bHDDReady)
    {
        if (CheckDevices())
        {
            m_state = kStateFinished;
        }
    }
    else
    {
        switch (_eorFileSys.GetHDDStatus())
        {
            case HDD_STAT_UNFORMATTED:
                if (CanSave() && (m_bCard1InSlot || m_bCard2InSlot))
                {
                    m_state = kStateFinished;
                }
                else
                {
                    m_state = kStateHDDUnformatted;
                    SpawnHDDUnformattedDialog();
                }
                break;

            case HDD_STAT_NO_SPACE_FOR_YOURSAVE_DIR:
                if (CanSave() && (m_bCard1InSlot || m_bCard2InSlot))
                {
                    m_state = kStateFinished;
                }
                else
                {
                    m_state = kStateHDDNoFolders;
                    SpawnHDDNoFoldersDialog();
                }
                break;

            case HDD_STAT_NO_SPACE_FOR_YOURSAVE_FILES:
                if (CanSave() && (m_bCard1InSlot || m_bCard2InSlot))
                {
                    m_state = kStateFinished;
                }
                else
                {
                    m_state = kStateHDDNoFiles;
                    SpawnHDDNoFilesDialog();
                }
                break;

            case HDD_STAT_NO_SPACE_FOR_YOURSAVE_ZONES:
                if (CanSave() && (m_bCard1InSlot || m_bCard2InSlot))
                {
                    m_state = kStateFinished;
                }
                else
                {
                    m_state = kStateHDDNoSpace;
                    SpawnHDDNoSpaceDialog();
                }
                break;

            default:
                SpawnCheckingDialog();
                m_checkingDelay = kCheckingDelay;
                break;
        }
    }

    _globals._pAptViewer->SetUnmappedControllerRead(1);
}

BootTarget::~BootTarget()
{
    _globals._pAptViewer->SetUnmappedControllerRead(-1);
    UIObjectBaseClean();
}

inline void BootTarget::SelectionCallback(int selection)
{
    switch (m_state)
    {
        case kStateNoSpacePrompt:
            switch (selection)
            {
                case kSelection0:
                    m_state = kStateClosing;
                    break;
                case kSelection1:
                    m_state = kStateNoSpace;
                    break;
                case kSelection3:
                    m_state = kStateClosing;
                    break;
            }
            break;

        case kStateNoMemCardsPrompt:
            switch (selection)
            {
                case kSelection0:
                    m_state = kStateClosing;
                    break;
                case kSelection1:
                    m_state = kStateRetry;
                    break;
                case kSelection3:
                    m_state = kStateClosing;
                    break;
            }
            break;

        case kStateHDDUnformatted:
        case kStateHDDNoFolders:
        case kStateHDDNoFiles:
        case kStateHDDNoSpace:
            CheckDevices();
            break;
    }
}

inline void BootTarget::ZeroInputCallback()
{
    if (m_state == kStateChecking)
    {
        m_state = kStateCheckingDelay;
    }
    else if (CanSave())
    {
        HideDialog();
        m_state = kStateClosing;
    }
    else
    {
        HideDialog();
        m_state = kStateNoSpace;
    }
}

inline void BootTarget::DialogClosedCallback()
{
    if (m_state == kStateClosing)
    {
        m_state = kStateFinished;
    }
}

inline bool BootTarget::IsFinished()
{
    UIScreenManager* pScreenManager = _globals.m_pUIScreenManager;
    return m_state == kStateFinished && !pScreenManager->IsScreenManaged(UIScreenID_G2D);
}

void BootTarget::Update()
{
    if (_globals.m_pG2DTarget->HasPendingTransition())
        return;

    switch (m_state)
    {
        case kStateCheckingDelay:
            if (m_checkingDelay > 0.0f)
            {
                m_checkingDelay -= _dt;
                if (m_checkingDelay <= 0.0f)
                {
                    HideDialog();
                    if (CheckDevices())
                    {
                        if (!m_bTriedSecondCard && !m_bCard1InSlot && m_bCard2InSlot)
                        {
                            UIDB::UIDBSetInt("SelectedSaveGame", DEVICE_MEMCARD2);
                            SpawnCheckingDialog();
                            m_state = kStateChecking;
                            m_checkingDelay = kCheckingDelay;
                            m_bTriedSecondCard = true;
                        }
                        else if (m_bCard1InSlot || m_bCard2InSlot)
                        {
                            m_state = kStateFinished;
                        }
                        else
                        {
                            m_state = kStateNoMemCardsPrompt;
                            SpawnNoMemCardsDialog();
                            m_bTriedSecondCard = true;
                        }
                    }
                    else if (!m_bTriedSecondCard && m_bCard2InSlot)
                    {
                        UIDB::UIDBSetInt("SelectedSaveGame", DEVICE_MEMCARD2);
                        SpawnCheckingDialog();
                        m_state = kStateChecking;
                        m_checkingDelay = kCheckingDelay;
                        m_bTriedSecondCard = true;
                    }
                }
            }
            break;

        case kStateNoSpace:
            m_state = kStateNoSpacePrompt;
            SpawnNoSpaceDialog();
            break;

        case kStateNoSpacePrompt:
            if (HaveCardsChanged())
            {
                HideDialog();
                if (m_bCard1InSlot || m_bCard2InSlot || m_bHDDReady)
                {
                    CheckDevices();
                }
                else
                {
                    m_state = kStateNoMemCardsPrompt;
                    SpawnNoMemCardsDialog();
                }
            }
            break;

        case kStateNoMemCardsPrompt:
            if (HaveCardsChanged())
            {
                if (CheckDevices())
                {
                    SpawnCheckingDialog();
                    m_state = kStateCheckingDelay;
                    m_checkingDelay = kCheckingDelay;
                }
                else
                {
                    HideDialog();
                }
            }
            break;

        case kStateRetry:
            if (CheckDevices())
            {
                if (!m_bCard1InSlot && !m_bCard2InSlot)
                {
                    m_state = kStateNoMemCardsPrompt;
                    SpawnNoMemCardsDialog();
                }
                else
                {
                    m_state = kStateFinished;
                }
            }
            break;
    }
}

void BootTarget::SpawnNoSpaceDialog()
{
    if (m_bCard2InSlot && m_bCard1InSlot)
    {
        body = _globals.GetMemCardString(MEMCARD_TEXT_ID("boot_nospace_bothcards"));
    }
    else
    {
        body = _globals.GetMemCardString(MEMCARD_TEXT_ID("boot_nospace"));
    }

    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
    timeoutEnabled = 0;
    backoutEnabled = 0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    preselected = kSelection1;
    positioning = 3;

    SpawnDialog();
}

inline void BootTarget::SpawnHDDNoSpaceDialog()
{
    body = _globals.GetMemCardString(HDD_TEXT_ID("ok_nospace"));
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    timeoutEnabled = 0;
    backoutEnabled = 0;
    preselected = kSelection0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    positioning = 3;

    SpawnDialog();
}

inline void BootTarget::SpawnNoCardDialog()
{
    body = _globals.GetMemCardString(MEMCARD_TEXT_ID("boot_nocard"));
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    timeoutEnabled = 0;
    backoutEnabled = 0;
    preselected = kSelection0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    positioning = 3;

    SpawnDialog();
}

void BootTarget::SpawnNoMemCardsDialog()
{
    body = _globals.GetMemCardString(MEMCARD_TEXT_ID("boot_nomemcards"));
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
    timeoutEnabled = 0;
    backoutEnabled = 0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    preselected = kSelection1;
    positioning = 3;

    SpawnDialog();
}

inline void BootTarget::SpawnHDDUnformattedDialog()
{
    body = _globals.GetMemCardString(HDD_TEXT_ID("boot_unformatted"));
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    timeoutEnabled = 0;
    preselected = kSelection0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    positioning = 3;

    SpawnDialog();
}

inline void BootTarget::SpawnHDDNoFoldersDialog()
{
    body = _globals.GetMemCardString(HDD_TEXT_ID("boot_nofolders"));
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    timeoutEnabled = 0;
    preselected = kSelection0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    positioning = 3;

    SpawnDialog();
}

inline void BootTarget::SpawnHDDNoFilesDialog()
{
    body = _globals.GetMemCardString(HDD_TEXT_ID("boot_nofiles"));
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    timeoutEnabled = 0;
    preselected = kSelection0;
    smallDialogFlag = 0;
    continueType = 0;
    closeCallbackEnabled = 1;
    positioning = 3;

    SpawnDialog();
}

inline void BootTarget::SpawnCheckingDialog()
{
    body = _globals.GetMemCardString(MEMCARD_TEXT_ID("info_checkingdata"));
    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 0;
    number_of_selections = 0;
    preselected = kSelection0;
    continueType = 1;

    SpawnDialog();
}

inline bool BootTarget::HaveCardsChanged()
{
    bool bCard1InSlot = false;
    SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD1, bCard1InSlot);

    bool bCard2InSlot = false;
    SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD2, bCard2InSlot);

    if (bCard1InSlot != m_bCard1InSlot || bCard2InSlot != m_bCard2InSlot)
    {
        m_bCard1InSlot = bCard1InSlot;
        m_bCard2InSlot = bCard2InSlot;
        return true;
    }

    return false;
}

inline bool BootTarget::HasSavedGame()
{
    bool bCard1HasGame = false;
    SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t(DEVICE_MEMCARD1, SAVENUM_EXCLUSIVE), bCard1HasGame);

    bool bCard2HasGame = false;
    SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t(DEVICE_MEMCARD2, SAVENUM_EXCLUSIVE), bCard2HasGame);

    return bCard1HasGame || bCard2HasGame;
}

inline bool BootTarget::CheckDevices()
{
    if (CanSave())
    {
        m_state = kStateClosing;
        return true;
    }

    m_state = kStateNoSpace;
    return false;
}

bool BootTarget::CanSave()
{
    m_bCard1InSlot = false;
    SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD1, m_bCard1InSlot);

    m_bCard2InSlot = false;
    SimsMemCardWrap::IsCardInSlot(DEVICE_MEMCARD2, m_bCard2InSlot);

    m_bHDDReady = _eorFileSys.HDDInitialized() && _eorFileSys.HDDSaveInitialized();

    if (!HasAnyDevice())
        return true;

    bool bFormatted = true;
    bool bHasSpace = false;
    bool bHasSavedGame = false;

    if (m_bCard1InSlot)
    {
        UIDB::UIDBSetInt("SelectedSaveGame", DEVICE_MEMCARD1);

        SimsMemCardWrap::IsCardFormatted(DEVICE_MEMCARD1, bFormatted);
        if (!bFormatted)
            return true;

        SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t(DEVICE_MEMCARD1, SAVENUM_EXCLUSIVE), bHasSavedGame);
        if (bHasSavedGame)
            return true;

        SimsMemCardWrap::HasSpaceForSave(DEVICE_MEMCARD1, bHasSpace, NULL);
        if (bHasSpace)
            return true;
    }

    if (m_bCard2InSlot)
    {
        UIDB::UIDBSetInt("SelectedSaveGame", DEVICE_MEMCARD2);

        SimsMemCardWrap::IsCardFormatted(DEVICE_MEMCARD2, bFormatted);
        if (!bFormatted)
            return true;

        SimsMemCardWrap::HasSavedGame(MemoryDevicePort_t(DEVICE_MEMCARD2, SAVENUM_EXCLUSIVE), bHasSavedGame);
        if (bHasSavedGame)
            return true;

        SimsMemCardWrap::HasSpaceForSave(DEVICE_MEMCARD2, bHasSpace, NULL);
        if (bHasSpace)
            return true;
    }

    if (m_bHDDReady)
        return true;

    return false;
}
