#include "target/game/simulator/utility/bstring2.h"
#include "common/base/core/e_debug.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"

#include "target/game/ui/targets/swstarget.h"
#include "target/game/ui/targets/castarget_tsc6_enums.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/ui/targets/actionmenu.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/core/uiaudio.h"
#include "target/game/aptviewer.h"
#include "common/base/core/wcharutil.h"
#include "target/game/ui/core/uiqd.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/simulator/core/interaction.h"
#include "common/base/core/e_locstring.h"
#include "target/game/interactor/interactorinputmanager_enums.h"
#include "common/engine/core/e_engine.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const char* const SWS_exists = "SWS_exists";
static const char* const SSH_exists = "SSH_exists";
static const char* const SWS_sim_count = "SWS_sim_count";
static const char* const SWS_highlight_start = "SWS_highlight_start";
static const char* const SWS_act_count_0 = "SWS_act_count_0";
static const char* const SWS_act_count_1 = "SWS_act_count_1";
static const char* const SWS_act_count_2 = "SWS_act_count_2";
static const char* const SWS_act_count_3 = "SWS_act_count_3";
static const char* const SWS_act_count_4 = "SWS_act_count_4";
static const char* const SWS_act_count_5 = "SWS_act_count_5";
static const char* const SWS_test_delete = "SWS_test_delete";
static const char* const SWS_highlight = "SWS_highlight";
static const char* const SWS_delete_action = "SWS_delete_action";
static const char* const SWS_show_callback = "SWS_show_callback";
static const char* const SWS_hide_callback = "SWS_hide_callback";
static const char* const SWS_loaded = "SWS_loaded";
static const char* const SWS_Cancel = "SWS_Cancel";
static const char* const SWS_rgKey = "SWS_rgKey";
static const char* const SWS_rgOffSetX = "SWS_rgOffSetX";
static const char* const SWS_rgOffSetY = "SWS_rgOffSetY";
static const char* const SWS_rgSizeX = "SWS_rgSizeX";
static const char* const SWS_rgSizeY = "SWS_rgSizeY";
static const char* const SWS_title = "SWS_title";
static const char* const SWS_action = "SWS_action";
static const char* const SWS_aqn_0 = "SWS_aqn_0";
static const char* const SWS_aqn_1 = "SWS_aqn_1";
static const char* const SWS_aqn_2 = "SWS_aqn_2";
static const char* const SWS_aqn_3 = "SWS_aqn_3";
static const char* const SWS_aqn_4 = "SWS_aqn_4";
static const char* const SWS_aqn_5 = "SWS_aqn_5";
static const char* const SWS_aqn_6 = "SWS_aqn_6";
static const char* const SWS_aqn_7 = "SWS_aqn_7";
static const char* const SWS_dpad_shdr = "SWS_dpad_shdr";
static const char* const SWS_sn = "SWS_sn";
static const char* const SWS_sh = "SWS_sh";
static const char* const SWS_sd = "SWS_sd";
static const char* const SWS_sn00 = "SWS_sn00";
static const char* const SWS_sn01 = "SWS_sn01";
static const char* const SWS_sn02 = "SWS_sn02";
static const char* const SWS_sn03 = "SWS_sn03";
static const char* const SWS_sn04 = "SWS_sn04";
static const char* const SWS_sn05 = "SWS_sn05";
static const char* const SWS_sn06 = "SWS_sn06";
static const char* const SWS_sn07 = "SWS_sn07";
static const char* const SWS_sn08 = "SWS_sn08";
static const char* const SWS_sn10 = "SWS_sn10";
static const char* const SWS_sn11 = "SWS_sn11";
static const char* const SWS_sn12 = "SWS_sn12";
static const char* const SWS_sn13 = "SWS_sn13";
static const char* const SWS_sn14 = "SWS_sn14";
static const char* const SWS_sn15 = "SWS_sn15";
static const char* const SWS_sn16 = "SWS_sn16";
static const char* const SWS_sn17 = "SWS_sn17";
static const char* const SWS_sn18 = "SWS_sn18";
static const char* const SWS_sn20 = "SWS_sn20";
static const char* const SWS_sn21 = "SWS_sn21";
static const char* const SWS_sn22 = "SWS_sn22";
static const char* const SWS_sn23 = "SWS_sn23";
static const char* const SWS_sn24 = "SWS_sn24";
static const char* const SWS_sn25 = "SWS_sn25";
static const char* const SWS_sn26 = "SWS_sn26";
static const char* const SWS_sn27 = "SWS_sn27";
static const char* const SWS_sn28 = "SWS_sn28";
static const char* const SWS_sn30 = "SWS_sn30";
static const char* const SWS_sn31 = "SWS_sn31";
static const char* const SWS_sn32 = "SWS_sn32";
static const char* const SWS_sn33 = "SWS_sn33";
static const char* const SWS_sn34 = "SWS_sn34";
static const char* const SWS_sn35 = "SWS_sn35";
static const char* const SWS_sn36 = "SWS_sn36";
static const char* const SWS_sn37 = "SWS_sn37";
static const char* const SWS_sn38 = "SWS_sn38";
static const char* const SWS_sn40 = "SWS_sn40";
static const char* const SWS_sn41 = "SWS_sn41";
static const char* const SWS_sn42 = "SWS_sn42";
static const char* const SWS_sn43 = "SWS_sn43";
static const char* const SWS_sn44 = "SWS_sn44";
static const char* const SWS_sn45 = "SWS_sn45";
static const char* const SWS_sn46 = "SWS_sn46";
static const char* const SWS_sn47 = "SWS_sn47";
static const char* const SWS_sn48 = "SWS_sn48";
static const char* const SWS_sn50 = "SWS_sn50";
static const char* const SWS_sn51 = "SWS_sn51";
static const char* const SWS_sn52 = "SWS_sn52";
static const char* const SWS_sn53 = "SWS_sn53";
static const char* const SWS_sn54 = "SWS_sn54";
static const char* const SWS_sn55 = "SWS_sn55";
static const char* const SWS_sn56 = "SWS_sn56";
static const char* const SWS_sn57 = "SWS_sn57";
static const char* const SWS_sn58 = "SWS_sn58";
char* SWSTarget::s_SWSShaderNames[kNumColumns][kNumRows] = {
    { (char*)SWS_sn00, (char*)SWS_sn01, (char*)SWS_sn02, (char*)SWS_sn03, (char*)SWS_sn04, (char*)SWS_sn05,
      (char*)SWS_sn06, (char*)SWS_sn07, (char*)SWS_sn08 },
    { (char*)SWS_sn10, (char*)SWS_sn11, (char*)SWS_sn12, (char*)SWS_sn13, (char*)SWS_sn14, (char*)SWS_sn15,
      (char*)SWS_sn16, (char*)SWS_sn17, (char*)SWS_sn18 },
    { (char*)SWS_sn20, (char*)SWS_sn21, (char*)SWS_sn22, (char*)SWS_sn23, (char*)SWS_sn24, (char*)SWS_sn25,
      (char*)SWS_sn26, (char*)SWS_sn27, (char*)SWS_sn28 },
    { (char*)SWS_sn30, (char*)SWS_sn31, (char*)SWS_sn32, (char*)SWS_sn33, (char*)SWS_sn34, (char*)SWS_sn35,
      (char*)SWS_sn36, (char*)SWS_sn37, (char*)SWS_sn38 },
    { (char*)SWS_sn40, (char*)SWS_sn41, (char*)SWS_sn42, (char*)SWS_sn43, (char*)SWS_sn44, (char*)SWS_sn45,
      (char*)SWS_sn46, (char*)SWS_sn47, (char*)SWS_sn48 },
    { (char*)SWS_sn50, (char*)SWS_sn51, (char*)SWS_sn52, (char*)SWS_sn53, (char*)SWS_sn54, (char*)SWS_sn55,
      (char*)SWS_sn56, (char*)SWS_sn57, (char*)SWS_sn58 },
};

