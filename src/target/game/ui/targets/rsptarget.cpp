#include "target/game/aptauxpceorgl.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/rsptarget.h"
#include "target/game/ui/core/callback.hpp"
#include "target/game/ui/core/uiqd.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/tiles.h"
#include "target/game/simulator/qdata/objdefinition.h"
#include "target/game/hoodmanager.h"
#include "common/base/core/wcharutil.h"
#include "common/engine/core/e_engine.h"
#include "common/engine/resource/e_resource.h"
#include <stdlib.h>
#include <string.h>
#include "target/game/assets/shaders.h"
#include "common/base/e_standard_macros.h"

static const char* const RSP_exists = "RSP_exists";
static const char* const RSP_hilite = "RSP_hilite";
static const char* const RSP_rel0 = "RSP_rel0";
static const char* const RSP_rel1 = "RSP_rel1";
static const char* const RSP_rel2 = "RSP_rel2";
static const char* const RSP_rel3 = "RSP_rel3";
static const char* const RSP_rel4 = "RSP_rel4";
static const char* const RSP_rel5 = "RSP_rel5";
static const char* const RSP_rel6 = "RSP_rel6";
static const char* const RSP_rel7 = "RSP_rel7";
static const char* const RSP_pu0 = "RSP_pu0";
static const char* const RSP_pu1 = "RSP_pu1";
static const char* const RSP_pu2 = "RSP_pu2";
static const char* const RSP_pu3 = "RSP_pu3";
static const char* const RSP_pu4 = "RSP_pu4";
static const char* const RSP_pu5 = "RSP_pu5";
static const char* const RSP_pu6 = "RSP_pu6";
static const char* const RSP_pu7 = "RSP_pu7";
static const char* const RSP_shdr0 = "RSP_shdr0";
static const char* const RSP_shdr1 = "RSP_shdr1";
static const char* const RSP_shdr2 = "RSP_shdr2";
static const char* const RSP_shdr3 = "RSP_shdr3";
static const char* const RSP_shdr4 = "RSP_shdr4";
static const char* const RSP_shdr5 = "RSP_shdr5";
static const char* const RSP_shdr6 = "RSP_shdr6";
static const char* const RSP_shdr7 = "RSP_shdr7";
static const int kNumHeadShaders = 8;
static char* const RSP_headShaderNames[kNumHeadShaders] = {
    (char*)RSP_shdr0, (char*)RSP_shdr1, (char*)RSP_shdr2, (char*)RSP_shdr3,
    (char*)RSP_shdr4, (char*)RSP_shdr5, (char*)RSP_shdr6, (char*)RSP_shdr7,
};

