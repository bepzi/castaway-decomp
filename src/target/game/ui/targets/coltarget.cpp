#include "target/game/ui/targets/coltarget.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "common/base/core/e_vec2.h"
#include "target/game/interactor/interactor.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/simulator/core/inventory.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/ui/core/uiqd.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/utility/e_vibrate.h"
#include "target/game/optionsrecon.h"
#include "target/game/statemachine/statemachineflow.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"

static const char* const COL_exists = "COL_exists";
static const char* const COL_totalCount = "COL_totalCount";
static const char* const COL_setCounts = "COL_setCounts";
static const char* const COL_initialTab = "COL_initialTab";
static const char* const COL_totalTabs = "COL_totalTabs";
static const char* const COL_tabChange = "COL_tabChange";
static const char* const COL_cancel = "COL_cancel";
static const char* const COL_desc = "COL_desc";
static const char* const COL_title = "COL_title";
static const char* const COL_tabTitle = "COL_tabTitle";
static const char* const COL_empty_msg = "COL_empty_msg";
static const char* const COL_titleIcon = "COL_titleIcon";
static const char* const COL_tabIcon0 = "COL_tabIcon0";
static const char* const COL_tabIcon1 = "COL_tabIcon1";

enum CollectiblesTab
{
    kCollectiblesTabHieroglyphics = 0,
    kCollectiblesTabTreasureMap = 1
};

static const int kNumCollectiblesTabs = 2;

int COLTarget::m_heiroglyphics_shaders[InventoryItems::kNumHieroglyphs] = {
    kShader_hier_0, kShader_hier_1, kShader_hier_2, kShader_hier_3, kShader_hier_4,
    kShader_hier_5, kShader_hier_6, kShader_hier_7, kShader_hier_8
};
int COLTarget::m_treasure_map_shaders[InventoryItems::kNumTreasureMapPieces] = {
    kShader_tmap_0, kShader_tmap_1, kShader_tmap_2, kShader_tmap_3, kShader_tmap_4,
    kShader_tmap_5, kShader_tmap_6, kShader_tmap_7, kShader_tmap_8
};

COLTarget::COLTarget()
    : m_shaderNameTable("COL_shdr%s", InventoryItems::kNumHieroglyphs, 1)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(4, "colSel", NULL, "colDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    UI_OBJECT_BASE_INIT(COLTarget, "COLTarget");
    InstallUpdate(UIUpdateTable::eHighPriority);

    InstallGetVariableCommand(COL_exists);
    InstallGetVariableCommand(COL_totalCount);
    InstallGetVariableCommand(COL_setCounts);
    InstallGetVariableCommand(COL_initialTab);
    InstallGetVariableCommand(COL_totalTabs);

    InstallSetVariableCommand(COL_tabChange);
    InstallSetVariableCommand(COL_cancel);
#if defined(EA_PLATFORM_REVOLUTION)
    InstallSetVariableCommand("COL_rgKey");
    InstallSetVariableCommand("COL_rgOffSetX");
    InstallSetVariableCommand("COL_rgOffSetY");
    InstallSetVariableCommand("COL_Rollover");
    InstallSetVariableCommand("COL_rgSizeX");
    InstallSetVariableCommand("COL_rgSizeY");
    InstallSetVariableCommand("COL_HoverTab");
#endif

    InstallGetLocalizableCommand(COL_desc);
    InstallGetLocalizableCommand(COL_title);
    InstallGetLocalizableCommand(COL_tabTitle);
    InstallGetLocalizableCommand(COL_empty_msg);

    Install2DObject(COL_titleIcon, kShader_main_collectibles, 0);
    Install2DObject(COL_tabIcon0, kShader_cat_collect_hiero, 0);
    Install2DObject(COL_tabIcon1, kShader_cat_collect_map, 0);

    InstallAudio("COL_SND_ENTER", kSample_ui_sub_open);
    InstallAudio("COL_SND_BROWSE", kSample_ui_panel_scroll);
    InstallAudio("COL_SND_CANCEL", kSample_ui_cancel);
    ChangeTab(kCollectiblesTabHieroglyphics, true);

    m_filterId = _globals._pAptViewer->PushAptButtonFilter(m_className);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_OPEN_XAM_REL);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SLOW_TIME);
    _globals._pAptViewer->AddCmdToAptButtonFilter(m_filterId, ECTRL_CMD_SPEED_TIME);

#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "COLTarget::COLTarget");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
#endif

    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_Collectibles);
}

COLTarget::~COLTarget()
{
    _globals._pAptViewer->PopAptButtonFilter(m_filterId);
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_Collectibles);
    UIObjectBaseClean();
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "NV5Target::~NV5Target");
    }
#endif
}

void COLTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (strcmp(COL_tabChange, szCommand) == 0)
    {
        int tab = 0;
        Sscanf(szParams, "%d", &tab);
        ChangeTab(tab, true);
    }
    else if (strcmp(COL_cancel, szCommand) == 0)
    {
        StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU);
    }
