#include "target/game/gamedata.h"
#include "target/game/wrapper/wrapper.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/appmain.h"
#include <EASTL/map.h>
#include <EASTL/utility.h>
#include <EASTL/functional.h>
#include "common/engine/utility/qtimer.h"
#include "target/game/global.h"
#include "target/game/eorhouse.h"
#include "target/game/cheats.h"
#include "target/game/statemachine/gamestate.h"
#include "common/engine/utility/e_vibrate.h"
#include "common/engine/utility/e_ctrl.h"
#include "common/engine/manager/e_ctrlmanager.h"
#include "common/engine/graphics/e_rc.h"
#include "target/game/ui/core/uibase.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/planmanager.h"
#include "target/game/simulator/core/lotmanager.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/simulator/core/objectmodule.h"
#include "target/game/simulator/core/object.h"
#include "target/game/simulator/core/person.h"
#include "target/game/simulator/core/xprimitives.h"
#include "target/game/weather/weather_manager.h"
#include "target/game/cas/cassimdescription.h"
#include "target/game/hoodmanager.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/targets/ingtarget.h"
#include "target/game/statemachine/statemachineflow.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "common/engine/manager/e_shaderman.h"
#include "common/engine/manager/e_quickdataman.h"
#include "common/base/core/e_locstring.h"
#include "common/base/core/wcharutil.h"
#include "target/game/simulator/utility/bstring2.h"
#include "target/game/ui/targets/cas_archetype_target_enums.h"

#include "target/game/relationshiptable.h"
#include "target/game/assets/shaders.h"
#include "target/game/assets/movies.h"
#include "common/base/e_standard_macros.h"
#include "common/engine/graphics/e_window.h"
#include "common/engine/core/e_engine.h"
#if defined(EA_PLATFORM_REVOLUTION)
#include "common/engine/ngc/e_ngcengine.h"

static const unsigned short* s_NintendoLicenseText = (const unsigned short*)L"Licensed by Nintendo";
#endif

bool g_unlockFreePlay = false;
GameData _gd;
QTimer GameData::s_stageTimer;
QTimer GameData::s_frameTimer;
int GameData::s_iStage;
int GameData::s_iStageCntMax;
const float* GameData::s_pStageDelta;
float GameData::s_fScaleFactor;
float GameData::s_fWorstIterationTime;
int GameData::s_iWorstIterationStageStart;
int GameData::s_iWorstIterationStageEnd;
float GameData::s_fStageDelta[kMaxStages];
float GameData::s_fStageDeltaRecip[kMaxStages];
float GameData::s_fStageDeltaActual[kMaxStages];
float GameData::s_fStageTotal;
static const int kNoCtrlMessageBuffSize = 80;
int _nNoCtrlMessageLines;
static unsigned short _sNoCtrlMessageBuff[kNoCtrlMessageBuffSize];

GameData::GameData()
    : m_gameState(kGameState_Startup)
    , m_bDrawBlackOneFrame(false)
    , m_bWasCtrlOneUnplugged(false)
    , m_bWasCtrlTwoUnplugged(false)
#if defined(EA_PLATFORM_PS2)
    , m_bIgnoreSecondController(true)
#endif
    , m_pCharacterTarget(NULL)
    , m_pHUDTarget(NULL)
    , m_pH2DTarget(NULL)
    , m_pPAZTarget(NULL)
    , m_pPDSTarget(NULL)
    , m_pFamilyConstructData(NULL)
    , m_bAuthorModeSaveDuringTransitions(true)
    , m_bLoadDefaultNeighborhood(true)
    , m_bInLevel(false)
    , m_bInGamePlay(false)
    , m_bQuitGamePlay(false)
    , m_bInTransition(false)
    , m_bMUQuitBackToMainMenu(false)
    , m_bQuittingToMainMenu(false)
    , m_bFreePlayUnlocked(false)
    , m_bUpdateWalls(false)
    , m_pLiveMode(NULL)
    , m_bCenterOnSelected(false)
    , m_iCenterOnSelectedDelayFrames(0)
    , m_selectedFamily(0)
    , m_SimSwitcherLockout(false)
    , m_CraftingMode(kCraftingModeNone)
    , m_bAuthorMode(false)
    , m_bBuildBuyMode(false)
    , m_copyrightFlags(0)
    , m_copyrightAlpha(0.0f)
    , m_bCtrlDisableBits(0)
    , m_BuildBuyPlayer(-1)
{
}

GameData::~GameData() {}

void GameData::GamePlayShutdown() const
{
    _globals._pCurHouse = NULL;
    GetNeighborhood()->Unload();
}

void GameData::GamePlayReset()
{
    m_bAuthorMode = false;
    m_bBuildBuyMode = false;
    m_bLoadDefaultNeighborhood = false;
    _gd.m_bFreePlayUnlocked = false;
    m_player.Reset(0);
    m_memoryMeterWin.Init();
}

void GameData::LoadDefaultNeighborhood() const
{
    GetNghResFile()->CopyDefaultNghToCache(_app.GetNghName());
    GetNeighborhood()->Load(GetNghResFile());
    _gd.LoadPlayerFamilyThumbnails(true);
    PlanManager::GetInstance()->Reset();
    LotManager::Instance()->Reset();
    GetNeighborhood()->GetGoalAndUnlockData()->ClearGoalsAndUnlocks();
    GetNeighborhood()->fVars[Neighborhood::kNeighborhoodVarTutorialStage] = 0;
    GetNeighborhood()->fVars[Neighborhood::kNeighborhoodVarTutorialHouse] = 0;
    GetWeatherManager()->Reset();
    GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
}

void GameData::LoadSavedNeighborhood() const
{
    GetNeighborhood()->Load(GetNghResFile());
    _gd.LoadPlayerFamilyThumbnails(false);
    GetNeighborhood()->fVars[Neighborhood::kNeighborhoodVarTutorialStage] = 0;
}