RSPTarget::RSPTarget()
{
    m_RSPLoaded = false;
    m_RSPActive = false;
    m_displayState = false;
    m_textButtonPressed = false;
    m_textPanelVisible = false;
    m_records = NULL;
    m_recordCount = 0;
    m_displayCount = 0;
    m_updateImmediately = false;
    m_updateCountDownTimer = 20.0f;
    m_dtAccumulation = 0.0f;
    m_socialHighlight = 8;
    m_getFtor = makeFunctor((CBFunctor1wRet<const char*, char*>*)NULL, *this, &RSPTarget::GetVariable);
    m_setFtor = makeFunctor((CBFunctor2<const char*, const char*>*)NULL, *this, &UIObjectBase::SetVariable);
    m_getlocFtor = makeFunctor((CBFunctor1wRet<const char*, unsigned short*>*)NULL, *this, &RSPTarget::GetLocalizable);
    m_updateFtor = makeFunctor((CBFunctor0*)NULL, *this, &RSPTarget::Update);
    m_drawFtor = makeFunctor((CBFunctor1<ERC*>*)NULL, *this, &UIObjectBase::Draw);
    m_className = "RSPTarget";
    UIObjectBaseInit();
    InstallUpdate(UIUpdateTable::eHighPriority);
    InstallGetVariableCommand(RSP_exists);
    InstallGetVariableCommand(RSP_hilite);
    InstallGetLocalizableCommand(RSP_rel0);
    InstallGetLocalizableCommand(RSP_rel1);
    InstallGetLocalizableCommand(RSP_rel2);
    InstallGetLocalizableCommand(RSP_rel3);
    InstallGetLocalizableCommand(RSP_rel4);
    InstallGetLocalizableCommand(RSP_rel5);
    InstallGetLocalizableCommand(RSP_rel6);
    InstallGetLocalizableCommand(RSP_rel7);
    InstallGetLocalizableCommand(RSP_pu0);
    InstallGetLocalizableCommand(RSP_pu1);
    InstallGetLocalizableCommand(RSP_pu2);
    InstallGetLocalizableCommand(RSP_pu3);
    InstallGetLocalizableCommand(RSP_pu4);
    InstallGetLocalizableCommand(RSP_pu5);
    InstallGetLocalizableCommand(RSP_pu6);
    InstallGetLocalizableCommand(RSP_pu7);
    for (int i = 0; i < kNumHeadShaders; i++)
    {
        Install2DObject(RSP_headShaderNames[i], kShader_empty, 0);
    }
    _globals.m_pUIScreenManager->LoadUIScreen(UIScreenID_RelationshipSidePanel);
}

RSPTarget::~RSPTarget()
{
    if (m_records)
    {
        SAFE_DELETE_ARR(m_records);
    }
    _globals.m_pUIScreenManager->UnloadUIScreen(UIScreenID_RelationshipSidePanel);
    UIObjectBaseClean();
}

char* RSPTarget::GetVariable(const char* szVar)
{
    char* retStr = (char*)SimsAptMalloc(0x20);
    retStr[0] = 0;
    if (strcmp(RSP_hilite, szVar) == 0)
    {
        Sprintf(retStr, "%d", m_socialHighlight);
    }
    else if (strcmp(RSP_exists, szVar) == 0)
    {
        m_RSPLoaded = true;
        strcpy(retStr, "loaded");
    }
    strlen(retStr);
    return retStr;
}

unsigned short* RSPTarget::GetLocalizable(const char* szVar)
{
    unsigned short* wideStr = (unsigned short*)SimsAptMalloc(4096 * sizeof(*wideStr));
    wideStr[0] = 0;
    if (strncmp("RSP_rel", szVar, 7) == 0)
    {
        int num = 0;
        char numStr[8];
        Sscanf(szVar, "RSP_rel%d", &num);
        if (m_records && num < m_displayCount)
        {
            Sprintf(numStr, "%d", m_records[num].relValue);
            UTF8ToUCS2(numStr, strlen(numStr) + 1, wideStr);
        }
        else
        {
            ewcscpy(wideStr, (const unsigned short*)L" ");
        }
    }
    else if (strncmp("RSP_pu", szVar, 6) == 0)
    {
        int num = 0;
        Sscanf(szVar, "RSP_pu%d", &num);
        if (m_records && num < m_displayCount)
        {
            RSPRecord* rec = &m_records[num];
            ewcscpy(wideStr, rec->firstName.c_str());
            ewcscat(wideStr, (const unsigned short*)L"_");
            ewcscat(wideStr, rec->lastName.c_str());
        }
        else
        {
            ewcscpy(wideStr, (const unsigned short*)L" ");
        }
    }
    ewcslen(wideStr);
    UIQDTarget::UIQDSubstitutionStrings(wideStr);
    ewcslen(wideStr);
    unsigned short* outString = (unsigned short*)SimsAptMalloc((ewcslen(wideStr) + 1) * sizeof(*outString));
    ewcscpy(outString, wideStr);
    SimsAptFreeFunc(wideStr);
    return outString;
}

