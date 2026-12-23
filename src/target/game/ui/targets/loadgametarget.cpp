#include "target/game/ui/targets/m2mtarget.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/ui/targets/loadgametarget.h"
#include "target/game/ui/targets/m2mtarget.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/global.h"
#include "target/game/simsmemcardwrap.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/memorycardcache.h"
#include "target/game/optionsrecon.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/globs.h"
#include "common/engine/core/e_engine.h"
#include "target/game/bg.h"
#include "target/game/aptviewer.h"
#include "common/engine/resource/e_resloader.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/core/background.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/cas/casmediator.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "target/game/Wii/homebuttonmenu.h"
#include "target/game/statemachine/trcstate.h"
#include "common/engine/ngc/e_ngcengine.h"
#endif

void LoadGameTarget::SetupCreateASim(int lot, int neighborId)
{
    UIDB::UIDBSetInt("CAS_mode", CasMediator::kCasModeInGame);
    UIDB::UIDBSetInt("CAS_lotnumber", lot);
    UIDB::UIDBSetInt("CAS_neighborID", neighborId);
    UIDB::UIDBSetInt("PlayerNumber", 1);
}

LoadGameTarget::LoadGameTarget(M2MTarget* parent, const MemoryDevicePort_t& port_, int loadGameFlags_)
    : m_M2MparentTarget(parent)
    , bCheckingBothSlots(false)
    , bOnOtherSlot(false)
    , m_port(port_)
    , m_state(STATE_INITIALIZING)
    , m_bSelectionMade(false)
    , m_loadGamePass(kLoadGamePassStart)
    , m_loadGameFlags(loadGameFlags_)
    , m_bContinueNoSpace(false)
    , m_bLoadConfirmed(false)
    , m_bPerformLoad(false)
    , m_delayTimer(0.0f)
{
    m_loadResult = kResultPending;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &UIObjectBase::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &UIObjectBase::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &UIObjectBase::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &LoadGameTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "LoadGameTarget";
    UIObjectBaseInit();

    m_cbFtor = makeFunctor((CBFunctor1<int>*)NULL, *this, &LoadGameTarget::SelectionCallback);
    m_cbFtorZeroInputs = makeFunctor((CBFunctor0*)NULL, *this, &LoadGameTarget::ZeroInputCallback);
    m_cbFtorDialogClosed = makeFunctor((CBFunctor0*)NULL, *this, &UIDialog::DialogClosedCallback);
    m_dialogName = "LoadGameTarget";
    timeoutEnabled = 0;
    smallDialogFlag = 0;
    positioning = 3;

    InstallUpdate(UIUpdateTable::eHighPriority);
#if defined(EA_PLATFORM_REVOLUTION)
    m_curDiskOpenCount = gNumDiskErrors;
#endif
}

LoadGameTarget::~LoadGameTarget()
{
    UIObjectBaseClean();
#if defined(EA_PLATFORM_REVOLUTION)
    _wiiHomeButton.Enable();
    if (m_loadResult != kResultSucceeded)
    {
        TRCStateMachine::Monitor(true, 0);
    }
#endif
}

