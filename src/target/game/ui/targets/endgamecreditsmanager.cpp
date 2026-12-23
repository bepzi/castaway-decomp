#include "target/game/ui/targets/h2dtarget.h"
#include "target/game/gamedata.h"
#include "target/game/aptviewer.h"
#include "target/game/ui/core/uisupport.h"
#include "target/game/global.h"
#include "target/game/ui/core/uiscreenmanager.h"
#include "target/game/ui/targets/crdtarget.h"
#include "target/game/ui/targets/hudtarget.h"
#include "target/game/simulator/core/globs.h"
#include "target/game/simulator/core/simulator.h"
#include "target/game/ui/targets/endgamecreditsmanager.h"
#include "target/game/sequencemgr.h"
#include "common/base/e_standard_macros.h"

EndGameCreditsManager::EndGameCreditsManager() : m_pCRDTarget(NULL)
{
    UI_OBJECT_BASE_INIT(EndGameCreditsManager, "EndGameCreditsManager");

    if (_gd.m_pH2DTarget)
    {
        H2DTarget::IncPause(false);
    }
}

EndGameCreditsManager::~EndGameCreditsManager()
{
    if (_gd.m_pH2DTarget)
    {
        H2DTarget::ReleasePause(false);
    }
    UIObjectBaseClean();
}

void EndGameCreditsManager::SetVariable(const char* szVar, const char*)
{
    if (varcmp("CRD_Completed", szVar) && m_pCRDTarget)
    {
        m_pCRDTarget->HideCredits();
        SAFE_DELETE(m_pCRDTarget);
        SequenceManager::GetSingleton()->EndCredits();
    }
}

void EndGameCreditsManager::StartCredits()
{
    if (m_pCRDTarget)
    {
        return;
    }

    if (_gd.m_pHUDTarget)
    {
        SAFE_DELETE(_gd.m_pHUDTarget);
        GetSimulator()->Pause();
    }

    m_pCRDTarget = new CRDTarget(this);
    m_pCRDTarget->ShowCredits();
}
