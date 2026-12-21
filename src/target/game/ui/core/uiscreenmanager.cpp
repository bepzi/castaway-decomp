#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/core/widgetsupport.h"
#include "target/game/aptviewer.h"
#include "target/game/aptauxpceorgl.h"
#include <string.h>
#include "target/game/assets/shaders.h"

UIScreenData UIScreenManager::UIScreenDataTable[75] = {
    { UIScreenID_InteractionMenu, UISuspensionRule_Share, false, 0, (char*)"IMU" },
    { UIScreenID_ActionQueue, UISuspensionRule_Share, false, (const char**)Widget_ActionQueue, 0 },
    { UIScreenID_G2D, UISuspensionRule_GPD, true, (const char**)Widget_G2D, 0 },
    { UIScreenID_M2M, UISuspensionRule_Own, true, (const char**)Widget_M2M, 0 },
    { UIScreenID_TRC, UISuspensionRule_Share, true, (const char**)Widget_TRC, 0 },
    { UIScreenID_H2D, UISuspensionRule_Own, true, (const char**)Widget_H2D, 0 },
    { UIScreenID_HUD, UISuspensionRule_Share, false, 0, (char*)"HUD" },
    { UIScreenID_Motives, UISuspensionRule_Share, false, (const char**)Widget_Motives, 0 },
    { UIScreenID_RelationshipSidePanel, UISuspensionRule_Share, false, 0, (char*)"RSP" },
    { UIScreenID_WantsAndFears, UISuspensionRule_Share, false, (const char**)Widget_WantsAndFears, 0 },
    { UIScreenID_IntroThoughtBalloon, UISuspensionRule_Share, false, (const char**)Widget_IntroThoughtBalloon, 0 },
    { UIScreenID_ModelessDialog, UISuspensionRule_Share, false, (const char**)Widget_ModelessDialog, 0 },
    { UIScreenID_RewardMomentDialog, UISuspensionRule_Own, true, (const char**)Widget_RewardMomentDialog, 0 },
    { UIScreenID_FireCodeMeter, UISuspensionRule_Share, false, (const char**)Widget_FireCodeMeter, 0 },
    { UIScreenID_PetPointsConversionDialog, UISuspensionRule_Own, true, (const char**)Widget_PetPointsConversionDialog,
      0 },
    { UIScreenID_PetKennelDialog, UISuspensionRule_Own, true, (const char**)Widget_PetKennelDialog, 0 },
    { UIScreenID_SimSwitcherCustom, UISuspensionRule_Share, false, 0, (char*)"SWS" },
    { UIScreenID_SimSwitcherHide, UISuspensionRule_GPD, false, (const char**)Widget_SimSwitcherHide, 0 },
    { UIScreenID_Dummy_TutorialSuspend, UISuspensionRule_Tutorial, false, (const char**)Widget_TutorialHide, 0 },
    { UIScreenID_OPT, UISuspensionRule_Share, true, 0, (char*)"OPT" },
    { UIScreenID_PZ5, UISuspensionRule_Own, true, 0, (char*)"PZ5" },
    { UIScreenID_PER, UISuspensionRule_Own, true, 0, (char*)"PER" },
    { UIScreenID_Collectibles, UISuspensionRule_Own, true, 0, (char*)"COL" },
    { UIScreenID_SVQ, UISuspensionRule_Own, true, 0, (char*)"SVQ" },
    { UIScreenID_FoodCreation, UISuspensionRule_Share, true, 0, (char*)"FCI" },
    { UIScreenID_Recipes, UISuspensionRule_Recipes, true, 0, (char*)"RCP" },
    { UIScreenID_PDARelationships, UISuspensionRule_Own, true, 0, (char*)"R2L" },
    { UIScreenID_PDACareerSkillsPersonality, UISuspensionRule_Own, true, 0, (char*)"CSP" },
    { UIScreenID_WantsAndFearsXAM, UISuspensionRule_Own, true, 0, (char*)"WXF" },
    { UIScreenID_MMUTarget, UISuspensionRule_Own, true, 0, (char*)"MMU" },
    { UIScreenID_PRGTarget, UISuspensionRule_Own, true, 0, (char*)"PRG" },
    { UIScreenID_PetPurveyor, UISuspensionRule_Own, true, 0, (char*)"PRV" },
    { UIScreenID_BuildBuyHUD, UISuspensionRule_Share, false, (const char**)Widget_BuildBuyHUD, 0 },
    { UIScreenID_InventoryScreen, UISuspensionRule_Tools, true, 0, (char*)"CAT" },
    { UIScreenID_BuildBuySections, UISuspensionRule_Own, true, 0, (char*)"BBS" },
    { UIScreenID_Crafting, UISuspensionRule_Tools, true, 0, (char*)"KFT" },
    { UIScreenID_Goals, UISuspensionRule_Own, true, 0, (char*)"GOL" },
    { UIScreenID_LotSelectMap, UISuspensionRule_Own, true, (const char**)Widget_LotSelectMap, 0 },
    { UIScreenID_CAS_CGE, UISuspensionRule_Own, true, 0, (char*)"CGE" },
    { UIScreenID_CAS_CBA, UISuspensionRule_Own, true, 0, (char*)"CBA" },
    { UIScreenID_CAS_CBO, UISuspensionRule_Own, true, 0, (char*)"CBO" },
    { UIScreenID_CAS_CMB, UISuspensionRule_Own, true, 0, (char*)"CMB" },
    { UIScreenID_CAS_CHD, UISuspensionRule_Own, true, 0, (char*)"CHD" },
    { UIScreenID_CAS_CMH, UISuspensionRule_Own, true, 0, (char*)"CMH" },
    { UIScreenID_CAS_CTA, UISuspensionRule_Own, true, 0, (char*)"CTA" },
    { UIScreenID_CAS_CFA, UISuspensionRule_Own, true, 0, (char*)"CFA" },
    { UIScreenID_CAS_CHS, UISuspensionRule_Own, true, 0, (char*)"CHS" },
    { UIScreenID_CAS_CTO, UISuspensionRule_Own, true, 0, (char*)"CTO" },
    { UIScreenID_CAS_CHA, UISuspensionRule_Own, true, 0, (char*)"CHA" },
    { UIScreenID_CAS_CBS, UISuspensionRule_Own, true, 0, (char*)"CBS" },
    { UIScreenID_CAS_CSO, UISuspensionRule_Own, true, 0, (char*)"CSO" },
    { UIScreenID_CAS_CSL, UISuspensionRule_Own, true, 0, (char*)"CSL" },
    { UIScreenID_CAS_CFC, UISuspensionRule_Own, true, 0, (char*)"CFC" },
    { UIScreenID_CAS_CSM, UISuspensionRule_Own, true, 0, (char*)"CSM" },
    { UIScreenID_CAS_CST, UISuspensionRule_Own, true, 0, (char*)"CST" },
    { UIScreenID_CAS_CAP, UISuspensionRule_Own, true, 0, (char*)"CAP" },
    { UIScreenID_CAS_CHT, UISuspensionRule_Own, true, 0, (char*)"CHT" },
    { UIScreenID_CAS_CPR, UISuspensionRule_Own, true, 0, (char*)"CPR" },
    { UIScreenID_CAS_CAR, UISuspensionRule_Own, true, 0, (char*)"CAR" },
    { UIScreenID_Logo, UISuspensionRule_Own, true, 0, (char*)"EAL" },
    { UIScreenID_K2Y, UISuspensionRule_KP, true, 0, (char*)"K2Y" },
    { UIScreenID_CAPET_CMU, UISuspensionRule_Own, true, 0, (char*)"CMU" },
    { UIScreenID_CAF, UISuspensionRule_Own, true, 0, (char*)"CAF" },
    { UIScreenID_CGR, UISuspensionRule_Share, true, 0, (char*)"CGR" },
    { UIScreenID_CTW, UISuspensionRule_Share, true, 0, (char*)"CTW" },
    { UIScreenID_CAP_PPR, UISuspensionRule_Share, true, 0, (char*)"PPR" },
    { UIScreenID_CAP_CBR, UISuspensionRule_Share, true, 0, (char*)"CBR" },
    { UIScreenID_CAP_CMA, UISuspensionRule_Own, true, 0, (char*)"CMA" },
    { UIScreenID_CAP_CPI, UISuspensionRule_Share, true, 0, (char*)"CPI" },
    { UIScreenID_TIR, UISuspensionRule_Share, true, 0, (char*)"TIR" },
    { UIScreenID_CEL, UISuspensionRule_Share, true, 0, (char*)"CEL" },
    { UIScreenID_Credits, UISuspensionRule_Share, true, (const char**)Widget_Credits, 0 },
    { UIScreenID_O2ETarget, UISuspensionRule_Own, true, 0, (char*)"O2T" },
    { UIScreenID_MixIngredients, UISuspensionRule_Own, true, 0, (char*)"ING" },
    { UIScreenID_LAST, UISuspensionRule_None, false, 0, 0 },
};