void LoadGameTarget::SelectionCallback(int selection)
{
    m_bSelectionMade = true;
    switch (m_state)
    {
        case STATE_LOADCONFIRM:
            switch (selection)
            {
                case kSelection0:
                    m_bLoadConfirmed = true;
                    m_state = STATE_STARTLOAD;
                    break;
                case kSelection1:
                case kSelection3:
                    m_state = STATE_RETURNFAILED;
                    break;
                case kSelection2:
                    break;
            }
            break;

        case STATE_WRONGDEVICE:
        case STATE_CARDDAMAGED:
        case STATE_FORMATFAIL:
            if (m_loadGameFlags & kLoadFlagOfferRetry)
            {
                switch (selection)
                {
                    case kSelection0:
                        m_state = STATE_INITIALIZING;
                        break;
                    case kSelection1:
                        if (m_loadGameFlags & kLoadFlagReportCancel)
                        {
                            m_loadResult = kResultCancelled;
                            m_bSelectionMade = false;
                        }
                        else
                        {
                            m_state = STATE_RETURNFAILED;
                        }
                        break;
                    case kSelection2:
                        break;
                    case kSelection3:
                        m_state = STATE_RETURNFAILED;
                        break;
                }
            }
            else
            {
                switch (selection)
                {
                    case kSelection0:
                        m_state = STATE_INITIALIZING;
                        break;
                    case kSelection1:
                        m_loadResult = kResultLoadSkipped;
                        break;
                    case kSelection2:
                        if (m_loadGameFlags & kLoadFlagReportCancel)
                        {
                            m_loadResult = kResultCancelled;
                            m_bSelectionMade = false;
                        }
                        else
                        {
                            m_state = STATE_RETURNFAILED;
                        }
                        break;
                    case kSelection3:
                        m_state = STATE_RETURNFAILED;
                        break;
                }
            }
            break;

        case STATE_CARDCORRUPT:
            if (m_loadGameFlags & kLoadFlagOfferRetry)
            {
                switch (selection)
                {
                    case kSelection0:
                        m_state = STATE_INITIALIZING;
                        break;
                    case kSelection2:
                        if (m_loadGameFlags & kLoadFlagReportCancel)
                        {
                            m_loadResult = kResultCancelled;
                            m_bSelectionMade = false;
                        }
                        else
                        {
                            m_state = STATE_RETURNFAILED;
                        }
                        break;
                    case kSelection3:
                        m_state = STATE_RETURNFAILED;
                        break;
                }
            }
            else
            {
                switch (selection)
                {
                    case kSelection0:
                        m_state = STATE_INITIALIZING;
                        break;
                    case kSelection1:
                        m_loadResult = kResultLoadSkipped;
                        break;
                    case kSelection2:
                        break;
                    case kSelection3:
                        m_state = STATE_RETURNFAILED;
                        break;
                }
            }
            break;

        case STATE_FORMATDECIDE:
            switch (selection)
            {
                case kSelection0:
                case kSelection2:
                    break;
                case kSelection1:
                case kSelection3:
                    m_state = STATE_FORMATCANCEL;
                    break;
            }
            break;

        case STATE_FORMATCONFIRM:
            switch (selection)
            {
                case kSelection0:
                case kSelection2:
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
                    if (m_loadGameFlags & kLoadFlagReportCancel)
                    {
                        m_loadResult = kResultCancelled;
                        m_bSelectionMade = false;
                    }
                    else
                    {
                        m_state = STATE_RETURNFAILED;
                    }
                    break;
                case kSelection1:
                case kSelection3:
                    m_state = STATE_CARDCORRUPT;
                    break;
                case kSelection2:
                    break;
            }
            break;

        case STATE_FORMATSUCCESS:
            m_state = STATE_CHECKCARD;
            break;

        case STATE_LOADFAILED:
        case STATE_INVALIDSAVE:
            if (m_loadGameFlags & kLoadFlagOfferRetry)
            {
                switch (selection + 1)
                {
                    case 0:
                        m_state = STATE_INITIALIZING;
                        break;
                    case kSelection0 + 1:
                        m_bSelectionMade = true;
                        m_state = STATE_DELETE_FILE;
                        SpawnCheckingDialog(true);
                        break;
                    case kSelection1 + 1:
                        if (m_loadGameFlags & kLoadFlagReportCancel)
                        {
                            m_loadResult = kResultCancelled;
                            m_bSelectionMade = false;
                        }
                        else
                        {
                            m_state = STATE_RETURNFAILED;
                        }
                        break;
                    case kSelection2 + 1:
                    default:
                        m_state = STATE_RETURNFAILED;
                        break;
                }
            }
            else
            {
                switch (selection + 1)
                {
                    case 0:
                        m_state = STATE_INITIALIZING;
                        break;
                    case kSelection0 + 1:
                        m_loadResult = kResultLoadSkipped;
                        break;
                    case kSelection1 + 1:
                        m_bSelectionMade = true;
                        m_state = STATE_DELETE_FILE;
                        SpawnCheckingDialog(true);
                        break;
                    case kSelection2 + 1:
                    default:
                        m_state = STATE_RETURNFAILED;
                        break;
                }
            }
            break;

        case STATE_RETURNNOCARD:
            switch (selection)
            {
                case kSelection0:
                    bCheckingBothSlots = false;
                    m_state = STATE_INITIALIZING;
                    break;
                case kSelection1:
                case kSelection3:
                    m_state = STATE_RETURNFAILED;
                    break;
                case kSelection2:
                    break;
            }
            break;

        case STATE_NOSAVE:
            m_loadResult = kResultCancelled;
            break;
        default:
            m_state = STATE_RETURNFAILED;
            break;
    }
}