void GameData::LoadPlayerFamilyThumbnails(bool bLoadFromDisk)
{
    for (Neighbor** n = GetNeighborhood()->fNeighbors.begin(); n != GetNeighborhood()->fNeighbors.end(); n++)
    {
        if (!*n || !(*n)->GetSelector())
        {
            continue;
        }

        Family* pFamily = (*n)->GetFamily();
        if (!pFamily || pFamily->GetNumber() < 1 || pFamily->GetNumber() > (int)NghResFile::GetNumModifiableFamilies())
        {
            continue;
        }

        ERShader* pShader = NULL;
        if (bLoadFromDisk)
        {
            int nGUID = (*n)->GetSelector()->GetGUID();
            const RelationshipTable* relTableRow = _globals.GetRelationshipTableRow(nGUID);
            if (relTableRow && relTableRow->smallHead)
            {
                pShader = _shaderman.AddRef(relTableRow->smallHead, NULL, 0);
                if (pShader)
                {
                    (*n)->GetSelector()->SetThumbnail(pShader);
                }
                SAFE_DEL_REF(pShader);
            }
        }

        (*n)->GetSelector()->GetThumbnail(&pShader);
        SAFE_DEL_REF(pShader);
    }
}

void GameData::UnloadPlayerFamilyThumbnails()
{
    for (Neighbor** n = GetNeighborhood()->fNeighbors.begin(); n != GetNeighborhood()->fNeighbors.end(); n++)
    {
        if (!*n || !(*n)->GetSelector())
        {
            continue;
        }

        Family* pFamily = (*n)->GetFamily();
        if (pFamily && pFamily->GetNumber() >= 1 && pFamily->GetNumber() <= (int)NghResFile::GetNumModifiableFamilies())
        {
            (*n)->GetSelector()->DestroyThumbnail();
        }
    }
}

void GameData::PrepareSimData(int neighborId, int nSlotIndex)
{
    Neighbor* neighbor;
    if (neighborId < 0)
    {
        int familyNum = _globals.m_playerFamilyNumber;
        if (familyNum == 0)
        {
            familyNum = 1;
        }

        Family* family = GetNeighborhood()->GetFamily(familyNum);
        const FamilyMember* member = family->GetIndexedMember(nSlotIndex);
        neighbor = GetNeighborhood()->FindNeighborByGUID(member->GetGUID());
    }
    else
    {
        neighbor = GetNeighborhood()->FindNeighborByID(neighborId);
    }

    if (!neighbor)
    {
        return;
    }

    m_pFamilyConstructData->m_simCustomData[nSlotIndex].SetNeighborID(neighbor->GetID());
    ENeighborhoodCustomChar& customChar = m_pFamilyConstructData->m_simCustomData[nSlotIndex];
    if (neighbor->GetSelector() && neighbor->GetSelector()->GetSimDescription())
    {
        CasSimDescription* pSimDesc = neighbor->GetSelector()->GetSimDescription();
        customChar.GetCustomSimDescription().ClearSim(pSimDesc->GetFlag(kCharacterFlagMale), false, true);
    }

    neighbor->SaveToCharacter(m_pFamilyConstructData->m_simCustomData[nSlotIndex]);
}

void GameData::ReplaceSimData(int neighborId, bool, int nSimNum, int nSlotIndex)
{
    Neighbor* neighbor;
    if (neighborId < 0)
    {
        int familyNum = _globals.m_playerFamilyNumber;
        if (familyNum == 0)
        {
            familyNum = 1;
        }

        Family* family = GetNeighborhood()->GetFamily(familyNum);
        const FamilyMember* member = family->GetIndexedMember(nSlotIndex);
        neighbor = GetNeighborhood()->FindNeighborByGUID(member->GetGUID());
    }
    else
    {
        neighbor = GetNeighborhood()->FindNeighborByID(neighborId);
    }

    neighbor->LoadFromCharacter(m_pFamilyConstructData->m_simCustomData[nSimNum]);
}

void GameData::PlayerEnterHouse()
{
    _globals._pCurHouse = NULL;
    int iHouseNum = 0;
    int selectedFamily = _gd.GetSelectedFamily();
    Family* p1Family = GetNeighborhood()->GetFamily(selectedFamily);
    if (p1Family)
    {
        Globs::TransitionType tt = _globals.GetTransitionType();
        if (tt == Globs::kTTDevMenu)
        {
            iHouseNum = _app.GetStartLot();
        }
        else
        {
            iHouseNum = p1Family->GetHouseNumber();
        }
    }

    if (iHouseNum < 1 || iHouseNum > (int)NghResFile::GetNumHouses())
    {
        iHouseNum = kLotFirstBeach;
    }

    _globals.m_StoryModeMoveIntoHouseNum = iHouseNum;
    GetNeighborhood()->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarMoveIntoHouseNum, iHouseNum);

    int neighborid = 0;
    if (_globals.GetTransitionType() == Globs::kTTViaMap)
    {
        neighborid = _globals.GetTransitioningNeighborID();
    }
    else
    {
        Player* pPlayer = _gd.GetPlayer();
        if (pPlayer)
        {
            Neighbor* pNeighbor = pPlayer->GetPrimaryNeighbor();
            if (pNeighbor)
            {
                neighborid = pNeighbor->GetID();
            }
        }
    }

    _gd.SetInitialSimSelection(neighborid);
    _globals.m_bStoryModeStart = true;
}

void GameData::SetInitialSimSelectionFromSimulator()
{
    signed short nSelectedSimInstanceID = GetSimulator()->GetGlobal(cSimulator::kSimGlobalSelectedSimID);
    cXObject* pObject = GetObjectModule()->GetObjectFromID(nSelectedSimInstanceID);
    if (pObject && pObject->IsPerson())
    {
        SetInitialSimSelection(pObject->GetPerson()->GetNeighborID());
    }
}

