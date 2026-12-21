#include "target/game/ui/targets/g2dtarget.h"
#include "target/game/interactor/interactor.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/aptstring.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/interactor/interactormanager.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "common/base/core/wcharutil.h"
#include "common/base/core/e_vec4.h"
#include "common/engine/core/e_engine.h"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "common/engine/resource/e_rshader.h"
#include "common/base/stdio/ea_printf.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/core/e_debug.h"

static const char* const G2D_loaded = "G2D_loaded";
char* G2D_buttonN_Table[sReflowMemory::kNumButtons] = { "G2D_button0", "G2D_button1", "G2D_button2" };
unsigned int g_g2dDialogTimeout = 60000;
bool G2DTarget::m_bInitComplete;
const float G2DTarget::G2D_DIALOG_TIMEOUT_AUTOTEST = 0.5f;

G2DTarget::G2DTarget()
    : m_G2DLoaded(false)
    , m_G2DFlashLoaded(false)
    , m_tweenActive(false)
    , m_drawnCount(0)
    , m_bDrawnCountReached(false)
    , m_selection(0)
    , m_pPictureShader(NULL)
    , m_pIconShader(NULL)
    , m_pBackgroundShader(NULL)
    , m_pictureHeight(0)
    , m_pictureWidth(0)
    , m_savePlayerNumber(-1)
    , m_dialogState(eG2DState_None)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
    , m_OptionsPosition_TopX(0)
    , m_OptionsPosition_TopY(0)
    , m_OptionsPosition_BottomX(0)
    , m_OptionsPosition_BottomY(0)
{
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &G2DTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &G2DTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &G2DTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &G2DTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "G2DTarget";
    UIObjectBaseInit();
    InstallGetVariableCommand("G2D_exists");
    InstallGetVariableCommand("G2D_swf_boxWidth");
    InstallGetVariableCommand("G2D_swf_Type");
    InstallGetVariableCommand("G2D_swf_boxHeight1");
    InstallGetVariableCommand("G2D_swf_boxHeight2");
    InstallGetVariableCommand("G2D_swf_boxHeight3");
    InstallSetVariableCommand("G2D_ready");
    InstallSetVariableCommand("G2D_show_callback");
    InstallSetVariableCommand("G2D_hide_callback");
    InstallSetVariableCommand("G2D_DPAD_UP");
    InstallSetVariableCommand("G2D_DPAD_DOWN");
    InstallSetVariableCommand("G2D_X_BUTTON");
    InstallSetVariableCommand("G2D_SELECT_BUTTON");
    InstallSetVariableCommand("G2D_CANCEL_BUTTON");
    InstallSetVariableCommand(G2D_loaded);
    InstallGetLocalizableCommand("G2D_title_text");
    InstallGetLocalizableCommand("G2D_body_text");
    InstallGetLocalizableCommand("G2D_body2_text");
    InstallGetLocalizableCommand("G2D_sel0");
    InstallGetLocalizableCommand("G2D_sel1");
    InstallGetLocalizableCommand("G2D_sel2");
    Install2DObject("G2D_icon", kShader_empty, 0);
    Install2DObject("G2D_icon_background", kShader_empty, 0);
    m_mode = 0;
    m_continueType = 0;
    m_numberOfSelections = 1;
    m_smallDialogBox = false;
    m_timeoutEnabled = true;
    m_backoutEnabled = true;
    m_closeCallbackEnabled = false;
    m_timeoutOccured = false;
    m_bUseSelectButton = false;
    m_newDialogData = NULL;
    m_boxHeight = 0;
    m_G2DSpawned = false;
    m_dialogState = eG2DState_None;
    m_body1.assign((const unsigned short*)L"Default Text");
    m_body2.assign((const unsigned short*)L"");
    m_title = m_body1;
    m_selection0 = m_body1;
    m_selection1 = m_body1;
    m_selection2 = m_body1;
    m_filterId = -1;
    m_nDialogTimer = 0.0f;
    m_bInitComplete = true;
}

G2DTarget::~G2DTarget()
{
    m_bInitComplete = false;
    if (m_G2DLoaded)
    {
        PopAptButtonFilters();
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_G2D);
        _gd.m_SimSwitcherLockout = false;
    }
    UIObjectBaseClean();
}

char* G2DTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x80);
    retStr[0] = 0;
    if (strcmp("G2D_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
        m_G2DLoaded = true;
    }
    else if (varcmp("G2D_swf_Type", szVar))
    {
        Sprintf(retStr, "%d", 2);
    }
    else if (varcmp("G2D_swf_boxWidth", szVar))
    {
        Sprintf(retStr, "%d", 360);
    }
    else if (varcmp("G2D_swf_boxHeight1", szVar))
    {
        Sprintf(retStr, "%d", m_boxHeight + 40);
    }
    else if (varcmp("G2D_swf_boxHeight2", szVar))
    {
        Sprintf(retStr, "%d", (int)m_vTitleBox.y);
    }
    else if (varcmp("G2D_swf_boxHeight3", szVar))
    {
        Sprintf(retStr, "%d", m_bodyHeight);
    }
    else
    {
        G2DDummyPrintf("G2DTarget::GetVariable - {%s} not found\n", szVar);
    }
    strlen(retStr);
    return retStr;
}