void LoadGameTarget::ZeroInputCallback()
{
    switch (m_state)
    {
        case STATE_CHECKING:
            m_state = STATE_CHECKING_TIMED;
            m_delayTimer = 1.0f;
            break;
        case STATE_LOADING:
            m_bSelectionMade = true;
            break;
        case STATE_FORMATTING:
            m_bSelectionMade = true;
            break;
        case STATE_DELETE_FILE:
            m_bSelectionMade = true;
            break;
    }
}

void LoadGameTarget::Update()
{
    if (m_loadResult != kResultPending || _globals.m_pG2DTarget->HasPendingTransition())
    {
        return;
    }

    switch (m_state)
    {
        case STATE_INITIALIZING:
            m_state = STATE_CHECKING;
            SpawnCheckingDialog(false);
            break;
        case STATE_RETURNFAILED:
            m_loadResult = kResultFailed;
            return;
        case STATE_MEMCARDREMOVED:
            m_state = STATE_RETURNNOCARD;
            SpawnMemCardRemovedDialog();
            break;
        case STATE_CHECKING_TIMED:
            if (m_delayTimer > 0.0f)
            {
                m_delayTimer -= _dt;
                if (m_delayTimer < 0.0f)
                {
                    m_state = STATE_CHECKCARD;
                    m_bSelectionMade = true;
                }
            }
            return;
    }

    if (m_state != STATE_CHECKING && m_state != STATE_DELETE_FILE && m_state != STATE_LOADING &&
        m_state != STATE_FORMATTING && m_state != STATE_LOADSUCCEEDED && m_state != STATE_RETURNFAILED &&
        m_state != STATE_RETURNNOCARD)
    {
#if defined(EA_PLATFORM_REVOLUTION)
        if (m_curDiskOpenCount != gNumDiskErrors)
        {
            HideDialog();
            m_state = STATE_INITIALIZING;
            m_curDiskOpenCount = gNumDiskErrors;
            return;
        }
#endif

        bool bCardInSlot = false;
        EMC_OpStatus ops = SimsMemCardWrap::IsCardInSlot(m_port.device, bCardInSlot);
        if (!bCardInSlot)
        {
            if (bCheckingBothSlots)
            {
                m_port.device = m_port.device == DEVICE_MEMCARD1 ? DEVICE_MEMCARD2 : DEVICE_MEMCARD1;
                m_M2MparentTarget->SetDevice(m_port.device);
                bCheckingBothSlots = false;
                bOnOtherSlot = true;
                return;
            }

            if (bOnOtherSlot)
            {
                bOnOtherSlot = false;
                HideDialog();
                m_loadResult = kResultCardOnOtherSlot;
                return;
            }

            HideDialog();
            m_bSelectionMade = false;
            m_state = STATE_MEMCARDREMOVED;
            return;
        }

        bCheckingBothSlots = false;
        bOnOtherSlot = false;
    }

    if (!m_bSelectionMade)
    {
        return;
    }

    m_bSelectionMade = false;
    switch (m_state)
    {
        case STATE_CHECKCARD:
            if (PerformMemoryCardChecks())
            {
                if (m_bLoadConfirmed)
                {
                    m_state = STATE_STARTLOAD;
                }
                else
                {
                    m_state = STATE_LOADCONFIRM;
                }
                m_bSelectionMade = true;
            }
            break;

        case STATE_DELETE_FILE:
            SimsMemCardWrap::DeleteFile(m_port);
            m_state = STATE_CHECKCARD;
            m_bSelectionMade = true;
            break;
        case STATE_LOADCONFIRM:
            SpawnLoadConfirmDialog();
            break;
        case STATE_STARTLOAD:
            m_loadGamePass = kLoadGamePassStart;
            m_state = STATE_LOADING;
            SpawnLoadingDialog();
            break;
        case STATE_LOADING:
            BackgroundPerformLoad();
            break;
        case STATE_LOADSUCCEEDED:
            SpawnLoadSucceededDialog();
            break;
        case STATE_LOADFAILED:
            SpawnLoadFailedDialog();
            break;
        case STATE_CARDCORRUPT:
            m_state = STATE_FORMATDECIDE;
            SpawnFormatDecideDialog();
            break;
        case STATE_FORMATDECIDE:
            m_state = STATE_FORMATCONFIRM;
            SpawnFormatConfirmDialog();
            break;
        case STATE_FORMATCONFIRM:
            m_state = STATE_FORMATTING;
            SpawnFormattingDialog();
            break;
        case STATE_FORMATCANCEL:
            SpawnFormatCancelDialog();
            break;

        case STATE_FORMATTING:
        {
            EMC_OpStatus ops = SimsMemCardWrap::FormatCard(m_port.device);
            HideDialog();
            _pEngine->SetResetAllowed(true);

            if (ops == EMC_SUCCESS)
            {
                bool bIsFormatted;
                if (SimsMemCardWrap::IsCardFormatted(m_port.device, bIsFormatted) == EMC_NOCARD)
                {
                    HideDialog();
                    m_state = STATE_MEMCARDREMOVED;
                }
                else if (bIsFormatted)
                {
                    m_state = STATE_FORMATSUCCESS;
                    m_bSelectionMade = true;
                }
                else
                {
                    m_state = STATE_FORMATFAIL;
                    m_bSelectionMade = true;
                }
            }
            else if (ops == EMC_NOCARD)
            {
                HideDialog();
                m_state = STATE_MEMCARDREMOVED;
            }
            else
            {
                m_state = STATE_FORMATFAIL;
                m_bSelectionMade = true;
            }
            break;
        }

        case STATE_FORMATFAIL:
            SpawnFormatFailDialog();
            break;
        case STATE_FORMATSUCCESS:
            SpawnFormatSuccessDialog();
            break;
    }
}