SWSTarget::SWSTarget()
    : m_SWSLoaded(false)
    , m_SWSActive(false)
    , m_displayState(false)
    , m_filterId(0)
    , m_cameraPerson(NULL)
    , m_loadUnloadPending(false)
    , m_column(0)
    , m_row(0)
    , m_highlighted_column(0)
    , m_highlighted_row(0)
    , m_displayColumns(0)
    , m_startColumn(0)
    , m_SWSFlashLoaded(false)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(kNumColumns * kNumRows, "swsSel", NULL, NULL)
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_timer = 1.0f;
#if defined(EA_PLATFORM_REVOLUTION)
    m_CursorPoint = EVec2(0.0f);
    m_CursorTracker.SetEdgeFuzziness(8);
#endif

    UI_OBJECT_BASE_INIT(SWSTarget, "SWSTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand(SWS_exists);
    InstallGetVariableCommand(SSH_exists);
    InstallGetVariableCommand(SWS_sim_count);
    InstallGetVariableCommand(SWS_highlight_start);
    InstallGetVariableCommand(SWS_act_count_0);
    InstallGetVariableCommand(SWS_act_count_1);
    InstallGetVariableCommand(SWS_act_count_2);
    InstallGetVariableCommand(SWS_act_count_3);
    InstallGetVariableCommand(SWS_act_count_4);
    InstallGetVariableCommand(SWS_act_count_5);
    InstallGetVariableCommand(SWS_test_delete);

    InstallSetVariableCommand(SWS_highlight);
    InstallSetVariableCommand(SWS_delete_action);
    InstallSetVariableCommand(SWS_show_callback);
    InstallSetVariableCommand(SWS_hide_callback);
    InstallSetVariableCommand(SWS_loaded);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand(SWS_Cancel);
    InstallSetVariableCommand(SWS_rgKey);
    InstallSetVariableCommand(SWS_rgOffSetX);
    InstallSetVariableCommand(SWS_rgOffSetY);
    InstallSetVariableCommand(SWS_rgSizeX);
    InstallSetVariableCommand(SWS_rgSizeY);
#endif

    InstallGetLocalizableCommand(SWS_title);
    InstallGetLocalizableCommand(SWS_action);
    InstallGetLocalizableCommand(SWS_aqn_0);
    InstallGetLocalizableCommand(SWS_aqn_1);
    InstallGetLocalizableCommand(SWS_aqn_2);
    InstallGetLocalizableCommand(SWS_aqn_3);
    InstallGetLocalizableCommand(SWS_aqn_4);
    InstallGetLocalizableCommand(SWS_aqn_5);
    InstallGetLocalizableCommand(SWS_aqn_6);
    InstallGetLocalizableCommand(SWS_aqn_7);

    Install2DObject(SWS_dpad_shdr, kShader_d_pad_callout, 0);
    Install2DObject(SWS_sn, kShader_action_backdrop, 0);
    Install2DObject(SWS_sh, kShader_action_backdrop_highlight, 0);
    Install2DObject(SWS_sd, kShader_action_backdrop_delete, 0);

    InstallAudio("SWS_NAVIGATE", kSample_ui_browse_sim);
    InstallAudio("SWS_DELETE", kSample_ui_back);
    InstallAudio("SWS_NODELETE", kSample_ui_cancel);
    InstallAudio("SWS_SIMSELECTED", kSample_ui_select);
    InstallAudio("SWS_OPEN", kSample_ui_open_sub);
    InstallAudio("SWS_CLOSE", kSample_ui_close_sub);

    for (int c = 0; c < kNumColumns; c++)
    {
        m_displayRows[c] = 0;
        for (int r = 0; r < kNumRows; r++)
        {
            m_array[c][r] = NULL;
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "SWSTarget::SWSTarget");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#endif
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_SimSwitcherCustom);
}