void RSPTarget::Update()
{
    char pStr[8];
    if (m_RSPLoaded)
    {
        if (m_displayState && !m_RSPActive)
        {
            if (m_displayCount == 0)
            {
                RefreshRelationships();
            }
            Sprintf(pStr, "%d", m_displayCount);
            _gpAptViewer->NewCallFunction("rspShow", NULL, NULL, 3, pStr, "0", "0");
            m_RSPActive = true;
        }
        else if (!m_displayState && m_RSPActive)
        {
            _gpAptViewer->NewCallFunction("rspHide", NULL, NULL, 0);
            m_RSPActive = false;
        }
        if (m_textButtonPressed != m_textPanelVisible)
        {
            if (m_textButtonPressed)
            {
                _gpAptViewer->NewCallFunction("rspShowText", NULL, NULL, 0);
                m_textPanelVisible = true;
            }
            else
            {
                _gpAptViewer->NewCallFunction("rspHideText", NULL, NULL, 0);
                m_textPanelVisible = false;
            }
        }
        m_dtAccumulation += _dt;
        if (m_dtAccumulation > 12.0f / 30.0f)
        {
            m_dtAccumulation = 12.0f / 30.0f;
        }
    }
}

void RSPTarget::UpdateRelationshipSidePanel()
{
    char pStr[8];
    if (m_RSPActive && IsRelationshipSidePanelActive() && _globals._pSelectedSim && GetObjectModule() &&
        GetObjectModule()->IsSelectionSwitchingAllowed())
    {
        if (m_lastSelectedSim != _globals._pSelectedSim)
        {
            m_updateImmediately = true;
            m_lastSelectedSim = _globals._pSelectedSim;
        }
        if (m_updateCountDownTimer > 0.0f || m_updateImmediately)
        {
            m_updateCountDownTimer -= m_dtAccumulation;
            if (m_updateCountDownTimer <= 0.0f || m_updateImmediately)
            {
                m_updateImmediately = false;
                m_updateCountDownTimer = 10.0f;
                RefreshRelationships();
                Sprintf(pStr, "%d", m_displayCount);
                _gpAptViewer->NewCallFunction("rspRefresh", NULL, NULL, 1, pStr);
            }
        }
    }
}

void RSPTarget::ShowRelationshipSidePanel()
{
    m_displayState = true;
    m_updateImmediately = true;
    m_displayCount = 0;
}

bool RSPTarget::HideRelationshipSidePanel()
{
    bool ret = m_displayState;
    m_displayState = false;
    m_textButtonPressed = false;
    return ret;
}

bool RSPTarget::IsRelationshipSidePanelActive() { return m_RSPActive; }

void RSPTarget::SetTextButtonPressed(bool) { m_textButtonPressed = false; }

int sort_records_by_distance(const void* recordAsVoid1, const void* recordAsVoid2)
{
    int result;
    const RSPRecord* const record1 = (const RSPRecord*)recordAsVoid1;
    const RSPRecord* const record2 = (const RSPRecord*)recordAsVoid2;
    if (record1 == record2)
    {
        return 0;
    }
    bool r1InFamily = _globals._pSelectedSim->GetNeighbor()->GetFamily()->TestMember(record1->pNeighbor->GetGUID());
    bool r2InFamily = _globals._pSelectedSim->GetNeighbor()->GetFamily()->TestMember(record2->pNeighbor->GetGUID());
    unsigned char r1OnLot = record1->pNeighbor->GetPerson() != NULL;
    unsigned char r2OnLot = record2->pNeighbor->GetPerson() != NULL;
    if (r1OnLot && r2OnLot)
    {
        result = record1->distance - record2->distance;
    }
    else if (r1OnLot && !r2OnLot)
    {
        result = -1;
    }
    else if (r2OnLot && !r1OnLot)
    {
        result = 1;
    }
    else if (r1InFamily && !r2InFamily)
    {
        result = -1;
    }
    else if (r2InFamily && !r1InFamily)
    {
        result = 1;
    }
    else if (r1InFamily && r2InFamily)
    {
        result = record1->pNeighbor->GetID() - record2->pNeighbor->GetID();
    }
    else
    {
        result = ewcscmp(record1->firstName.c_str(), record2->firstName.c_str());
        if (result == 0)
        {
            result = ewcscmp(record1->lastName.c_str(), record2->lastName.c_str());
        }
    }
    return result;
}