#if defined(EA_PLATFORM_REVOLUTION)
    else if (varcmp("COL_HoverTab", szCommand))
    {
        int tab = 0;
        Sscanf(szParams, "%d", &tab);
        ChangeTab(tab, false);
    }
    else if (strcmp("COL_rgKey", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.AddKey(szParams);
    }
    else if (strcmp("COL_rgOffSetX", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
    }
    else if (strcmp("COL_rgOffSetY", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
    }
    else if (strcmp("COL_rgSizeX", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
    }
    else if (strcmp("COL_rgSizeY", szCommand) == 0)
    {
        m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
    }
    else if (strcmp("COL_Rollover", szCommand) == 0)
    {
        if (_globals.m_pOptionsRecon->m_bRumble)
        {
            _globals.m_pVibrate->VibrateMotorOne(0, 1.0f, 0.05f);
        }
    }
#endif
}

char* COLTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(kReturnStringSize);
    retStr[0] = 0;

    if (varcmp(COL_exists, szVar))
    {
        strcpy(retStr, "loaded");
    }
    else if (varcmp(szVar, COL_totalCount))
    {
        int numPieces = GetNumberOfPiecesThisTab();
        Sprintf(retStr, "%d", numPieces);
    }
    else if (varcmp(szVar, COL_setCounts))
    {
        char* countsString = GetCountsString();
        SimsAptFreeFunc(retStr);
        retStr = countsString;
    }
    else if (varcmp(szVar, COL_initialTab))
    {
        Sprintf(retStr, "%d", m_tab);
    }
    else if (varcmp(szVar, COL_totalTabs))
    {
        Sprintf(retStr, "%d", kNumCollectiblesTabs);
    }

    E_ASSERT(strlen(retStr) < kReturnStringSize);
    return retStr;
}

void COLTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD && ReadControllerCursorPosition(_pCtrlMan))
    {
        EVec2 dummy(0.0f);
        m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
        m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
    }
#endif
}

unsigned short* COLTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(kLocalizableStringSize * sizeof(*wideStr));
    wideStr[0] = 0;

    if (varcmp(COL_desc, szVar))
    {
        switch (m_tab)
        {
            default:
            case kCollectiblesTabHieroglyphics:
                ewcscpy(wideStr, _globals.GetPDAString("heiroglyphics_complete_msg"));
                break;
            case kCollectiblesTabTreasureMap:
                ewcscpy(wideStr, _globals.GetPDAString("treasure_map_complete_msg"));
                break;
        }
    }
    else if (varcmp(COL_title, szVar))
    {
        ewcscpy(wideStr, _globals.GetPDAString("header_collectibles"));
    }
    else if (varcmp(COL_tabTitle, szVar))
    {
        switch (m_tab)
        {
            default:
            case kCollectiblesTabHieroglyphics:
                ewcscpy(wideStr, _globals.GetPDAString("header_hieroglyphics"));
                break;
            case kCollectiblesTabTreasureMap:
                ewcscpy(wideStr, _globals.GetPDAString("header_treasure_map"));
                break;
        }
    }
    else if (varcmp(COL_empty_msg, szVar))
    {
        switch (m_tab)
        {
            default:
            case kCollectiblesTabHieroglyphics:
                ewcscpy(wideStr, _globals.GetPDAString("no_hieroglyphics_found"));
                break;
            case kCollectiblesTabTreasureMap:
                ewcscpy(wideStr, _globals.GetPDAString("no_treasure_maps_found"));
                break;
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

void COLTarget::ChangeTab(int tab, bool bChangePanels)
{
    m_tab = tab;
    switch (tab)
    {
        default:
            m_tab = kCollectiblesTabHieroglyphics;
        case kCollectiblesTabHieroglyphics:
            Install2DObject(COL_tabIcon0, kShader_cat_collect_hiero_hi, 0);
            Install2DObject(COL_tabIcon1, kShader_cat_collect_map, 0);
            if (bChangePanels)
            {
                for (int i = 0; i < InventoryItems::kNumHieroglyphs; i++)
                {
                    Install2DObject(m_shaderNameTable[i], m_heiroglyphics_shaders[i], 0);
                }
            }
            break;

        case kCollectiblesTabTreasureMap:
            Install2DObject(COL_tabIcon0, kShader_cat_collect_hiero, 0);
            Install2DObject(COL_tabIcon1, kShader_cat_collect_map_hi, 0);
            if (bChangePanels)
            {
                for (int i = 0; i < InventoryItems::kNumTreasureMapPieces; i++)
                {
                    Install2DObject(m_shaderNameTable[i], m_treasure_map_shaders[i], 0);
                }
            }
            break;
    }
}

int COLTarget::GetNumberOfPiecesThisTab()
{
    switch (m_tab)
    {
        case kCollectiblesTabHieroglyphics:
            return InventoryItems::kNumHieroglyphs;
        case kCollectiblesTabTreasureMap:
        default:
            return InventoryItems::kNumTreasureMapPieces;
    }
}

char* COLTarget::GetCountsString()
{
    int found = 0;
    InventoryItems* pInventory = InventoryItems::GetTribeInventory();
    if (pInventory)
    {
        switch (m_tab)
        {
            case kCollectiblesTabHieroglyphics:
                found = pInventory->GetHieroglyphPieceCount();
                break;
            case kCollectiblesTabTreasureMap:
                found = pInventory->GetTreasureMapPieceCount();
                break;
        }
    }

    int count = GetNumberOfPiecesThisTab();
    int size = count * 3 + 1;
    char* retData = (char*)SimsAptMalloc(size);
    memset(retData, 0, size);

    char* retInsert = retData;
    for (int i = 1; i <= count; i++)
    {
        if (i <= found)
        {
            Sprintf(retInsert, "%d,", 1);
        }
        else
        {
            Sprintf(retInsert, "%d,", 0);
        }
        retInsert += strlen(retInsert);
    }

    return retData;
}