SWSTarget::~SWSTarget()
{
    PopControllerButtonFilter();
    CleanupSimSwitcherAllocations();
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_SimSwitcherCustom);
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "SWSTarget::~SWSTarget");
    }
#endif
    UIObjectBaseClean();
}

void SWSTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(SWS_highlight, szCommand) == 0)
    {
        int lastHighlightedColumn = m_highlighted_column;
#if defined(EA_PLATFORM_REVOLUTION)
        int lastHighlightedRow = m_highlighted_row;
#endif

        char colStr[8];
        char rowStr[8];
        strncpy(colStr, szParams, 1);
        colStr[1] = 0;
        strncpy(rowStr, szParams + 1, 1);
        rowStr[1] = 0;
        m_highlighted_column = AtoI(colStr);
        m_highlighted_row = AtoI(rowStr);

        if (m_highlighted_column > m_displayColumns - 1)
        {
            m_highlighted_column = m_displayColumns - 1;
        }
        if (m_highlighted_row > m_displayRows[m_highlighted_column] - 1)
        {
            m_highlighted_row = m_displayRows[m_highlighted_column] - 1;
        }

        if (lastHighlightedColumn != m_highlighted_column)
        {
            SWSRecord* pRecord = m_array[m_highlighted_column][0];
            if (pRecord && pRecord->pPerson && pRecord->pPerson->IsInWorld() &&
                pRecord->pPerson->IsSelectableByPlayer() && pRecord->pPerson->GetData(cXObject::kObjDataHidden) == 0 &&
                !pRecord->pPerson->IsAtWork())
            {
                m_cameraPerson = pRecord->pPerson;
#if !defined(EA_PLATFORM_REVOLUTION)
                UIAUDIO::Instance()->PlaySound(kSample_ui_select);
#endif
            }
        }

#if defined(EA_PLATFORM_REVOLUTION)
        if (lastHighlightedColumn != m_highlighted_column || lastHighlightedRow != m_highlighted_row)
        {
            UIAUDIO::Instance()->PlaySound(kSample_ui_browse_sim);
        }
#endif
    }
    else if (strcmp(SWS_delete_action, szCommand) == 0)
    {
        if (m_highlighted_row == 0)
        {
#if defined(EA_PLATFORM_REVOLUTION)
            m_displayState = false;
            UIAUDIO::Instance()->PlaySound(kSample_ui_select);
#endif
        }
        else if (m_highlighted_row <= m_displayRows[m_highlighted_column] - 1)
        {
            SWSRecord* pRecord = m_array[m_highlighted_column][m_highlighted_row];
            if (pRecord && !pRecord->deleted && !pRecord->fake)
            {
                cXPerson* pPerson = pRecord->pPerson;
                if (pPerson && !pPerson->IsAtWork())
                {
                    pRecord->pAction = GetInteractionFromID(pRecord->pPerson, pRecord->actionID);
                    if (pRecord->pAction && !pRecord->pAction->GetCancelled())
                    {
                        pPerson->RemoveAction(pRecord->actionID);
                        UIAUDIO::Instance()->PlaySound(kSample_ui_select);
                        pRecord->deleted = true;
                    }
                }
                else if (pPerson)
                {
                    E_ASSERT(pPerson->IsAtWork());
                }
            }
            else if (!pRecord->fake) // POTENTIAL RETAIL BUG: pRecord may be NULL
            {
                return;
            }
        }
    }
    else if (strcmp(SWS_show_callback, szCommand) == 0)
    {
        m_loadUnloadPending = false;
#if defined(EA_PLATFORM_REVOLUTION)
        UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
#endif
    }
    else if (strcmp(SWS_hide_callback, szCommand) == 0)
    {
        m_loadUnloadPending = false;
        CleanupSimSwitcherAllocations();
        H2DTarget::ReleasePause(false);
        m_SWSActive = false;
#if defined(EA_PLATFORM_REVOLUTION)
        UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
#endif
    }
    else if (varcmp(SWS_loaded, szCommand))
    {
        m_SWSFlashLoaded = true;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (varcmp(SWS_Cancel, szCommand))
    {
        m_displayState = false;
    }
    else if (varcmp(SWS_rgKey, szCommand))
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (varcmp(SWS_rgOffSetX, szCommand))
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (varcmp(SWS_rgOffSetY, szCommand))
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
    else if (varcmp(SWS_rgSizeX, szCommand))
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
    }
    else if (varcmp(SWS_rgSizeY, szCommand))
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
    }
