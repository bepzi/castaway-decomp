#include "target/game/ui/targets/r2ltarget.h"
#include "common/base/core/e_debug.h"
#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/player.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/core/uiqd.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/hoodmanager.h"
#include "target/game/relationshiptable.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/resource/e_resource.h"
#include <stdlib.h>
#include <string.h>
#include "target/game/assets/samples.h"
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const unsigned int R2L_IconHappyFaceShaders[10] = {
    kShader_empty, kShader_empty,      kShader_rel_enemy,      kShader_rel_dislike, kShader_rel_neutral,
    kShader_empty, kShader_rel_friend, kShader_rel_bestfriend, kShader_rel_crush,   kShader_rel_lover
};
static const char* const R2L_exists = "R2L_exists";
static const char* const R2L_TotInv = "R2L_TotInv";
static const char* const R2L_ShadToItem = "R2L_ShadToItem";
static const char* const R2L_Hi = "R2L_Hi";
static const char* const R2L_ShadMax = "R2L_ShadMax";
static const char* const R2L_ShowHelp = "R2L_ShowHelp";
static const char* const R2L_FullName = "R2L_FullName";
static const char* const R2L_Description = "R2L_Description";
static const char* const R2L_RelationshipValue = "R2L_RelationshipValue";
static const char* const R2L_RelationshipLevel = "R2L_RelationshipLevel";
static const char* const R2L_Title = "R2L_Title";
static const char* const R2L_Person2D = "R2L_Person2D";
static const char* const R2L_RelationshipLevelIcon = "R2L_RelationshipLevelIcon";
static const char* const R2L_TabIcon0 = "R2L_TabIcon0";
static char* const R2L_gHeadTable[R2LTarget::kNumGridItems] = {
    "R2L_gHead00", "R2L_gHead01", "R2L_gHead02", "R2L_gHead03", "R2L_gHead04", "R2L_gHead05", "R2L_gHead06",
    "R2L_gHead07", "R2L_gHead08", "R2L_gHead09", "R2L_gHead10", "R2L_gHead11", "R2L_gHead12", "R2L_gHead13",
    "R2L_gHead14", "R2L_gHead15", "R2L_gHead16", "R2L_gHead17", "R2L_gHead18", "R2L_gHead19"
};
static char* const R2L_gLevelTable[R2LTarget::kNumGridItems] = {
    "R2L_gLevel00", "R2L_gLevel01", "R2L_gLevel02", "R2L_gLevel03", "R2L_gLevel04", "R2L_gLevel05", "R2L_gLevel06",
    "R2L_gLevel07", "R2L_gLevel08", "R2L_gLevel09", "R2L_gLevel10", "R2L_gLevel11", "R2L_gLevel12", "R2L_gLevel13",
    "R2L_gLevel14", "R2L_gLevel15", "R2L_gLevel16", "R2L_gLevel17", "R2L_gLevel18", "R2L_gLevel19"
};

static char* const R2L_gValTable[R2LTarget::kNumGridItems] = { "R2L_gVal00", "R2L_gVal01", "R2L_gVal02", "R2L_gVal03",
                                                               "R2L_gVal04", "R2L_gVal05", "R2L_gVal06", "R2L_gVal07",
                                                               "R2L_gVal08", "R2L_gVal09", "R2L_gVal10", "R2L_gVal11",
                                                               "R2L_gVal12", "R2L_gVal13", "R2L_gVal14", "R2L_gVal15",
                                                               "R2L_gVal16", "R2L_gVal17", "R2L_gVal18", "R2L_gVal19" };

R2LTarget::R2LTarget()
    : m_records(NULL)
#if defined(EA_PLATFORM_REVOLUTION)
    , m_WiiMoteToGridInteractor(16, "r2lSel", NULL, "r2lDeSelectAll")
    , m_CursorTracker(-30, SCREEN_WIDTH, -35, SCREEN_HEIGHT)
