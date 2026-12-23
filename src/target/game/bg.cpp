#include "target/game/bg.h"
#include "target/game/eorhouse.h"
#include "common/engine/core/background.h"
#include "common/engine/resource/e_resloader.h"
#include "global.h"
#include "gamedata.h"
#include "target/game/simulator/core/gamesound.h"
#include "target/game/simulator/core/neighborhood.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/targets/caftarget.h"
#include "target/game/ui/targets/castarget_tsc6.h"
#include "target/game/cas/casmediator.h"

BG _bg;
bool BG::s_bBGComplete;
static bool s_casTargetSkipUI = false;

static void BGExec_LoadDefaultNeighborhood()
{
    _gd.LoadDefaultNeighborhood();
    _bg.End();
}

void BGCall_LoadDefaultNeighborhood()
{
    _bg.Start();
    _pBackground->ExecuteRoutine(BGExec_LoadDefaultNeighborhood);
}

static void BGExec_LoadHouse()
{
    GetNeighborhood()->LoadHouse(GetNghResFile(), _globals._pCurHouse->GetLotNum(), _globals.GetTransitionType());
    _bg.End();
}

void BGCall_LoadHouse()
{
    _bg.Start();
    _pBackground->ExecuteRoutine(BGExec_LoadHouse);
}

static void BGExec_CurHouseInit()
{
    _globals._pCurHouse->Init();
    _bg.End();
}

void BGCall_CurHouseInit()
{
    _bg.Start();
    _pBackground->ExecuteRoutine(BGExec_CurHouseInit);
}

static void BGExec_FlushResQueue()
{
    _pResLoader->FlushCommandQueue();
    _bg.End();
}

void BGCall_FlushResQueue()
{
    _bg.Start();
    _pBackground->ExecuteRoutine(BGExec_FlushResQueue);
}

static void BGExec_SetCurHouse()
{
    Globs::TransitionType tt = _globals.GetTransitionType();
    if (tt <= Globs::kTTUninitialized || tt > Globs::kTTAutoTest)
    {
        _globals.SetTransitionType(Globs::kTTViaPortal);
    }

    _globals.SetCurHouse(_globals.m_StoryModeMoveIntoHouseNum);
    _bg.End();
}

void BGCall_SetCurHouse()
{
    _bg.Start();
    _pBackground->ExecuteRoutine(BGExec_SetCurHouse);
}

void BGCall_SetGameModeAndResumeSounds()
{
    GetSoundPlayer()->SetGameMode(snd::kLive);
    GetSoundPlayer()->ResumeSounds();
}

static void BGExec_CASTargetInit()
{
    int CasMode = UIDB::UIDBGetInt("CAS_mode");
    _gd.PrepCreateAFamilyData(_globals.m_playerFamilyNumber);

    switch (CasMode)
    {
        case CasMediator::kCasModeCreateAFamily:
            _gd.m_pCAFTarget = new CAFTarget(s_casTargetSkipUI);
            break;
        case CasMediator::kCasModeNewGame:
        case CasMediator::kCasModeInGame:
        case CasMediator::kCasModeFamily:
            _gd.m_pCharacterTarget = new CASTargetTSC6(s_casTargetSkipUI);
            break;
    }

    _bg.End();
}

void BGCall_CASTargetInit(bool skipUI)
{
    _bg.Start();
    s_casTargetSkipUI = skipUI;
    _pBackground->ExecuteRoutine(BGExec_CASTargetInit);
}