#endif
}

char* SWSTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    int column;
    retStr[0] = 0;

    if (strcmp(SWS_sim_count, szVar) == 0)
    {
        Sprintf(retStr, "%d", m_displayColumns);
    }
    else if (strcmp(SWS_highlight_start, szVar) == 0)
    {
        Sprintf(retStr, "%d", m_startColumn);
    }
    else if (strncmp("SWS_act_count_", szVar, 14) == 0)
    {
        column = AtoI(szVar + 14);
        Sprintf(retStr, "%d", m_displayRows[column] - 1);
    }
    else if (strcmp("SWS_test_delete", szVar) == 0)
    {
        strcpy(retStr, "0");
        // POTENTIAL RETAIL BUG: should be &&
        if (m_highlighted_row != 0 || m_highlighted_row < m_displayRows[m_highlighted_column])
        {
            SWSRecord* pRecord = m_array[m_highlighted_column][m_highlighted_row];
            if (pRecord && !pRecord->deleted && !pRecord->fake)
            {
                cXPerson* pPerson = pRecord->pPerson;
                if (pPerson && (!pPerson->IsPet() || _globals.Cheats.m_enablePlayerSelectablePets))
                {
                    pRecord->pAction = GetInteractionFromID(pRecord->pPerson, pRecord->actionID);
                    if (pRecord->pAction && !pRecord->pAction->GetCancelled())
                    {
                        strcpy(retStr, "1");
                    }
                }
            }
        }

#if defined(EA_PLATFORM_REVOLUTION)
        column = m_highlighted_row;
        if (column == 0)
        {
            SWSRecord* pRecord = m_array[m_highlighted_column][column];
            if (pRecord && pRecord->pPerson)
            {
                strcpy(retStr, "1");
            }
        }
#endif
    }
    else if (strcmp(SWS_exists, szVar) == 0 || strcmp(SSH_exists, szVar) == 0)
    {
        m_SWSLoaded = true;
        strcpy(retStr, "loaded");
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

unsigned short* SWSTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    if (strcmp(SWS_title, szVar) == 0)
    {
        SWSRecord* pRecord = m_array[m_highlighted_column][0];
        if (pRecord)
        {
            ewcscpy(wideStr, pRecord->strName.c_str());
        }
    }
    else if (strcmp(SWS_action, szVar) == 0)
    {
        SWSRecord* pRecord = m_array[m_highlighted_column][m_highlighted_row];
        if (pRecord)
        {
            ewcscat(wideStr, pRecord->strName.c_str());
        }
    }
    else if (strncmp("SWS_aqn_", szVar, 8) == 0)
    {
        int r = AtoI(szVar + 8);
        SWSRecord* pRecord = m_array[m_highlighted_column][r + 1];
        if (pRecord)
        {
            ewcscpy(wideStr, pRecord->strName.c_str());
        }
    }

    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    E_ASSERT(ewcslen(wideStr) < kLocalizableStringSize);

    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void SWSTarget::Update()
{
    if ((_globals.m_pauseMenuLockout || _gd.m_SimSwitcherLockout) && m_displayState)
    {
        m_displayState = false;
    }

    if (m_SWSLoaded && m_SWSFlashLoaded)
    {
        if (m_timer > 0.0f)
        {
            m_timer -= _dt;
        }

        if (!m_loadUnloadPending && m_timer <= 0.0f)
        {
            if (m_displayState && !m_SWSActive)
            {
                ObjectModule* pObjMod = GetObjectModule();
                if (pObjMod && pObjMod->IsSelectionSwitchingAllowed() && _globals._pSelectedSim)
                {
                    H2DTarget::IncPause(false);
                    if (_gd.m_pH2DTarget->m_pActionMenu)
                    {
                        _gd.m_pH2DTarget->m_pActionMenu->CloseMenu(false);
                    }

                    CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "SWSTarget::Update - Loading");
                    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_SimSwitcherHide);
                    InitSimSwitcher();

                    _gpAptViewer->NewCallFunction("swsShow", NULL, NULL, 0);
                    m_loadUnloadPending = true;
                    m_SWSActive = true;
                    PushControllerButtonFilter();
                }
            }
            else if (!m_displayState && m_SWSActive)
            {
                _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_SimSwitcherHide);
                _gpAptViewer->NewCallFunction("swsHide", NULL, NULL, 0);
                PopControllerButtonFilter();
                CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "SWSTarget::Update - Unloading");
                m_loadUnloadPending = true;
            }
        }
    }

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && IsSimSwitcherActive() && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