void G2DDummyPrintf(const char*, ...) {}

unsigned short* G2DTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (strncmp("G2D_sel", szVar, 7) == 0)
    {
        int num = AtoI(szVar + 7);
        if (num < 0 || num >= sReflowMemory::kNumButtons)
        {
            G2DDummyPrintf("G2DTarget::GetVariable - BAD Selection number {%s}\n", szVar);
        }
        switch (num)
        {
            case 0:
            default:
                ewcscpy(wideStr, m_selection0.c_str());
                break;
            case 1:
                ewcscpy(wideStr, m_selection1.c_str());
                break;
            case 2:
                ewcscpy(wideStr, m_selection2.c_str());
                break;
        }
    }
    else if (strcmp("G2D_body_text", szVar) == 0)
    {
        ewcscpy(wideStr, m_body1.c_str());
    }
    else if (strcmp("G2D_body2_text", szVar) == 0)
    {
        ewcscpy(wideStr, m_body2.c_str());
    }
    else if (strcmp("G2D_title_text", szVar) == 0)
    {
        ewcscpy(wideStr, m_title.c_str());
    }
    else
    {
        G2DDummyPrintf("G2DTarget::GetLocalizable - {%s} not found\n", szVar);
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void G2DTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp("G2D_X_BUTTON", szCommand) == 0)
    {
        if (CheckPlayerInput(szParams))
        {
            if (m_selection < m_numberOfSelections)
            {
                if (m_dialogState == eG2DState_Visible)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_accept);
                    HideDialogRunCallbacks();
                }
            }
        }
    }
    else if (strcmp("G2D_SELECT_BUTTON", szCommand) == 0)
    {
        if (CheckPlayerInput(szParams))
        {
            if (m_selection < m_numberOfSelections)
            {
                if (m_dialogState == eG2DState_Visible && m_bUseSelectButton)
                {
                    UIAUDIO::Instance()->PlaySound(kSample_ui_accept);
                    HideDialogRunCallbacks();
                }
            }
        }
    }
    else if (strcmp("G2D_CANCEL_BUTTON", szCommand) == 0)
    {
        if (CheckPlayerInput(szParams))
        {
            if (m_dialogState == eG2DState_Visible && m_backoutEnabled)
            {
                m_selection = UIDialog::kSelection3;
                UIAUDIO::Instance()->PlaySound(kSample_ui_cancel);
                HideDialogRunCallbacks();
            }
        }
    }
    else if (strcmp("G2D_DPAD_UP", szCommand) == 0)
    {
        if (CheckPlayerInput(szParams))
        {
            if (m_dialogState == eG2DState_Visible)
            {
                int save = m_selection;
                m_nDialogTimer = m_originalTimerValue;
                m_selection = save - 1;
                if (m_selection == -1)
                {
                    m_selection = m_numberOfSelections - 1;
                }
                else
                {
                    m_selection = m_selection % m_numberOfSelections;
                }
                if (save != m_selection)
                {
                    ReflowButtonSelection();
                    UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
                }
            }
        }
    }
    else if (strcmp("G2D_DPAD_DOWN", szCommand) == 0)
    {
        if (CheckPlayerInput(szParams))
        {
            if (m_dialogState == eG2DState_Visible)
            {
                int save = m_selection;
                m_nDialogTimer = m_originalTimerValue;
                m_selection = (save + 1) % m_numberOfSelections;
                if (save != m_selection)
                {
                    ReflowButtonSelection();
                    UIAUDIO::Instance()->PlaySound(kSample_ui_browse);
                }
            }
        }
    }
    else if (strcmp(G2D_loaded, szCommand) == 0)
    {
        m_G2DFlashLoaded = true;
        PushAptButtonFilters();
        SetupWidgets();
        reflow.OpenReflowBlock();
        reflow.Reflow_Id("G2D");
        reflow.Reflow_Visibility(true);
        reflow.Reflow_Alpha(0);
        reflow.SubmitReflowBlock();
        reflow.OpenTweenBlock("G2D", 175, 0, "G2D_show_callback");
        reflow.Tween_Alpha(255);
        reflow.SubmitTweenBlock();
        m_tweenActive = true;
#if defined(EA_PLATFORM_REVOLUTION)
        m_WiiMoteToMenuInteractor.SetBoundingBox_Int(&m_CursorTracker, m_OptionsPosition_TopX, m_OptionsPosition_TopY,
                                                     m_OptionsPosition_BottomX, m_OptionsPosition_BottomY);
#endif
        m_dialogState = eG2DState_ShowTweening;
    }
    else if (!varcmp("G2D_ready", szCommand))
    {
        if (strcmp("G2D_show_callback", szCommand) == 0)
        {
            m_dialogState = eG2DState_Visible;
            m_memoryOfDisableAnalogNavigation = UIDB::UIDBGetInt("DisableAnalogNavigation");
            UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
            if (m_numberOfSelections == 0)
            {
                ExecuteZeroInputCallback();
            }
        }
        else if (strcmp("G2D_hide_callback", szCommand) == 0)
        {
            m_tweenActive = false;
            UnloadUI();
        }
    }
}