#endif
{
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &R2LTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &R2LTarget::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &R2LTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &R2LTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "R2LTarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);
    m_ControllerFilterID = pushAptButtonFilterALL("R2LTarget");
    InstallGetVariableCommand(R2L_exists);
    InstallGetVariableCommand(R2L_TotInv);
    InstallSetVariableCommand(R2L_ShadToItem);
    InstallSetVariableCommand(R2L_Hi);
    InstallSetVariableCommand(R2L_ShadMax);
    InstallSetVariableCommand(R2L_ShowHelp);
    InstallSetVariableCommand("R2L_rgKey");
    InstallSetVariableCommand("R2L_rgOffSetX");
    InstallSetVariableCommand("R2L_rgOffSetY");
    InstallSetVariableCommand("R2L_rgSizeX");
    InstallSetVariableCommand("R2L_rgSizeY");
    InstallGetLocalizableCommand(R2L_FullName);
    InstallGetLocalizableCommand(R2L_Description);
    InstallGetLocalizableCommand(R2L_RelationshipValue);
    InstallGetLocalizableCommand(R2L_RelationshipLevel);
    InstallGetLocalizableCommand(R2L_Title);
    for (int i = 0; i < kNumGridItems; i++)
    {
        m_gridItems[i] = 0;
        InstallGetLocalizableCommand(R2L_gValTable[i]);
    }
    Install2DObject(R2L_TabIcon0, kShader_cat_relationships, 0);
    for (int i = 0; i < kNumGridItems; i++)
    {
        Install2DObject(R2L_gHeadTable[i], kShader_empty, 0);
        Install2DObject(R2L_gLevelTable[i], kShader_empty, 0);
    }
    InstallAudio("R2L_SndBrowse", kSample_ui_pda_browse);
    InstallAudio("R2L_SndCancel", kSample_ui_close);
    m_summaryDialogVisible = false;
    m_selectedRecord = -1;
    m_relationshipValue = 0;
    SetupRelationships();
    m_relationshipLevel = Rel_Neutral;
    _gpAptViewer->AnalogOnlyNavigation(true);
    UIDB::UIDBSetInt("DisableAnalogNavigation", 0);
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->AddVisibilityRef(m_CURRefID, "R2LTarget::R2LTarget");
        CURTarget::Instance()->SetCursorState(CURTarget::kCursorState_Arrow);
    }
}

R2LTarget::~R2LTarget()
{
    if (m_records)
    {
        SAFE_DELETE_ARR(m_records);
    }
    m_recordCount = 0;
    if (m_ControllerFilterID)
    {
        popAptButtonFilter(m_ControllerFilterID);
        m_ControllerFilterID = 0;
    }
    UIObjectBaseClean();
    _gpAptViewer->AnalogOnlyNavigation(false);
    UIDB::UIDBSetInt("DisableAnalogNavigation", 1);
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        CURTarget::Instance()->DelVisibilityRef(m_CURRefID, "R2LTarget::~R2LTarget");
    }
}