void SWSTarget::ActivateSimSwitcher()
{
    if (_globals.m_pauseMenuLockout)
    {
        return;
    }
#if defined(EA_PLATFORM_REVOLUTION)
    UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
    m_WiiMoteToGridInteractor.SetMaxItems(kNumColumns * kNumRows);
#endif
    m_displayState = true;
}

void SWSTarget::DeactivateSimSwitcher() { m_displayState = false; }

cXPerson* SWSTarget::GetSimSwitcherPlayer()
{
    if (m_SWSActive && m_cameraPerson)
    {
        if (!_globals._pSelectedSim)
        {
            return NULL;
        }

        ObjectModule* pObjMod = GetObjectModule();
        if (!pObjMod || !pObjMod->IsSelectionSwitchingAllowed())
        {
            return NULL;
        }

        cXPerson* pTestPerson = _globals._pSelectedSim;
        bool found = false;
        int failsafe = kMaxSimsPerFamily;
        do
        {
            pTestPerson = _globals.FindNextSelectablePerson(pTestPerson, true);
            if (pTestPerson == m_cameraPerson)
            {
                found = true;
            }
            failsafe--;
        } while (!found && failsafe && pTestPerson != _globals._pSelectedSim);
        if (!found)
        {
            m_cameraPerson = _globals._pSelectedSim;
        }
        return m_cameraPerson;
    }

    return NULL;
}

