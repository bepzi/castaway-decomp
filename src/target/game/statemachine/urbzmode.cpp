#include "target/game/statemachine/urbzmode.h"
#include "target/game/statemachine/thesims.h"
#include "target/game/ui/targets/tsupport.h"
#include "target/game/global.h"
#include "target/game/gamedata.h"
#include "target/game/appmain.h"
#include "target/game/bg.h"
#include "target/game/hoodmanager.h"
#include "target/game/optionsrecon.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/neighbor.h"
#include "target/game/simulator/core/family.h"
#include "target/game/simulator/core/nghresfile.h"
#include "target/game/simulator/core/objselector.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/player.h"
#include "common/engine/utility/qtimer.h"
#include "common/engine/ngc/e_ngcaudio.h"
#include "target/game/statemachine/loadingscreenstate.h"
#include "common/base/e_standard_macros.h"

void UrbzModeNewGameState::Reset()
{
    StateMachineState::Reset();
    SetStage(0);
    _globals.m_pOptionsRecon->ResetToDefaults();
    _globals.SetTransitionType(Globs::kTTDevMenu);
}

void UrbzModeNewGameState::Update(float dt)
{
    static int s_oldLot;
    StateMachineState::Update(dt);
    QTimer lqtimer;
    int iOldStage = GetStage();
    Neighborhood* pNeighborhood;
    _gd.StageStartFrame();
    switch (iOldStage)
    {
        case 0:
            LoadingScreenStateMachine::StartingLoad(CLoadingScreen::eLoadingScreenMode_to_lot);
            _pActualAudio->StopMusic();
            GetSoundPlayer()->SetGameMode(snd::kLoad);
            if (_gd.IsAuthorMode())
            {
                _globals.SetAuthorModeCheats();
            }
            NextStage(1);
            break;
        case 1:
            BGCall_LoadDefaultNeighborhood();
            NextStage(1);
            break;
        case 2:
            if (BGCall_IsComplete())
            {
                NextStage(1);
            }
            break;
        case 3:
            NextStage(1);
            break;
        case 4:
        {
            pNeighborhood = GetNeighborhood();
            s_oldLot = _app.GetStartLot();
            Family* pFamily = pNeighborhood->GetFamily(1);
            if (pFamily == NULL)
            {
                pFamily = pNeighborhood->MakeNewFreePlayFamily(1);
            }
            if (_gd.IsAuthorMode())
            {
                _gd.SetSelectedFamily(0);
                pFamily = pNeighborhood->GetFamily(0);
                HoodManager::MoveInFamily(s_oldLot, pFamily);
            }
            else
            {
                _gd.SetSelectedFamily(pFamily->GetNumber());
                HoodManager::MoveInFamily(s_oldLot, pFamily);
                const FamilyMember* pFamilyMember = pFamily->GetIndexedMember(0);
                if (pFamilyMember == NULL)
                {
                    Neighbor* pNeighbor = NULL;
                    pNeighborhood->AddNewCharacter(&pNeighbor, false);
                    pNeighborhood->AddToFamily(pNeighbor, pFamily);
                    pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataAge, 27);
                    pNeighbor->SetNeighborPersonData(Neighbor::kNeighborDataTransitionLot, s_oldLot);
                    _gd.SetInitialSimSelection(pNeighbor->GetID());
                }
            }
            if (pFamily != NULL && !_gd.IsAuthorMode())
            {
                int nNumMembers = pFamily->CountMembers();
                InventoryItems* pInventory = pFamily->GetInventory();
                int nPrimarySimIndex = -1;
                for (int i = 0; pInventory && i < nNumMembers; i++)
                {
                    const FamilyMember* pFamilyMember = pFamily->GetIndexedMember(i);
                    if (pFamilyMember)
                    {
                        Neighbor* pNeighbor = pNeighborhood->FindNeighborByGUID(pFamilyMember->GetGUID());
                        if (pNeighbor)
                        {
                            CasSimDescription* pSimDesc = pNeighbor->GetSelector()->GetSimDescription();
                            if (pSimDesc && nPrimarySimIndex == -1)
                            {
                                nPrimarySimIndex = i;
                            }
                        }
                    }
                }
                if (nPrimarySimIndex == -1)
                {
                    nPrimarySimIndex = 0;
                }
                _gd.PrepCreateAFamilyData(pFamily->GetNumber());
                _gd.SaveCreateAFamily(true, nPrimarySimIndex);
            }
            NextStage(1);
            break;
        }
        case 5:
            if (BGCall_IsComplete())
            {
                if (_gd.m_pCAFTarget == NULL && _gd.m_pCharacterTarget != NULL)
                {
                    _gd.m_pCharacterTarget->SaveCASDataToNeighborhood();
                    _gd.m_pCharacterTarget->Shutdown();
                }
                NextStage(1);
            }
            break;
        case 6:
            if (_gd.m_pCharacterTarget == NULL || _gd.m_pCharacterTarget->IsShutdown())
            {
                SAFE_DELETE(_gd.m_pCharacterTarget);
                _app.SetStartLot(s_oldLot);
                NextStage(1);
            }
            break;
        case 7:
            NextStage(1);
            break;
        case 8:
            SerializeUIGameData::SetupDefaultUIData();
            GetNghResFile()->FlushAllHouseContents();
            NextStage(1);
            break;
        case 9:
        {
            GetNeighborhood()->Save(GetNghResFile(), GetSaveFileVersion());
            if (!_gd.IsAuthorMode())
            {
                Neighbor* n = _gd.GetPlayer()->GetPrimaryNeighbor();
                n->SetNeighborPersonData(Neighbor::kNeighborDataTransitionLot, s_oldLot);
            }
            _gd.PlayerEnterHouse();
            if (_gd.IsAuthorMode())
            {
                _globals.m_bStoryModeStart = false;
            }
            _gd.GotoLiveMode();
            NextStage(1);
        }
        case 10:
            OwnerSetNextState(TheSimsStateMachine::kStateInLevelStory, 0.0f);
            break;
    }
}