void G2DTarget::ReflowButtonSelection()
{
    int sel[sReflowMemory::kNumButtons];
    reflow.OpenReflowBlock();
    for (int i = 0; i < sReflowMemory::kNumButtons; i++)
    {
        sel[i] = (i - m_selection) == 0 ? 1 : 0;
    }
    for (int i = 0; i < sReflowMemory::kNumButtons; i++)
    {
        if (reflowMemory.btnX[i] != sel[i])
        {
            reflowMemory.btnX[i] = sel[i];
            reflow.Reflow_Id(G2D_buttonN_Table[i]);
            reflow.Reflow_Action(sel[i] ? "Select" : "Unselect");
        }
    }
    reflow.SubmitReflowBlock();
}

void G2DTarget::Update()
{
    if (m_G2DFlashLoaded)
    {
        if (m_dialogState == eG2DState_UnloadingUI)
        {
            if (_globals.m_pUIScreenManager->IsUIScreenUnloaded(UIScreenID_G2D))
            {
                UnloadDialog();
                if (m_numberOfSelections > 0)
                {
                    ExecuteSelectionCallback(m_selection);
                    if ((unsigned int)m_savePlayerNumber <= 1)
                    {
                        UIDB::UIDBSetInt("PlayerNumber", m_savePlayerNumber);
                        m_savePlayerNumber = -1;
                    }
                }
                if (m_newDialogData)
                {
                    SpawnDialog(m_newDialogData);
                    UIReflow reflow;
                    reflow.ResetSwfAnimation("G2D_swf", "a0");
                    m_newDialogData = NULL;
                }
                else
                {
                    ExecuteDialogClosedCallback();
                }
            }
        }
        else if (m_dialogState == eG2DState_Removing)
        {
            if (m_numberOfSelections == 0 && m_drawnCount < 45)
            {
                m_drawnCount++;
            }
            else
            {
                m_dialogState = eG2DState_HideTweening;
                m_tweenActive = true;
                reflow.OpenTweenBlock("G2D", 125, 0, "G2D_hide_callback");
                reflow.Tween_Alpha(0);
                reflow.SubmitTweenBlock();
            }
        }
        else if (m_dialogState == eG2DState_Visible)
        {
            if (m_newDialogData && m_newDialogData->body.length() == 0)
            {
                HideDialog();
            }
            else if (m_newDialogData)
            {
                SetupDialogData(m_newDialogData);
                CalculateBackgroundSize();
                SetupWidgets();
                reflow.ResetSwfAnimation("G2D_swf", "a0");
                m_newDialogData = NULL;
            }
            else
            {
                if (!m_bDrawnCountReached)
                {
                    m_drawnCount++;
                    if (m_drawnCount > 45)
                    {
                        m_bDrawnCountReached = true;
                    }
                }
                if (m_numberOfSelections > 0 && (_globals.Cheats.m_debugEnableModalDialogTimeout || m_timeoutEnabled))
                {
                    if (!m_timeoutOccured && m_nDialogTimer > 0.0f)
                    {
                        m_nDialogTimer -= _dt;
                        if (m_nDialogTimer <= 0.0f)
                        {
                            m_selection = UIDialog::kSelection3;
                            m_timeoutOccured = true;
                            HideDialogRunCallbacks();
                            return;
                        }
                    }
                }
#if defined(EA_PLATFORM_REVOLUTION)
                if (_globals.m_pUIScreenManager->ScreenHasFocus(UIScreenID_G2D))
                {
                    EController* pCtrl = _gpAptViewer->GetPlayersController();
                    if (pCtrl)
                    {
                        if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
                        {
                            EVec2 dummy(0.0f);
                            m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
                        }
                        unsigned int selectedItem;
                        if (m_WiiMoteToMenuInteractor.CheckForWiiMoteDpadEmulation(pCtrl, m_numberOfSelections,
                                                                                   &selectedItem, false, true))
                        {
                            m_selection = selectedItem;
                            ReflowButtonSelection();
                        }
                    }
                }
#endif
            }
        }
    }
}

void G2DTarget::HideDialog()
{
    if (m_dialogState != eG2DState_Visible)
    {
        G2DDummyPrintf("G2DTarget::HideDialog - can only hide when dialog is visible");
    }
    else
    {
        if (!m_closeCallbackEnabled)
        {
            m_cbDialogClosed = NULL;
        }
        m_cb = NULL;
        m_cbZeroInputs = NULL;
        m_dialogState = eG2DState_Removing;
    }
}