int UIScreenManager::m_groupNumber;

UIScreenManager::UIScreenManager() : m_currentFocusNumber(0)
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &UIObjectBase::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &UIScreenManager::SetVariable);
    m_getlocFtor =
        makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &UIObjectBase::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &UIScreenManager::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "UIScreenManager";
    UIObjectBaseInit();
    InstallSetVariableCommand("USM_screen_unloaded");
    Install2DObject("USM_maskAdd", kShader_ui_alpha_mask, 0);
    Install2DObject("USM_maskSub", kShader_ui_alpha_mask, 0);
    InstallUpdate(UIUpdateTable::eHighPriority);
    for (int i = 0; i < kMaxActiveScreens; i++)
    {
        m_activeScreens[i].id = UIScreenID_None;
        m_activeScreens[i].active = UIScreenState_None;
        m_activeScreens[i].screenFocusNumber = 0;
        m_activeScreens[i].groupWeAreSuspendedIn = 0;
        m_activeScreens[i].weSuspendedThisGroup = 0;
    }
    for (int i = 0; i < kLoadQueueSize; i++)
    {
        m_loadQueue[i] = UIScreenID_None;
    }
}

UIScreenManager::~UIScreenManager() { UIObjectBaseClean(); }

UIScreenData* UIScreenManager::FindDataByID(UIScreenID id) const
{
    UIScreenData* pData = NULL;
    UIScreenData* pEntry = UIScreenDataTable;
    do
    {
        if (id == pEntry->screenId)
        {
            pData = pEntry;
        }
        pEntry++;
    } while (!pData && pEntry->screenId != UIScreenID_LAST);
    return pData;
}