bool SWSTarget::IsSimSwitcherActive() { return m_SWSActive || m_displayState; }

void SWSTarget::AddAction(const Interaction* pAction,
                          const BString2& strName,
                          unsigned int shaderID,
                          ERShader* pShader,
                          unsigned int)
{
    if (pAction->HasID() && m_column < kNumColumns && m_row < kNumRows && m_array[m_column][m_row] == NULL)
    {
        SWSRecord* pRecord = new SWSRecord(m_currentPerson, pAction, strName, shaderID, pShader, false);
        m_array[m_column][m_row] = pRecord;
        pRecord->shaderName = s_SWSShaderNames[m_column][m_row];

        if (pRecord->pShader)
        {
            Install2DObject(pRecord->shaderName, pRecord->pShader, 0);
        }
        else if (pRecord->shaderID)
        {
            Install2DObject(pRecord->shaderName, pRecord->shaderID, 0);
        }
        else
        {
            Install2DObject(pRecord->shaderName, kShader_empty, 0);
        }

        m_row++;
    }
}

void SWSTarget::AddFakeAction(const BString2& strName, unsigned int shaderID, ERShader* pShader)
{
    if (m_column < kNumColumns && m_row < kNumRows && m_array[m_column][m_row] == NULL)
    {
        SWSRecord* pRecord = new SWSRecord(m_currentPerson, NULL, strName, shaderID, pShader, true);
        m_array[m_column][m_row] = pRecord;
        pRecord->shaderName = s_SWSShaderNames[m_column][m_row];

        if (pRecord->pShader)
        {
            Install2DObject(pRecord->shaderName, pRecord->pShader, 0);
        }
        else if (pRecord->shaderID)
        {
            Install2DObject(pRecord->shaderName, pRecord->shaderID, 0);
        }
        else
        {
            Install2DObject(pRecord->shaderName, kShader_empty, 0);
        }

        m_row++;
    }
}

SWSTarget::SWSRecord::SWSRecord(cXPerson* in_pPerson,
                                const Interaction* in_pAction,
                                const BString2& in_strName,
                                unsigned int in_shaderID,
                                ERShader* in_pShader,
                                bool in_fake)
{
    fake = in_fake;
    pPerson = in_pPerson;
    pAction = in_pAction;
    if (in_pAction && !fake)
    {
        actionID = in_pAction->GetID();
    }
    else
    {
        actionID = 0;
    }

    strName = in_strName;
    shaderID = in_shaderID;
    pShader = in_pShader;
    deleted = false;
    if (pShader)
    {
        pShader->AddRef();
    }
}

