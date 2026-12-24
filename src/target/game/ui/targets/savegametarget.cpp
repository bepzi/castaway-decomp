#include "target/game/ui/targets/savegametarget.h"
#include "common/engine/utility/qtimer.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/global.h"
#include "target/game/simsmemcardwrap.h"
#include "target/game/optionsrecon.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/gamesound.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/core/e_audio.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/house.h"
#include "target/game/simulator/core/neighborhood.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/ui/core/platformtextids.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/bg.h"
#include "target/game/aptviewer.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/base/core/e_sleep.h"
#include "common/engine/graphics/e_graphics.h"
#include "common/engine/core/background.h"
#if defined(EA_PLATFORM_PS2)
#include "common/engine/ps2/e_ps2memorycard.h"
#elif defined(EA_PLATFORM_REVOLUTION)
#include "target/game/Wii/homebuttonmenu.h"
#include "target/game/statemachine/trcstate.h"
#include "common/engine/ngc/e_ngcengine.h"
#include "common/engine/ngc/e_ngcaudio.h"
#endif

#if defined(EA_PLATFORM_REVOLUTION)
void SaveGameTarget::RestoreMusic()
{
    if (GetSoundPlayer())
    {
        GetSoundPlayer()->ResumeSounds();
        GetSoundPlayer()->ResumeMusic();
    }
    if (_pActualAudio)
    {
        _pActualAudio->ResumeMusic();
    }
    gAudioEnabled = 1;
}

void SaveGameTarget::PauseMusic()
{
    if (GetSoundPlayer())
    {
        GetSoundPlayer()->PauseMusic();
        GetSoundPlayer()->PauseSounds();
    }
    if (_pActualAudio)
    {
        _pActualAudio->PauseMusic();
        _pActualAudio->Flush(true);
        _pActualAudio->Update();
        _pActualAudio->Update();
    }
    gAudioEnabled = 0;
}
#endif

SaveGameTarget::SaveGameTarget(M2MTarget* parent, const MemoryDevicePort_t& port_, int saveGameFlags_)
    : m_M2MparentTarget(parent)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_bCheckingBothSlots(false)
    , m_bOnOtherSlot(false)
#endif
    , m_port(port_)
    , m_state(STATE_STARTCHECKS)
    , m_bSelectionMade(true)
    , m_saveGamePass(eSTAGE_INACTIVE)
    , m_saveGameFlags(saveGameFlags_)
    , m_saveGameOps(EMC_FAILURE)
    , m_bSaveSucceeded(false)
    , m_bUpdateWalls(false)
    , m_bSimulatorPaused(false)
    , m_bAttemptedFormat(false)
    , m_bFormatSucceeded(false)
    , m_bCardRemovedDuringSave(false)
    , m_minimumDisplayTime(0.0f)
{
    m_saveResult = kResultPending;
    UI_OBJECT_BASE_INIT(SaveGameTarget, "SaveGameTarget");
    UI_DIALOG_INIT(SaveGameTarget, "SaveGameTarget");
    timeoutEnabled = 0;
    smallDialogFlag = 0;
    positioning = 3;
    InstallUpdate(UIUpdateTable::eHighPriority);
}

SaveGameTarget::~SaveGameTarget()
{
    UIObjectBaseClean();
#if defined(EA_PLATFORM_REVOLUTION)
    _wiiHomeButton.Enable();
    if (m_saveResult != kResultSucceeded)
    {
        TRCStateMachine::Monitor(true, 0);
    }
#endif
}