void GameData::PrepCreateAFamilyData(int iFamilyNum)
{
    m_iFamilyNum = iFamilyNum;
    if (iFamilyNum <= 0)
    {
        return;
    }

    Family* family = GetNeighborhood()->GetFamily(iFamilyNum);
    if (!family)
    {
        return;
    }

    if (m_pFamilyConstructData->m_pFamilyName)
    {
        family->GetName(m_pFamilyConstructData->m_pFamilyName);
    }

    int i;
    for (i = 0; i < (int)NghResFile::GetNumSimsPerFamily(); i++)
    {
        m_pFamilyConstructData->m_simCustomData[i].SetSimInSlot(false);
        m_pFamilyConstructData->m_simCustomData[i].SetGUID(0);
        m_pFamilyConstructData->m_simCustomData[i].SetNeighborID(0);
        CasSimDescription& simDesc = m_pFamilyConstructData->m_simCustomData[i].GetCustomSimDescription();
        simDesc.ClearSim(simDesc.GetFlag(kCharacterFlagMale), false, true);
    }

    int nNumFamilyMembers = family->CountMembers();
    for (i = 0; i < nNumFamilyMembers; i++)
    {
        Neighbor* neighbor;
        ENeighborhoodCustomChar& simCustomData = m_pFamilyConstructData->m_simCustomData[i];
        simCustomData.SetSimInSlot(true);
        simCustomData.SetGUID(family->GetIndexedMember(i)->GetGUID());
        neighbor = GetNeighborhood()->FindNeighborByGUID(family->GetIndexedMember(i)->GetGUID());
        simCustomData.SetNeighborID(neighbor->GetID());

        ObjSelector* pObjSel = GetNeighborhood()->GetNeighborSelector(neighbor->GetID());
        CasSimDescription& simDesc = simCustomData.GetCustomSimDescription();
        if (pObjSel->GetSimDescription())
        {
            simDesc.CopyFrom(*pObjSel->GetSimDescription());
        }

        simCustomData.CopyFromNeighborData(neighbor, Neighbor::kNeighborDataAspiration, Neighbor::kNeighborDataActive);
        simCustomData.CopyFromNeighborData(neighbor, Neighbor::kNeighborDataPlayful, Neighbor::kNeighborDataNeat);
        simCustomData.CopyFromNeighborData(neighbor, Neighbor::kNeighborDataCleaningSkill,
                                           Neighbor::kNeighborDataLogicSkill);
        simCustomData.CopyFromNeighborData(neighbor, Neighbor::kNeighborDataJobID, Neighbor::kNeighborDataUnknown35);
        simCustomData.CopyFromNeighborData(neighbor, Neighbor::kNeighborDataArchetype,
                                           Neighbor::kNeighborDataArchetype);

        BString2 S(pObjSel->GetUserName());
        ewcsncpy(simDesc.m_firstName, S.c_str(), CasSimDescription::kMaxNameLength);
        simDesc.m_firstName[CasSimDescription::kMaxNameLength - 1] = 0;
        BString2 famName(pObjSel->GetUserLastName());
        ewcsncpy(simDesc.m_lastName, famName.c_str(), CasSimDescription::kMaxNameLength);
        simDesc.m_lastName[CasSimDescription::kMaxNameLength - 1] = 0;
    }
}

static const int kArchetypeSkillPoints = 300;
static const int kArchetypeSharedSkillPoints = 200;

int GameData::CreateAFamilyAddFamilyMember(Family* family, bool bIsPet) const
{
    Neighbor* neighbor = NULL;
    GetNeighborhood()->AddNewCharacter(&neighbor, bIsPet);
    GetNeighborhood()->AddToFamily(neighbor, family);
    neighbor->SetNeighborPersonData(Neighbor::kNeighborDataAge, Neighbor::kDefaultAge);
    return neighbor->GetGUID();
}