SWSTarget::SWSRecord::~SWSRecord()
{
    if (!pShader)
        return;

    pShader->DelRef();
    pShader = NULL;
}

void SWSTarget::InitSimSwitcher()
{
    cXPerson* pSelectedPerson = NULL;
    cXPerson* pTestPerson = NULL;
    cXPerson* pFirstPerson = NULL;

    for (int c = 0; c < kNumColumns; c++)
    {
        m_displayRows[c] = 0;
        for (int r = 0; r < kNumRows; r++)
        {
            m_array[c][r] = NULL;
        }
    }

    pSelectedPerson = _globals._pSelectedSim;
    m_cameraPerson = pSelectedPerson;
    Family* family = GetNeighborhood()->GetFamily(_gd.GetSelectedFamily());
    const FamilyMember* member = family->GetIndexedMember(0);
    int guid = member->GetGUID();
    Neighbor* firstNeighbor = GetNeighborhood()->FindNeighborByGUID(guid);

    pTestPerson = pSelectedPerson;
    bool found = false;
    int failcount = kMaxSimsPerFamily;

    do
    {
        if (pTestPerson->GetNeighbor() == firstNeighbor)
        {
            found = true;
        }
        else
        {
            pTestPerson = _globals.FindNextSelectablePerson(pTestPerson, true);
        }
        failcount--;
    } while (!found && pTestPerson && pTestPerson != pSelectedPerson && failcount);

    pFirstPerson = pSelectedPerson;
    if (found)
    {
        pFirstPerson = pTestPerson;
    }

    m_currentPerson = pFirstPerson;
    family = pFirstPerson->GetNeighbor()->GetFamily();
    m_column = 0;

    for (int i = 0; i < family->CountMembers(); i++)
    {
        member = family->GetIndexedMember(i);
        guid = member->GetGUID();
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByGUID(guid);
        m_currentPerson = NULL;
        if (pNeighbor)
        {
            m_currentPerson = pNeighbor->GetPerson();
        }

        BString2 simsName;
        ERShader* pShader = NULL;
        const Interaction* pAction = NULL;
        m_row = 0;
        if (pNeighbor)
        {
            pNeighbor->GetSelector()->GetThumbnail(&pShader);
            if (pShader)
            {
                Install2DObject(s_SWSShaderNames[m_column][m_row], pShader, 0);
            }
            else
            {
                Install2DObject(s_SWSShaderNames[m_column][m_row], kShader_empty, 0);
            }

            BString2 firstName(pNeighbor->GetSelector()->GetUserName());
            BString2 lastName(pNeighbor->GetSelector()->GetUserLastName());
            simsName.assign(firstName);
            simsName.append((const unsigned short*)L" ");
            simsName.append(lastName);
        }
        else
        {
            Install2DObject(s_SWSShaderNames[m_column][0], kShader_empty, 0);
        }

        SWSRecord* pRec = new SWSRecord(m_currentPerson, pAction, simsName, 0, pShader, false);
        SAFE_DEL_REF(pShader);
        m_array[m_column][m_row] = pRec;
        m_row++;

        if (m_currentPerson)
        {
            m_currentPerson->SendActionQueueToSimSwitcher();
        }

        if (m_row < kNumRows)
        {
            if (pNeighbor && pNeighbor->IsGhost())
            {
                m_fakeNameArray[m_column] = _globals.GetNewUIString("death_daisy", NULL);
                AddFakeAction(m_fakeNameArray[m_column], kShader_tombstone_action_queue, NULL);
            }
            else if (pNeighbor && pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataJobID) != kJobNone)
            {
                if (pNeighbor->GetPerson() && pNeighbor->GetPerson()->IsAtWork())
                {
                    short jobID = pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataJobID);
                    switch (jobID)
                    {
                        case kJobCollector:
                        default:
                            if (pNeighbor->GetPerson()->IsMale())
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_collector_m");
                            }
                            else
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_collector_f");
                            }
                            AddFakeAction(m_fakeNameArray[m_column], kShader_cat_job_collecting, NULL);
                            break;

                        case kJobCook:
                            if (pNeighbor->GetPerson()->IsMale())
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_cook_m");
                            }
                            else
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_cook_f");
                            }
                            AddFakeAction(m_fakeNameArray[m_column], kShader_cat_job_cooking, NULL);
                            break;

                        case kJobFisherman:
                            if (pNeighbor->GetPerson()->IsMale())
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_fisherman_m");
                            }
                            else
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_fisherman_f");
                            }
                            AddFakeAction(m_fakeNameArray[m_column], kShader_cat_job_fishing, NULL);
                            break;

                        case kJobGatherer:
                            if (pNeighbor->GetPerson()->IsMale())
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_gatherer_m");
                            }
                            else
                            {
                                m_fakeNameArray[m_column] = _globals.GetPDAString("job_gatherer_f");
                            }
                            AddFakeAction(m_fakeNameArray[m_column], kShader_cat_job_gathering, NULL);
                            break;
                    }
                }
            }
            else if (m_currentPerson && m_currentPerson->GetMotive(kMotiveEnergy) <= -99.0f)
            {
                m_fakeNameArray[m_column] = _globals.GetNewUIString("off_lot", NULL);
                AddFakeAction(m_fakeNameArray[m_column], kShader_wf_pet_sleep, NULL);
            }
            else if (!m_currentPerson || !m_currentPerson->IsSelectableByPlayer() || !m_currentPerson->IsInWorld())
            {
                m_fakeNameArray[m_column] = _globals.GetNewUIString("off_lot", NULL);
                AddFakeAction(m_fakeNameArray[m_column], kShader_shoes_bean_leaf_wrap, NULL);
            }
        }

        m_displayRows[m_column] = m_row;
        m_column++;
    }

    m_displayColumns = m_column;
    m_startColumn = 0;
    found = false;
    do
    {
        if (pSelectedPerson == m_array[m_startColumn][0]->pPerson)
        {
            found = true;
        }
        else
        {
            m_startColumn++;
        }
    } while (!found && m_startColumn < kNumColumns && m_startColumn < m_displayColumns && m_array[m_startColumn] &&
             m_array[m_startColumn][0] && m_array[m_startColumn][0]->pPerson);
}