void SaveGameTarget::SelectionCallback(int selection)
{
    m_bSelectionMade = true;
    switch (m_state)
    {
        case STATE_FORMATDECIDE:
            switch (selection)
            {
                case kSelection0:
                    m_state = STATE_FORMATCONFIRM;
                    break;
                case kSelection1:
                case kSelection3:
#if defined(EA_PLATFORM_REVOLUTION)
                    m_state = STATE_FORMATCANCEL;
#else
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
#endif
                    break;
            }
            break;

        case STATE_FORMATCONFIRM:
            switch (selection)
            {
                case kSelection0:
                    m_state = STATE_STARTFORMAT;
                    break;
                case kSelection1:
                case kSelection3:
                    m_state = STATE_FORMATCANCEL;
                    break;
            }
            break;

        case STATE_FORMATCANCEL:
            switch (selection)
            {
                case kSelection0:
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
                    break;
                case kSelection1:
                case kSelection3:
                    m_state = STATE_FORMATDECIDE;
                    break;
            }
            break;

#if defined(EA_PLATFORM_REVOLUTION)
        case STATE_FORMATFAIL:
            switch (selection)
            {
                case kSelection0:
                    m_state = STATE_STARTCHECKS;
                    break;
                case kSelection1:
                    m_saveResult = kResultSaveSkipped;
                    break;
                case kSelection3:
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
                    break;
            }
            break;
#endif

        case STATE_FORMATSUCCESS:
            m_state = STATE_STARTCHECKS;
            break;

        case STATE_OVERWRITE:
            switch (selection)
            {
                case kSelection0:
                    m_state = STATE_STARTSAVING;
                    break;
                case kSelection1:
                case kSelection3:
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
                    break;
            }
            break;

        case STATE_SAVECONFIRM:
            switch (selection)
            {
                case kSelection0:
                    m_state = STATE_STARTSAVING;
                    break;
                case kSelection1:
                case kSelection3:
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
                    break;
            }
            break;

#if defined(EA_PLATFORM_REVOLUTION)
        case STATE_WRONGDEVICE:
        case STATE_CARDDAMAGED:
        case STATE_CARDCORRUPT:
            if (m_saveGameFlags & kSaveFlagReportCancel)
            {
                m_saveResult = kResultCancelled;
                m_bSelectionMade = false;
            }
            else
            {
                m_state = STATE_RETURNFAILED;
            }
            break;

        case STATE_NOSPACE:
            switch (selection)
            {
                case kSelection3:
                default:
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
                    break;
                case kSelection0:
                    m_saveResult = kResultSaveSkipped;
                    break;
                case kSelection1:
                    RequestReset(RESET_RETURN_TO_MENU);
                    m_bSelectionMade = false;
                    break;
            }
            break;
#else
        case STATE_SAVESUCCEEDED:
            m_saveResult = kResultSucceeded;
            break;

        case STATE_NOSPACE:
            switch (selection)
            {
                case kSelection0:
                    m_saveResult = kResultSaveSkipped;
                    break;
                case kSelection1:
                    m_state = STATE_RETURNFAILEDRETRY;
                    break;
                case kSelection3:
                    if (m_saveGameFlags & kSaveFlagReportCancel)
                    {
                        m_saveResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILEDRETRY;
                    }
                    break;
            }
            break;
#endif

        default:
            m_state = STATE_RETURNFAILED;
            break;
    }
}

void SaveGameTarget::ZeroInputCallback()
{
    switch (m_state)
    {
        case STATE_STARTCHECKS:
#if defined(EA_PLATFORM_REVOLUTION)
            if (m_saveGameFlags & kSaveFlagCheckCardInSlot)
            {
                bool bCardInSlot = true;
                SimsMemCardWrap::IsCardInSlot(m_port.device, bCardInSlot);
                if (!bCardInSlot)
                {
                    HideDialog();
                    m_saveResult = kResultNoCard;
                    m_bSelectionMade = false;
                }
                else
                {
                    m_state = STATE_CHECKCARD;
                    m_bSelectionMade = true;
                }
            }
            else
            {
                m_state = STATE_CHECKCARD;
                m_bSelectionMade = true;
            }
#else
            m_minimumDisplayTime = 1.0f;
#endif
            break;

        case STATE_STARTFORMAT:
            m_bAttemptedFormat = false;
            m_state = STATE_FORMATTING;
            m_bSelectionMade = true;
            break;
        case STATE_STARTSAVING:
            m_state = STATE_SAVING;
            m_bSelectionMade = true;
            break;
        case STATE_SAVING:
            break;
    }
}