void G2DTarget::HideDialogCursor(bool hide)
{
    if (hide)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "G2DTarget::HideDialogCursor hide");
    }
    else
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "G2DTarget::HideDialogCursor show");
    }
}

void G2DTarget::HideDialogRunCallbacks()
{
    if (m_dialogState != eG2DState_Visible)
    {
        G2DDummyPrintf("G2DTarget::HideDialogRunCallbacks - can only hide when dialog is not visible");
    }
    else
    {
        m_dialogState = eG2DState_Removing;
    }
}

bool G2DTarget::IsG2DActive() const { return m_G2DLoaded; }

bool G2DTarget::IsG2DSpawned() const { return m_G2DSpawned; }

void G2DTarget::PushAptButtonFilters() { PushAptButtonFiltersForPlayer(); }

void G2DTarget::PushAptButtonFiltersForPlayer() { m_filterId = pushAptButtonFilterALL(m_className); }

void G2DTarget::PopAptButtonFilters()
{
    if (m_filterId != -1 && m_filterId != 0)
    {
        _globals._pAptViewer->PopAptButtonFilter(m_filterId);
    }
    m_filterId = -1;
}

void G2DTarget::SpawnDialog(UIDialog* dialogSetup)
{
    if (dialogSetup == NULL || dialogSetup->body.length() != 0)
    {
        if (m_dialogState != eG2DState_None)
        {
            if (m_body1.compare(dialogSetup->body) != 0 || m_selection0.compare(dialogSetup->selection0) != 0 ||
                m_selection1.compare(dialogSetup->selection1) != 0 ||
                m_selection2.compare(dialogSetup->selection2) != 0 || m_cb != &dialogSetup->m_cbFtor ||
                m_cbZeroInputs != &dialogSetup->m_cbFtorZeroInputs ||
                m_cbDialogClosed != &dialogSetup->m_cbFtorDialogClosed || m_preselected != dialogSetup->preselected ||
                m_numberOfSelections != dialogSetup->number_of_selections)
            {
                m_newDialogData = dialogSetup;
            }
        }
        else
        {
            for (int i = 0; i < sReflowMemory::kNumButtons; i++)
            {
                reflowMemory.btnX[i] = 2;
                reflowMemory.btnText[i] = 2;
                reflowMemory.btnHelp[i] = 2;
            }
            m_newDialogData = NULL;
            m_selection = dialogSetup->preselected;
#if defined(EA_PLATFORM_REVOLUTION)
            m_WiiMoteToMenuInteractor.SetSelectedItem(m_selection);
#endif
            m_cb = NULL;
            m_cbZeroInputs = NULL;
            H2DTarget::IncPause(false);
            InteractorModule::InteractorManager* pIntMgr = InteractorModule::InteractorManager::GetSingleton();
            if (pIntMgr && pIntMgr->IsInitialized())
            {
                InteractorModule::Interactor* pInteractor =
                    pIntMgr->GetPlayerInteractor(0, InteractorModule::INVALID_TYPE);
                if (pInteractor)
                {
                    pInteractor->ResetInputState();
                }
            }
            SetupDialogData(dialogSetup);
            if (_globals.Cheats.m_debugEnableModalDialogTimeout)
            {
                m_originalTimerValue = m_nDialogTimer = G2D_DIALOG_TIMEOUT_AUTOTEST;
            }
            else if (dialogSetup->m_timeoutMS == -1)
            {
                m_originalTimerValue = m_nDialogTimer = g_g2dDialogTimeout / 1000.0f;
            }
            else
            {
                m_originalTimerValue = m_nDialogTimer = dialogSetup->m_timeoutMS / 1000.0f;
            }
            InstallUpdate(UIUpdateTable::eHighPriority);
            SetShaders(dialogSetup);
            CalculateBackgroundSize();
            _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_G2D);
            _gd.m_SimSwitcherLockout = true;
            if (!_globals.Cheats.m_StopReadingDPD)
            {
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "G2DTarget::SpawnDialog");
                CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
            }
            UIAUDIO::Instance()->PlaySound(kSample_ui_warning_dialog);
            m_G2DSpawned = true;
            m_dialogState = eG2DState_ShowTweenStart;
        }
    }
}