bool UIScreenManager::LoadUIScreen(UIScreenID id)
{
    bool rc = false;
    int groupSuspended = 0;
    if (!IsScreenManaged(id))
    {
        UIScreenData* pData = FindDataByID(id);
        if (!pData)
        {
            return false;
        }
        if (pData->rule == UISuspensionRule_Own)
        {
            groupSuspended = SuspendAllActiveScreens();
        }
        else if (pData->rule == UISuspensionRule_GPD)
        {
            UIScreenID screenlist[10] = { UIScreenID_HUD,
                                          UIScreenID_RelationshipSidePanel,
                                          UIScreenID_WantsAndFears,
                                          UIScreenID_Motives,
                                          UIScreenID_ActionQueue,
                                          UIScreenID_RewardMomentDialog,
                                          UIScreenID_ModelessDialog,
                                          UIScreenID_MMUTarget,
                                          UIScreenID_InteractionMenu,
                                          UIScreenID_LAST };
            groupSuspended = SuspendScreenList(screenlist);
        }
        else if (pData->rule == UISuspensionRule_KP)
        {
            UIScreenID screenlist[4] = { UIScreenID_CAPET_CMU, UIScreenID_CAP_CPI, UIScreenID_CAP_CMA,
                                         UIScreenID_LAST };
            groupSuspended = SuspendScreenList(screenlist);
        }
        else if (pData->rule == UISuspensionRule_Tools)
        {
            size_t index;
            size_t hiddenindex;
            UIScreenID hidden[UIScreenID_LAST];
            for (index = UIScreenID_MainMenu, hiddenindex = 0; index < UIScreenID_LAST; index++)
            {
                if ((UIScreenID)index != UIScreenID_InteractionMenu)
                {
                    hidden[hiddenindex++] = (UIScreenID)index;
                }
            }
            hidden[hiddenindex] = UIScreenID_LAST;
            groupSuspended = SuspendScreenList(hidden);
        }
        else if (pData->rule == UISuspensionRule_Recipes)
        {
            size_t index;
            size_t hiddenindex;
            UIScreenID hidden[UIScreenID_LAST];
            for (index = UIScreenID_MainMenu, hiddenindex = 0; index < UIScreenID_LAST; index++)
            {
                if ((UIScreenID)index != UIScreenID_InventoryScreen &&
                    ((UIScreenID)index >= UIScreenID_InventoryScreen || (UIScreenID)index >= UIScreenID_PDACatalog ||
                     (UIScreenID)index < UIScreenID_MixIngredients))
                {
                    hidden[hiddenindex++] = (UIScreenID)index;
                }
            }
            hidden[hiddenindex] = UIScreenID_LAST;
            groupSuspended = SuspendScreenList(hidden);
        }
        else if (pData->rule == UISuspensionRule_Tutorial)
        {
            UIScreenID screenlist[3] = { UIScreenID_BuildBuyHUD, UIScreenID_FireCodeMeter, UIScreenID_LAST };
            groupSuspended = SuspendScreenList(screenlist);
        }
        if (pData->rule != UISuspensionRule_Share)
        {
            m_currentFocusNumber++;
        }
        if (!pData->ppLayout)
        {
            _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 3, "LoadCustomScreen", pData->pFlashInterfaceName,
                                          "0");
        }
        else
        {
            WidgetScreenFormat widgetScreen;
            widgetScreen.LaunchWidgetScreenLayout(pData->ppLayout);
        }
        SetHandlesInput(id, pData->handlesInput);
        AddScreen(id, groupSuspended);
        rc = true;
    }
    else
    {
        bool bDone = false;
        for (int i = 0; i < kLoadQueueSize && !bDone; i++)
        {
            if (m_loadQueue[i] == 0)
            {
                m_loadQueue[i] = id;
                bDone = true;
            }
            else if (id == m_loadQueue[i])
            {
                bDone = true;
            }
        }
    }
    return rc;
}

