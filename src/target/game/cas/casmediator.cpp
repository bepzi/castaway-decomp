#include "target/game/cas/casmediator.h"
#include <EASTL/vector.h>
#include <EASTL/algorithm.h>
#include "cassimstate.h"
#include "caseventmorphcharacter.h"
#include "cassimrenderer.h"
#include "target/game/cas/casscene.h"
#include "caseventinitcharacter.h"
#include "caslistener.h"
#include "casevent.h"
#include "target/game/ui/core/uidb.h"

CasMediator::CasMediator() : m_listeners(eastl::allocator("EASTL vector"))
{
    m_pMediatorSimState = NULL;
    m_pMediatorSimRenderer = NULL;
    m_pMediatorScene = NULL;
    m_pNavTarget = NULL;
    m_pCAFTarget = NULL;
    m_nCASMode = kCasModeNewGame;
    m_listeners.resize(0);
    for (unsigned int i = 0; i < kNumControllerFilterIds; i++)
    {
        m_filterId[i] = 0;
    }
}

CasMediator::~CasMediator()
{
    RemoveAllListeners();
    if (m_pMediatorScene)
    {
        m_pMediatorScene->Release();
        m_pMediatorScene = NULL;
    }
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