void SaveGameTarget::Update()
{
    if (m_saveResult != kResultPending || _globals.m_pG2DTarget->HasPendingTransition())
    {
        return;
    }

    if (m_state == STATE_MEMCARDREMOVED)
    {
        m_state = STATE_NOCARD;
        m_bSelectionMade = false;
        SpawnMemCardRemovedDialog();
        return;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (m_state != STATE_NOCARD && m_state != STATE_STARTCHECKS && m_state != STATE_STARTSAVING &&
        m_state != STATE_STARTFORMAT && m_state != STATE_MEMCARDREMOVED && m_state != STATE_RETURNFAILED &&
        m_state != STATE_SAVINGFAILED && m_state != STATE_FORMATTING && m_state != STATE_SAVESUCCEEDED &&
        m_state != STATE_FORMATSUCCESS && !g_backgroundSaveInProgress)
    {
        bool bCardInSlot = true;
        EMC_OpStatus ops = SimsMemCardWrap::IsCardInSlot(m_port.device, bCardInSlot);
        if (m_state == STATE_SAVING && !bCardInSlot)
        {
            m_bCardRemovedDuringSave = true;
        }
        else if (ops == EMC_SUCCESS && !bCardInSlot)
        {
            if (m_bOnOtherSlot)
            {
                m_bOnOtherSlot = false;
                HideDialog();
                m_saveResult = kResultCardOnOtherSlot;
                return;
            }

            HideDialog();
            m_state = STATE_MEMCARDREMOVED;
            return;
        }
        else
        {
            m_bCheckingBothSlots = false;
            m_bOnOtherSlot = false;
        }
    }
#else
    if (m_state == STATE_STARTCHECKS && m_minimumDisplayTime > 0.0f)
    {
        m_minimumDisplayTime -= _dt;
        if (m_minimumDisplayTime <= 0.0f)
        {
            if (m_saveGameFlags & kSaveFlagCheckCardInSlot)
            {
                bool bCardInSlot = true;
                SimsMemCardWrap::IsCardInSlot(m_port.device, bCardInSlot);
                if (!bCardInSlot)
                {
                    HideDialog();
                    m_saveResult = kResultNoCard;
                    m_bSelectionMade = false;
                }
                else
                {
                    m_state = STATE_CHECKCARD;
                    m_bSelectionMade = true;
                }
            }
            else
            {
                m_state = STATE_CHECKCARD;
                m_bSelectionMade = true;
            }
        }
    }

    if (m_state != STATE_NOCARD && m_state != STATE_STARTCHECKS && m_state != STATE_STARTSAVING &&
        m_state != STATE_STARTFORMAT && m_state != STATE_MEMCARDREMOVED && m_state != STATE_RETURNFAILED &&
        m_state != STATE_SAVINGFAILED && m_state != STATE_FORMATTING && m_state != STATE_SAVESUCCEEDED &&
        m_state != STATE_FORMATSUCCESS && m_state != STATE_FORMATFAIL && !g_backgroundSaveInProgress)
    {
        bool bCardInSlot = true;
        EMC_OpStatus ops = SimsMemCardWrap::IsCardInSlot(m_port.device, bCardInSlot);
        if (m_state == STATE_SAVING && !bCardInSlot)
        {
            m_bCardRemovedDuringSave = true;
        }
        else if (ops == EMC_SUCCESS && !bCardInSlot)
        {
            HideDialog();
            m_state = STATE_MEMCARDREMOVED;
            return;
        }
    }
#endif

    if (!m_bSelectionMade)
    {
        return;
    }

    m_bSelectionMade = false;

    switch (m_state)
    {
        case STATE_STARTCHECKS:
            SpawnCheckingDialog();
            break;
        case STATE_RETURNFAILED:
            m_saveResult = kResultFailed;
            break;
        case STATE_RETURNFAILEDRETRY:
            m_saveResult = kResultFailedRetry;
            break;
        case STATE_CHECKCARD:
            if (PerformMemoryCardChecks())
            {
#if defined(EA_PLATFORM_REVOLUTION)
                m_state = STATE_STARTSAVING;
#else
                if (m_bAttemptedFormat && m_bFormatSucceeded)
                {
                    m_state = STATE_STARTSAVING;
                }
                else
                {
                    m_state = STATE_SAVECONFIRM;
                }
#endif
                m_bSelectionMade = true;
            }
            break;
        case STATE_FORMATDECIDE:
            SpawnFormatDecideDialog();
            break;
        case STATE_FORMATCONFIRM:
            SpawnFormatConfirmDialog();
            break;
        case STATE_STARTFORMAT:
            SpawnFormattingDialog();
            break;
        case STATE_FORMATSUCCESS:
            SpawnFormatSuccessDialog();
            break;
        case STATE_FORMATFAIL:
            SpawnFormatFailDialog();
            break;

        case STATE_FORMATTING:
        {
            m_bFormatSucceeded = false;
            EMC_OpStatus ops = SimsMemCardWrap::FormatCard(m_port.device);
            m_bAttemptedFormat = true;

            HideDialog();
#if defined(EA_PLATFORM_REVOLUTION)
            _pEngine->SetResetAllowed(true);
            RestoreMusic();

            if (ops == EMC_SUCCESS)
            {
                m_bFormatSucceeded = true;
                bool bIsFormatted;
                ops = SimsMemCardWrap::IsCardFormatted(m_port.device, bIsFormatted);
                if (ops == EMC_NOCARD)
                {
                    m_state = STATE_MEMCARDREMOVED;
                }
                else if (bIsFormatted)
                {
                    m_state = STATE_FORMATSUCCESS;
                }
                else
                {
                    m_state = STATE_FORMATFAIL;
                }
                m_bSelectionMade = true;
            }
            else if (ops == EMC_NOCARD)
            {
                m_state = STATE_MEMCARDREMOVED;
            }
            else
            {
                m_bSelectionMade = true;
                m_state = STATE_FORMATFAIL;
            }
#else
            if (ops == EMC_SUCCESS)
            {
                m_bFormatSucceeded = true;
                m_state = STATE_FORMATSUCCESS;
                m_bSelectionMade = true;
            }
            else
            {
                m_bSelectionMade = true;
                m_state = STATE_FORMATFAIL;
            }
#endif
            break;
        }

        case STATE_FORMATCANCEL:
            SpawnFormatCancelDialog();
            break;
        case STATE_SAVINGFAILED:
            SpawnSaveFailedDialog();
            break;
        case STATE_SAVECONFIRM:
            SpawnSaveConfirmDialog();
            break;

        case STATE_STARTSAVING:
            if (m_saveGameFlags & kSaveFlagSilent)
            {
                HideDialog();
                m_saveResult = kResultSucceeded;
            }
            else
            {
#if defined(EA_PLATFORM_REVOLUTION)
                HideDialogCursor(true);
#else
                _gd.SetCtrlDisableBit(GameData::kCtrlDisableBitMemCard);
#endif
                SpawnSavingDialog();
                m_bCardRemovedDuringSave = false;
                m_saveGamePass = eSTAGE_0_PRESAVE;
            }
            break;

        case STATE_SAVING:
            switch (m_saveGamePass)
            {
                case eSTAGE_0_PRESAVE:
                    m_bSelectionMade = true;
                    m_saveTimer.SetLastTime();
                    m_bSaveSucceeded = PerformSaveGame();
                    m_saveGamePass = eSTAGE_BG_WAITBEFORESAVE;
                    PerformSaveGame();
                    break;
                case eSTAGE_BG_WAITBEFORESAVE:
                case eSTAGE_BG_WAITBEFORESAVE2:
                case eSTAGE_BG_WAITBEFORESAVE3:
                    PerformSaveGame();
                    break;
                case eSTAGE_BG_WAITONSAVE:
                case eSTAGE_BG_WAITONSAVE2:
                case eSTAGE_BG_WAITONSAVE3:
                case eSTAGE_POSTSAVE:
                    PerformSaveGame();
                    break;
                case eSTAGE_INACTIVE:
                    break;
            }
            break;

        case STATE_SAVESUCCEEDED:
            SpawnSaveSucceededDialog();
            break;
    }
}

void SaveGameTarget::Hide() { HideDialog(); }

int SaveGameTarget::GetResult() { return m_saveResult; }

bool SaveGameTarget::PerformMemoryCardChecks()
{
    EMC_OpStatus ops;

#if defined(EA_PLATFORM_REVOLUTION)
    bool bWrongDevice = false;
    ops = SimsMemCardWrap::IsWrongDevice(m_port.device, bWrongDevice);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }
    if (bWrongDevice)
    {
        if (m_saveGameFlags & kSaveFlagNoErrorDialogs)
        {
            HideDialog();
            m_state = STATE_RETURNFAILED;
            m_bSelectionMade = true;
        }
        else
        {
            m_state = STATE_WRONGDEVICE;
            SpawnWrongDeviceDialog();
        }
        return false;
    }
#endif

    bool bCardDamaged = true;
    ops = SimsMemCardWrap::IsCardDamaged(m_port, bCardDamaged);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }
    if (bCardDamaged)
    {
        if (m_saveGameFlags & kSaveFlagNoErrorDialogs)
        {
            HideDialog();
            m_bSelectionMade = true;
            m_state = STATE_RETURNFAILED;
        }
        else
        {
            m_state = STATE_CARDDAMAGED;
            SpawnCardDamagedDialog();
        }
        return false;
    }

    bool bCardCorrupt = true;
    ops = SimsMemCardWrap::IsCardCorrupted(m_port, bCardCorrupt);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    if (bCardCorrupt)
    {
        if (m_saveGameFlags & kSaveFlagNoErrorDialogs)
        {
            HideDialog();
            m_bSelectionMade = true;
            m_state = STATE_RETURNFAILED;
        }
        else
        {
            m_state = STATE_CARDCORRUPT;
            SpawnCardCorruptDialog();
        }
        return false;
    }