bool UIScreenManager::UnloadUIScreen(UIScreenID id)
{
    bool bUnloadFailed = true;
    if (IsScreenManaged(id))
    {
        int i = FindRecordIndexByID(id);
        UIManagedScreenRecord* pRec = &m_activeScreens[i];
        if (pRec)
        {
            if (pRec->active != UIScreenState_Unloading)
            {
                bUnloadFailed = false;
                char pName[128];
                GetScreenFlashName(pName, pRec->id);
                _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "RemoveScreen", pName);
                pRec->active = UIScreenState_Unloading;
                if (pRec->weSuspendedThisGroup)
                {
                    for (i = 0; i < kMaxActiveScreens; i++)
                    {
                        UIManagedScreenRecord& rec = m_activeScreens[i];
                        if (rec.groupWeAreSuspendedIn == pRec->weSuspendedThisGroup)
                        {
                            if (rec.active != UIScreenState_Unloading)
                            {
                                GetScreenFlashName(pName, rec.id);
                                _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "RestoreScreen", pName);
                                rec.active = UIScreenState_Active;
                            }
                            rec.groupWeAreSuspendedIn = 0;
                        }
                    }
                    pRec->weSuspendedThisGroup = 0;
                }
            }
        }
    }
    if (bUnloadFailed && !IsUIScreenMarkedForUnloading(id))
    {
        bool bFound = false;
        int i = 0;
        while (i < kLoadQueueSize && !bFound)
        {
            if (id == m_loadQueue[i])
            {
                bFound = true;
                PopQueue(i);
            }
            i++;
        }
    }
    return false;
}