void R2LTarget::SetVariable(const char* szCommand, const char* szParams)
{
    if (varcmp(R2L_Hi, szCommand))
    {
        int item = 0;
        Sscanf(szParams, "%d", &item);
        ChangeSelection(item);
    }
    else if (varcmp(R2L_ShadToItem, szCommand))
    {
        int grid = 0;
        int item = 0;
        Sscanf(szParams, "%d,%d", &grid, &item);
        if (item >= 0 && item < m_recordCount && grid >= 0 && grid < kNumGridItems)
        {
            m_gridItems[grid] = item;
            R2LRecord* rec = &m_records[item];
            rec->pNeighbor->GetSelector()->GetThumbnail(&rec->shader);
            if (rec->shader)
            {
                E_ASSERT(rec->shader->GetNumRefs());
                Install2DObject(R2L_gHeadTable[grid], rec->shader, 0);
                rec->shader->DelRef();
            }
            else
            {
                Install2DObject(R2L_gHeadTable[grid], kShader_empty, 0);
            }
            int relationshipLevel = -1;
            Neighbor* myNeighbor = _gd.GetPlayer()->GetSelectedNeighbor();
            if (myNeighbor && rec->pNeighbor)
            {
                relationshipLevel = myNeighbor->CalculateRelationshipLevel(rec->pNeighbor);
            }
            if (relationshipLevel >= 0 && relationshipLevel < 10)
            {
                Install2DObject(R2L_gLevelTable[grid], R2L_IconHappyFaceShaders[relationshipLevel], 0);
            }
            else
            {
                Install2DObject(R2L_gLevelTable[grid], kShader_empty, 0);
            }
        }
        else if (grid >= 0 && grid < kNumGridItems)
        {
            Install2DObject(R2L_gHeadTable[grid], kShader_empty, 0);
            Install2DObject(R2L_gLevelTable[grid], kShader_empty, 0);
        }
    }
    else if (!varcmp(R2L_ShadMax, szCommand))
    {
        if (varcmp(R2L_ShowHelp, szCommand))
        {
            SpawnSummaryDialog();
        }
#if defined(EA_PLATFORM_REVOLUTION)
        else if (strcmp("R2L_rgKey", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.AddKey(szParams);
        }
        else if (strcmp("R2L_rgOffSetX", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetXOffset(AtoI(szParams));
        }
        else if (strcmp("R2L_rgOffSetY", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetYOffset(AtoI(szParams));
        }
        else if (strcmp("R2L_rgSizeX", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetSizeX(AtoI(szParams));
        }
        else if (strcmp("R2L_rgSizeY", szCommand) == 0)
        {
            m_WiiMoteToGridInteractor.SetSizeY(AtoI(szParams));
        }
#endif
    }
}

char* R2LTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    if (varcmp(R2L_TotInv, szVar))
    {
        Sprintf(retStr, "%d", m_recordCount);
    }
    else if (strcmp("R2L_exists", szVar) == 0)
    {
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* R2LTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (strncmp("R2L_gVal", szVar, 8) == 0)
    {
        int grid = 0;
        Sscanf(szVar, "R2L_gVal%d", &grid);
        int item = m_gridItems[grid];
        if (item >= 0 && item < m_recordCount)
        {
            unsigned short numStr[32];
            if (makeNumberString(m_records[item].relValue, numStr) == true)
            {
                ewcscpy(wideStr, numStr);
            }
        }
    }
    else if (varcmp(R2L_FullName, szVar))
    {
        if (m_recordCount == 0)
        {
            ewcscpy(wideStr, _globals.GetPDAString("rel_none_name"));
        }
        else if (m_selectedRecord != -1 && m_selectedRecord < m_recordCount)
        {
            R2LRecord* record = &m_records[m_selectedRecord];
            BString2 fullName = record->firstName + 0x20;
            fullName += record->lastName;
            fullName.length();
            ewcscpy(wideStr, fullName.c_str());
        }
    }
    else if (varcmp(R2L_Description, szVar))
    {
        if (m_recordCount == 0)
        {
            ewcscpy(wideStr, _globals.GetPDAString("rel_none_desc"));
        }
        else if (m_selectedRecord != -1 && m_selectedRecord < m_recordCount)
        {
            ewcscpy(wideStr, m_description.c_str());
        }
    }
    else if (varcmp(R2L_RelationshipValue, szVar))
    {
        if (m_selectedRecord >= 0 && m_selectedRecord < m_recordCount)
        {
            unsigned short numStr[8];
            if (makeNumberString(m_relationshipValue, numStr) == true)
            {
                ewcscpy(wideStr, numStr);
            }
        }
    }
    else if (varcmp(R2L_RelationshipLevel, szVar))
    {
        if (m_selectedRecord >= 0 && m_selectedRecord < m_recordCount)
        {
            R2LRecord* rec = &m_records[m_selectedRecord];
            if (rec->m_bIsMaster)
            {
                ewcscpy(wideStr, _globals.GetPDAString("rel_master"));
            }
            else if (rec->m_bIsMine)
            {
                ewcscpy(wideStr, _globals.GetPDAString("rel_mine"));
            }
            else
            {
                switch (m_relationshipLevel)
                {
                    case Rel_Enemy:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_archenemy"));
                        break;
                    case Rel_Dislike:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_enemy"));
                        break;
                    case Rel_Neutral:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_neutral"));
                        break;
                    case Rel_Friend:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_friend"));
                        break;
                    case Rel_BestFriend:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_bestfriend"));
                        break;
                    case Rel_Crush:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_crush"));
                        break;
                    case Rel_Lover:
                        ewcscpy(wideStr, _globals.GetPDAString("rel_lover"));
                        break;
                }
            }
        }
    }
    else if (varcmp(R2L_Title, szVar))
    {
        ewcscpy(wideStr, _globals.GetPDAString("header_relationships"));
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

int sort_records_by_name(const void* recordAsVoid1, const void* recordAsVoid2)
{
    const R2LRecord* const record1 = (const R2LRecord*)recordAsVoid1;
    const R2LRecord* const record2 = (const R2LRecord*)recordAsVoid2;
    if (record1 == record2)
    {
        return 0;
    }
    bool r1InFamily = _globals._pSelectedSim->GetNeighbor()->GetFamily()->TestMember(record1->pNeighbor->GetGUID());
    bool r2InFamily = _globals._pSelectedSim->GetNeighbor()->GetFamily()->TestMember(record2->pNeighbor->GetGUID());
    bool r1OnLot = record1->pNeighbor->GetPerson() != NULL;
    bool r2OnLot = record2->pNeighbor->GetPerson() != NULL;
    if (r1OnLot && !r2OnLot)
    {
        return -1;
    }
    if (r2OnLot && !r1OnLot)
    {
        return 1;
    }
    if (r1InFamily && !r2InFamily)
    {
        return -1;
    }
    if (r2InFamily && !r1InFamily)
    {
        return 1;
    }
    if (r1InFamily && r2InFamily)
    {
        return record1->pNeighbor->GetID() - record2->pNeighbor->GetID();
    }
    int result = ewcscmp(record1->firstName.c_str(), record2->firstName.c_str());
    if (result == 0)
    {
        result = ewcscmp(record1->lastName.c_str(), record2->lastName.c_str());
    }
    return result;
}

void R2LTarget::Update()
{
#if defined(EA_PLATFORM_REVOLUTION)
    if (!_globals.Cheats.m_StopReadingDPD)
    {
        if (ReadControllerCursorPosition(_pCtrlMan))
        {
            EVec2 dummy(0.0f);
            m_CursorTracker.Update(dummy, m_CursorPoint, dummy, false, m_CurrentControllerCursorPosXY);
            m_WiiMoteToGridInteractor.FindKeyByCursorIntersection(m_CursorPoint);
        }
    }
#endif
}

void R2LTarget::SpawnSummaryDialog() {}

void R2LTarget::SetupRelationships()
{
    m_recordCount = 0;
    cXPerson* pPerson = _globals._pSelectedSim;
    if (pPerson)
    {
        eastl::vector<Neighbor*, eastl::allocator> relList;
        HoodManager::GetRelatedPeople(0, pPerson, &relList);
        Neighborhood& hood = *GetNeighborhood();
        Neighbor* pSelf = hood.FindNeighborByGUID(pPerson->GetDef()->guid);
        int i;
        for (i = 0; i < (int)relList.size(); i++)
        {
            m_recordCount++;
        }
        if (m_records)
        {
            delete[] m_records;
        }
        m_records = new R2LRecord[m_recordCount];
        for (i = 0; i < (int)relList.size(); i++)
        {
            Neighbor* pNeighbor = relList[i];
            if (!pSelf->GetRelationship(pNeighbor, m_records[i].relValue))
            {
                m_records[i].relValue = 0;
            }
            m_records[i].guid = pNeighbor->GetGUID();
            m_records[i].firstName = pNeighbor->GetSelector()->GetUserName();
            m_records[i].lastName = pNeighbor->GetSelector()->GetUserLastName();
            m_records[i].pNeighbor = pNeighbor;
            m_records[i].shader = NULL;
            m_records[i].m_bIsMarried = pSelf->IsMarriedTo(pNeighbor);
            if (pNeighbor)
            {
                m_records[i].m_bIsMaster = pNeighbor->IsMasterTo(pSelf);
                m_records[i].m_bIsMine = pNeighbor->IsMineTo(pSelf);
                m_records[i].m_bIsPack = pNeighbor->IsPackTo(pSelf);
            }
        }
        qsort(m_records, m_recordCount, sizeof(R2LRecord), sort_records_by_name);
        if (m_recordCount > 0)
        {
            ChangeSelection(0);
        }
    }
}

void R2LTarget::ChangeSelection(int newSelection)
{
    m_selectedRecord = newSelection;
    if (newSelection >= m_recordCount || newSelection < 0)
    {
        Install2DObject(R2L_RelationshipLevelIcon, kShader_empty, 0);
        Install2DObject(R2L_Person2D, kShader_empty, 0);
    }
    const RelationshipTable* pRelTab = NULL;
    if (newSelection >= 0 && newSelection < m_recordCount)
    {
        pRelTab = _globals.GetRelationshipTableRow(m_records[newSelection].guid);
    }
    if (pRelTab)
    {
        m_description = pRelTab->description;
    }
    else
    {
        m_description = (const unsigned short*)L" ";
    }
    R2LRecord* rec = NULL;
    if (newSelection >= 0 && newSelection < m_recordCount)
    {
        rec = &m_records[m_selectedRecord];
        m_relationshipValue = rec->relValue;
        Neighbor* myNeighbor = _gd.GetPlayer()->GetSelectedNeighbor();
        if (myNeighbor && rec->pNeighbor)
        {
            m_relationshipLevel = (tRelationshipType)myNeighbor->CalculateRelationshipLevel(rec->pNeighbor);
        }
        else
        {
            m_relationshipLevel = (tRelationshipType)-1;
        }
    }
    else
    {
        m_relationshipLevel = (tRelationshipType)-1;
    }
    if (m_relationshipLevel == -1)
    {
        Install2DObject(R2L_RelationshipLevelIcon, kShader_empty, 0);
    }
    else if (rec && rec->m_bIsMaster)
    {
        Install2DObject(R2L_RelationshipLevelIcon, kShader_wf_bemaster, 0);
    }
    else if (rec && rec->m_bIsMine)
    {
        Install2DObject(R2L_RelationshipLevelIcon, kShader_wf_bemine, 0);
    }
    else
    {
        Install2DObject(R2L_RelationshipLevelIcon, R2L_IconHappyFaceShaders[m_relationshipLevel], 0);
    }
    if (pRelTab && pRelTab->largeHead)
    {
        Install2DObject(R2L_Person2D, pRelTab->largeHead, 0);
    }
    else if (rec)
    {
        bool bShaderInstalled = false;
        if (rec->pNeighbor)
        {
            ERShader* pShader = NULL;
            rec->pNeighbor->GetSelector()->GetThumbnail(&pShader);
            if (pShader)
            {
                Install2DObject(R2L_Person2D, pShader, 0);
                pShader->DelRef();
                bShaderInstalled = true;
            }
        }
        if (!bShaderInstalled)
        {
            Install2DObject(R2L_Person2D, kShader_empty, 0);
        }
    }
    else
    {
        Install2DObject(R2L_Person2D, kShader_empty, 0);
    }
}

void R2LTarget::onHelpDialogSelection(int) {}

void R2LTarget::SetTabState(bool b)
{
    if (b)
    {
        Install2DObject(R2L_TabIcon0, kShader_cat_relationships_hi, 0);
    }
    else
    {
        Install2DObject(R2L_TabIcon0, kShader_cat_relationships, 0);
    }
}