int LoadGameTarget::GetResult() { return m_loadResult; }

bool LoadGameTarget::PerformMemoryCardChecks()
{
    bool bWrongDevice = false;
    EMC_OpStatus ops = SimsMemCardWrap::IsWrongDevice(m_port.device, bWrongDevice);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }
    if (bWrongDevice)
    {
        m_state = STATE_WRONGDEVICE;
        SpawnWrongDeviceDialog();
        return false;
    }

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
        m_state = STATE_CARDDAMAGED;
        SpawnCardDamagedDialog();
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
    if (bCardCorrupt)
    {
        m_state = STATE_CARDCORRUPT;
        SpawnCardCorruptDialog();
        return false;
    }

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
        m_state = STATE_CARDCORRUPT;
        SpawnCardCorruptDialog();
        return false;
    }
    if (!bCardFormatted)
    {
        if (m_loadGameFlags & kLoadFlagOfferRetry)
        {
            m_state = STATE_NOSAVE;
            SpawnNoSaveDialog();
        }
        else
        {
            HideDialog();
            m_loadResult = kResultLoadSkipped;
        }
        return false;
    }

    bool bHasSave = false;
    ops = SimsMemCardWrap::HasSavedGame(m_port, bHasSave);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }
    if (!bHasSave)
    {
        if (m_loadGameFlags & kLoadFlagOfferRetry)
        {
            m_state = STATE_NOSAVE;
            SpawnNoSaveDialog();
        }
        else
        {
            HideDialog();
            m_loadResult = kResultLoadSkipped;
        }
        return false;
    }

    bool bInvalidGame = true;
    ops = SimsMemCardWrap::HasInvalidGame(m_port, bInvalidGame);
    if (ops == EMC_NOCARD)
    {
        HideDialog();
        m_state = STATE_MEMCARDREMOVED;
        return false;
    }
    if (bInvalidGame)
    {
        m_state = STATE_INVALIDSAVE;
        SpawnWrongSaveDialog();
        return false;
    }

    return true;
}