void G2DTarget::CalculateBackgroundSize()
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    ewcscpy(wideStr, m_body1.c_str());
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    m_body1.assign(wideStr);
    SimsAptFreeFunc(wideStr);
    EVec2 vTLdummy(0.0f, 0.0f);
    m_vBackdropPos = EVec2(320, 224);
    m_vBody2Box = m_vBody1Box = EVec2(280.0f, 200.0f);
    m_vTitleBox = EVec2(256.0f, 200.0f);
    m_maxOptionWidth = CalculateMaxOptionWidth();
    m_vBody2Pos = m_vBody1Pos = EVec2(m_vBackdropPos.x - m_vBody1Box.x / 2.0f, m_vBackdropPos.y - m_vBody1Box.y / 2.0f);
    m_vIconPos = EVec2(m_vBody1Pos.x - 32.0f, 32.0f + m_vBody1Pos.y);
    m_vPictureSize = EVec2(0.0f, 0.0f);
    float backdropHeight;
    if (m_pPictureShader)
    {
        m_vPictureSize.y = m_pictureHeight;
        m_vPictureSize.x = m_pictureWidth;
        m_vBody1Box.x -= (8.0f + m_pictureWidth);
        EVec2 body1TextSize = GetOptionTextSize(m_body1.c_str(), 12.0f, vTLdummy, m_vBody1Box);
        if (m_vPictureSize.y >= body1TextSize.y)
        {
            backdropHeight = m_vPictureSize.y;
        }
        else
        {
            CalculateBody1AndBody2();
            EVec2 body1TextSize = GetOptionTextSize(m_body1.c_str(), 12.0f, vTLdummy, m_vBody1Box);
            EVec2 body2TextSize = GetOptionTextSize(m_body2.c_str(), 12.0f, vTLdummy, m_vBody2Box);
            m_body1TextHeight = body1TextSize.y + AptParagraph::GetLineGap();
            m_vBody2Pos.y = m_vBody1Pos.y + m_body1TextHeight;
            backdropHeight = m_body1TextHeight + body2TextSize.y;
        }
    }
    else
    {
        EVec2 body1TextSize = GetOptionTextSize(m_body1.c_str(), 12.0f, vTLdummy, m_vBody1Box);
        backdropHeight = body1TextSize.y;
    }
    m_vBody1Box.y = backdropHeight;
    if (m_title.length() != 0)
    {
        EVec2 titleTextSize = GetOptionTextSize(m_title.c_str(), 14.0f, vTLdummy, m_vTitleBox);
        m_vTitleBox.y = (int)(24.0f + titleTextSize.y);
        backdropHeight += (int)(4.0f + m_vTitleBox.y);
        m_vBody1Pos.y += (int)(4.0f + m_vTitleBox.y);
    }
    else
    {
        m_vTitleBox.x = m_vTitleBox.y = 0.0f;
    }
    if (m_numberOfSelections > 0)
    {
        backdropHeight += 22.0f + 30.0f * m_numberOfSelections;
    }
    m_boxHeight = (unsigned int)(24.0f + backdropHeight);
    m_bodyHeight = (int)(24.0f + m_vBody1Box.y);
}

void G2DTarget::CalculateBody1AndBody2()
{
    EVec2 vTLdummy(0.0f, 0.0f);
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    AptParagraph paragraph;
    BString2 body1[2];
    BString2 body2[2];
    int current = 0;
    int previous = 1;
    int lineBoundary = -1;
    int bodyEnd = m_body1.length();
    int body = 0;
    while (body < bodyEnd)
    {
        BString2& b1 = body1[current];
        BString2& b2 = body2[current];
        b1 = body1[previous];
        int wordEnd = body;
        while (wordEnd < bodyEnd && !IsSpaceW(m_body1[wordEnd]))
        {
            wordEnd++;
        }
        int wordLen = wordEnd - body + 1;
        BString2 word(m_body1.c_str() + body, wordLen);
        b1 += word;
        body += wordLen;
        b2 = BString2(m_body1.c_str() + body);
        paragraph.Build(vTLdummy, m_vBody1Box, 12.0f, vColor, AptStringAlignment_Left, b1.c_str());
        if (paragraph.GetParagraphHeight() >= m_vPictureSize.y)
        {
            if (lineBoundary == -1)
            {
                lineBoundary = paragraph.GetLineCount();
            }
            else if (paragraph.GetLineCount() > lineBoundary)
            {
                m_body1 = body1[previous];
                m_body2 = body2[previous];
                return;
            }
        }
        previous = current;
        current = 1 - current;
    }
}

float G2DTarget::CalculateMaxOptionWidth()
{
    float optionWidth = 32.0f;
    EVec2 size(0.0f);
    EVec2 vTLdummy(0.0f, 0.0f);
    EVec2 vBRdummy((float)SCREEN_WIDTH, 488.0f);
    size = GetOptionTextSize(m_selection0.c_str(), 12.0f, vTLdummy, vBRdummy);
    if (size.x > optionWidth)
    {
        optionWidth = size.x;
    }
    size = GetOptionTextSize(m_selection1.c_str(), 12.0f, vTLdummy, vBRdummy);
    if (size.x > optionWidth)
    {
        optionWidth = size.x;
    }
    size = GetOptionTextSize(m_selection2.c_str(), 12.0f, vTLdummy, vBRdummy);
    if (size.x > optionWidth)
    {
        optionWidth = size.x;
    }
    optionWidth += 64.0f;
    if (optionWidth > 320.0f)
    {
        optionWidth = 320.0f;
    }
    return optionWidth;
}

