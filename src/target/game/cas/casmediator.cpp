#include "target/game/cas/cassimdescription.h"
#include "target/game/cas/casmediator.h"
#include "common/base/e_standard_macros.h"
#include <EASTL/vector.h>
#include <EASTL/algorithm.h>
#include "target/game/cas/cassimstate.h"
#include "target/game/cas/caseventmorphcharacter.h"
#include "target/game/cas/cassimrenderer.h"
#include "target/game/level/e_idirlight.h"
#include "target/game/level/e_iamblight.h"
#include "target/game/cas/casscene.h"
#include "target/game/cas/caslistener.h"
#include "target/game/cas/casevent.h"
#include "target/game/ui/core/uidb.h"
#include "target/game/ui/targets/g2dtarget.h"

CasMediator::CasMediator()
{
    m_pMediatorSimState = NULL;
    m_pMediatorSimRenderer = NULL;
    m_pMediatorScene = NULL;
    m_pNavTarget = NULL;
    m_pCAFTarget = NULL;
    m_nCASMode = kCasModeNewGame;
    m_listeners.resize(0);
    m_filterId[0] = 0;
    m_filterId[1] = 0;
}

CasMediator::~CasMediator()
{
    RemoveAllListeners();
    SAFE_RELEASE(m_pMediatorScene);
}

void CasMediator::AddListener(CasListener* listener)
{
    if (!listener)
    {
        return;
    }

    bool bAlreadyAdded = false;
    for (CasListener** itor = m_listeners.begin(); itor != m_listeners.end(); ++itor)
    {
        if (*itor == listener)
        {
            bAlreadyAdded = true;
            break;
        }
    }

    if (!bAlreadyAdded)
    {
        listener->SetMediator(this);
        m_listeners.push_back(listener);
    }
}

void CasMediator::RemoveListener(CasListener* listener)
{
    if (!listener)
    {
        return;
    }

    for (CasListener** itor = m_listeners.begin(); itor != m_listeners.end(); ++itor)
    {
        if (*itor == listener)
        {
            (*itor)->SetMediator(NULL);
            m_listeners.erase(itor);
            break;
        }
    }
}

void CasMediator::RemoveAllListeners()
{
    for (CasListener** itor = m_listeners.begin(); itor != m_listeners.end(); ++itor)
    {
        (*itor)->SetMediator(NULL);
    }
    m_listeners.resize(0);
}

int CasMediator::GetNumListeners() const { return m_listeners.size(); }

void CasMediator::PostEvent(const CasEvent& event) const
{
    event.Log();
    for (CasListener* const* itor = m_listeners.begin(); itor != m_listeners.end(); ++itor)
    {
        (*itor)->HandleEvent(event);
    }
}

void CasMediator::SetScene(CasScene* pScene)
{
    if (m_pMediatorScene)
    {
        m_pMediatorScene->Release();
    }
    m_pMediatorScene = pScene;
    if (pScene)
    {
        pScene->AddRef();
    }
}

bool CasMediator::IsCameraMoving() { return m_pMediatorScene != NULL && m_pMediatorScene->IsCameraMoving(); }

void CasMediator::DrawSim(ERC* prc)
{
    if (m_pMediatorSimRenderer)
    {
        m_pMediatorSimRenderer->Draw(prc);
    }
}

void CasMediator::SetControllerFilterId(unsigned int id, unsigned int idx)
{
    if (idx <= kNumControllerFilterIds - 1)
    {
        m_filterId[idx] = id;
    }
}

unsigned int CasMediator::GetControllerFilterId(unsigned int idx) const
{
    if (idx > kNumControllerFilterIds - 1)
    {
        return 0;
    }
    return m_filterId[idx];
}

CasSimDescription* CasMediator::GetEditSimDescription()
{
    if (m_pMediatorSimState)
    {
        return m_pMediatorSimState->GetSimDescription();
    }
    return NULL;
}

void CasMediator::SetCasMode(int mode)
{
    m_nCASMode = mode;
    UIDB::UIDBSetInt("CAS_mode", mode);
}