bool LoadGameTarget::PerformLoad()
{
    NghResFile* pFile = NULL;
    m_bPerformLoad = true;
    NghResFile resFile;
    NghResFile::ResetChecksums();

    EMC_OpStatus ops = SimsMemCardWrap::LoadGame(m_port);
    if (ops != EMC_SUCCESS)
    {
        GetNghResFile()->FlushAllData();
    }
    else
    {
        _gd.LoadSavedNeighborhood();
        pFile = GetNghResFile();
    }

    if (ops != EMC_SUCCESS)
    {
        m_bPerformLoad = false;
    }
    else if ((m_loadGameFlags & kLoadFlagLoadCacheIfMissing) && !pFile)
    {
        resFile.SetStoreChecksum(false);
        ops = resFile.GetMemoryCardCache()->LoadCacheFromMemoryCard(m_port, &resFile);
        if (ops != EMC_SUCCESS)
        {
            m_bPerformLoad = false;
        }
        else
        {
            OptionsRecon tempOptions;
            ops = tempOptions.ReadIn(m_port);
            if (ops != EMC_SUCCESS)
            {
                m_bPerformLoad = false;
            }
            else
            {
                ops = resFile.LoadFromMemoryCardCache();
                if (ops != EMC_SUCCESS)
                {
                    m_bPerformLoad = false;
                }
            }
        }
    }

    return m_bPerformLoad;
}

void LoadGameTarget::SpawnCheckingDialog(bool amDeleting)
{
    m_M2MparentTarget->HideWidget();
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            if (amDeleting)
            {
                body = _globals.GetMemCardString("ngc_info_deletingdata_body");
            }
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_info_checkingdata_body");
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

void LoadGameTarget::SpawnWrongDeviceDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
    }

    if (m_loadGameFlags & kLoadFlagOfferRetry)
    {
        selection0 = _globals.GetMemCardString("retry");
        selection1 = _globals.GetMemCardString("cancel");
        selection2 = (const unsigned short*)L"";
        number_of_selections = 2;
    }
    else
    {
        selection0 = _globals.GetMemCardString("retry");
        selection1 = _globals.GetMemCardString("ngc_continue");
        selection2 = _globals.GetMemCardString("cancel");
        number_of_selections = 3;
    }

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnCardDamagedDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_ok_damaged_body");
            break;
    }

    if (m_loadGameFlags & kLoadFlagOfferRetry)
    {
        selection0 = _globals.GetMemCardString("retry");
        selection1 = _globals.GetMemCardString("cancel");
        selection2 = (const unsigned short*)L"";
        number_of_selections = 2;
    }
    else
    {
        selection0 = _globals.GetMemCardString("retry");
        selection1 = _globals.GetMemCardString("ngc_continue");
        selection2 = _globals.GetMemCardString("cancel");
        number_of_selections = 3;
    }

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnCardCorruptDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_ok_corrupt_body");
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
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnWrongSaveDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_ok_wrongsavedgame_body");
            break;
    }

    if (m_loadGameFlags & kLoadFlagOfferRetry)
    {
        selection0 = _globals.GetMemCardString("ngc_deletefile");
        selection1 = _globals.GetMemCardString("cancel");
        number_of_selections = 2;
    }
    else
    {
        selection0 = _globals.GetMemCardString("ngc_continue");
        selection1 = _globals.GetMemCardString("ngc_deletefile");
        number_of_selections = 2;
    }

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnNoSaveDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_ok_nosavedgame_body");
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
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnLoadConfirmDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_yesno_loadgame_confirm_memcard_body");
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
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnLoadingDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_info_loadingdata_body");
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