EVec2 G2DTarget::GetOptionTextSize(unsigned short* text, float fontSize, EVec2 vTL, EVec2 vBR)
{
    AptParagraph paragraph;
    EVec4 vColor(1.0f, 1.0f, 1.0f, 1.0f);
    paragraph.Build(vTL, vBR, fontSize, vColor, AptStringAlignment_Left, text);
    EVec2 ret;
    ret.x = paragraph.GetPrintWidth();
    ret.y = paragraph.GetParagraphHeight();
    return ret;
}

void G2DTarget::SetupWidgets()
{
    reflow.OpenReflowBlock();
    reflow.Reflow_Id("G2D_swf_container");
    reflow.Reflow_X(140);
    reflow.Reflow_Y(224 - ((m_boxHeight + 40) >> 1));
    for (int i = 0; i < sReflowMemory::kNumButtons; i++)
    {
        reflow.Reflow_Id(G2D_buttonN_Table[i]);
        if (m_numberOfSelections > i)
        {
            reflow.Reflow_Visibility(true);
        }
        else
        {
            reflow.Reflow_Visibility(false);
        }
    }
    float titleY = 12.0f + (224 - (m_boxHeight >> 1));
    reflow.Reflow_Id("G2D_title");
    reflow.Reflow_X((unsigned int)m_vBody1Pos.x + 32);
    reflow.Reflow_Y((unsigned int)titleY);
    reflow.Reflow_W(m_vTitleBox.x);
    if (m_title.length() != 0)
    {
        m_vBody1Pos.y = 4.0f + (titleY + m_vTitleBox.y);
    }
    else
    {
        m_vBody1Pos.y = titleY;
    }
    reflow.Reflow_Id("G2D_picture");
    reflow.Reflow_X((unsigned int)(m_vBody1Pos.x + m_vPictureSize.x / 2.0));
    reflow.Reflow_Y((unsigned int)(m_vBody1Pos.y + m_vPictureSize.y / 2.0));
    reflow.Reflow_W(m_vPictureSize.x);
    reflow.Reflow_H(m_vPictureSize.y);
    reflow.Reflow_Id("G2D_icon");
    reflow.Reflow_X((unsigned int)(m_vBody1Pos.x - 4.0f));
    reflow.Reflow_Y((unsigned int)(8.0f + titleY));
    reflow.Reflow_Id("G2D_icon_background");
    reflow.Reflow_X((unsigned int)m_vBody1Pos.x);
    reflow.Reflow_Y((unsigned int)(16.0f + titleY));
    if (m_vPictureSize.x > 0.0f)
    {
        m_vBody2Pos.y = m_vBody1Pos.y + m_body1TextHeight;
        reflow.Reflow_Id("G2D_body2");
        reflow.Reflow_X((unsigned int)m_vBody2Pos.x);
        reflow.Reflow_Y((unsigned int)m_vBody2Pos.y);
        reflow.Reflow_W(m_vBody2Box.x);
    }
    reflow.Reflow_Id("G2D_body");
    if (m_vPictureSize.x > 0.0f)
    {
        reflow.Reflow_X((unsigned int)(8.0f + (m_vBody1Pos.x + m_vPictureSize.x)));
    }
    else
    {
        reflow.Reflow_X((unsigned int)m_vBody1Pos.x);
    }
    reflow.Reflow_Y((unsigned int)m_vBody1Pos.y);
    reflow.Reflow_W(m_vBody1Box.x);
    if (m_numberOfSelections > 0)
    {
        float optionsY;
        if (m_vPictureSize.y > m_vBody1Box.y)
        {
            optionsY = 16.0f + (m_vBody1Pos.y + m_vPictureSize.y);
        }
        else
        {
            optionsY = 16.0f + (m_vBody1Pos.y + m_vBody1Box.y);
        }
        reflow.Reflow_Id("G2D_options");
        reflow.Reflow_X((unsigned int)(28.0f + ((m_vBackdropPos.x - 160.0f) - 32.0f)));
        reflow.Reflow_Y((unsigned int)optionsY);
        m_OptionsPosition_TopX = (unsigned int)(28.0f + ((m_vBackdropPos.x - 160.0f) - 32.0f));
        m_OptionsPosition_TopY = (unsigned int)optionsY;
        for (int i = 0; i < sReflowMemory::kNumButtons; i++)
        {
            reflow.Reflow_Id(G2D_buttonN_Table[i]);
            if (m_selection == i && i < m_numberOfSelections)
            {
                reflow.Reflow_Action("Select");
            }
            else
            {
                reflow.Reflow_Action("Unselect");
            }
        }
        for (int i = 0; i < m_numberOfSelections; i++)
        {
            reflow.Reflow_Id(G2D_buttonN_Table[i]);
            reflow.Reflow_W(m_maxOptionWidth);
            reflow.Reflow_X(164 - ((int)m_maxOptionWidth / 2));
        }
        m_OptionsPosition_TopX += 164 - ((int)m_maxOptionWidth / 2);
        m_OptionsPosition_BottomX = m_OptionsPosition_TopX + m_maxOptionWidth;
        m_OptionsPosition_BottomY = (int)((float)m_OptionsPosition_TopY + 30.0f * (float)m_numberOfSelections +
                                          (float)((m_numberOfSelections - 1) * G2D_DIALOG_INTEROPTION_SPACE));
    }
    reflow.SubmitReflowBlock();
    ReflowButtonSelection();
}