void SWSTarget::CleanupSimSwitcherAllocations()
{
    for (int r = 0; r < kNumColumns; r++)
    {
        for (int c = 0; c < kNumRows; c++)
        {
            if (m_array[r][c])
            {
                SAFE_DELETE(m_array[r][c]);
            }
        }
    }
}

void SWSTarget::PushControllerButtonFilter()
{
    if (m_filterId == 0)
    {
        m_filterId = _globals._pAptViewer->PushAptButtonFilter(m_className);
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_NAVIGATE_UP);
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_NAVIGATE_DOWN);
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_NAVIGATE_LEFT);
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_NAVIGATE_RIGHT);
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SELECT);
#if defined(EA_PLATFORM_REVOLUTION)
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_VIEW_ACTION_TEXT);
#else
        _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_OPEN_XAM_BASE);
#endif
        _globals.m_pUIScreenManager->SetHandlesInput(UIScreenID_SimSwitcherCustom, true);
    }
}

void SWSTarget::PopControllerButtonFilter()
{
    if (m_filterId != 0)
    {
        _globals._pAptViewer->PopAptButtonFilter(m_filterId);
        m_filterId = 0;
        _globals.m_pUIScreenManager->SetHandlesInput(UIScreenID_SimSwitcherCustom, false);
    }
}

const Interaction* SWSTarget::GetInteractionFromID(cXPerson* pPerson, int id) const
{
    int count = pPerson->CountActions(true);
    for (int i = 0; i < count; i++)
    {
        const Interaction* pAction = pPerson->GetIndAction(i, true);
        if (pAction->GetID() == id)
        {
            return pAction;
        }
    }
    return NULL;
}