bool GameData::StoreCreateAFamilyDataNewGame(int nPrimarySimIndex)
{
    int nStartingLots[kMaxSimsPerFamily] = { kLotFirstBeach, kLotWestBeach,         kLotWestRiverPlains,
                                             kLotEastBeach,  kLotSouthVolcanoBeach, kLotSouthVolcanoBeach };
    eastl::vector<ENeighborhoodCustomChar*> sims;
    if (nPrimarySimIndex < kMaxSimsPerFamily && m_pFamilyConstructData->m_simCustomData[nPrimarySimIndex].IsSimInSlot())
    {
        sims.push_back(&m_pFamilyConstructData->m_simCustomData[nPrimarySimIndex]);
    }

    for (int i = 0; i < kMaxSimsPerFamily; i++)
    {
        if (m_pFamilyConstructData->m_simCustomData[i].IsSimInSlot() && i != nPrimarySimIndex)
        {
            sims.push_back(&m_pFamilyConstructData->m_simCustomData[i]);
        }
    }

    int nCurrentFamilyNumber = 1;
    ENeighborhoodCustomChar** iter;
    Neighborhood* pNeighborhood = GetNeighborhood();
    ENeighborhoodCustomChar* pPrevSimCustomData = NULL;
    int nIndex = 0;
    bool bPreviousFamilyWasDeleted = false;

    for (iter = sims.begin(); iter != sims.end(); iter++)
    {
        ENeighborhoodCustomChar* pSimCustomData = *iter;
        Neighbor* pNeighbor;
        pSimCustomData->SetFamily(pNeighborhood->GetFamily(nCurrentFamilyNumber));
        if (!pSimCustomData->GetFamily())
        {
            pSimCustomData->SetFamily(GetNeighborhood()->MakeNewFreePlayFamily(nCurrentFamilyNumber));
        }
        else if (!pPrevSimCustomData ||
                 pPrevSimCustomData->GetFamily()->GetNumber() != pSimCustomData->GetFamily()->GetNumber())
        {
            pSimCustomData->GetFamily()->RemoveFamilyFromLot();
            pSimCustomData->GetFamily()->ClearFamily();
            pSimCustomData->GetFamily()->RemoveAllMembers();
            bPreviousFamilyWasDeleted = true;
        }

        if (!pSimCustomData->GetFamily())
        {
            return false;
        }

        pSimCustomData->SetStartingLot(nStartingLots[nIndex]);
        pSimCustomData->GetFamily()->SetName(m_pFamilyConstructData->m_pFamilyName);

        if (pSimCustomData->IsNewSimInSlot() || bPreviousFamilyWasDeleted)
        {
            if (pSimCustomData->GetGUID())
            {
                pNeighbor = pNeighborhood->FindNeighborByGUID(pSimCustomData->GetGUID());
                if (pNeighbor)
                {
                    pNeighborhood->RemoveFromFamily(pNeighbor, false);
                    pNeighborhood->DeleteCharacter(pNeighbor);
                }
            }

            for (int i = Neighbor::kNeighborDataCleaningSkill; i <= Neighbor::kNeighborDataLogicSkill; i++)
            {
                pSimCustomData->SetNeighborData(i, 0);
            }

            for (int i = Neighbor::kNeighborDataJobID; i <= Neighbor::kNeighborDataUnknown35; i++)
            {
                pSimCustomData->SetNeighborData(i, 0);
            }

            Sim::eArchetype archetype = (Sim::eArchetype)pSimCustomData->GetCustomSimDescription().Archetype();
            switch (archetype)
            {
                case Sim::kCHARACTER_ARCHETYPE_RANGER:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataPhysicalSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_TEACHER:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataLogicSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_MECHANIC:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataRepairSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_EXECUTIVE:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataSocialSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_CHEF:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataCookingSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_MUSICIAN:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataCreativitySkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_DOCTOR:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataRepairSkill, kArchetypeSharedSkillPoints);
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataLogicSkill, kArchetypeSharedSkillPoints);
                    break;
            }

            pSimCustomData->SetGUID(CreateAFamilyAddFamilyMember(pSimCustomData->GetFamily(), false));
        }

        pNeighbor = GetNeighborhood()->FindNeighborByGUID(pSimCustomData->GetGUID());
        if (!pNeighbor)
        {
            continue;
        }

        pSimCustomData->SetNeighborID(pNeighbor->GetID());
        ObjSelector* pObjSel = pNeighbor->GetSelector();
        if (!pObjSel)
        {
            continue;
        }

        pObjSel->SetThumbnail(pSimCustomData->GetThumbnailTexture());
        CasSimDescription& srcSimDesc = pSimCustomData->GetCustomSimDescription();
        srcSimDesc.m_nThumbnailIndex = nIndex;

        Family* pFamily = pSimCustomData->GetFamily();
        InventoryItems* pInventory = pFamily->GetInventory();
        srcSimDesc.CreateWornClothingItemsInInventory(pInventory, pNeighbor->GetID(), nIndex ? 1 : 0);
        SaveSimDescriptionToNeighbor(pNeighbor, srcSimDesc);

        bool bIsMale = srcSimDesc.GetFlag(kCharacterFlagMale);
        pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataGender, bIsMale ? 0 : 1);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataAspiration, Neighbor::kNeighborDataActive);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataPlayful, Neighbor::kNeighborDataNeat);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataCleaningSkill,
                                           Neighbor::kNeighborDataLogicSkill);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataJobID, Neighbor::kNeighborDataUnknown35);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataArchetype,
                                           Neighbor::kNeighborDataArchetype);
        pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataHomeLot, pSimCustomData->GetStartingLot());
        pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataZodiacSign,
                                         ComputeZodiacSign(pNeighbor->GetNeighborPersonDataArray()));

        BString2 S(srcSimDesc.m_firstName);
        pObjSel->SetUserName(S);
        BString2 famName(srcSimDesc.m_lastName);
        pObjSel->SetUserLastName(famName);
        pNeighbor->SetPersonDataVersion(Neighbor::GetLatestPersDataVersion());

        int iHouseNum = pSimCustomData->GetStartingLot();
        if (iHouseNum == _app.GetStartLot())
        {
            pNeighborhood->SetNeighborhoodVar(Neighborhood::kNeighborhoodVarPlayer1NeighborID, pNeighbor->GetID());
            pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataTransitionLot, iHouseNum);
        }
        else if (_globals.GetTransitionType() == Globs::kTTDevMenu)
        {
            iHouseNum = _app.GetStartLot();
        }

        pNeighborhood->MoveIn(pFamily, iHouseNum, true);

        nIndex++;
        pPrevSimCustomData = pSimCustomData;
        if (nIndex < kMaxSimsPerFamily && nStartingLots[nIndex] != nStartingLots[nIndex - 1])
        {
            nCurrentFamilyNumber++;
        }
    }

    if (sims[0])
    {
        ENeighborhoodCustomChar* pSimCustomData = sims[0];
        Neighbor* pNeighbor = GetNeighborhood()->FindNeighborByGUID(pSimCustomData->GetGUID());
        if (pNeighbor)
        {
            pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataHomeLot, 0);
        }
    }

    GetSimulator()->SetGlobal(cSimulator::kSimGlobalFamilyNum, kPlayerFamilyNumber);
    return true;
}