void LoadGameTarget::SpawnLoadSucceededDialog()
{
    HideDialog();
    body = _globals.GetMemCardString("ngc_ok_loadsuccess_body");
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    number_of_selections = 1;
    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnLoadFailedDialog()
{
    HideDialog();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
        case DEVICE_HDD:
            body = _globals.GetMemCardString("ngc_ok_loadfailed_body");
            break;
    }

    if (m_loadGameFlags & kLoadFlagOfferRetry)
    {
        selection0 = _globals.GetMemCardString("ngc_deletefile");
        selection1 = _globals.GetMemCardString("cancel");
        number_of_selections = 2;
    }
    else
    {
        selection0 = _globals.GetMemCardString("ngc_continue");
        selection1 = _globals.GetMemCardString("ngc_deletefile");
        number_of_selections = 2;
    }

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnMemCardRemovedDialog()
{
    m_M2MparentTarget->HideWidget();
    switch (GetDevice())
    {
        case DEVICE_MEMCARD1:
        case DEVICE_MEMCARD2:
            body = _globals.GetMemCardString(NULL);
            break;
    }

    selection0 = _globals.GetMemCardString("retry");
    selection1 = _globals.GetMemCardString("cancel");
    selection2 = (const unsigned short*)L"";
    number_of_selections = 2;
    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;

    SpawnDialog();
#if defined(EA_PLATFORM_REVOLUTION)
    TRCStateMachine::Monitor(true, 0);
    _wiiHomeButton.Enable();
#endif
}

void LoadGameTarget::SpawnFormatDecideDialog()
{
    body = _globals.GetMemCardString(NULL);
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection1;
    continueType = 0;
    SpawnDialog();
}

void LoadGameTarget::SpawnFormatConfirmDialog()
{
    body = _globals.GetMemCardString(NULL);
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection1;
    continueType = 0;
    SpawnDialog();
}

void LoadGameTarget::SpawnFormattingDialog()
{
    body = _globals.GetMemCardString(NULL);
    selection0 = (const unsigned short*)L"";
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 0;
    number_of_selections = 0;
    preselected = kSelection0;
    continueType = 1;
    _pEngine->SetResetAllowed(false);
    SpawnDialog();
}

void LoadGameTarget::SpawnFormatCancelDialog()
{
    body = _globals.GetMemCardString(NULL);
    selection0 = _globals.GetMemCardString("yes");
    selection1 = _globals.GetMemCardString("no");
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 2;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void LoadGameTarget::SpawnFormatFailDialog()
{
    body = _globals.GetMemCardString(NULL);
    if (m_loadGameFlags & kLoadFlagOfferRetry)
    {
        selection0 = _globals.GetMemCardString("retry");
        selection1 = _globals.GetMemCardString("cancel");
        selection2 = (const unsigned short*)L"";
        number_of_selections = 2;
    }
    else
    {
        selection0 = _globals.GetMemCardString("retry");
        selection1 = _globals.GetMemCardString("ngc_continue");
        selection2 = _globals.GetMemCardString("cancel");
        number_of_selections = 3;
    }

    backoutEnabled = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void LoadGameTarget::SpawnFormatSuccessDialog()
{
    body = _globals.GetMemCardString(NULL);
    selection0 = _globals.GetMemCardString("ok");
    selection1 = (const unsigned short*)L"";
    selection2 = (const unsigned short*)L"";
    backoutEnabled = 1;
    number_of_selections = 1;
    preselected = kSelection0;
    continueType = 0;
    SpawnDialog();
}

void LoadGameTarget::BackgroundPerformLoad()
{
    switch (m_loadGamePass)
    {
        case kLoadGamePassStart:
            if (BGCall_IsComplete())
            {
                _pResLoader->EnableReloads(false);
                EController* pCtrl = _gpAptViewer->GetPlayersController();
                m_filterId =
                    pCtrl->AddFilter(E_BTN_ALL_MASK, "BackGroundLoadGrabControl", EController::kDefaultFilterPriority);
                g_backgroundLoadInProgress = true;
                BGCall_PerformLoad();
                m_loadGamePass++;
            }
            m_bSelectionMade = true;
            break;

        case kLoadGamePassWait:
            if (BGCall_IsComplete())
            {
                g_backgroundLoadInProgress = false;
                EController* pCtrl = _gpAptViewer->GetPlayersController();
                pCtrl->RemoveFilter(m_filterId);
                m_loadGamePass++;
            }
            m_bSelectionMade = true;
            break;

        case kLoadGamePassFinish:
            if (m_bPerformLoad)
            {
                HideDialog();
                m_loadResult = kResultSucceeded;
            }
            else
            {
                HideDialog();
                m_state = STATE_LOADFAILED;
                m_bSelectionMade = true;
            }
            m_loadGamePass = kLoadGamePassStart;
            break;
    }
}

void LoadGameTarget::BGCall_PerformLoad()
{
    _bg.Start();
    _pBackground->ExecuteArgRoutine(BGExec_PerformLoad, this);
}

void LoadGameTarget::BGExec_PerformLoad(void* p)
{
    if (p)
        ((LoadGameTarget*)p)->PerformLoad();
    _bg.End();
}