bool UIScreenManager::IsScreenManaged(UIScreenID id)
{
    bool rc = false;
    if (FindRecordIndexByID(id) != -1)
    {
        rc = true;
    }
    return rc;
}

int UIScreenManager::SuspendAllActiveScreens()
{
    m_groupNumber++;
    int rg = 0;
    int i = 0;
    do
    {
        if (m_activeScreens[i].active == UIScreenState_Active)
        {
            m_activeScreens[i].active = UIScreenState_Suspended;
            m_activeScreens[i].groupWeAreSuspendedIn = m_groupNumber;
            char pScreenName[32];
            GetScreenFlashName(pScreenName, m_activeScreens[i].id);
            _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "SuspendScreen", pScreenName);
            rg = m_groupNumber;
        }
        i++;
    } while (i < kMaxActiveScreens);
    return rg;
}

bool UIScreenManager::ScreenHasFocus(UIScreenID id)
{
    bool rc = true;
    int i = FindRecordIndexByID(id);
    if (i != -1)
    {
        rc = m_activeScreens[i].screenFocusNumber == m_currentFocusNumber;
    }
    return rc;
}

void UIScreenManager::FixCurrentFocusNumber()
{
    bool screenFound = false;
    for (int i = 0; i < kMaxActiveScreens; i++)
    {
        if (m_activeScreens[i].active != UIScreenState_None &&
            m_currentFocusNumber == m_activeScreens[i].screenFocusNumber)
        {
            screenFound = true;
            break;
        }
    }
    if (!screenFound && m_currentFocusNumber > 0)
    {
        m_currentFocusNumber--;
        FixCurrentFocusNumber();
    }
}

int UIScreenManager::SuspendScreenList(const UIScreenID* screenlist)
{
    m_groupNumber++;
    int rg = 0;
    int i = 0;
    do
    {
        if (m_activeScreens[i].active == UIScreenState_Active)
        {
            const UIScreenID* p = screenlist;
            bool found = false;
            bool done = false;
            do
            {
                if (*p >= UIScreenID_LAST)
                {
                    done = true;
                }
                if (*p == m_activeScreens[i].id)
                {
                    found = true;
                }
                p++;
            } while (!found && !done);
            if (found)
            {
                m_activeScreens[i].active = UIScreenState_Suspended;
                m_activeScreens[i].groupWeAreSuspendedIn = m_groupNumber;
                char pScreenName[32];
                GetScreenFlashName(pScreenName, m_activeScreens[i].id);
                _gpAptViewer->NewCallFunction("cmdProc", NULL, NULL, 2, "SuspendScreen", pScreenName);
                rg = m_groupNumber;
            }
        }
        i++;
    } while (i < kMaxActiveScreens);
    return rg;
}

bool UIScreenManager::AddScreen(UIScreenID id, int group)
{
    bool rc = false;
    UIManagedScreenRecord* pRec = NULL;
    int i = 0;
    do
    {
        if (m_activeScreens[i].active == UIScreenState_None)
        {
            pRec = &m_activeScreens[i];
        }
        i++;
    } while (!pRec && i < kMaxActiveScreens);
    if (pRec)
    {
        pRec->id = id;
        pRec->weSuspendedThisGroup = group;
        pRec->screenFocusNumber = m_currentFocusNumber;
        pRec->active = UIScreenState_Active;
        rc = true;
    }
    return rc;
}