bool GameData::StoreCreateAFamilyDataExistingGame()
{
    Family* pFamily = GetNeighborhood()->GetFamily(m_iFamilyNum);
    if (!pFamily)
    {
        return false;
    }

    pFamily->SetName(m_pFamilyConstructData->m_pFamilyName);

    bool found;
    int GUID = 0; // POTENTIAL RETAIL BUG: shadowed below, stays 0
    eastl::vector<Neighbor*> deletelist;
    int nNumFamilyMembers = pFamily->CountMembers();
    for (int i = 0; i < nNumFamilyMembers; i++)
    {
        found = false;
        for (unsigned int j = 0; j < NghResFile::GetNumSimsPerFamily(); j++)
        {
            int GUID = pFamily->GetIndexedMember(i)->GetGUID();
            if (m_pFamilyConstructData->m_simCustomData[j].IsSimInSlot() &&
                m_pFamilyConstructData->m_simCustomData[j].GetGUID() == GUID)
            {
                found = true;
            }
        }

        if (!found)
        {
            deletelist.push_back(GetNeighborhood()->FindNeighborByGUID(GUID));
        }
    }

    if (deletelist.size() != 0)
    {
        for (Neighbor** iter = deletelist.begin(); iter != deletelist.end(); iter++)
        {
            GetNeighborhood()->RemoveFromFamily(*iter, false);
            GetNeighborhood()->DeleteCharacter(*iter);
        }

        deletelist.clear();
    }

    for (int i = 0; i < kMaxSimsPerFamily; i++)
    {
        ENeighborhoodCustomChar* pSimCustomData = &m_pFamilyConstructData->m_simCustomData[i];
        Neighbor* pNeighbor;
        if (!pSimCustomData->IsSimInSlot())
        {
            continue;
        }

        if (pSimCustomData->IsNewSimInSlot())
        {
            if (pSimCustomData->GetGUID())
            {
                pNeighbor = GetNeighborhood()->FindNeighborByGUID(pSimCustomData->GetGUID());
                if (!pNeighbor)
                {
                    continue;
                }

                GetNeighborhood()->RemoveFromFamily(pNeighbor, false);
                GetNeighborhood()->DeleteCharacter(pNeighbor);
            }

            for (int i = Neighbor::kNeighborDataCleaningSkill; i <= Neighbor::kNeighborDataLogicSkill; i++)
            {
                pSimCustomData->SetNeighborData(i, 0);
            }

            for (int i = Neighbor::kNeighborDataJobID; i <= Neighbor::kNeighborDataUnknown35; i++)
            {
                pSimCustomData->SetNeighborData(i, 0);
            }

            Sim::eArchetype archetype = (Sim::eArchetype)pSimCustomData->GetCustomSimDescription().Archetype();
            switch (archetype)
            {
                case Sim::kCHARACTER_ARCHETYPE_RANGER:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataPhysicalSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_TEACHER:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataLogicSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_MECHANIC:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataRepairSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_EXECUTIVE:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataSocialSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_CHEF:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataCookingSkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_MUSICIAN:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataCreativitySkill, kArchetypeSkillPoints);
                    break;
                case Sim::kCHARACTER_ARCHETYPE_DOCTOR:
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataRepairSkill, kArchetypeSharedSkillPoints);
                    pSimCustomData->SetNeighborData(Neighbor::kNeighborDataLogicSkill, kArchetypeSharedSkillPoints);
                    break;
            }

            pSimCustomData->SetGUID(CreateAFamilyAddFamilyMember(pSimCustomData->GetFamily(), false));
        }

        pNeighbor = GetNeighborhood()->FindNeighborByGUID(pSimCustomData->GetGUID());
        if (!pNeighbor)
        {
            continue;
        }

        pSimCustomData->SetNeighborID(pNeighbor->GetID());
        ObjSelector* pObjSel = pNeighbor->GetSelector();
        if (!pObjSel)
        {
            continue;
        }

        pObjSel->SetThumbnail(pSimCustomData->GetThumbnailTexture());
        CasSimDescription& srcSimDesc = pSimCustomData->GetCustomSimDescription();
        SaveSimDescriptionToNeighbor(pNeighbor, srcSimDesc);

        bool bIsMale = srcSimDesc.GetFlag(kCharacterFlagMale);
        pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataGender, bIsMale ? 0 : 1);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataAspiration, Neighbor::kNeighborDataActive);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataPlayful, Neighbor::kNeighborDataNeat);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataCleaningSkill,
                                           Neighbor::kNeighborDataLogicSkill);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataJobID, Neighbor::kNeighborDataUnknown35);
        pSimCustomData->CopyToNeighborData(pNeighbor, Neighbor::kNeighborDataArchetype,
                                           Neighbor::kNeighborDataArchetype);
        pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataZodiacSign,
                                         ComputeZodiacSign(pNeighbor->GetNeighborPersonDataArray()));

        BString2 S(srcSimDesc.m_firstName);
        pObjSel->SetUserName(S);
        BString2 famName(srcSimDesc.m_lastName);
        pObjSel->SetUserLastName(famName);
        pNeighbor->SetPersonDataVersion(Neighbor::GetLatestPersDataVersion());
    }

    return true;
}

bool GameData::SaveSimDescriptionToNeighbor(Neighbor* pNeighbor, CasSimDescription& srcSimDesc)
{
    bool bReturnVal = true;
    ObjSelector* pObjSel = pNeighbor->GetSelector();
    if (!pObjSel)
    {
        return false;
    }

    CasSimDescription* pDestSimDesc = pObjSel->GetSimDescription();
    if (pDestSimDesc)
    {
        pDestSimDesc->CopyFrom(srcSimDesc);
    }
    else
    {
        pObjSel->SetSimDescription(new CasSimDescription(srcSimDesc));
        bReturnVal = false;
    }

    if (pDestSimDesc)
    {
        pNeighbor->SetSimType(pDestSimDesc->GetSimType());
    }

    return bReturnVal;
}

bool GameData::SaveCreateAFamily(bool bNewGame, int nPrimarySimIndex)
{
    if (bNewGame && nPrimarySimIndex < (int)NghResFile::GetNumSimsPerFamily() &&
        !m_pFamilyConstructData->m_simCustomData[nPrimarySimIndex].IsSimInSlot())
    {
        return false;
    }

    bool bFound = false;
    for (unsigned int i = 0; i < NghResFile::GetNumSimsPerFamily(); i++)
    {
        if (m_pFamilyConstructData->m_simCustomData[i].IsSimInSlot())
        {
            bFound = true;
            break;
        }
    }

    if (bFound)
    {
        if (bNewGame)
        {
            return StoreCreateAFamilyDataNewGame(nPrimarySimIndex);
        }
        else
        {
            return StoreCreateAFamilyDataExistingGame();
        }
    }

    return true;
}

bool GameData::SystemPreUpdate()
{
    if (_globals.m_pVibrate != NULL)
    {
        E_ASSERT(_globals.m_pVibrate->IsControllerReady(0));
        E_ASSERT(_globals.m_pVibrate->IsControllerReady(1));
    }

    m_bDrawBlackOneFrame = false;

#if defined(EA_PLATFORM_REVOLUTION)
    signed char i;
    if (_pCtrlMan->GetPlayerMapped())
    {
        if ((_pCtrlMan->GetController(_pCtrlMan->GetPlayerControllerIndex())->GetStatus() &
             EController::kStatusConnectedMask) != EController::kStatusConnectedMask)
        {
            m_bWasCtrlOneUnplugged = true;
        }

        if (m_bWasCtrlOneUnplugged)
        {
            bool bContinue = true;
            for (i = 0; i < _pCtrlMan->GetControllerCount() && bContinue; i++)
            {
                EController* pCtrl = _pCtrlMan->GetController(i);
                if (!pCtrl->IsInUse())
                {
                    continue;
                }

                bContinue = false;
                m_bWasCtrlOneUnplugged = false;
                int prevMapping = _pCtrlMan->GetPlayerControllerIndex();
                _pCtrlMan->SwapPlayerControls(prevMapping, i);
            }
        }
    }
    else
    {
        m_bWasCtrlOneUnplugged = false;
    }

    m_bWasCtrlTwoUnplugged = false;

    int status = ENgcEngine::NgcDvdGetDriveStatus();
    switch (status)
    {
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            return false;
    }

    if (_globals.m_pCheats != NULL)
    {
        _globals.m_pCheats->Update();
    }
    return true;
#else
    bool bConnected = _pCtrlMan->GetPlayerMapped() ?
                          (_pCtrlMan->GetController(0)->GetStatus() & EController::kStatusConnectedMask) ==
                              EController::kStatusConnectedMask :
                          true;
    if (m_bWasCtrlOneUnplugged && bConnected)
    {
        if (_globals.m_pVibrate != NULL)
        {
            _globals.m_pVibrate->Disable();
            _globals.m_pVibrate->Enable();
        }

        _gpAptViewer->AllowControllerReading(true);
    }

    m_bWasCtrlOneUnplugged = !bConnected;

    if (bConnected || HasCtrlDisableBits())
    {
        return true;
    }

    _gpAptViewer->AllowControllerReading(false);
    return false;
#endif
}