#endif

    bool bCardFormatted = false;
    ops = SimsMemCardWrap::IsCardFormatted(m_port.device, bCardFormatted);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }

    if (ops == EMC_WRONGCARDTYPE)
    {
        if (m_saveGameFlags & kSaveFlagNoErrorDialogs)
        {
            HideDialog();
            m_bSelectionMade = true;
            m_state = STATE_RETURNFAILED;
        }
        else
        {
            m_state = STATE_CARDCORRUPT;
            SpawnCardCorruptDialog();
        }
        return false;
    }

    if (!bCardFormatted)
    {
        if (m_saveGameFlags & kSaveFlagNoErrorDialogs)
        {
            HideDialog();
            m_bSelectionMade = true;
            m_state = STATE_RETURNFAILED;
        }
        else
        {
            m_state = STATE_FORMATDECIDE;
            SpawnFormatDecideDialog();
        }
        return false;
    }

    bool bHasSavedGame = false;
    ops = SimsMemCardWrap::HasSavedGame(m_port, bHasSavedGame);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (bHasSavedGame)
#else
    if (bHasSavedGame && !bCardCorrupt)
#endif
    {
        if (!(m_saveGameFlags & kSaveFlagSilent))
        {
            m_state = STATE_OVERWRITE;
            SpawnOverwriteDialog();
            return false;
        }
    }
    else
    {
#if !defined(EA_PLATFORM_REVOLUTION)
        if (bCardCorrupt)
        {
            SimsMemCardWrap::DeleteFile(m_port);
        }
#endif

        bool bHasSpace = false;
        unsigned int status;
        ops = SimsMemCardWrap::HasSpaceForSave(m_port.device, bHasSpace, &status);
        if (ops == EMC_NOCARD)
        {
            HideDialog();
            m_state = STATE_MEMCARDREMOVED;
            return false;
        }
        if (!bHasSpace)
        {
            if (m_saveGameFlags & kSaveFlagFailOnNoSpace)
            {
                HideDialog();
                m_state = STATE_RETURNFAILED;
                m_saveResult = kResultNoSpace;
                return false;
            }
            if (m_saveGameFlags & kSaveFlagNoErrorDialogs)
            {
                HideDialog();
                m_state = STATE_RETURNFAILED;
                m_bSelectionMade = true;
                return false;
            }

            m_state = STATE_NOSPACE;
            switch (status)
            {
#if defined(EA_PLATFORM_REVOLUTION)
                case SimsMemCardWrap::kSpaceStatusNoFiles:
                    SpawnNoSpaceDialog(NOSPACE_FILES);
                    break;
                case SimsMemCardWrap::kSpaceStatusNoSpace:
                case SimsMemCardWrap::kSpaceStatusNoFiles | SimsMemCardWrap::kSpaceStatusNoSpace:
#elif defined(EA_PLATFORM_PS2)
                case EPs2MemoryCard::kSpaceStatusNoFolders:
                    SpawnNoSpaceDialog(NOSPACE_FOLDERS);
                    break;
                case EPs2MemoryCard::kSpaceStatusNoFiles:
                    SpawnNoSpaceDialog(NOSPACE_FILES);
                    break;
#endif
                default:
                    SpawnNoSpaceDialog(NOSPACE);
                    break;
            }
            return false;
        }
    }

    return true;
}