int UIScreenManager::FindRecordIndexByID(UIScreenID id) const
{
    int i = -1;
    bool found = false;
    do
    {
        i++;
        if (id == m_activeScreens[i].id)
        {
            found = true;
        }
    } while (!found && i < 23);
    if (!found)
    {
        return -1;
    }
    return i;
}

unsigned char UIScreenManager::GetScreenFlashName(char* pOutName, UIScreenID id)
{
    bool rc = false;
    UIScreenData* pData = FindDataByID(id);
    if (pData)
    {
        const char** ppLayout = pData->ppLayout;
        if (!ppLayout)
        {
            if (pData->pFlashInterfaceName)
            {
                strcpy(pOutName, pData->pFlashInterfaceName);
                rc = true;
            }
            else
            {
                strcpy(pOutName, "BOGUS");
            }
        }
        else
        {
            bool fail = false;
            do
            {
                if (!strcmp(*ppLayout, "<scid>"))
                {
                    ppLayout++;
                    strcpy(pOutName, *ppLayout);
                    rc = true;
                }
                else if (!strcmp(*ppLayout, "</scr>"))
                {
                    fail = true;
                }
                ppLayout++;
            } while (!rc && !fail);
        }
    }
    return rc;
}

bool UIScreenManager::IsUIScreenUnloaded(UIScreenID id)
{
    bool rc = false;
    int i = FindRecordIndexByID(id);
    if (i == -1)
    {
        rc = true;
    }
    return rc;
}

bool UIScreenManager::IsUIScreenMarkedForUnloading(UIScreenID id)
{
    bool rc = false;
    int i = FindRecordIndexByID(id);
    if (i != -1)
    {
        UIManagedScreenRecord* pRec = &m_activeScreens[i];
        if (pRec)
        {
            rc = pRec->active == UIScreenState_Unloading;
        }
    }
    return rc;
}

bool UIScreenManager::SetHandlesInput(UIScreenID id, bool value)
{
    char strScreenName[64] = { 0 };
    GetScreenFlashName(strScreenName, id);
    const char* const params[3] = { "SetHandlesInput", strScreenName, value ? "1" : "0" };
    _gpAptViewer->NewCallFunction2("cmdProc", NULL, NULL, 3, params);
    return true;
}

void UIScreenManager::SetVariable(const char* szVariable, const char* szParams)
{
    if (!strcmp("USM_screen_unloaded", szVariable))
    {
        UIScreenData* pData;
        bool found = false;
        bool failure = false;
        int i = 0;
        do
        {
            pData = &UIScreenDataTable[i++];
            if (pData->screenId == UIScreenID_LAST)
            {
                failure = true;
            }
            else
            {
                char pName[128];
                GetScreenFlashName(pName, pData->screenId);
                if (!strcmp(pName, szParams))
                {
                    found = true;
                }
            }
        } while (!found && !failure);
        if (found)
        {
            int index = FindRecordIndexByID(pData->screenId);
            if (index != -1)
            {
                UIManagedScreenRecord* pRec = &m_activeScreens[index];
                pRec->id = UIScreenID_None;
                pRec->active = UIScreenState_None;
                pRec->groupWeAreSuspendedIn = 0;
                pRec->weSuspendedThisGroup = 0;
                if (pRec->screenFocusNumber == m_currentFocusNumber)
                {
                    FixCurrentFocusNumber();
                }
            }
        }
    }
}

void UIScreenManager::Update()
{
    int i = 0;
    while (m_loadQueue[i] && i < kLoadQueueSize)
    {
        if (!IsScreenManaged(m_loadQueue[i]))
        {
            LoadUIScreen(m_loadQueue[i]);
            PopQueue(i);
        }
        else
        {
            i++;
        }
    }
}

void UIScreenManager::PopQueue(int nIndex)
{
    for (; nIndex < kLoadQueueSize - 1; nIndex++)
    {
        m_loadQueue[nIndex] = m_loadQueue[nIndex + 1];
    }
    m_loadQueue[kLoadQueueSize - 1] = UIScreenID_None;
}