float GameData::GetEighteen() { return 18.0f; }

static const float kNoCtrlFontSize = 18.0f;

static void DrawNoCtrlMessage(ERC* prc, const unsigned short* szMessage)
{
    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(63.0f / 128.0f, 75.0f / 128.0f, 123.0f / 128.0f, 0.99f), 0.0f);

    ERFont* pFont = _globals.m_pFont;
    EVec2 vBorder(0.01f);
    pFont->SetSize(kNoCtrlFontSize, 1.0f, true);
    pFont->Select(prc);

    EVec2 vPos(0.5f, 0.25f);
    float startX = vPos.x;
    float lineSpacing = pFont->GetLineSpacing(NULL, true);
    EVec2 vTL(UIObjectBase::SAFE_LEFT, UIObjectBase::SAFE_TOP);
    EVec2 vBR(UIObjectBase::SAFE_RIGHT, UIObjectBase::SAFE_BOTTOM);
    float maxWidth = vBR.x - vTL.x - vBorder.x * 12.0f;

    const unsigned short* pText = szMessage;
    while (*pText)
    {
        memset(_sNoCtrlMessageBuff, 0, sizeof(_sNoCtrlMessageBuff));
        int length = 0;
        unsigned short* pDest = _sNoCtrlMessageBuff;
        bool bLineDone = false;
        int lastSpace = 0;

        while (*pText && !bLineDone)
        {
            *pDest = *pText;
            if (*pText == L'\n')
            {
                pText++;
                bLineDone = true;
            }
            else
            {
                if (IsSpaceW(*pText))
                {
                    lastSpace = length;
                }

                if (pFont->GetStringSize(_sNoCtrlMessageBuff, NULL, true).x > maxWidth)
                {
                    int overhang = length - lastSpace;
                    bLineDone = true;
                    if (overhang != 0)
                    {
                        if (length == overhang)
                        {
                            overhang = 0;
                            pText--;
                        }

                        length -= overhang;
                        pText -= overhang;
                        _sNoCtrlMessageBuff[length] = 0;
                    }
                    else
                    {
                        _sNoCtrlMessageBuff[length] = 0;
                    }

                    length--;
                }

                length++;
                pDest++;
                pText++;
                if (length >= kNoCtrlMessageBuffSize - 2)
                {
                    break;
                }
            }
        }

        if (bLineDone || _sNoCtrlMessageBuff[0])
        {
            _sNoCtrlMessageBuff[length] = 0;
            pFont->SetColor(_WHITE);
            pFont->DrawDs(prc, _sNoCtrlMessageBuff, vPos, E_FAX_CENTER, E_FAY_TOP, &vPos, 2.0f, 1.0f, true);

            vPos.x = startX;
            vPos.y += lineSpacing;
        }
    }
}

bool GameData::SystemPreDraw(ERC* prc)
{
#if defined(EA_PLATFORM_PS2)
    bool bConnected = _pCtrlMan->GetPlayerMapped() ?
                          (_pCtrlMan->GetController(0)->GetStatus() & EController::kStatusConnectedMask) ==
                              EController::kStatusConnectedMask :
                          true;

    if (bConnected || HasCtrlDisableBits())
    {
        if (m_bDrawBlackOneFrame)
        {
            _app.m_pFullWindow->Select(prc);
            if (_globals.m_pBlackShader != NULL)
            {
                _globals.m_pBlackShader->Select(prc, 0);
                prc->Rect(EVec2(0.0f), EVec2(1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f), 0.0f);
                _pGfx->Flush();
                return false;
            }
        }

        if (!_gd.m_bPreDrawStatus)
        {
            if (Globs::pSound != NULL)
            {
                Globs::pSound->ResumeSounds();
            }
            if (_pActualAudio != NULL)
            {
                _pActualAudio->ResumeMusic();
            }
        }

        return true;
    }

    if (_app.IsMoviePlaying())
    {
        return false;
    }

    if (_globals.m_pVibrate != NULL)
    {
        _globals.m_pVibrate->StopAllVibration();
    }

    _app.m_pFullWindow->Select(prc);
    DrawNoCtrlMessage(prc, _globals.GetNewUIString("ctrl_0_pulled_ps2", NULL));

    if (_gd.m_bPreDrawStatus)
    {
        if (Globs::pSound != NULL)
        {
            Globs::pSound->PauseSounds();
        }
        if (_pActualAudio != NULL)
        {
            _pActualAudio->PauseMusic();
        }
    }

    return false;
#elif defined(EA_PLATFORM_REVOLUTION)
    int status = ENgcEngine::NgcDvdGetDriveStatus();
    switch (status)
    {
        default:
            return true;
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            return false;
    }
#else
    return true;
#endif
}

void GameData::SystemPostDraw(ERC* prc) const
{
    if (!_globals.Cheats.m_debugDisplayTextBoundaries)
    {
        return;
    }
    if (_globals.m_pWhiteShader == NULL)
    {
        return;
    }

    _globals.m_pWhiteShader->Select(prc, 0);
    prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, UIObjectBase::SAFE_TOP), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
    prc->Rect(EVec2(0.0f, UIObjectBase::SAFE_BOTTOM), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
              EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
    prc->Rect(EVec2(0.0f, UIObjectBase::SAFE_TOP), EVec2(UIObjectBase::SAFE_LEFT, UIObjectBase::SAFE_BOTTOM),
              EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
    prc->Rect(EVec2(UIObjectBase::SAFE_RIGHT, UIObjectBase::SAFE_TOP), EVec2(1.0f, UIObjectBase::SAFE_BOTTOM),
              EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f), EVec4(1.0f, 0.0f, 0.0f, 0.33f), 0.0f);
}