void SaveGameTarget::SpawnCheckingDialog()
{
    m_M2MparentTarget->HideWidget();
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("info_checkingdata"));
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString(HDD_TEXT_ID("info_checkingdata"));
            break;
    }

    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 0;
    number_of_selections = 0;
    preselected = kSelection0;
    continueType = 1;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
    _wiiHomeButton.Disable(0, 0);
#endif
}

void SaveGameTarget::SpawnCardCorruptDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_corrupt"));
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString(HDD_TEXT_ID("ok_corrupt"));
            break;
    }

    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnWrongDeviceDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    selection0 = _globals.GetMemCardString("retry");
    selection1 = _globals.GetMemCardString("ngc_continue");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
#else
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
#endif

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnCardDamagedDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            if (m_saveGameFlags & kSaveFlagUnknown8)
            {
                body = _globals.GetMemCardString(NULL);
            }
            else
            {
                body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_damaged"));
            }
            break;
        case DEVICE_HDD:
#if defined(EA_PLATFORM_REVOLUTION)
            body = _globals.GetNewUIString("option_generic_no_save", NULL);
#else
            body = _globals.GetMemCardString(HDD_TEXT_ID("ok_damaged"));
#endif
            break;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    selection0 = _globals.GetMemCardString("retry");
    selection1 = _globals.GetMemCardString("ngc_continue");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