void G2DTarget::UnloadDialog()
{
    if (m_dialogState == eG2DState_UnloadingUI)
    {
        m_dialogState = eG2DState_None;
        if (!m_closeCallbackEnabled)
        {
            m_cbDialogClosed = NULL;
        }
        m_G2DSpawned = false;
        m_G2DLoaded = false;
        UIDB::UIDBSetInt("DisableAnalogNavigation", m_memoryOfDisableAnalogNavigation);
        PopAptButtonFilters();
        m_body1.erase();
        m_body2.erase();
        m_title.erase();
        m_selection0.erase();
        m_selection1.erase();
        m_selection2.erase();
        Install2DObject("G2D_icon", kShader_empty, 0);
        Install2DObject("G2D_icon_background", kShader_empty, 0);
        UnInstallUpdate();
        H2DTarget::ReleasePause(false);
    }
}

void G2DTarget::SetShaders(UIDialog* dialogSetup)
{
    if (dialogSetup)
    {
        signed short pictureHeight = dialogSetup->m_iconHeight;
        signed short pictureWidth = dialogSetup->m_iconWidth;
        if (dialogSetup->m_pPictureShader && dialogSetup->m_pPictureShader->GetShader())
        {
            m_pictureHeight = pictureHeight;
            m_pictureWidth = pictureWidth;
            Install2DObject("G2D_picture", dialogSetup->m_pPictureShader, 0);
        }
        else if (dialogSetup->m_pictureShaderId)
        {
            Install2DObject("G2D_picture", dialogSetup->m_pictureShaderId, 0);
        }
        else
        {
            Install2DObject("G2D_picture", kShader_empty, 0);
        }
        if (dialogSetup->m_pIconShader && dialogSetup->m_pIconShader->GetShader())
        {
            Install2DObject("G2D_icon", dialogSetup->m_pIconShader, 0);
        }
        else if (dialogSetup->m_iconShaderId)
        {
            Install2DObject("G2D_icon", dialogSetup->m_iconShaderId, 0);
        }
        else if (m_title.length() != 0)
        {
            Install2DObject("G2D_icon", kShader_icon_info, 0);
        }
        else
        {
            Install2DObject("G2D_icon", kShader_empty, 0);
        }
        if (dialogSetup->m_pIconBackgroundShader && dialogSetup->m_pIconBackgroundShader->GetShader())
        {
            Install2DObject("G2D_icon_background", dialogSetup->m_pIconBackgroundShader, 0);
        }
        else if (dialogSetup->m_iconBackgroundShaderId)
        {
            Install2DObject("G2D_icon_background", dialogSetup->m_iconBackgroundShaderId, 0);
        }
        else
        {
            Install2DObject("G2D_icon_background", kShader_empty, 0);
        }
    }
}

void G2DTarget::ExecuteSelectionCallback(int selection)
{
    CBFunctor1<int>* cb = m_cb;
    if (cb)
    {
        m_cb = NULL;
        (*cb)(selection);
    }
}

void G2DTarget::ExecuteZeroInputCallback()
{
    CBFunctor0* cb = m_cbZeroInputs;
    if (cb)
    {
        m_cbZeroInputs = NULL;
        (*cb)();
    }
}

void G2DTarget::ExecuteDialogClosedCallback()
{
    if (m_cbDialogClosed)
    {
        if (m_closeCallbackEnabled)
        {
            G2DDummyPrintf("G2DTarget::ExecuteDialogClosedCallback - executing callback\n");
            CBFunctor0* save_cb = m_cbDialogClosed;
            m_cbDialogClosed = NULL;
            (*save_cb)();
        }
        else
        {
            G2DDummyPrintf("G2DTarget::ExecuteDialogClosedCallback - ignored, DialogClosedCallback is disabled\n");
            m_cbDialogClosed = NULL;
        }
    }
    else
    {
        G2DDummyPrintf(
            "G2DTarget::ExecuteDialogClosedCallback - ignored, DialogClosedCallback is null (taken/inactive)\n");
    }
}

void G2DTarget::ChangeContinueType(int continueType)
{
    if (continueType < 0 || continueType > 2)
    {
        G2DDummyPrintf("G2DTarget::ChangeContinueType - invalid continue type {%d}\n", continueType);
        return;
    }
    m_continueType = continueType;
    G2DDummyPrintf("G2DTarget::ChangeContinueType - # of inputs {%d}, continueType set to {%d}\n", m_numberOfSelections,
                   m_continueType);
}