int sort_records_by_relationship(const void* a, const void* b)
{
    if (a == b)
    {
        return 0;
    }
    return ((const RSPRecord*)b)->relValue - ((const RSPRecord*)a)->relValue;
}

void RSPTarget::RefreshRelationships()
{
    for (int i = 0; i < kNumHeadShaders; i++)
    {
        Install2DObject(RSP_headShaderNames[i], kShader_empty, 0);
    }
    m_recordCount = 0;
    cXPerson* pPerson = _globals._pSelectedSim;
    if (pPerson)
    {
        cXPerson* interactionPerson = pPerson->GetInteractionPerson();
        eastl::vector<Neighbor*, eastl::allocator> relList;
        HoodManager::GetRelatedPeople(0, pPerson, &relList);
        Neighborhood& hood = *GetNeighborhood();
        Neighbor* pSelf = hood.FindNeighborByGUID(pPerson->GetDef()->guid);
        int i;
        for (i = 0; i < (int)relList.size(); i++)
        {
            Neighbor* pNeighbor = relList[i];
            if (pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum))
            {
                m_recordCount++;
            }
        }
        m_displayCount = 0;
        SAFE_DELETE_ARR(m_records);
        if (m_recordCount)
        {
            m_records = new RSPRecord[m_recordCount];
            int n = 0;
            for (i = 0; i < (int)relList.size(); i++)
            {
                Neighbor* pNeighbor = relList[i];
                if (pNeighbor->GetNeighborPersonData(Neighbor::kNeighborDataFamilyNum))
                {
                    if (!pSelf->GetRelationship(pNeighbor, m_records[n].relValue))
                    {
                        m_records[n].relValue = 0;
                    }
                    m_records[n].guid = pNeighbor->GetGUID();
                    m_records[n].firstName = pNeighbor->GetSelector()->GetUserName();
                    m_records[n].lastName = pNeighbor->GetSelector()->GetUserLastName();
                    m_records[n].pNeighbor = pNeighbor;
                    m_records[n].bIsMarried = pSelf->IsMarriedTo(pNeighbor);
                    m_records[n].shader = NULL;
                    cXPerson* pPerson2 = pNeighbor->GetPerson();
                    if (pPerson2)
                    {
                        m_records[n].distance = pPerson2->GetLocation().SquareDist(pPerson->GetLocation());
                    }
                    n++;
                }
            }
            qsort(m_records, m_recordCount, sizeof(*m_records), sort_records_by_distance);
            m_displayCount = relList.size() <= kNumHeadShaders ? relList.size() : kNumHeadShaders;
            i = 0;
            do
            {
                if (!m_records[i].pNeighbor->GetPerson())
                {
                    m_displayCount = i;
                }
            } while (++i < m_displayCount);
            if (m_displayCount)
            {
                qsort(m_records, m_displayCount, sizeof(*m_records), sort_records_by_relationship);
                m_socialHighlight = 8;
                for (i = 0; i < m_displayCount; i++)
                {
                    RSPRecord* rec = &m_records[i];
                    ERShader* pShader = NULL;
                    rec->pNeighbor->GetSelector()->GetThumbnail(&pShader);
                    if (pShader)
                    {
                        Install2DObject(RSP_headShaderNames[i], pShader, 0);
                        pShader->DelRef();
                    }
                    if (interactionPerson && interactionPerson->GetNeighbor() == rec->pNeighbor)
                    {
                        m_socialHighlight = i;
                    }
                }
            }
        }
    }
}

void RSPTarget::RelationshipChangeOccured() { m_updateImmediately = true; }