bool GameData::HasCtrlDisableBits() const { return m_bCtrlDisableBits != 0; }

void GameData::SetCtrlDisableBit(int bit) { m_bCtrlDisableBits |= 1 << bit; }

void GameData::ClearCtrlDisableBit(int bit) { m_bCtrlDisableBits &= ~(1 << bit); }

void GameData::GotoLiveMode() const
{
    _gd.m_bInGamePlay = false;
    _app.m_pGameStateMan->SetState(EGameStateId(EGameStateId::kLiveMode));
}

static const float kSlowFrameTime = 1.0f / 30.0f;
static const float kCopyrightFadeInSpeed = 2.0f;
static const float kCopyrightFontSize = 12.0f;

#if defined(EA_PLATFORM_REVOLUTION)
static const float kCopyrightTextY = 0.825f;
static const float kLicenseTextY = 0.875f;
#else
static const float kCopyrightTextY = 0.875f;
#endif

bool GameData::CopyrightUpdate(float fDeltaTime)
{
    bool bDone = false;
    if (m_copyrightFlags & kCopyrightFadingMask)
    {
        float fAlpha = m_copyrightAlpha;
        if (fDeltaTime > kSlowFrameTime)
        {
            fDeltaTime = kSlowFrameTime;
        }

        if (m_copyrightFlags & kCopyrightFlagFadeIn)
        {
            fDeltaTime *= kCopyrightFadeInSpeed;
            fAlpha += fDeltaTime;
            if (fAlpha >= 1.0f)
            {
                bDone = true;
                m_copyrightFlags &= ~kCopyrightFlagFadeIn;
                m_copyrightFlags |= kCopyrightFlagFadedIn;
                m_copyrightTimer.Reset();
                fAlpha = 1.0f;
            }
        }
        else if (m_copyrightFlags & kCopyrightFlagFadeOut)
        {
            fAlpha -= fDeltaTime;
            if (fAlpha < 0.0f)
            {
                fAlpha = 0.0f;
                bDone = true;
                m_copyrightFlags &= ~kCopyrightFlagFadeOut;
                m_copyrightFlags |= kCopyrightFlagFadedOut;
            }
        }

        m_copyrightAlpha = fAlpha;
    }

    return bDone;
}

void GameData::CopyrightDraw(ERC* prc)
{
    if (m_copyrightAlpha > 0.0f)
    {
        ERFont* pFont = _globals.m_pFont;
        if (!pFont)
        {
            return;
        }

        pFont->SetColor(_WHITE);
        pFont->SetSize(kCopyrightFontSize, 1.0f, true);
        pFont->Select(prc);
        pFont->DrawDs(prc, _globals.GetNewUIString("copyright_string", NULL), EVec2(0.5f, kCopyrightTextY),
                      E_FAX_CENTER, E_FAY_TOP, NULL, 1.0f, m_copyrightAlpha, true);
#if defined(EA_PLATFORM_REVOLUTION)
        pFont->DrawDs(prc, s_NintendoLicenseText, EVec2(0.5f, kLicenseTextY), E_FAX_CENTER, E_FAY_TOP, NULL, 1.0f,
                      m_copyrightAlpha, true);
#endif
    }
}

void GameData::DrawFade(ERC* prc, float fAlpha) const
{
    if (fAlpha > 0.0f)
    {
        _globals.m_pWhiteShader->Select(prc, 0);
        prc->Rect(EVec2(0.0f, 0.0f), EVec2(1.0f, 1.0f), EVec2(0.0f, 1.0f), EVec2(1.0f, 0.0f),
                  EVec4(0.0f, 0.0f, 0.0f, fAlpha), 0.0f);
    }
}

unsigned int GameData::GetLocalizedSims2Logo() const
{
    switch (_quickdataman.GetCurrentLanguage())
    {
        case kLanguageDutch:
            return kShader_s2cpets_logo_dut;
        case kLanguageFrench:
            return kShader_s2cpets_logo_fre;
        case kLanguageGerman:
            return kShader_s2cpets_logo_ger;
        case kLanguageSpanish:
            return kShader_s2cpets_logo_spa;
        case kLanguageFinnish:
            return kShader_s2cpets_logo_fin;
        case kLanguageNorwegian:
            return kShader_s2cpets_logo_nor;
        case kLanguagePolish:
            return kShader_s2cpets_logo_pol;
        case kLanguageSwedish:
            return kShader_s2cpets_logo_swe;
        case kLanguagePortuguese:
            return kShader_s2cpets_logo_por;
        case kLanguageItalian:
            return kShader_s2cpets_logo_ita;
        case kLanguageDefault:
        case kLanguageEnglish:
        case kLanguageGreek:
        default:
            return kShader_s2cpets_logo_eng;
    }
}

unsigned int GameData::GetLocalizedEAMovie() const
{
    switch (_quickdataman.GetCurrentLanguage())
    {
        case kLanguageFrench:
            return kMovie_ea_games_fr;
        case kLanguageGerman:
            return kMovie_ea_games_pal;
        case kLanguageItalian:
            return kMovie_ea_games_it;
        case kLanguageSpanish:
            return kMovie_ea_games_sp;
        case kLanguageDutch:
            return kMovie_ea_games_du;
        case kLanguageFinnish:
            return kMovie_ea_games_fi;
        case kLanguageDanish:
            return kMovie_ea_games_da;
        case kLanguageSwedish:
            return kMovie_ea_games_sw;
        case kLanguageNorwegian:
            return kMovie_ea_games_no;
        case kLanguagePolish:
            return kMovie_ea_games_pal;
        case kLanguagePortuguese:
            return kMovie_ea_games_pal;
        case kLanguageGreek:
            return kMovie_ea_games_pal;
        case kLanguageDefault:
        case kLanguageEnglish:
        default:
            if (_iVideoMode == E_VIDEO_MODE_PAL)
            {
                return kMovie_ea_games_pal;
            }
            return kMovie_ea_games;
    }
}