void G2DTarget::SetupDialogData(UIDialog* dialogSetup)
{
    m_mode = dialogSetup->positioning;
    if (m_mode < 0 || m_mode >= 4)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - bad mode {%d}\n", m_mode);
    }
    m_numberOfSelections = dialogSetup->number_of_selections;
    if (m_numberOfSelections < 0 || m_numberOfSelections > 3)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - invalid number_of_selections {%d}\n", m_numberOfSelections);
    }
    m_continueType = dialogSetup->continueType;
    if (m_numberOfSelections == 0 && m_continueType != 1)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - No input dialog w/continueType {%d} is INCORRECT\n",
                       m_continueType);
        m_continueType = 1;
    }
    m_preselected = dialogSetup->preselected;
    if (m_numberOfSelections != 0 && m_preselected >= m_numberOfSelections)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - preselected value {%d} out of range for {%d} items\n",
                       m_preselected, m_numberOfSelections);
    }
    if (m_continueType < 0 || m_continueType > 3)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - invalid continue type {%d}\n", m_continueType);
    }
    m_smallDialogBox = dialogSetup->smallDialogFlag != 0;
    m_timeoutEnabled = dialogSetup->timeoutEnabled != 0;
    m_timeoutOccured = false;
    m_backoutEnabled = dialogSetup->backoutEnabled != 0;
    m_closeCallbackEnabled = dialogSetup->closeCallbackEnabled != 0;
    m_bUseSelectButton = dialogSetup->useSelectButton != 0;
    if (dialogSetup->body.length() == 0)
    {
        m_body1 = (const unsigned short*)L"";
        m_body2 = (const unsigned short*)L"";
    }
    else
    {
        m_body1 = dialogSetup->body;
        m_body2 = (const unsigned short*)L"";
    }
    m_title = dialogSetup->title;
    m_selection0 = dialogSetup->selection0;
    if (m_selection0.length() == 0 && m_numberOfSelections > 0)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - selection 0 required, but no text provided\n");
    }
    m_selection1 = dialogSetup->selection1;
    if (m_selection1.length() == 0 && m_numberOfSelections > 1)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - selection 1 required, but no text provided\n");
    }
    m_selection2 = dialogSetup->selection2;
    if (m_selection2.length() == 0 && m_numberOfSelections > 2)
    {
        G2DDummyPrintf("G2DTarget::SetupDialogData - selection 2 required, but no text provided\n");
    }
    m_pPictureShader = dialogSetup->m_pPictureShader;
    m_pictureHeight = 0;
    m_pictureWidth = 0;
    if (m_pPictureShader)
    {
        m_pictureWidth = dialogSetup->m_iconWidth;
        m_pictureHeight = dialogSetup->m_iconHeight;
        Install2DObject("G2D_picture", m_pPictureShader, 0);
    }
    m_pIconShader = dialogSetup->m_pIconShader;
    if (m_pIconShader)
    {
        Install2DObject("G2D_icon", m_pIconShader, 0);
    }
    m_pBackgroundShader = dialogSetup->m_pIconBackgroundShader;
    if (m_pBackgroundShader)
    {
        Install2DObject("G2D_icon_background", m_pBackgroundShader, 0);
    }
    E_ASSERT(dialogSetup->m_cbFtor != 0);
    E_ASSERT(dialogSetup->m_cbFtorZeroInputs != 0);
    E_ASSERT(dialogSetup->m_cbFtorDialogClosed != 0);
    m_cb = &dialogSetup->m_cbFtor;
    m_cbZeroInputs = &dialogSetup->m_cbFtorZeroInputs;
    m_cbDialogClosed = &dialogSetup->m_cbFtorDialogClosed;
}

void G2DTarget::UnloadUI()
{
    if (m_dialogState == eG2DState_HideTweening)
    {
        m_dialogState = eG2DState_UnloadingUI;
        _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_G2D);
        _gd.m_SimSwitcherLockout = false;
        if (!_globals.Cheats.m_StopReadingDPD)
        {
            CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "G2DTarget::UnloadUI");
        }
    }
}

bool G2DTarget::CheckPlayerInput(const char*) const { return m_numberOfSelections != 0; }

bool G2DTarget::ServiceG2DShutdown()
{
    bool rc = false;
    switch (m_dialogState)
    {
        case eG2DState_None:
            rc = false;
            break;
        case eG2DState_Visible:
            HideDialogRunCallbacks();
            rc = true;
            break;
        case eG2DState_ShowTweenStart:
        case eG2DState_ShowTweening:
        case eG2DState_Removing:
        case eG2DState_HideTweening:
        case eG2DState_UnloadingUI:
            rc = true;
            break;
    }
    if (m_newDialogData)
    {
        rc = true;
    }
    return rc;
}

UIDialog::~UIDialog() {}

void UIDialog::SpawnDialog() { _globals.m_pG2DTarget->SpawnDialog(this); }

void UIDialog::HideDialog()
{
    body.erase();
    selection0.erase();
    selection1.erase();
    selection2.erase();
    _globals.m_pG2DTarget->HideDialog();
}

void UIDialog::HideDialogCursor(bool hide) { _globals.m_pG2DTarget->HideDialogCursor(hide); }