#else
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
#endif

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatDecideDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("yesno_format"));
            break;
    }

    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection1;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatConfirmDialog()
{
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("yesno_formaterase"));
            break;
    }

    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection1;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormattingDialog()
{
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("info_formatting"));
            break;
    }

    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 0;
    number_of_selections = 0;
    preselected = kSelection0;
    continueType = 1;

#if defined(EA_PLATFORM_REVOLUTION)
    _pEngine->SetResetAllowed(false);
    PauseMusic();
#endif
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatCancelDialog()
{
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("yesno_cancelformat"));
            break;
    }

    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatFailDialog()
{
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_badformat"));
            break;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    selection0 = _globals.GetMemCardString("retry");
    selection1 = _globals.GetMemCardString("ngc_continue");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
#else
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
#endif

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnFormatSuccessDialog()
{
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_goodformat"));
            break;
    }

    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

#if defined(EA_PLATFORM_REVOLUTION)
void SaveGameTarget::SpawnNoSpaceDialog(SaveGameTarget::NoSpaceType type)
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString("ngc_ok_nospace_body");
            break;
        case DEVICE_HDD:
            switch (type)
            {
                case NOSPACE:
                    body = _globals.GetMemCardString("ngc_ok_nospace_body");
                    break;
                case NOSPACE_FOLDERS:
                    body = _globals.GetMemCardString(NULL);
                    break;
                case NOSPACE_FILES:
                    body = _globals.GetMemCardString("wii_nospace");
                    break;
            }
            break;
    }

    selection0 = _globals.GetMemCardString("ngc_continue");
    if (m_saveGameFlags & kSaveFlagOfferManageMemCard)
    {
        selection1 = _globals.GetMemCardString("ngc_manage_memcard");
        number_of_selections = 2;
    }
    else
    {
        selection1 = (const unsigned short*)L"";
        number_of_selections = 1;
    }
    selection2 = (const unsigned short*)L"";
    preselected = kSelection0;
    backoutEnabled = 1;
    continueType = 0;

    SpawnDialog();
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
}
#else
void SaveGameTarget::SpawnNoSpaceDialog(SaveGameTarget::NoSpaceType type)
{
    HideDialog();

    bool bOfferToContinue = false;
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_nospace"));
            bOfferToContinue = true;
            break;
        case DEVICE_HDD:
            switch (type)
            {
                case NOSPACE:
                    body = _globals.GetMemCardString(HDD_TEXT_ID("ok_nospace"));
                    break;
                case NOSPACE_FOLDERS:
                    body = _globals.GetMemCardString(HDD_TEXT_ID("boot_nofolders"));
                    break;
                case NOSPACE_FILES:
                    body = _globals.GetMemCardString(HDD_TEXT_ID("boot_nofiles"));
                    break;
            }
            break;
    }

    if (bOfferToContinue)
    {
        selection0 = _globals.GetMemCardString("yes");
        selection1 = _globals.GetMemCardString("no");
        selection2 = (const unsigned short*)L"";
        number_of_selections = 2;
        preselected = kSelection1;
    }
    else
    {
        selection0 = _globals.GetMemCardString("ok");
        selection1 = (const unsigned short*)L"";
        selection2 = (const unsigned short*)L"";
        number_of_selections = 1;
        preselected = kSelection0;
    }

    backoutEnabled = 1;
    continueType = 0;

    SpawnDialog();
}
#endif

