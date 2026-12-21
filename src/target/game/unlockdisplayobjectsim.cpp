#include "target/game/unlockdisplayobject.h"

#include "target/game/unlockdisplayobjectsim.h"
#include "common/base/e_standard_macros.h"

CUnlockDisplayObjectSim::CUnlockDisplayObjectSim()
{
    m_objectType = eUnlockDisplayType_person;
    m_pPerson = NULL;
    m_pESim = NULL;
    m_pAC = NULL;
}

CUnlockDisplayObjectSim::~CUnlockDisplayObjectSim()
{
    m_pAC = NULL;
    if (m_pESim)
    {
        SAFE_DELETE(m_pESim);
    }
}

bool CUnlockDisplayObjectSim::ServiceDataReady()
{
    bool rc = true;
    if (!m_pESim || !m_pAC || m_animationID == 0)
        rc = false;
    m_pESim->UpdateQueuedOperation();
    bool queueBusy = m_pESim->HasQueuedOperation();
    if (queueBusy)
        rc = false;
    return rc;
}

void CUnlockDisplayObjectSim::Setup() {}

void CUnlockDisplayObjectSim::Draw(ERC* prc)
{
    if (m_bDrawEnable && m_pAC)
    {
        m_pESim->UpdateQueuedOperation();
        bool queueBusy = m_pESim->HasQueuedOperation();
        if (!queueBusy)
        {
            EMat4 mSimOrient;
            EAnimController::CalcOrientMatrix(m_vPos, m_vRot, EVec3(0.0f, 0.0f, 0.0f), mSimOrient);
            m_pAC->Compute(mSimOrient);
            int nNodes = m_pAC->GetNodeCount();
            EMat4* pmNodes = m_pAC->GetNodeMatrices();
            m_pESim->DrawCharacterModel(prc, pmNodes, nNodes);
        }
    }
}