unsigned int GameData::GetIntroMovie() const
{
    if (_iVideoMode == E_VIDEO_MODE_PAL)
    {
        return kMovie_s2c_intro_pal;
    }
    return kMovie_s2c_intro;
}

unsigned int GameData::GetAttractMovie() const
{
    if (_iVideoMode == E_VIDEO_MODE_PAL)
    {
        return kMovie_s2c_attract_pal;
    }
    return kMovie_s2c_attract;
}

void GameData::SetBlackGraphicsBackgroundColor() const { _pGfx->SetBackgroundColor(EVec3(0.0f), 0xff, true); }

void GameData::SetUglyGraphicsBackgroundColor() const { _pGfx->SetBackgroundColor(EVec3(0.0f), 0xff, true); }

void GameData::UseConfigOptions() const { _globals.UseOptionsScreenAdjustXY(); }

void GameData::StageInitTiming(const float* pStageDelta, int iStageCnt) const
{
    if (iStageCnt > kMaxStages)
    {
        iStageCnt = kMaxStages;
    }

    s_iStage = 0;
    s_iStageCntMax = iStageCnt;
    s_pStageDelta = pStageDelta;
    s_fWorstIterationTime = 0.0f;
    s_iWorstIterationStageStart = -1;
    s_iWorstIterationStageEnd = -1;
    s_fStageTotal = 0.0f;

    float fScaleFactor = 1.0f;
    s_fScaleFactor = fScaleFactor;
    if (pStageDelta)
    {
        for (int i = 0; i < iStageCnt; i++)
        {
            s_fStageTotal += pStageDelta[i] * fScaleFactor;
        }
    }

    float fTotalRecip;
    if (s_fStageTotal != 0.0f)
    {
        fTotalRecip = 1.0f / s_fStageTotal;
    }
    else
    {
        fTotalRecip = 1.0f;
    }

    int i;
    for (i = 0; i < iStageCnt; i++)
    {
        float fStageDelta = 0.0f;
        if (pStageDelta)
        {
            fStageDelta = pStageDelta[i] * fScaleFactor;
        }

        float fDeltaRecip = 1.0f;
        s_fStageDelta[i] = fStageDelta * fTotalRecip;
        if (fStageDelta != 0.0f)
        {
            fDeltaRecip = 1.0f / fStageDelta;
        }

        s_fStageDeltaRecip[i] = fDeltaRecip;
        s_fStageDeltaActual[i] = 0.0f;
    }

    for (; i < kMaxStages; i++)
    {
        s_fStageDelta[i] = 0.0f;
        s_fStageDeltaRecip[i] = 1.0f;
        s_fStageDeltaActual[i] = 0.0f;
    }

    s_stageTimer.SetLastTime();
}

void GameData::StageStartFrame() const { s_frameTimer.SetLastTime(); }

void GameData::StageEndFrame(const char*, int iOldStage, int iNewStage) const
{
    if (iOldStage > s_iStageCntMax)
    {
        return;
    }
    if (iNewStage > s_iStageCntMax)
    {
        return;
    }

    float fTime = s_frameTimer.Time();
    fTime = s_frameTimer.LastTime();
    if (fTime > kSlowFrameTime && fTime > s_fWorstIterationTime)
    {
        s_fWorstIterationTime = fTime;
        s_iWorstIterationStageStart = iOldStage;
        s_iWorstIterationStageEnd = iNewStage;
    }

    if (iOldStage == iNewStage)
    {
        return;
    }

    float fDelta = s_stageTimer.Time();
    fTime = s_stageTimer.LastTime();
    s_fStageDeltaActual[iOldStage] = fTime;
    s_stageTimer.SetLastTime();
    s_iStage = iNewStage;
}

void GameData::StageEnd(const char*, const char* tableLabel, bool bLoadFinishing) const
{
    if (bLoadFinishing)
    {
        _globals.SetUIUpdateEnable(true);
        _globals.SetUIDrawEnable(true);
        LoadingScreenStateMachine::LoadFinishing();
    }

    StageOutputActualTimes(tableLabel);
}

void GameData::StageOutputActualTimes(const char*) const
{
    for (int i = 0; i < s_iStage; i++) {}
}

bool GameData::GotoXamMode(int hudMode, int lotNum, int temp3) const
{
    if (hudMode < 0 || hudMode >= kXamModeCount)
    {
        return false;
    }

    if (hudMode == kXamModeInventory)
    {
        UIDB::UIDBSetInt("INV_Mode", 1);
        UIDB::UIDBSetInt("INV_LotNumber", lotNum);
    }
    else
    {
        UIDB::UIDBSetInt("INV_Mode", 0);
    }

    int nIngredientMode = kModeViewIngredients;
    if (hudMode == kXamModeMixIngredients)
    {
        nIngredientMode = kModeMixIngredients;
    }
    else if (hudMode == kXamModeMixIngredientsGroup)
    {
        nIngredientMode = kModeMixIngredientsGroup;
    }

    UIDB::UIDBSetInt("ING_Mode", nIngredientMode);
    UIDB::UIDBSetInt("ING_FoodID", lotNum);

    switch (hudMode)
    {
        case kXamModeMixIngredients:
        case kXamModeMixIngredientsGroup:
            INGTarget::SetRefrigeratorLevel(temp3);
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_PAUSE_MENU_MIX_ING);
            break;
    }

    return true;
}

bool GameData::CustomUiMode(int mode) const
{
    switch (mode)
    {
        case kCustomUIGiveSocialInventory:
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_GIVESOCIAL_INVENTORY);
            break;
        case kCustomUICultivatableInventory:
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_CULTIVATABLE_INVENTORY);
            break;
        case kCustomUIKeyboard:
            StateMachineFlow::SetFlowRequest(StateMachineFlow::GAMESTATE_INGAME_KEYBOARD);
            break;
    }

    return true;
}

int GameData::SetBuildBuyPlayer(int player)
{
    int previous = m_BuildBuyPlayer;
    switch (player)
    {
        case -1:
        case 0:
        case 1:
            m_BuildBuyPlayer = player;
            break;
        default:
            m_BuildBuyPlayer = -1;
            break;
    }

    return previous;
}

void GameData::UnlockFreePlay()
{
    m_bFreePlayUnlocked = true;
    m_gameState = kGameState_FreePlay;
}

float GameData::GetFourteen() { return 14.0f; }