void SaveGameTarget::SpawnOverwriteDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("yesno_overwrite"));
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString(HDD_TEXT_ID("yesno_overwrite"));
            break;
    }

    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection1;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void SaveGameTarget::SpawnSaveConfirmDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString("ps2_yesno_savegame_confirm_memcard_body");
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ps2_yesno_savegame_confirm_hdd_body");
            break;
    }

    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void SaveGameTarget::SpawnSavingDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("info_savingdata"));
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString(HDD_TEXT_ID("info_savingdata"));
            break;
    }

    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 0;
    number_of_selections = 0;
    preselected = kSelection0;
    continueType = 1;

#if defined(EA_PLATFORM_REVOLUTION)
    PauseMusic();
#endif
    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(false, 0);
    _wiiHomeButton.Disable(0, 0);
#endif
}

void SaveGameTarget::SpawnSaveSucceededDialog()
{
    HideDialog();
    body = _globals.GetMemCardString(PLATFORM_TEXT_ID("ok_savesuccess_body"));
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void SaveGameTarget::SpawnSaveFailedDialog()
{
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_savefailed"));
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString(HDD_TEXT_ID("ok_savefailed"));
            break;
    }

    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    number_of_selections = 1;
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void SaveGameTarget::SpawnMemCardRemovedDialog()
{
    m_M2MparentTarget->HideWidget();
    HideDialog();

    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(MEMCARD_TEXT_ID("ok_savegame_memcardremoved"));
            break;
    }

#if defined(EA_PLATFORM_REVOLUTION)
    selection0 = _globals.GetMemCardString("retry");
    selection1 = _globals.GetMemCardString("cancel");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
#else
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
#endif

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

static const float kMinSavingDialogSeconds = 3.0f;

bool SaveGameTarget::PerformSaveGame()
{
    switch (m_saveGamePass)
    {
        case eSTAGE_0_PRESAVE:
            m_bUpdateWalls = _gd.m_bUpdateWalls;
            _gd.m_bUpdateWalls = false;

            m_bSimulatorPaused = false;
            if (!GetSimulator()->IsPaused())
            {
                GetSimulator()->Pause();
                m_bSimulatorPaused = true;
            }

            if (_globals.m_pVibrate)
            {
                _globals.m_pVibrate->StopAllVibration();
            }

            if (!(m_saveGameFlags & kSaveFlagSkipHouse))
            {
                GetHouse()->ComputeAndStoreLotData();
                GetNeighborhood()->SaveHouse(GetNghResFile());
            }
            break;

        case eSTAGE_BG_WAITBEFORESAVE:
            if (BGCall_IsComplete())
            {
                m_saveGameOps = EMC_FAILURE;
                _pResLoader->EnableReloads(false);
                EController* pCtrl = _gpAptViewer->GetPlayersController();
                m_filterId =
                    pCtrl->AddFilter(E_BTN_ALL_MASK, "BackGroundSaveGrabControl", EController::kDefaultFilterPriority);
                _pResLoader->FlushCommandQueue();

                if (!m_M2MparentTarget->m_bInCreateASim)
                {
                    EVec3 old_background_color;
                    int old_background_alpha;
                    _pGfx->GetBackgroundColor(old_background_color, old_background_alpha);
                    // RETAIL BUG: stops drawing the world but the EFB is still cleared each frame: the save shows the bare clear colour
                    _pGfx->SetBackgroundColor(old_background_color, old_background_alpha, false);
                }

                m_nNumFramesToWait = 5;
                m_saveGamePass = eSTAGE_BG_WAITBEFORESAVE2;
                PerformSaveGame();
            }
            m_bSelectionMade = true;
            break;

        case eSTAGE_BG_WAITBEFORESAVE2:
            if (m_nNumFramesToWait-- <= 0)
            {
                m_saveGamePass = eSTAGE_BG_WAITBEFORESAVE3;
                PerformSaveGame();
            }
            m_bSelectionMade = true;
            break;

        case eSTAGE_BG_WAITBEFORESAVE3:
            g_backgroundSaveInProgress = true;
            BGCall_SaveGame();
            m_bSelectionMade = true;
            m_saveGamePass = eSTAGE_BG_WAITONSAVE;
            break;

        case eSTAGE_BG_WAITONSAVE:
            if (BGCall_IsComplete())
            {
                g_backgroundSaveInProgress = false;
                m_nNumFramesToWait = 1;
                m_saveGamePass = eSTAGE_BG_WAITONSAVE2;
                PerformSaveGame();
            }
            m_bSelectionMade = true;
            break;

        case eSTAGE_BG_WAITONSAVE2:
            if (m_nNumFramesToWait-- <= 0)
            {
                m_saveGamePass = eSTAGE_BG_WAITONSAVE3;
                PerformSaveGame();
            }
            m_bSelectionMade = true;
            break;

        case eSTAGE_BG_WAITONSAVE3:
        {
            if (!m_M2MparentTarget->m_bInCreateASim)
            {
                EVec3 old_background_color;
                int old_background_alpha;
                _pGfx->GetBackgroundColor(old_background_color, old_background_alpha);
                _pGfx->SetBackgroundColor(old_background_color, old_background_alpha, true);
            }

            EController* pCtrl = _gpAptViewer->GetPlayersController();
            pCtrl->RemoveFilter(m_filterId);

            m_saveGamePass = eSTAGE_POSTSAVE;
            m_bSelectionMade = true;
            break;
        }

        case eSTAGE_POSTSAVE:
        {
            if (m_bSimulatorPaused)
            {
                GetSimulator()->Resume();
            }
            _gd.m_bUpdateWalls = m_bUpdateWalls;

            if (m_saveGameOps == EMC_SUCCESS)
            {
                UIDB::UIDBSetInt("SelectedSaveGame", m_port.device);
                m_bSaveSucceeded = true;
            }

            float secsRemaining = kMinSavingDialogSeconds - m_saveTimer.LastTime();
            if (secsRemaining > 0.0f)
            {
                ESleep sleeper;
                sleeper.Sleep(1000.0f * secsRemaining);
            }

            HideDialog();
#if defined(EA_PLATFORM_REVOLUTION)
            _pEngine->SetResetAllowed(true);
            RestoreMusic();
            HideDialogCursor(false);

            if (m_bSaveSucceeded)
            {
                m_saveResult = kResultSucceeded;
            }
            else if (m_saveGameOps == EMC_NOCARD || m_bCardRemovedDuringSave)
            {
                m_state = STATE_SAVINGFAILED;
                m_bSelectionMade = true;
            }
            else
            {
                m_state = STATE_CARDDAMAGED;
                SpawnCardDamagedDialog();
            }
#else
            if (m_bSaveSucceeded)
            {
                m_state = STATE_SAVESUCCEEDED;
                m_bSelectionMade = true;
            }
            else
            {
                m_state = STATE_SAVINGFAILED;
                m_bSelectionMade = true;
            }

            _gd.ClearCtrlDisableBit(GameData::kCtrlDisableBitMemCard);
#endif

            m_saveGamePass = eSTAGE_INACTIVE;
            return m_bSaveSucceeded;
        }

        case eSTAGE_1_XBOX_SPAWNEXTRADIALOG:
        case eSTAGE_2_XBOX_FORCESELECTION:
        case eSTAGE_3_SAVENOW:
        case eSTAGE_INACTIVE:
            break;
    }

    return false;
}

void SaveGameTarget::BGCall_SaveGame()
{
    _bg.Start();
    _pBackground->ExecuteArgRoutine(BGExec_SaveGame, this);
}

void SaveGameTarget::BGExec_SaveGame(void* pSGT_)
{
    SaveGameTarget* pSGT = (SaveGameTarget*)pSGT_;
    if (pSGT)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        PauseMusic();
        pSGT->m_saveGameOps = SimsMemCardWrap::SaveGame(pSGT->m_port, false);
        RestoreMusic();
#else
        _pEngine->SetResetAllowed(false);
        pSGT->m_saveGameOps = SimsMemCardWrap::SaveGame(pSGT->m_port, false);
        _pEngine->SetResetAllowed(true);
#endif
    }
    _bg.End();
}
